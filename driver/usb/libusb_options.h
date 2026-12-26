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

#ifndef DARWINN_DRIVER_USB_LIBUSB_OPTIONS_H_
#define DARWINN_DRIVER_USB_LIBUSB_OPTIONS_H_

#include "port/statusor.h"
#if DARWINN_PORT_USE_EXTERNAL
#include "libusb/libusb.h"
#else  // !DARWINN_PORT_USE_EXTERNAL
#include <libusb-1.0/libusb.h>
#endif  // DARWINN_PORT_USE_EXTERNAL

namespace platforms {
namespace darwinn {
namespace driver {

int SetLibUsbOptions(libusb_context* context);

// Added: true if libusb_reset_device() cannot make the device re-enumerate
// (WinUSB), so that RestartDfuDevice() is needed after a firmware download.
bool NeedsExternalRestart();

// Added: asks Windows to restart the Coral device that is in DFU mode. Needs the
// scheduled task registered by install_restart_task.ps1. Returns false if the
// task could not be started.
bool RestartDfuDevice();

}  // namespace driver
}  // namespace darwinn
}  // namespace platforms

#endif  // DARWINN_DRIVER_USB_LIBUSB_OPTIONS_H_
