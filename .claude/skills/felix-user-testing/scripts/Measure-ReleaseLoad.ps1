param([string]$File, [string]$Expect, [int]$TimeoutSec = 900, [string]$Out)
# Decision 5: time a large load in the installed Release Felix, unattended.
# Launches C:\Program Files\Felix\Felix.exe with $File on the command line, polls the
# process's top-level window titles (no input, no COM) until one contains $Expect,
# records any other window that appears (a prompt would make the run invalid), then stops Felix.
$ErrorActionPreference = 'Stop'
if (Get-Process felix -ErrorAction SilentlyContinue) { "ABORT: a Felix is already running" | Out-File -Encoding utf8 $Out; exit 2 }
Add-Type @'
using System; using System.Text; using System.Runtime.InteropServices; using System.Collections.Generic;
public class W5 {
  public delegate bool P(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumWindows(P p, IntPtr l);
  [DllImport("user32.dll")] public static extern int GetWindowThreadProcessId(IntPtr h, out int p);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  public static List<string> Titles(int pid){ var o=new List<string>(); EnumWindows((h,l)=>{int p; GetWindowThreadProcessId(h,out p); if(p==pid && IsWindowVisible(h)){ var s=new StringBuilder(512); GetWindowText(h,s,512); if(s.Length>0) o.Add(s.ToString()); } return true;}, IntPtr.Zero); return o; }
}
'@
$exe = 'C:\Program Files\Felix\Felix.exe'
$ver = (Get-Item $exe).VersionInfo.FileVersion
$sw = [Diagnostics.Stopwatch]::StartNew()
$p = Start-Process -FilePath $exe -ArgumentList ('"' + $File + '"') -PassThru
$seen = @{}; $done = $false; $doneAt = $null
while ($sw.Elapsed.TotalSeconds -lt $TimeoutSec) {
  Start-Sleep -Milliseconds 1000
  $p.Refresh(); if ($p.HasExited) { break }
  foreach ($t in [W5]::Titles($p.Id)) { if (-not $seen.ContainsKey($t)) { $seen[$t] = [int]$sw.Elapsed.TotalSeconds } ; if ($t -like "*$Expect*") { $done = $true } }
  if ($done) { $doneAt = $sw.Elapsed.TotalSeconds; break }
}
$res = [ordered]@{ exe = $exe; version = $ver; file = $File; done = $done; seconds = $doneAt; timeout = $TimeoutSec; exited = $p.HasExited; windows = ($seen.GetEnumerator() | % { "$($_.Key) @ $($_.Value)s" }) -join '; ' }
Copy-Item "$env:LOCALAPPDATA\Felix\logs\felix.log" ($Out + '.felix.log') -ErrorAction SilentlyContinue
if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force }
$res.GetEnumerator() | % { "$($_.Key): $($_.Value)" } | Out-File -Encoding utf8 $Out
Get-Content $Out
