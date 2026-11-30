<#
.SYNOPSIS
  List, restore, move and focus top-level windows of a test process.
.DESCRIPTION
  Coordinates are physical screen pixels (the script is DPI-aware), the same
  space Capture-QAWindow.ps1 uses. Felix can start minimized at -32000,-32000;
  this restores it. Move test windows clear of always-on-top overlays before
  driving them with computer use.
  -ProcessId is optional only with -List (default: every felix.exe; prints
  nothing and exits 0 when none run). With -Width and
  -Height, it uses MoveWindow first. Without them, it doesn't. In either case,
  if the window isn't at -Left/-Top (Word and PowerPoint dialogs ignore
  MoveWindow), it uses SetWindowPos, topmost and then not topmost. The output
  gives the final position and says so when the window refused. A dialog's size cannot
  be changed. Give -Left and -Top together; they can be negative, for a display
  to the left of or above the primary one. To resize as well, give both -Width
  and -Height.
.EXAMPLE
  Set-QAWindow.ps1 -List
  Set-QAWindow.ps1 -ProcessId 1234 -List
  Set-QAWindow.ps1 -ProcessId 1234 -Title 'Memory*' -Left 60 -Top 60 -Width 950 -Height 700
#>
param(
    [ValidateRange(1, 2147483647)][int]$ProcessId,
    [string]$Title = '*',
    [switch]$List,
    [int]$Left, [int]$Top,
    [ValidateRange(1, 32767)][int]$Width, [ValidateRange(1, 32767)][int]$Height
)
$ErrorActionPreference = 'Stop'
# Any number can be a real position: a display to the left of or above the
# primary one has negative coordinates. So check which parameters were given.
$move = $PSBoundParameters.ContainsKey('Left')
$resize = $PSBoundParameters.ContainsKey('Width')
if ($move -ne $PSBoundParameters.ContainsKey('Top')) { throw 'Give -Left and -Top together.' }
if ($resize -ne $PSBoundParameters.ContainsKey('Height')) { throw 'Give -Width and -Height together.' }
if ($resize -and -not $move) { throw '-Width and -Height also need -Left and -Top.' }
if (-not ('QASet' -as [type])) {
    Add-Type @'
using System; using System.Text; using System.Runtime.InteropServices; using System.Collections.Generic;
public class QASet {
  public delegate bool P(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumWindows(P p, IntPtr l);
  [DllImport("user32.dll")] public static extern int GetWindowThreadProcessId(IntPtr h, out int p);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr h);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int c);
  [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr h, int x, int y, int w, int ht, bool r);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr a, int x, int y, int cx, int cy, uint f);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [StructLayout(LayoutKind.Sequential)] public struct R { public int L, T, Rt, B; }
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out R r);
  public static List<KeyValuePair<IntPtr,string>> Of(int pid) {
    var o = new List<KeyValuePair<IntPtr,string>>();
    EnumWindows((h, l) => { int p; GetWindowThreadProcessId(h, out p);
      if (p == pid && IsWindowVisible(h)) { var s = new StringBuilder(512); GetWindowText(h, s, 512);
        if (s.Length > 0) o.Add(new KeyValuePair<IntPtr,string>(h, s.ToString())); } return true; }, IntPtr.Zero);
    return o; }
}
'@
}
[void][QASet]::SetProcessDPIAware()
# Winuser.h: insert the window above (or below) all topmost windows, and keep
# the size, the position or the focus.
$HWND_TOPMOST = [IntPtr](-1); $HWND_NOTOPMOST = [IntPtr](-2)
$SWP_NOSIZE = 0x1; $SWP_NOMOVE = 0x2; $SWP_NOACTIVATE = 0x10
$SW_RESTORE = 9
if (-not $PSBoundParameters.ContainsKey('ProcessId')) {
    if (-not $List) { throw 'Give -ProcessId (it is optional only with -List).' }
    . "$PSScriptRoot\lib\SafetyChecks.ps1"
    $pids = @(Select-ProcessByName @(Get-Process -ErrorAction Stop) 'felix' | ForEach-Object Id)
} else { $pids = @($ProcessId) }
$wins = @($pids | ForEach-Object { [QASet]::Of($_) }) | Where-Object { $_.Value -like $Title }
foreach ($w in $wins) {
    if ($List) {
        $r = New-Object QASet+R; [void][QASet]::GetWindowRect($w.Key, [ref]$r)
        "{0}`t'{1}'`t{2},{3} {4}x{5}{6}" -f $w.Key, $w.Value, $r.L, $r.T, ($r.Rt - $r.L), ($r.B - $r.T), $(if ([QASet]::IsIconic($w.Key)) { ' (minimized)' } else { '' })
        continue
    }
    if ([QASet]::IsIconic($w.Key)) { [void][QASet]::ShowWindow($w.Key, $SW_RESTORE) }
    $note = ''
    if ($move) {
        if ($resize) { [void][QASet]::MoveWindow($w.Key, $Left, $Top, $Width, $Height, $true) }
        $r = New-Object QASet+R; [void][QASet]::GetWindowRect($w.Key, [ref]$r)
        if ([math]::Abs($r.L - $Left) -gt 2 -or [math]::Abs($r.T - $Top) -gt 2) {
            [void][QASet]::SetWindowPos($w.Key, $HWND_TOPMOST, $Left, $Top, 0, 0, ($SWP_NOSIZE -bor $SWP_NOACTIVATE))
            [void][QASet]::SetWindowPos($w.Key, $HWND_NOTOPMOST, 0, 0, 0, 0, ($SWP_NOMOVE -bor $SWP_NOSIZE -bor $SWP_NOACTIVATE))
            [void][QASet]::GetWindowRect($w.Key, [ref]$r)
        }
        $ok = ([math]::Abs($r.L - $Left) -le 2 -and [math]::Abs($r.T - $Top) -le 2)
        $note = " at $($r.L),$($r.T) $($r.Rt - $r.L)x$($r.B - $r.T)" + $(if ($ok) { '' } else { " (NOT at ${Left},${Top}: the window refused the move)" })
    }
    [void][QASet]::SetForegroundWindow($w.Key)
    "Placed '$($w.Value)'$note"
}
exit 0
