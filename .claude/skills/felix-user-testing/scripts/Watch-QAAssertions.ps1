<#
.SYNOPSIS
  One sweep for Debug assertion and error boxes of a Felix process: list its windows,
  pull each assertion box to a fixed spot and log its text.
.DESCRIPTION
  Run it after any action that may raise a Debug assertion. Boxes titled
  'Microsoft Visual C++ Runtime Library', 'ERROR', 'Felix' or 'Exception' are moved
  to physical (400,400) with Move-QADialog.ps1, so Ignore and OK sit at fixed
  screenshot coordinates, and their text is appended to -LogFile. Prints the window
  list and one MOVED line per box. Choose Ignore (never Abort) by computer use.
  Promoted from session 22's asrt.ps1.
.EXAMPLE
  Watch-QAAssertions.ps1 -LogFile $env:TEMP\felix-qa-s24\dialogs.txt
#>
param(
    [int]$ProcessId = (Get-Process felix).Id,
    [string]$LogFile = (Join-Path $env:TEMP 'felix-qa-dialogs.txt'),
    [int]$X = 400, [int]$Y = 400
)
. "$PSScriptRoot\lib\FelixWindows.ps1"
Start-Sleep -Milliseconds 1500
Invoke-AssertionSweep -ProcessId $ProcessId -LogFile $LogFile -X $X -Y $Y -ListScript "$PSScriptRoot\Set-QAWindow.ps1" -MoveScript "$PSScriptRoot\Move-QADialog.ps1"
exit 0
