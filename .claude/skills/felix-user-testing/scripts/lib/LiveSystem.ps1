# The real registry, processes and folder moves. Only the script entry points
# dot-source this file. Tests never load it: they use tests/FakeSystem.ps1,
# which has the same methods. Dot-source QACommon.ps1 first.
class LiveQASystem {
    [string]$RegExe = (Join-Path ([Environment]::SystemDirectory) 'reg.exe')

    [object[]] ListProcesses([string[]]$Names) {
        return @(Get-Process -Name $Names -ErrorAction SilentlyContinue)
    }

    hidden [object] OpenKey([string]$Key) {
        if ($Key -notmatch '^HKCU\\Software\\AssistantSuite(\\|$)') { throw "Refusing to read registry key '$Key'." }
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
    [int] ExportKey([string]$Key, [string]$File) { return (Invoke-NativeTool $this.RegExe @('export', $Key, $File, '/y')) }
    [int] DeleteKey([string]$Key) { return (Invoke-NativeTool $this.RegExe @('delete', $Key, '/f')) }
    [int] ImportFile([string]$File) { return (Invoke-NativeTool $this.RegExe @('import', $File)) }

    [void] CopyTree([string]$From, [string]$To) { Copy-Item -LiteralPath $From -Destination $To -Recurse -Force -ErrorAction Stop }
    # A rename. Directory.Move refuses to cross volumes, so it never half-copies.
    [void] MoveFolder([string]$From, [string]$To) { [IO.Directory]::Move($From, $To) }
    [void] RemoveTree([string]$Path) { Remove-Item -LiteralPath $Path -Recurse -Force -ErrorAction Stop }
}
