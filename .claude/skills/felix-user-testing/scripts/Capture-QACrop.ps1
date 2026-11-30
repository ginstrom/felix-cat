<#
.SYNOPSIS
  Save a cropped PNG of a screen rectangle (physical pixels). Creates the output folder if missing.
.EXAMPLE
  Capture-QACrop.ps1 -OutputPath evidence/MEM-002/attempt-01.png -Left 300 -Top 200 -Width 600 -Height 420
#>
param(
    [Parameter(Mandatory)][string]$OutputPath,
    [Parameter(Mandatory)][int]$Left,
    [Parameter(Mandatory)][int]$Top,
    [Parameter(Mandatory)][ValidateRange(1, 16384)][int]$Width,
    [Parameter(Mandatory)][ValidateRange(1, 16384)][int]$Height
)

$ErrorActionPreference = 'Stop'
# Resolve against the PowerShell location (.NET's current directory can differ) and create the folder.
$OutputPath = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputPath)
$dir = Split-Path -Parent $OutputPath
if ($dir -and -not (Test-Path $dir)) { New-Item -ItemType Directory -Force $dir | Out-Null }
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
