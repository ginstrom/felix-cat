param([Parameter(Mandatory=$true)][string]$Exe,
      [Parameter(Mandatory=$true)][string]$File,
      [int]$TimeoutSec = 600,
      [int]$PollMs = 20)

# Times an end-to-end GUI memory load (issue #28): starts Felix.exe with a
# memory on the command line and watches the main window until the status bar
# says the load is done ("...Done! Loaded N records"). Prints
# the milliseconds from process start to that point (Ms) and from the status
# bar first appearing to that point (LoadMs, which leaves out startup), then kills Felix (so it
# saves no preferences or history). No input is sent to the window.
#
#   powershell -ExecutionPolicy Bypass -File tools\perf\time-gui-load.ps1 -Exe Felix\Unicode_Release\Felix.exe -File C:\temp\felix-perf\mem_1000.ftm

Add-Type -TypeDefinition @"
using System; using System.Text; using System.Collections.Generic;
using System.Runtime.InteropServices;
public class FelixWin {
  delegate bool EnumProc(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc p, IntPtr l);
  [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr parent, EnumProc p, IntPtr l);
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern IntPtr SendMessageTimeout(IntPtr h, uint m, IntPtr w, IntPtr l, uint f, uint t, out IntPtr r);
  [DllImport("kernel32.dll")] static extern IntPtr OpenProcess(uint a, bool i, uint pid);
  [DllImport("kernel32.dll")] static extern IntPtr VirtualAllocEx(IntPtr p, IntPtr a, uint s, uint t, uint pr);
  [DllImport("kernel32.dll")] static extern bool VirtualFreeEx(IntPtr p, IntPtr a, uint s, uint t);
  [DllImport("kernel32.dll")] static extern bool ReadProcessMemory(IntPtr p, IntPtr a, byte[] b, int s, out IntPtr r);
  [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr h);
  // Text of every status bar pane in windows owned by pid, joined with " | ".
  public static string StatusText(uint pid) {
    var bars = new List<IntPtr>();
    EnumWindows((h, l) => {
      uint p; GetWindowThreadProcessId(h, out p);
      if (p == pid) EnumChildWindows(h, (c, l2) => {
        var cls = new StringBuilder(64); GetClassName(c, cls, 64);
        if (cls.ToString() == "msctls_statusbar32") bars.Add(c);
        return true; }, IntPtr.Zero);
      return true; }, IntPtr.Zero);
    var sb = new StringBuilder();
    IntPtr proc = OpenProcess(0x0038, false, pid); // VM_OPERATION|VM_READ|VM_WRITE
    if (proc == IntPtr.Zero) return "";
    IntPtr buf = VirtualAllocEx(proc, IntPtr.Zero, 4096, 0x3000, 0x04);
    foreach (var bar in bars) {
      IntPtr r;
      SendMessageTimeout(bar, 0x0406, IntPtr.Zero, IntPtr.Zero, 2, 200, out r); // SB_GETPARTS
      int parts = (int)r; if (parts > 8) parts = 8;
      for (int i = 0; i < parts; i++) {
        if (SendMessageTimeout(bar, 0x040D, (IntPtr)i, buf, 2, 200, out r) == IntPtr.Zero) continue; // SB_GETTEXTW
        byte[] b = new byte[2048]; IntPtr got;
        ReadProcessMemory(proc, buf, b, b.Length, out got);
        string s = Encoding.Unicode.GetString(b); int z = s.IndexOf('\0'); if (z >= 0) s = s.Substring(0, z);
        sb.Append(s).Append(" | ");
      }
    }
    VirtualFreeEx(proc, buf, 0, 0x8000); CloseHandle(proc);
    return sb.ToString();
  }
}
"@

$Exe = [IO.Path]::GetFullPath($Exe); $File = [IO.Path]::GetFullPath($File)
$sw = [Diagnostics.Stopwatch]::StartNew()
$p = Start-Process -FilePath $Exe -ArgumentList "`"$File`"" -PassThru -WorkingDirectory (Split-Path $Exe)
$done = $null; $first = $null; $last = ""; $cpu = $null
try {
    while ($sw.Elapsed.TotalSeconds -lt $TimeoutSec -and -not $p.HasExited) {
        $t = [FelixWin]::StatusText([uint32]$p.Id)
        if ($t -and $first -eq $null) { $first = $sw.ElapsedMilliseconds }
        if ($t -ne $last) { Write-Verbose ("{0,8:N0} ms  {1}" -f $sw.ElapsedMilliseconds, $t); $last = $t }
        if ($t -match 'Done!') { $done = $sw.ElapsedMilliseconds; break }
        Start-Sleep -Milliseconds $PollMs
    }
    if (-not $p.HasExited) { $cpu = $p.TotalProcessorTime.TotalMilliseconds }
}
finally {
    # Always kill the Felix this script started, even on Ctrl+C or an error.
    if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue }
}
[pscustomobject]@{ File = (Split-Path $File -Leaf); Ms = $done; LoadMs = $(if ($done) { $done - $first });  FelixCpuMs = [math]::Round($cpu); LastStatus = $last }
