<#
.SYNOPSIS
  Restore (or just verify) Felix preferences saved by Backup-FelixPrefs.ps1.
.DESCRIPTION
  -Verify compares the live registry export and the live prefs/html files with
  the backup and changes nothing. Without -Verify it refuses to run while
  felix.exe is running, deletes and re-imports the registry key, and (when the
  backup has assistantsuite.reg) deletes the live AssistantSuite\*Interface add-in
  keys and re-imports the whole AssistantSuite export, removes the live prefs/html folders, copies the backed-up ones back, then verifies.
  Exits 1 if anything differs. Does not touch COM registration or Office.
.EXAMPLE
  Restore-FelixPrefs.ps1 -BackupDir $env:TEMP\felix-prefs-backup -Verify
#>
param([Parameter(Mandatory)][string]$BackupDir, [switch]$Verify)
$ErrorActionPreference = 'Stop'
$key = 'HKCU\Software\AssistantSuite\Felix'
$root = Join-Path $env:LOCALAPPDATA 'Felix'
$reg = Join-Path $BackupDir 'felix.reg'
$suite = Join-Path $BackupDir 'assistantsuite.reg'   # absent in backups made before 2026-11-30
if (-not (Test-Path $reg)) { throw "No felix.reg in '$BackupDir'." }

if (-not $Verify) {
    if (Get-Process felix -ErrorAction SilentlyContinue) { throw 'Felix is running; stop it first.' }
    if (Test-Path $suite) {
        Get-ChildItem 'HKCU:\Software\AssistantSuite' -ErrorAction SilentlyContinue | Where-Object PSChildName -like '*Interface' |
            ForEach-Object { & reg.exe delete ($_.Name) /f 2>$null | Out-Null }
        & reg.exe import $suite | Out-Null
        if ($LASTEXITCODE) { throw "reg import of AssistantSuite failed ($LASTEXITCODE)" }
    }
    & reg.exe delete $key /f 2>$null | Out-Null
    & reg.exe import $reg | Out-Null
    if ($LASTEXITCODE) { throw "reg import failed ($LASTEXITCODE)" }
    foreach ($sub in 'prefs', 'html') {
        $live = Join-Path $root $sub; $bak = Join-Path $BackupDir $sub
        if (Test-Path $live) { Remove-Item $live -Recurse -Force }
        if (Test-Path $bak) { Copy-Item $bak $live -Recurse }
    }
}

# Verify: registry export and every file hash against the backup.
$bad = @()
$tmp = Join-Path ([IO.Path]::GetTempPath()) ("felix-verify-{0}.reg" -f [guid]::NewGuid())
try {
    & reg.exe export $key $tmp /y | Out-Null
    if ((Get-FileHash $tmp).Hash -ne (Get-FileHash $reg).Hash) { $bad += 'registry export differs' }
    if (Test-Path $suite) {
        & reg.exe export 'HKCU\Software\AssistantSuite' $tmp /y | Out-Null
        if ((Get-FileHash $tmp).Hash -ne (Get-FileHash $suite).Hash) { $bad += 'AssistantSuite export differs (add-in interface keys?)' }
    }
} finally { Remove-Item $tmp -ErrorAction SilentlyContinue }
$expected = @{}
foreach ($l in Get-Content (Join-Path $BackupDir 'hashes.txt')) {
    $h, $rel = $l -split '  ', 2
    if ($rel -notin 'felix.reg', 'assistantsuite.reg') { $expected[$rel] = $h }
}
foreach ($rel in $expected.Keys) {
    $p = Join-Path $root $rel
    if (-not (Test-Path $p)) { $bad += "missing: $rel" }
    elseif ((Get-FileHash $p -Algorithm SHA256).Hash -ne $expected[$rel]) { $bad += "differs: $rel" }
}
foreach ($sub in 'prefs', 'html') {
    $d = Join-Path $root $sub
    if (Test-Path $d) {
        Get-ChildItem $d -Recurse -File | ForEach-Object {
            $rel = $_.FullName.Substring($root.TrimEnd('\').Length + 1)
            if (-not $expected.ContainsKey($rel)) { $bad += "extra: $rel" }
        }
    }
}
if ($bad) { $bad | ForEach-Object { "MISMATCH $_" }; exit 1 }
"OK: registry export$(if (Test-Path $suite) { ' (Felix and AssistantSuite)' }) and $($expected.Count) files match the backup (prefs/html only; the two .reg exports are compared separately)."
