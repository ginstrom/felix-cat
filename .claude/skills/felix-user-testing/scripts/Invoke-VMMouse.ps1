<#
.SYNOPSIS
  Send absolute mouse input to a running VirtualBox VM through the COM API.
.DESCRIPTION
  VBoxManage has no mouse command, so this locks the VM (shared) and calls
  IMouse.PutMouseEventAbsolute. -X/-Y are guest pixels as seen in an image from
  `VBoxManage controlvm <vm> screenshotpng` (top-left pixel is 0,0 in the image).
  -Screenshot <path> saves a PNG after the action (and a short settle delay).
  -Delta for Scroll: positive is meant to scroll up and negative down. That
  hasn't been confirmed on a running VM: check the page, and use the other
  sign if it moves the wrong way.
.EXAMPLE
  Invoke-VMMouse.ps1 -VM <vm name> -X 640 -Y 400 -Action Click -Screenshot <scratch folder>\after.png
  Invoke-VMMouse.ps1 -VM <vm name> -X 100 -Y 100 -Action Drag -ToX 300 -ToY 220
  Invoke-VMMouse.ps1 -VM <vm name> -X 640 -Y 400 -Action Scroll -Delta -3
#>
param(
    [Parameter(Mandatory)][string]$VM,
    [Parameter(Mandatory)][int]$X,
    [Parameter(Mandatory)][int]$Y,
    [ValidateSet('Move', 'Click', 'DoubleClick', 'RightClick', 'Drag', 'Scroll')]
    [string]$Action = 'Click',
    [int]$ToX, [int]$ToY,
    [int]$Delta = 0,
    [string]$Screenshot
)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\lib\QACommon.ps1"
if ($Screenshot) { $Screenshot = Resolve-QAPath $Screenshot }

if ($Action -eq 'Drag' -and (-not $PSBoundParameters.ContainsKey('ToX') -or -not $PSBoundParameters.ContainsKey('ToY'))) {
    throw 'Drag needs -ToX and -ToY.'
}
if ($Action -eq 'Scroll' -and $Delta -eq 0) { throw 'Scroll needs a non-zero -Delta.' }

$vbox = Get-Command VBoxManage.exe -ErrorAction SilentlyContinue
$vboxPath = if ($vbox) { $vbox.Source } else { Join-Path $env:ProgramFiles 'Oracle\VirtualBox\VBoxManage.exe' }
if (-not (Test-Path $vboxPath)) { throw "VBoxManage.exe not found ($vboxPath)." }

$info = Invoke-NativeTool $vboxPath @('showvminfo', $VM, '--machinereadable')
if ($info.ExitCode -ne 0) { throw "Couldn't read the state of VM '$VM': $($info.Error.Trim())" }
if ($info.Output -notmatch '(?m)^VMState="running"') { throw "VM '$VM' is not running." }

function Save-Shot([string]$Path) {
    $dir = Split-Path -Parent $Path
    if (-not (Test-Path -LiteralPath $dir)) { New-Item -ItemType Directory -Path $dir | Out-Null }
    $shot = Invoke-NativeTool $vboxPath @('controlvm', $VM, 'screenshotpng', $Path)
    if ($shot.ExitCode -ne 0) { throw "screenshotpng failed for '$VM': $($shot.Error.Trim())" }
}

# Validate coordinates against the guest screen size (from a throwaway screenshot).
Add-Type -AssemblyName System.Drawing
$probe = Join-Path ([IO.Path]::GetTempPath()) ("vmmouse-" + [guid]::NewGuid().ToString('N') + '.png')
$img = $null
try {
    Save-Shot $probe
    $img = [System.Drawing.Image]::FromFile($probe)
    $w = $img.Width; $h = $img.Height
} finally {
    if ($img) { $img.Dispose() }
    try { [IO.File]::Delete($probe) } catch { Write-Warning "Couldn't remove the temporary screenshot '$probe': $_" }
}
$pts = @(, @($X, $Y)); if ($Action -eq 'Drag') { $pts += , @($ToX, $ToY) }
foreach ($p in $pts) {
    if ($p[0] -lt 0 -or $p[1] -lt 0 -or $p[0] -ge $w -or $p[1] -ge $h) {
        throw "Point ($($p[0]),$($p[1])) is outside the guest screen ${w}x${h}."
    }
}

$session = $null; $locked = $false
try {
    $vb = New-Object -ComObject VirtualBox.VirtualBox
    $machine = $vb.FindMachine($VM)
    $session = New-Object -ComObject VirtualBox.Session
    $machine.LockMachine($session, 1)   # 1 = shared lock
    $locked = $true
    $mouse = $session.Console.Mouse
    if (-not $mouse.AbsoluteSupported) {
        throw "Absolute mouse is not supported in '$VM' (needs Guest Additions or a USB tablet pointing device)."
    }
    # API coordinates are 1-based guest pixels; image coordinates are 0-based.
    function Pos([int]$px, [int]$py, [int]$dz, [int]$buttons) {
        $mouse.PutMouseEventAbsolute($px + 1, $py + 1, $dz, 0, $buttons)
    }
    function Press([int]$button) { Pos $X $Y 0 $button; Start-Sleep -Milliseconds 60; Pos $X $Y 0 0 }

    Pos $X $Y 0 0            # move first so the guest registers hover
    Start-Sleep -Milliseconds 60
    switch ($Action) {
        'Move'        { }
        'Click'       { Press 1 }
        'RightClick'  { Press 2 }
        'DoubleClick' { Press 1; Start-Sleep -Milliseconds 80; Press 1 }
        'Drag' {
            Pos $X $Y 0 1; Start-Sleep -Milliseconds 100
            $steps = 8
            for ($i = 1; $i -le $steps; $i++) {
                Pos ([int]($X + ($ToX - $X) * $i / $steps)) ([int]($Y + ($ToY - $Y) * $i / $steps)) 0 1
                Start-Sleep -Milliseconds 30
            }
            Start-Sleep -Milliseconds 60
            Pos $ToX $ToY 0 0
        }
        'Scroll' {
            # VirtualBox dz: positive = wheel down, so negate our "positive = up" Delta.
            $n = [Math]::Abs($Delta); $dz = if ($Delta -gt 0) { -1 } else { 1 }
            for ($i = 0; $i -lt $n; $i++) { Pos $X $Y $dz 0; Start-Sleep -Milliseconds 60 }
        }
    }
} finally {
    if ($locked) { try { $session.UnlockMachine() } catch { Write-Warning "Couldn't unlock VM '$VM': $_" } }
}

if ($Screenshot) {
    Start-Sleep -Milliseconds 400
    Save-Shot $Screenshot
    Write-Output "Screenshot: $Screenshot"
}
Write-Output "$Action at ($X,$Y) done on '$VM' (guest ${w}x${h})."
