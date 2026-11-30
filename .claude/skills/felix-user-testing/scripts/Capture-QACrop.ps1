<#
.SYNOPSIS
  Save a cropped PNG of a screen rectangle (physical pixels). Creates the output folder if missing.
.EXAMPLE
  powershell -NoProfile -ExecutionPolicy Bypass -File .claude/skills/felix-user-testing/scripts/Capture-QACrop.ps1 -OutputPath evidence/MEM-002/attempt-01.png -Left 300 -Top 200 -Width 600 -Height 420
#>
param(
    [Parameter(Mandatory)][string]$OutputPath,
    [Parameter(Mandatory)][int]$Left,
    [Parameter(Mandatory)][int]$Top,
    [Parameter(Mandatory)][ValidateRange(1, 16384)][int]$Width,
    [Parameter(Mandatory)][ValidateRange(1, 16384)][int]$Height
)

$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\lib\QACommon.ps1"
$OutputPath = Resolve-QAPath $OutputPath
$dir = Split-Path -Parent $OutputPath
if ($dir -and -not (Test-Path $dir)) { New-Item -ItemType Directory -Force $dir | Out-Null }
# Without this, Windows scales the coordinates and the crop is in the wrong
# place on a scaled display. It must be set before anything uses the screen,
# so run this script in a new process (powershell -File).
if (-not ('QACrop' -as [type])) {
    Add-Type 'using System.Runtime.InteropServices; public class QACrop { [DllImport("user32.dll")] public static extern bool SetProcessDPIAware(); }'
}
[void][QACrop]::SetProcessDPIAware()
Add-Type -AssemblyName System.Drawing
$bitmap = [System.Drawing.Bitmap]::new($Width, $Height)
try {
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    try {
        $graphics.CopyFromScreen($Left, $Top, 0, 0, $bitmap.Size)
        $bitmap.Save($OutputPath, [System.Drawing.Imaging.ImageFormat]::Png)
    } finally {
        $graphics.Dispose()
    }
} finally {
    $bitmap.Dispose()
}
"Saved $OutputPath"
exit 0
