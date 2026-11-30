# New-QAPptDeck.ps1: build a synthetic PowerPoint deck by COM (attaches to a running PowerPoint or starts a hidden one that exits by itself). -Deck holds the slides; boxes are separated by '|'.
# A box may start with '@x,y:' (points) to place it; otherwise boxes stack top to bottom in creation order.
# A box starting with 'G:' joins the slide's group (all G: boxes on a slide are grouped after creation).
# Slides are separated by '||'. Example: -Deck 'One.|Two.||G:Alarm cleared.|G:The red motor starts.'
param([Parameter(Mandatory)][string]$Out, [Parameter(Mandatory)][string]$Deck)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\lib\QACommon.ps1"
. "$PSScriptRoot\lib\LiveSystem.ps1"
. "$PSScriptRoot\lib\PptDeck.ps1"
New-QAPptDeck -System ([LiveQASystem]::new()) -Out $Out -Deck $Deck
