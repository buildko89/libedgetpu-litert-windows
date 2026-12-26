# Registers the scheduled task that restarts the Coral USB Accelerator after a firmware download.
# Run once from an elevated PowerShell. Use -Uninstall to remove the task.
# The task runs one fixed command: Windows' own pnputil, restarting only a Coral in DFU mode (1A6E:089A).
# It has no trigger. edgetpu.dll starts it when it has written the firmware.
param([switch]$Uninstall)
$ErrorActionPreference = 'Stop'; $name = 'CoralUsbRestart'
if ($Uninstall) { Unregister-ScheduledTask -TaskName $name -Confirm:$false; "Removed: $name"; return }
$a = New-ScheduledTaskAction -Execute "$env:SystemRoot\System32\pnputil.exe" -Argument '/restart-device /deviceid "USB\VID_1A6E&PID_089A" /connected'
$p = New-ScheduledTaskPrincipal -UserId ([Security.Principal.WindowsIdentity]::GetCurrent().Name) -LogonType Interactive -RunLevel Highest
$s = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit (New-TimeSpan -Minutes 1) -Hidden
Register-ScheduledTask -TaskName $name -Action $a -Principal $p -Settings $s -Description 'Coral USB: restart after firmware download' -Force | Out-Null
"Registered: $name"
