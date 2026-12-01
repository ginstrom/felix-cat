<#
.SYNOPSIS
  Time a large file load in a Release Felix, unattended.
.DESCRIPTION
  Starts Felix with -File on its command line and reads its window titles, with
  no input and no COM, until one contains -Expect. Then it stops the process it
  started, and no other. Run it with no Felix running and no unsaved work.

  -Expect is plain text: brackets and * have no special meaning, and case is
  ignored. It can't be blank. Choose text that isn't in a title before the load
  ends. A title match doesn't prove that the load finished: check Felix's log
  (<Out>.felix.log) or the status bar too. A .ftm load from the command line
  leaves the title as 'Memory [New]', so use the status bar for those. Check the
  listed windows too: if a prompt appeared, the run isn't valid.

  -Exe must be the full path to a file named Felix.exe. The default is the
  installed Felix. -File must exist. -Out must be a new file in an existing
  folder.
.EXAMPLE
  Measure-ReleaseLoad.ps1 -File <scratch folder>\big.tmx -Expect 'big.tmx' -Out <scratch folder>\result.txt
#>
param(
    [Parameter(Mandatory)][string]$File,
    [Parameter(Mandatory)][ValidateNotNullOrEmpty()][string]$Expect,
    [Parameter(Mandatory)][string]$Out,
    [string]$Exe = (Join-Path $env:ProgramFiles 'Felix\Felix.exe'),
    [ValidateRange(1, 86400)][int]$TimeoutSec = 900
)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\lib\QACommon.ps1"
. "$PSScriptRoot\lib\SafetyChecks.ps1"
. "$PSScriptRoot\lib\LiveSystem.ps1"
. "$PSScriptRoot\lib\ReleaseLoad.ps1"
Measure-ReleaseLoad -System ([LiveQASystem]::new((Join-Path $env:LOCALAPPDATA 'Felix'))) -Exe $Exe -LogFile (Join-Path $env:LOCALAPPDATA 'Felix\logs\felix.log') -File $File -Expect $Expect -Out $Out -TimeoutSec $TimeoutSec
