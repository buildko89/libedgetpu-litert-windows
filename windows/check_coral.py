"""Checks a Coral USB Accelerator with edgetpu.dll from this project.

Usage: python check_coral.py <folder with edgetpu.dll> [--count N]
Compares the output, byte for byte, with the output of the original runtime
(Python 3.9 + tflite_runtime 2.5.0) for the same input. Exit code 0 means OK.
The test model is downloaded once from google-coral/test_data.
"""
import argparse, hashlib, os, platform, time, urllib.request
import importlib.metadata as md
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
NAME = "mobilenet_v2_1.0_224_quant_edgetpu.tflite"
URL = "https://raw.githubusercontent.com/google-coral/test_data/master/" + NAME
SHA256 = "4315ee115507aab28c78809c0f384e5296527dd6a5dd53a1751b3eb9c91db6aa"

ap = argparse.ArgumentParser()
ap.add_argument("dll_folder")
ap.add_argument("--count", type=int, default=1000)
a = ap.parse_args()
folder = os.path.abspath(a.dll_folder)
os.add_dll_directory(folder)  # so that libusb-1.0.dll is found
from ai_edge_litert.interpreter import Interpreter, load_delegate

model = os.path.join(HERE, NAME)
if os.path.exists(model):
    data = open(model, "rb").read()
else:
    print("Downloading", URL, flush=True)
    data = urllib.request.urlopen(URL, timeout=60).read()
if hashlib.sha256(data).hexdigest() != SHA256:
    raise SystemExit("FAILED: the model file is not the expected one: " + model)
if not os.path.exists(model):
    open(model, "wb").write(data)

print("Python", platform.python_version(), "/ LiteRT", md.version("ai-edge-litert"), flush=True)
xs = np.random.RandomState(1).randint(0, 256, (20, 1, 224, 224, 3)).astype(np.uint8)
ref = np.load(os.path.join(HERE, "reference_output.npy"))
for r in range(3):  # open, use and close three times
    t = time.perf_counter()
    try:
        d = load_delegate(os.path.join(folder, "edgetpu.dll"), {"device": "usb"})
    except ValueError:
        raise SystemExit("FAILED: could not open the Coral (%.1f s)" % (time.perf_counter() - t))
    opened = time.perf_counter() - t
    it = Interpreter(model, experimental_delegates=[d])
    it.allocate_tensors()
    i = it.get_input_details()[0]["index"]; o = it.get_output_details()[0]["index"]
    ts = []
    for k in range(max(20, a.count) if r == 0 else 20):
        it.set_tensor(i, xs[k % 20])
        t = time.perf_counter(); it.invoke(); ts.append((time.perf_counter() - t) * 1000)
        if not np.array_equal(it.get_tensor(o)[0], ref[k % 20]):
            raise SystemExit("FAILED: output %d differs from the original runtime" % k)
    print("Run %d: open %.1f s / %d inferences, median %.2f ms, p95 %.2f ms / output identical"
          % (r + 1, opened, len(ts), np.median(ts[1:]), np.percentile(ts[1:], 95)), flush=True)
    del it, d
print("OK")
