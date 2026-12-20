# Wait for one condition instead of a fixed Start-Sleep. Dot-source
# QACommon.ps1, SafetyChecks.ps1 and then this file; it does nothing by itself.
# It only reads: it never starts, stops or sends input to a process.

# Titles of the boxes that a Debug assertion or an error raises. A wait for
# anything else stops when one opens, since nothing moves until it's answered.
$QAInterruptTitles = 'Microsoft Visual C++ Runtime Library', 'ERROR', 'Exception'

function Wait-QACondition {
    param([Parameter(Mandatory)]$System,
        [Parameter(Mandatory)][ValidateSet('Title', 'NoTitle', 'Exit', 'Idle', 'File')][string]$For,
        [string]$Text, [int]$ProcessId = 0, [string]$ProcessName = 'felix', [string]$Path,
        [ValidateRange(0, 600000)][int]$StableMs = 2000,
        [Parameter(Mandatory)][ValidateRange(1, 7200)][int]$TimeoutSec,
        [ValidateRange(1, 60000)][int]$PollMs = 250)
    $ErrorActionPreference = 'Stop'
    if ($For -in 'Title', 'NoTitle' -and -not "$Text".Trim()) { throw "-Text can't be blank: it would match every title." }
    if ($For -eq 'Exit' -and $ProcessId -le 0) { throw '-For Exit needs -ProcessId.' }
    if ($For -eq 'File') {
        if (-not $Path) { throw '-For File needs -Path.' }
        $Path = Resolve-QAPath $Path
    }
    if ($For -eq 'Idle' -and $ProcessId -le 0) {
        $found = @($System.ListProcesses(@($ProcessName)))
        if ($found.Count -ne 1) { throw "-For Idle needs -ProcessId: $($found.Count) '$ProcessName' processes are running." }
        $ProcessId = $found[0].Id
    }

    $sw = [Diagnostics.Stopwatch]::StartNew()
    $last = ''; $stableSince = $null; $interrupted = ''; $met = $false; $detail = ''
    while ($true) {
        switch ($For) {
            { $_ -in 'Title', 'NoTitle' } {
                $ids = if ($ProcessId -gt 0) { @($ProcessId) } else { @($System.ListProcesses(@($ProcessName)) | ForEach-Object Id) }
                $titles = @(foreach ($id in $ids) { $System.GetWindowTitles($id) })
                $last = $titles -join '; '
                # Plain text, so brackets and * aren't wildcards.
                $hits = @($titles | Where-Object { $_.IndexOf($Text, [StringComparison]::OrdinalIgnoreCase) -ge 0 })
                if ($For -eq 'Title' -and $hits) { $met = $true; $detail = $hits[0] }
                elseif ($For -eq 'NoTitle' -and -not $hits) { $met = $true; $detail = $last }
                elseif (-not ($QAInterruptTitles | Where-Object { Test-SameName $_ $Text })) {
                    $box = @($titles | Where-Object { $t = $_; $QAInterruptTitles | Where-Object { Test-SameName $_ $t } }) | Select-Object -First 1
                    if ($box) { $interrupted = $box }
                }
            }
            'Exit' {
                $p = @($System.ListProcesses(@($ProcessName)) | Where-Object Id -eq $ProcessId)
                if (-not $p) { $met = $true; $detail = "process $ProcessId is gone" }
            }
            'Idle' {
                $p = @($System.ListProcesses(@($ProcessName)) | Where-Object Id -eq $ProcessId)
                if (-not $p) { $interrupted = "process $ProcessId exited" }
                else {
                    $now = "$($p[0].CPU)"
                    if ($now -ne $last) { $last = $now; $stableSince = $sw.Elapsed.TotalMilliseconds }
                    elseif ($sw.Elapsed.TotalMilliseconds - $stableSince -ge $StableMs) { $met = $true; $detail = "CPU time $now s, unchanged for $StableMs ms" }
                }
            }
            'File' {
                $info = New-Object IO.FileInfo $Path
                if (-not $info.Exists) { $last = 'missing'; $stableSince = $null }
                else {
                    $now = "$($info.Length) bytes, written $($info.LastWriteTimeUtc.Ticks)"
                    if ($now -ne $last) { $last = $now; $stableSince = $sw.Elapsed.TotalMilliseconds }
                    if ($sw.Elapsed.TotalMilliseconds - $stableSince -ge $StableMs) { $met = $true; $detail = "$($info.Length) bytes" }
                }
            }
        }
        if ($met -or $interrupted -or $sw.Elapsed.TotalSeconds -ge $TimeoutSec) { break }
        $System.Wait($PollMs)
    }
    if (-not $met -and -not $detail) { $detail = if ($For -in 'Title', 'NoTitle') { "titles: $last" } else { "last seen: $last" } }
    [pscustomobject]@{ Met = $met; Seconds = [math]::Round($sw.Elapsed.TotalSeconds, 1); Detail = $detail; Interrupted = $interrupted }
}
