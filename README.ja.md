# Windows の LiteRT で動く libedgetpu（非公式）

[English](README.md)

[google-coral/libedgetpu](https://github.com/google-coral/libedgetpu) を直し、**Coral USB Accelerator** を **Windows 11**・**LiteRT 2.5.0**・新しい Python で使えるようにしたものです。WinUSB で動くので、UsbDk は要りません。

> **Google の製品ではありません。** 非公式の修正版で、Google は制作・推奨・サポートをしていません。無保証です。

## 作った理由

2021 年の公式 Windows 版は、LiteRT 2.5.0 から読み込めますが、推論で失敗します。

```
RuntimeError: Encountered an unresolved custom op. ... (EdgeTpuDelegateForCustomOp) failed to invoke.
```

LiteRT と DLL が受け渡す C の構造体 2 つが、その後大きくなったためです（`TfLiteRegistration` は 64 → 88 バイト、`TfLiteDelegate` は 48 → 56 バイト）。ここでは LiteRT 2.5.0 の定義で DLL を作り直しています。

## 確認した環境

| 項目 | 版 |
|---|---|
| OS | Windows 11 Pro（x64） |
| Python / LiteRT | 3.14.10 / `ai-edge-litert` 2.5.0 |
| 機器 | Coral USB Accelerator 1 台 |
| モデル | MobileNetV2 224x224（量子化） |
| 結果 | 公式版と同じ出力（入力 20 種類）、中央値 約 4.3 ms |

ほかの LiteRT の版、PCIe・M.2 版、複数台の同時使用は確認していません。

## 準備

1. **Python のパッケージ**：`pip install ai-edge-litert==2.5.0 numpy`。DLL をこの版に合わせているので、版は固定してください。
2. **WinUSB ドライバー**（管理者、PC ごとに 1 回）。ここには入れていないので、元のリポジトリから入れます。
   ```powershell
   git clone https://github.com/google-coral/libedgetpu.git
   pnputil /add-driver "libedgetpu\coral_accelerator_windows\Coral_USB_Accelerator*.inf" /install
   ```
3. **再起動タスク**（管理者、PC とユーザーごとに 1 回）。[Releases](../../releases) の zip を展開し、そのフォルダで実行します。
   ```powershell
   powershell -ExecutionPolicy Bypass -File windows\install_restart_task.ps1
   ```
   Coral は挿したあとにファームウェアの書き込みと再起動が必要で、WinUSB ではこの再起動に管理者権限が要ります。登録するタスク `CoralUsbRestart` は、書き込み前の Coral（`1A6E:089A`）に `pnputil /restart-device` を実行するだけのもので、必要なときに `edgetpu.dll` が呼び出します。`-Uninstall` で削除できます。
4. **確認**（通常の権限）
   ```powershell
   python windows\check_coral.py .
   ```
   初回は [google-coral/test_data](https://github.com/google-coral/test_data) から確認用モデルを取得します。最後に `OK` と出れば動いています。

## 使い方

```python
import os
from ai_edge_litert.interpreter import Interpreter, load_delegate

DLL = r"C:\path\to\extracted\zip"
os.add_dll_directory(DLL)  # libusb-1.0.dll を見つけるため
coral = load_delegate(os.path.join(DLL, "edgetpu.dll"), {"device": "usb"})
it = Interpreter("model_edgetpu.tflite", experimental_delegates=[coral])
it.allocate_tensors()
```

- モデルは Edge TPU Compiler で変換したものを使います。
- 開くのに約 2 秒（挿した直後は約 5 秒）かかります。1 回だけ開いて使い続けてください。
- 1 台を同時に使えるのは 1 つのプログラムだけです。

## ビルド

Visual Studio 2022（C++）、CMake 3.24 以上、git、ネット接続が必要です。

```powershell
.\build_windows.ps1
```

結果は `build\Release` にできます。クロックは標準です（`THROTTLE_EDGE_TPU=ON`）。

## 元のソースからの変更

最初のコミットは、google-coral/libedgetpu の `e35aed1` から `coral_accelerator_windows/`（Microsoft の DLL を含む）を除いたものです。以後のコミットとの差分が、変更のすべてです。

| 場所 | 変更 |
|---|---|
| `tflite/` | LiteRT 2.5.0 のヘッダーを使う（`third_party/litert`、無変更のコピー） |
| `driver/usb/libusb_options*` | 既定を WinUSB に。`EDGETPU_USB_BACKEND=usbdk` で UsbDk に戻せる |
| `driver/usb/usb_driver.*` | ファームウェアの書き込み後に、タスクで再起動する |
| `driver/usb/usb_ml_commands.*` | 推論中に強制終了したプログラムの残りデータを読み捨てる |
| `CMakeLists.txt`・`build_windows.ps1` | Bazel を使わない Windows 用のビルド |

ファームウェアは変えていません。Bazel・Makefile・Docker・Debian 用のファイルと[元の README](README.upstream.md) は参考として残していますが、保守の対象外で、この変更とは一緒に使えません。

## 発熱

本体が熱くなることがあります。元の README では、周囲温度は低いクロックで 35°C 以下、最大クロックで 25°C 以下とされています（[注意書き](README.upstream.md#warning)）。

## ライセンス

元と同じ [Apache License 2.0](LICENSE) です。変更したファイルには、その旨を書いています。DLL には abseil・flatbuffers・LiteRT（Apache-2.0）のコードが入っています。`libusb-1.0.dll` は [libusb 1.0.30](https://github.com/libusb/libusb/releases/tag/v1.0.30) の公式バイナリそのままです（LGPL-2.1）。ライセンス文は [`licenses/`](licenses) にあります。

Coral と Google は Google LLC の商標です。
