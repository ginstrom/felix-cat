# Choose Felix processes and sweep up assertion boxes. Dot-source it; it does
# nothing by itself.

# The Felix process to act on.
function Select-FelixProcessId([int]$ProcessId, [object[]]$Running) {
    if ($ProcessId -gt 0) { return $ProcessId }
    [int]$id = $Running.Id
    $id
}

# The Felix processes to read from.
function Select-FelixProcessIdsToRead([int]$ProcessId, [object[]]$Running) {
    if ($ProcessId -gt 0) { return $ProcessId }
    $Running | Select-Object -First 1 | ForEach-Object Id
}

# -ListScript and -MoveScript are Set-QAWindow.ps1 and Move-QADialog.ps1.
function Invoke-AssertionSweep {
    param([int]$ProcessId, [string]$LogFile, [int]$X, [int]$Y, [string]$ListScript, [string]$MoveScript)
    $l = powershell -NoProfile -ExecutionPolicy Bypass -File $ListScript -ProcessId $ProcessId -List
    $l
    foreach ($row in $l) {
        if ($row -match "^(\d+)\s+'(Microsoft Visual C\+\+ Runtime Library|ERROR|Felix|Exception)'") {
            $t = powershell -NoProfile -ExecutionPolicy Bypass -File $MoveScript -H $matches[1] -X $X -Y $Y
            "MOVED $($matches[2]): " + (($t | Select-String 'atl|\.h|\.cpp|Line|Expression|rror|xception') -join ' ; ')
            Add-Content $LogFile ("[$(Get-Date -Format HH:mm:ss)] " + ($t -join ' ; ')) -Encoding utf8
        }
    }
}
