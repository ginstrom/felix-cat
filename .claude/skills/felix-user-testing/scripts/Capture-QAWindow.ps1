<#
.SYNOPSIS
  Save a PNG of one top-level window, found by exact or wildcard title.
.DESCRIPTION
  Reads the window rectangle and copies the screen in the same process, so the
  crop matches the window at any display scaling. Brings the window to the
  foreground first. Only test windows should be captured; check the PNG for
  unrelated content before using it as evidence.
.EXAMPLE
  powershell -NoProfile -ExecutionPolicy Bypass -File .claude/skills/felix-user-testing/scripts/Capture-QAWindow.ps1 -Title 'Exception' -OutputPath evidence/MEM-002/blank-translation.png
#>
param(
    [Parameter(Mandatory)][string]$Title,
    [Parameter(Mandatory)][string]$OutputPath,
    [int]$ProcessId = 0,
    [int]$Pad = 0
)

$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\lib\QACommon.ps1"
$OutputPath = Resolve-QAPath $OutputPath
Add-Type -AssemblyName System.Drawing
if (-not ('QAWin' -as [type])) {
    Add-Type @'
using System; using System.Text; using System.Runtime.InteropServices; using System.Collections.Generic;
public class QAWin {
  public delegate bool P(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumWindows(P p, IntPtr l);
  [DllImport("user32.dll")] public static extern int GetWindowThreadProcessId(IntPtr h, out int p);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [StructLayout(LayoutKind.Sequential)] public struct R { public int L, T, Rt, B; }
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out R r);
  public static List<KeyValuePair<IntPtr,string>> All() {
    var o = new List<KeyValuePair<IntPtr,string>>();
    EnumWindows((h, l) => { if (IsWindowVisible(h)) { var s = new StringBuilder(512); GetWindowText(h, s, 512);
      if (s.Length > 0) o.Add(new KeyValuePair<IntPtr,string>(h, s.ToString())); } return true; }, IntPtr.Zero);
    return o; }
}
'@
}

[void][QAWin]::SetProcessDPIAware()
$match = [QAWin]::All() | Where-Object {
    $_.Value -like $Title -and ($ProcessId -eq 0 -or $(
        $p = 0; [void][QAWin]::GetWindowThreadProcessId($_.Key, [ref]$p); $p -eq $ProcessId))
} | Select-Object -First 1
if (-not $match) { throw "No visible window titled '$Title'." }

[void][QAWin]::SetForegroundWindow($match.Key)
Start-Sleep -Milliseconds 400
$r = New-Object QAWin+R
[void][QAWin]::GetWindowRect($match.Key, [ref]$r)
$w = $r.Rt - $r.L + 2 * $Pad; $h = $r.B - $r.T + 2 * $Pad
$dir = Split-Path -Parent $OutputPath
if ($dir) { New-Item -ItemType Directory -Force $dir | Out-Null }
$bmp = [System.Drawing.Bitmap]::new($w, $h)
try {
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    try { $g.CopyFromScreen($r.L - $Pad, $r.T - $Pad, 0, 0, $bmp.Size) } finally { $g.Dispose() }
    $bmp.Save($OutputPath, [System.Drawing.Imaging.ImageFormat]::Png)
} finally { $bmp.Dispose() }
"Saved '$($match.Value)' ${w}x${h} to $OutputPath"
