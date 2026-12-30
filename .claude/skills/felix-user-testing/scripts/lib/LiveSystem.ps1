# The real registry, processes and folder moves. Only the script entry points
# dot-source this file. Tests never load it: they use tests/FakeSystem.ps1,
# which has the same methods. Dot-source QACommon.ps1 and SafetyChecks.ps1
# first. The checks it calls, and what they do and don't limit, are in
# SafetyChecks.ps1. The tests cover them through the fake.
class LiveQASystem {
    [string]$LiveRoot   # the live Felix folder, which RemoveTree must never touch
    [string]$RegExe = (Join-Path ([Environment]::SystemDirectory) 'reg.exe')

    LiveQASystem([string]$LiveRoot) { $this.LiveRoot = $LiveRoot }

    [object[]] ListProcesses([string[]]$Names) {
        # Ask for every process, not by name: asking for a name that isn't
        # running is an error, which would have to be ignored along with
        # real errors. Any error here stops the caller.
        return @(Select-ProcessByName @(Get-Process -ErrorAction Stop) $Names)
    }

    hidden [object] OpenKey([string]$Key) {
        if (-not "$Key\".StartsWith("HKCU\Software\AssistantSuite\", [StringComparison]::OrdinalIgnoreCase)) { throw "Refusing to read registry key '$Key'." }
        # Null means the key is missing. A key that can't be read throws.
        return [Microsoft.Win32.Registry]::CurrentUser.OpenSubKey($Key.Substring(5))
    }
    [bool] TestKey([string]$Key) {
        $k = $this.OpenKey($Key)
        if ($null -eq $k) { return $false }
        $k.Dispose()
        return $true
    }
    [string[]] ListSubKeys([string]$Key) {
        $k = $this.OpenKey($Key)
        if ($null -eq $k) { return @() }
        try { return $k.GetSubKeyNames() } finally { $k.Dispose() }
    }

    # These three return reg.exe's exit code, which the caller must check.
    [int] ExportKey([string]$Key, [string]$File) {
        Assert-ExportableKey $Key $File $this.LiveRoot
        return (Invoke-NativeTool $this.RegExe @('export', $Key, $File, '/y')).ExitCode
    }
    [int] DeleteKey([string]$Key) {
        Assert-DeletableKey $Key
        return (Invoke-NativeTool $this.RegExe @('delete', $Key, '/f')).ExitCode
    }
    [int] ImportFile([string]$File) {
        Assert-ImportableFile $File
        return (Invoke-NativeTool $this.RegExe @('import', $File)).ExitCode
    }

    [void] CopyTree([string]$From, [string]$To) {
        Assert-NewPath $To
        Copy-Item -LiteralPath $From -Destination $To -Recurse -Force -ErrorAction Stop
    }
    # A rename with no path limits of its own. Directory.Move refuses to cross volumes, so it never half-copies.
    [void] MoveFolder([string]$From, [string]$To) { [IO.Directory]::Move($From, $To) }
    # Replaces a file and keeps no copy. Both must be on the same volume. It can
    # fail partway, so the caller must check what is there.
    [void] ReplaceFile([string]$New, [string]$Target) { [IO.File]::Replace($New, $Target, [NullString]::Value) }
    [void] RemoveTree([string]$Path) {
        Assert-RemovableFolder $Path $this.LiveRoot
        Remove-Item -LiteralPath $Path -Recurse -Force -ErrorAction Stop
    }

    [object] CreatePowerPoint() { return (New-Object -ComObject PowerPoint.Application) }
    [void] ReleaseCom([object]$Object) { [void][Runtime.InteropServices.Marshal]::FinalReleaseComObject($Object) }

    # Process.Start's result keeps a handle to its process, so HasExited and
    # StopStarted can't act on another process that reuses its ID.
    # An empty -File starts the program with no arguments. It starts in the
    # program's own folder, as Explorer would.
    [object] StartProgram([string]$Exe, [string]$File) {
        $info = New-Object Diagnostics.ProcessStartInfo $Exe
        if ($File) { $info.Arguments = '"' + $File + '"' }
        $info.WorkingDirectory = Split-Path -Parent $Exe
        $info.UseShellExecute = $false
        return [Diagnostics.Process]::Start($info)
    }
    [bool] HasExited([object]$Process) { $Process.Refresh(); return $Process.HasExited }
    [void] StopStarted([object]$Process) { $Process.Kill() }
    [string[]] GetWindowTitles([int]$ProcessId) { return (Get-QAWindowTitle $ProcessId) }
    [void] Wait([int]$Milliseconds) { Start-Sleep -Milliseconds $Milliseconds }
}

# The titles of a process's visible top-level windows. Read-only.
function Get-QAWindowTitle([int]$ProcessId) {
    if (-not ('QATitles' -as [type])) {
        Add-Type @"
using System; using System.Text; using System.Runtime.InteropServices; using System.Collections.Generic;
public class QATitles {
  public delegate bool P(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumWindows(P p, IntPtr l);
  [DllImport("user32.dll")] public static extern int GetWindowThreadProcessId(IntPtr h, out int p);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  public static List<string> Of(int pid){ var o=new List<string>(); EnumWindows((h,l)=>{int p; GetWindowThreadProcessId(h,out p); if(p==pid && IsWindowVisible(h)){ var s=new StringBuilder(512); GetWindowText(h,s,512); if(s.Length>0) o.Add(s.ToString()); } return true;}, IntPtr.Zero); return o; }
}
"@
    }
    [QATitles]::Of($ProcessId)
}
