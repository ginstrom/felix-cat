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
$s = $PSScriptRoot
Start-Sleep -Milliseconds 1500
$l = powershell -NoProfile -ExecutionPolicy Bypass -File "$s\Set-QAWindow.ps1" -ProcessId $ProcessId -List
$l
foreach ($row in $l) {
  if ($row -match "^(\d+)\s+'(Microsoft Visual C\+\+ Runtime Library|ERROR|Felix|Exception)'") {
    $t = powershell -NoProfile -ExecutionPolicy Bypass -File "$s\Move-QADialog.ps1" -H $matches[1] -X $X -Y $Y
    "MOVED $($matches[2]): " + (($t | Select-String 'atl|\.h|\.cpp|Line|Expression|rror|xception') -join ' ; ')
    Add-Content $LogFile ("[$(Get-Date -Format HH:mm:ss)] " + ($t -join ' ; ')) -Encoding utf8
  }
}
exit 0
