# Backup and restore of Felix's preferences. Dot-source it; it does nothing by
# itself. Every live path and the registry and process layer (-System, see
# LiveSystem.ps1) is a required argument, so nothing here can reach the live
# profile unless the caller passes it.
$FelixKey = 'HKCU\Software\AssistantSuite\Felix'
$SuiteKey = 'HKCU\Software\AssistantSuite'

function New-FelixPrefsBackup {
    param([Parameter(Mandatory)]$System, [Parameter(Mandatory)][string]$LiveRoot, [Parameter(Mandatory)][string]$BackupDir)
    $ErrorActionPreference = 'Stop'
    New-Item -ItemType Directory -Force $BackupDir | Out-Null
    if ((Get-ChildItem $BackupDir -Force | Measure-Object).Count) { throw "BackupDir '$BackupDir' is not empty; use a new folder." }
    $code = $System.ExportKey($FelixKey, (Join-Path $BackupDir 'felix.reg'))
    if ($code) { throw "reg export failed ($code); is $FelixKey present?" }
    $code = $System.ExportKey($SuiteKey, (Join-Path $BackupDir 'assistantsuite.reg'))
    if ($code) { throw "reg export of AssistantSuite failed ($code)" }
    foreach ($sub in 'prefs', 'html') {
        $src = Join-Path $LiveRoot $sub
        if (Test-Path $src) { $System.CopyTree($src, (Join-Path $BackupDir $sub)) }
    }
    $lines = Get-ChildItem $BackupDir -Recurse -File | Where-Object Name -ne 'hashes.txt' | ForEach-Object {
        '{0}  {1}' -f (Get-FileHash $_.FullName -Algorithm SHA256).Hash, $_.FullName.Substring($BackupDir.TrimEnd('\').Length + 1)
    }
    $lines | Set-Content (Join-Path $BackupDir 'hashes.txt') -Encoding utf8
    $n = ($lines | Measure-Object).Count
    "Backed up $n files to $BackupDir ($($n - 2) prefs/html files plus felix.reg and assistantsuite.reg; Restore-FelixPrefs counts only the $($n - 2))"
}

# Returns Ok and Lines (the text to print).
function Restore-FelixPrefsBackup {
    param([Parameter(Mandatory)]$System, [Parameter(Mandatory)][string]$LiveRoot, [Parameter(Mandatory)][string]$BackupDir,
        [Parameter(Mandatory)][string]$TempRoot, [switch]$Verify)
    $ErrorActionPreference = 'Stop'
    $reg = Join-Path $BackupDir 'felix.reg'
    $suite = Join-Path $BackupDir 'assistantsuite.reg'   # absent in backups made before 2026-11-30
    if (-not (Test-Path $reg)) { throw "No felix.reg in '$BackupDir'." }

    if (-not $Verify) {
        if ($System.ListProcesses(@('felix'))) { throw 'Felix is running; stop it first.' }
        if (Test-Path $suite) {
            $System.ListSubKeys($SuiteKey) | Where-Object { $_ -like '*Interface' } |
                ForEach-Object { [void]$System.DeleteKey("$SuiteKey\$_") }
            $code = $System.ImportFile($suite)
            if ($code) { throw "reg import of AssistantSuite failed ($code)" }
        }
        [void]$System.DeleteKey($FelixKey)
        $code = $System.ImportFile($reg)
        if ($code) { throw "reg import failed ($code)" }
        foreach ($sub in 'prefs', 'html') {
            $live = Join-Path $LiveRoot $sub; $bak = Join-Path $BackupDir $sub
            if (Test-Path $live) { $System.RemoveTree($live) }
            if (Test-Path $bak) { $System.CopyTree($bak, $live) }
        }
    }

    # Verify: registry export and every file hash against the backup.
    $bad = @()
    $tmp = Join-Path $TempRoot ("felix-verify-{0}.reg" -f [guid]::NewGuid())
    try {
        [void]$System.ExportKey($FelixKey, $tmp)
        if ((Get-FileHash $tmp).Hash -ne (Get-FileHash $reg).Hash) { $bad += 'registry export differs' }
        if (Test-Path $suite) {
            [void]$System.ExportKey($SuiteKey, $tmp)
            if ((Get-FileHash $tmp).Hash -ne (Get-FileHash $suite).Hash) { $bad += 'AssistantSuite export differs (add-in interface keys?)' }
        }
    } finally { Remove-Item $tmp -ErrorAction SilentlyContinue }
    $expected = @{}
    foreach ($l in Get-Content (Join-Path $BackupDir 'hashes.txt')) {
        $h, $rel = $l -split '  ', 2
        if ($rel -notin 'felix.reg', 'assistantsuite.reg') { $expected[$rel] = $h }
    }
    foreach ($rel in $expected.Keys) {
        $p = Join-Path $LiveRoot $rel
        if (-not (Test-Path $p)) { $bad += "missing: $rel" }
        elseif ((Get-FileHash $p -Algorithm SHA256).Hash -ne $expected[$rel]) { $bad += "differs: $rel" }
    }
    foreach ($sub in 'prefs', 'html') {
        $d = Join-Path $LiveRoot $sub
        if (Test-Path $d) {
            Get-ChildItem $d -Recurse -File | ForEach-Object {
                $rel = $_.FullName.Substring($LiveRoot.TrimEnd('\').Length + 1)
                if (-not $expected.ContainsKey($rel)) { $bad += "extra: $rel" }
            }
        }
    }
    if ($bad) { return [pscustomobject]@{ Ok = $false; Lines = @($bad | ForEach-Object { "MISMATCH $_" }) } }
    [pscustomobject]@{ Ok = $true; Lines = @("OK: registry export$(if (Test-Path $suite) { ' (Felix and AssistantSuite)' }) and $($expected.Count) files match the backup (prefs/html only; the two .reg exports are compared separately).") }
}
