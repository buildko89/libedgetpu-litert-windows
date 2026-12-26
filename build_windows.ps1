# Builds edgetpu.dll (needs Visual Studio 2022, CMake 3.24 or later, git and a network connection).
# Output: edgetpu.dll and libusb-1.0.dll in <Build>\Release
param([string]$Build = "$PSScriptRoot\build")
cmake -S $PSScriptRoot -B $Build -G 'Visual Studio 17 2022' -A x64
if ($LASTEXITCODE) { exit 1 }
# /nodeReuse:false: keeps MSBuild from holding the folder open after the build
cmake --build $Build --config Release --target edgetpu --parallel 12 -- /nologo /v:m /nodeReuse:false
exit $LASTEXITCODE
