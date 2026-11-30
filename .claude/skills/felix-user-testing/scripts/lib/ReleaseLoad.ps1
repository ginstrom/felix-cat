# Time a file load in a Felix build. Dot-source QACommon.ps1,
# SafetyChecks.ps1 and then this file; it does nothing by itself. Every path and -System is a required argument.
function Measure-ReleaseLoad {
    param([Parameter(Mandatory)]$System, [Parameter(Mandatory)][string]$Exe, [Parameter(Mandatory)][string]$LogFile,
        [Parameter(Mandatory)][string]$File, [Parameter(Mandatory)][string]$Expect, [Parameter(Mandatory)][string]$Out,
        [Parameter(Mandatory)][ValidateRange(1, 86400)][int]$TimeoutSec)
    $ErrorActionPreference = 'Stop'
    if (-not $Expect.Trim()) { throw "-Expect can't be blank: it would match every title." }
    $File = Resolve-QAPath $File
    $Out = Resolve-QAPath $Out
    if (-not (Test-FullPath $Exe) -or -not (Test-SameName ([IO.Path]::GetFileName($Exe)) 'Felix.exe') -or -not [IO.File]::Exists($Exe)) {
        throw "-Exe must be the full path to Felix.exe, and the file must exist: '$Exe'."
    }
    if (-not [IO.File]::Exists($File)) { throw "'$File' doesn't exist." }
    if (-not [IO.Directory]::Exists((Split-Path -Parent $Out))) { throw "The folder for '$Out' doesn't exist." }
    foreach ($path in $Out, "$Out.felix.log") { if (Test-Path -LiteralPath $path) { throw "'$path' exists; use a new name." } }
    $running = @($System.ListProcesses(@('felix')))
    if ($running) { throw "Felix is already running ($($running.Id -join ', '))." }

    $ver = (Get-Item -LiteralPath $Exe).VersionInfo.FileVersion
    $seen = [ordered]@{}; $matchedAt = $null; $exited = $false; $stopProblem = ''
    $sw = [Diagnostics.Stopwatch]::StartNew()
    $p = $System.StartProgram($Exe, $File)
    try {
        while ($null -eq $matchedAt -and $sw.Elapsed.TotalSeconds -lt $TimeoutSec) {
            $System.Wait(1000)
            if ($System.HasExited($p)) { $exited = $true; break }
            foreach ($t in $System.GetWindowTitles($p.Id)) {
                if (-not $seen.Contains($t)) { $seen[$t] = [int]$sw.Elapsed.TotalSeconds }
                # Plain text, so brackets and * aren't wildcards.
                if ($t.IndexOf($Expect, [StringComparison]::OrdinalIgnoreCase) -ge 0) { $matchedAt = $sw.Elapsed.TotalSeconds }
            }
        }
        if ([IO.File]::Exists($LogFile)) { Copy-Item -LiteralPath $LogFile -Destination "$Out.felix.log" -ErrorAction Continue }
    } finally {
        # Stops the process started above, and no other.
        # A failure here must not hide the result or an earlier error.
        try { if (-not $System.HasExited($p)) { $System.StopStarted($p) } }
        catch {
            $stopProblem = "couldn't stop the Felix this script started (process $($p.Id)). Tell the user: $_"
            Write-Warning $stopProblem
        }
    }
    $res = [ordered]@{
        exe = $Exe; version = $ver; file = $File; expected = $Expect; titleMatched = $null -ne $matchedAt; seconds = $matchedAt
        timeout = $TimeoutSec; exited = $exited; windows = @($seen.get_Keys() | ForEach-Object { "$_ @ $($seen[$_])s" }) -join '; '
    }
    $lines = @($res.Keys | ForEach-Object { "${_}: $($res[$_])" })
    if ($stopProblem) { $lines += "NOTE: $stopProblem" }
    $lines | Out-File -LiteralPath $Out -Encoding utf8
    $lines
}
