<#
.SYNOPSIS
  Wait for one thing to happen, instead of a fixed Start-Sleep.
.DESCRIPTION
  Checks one condition every -PollMs until it holds or -TimeoutSec passes:

    Title    a visible window of the process has a title that contains -Text
    NoTitle  no visible window title contains -Text (a dialog has closed)
    Exit     process -ProcessId has exited
    Idle     the process's CPU time hasn't changed for -StableMs (a load or
             command has finished; a dialog waiting for input is idle too)
    File     -Path exists and its size and time haven't changed for -StableMs

  -Text is plain text: brackets and * have no special meaning, and case is
  ignored. Title and NoTitle read every process named -ProcessName (default
  felix) unless -ProcessId is given; use -ProcessName winword, excel or
  powerpnt for an Office host. Idle with no -ProcessId uses the only process
  of that name.

  A wait for anything other than an error box stops as soon as a window titled
  'Microsoft Visual C++ Runtime Library', 'ERROR' or 'Exception' opens, since
  nothing moves until it's answered: run Watch-QAAssertions.ps1 then.

  It only reads. It never starts, stops or sends input to a process.

  Prints one line. Exit codes: 0 the condition held, 124 timed out, 3 stopped
  early (an error box opened, or the process exited during Idle), 1 bad input.
.EXAMPLE
  Wait-QA.ps1 -For Title -Text 'big.tmx' -TimeoutSec 60
.EXAMPLE
  Wait-QA.ps1 -For Idle -ProcessId 1234 -StableMs 3000 -TimeoutSec 180
.EXAMPLE
  Wait-QA.ps1 -For File -Path $env:TEMP\felix-qa-s12\out.tmx -TimeoutSec 30
#>
param(
    [Parameter(Mandatory)][ValidateSet('Title', 'NoTitle', 'Exit', 'Idle', 'File')][string]$For,
    [string]$Text,
    [int]$ProcessId = 0,
    [string]$ProcessName = 'felix',
    [string]$Path,
    [ValidateRange(0, 600000)][int]$StableMs = 2000,
    [ValidateRange(1, 7200)][int]$TimeoutSec = 30
)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\lib\QACommon.ps1"
. "$PSScriptRoot\lib\SafetyChecks.ps1"
. "$PSScriptRoot\lib\LiveSystem.ps1"
. "$PSScriptRoot\lib\QAWait.ps1"
$r = Wait-QACondition -System ([LiveQASystem]::new((Join-Path $env:LOCALAPPDATA 'Felix'))) -For $For -Text $Text -ProcessId $ProcessId -ProcessName $ProcessName -Path $Path -StableMs $StableMs -TimeoutSec $TimeoutSec
if ($r.Met) { "met after $($r.Seconds)s: $($r.Detail)"; exit 0 }
if ($r.Interrupted) { "STOPPED after $($r.Seconds)s: $($r.Interrupted). $($r.Detail)"; exit 3 }
"TIMEOUT after $($r.Seconds)s waiting for $For. $($r.Detail)"
exit 124
