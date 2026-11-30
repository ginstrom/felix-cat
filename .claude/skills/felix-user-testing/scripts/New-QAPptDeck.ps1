# New-QAPptDeck.ps1: build a synthetic PowerPoint deck by COM (attaches to a running PowerPoint or starts a hidden one that exits by itself). -Deck holds the slides; boxes are separated by '|'.
# A box may start with '@x,y:' (points) to place it; otherwise boxes stack top to bottom in creation order.
# A box starting with 'G:' joins the slide's group (all G: boxes on a slide are grouped after creation).
# Slides are separated by '||'. Example: -Deck 'One.|Two.||G:Alarm cleared.|G:The red motor starts.'
param([Parameter(Mandatory)][string]$Out, [Parameter(Mandatory)][string]$Deck)
$Slides = $Deck -split '\|\|'
$ErrorActionPreference = 'Stop'
$app = New-Object -ComObject PowerPoint.Application
$p = $app.Presentations.Add(0)   # msoFalse: no window
$layout = $p.SlideMaster.CustomLayouts.Item(7)  # Blank
$i = 0
foreach ($s in $Slides) {
  $i++
  $sl = $p.Slides.AddSlide($i, $layout)
  $y = 40; $g = @()
  foreach ($b in $s -split '\|') {
    $x = 60; $yy = $y
    if ($b -match '^@(\d+),(\d+):(.*)$') { $x = [int]$Matches[1]; $yy = [int]$Matches[2]; $b = $Matches[3] } else { $y += 110 }
    $grp = $false
    if ($b.StartsWith('G:')) { $grp = $true; $b = $b.Substring(2) }
    $sh = $sl.Shapes.AddTextbox(1, $x, $yy, 700, 60)
    $sh.TextFrame.TextRange.Text = $b
    $sh.TextFrame.TextRange.Font.Size = 24
    if ($grp) { $g += $sh.Name }
  }
  if ($g.Count -ge 2) { $null = $sl.Shapes.Range([object[]]$g).Group() }
}
$p.SaveAs($Out)
$p.Close()
[Runtime.InteropServices.Marshal]::FinalReleaseComObject($app) | Out-Null
"saved $Out"

