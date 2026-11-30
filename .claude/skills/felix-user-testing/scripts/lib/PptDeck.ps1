# Build a PowerPoint deck by COM. Dot-source QACommon.ps1 and then this file;
# it does nothing by itself. -System is the process and COM layer.
function New-QAPptDeck {
    param([Parameter(Mandatory)]$System, [Parameter(Mandatory)][string]$Out, [Parameter(Mandatory)][string]$Deck)
    $ErrorActionPreference = 'Stop'
    $Slides = $Deck -split '\|\|'
    $app = $System.CreatePowerPoint()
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
    $System.ReleaseCom($app)
    "saved $Out"
}
