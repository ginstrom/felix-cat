param([string]$File, [string]$Expect, [int]$TimeoutSec = 900, [string]$Out)
# Decision 5: time a large load in the installed Release Felix, unattended.
# Launches C:\Program Files\Felix\Felix.exe with $File on the command line, polls the
# process's top-level window titles (no input, no COM) until one contains $Expect,
# records any other window that appears (a prompt would make the run invalid), then stops Felix.
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\lib\QACommon.ps1"
. "$PSScriptRoot\lib\LiveSystem.ps1"
. "$PSScriptRoot\lib\ReleaseLoad.ps1"
Measure-ReleaseLoad -System ([LiveQASystem]::new()) -Exe 'C:\Program Files\Felix\Felix.exe' -LogFile (Join-Path $env:LOCALAPPDATA 'Felix\logs\felix.log') -File $File -Expect $Expect -Out $Out -TimeoutSec $TimeoutSec
