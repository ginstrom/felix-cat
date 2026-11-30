# Helpers shared by the QA scripts. Dot-source it; it does nothing by itself.

# The full path for a relative or full path. .NET calls use the process's
# current directory, which can differ from the PowerShell location.
function Resolve-QAPath([Parameter(Mandatory)][string]$Path) {
    $provider = $null; $drive = $null
    $full = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Path, [ref]$provider, [ref]$drive)
    if ($provider.Name -ne 'FileSystem') { throw "'$Path' is not a file path." }
    $full = [IO.Path]::GetFullPath($full)
    if ($full.Length -gt 3) { $full = $full.TrimEnd('\') }
    $full
}

# Run a console program. Returns ExitCode, Output and Error. It doesn't use PowerShell's
# own redirection: in Windows PowerShell 5.1, '2>$null' with
# $ErrorActionPreference = 'Stop' throws as soon as the program writes to stderr.
function Invoke-NativeTool([Parameter(Mandatory)][string]$Exe, [string[]]$Arguments) {
    foreach ($a in $Arguments) { if ($a -match '"' -or $a -match '\\$') { throw "Can't pass '$a' safely to $Exe." } }
    $info = New-Object Diagnostics.ProcessStartInfo
    $info.FileName = $Exe
    $info.Arguments = ($Arguments | ForEach-Object { '"' + $_ + '"' }) -join ' '
    $info.UseShellExecute = $false
    $info.CreateNoWindow = $true
    $info.RedirectStandardOutput = $true
    $info.RedirectStandardError = $true
    $p = [Diagnostics.Process]::Start($info)
    try {
        $err = $p.StandardError.ReadToEndAsync()
        $text = $p.StandardOutput.ReadToEnd()
        $p.WaitForExit()
        [pscustomobject]@{ ExitCode = $p.ExitCode; Output = $text; Error = $err.Result }
    } finally { $p.Dispose() }
}
