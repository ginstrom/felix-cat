<#
.SYNOPSIS
  Start the Felix build under test, and only that build.
.DESCRIPTION
  Refuses to start if any Felix is running, or if Word, Excel or PowerPoint is
  running (unless -AllowOffice), or if -Exe's SHA-256 isn't -ExpectHash. Then
  starts -Exe in its own folder, optionally opening -File, and waits up to
  -TimeoutSec for its first visible window. Use this instead of computer use's
  open_application, which can start a second Felix.

  Prints the process ID, path, hash and window titles. Record the ID: close
  only that process at the end. Felix can start minimized off-screen; restore
  and place it with Set-QAWindow.ps1, giving it this process ID.

  Exit codes: 0 started with a window, 124 started but no window yet (it is
  left running; wait with Wait-QA.ps1 -For Title), 2 another Felix appeared,
  1 refused or Felix exited.
.EXAMPLE
  Start-QAFelix.ps1 -Exe C:\felix-cat\.claude\worktrees\<name>\Felix\Unicode_Debug\Felix.exe -ExpectHash <SHA-256 from log.md>
#>
param(
    [Parameter(Mandatory)][string]$Exe,
    [Parameter(Mandatory)][string]$ExpectHash,
    [string]$File,
    [switch]$AllowOffice,
    [ValidateRange(1, 600)][int]$TimeoutSec = 60
)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\lib\QACommon.ps1"
. "$PSScriptRoot\lib\SafetyChecks.ps1"
. "$PSScriptRoot\lib\LiveSystem.ps1"
. "$PSScriptRoot\lib\QAStart.ps1"
$r = Start-QAFelixBuild -System ([LiveQASystem]::new((Join-Path $env:LOCALAPPDATA 'Felix'))) -Exe $Exe -ExpectHash $ExpectHash -File $File -AllowOffice:$AllowOffice -TimeoutSec $TimeoutSec
"process: $($r.Id)"
"exe:     $($r.Exe)"
"sha256:  $($r.Sha256)"
"windows: $($r.Titles)"
if ($r.Others) { "STOP: another Felix is running too: $($r.Others)"; exit 2 }
if (-not $r.Ready) { "NO WINDOW after $($r.Seconds)s; Felix $($r.Id) is still running."; exit 124 }
"ready after $($r.Seconds)s"
exit 0
