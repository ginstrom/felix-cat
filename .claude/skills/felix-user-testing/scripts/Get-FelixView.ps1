<#
.SYNOPSIS
  Print what the Felix windows show, without screenshots: each window's title,
  status bar text and the visible text of its HTML view.
.DESCRIPTION
  Reads the view through WM_HTML_GETOBJECT (the Internet Explorer_Server child)
  and the status bar through UI Automation. Read-only: sends no input and does
  not change focus. Works while a modal dialog is open (the dialog is listed
  by title only). Use -Html to print the view's markup instead of its text
  (for example to see <SPAN class=nomatch> markup).
  It reads every Felix process, or only -ProcessId, and prints each one's ID
  and path first.
.EXAMPLE
  Get-FelixView.ps1
  Get-FelixView.ps1 -Title 'Memory*' -Max 10
  Exit code: 0 after reading the windows, 1 when no Felix is running.
#>
param([string]$Title = '*', [int]$Max = 40, [switch]$Html, [int]$ProcessId = 0)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\lib\SafetyChecks.ps1"
. "$PSScriptRoot\lib\FelixWindows.ps1"
if (-not ('FelixView' -as [type])) {
Add-Type @'
using System; using System.Text; using System.Runtime.InteropServices; using System.Collections.Generic;
public class FelixView {
  public delegate bool P(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumWindows(P p, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumChildWindows(IntPtr parent, P p, IntPtr l);
  [DllImport("user32.dll")] public static extern int GetWindowThreadProcessId(IntPtr h, out int p);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern uint RegisterWindowMessage(string s);
  [DllImport("user32.dll")] public static extern IntPtr SendMessageTimeout(IntPtr h, uint m, IntPtr w, IntPtr l, uint f, uint t, out IntPtr r);
  [DllImport("oleacc.dll")] public static extern int ObjectFromLresult(IntPtr l, ref Guid iid, IntPtr w, [MarshalAs(UnmanagedType.IDispatch)] out object o);
  public static string Text(IntPtr h){ var s=new StringBuilder(1024); GetWindowText(h,s,1024); return s.ToString(); }
  public static string Cls(IntPtr h){ var s=new StringBuilder(256); GetClassName(h,s,256); return s.ToString(); }
  public static List<IntPtr> Tops(int pid){ var o=new List<IntPtr>(); EnumWindows((h,l)=>{int p; GetWindowThreadProcessId(h,out p); if(p==pid && IsWindowVisible(h) && Text(h).Length>0) o.Add(h); return true;}, IntPtr.Zero); return o; }
  public static List<IntPtr> Kids(IntPtr parent){ var o=new List<IntPtr>(); EnumChildWindows(parent,(h,l)=>{o.Add(h);return true;},IntPtr.Zero); return o; }
  public static object Doc(IntPtr ie){ uint msg=RegisterWindowMessage("WM_HTML_GETOBJECT"); IntPtr r; SendMessageTimeout(ie,msg,IntPtr.Zero,IntPtr.Zero,2,5000,out r); if(r==IntPtr.Zero) return null; Guid g=new Guid("626FC520-A41E-11CF-A731-00A0C9082637"); object o; ObjectFromLresult(r,ref g,IntPtr.Zero,out o); return o; }
}
'@
}
Add-Type -AssemblyName UIAutomationClient
$all = @(Get-Process -ErrorAction Stop)
$ids = @(Select-FelixProcessIdsToRead $ProcessId @(Select-ProcessByName $all 'felix'))
$found = @($all | Where-Object { $_.Id -in $ids })
if (-not $found) { 'No Felix process is running.'; exit 1 }
foreach ($p in $found) {
"PROCESS $($p.Id) $($p.Path)"
foreach ($top in [FelixView]::Tops($p.Id)) {
    $t = [FelixView]::Text($top); if ($t -notlike $Title) { continue }
    "WINDOW '$t'"
    foreach ($k in [FelixView]::Kids($top)) {
        $c = [FelixView]::Cls($k)
        if ($c -eq 'msctls_statusbar32') { "  STATUS: '$([Windows.Automation.AutomationElement]::FromHandle($k).Current.Name)'" }
        if ($c -eq 'Internet Explorer_Server') {
            try { $body = ([FelixView]::Doc($k)).body; $txt = if ($Html) { $body.innerHTML } else { $body.innerText } } catch { $txt = "ERROR $($_.Exception.Message)" }
            "  VIEW:"
            (("$txt" -replace "`r", '') -split "`n" | Where-Object { $_.Trim() } | Select-Object -First $Max) | ForEach-Object { "    | $_" }
        }
    }
}
}
exit 0
