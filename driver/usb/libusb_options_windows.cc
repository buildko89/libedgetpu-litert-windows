// Copyright 2019 Google LLC
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//
// This file was modified in 2026 for an unofficial Windows build (LiteRT 2.5.0).

#include "driver/usb/libusb_options.h"

#include <windows.h>

#include <cstdlib>
#include <cstring>
#include <string>

namespace platforms {
namespace darwinn {
namespace driver {

int SetLibUsbOptions(libusb_context* context) {
  // Modified: WinUSB (the libusb default on Windows) is used unless
  // EDGETPU_USB_BACKEND=usbdk is set. UsbDk may keep a stale redirection after
  // the device re-enumerates or the process exits without closing the device,
  // and then every later open fails until the device is replugged.
  if (!NeedsExternalRestart()) {
    return libusb_set_option(context, LIBUSB_OPTION_USE_USBDK);
  }
  return LIBUSB_SUCCESS;
}

bool NeedsExternalRestart() {
  const char* backend = std::getenv("EDGETPU_USB_BACKEND");
  return !(backend && std::strcmp(backend, "usbdk") == 0);
}

bool RestartDfuDevice() {
  wchar_t system_dir[MAX_PATH];
  const UINT length = GetSystemDirectoryW(system_dir, MAX_PATH);
  if (length == 0 || length >= MAX_PATH) return false;
  const std::wstring exe = std::wstring(system_dir) + L"\\schtasks.exe";
  std::wstring command = L"\"" + exe + L"\" /run /tn \"\\CoralUsbRestart\"";

  STARTUPINFOW startup = {};
  startup.cb = sizeof(startup);
  PROCESS_INFORMATION process = {};
  if (!CreateProcessW(exe.c_str(), &command[0], nullptr, nullptr, FALSE,
                      CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process)) {
    return false;
  }
  DWORD exit_code = 1;
  if (WaitForSingleObject(process.hProcess, 10000) == WAIT_OBJECT_0) {
    GetExitCodeProcess(process.hProcess, &exit_code);
  }
  CloseHandle(process.hThread);
  CloseHandle(process.hProcess);
  return exit_code == 0;
}

}  // namespace driver
}  // namespace darwinn
}  // namespace platforms
