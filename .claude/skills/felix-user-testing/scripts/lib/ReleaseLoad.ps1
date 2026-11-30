# Time a file load in a Felix build. Dot-source QACommon.ps1 and then this
# file; it does nothing by itself. Every path and -System is a required argument.
function Measure-ReleaseLoad {
    param($System, [string]$Exe, [string]$LogFile, [string]$File, [string]$Expect, [string]$Out, [int]$TimeoutSec)
    $ErrorActionPreference = 'Stop'
    if ($System.ListProcesses(@('felix'))) { "ABORT: a Felix is already running" | Out-File -Encoding utf8 $Out; return }
    $ver = (Get-Item $Exe).VersionInfo.FileVersion
    $sw = [Diagnostics.Stopwatch]::StartNew()
    $p = $System.StartProgram($Exe, $File)
    $seen = @{}; $done = $false; $doneAt = $null
    while ($sw.Elapsed.TotalSeconds -lt $TimeoutSec) {
        $System.Wait(1000)
        if ($System.HasExited($p)) { break }
        foreach ($t in $System.GetWindowTitles($p.Id)) { if (-not $seen.ContainsKey($t)) { $seen[$t] = [int]$sw.Elapsed.TotalSeconds } ; if ($t -like "*$Expect*") { $done = $true } }
        if ($done) { $doneAt = $sw.Elapsed.TotalSeconds; break }
    }
    $res = [ordered]@{ exe = $Exe; version = $ver; file = $File; done = $done; seconds = $doneAt; timeout = $TimeoutSec; exited = $System.HasExited($p); windows = ($seen.GetEnumerator() | ForEach-Object { "$($_.Key) @ $($_.Value)s" }) -join '; ' }
    Copy-Item $LogFile ($Out + '.felix.log') -ErrorAction SilentlyContinue
    if (-not $System.HasExited($p)) { $System.StopStarted($p) }
    $res.GetEnumerator() | ForEach-Object { "$($_.Key): $($_.Value)" } | Out-File -Encoding utf8 $Out
    Get-Content $Out
}
