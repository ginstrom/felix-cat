# Choose Felix processes and sweep up assertion boxes. Dot-source it; it does
# nothing by itself.

# The one Felix process to act on. With several running, the caller must
# choose, because the others may belong to another session.
function Select-FelixProcessId([int]$ProcessId, [object[]]$Running) {
    if ($ProcessId -gt 0) { return $ProcessId }
    $found = @($Running | Where-Object { $_ })
    if (-not $found) { throw 'No Felix process is running.' }
    if ($found.Count -gt 1) { throw "Several Felix processes are running; give -ProcessId: $(($found | ForEach-Object { "$($_.Id) $($_.Path)" }) -join '; ')" }
    $found[0].Id
}

# The Felix processes to read from: the one given, or all of them.
function Select-FelixProcessIdsToRead([int]$ProcessId, [object[]]$Running) {
    if ($ProcessId -gt 0) { return $ProcessId }
    $Running | Where-Object { $_ } | ForEach-Object Id
}

# -ListScript and -MoveScript are Set-QAWindow.ps1 and Move-QADialog.ps1. They
# run in this process: text from a child PowerShell goes through the console
# code page, which can lose non-ASCII characters.
function Invoke-AssertionSweep {
    param([Parameter(Mandatory)][int]$ProcessId, [Parameter(Mandatory)][string]$LogFile, [int]$X, [int]$Y,
        [Parameter(Mandatory)][string]$ListScript, [Parameter(Mandatory)][string]$MoveScript)
    $rows = @(& $ListScript -ProcessId $ProcessId -List)
    $rows
    foreach ($row in $rows) {
        if ($row -match "^(\d+)\s+'(Microsoft Visual C\+\+ Runtime Library|ERROR|Felix|Exception)'") {
            $handle, $title = $Matches[1], $Matches[2]
            $text = @(& $MoveScript -H $handle -X $X -Y $Y)
            "MOVED ${title}: " + (($text | Select-String 'atl|\.h|\.cpp|Line|Expression|rror|xception') -join ' ; ')
            Add-Content -LiteralPath $LogFile ("[$(Get-Date -Format HH:mm:ss)] " + ($text -join ' ; ')) -Encoding utf8
        }
    }
}
