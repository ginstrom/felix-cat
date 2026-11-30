# Build a PowerPoint deck by COM. Dot-source QACommon.ps1,
# SafetyChecks.ps1 and then this file; it does nothing by itself. -System is the process and COM layer.

# It must never use a PowerPoint that something else started. PowerPoint runs as
# one process, so creating the COM object attaches to it if it's already
# running. This refuses if PowerPoint is running, and checks the new object
# before adding anything to it. It never calls Quit() or stops a process.
function New-QAPptDeck {
    param([Parameter(Mandatory)]$System, [Parameter(Mandatory)][string]$Out, [Parameter(Mandatory)][string]$Deck)
    $ErrorActionPreference = 'Stop'
    if (-not (Test-FullPath $Out)) { throw "-Out must be a full path, not '$Out'." }
    $Out = [IO.Path]::GetFullPath($Out)
    if (-not (Test-SameName ([IO.Path]::GetExtension($Out)) '.pptx')) { throw "-Out must end in .pptx: '$Out'." }
    if (-not [IO.Directory]::Exists((Split-Path -Parent $Out))) { throw "The folder for '$Out' doesn't exist." }
    if (Test-Path -LiteralPath $Out) { throw "'$Out' exists; use a new name." }
    $running = @($System.ListProcesses(@('powerpnt')))
    if ($running) { throw "PowerPoint is running ($($running.Id -join ', ')). This script won't attach to it. Build decks before PowerPoint starts, or edit the package of a saved deck." }

    $com = New-Object Collections.ArrayList   # everything to release
    $p = $null; $failed = $true
    try {
        $app = $System.CreatePowerPoint(); [void]$com.Add($app)
        # Someone may have started PowerPoint since the first check.
        $open = $app.Presentations; [void]$com.Add($open)
        $mine = @($System.ListProcesses(@('powerpnt')))
        if ($mine.Count -ne 1 -or $app.Visible -ne 0 -or $open.Count -ne 0) {
            throw "This PowerPoint may belong to someone else ($($mine.Count) processes, Visible $($app.Visible), $($open.Count) presentations open). Nothing was added to it."
        }

        $p = $open.Add(0)   # msoFalse: no window
        [void]$com.Add($p)
        $master = $p.SlideMaster; [void]$com.Add($master)
        $layouts = $master.CustomLayouts; [void]$com.Add($layouts)
        $layout = $layouts.Item(7); [void]$com.Add($layout)   # Blank
        $slideList = $p.Slides; [void]$com.Add($slideList)
        $i = 0
        foreach ($s in $Deck -split '\|\|') {
            $i++
            $sl = $slideList.AddSlide($i, $layout); [void]$com.Add($sl)
            $shapes = $sl.Shapes; [void]$com.Add($shapes)
            $y = 40; $g = @()
            foreach ($b in $s -split '\|') {
                $x = 60; $yy = $y
                if ($b -match '^@(\d+),(\d+):(.*)$') { $x = [int]$Matches[1]; $yy = [int]$Matches[2]; $b = $Matches[3] } else { $y += 110 }
                $grp = $false
                if ($b.StartsWith('G:')) { $grp = $true; $b = $b.Substring(2) }
                $sh = $shapes.AddTextbox(1, $x, $yy, 700, 60); [void]$com.Add($sh)
                $frame = $sh.TextFrame; [void]$com.Add($frame)
                $text = $frame.TextRange; [void]$com.Add($text)
                $text.Text = $b
                $font = $text.Font; [void]$com.Add($font)
                $font.Size = 24
                if ($grp) { $g += $sh.Name }
            }
            if ($g.Count -ge 2) {
                $range = $shapes.Range([object[]]$g); [void]$com.Add($range)
                $group = $range.Group(); [void]$com.Add($group)
            }
        }
        [void]$p.SaveAs($Out)
        $failed = $false
    } finally {
        $closeError = ''
        # Close only the presentation this script added.
        if ($null -ne $p) { try { [void]$p.Close() } catch { $closeError = "Couldn't close the new presentation: $_" } }
        $com.Reverse()
        foreach ($o in $com) { try { $System.ReleaseCom($o) } catch { Write-Warning "Couldn't release a PowerPoint object: $_" } }
        $com.Clear()
        if ($closeError -and $failed) { Write-Warning $closeError }
    }
    if ($closeError) { throw $closeError }
    if (-not [IO.File]::Exists($Out)) { throw "PowerPoint didn't write '$Out'." }

    # A PowerPoint that COM started exits by itself soon after it is released.
    foreach ($try in 1..20) {
        $left = @($System.ListProcesses(@('powerpnt')))
        if (-not $left) { break }
        $System.Wait(500)
    }
    "saved $Out"
    if ($left) { "NOTE: PowerPoint is still running ($($left.Id -join ', ')). The user may have opened it since. Don't stop it; report it." }
}
