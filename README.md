# libedgetpu for LiteRT on Windows (unofficial)

[日本語](README.ja.md)

A modified build of [google-coral/libedgetpu](https://github.com/google-coral/libedgetpu) that runs the **Coral USB Accelerator** on **Windows 11** with **LiteRT 2.5.0** and current Python versions. It uses WinUSB, so UsbDk is not needed.

> **This is not a Google product.** It is an unofficial build, not made, endorsed or supported by Google. It comes without any warranty.

## Why

With the original Windows runtime (2021), LiteRT 2.5.0 loads `edgetpu.dll`, but inference fails:

```
RuntimeError: Encountered an unresolved custom op. ... (EdgeTpuDelegateForCustomOp) failed to invoke.
```

Two C structures shared by LiteRT and the DLL have grown since then (`TfLiteRegistration` from 64 to 88 bytes, `TfLiteDelegate` from 48 to 56 bytes). This project builds the DLL against the LiteRT 2.5.0 headers.

## Tested with

| Item | Version |
|---|---|
| OS | Windows 11 Pro (x64) |
| Python / LiteRT | 3.14.10 / `ai-edge-litert` 2.5.0 |
| Device | One Coral USB Accelerator |
| Model | MobileNetV2 224x224, quantized |
| Result | Output identical to the original runtime (20 inputs), median about 4.3 ms |

Other LiteRT versions, PCIe / M.2 devices and several accelerators at once are not tested.

## Install

1. **Python package**: `pip install ai-edge-litert==2.5.0 numpy`. Keep this version: the DLL is built for it.
2. **WinUSB driver** (administrator, once per PC). It is not included here. Get it from the original repository:
   ```powershell
   git clone https://github.com/google-coral/libedgetpu.git
   pnputil /add-driver "libedgetpu\coral_accelerator_windows\Coral_USB_Accelerator*.inf" /install
   ```
3. **Restart task** (administrator, once per PC and user). Download the zip from [Releases](../../releases), extract it, and run this in its folder:
   ```powershell
   powershell -ExecutionPolicy Bypass -File windows\install_restart_task.ps1
   ```
   After it is plugged in, the device needs a firmware download and then a restart, and with WinUSB the restart needs administrator rights. The script registers the task `CoralUsbRestart`, which only runs `pnputil /restart-device` for a Coral in DFU mode (`1A6E:089A`). `edgetpu.dll` starts it when needed. Remove it with `-Uninstall`.
4. **Check** (normal user):
   ```powershell
   python windows\check_coral.py .
   ```
   The first run downloads a test model from [google-coral/test_data](https://github.com/google-coral/test_data). `OK` at the end means that it works.

## Use

```python
import os
from ai_edge_litert.interpreter import Interpreter, load_delegate

DLL = r"C:\path\to\extracted\zip"
os.add_dll_directory(DLL)  # so that libusb-1.0.dll is found
coral = load_delegate(os.path.join(DLL, "edgetpu.dll"), {"device": "usb"})
it = Interpreter("model_edgetpu.tflite", experimental_delegates=[coral])
it.allocate_tensors()
```

- The model must be compiled with the Edge TPU Compiler.
- Opening takes about 2 seconds, or about 5 seconds right after plugging in. Open it once and keep it open.
- Only one program can use a device at a time.

## Build

Needs Visual Studio 2022 (C++), CMake 3.24 or later, git and a network connection.

```powershell
.\build_windows.ps1
```

The result is in `build\Release`. The clock is the standard one (`THROTTLE_EDGE_TPU=ON`).

## Changes from the original

The first commit is google-coral/libedgetpu `e35aed1` without `coral_accelerator_windows/` (it contains Microsoft DLLs). Compare it with the following commits to see every change.

| Part | Change |
|---|---|
| `tflite/` | Uses the LiteRT 2.5.0 headers (`third_party/litert`, unmodified copies) |
| `driver/usb/libusb_options*` | WinUSB by default. Set `EDGETPU_USB_BACKEND=usbdk` for UsbDk |
| `driver/usb/usb_driver.*` | Restarts the device through the task after the firmware download |
| `driver/usb/usb_ml_commands.*` | Discards data left by a program that was killed during inference |
| `CMakeLists.txt`, `build_windows.ps1` | CMake build for Windows, without Bazel |

The firmware is unchanged. The Bazel, Makefile, Docker and Debian files, and the original [README](README.upstream.md), are kept for reference. They are not maintained here and do not work with these changes.

## Heat

The device can get hot. The original README says that it is intended for an ambient temperature of 35°C or less at the reduced clock, and 25°C or less at the maximum clock. See the [warning](README.upstream.md#warning).

## License

[Apache License 2.0](LICENSE), as the original. Modified files say so in their header. The DLL contains abseil, flatbuffers and LiteRT code (Apache-2.0). `libusb-1.0.dll` is the unmodified official binary of [libusb 1.0.30](https://github.com/libusb/libusb/releases/tag/v1.0.30) (LGPL-2.1). License texts are in [`licenses/`](licenses).

Coral and Google are trademarks of Google LLC.
