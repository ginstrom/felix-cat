<#
.SYNOPSIS
  Build a synthetic PowerPoint deck by COM.
.DESCRIPTION
  -Deck holds the slides, separated by '||', and the boxes on each slide,
  separated by '|'. Boxes stack from top to bottom unless one starts with
  '@x,y:' (points). All boxes on a slide that start with 'G:' are grouped.

  -Out must be a full path to a new .pptx file in an existing folder.

  The script never uses a PowerPoint that something else started. It refuses to
  run if PowerPoint is running. PowerPoint runs as one process, so if the user
  opens it just before the COM object is created, the script can attach to it.
  After creating the object, the script adds nothing unless there is exactly
  one PowerPoint process, it is hidden, and it has no open presentations. An
  app that is still starting could pass those checks. If the user opens
  PowerPoint later, they get the same process. Even then, the script closes
  only the presentation it added, and it never calls Quit() or stops a process.
  It says so if PowerPoint is still running at the end.

  If you need a deck while PowerPoint is open, edit the package of a saved deck
  instead (references/environment.md, "PowerPoint cases").
.EXAMPLE
  New-QAPptDeck.ps1 -Out <scratch folder>\deck.pptx -Deck 'One.|Two.||G:Alarm cleared.|G:The red motor starts.'
#>
param([Parameter(Mandatory)][string]$Out, [Parameter(Mandatory)][string]$Deck)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\lib\QACommon.ps1"
. "$PSScriptRoot\lib\SafetyChecks.ps1"
. "$PSScriptRoot\lib\LiveSystem.ps1"
. "$PSScriptRoot\lib\PptDeck.ps1"
New-QAPptDeck -System ([LiveQASystem]::new((Join-Path $env:LOCALAPPDATA 'Felix'))) -Out $Out -Deck $Deck
# Release the temporary COM wrappers that PowerShell makes itself.
[GC]::Collect(); [GC]::WaitForPendingFinalizers()
exit 0
