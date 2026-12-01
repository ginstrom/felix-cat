<#
.SYNOPSIS
  One sweep for Debug assertion and error boxes of a Felix process: list its windows,
  pull each assertion box to a fixed spot and log its text.
.DESCRIPTION
  Run it after any action that may raise a Debug assertion. Boxes titled
  'Microsoft Visual C++ Runtime Library', 'ERROR', 'Felix' or 'Exception' are moved
  to the physical point -X,-Y with Move-QADialog.ps1, so Ignore and OK sit at
  the same screenshot coordinates each time, and their text is appended to -LogFile. Prints the window
  list and one MOVED line per box. Choose Ignore (never Abort) by computer use.

  With one Felix running, -ProcessId is optional. With several, give it: the
  script won't choose, because another session may own the others. With none,
  it stops with an error.
.EXAMPLE
  Watch-QAAssertions.ps1 -LogFile $env:TEMP\felix-qa-s<NN>\dialogs.txt
#>
param(
    [int]$ProcessId = 0,
    [string]$LogFile = (Join-Path $env:TEMP 'felix-qa-dialogs.txt'),
    [int]$X = 400, [int]$Y = 400
)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\lib\QACommon.ps1"
. "$PSScriptRoot\lib\SafetyChecks.ps1"
. "$PSScriptRoot\lib\FelixWindows.ps1"
$LogFile = Resolve-QAPath $LogFile
$ProcessId = Select-FelixProcessId $ProcessId @(Select-ProcessByName @(Get-Process -ErrorAction Stop) 'felix')
Start-Sleep -Milliseconds 1500
Invoke-AssertionSweep -ProcessId $ProcessId -LogFile $LogFile -X $X -Y $Y -ListScript "$PSScriptRoot\Set-QAWindow.ps1" -MoveScript "$PSScriptRoot\Move-QADialog.ps1"
exit 0
