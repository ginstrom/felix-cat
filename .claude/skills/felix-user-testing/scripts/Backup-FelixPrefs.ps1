<#
.SYNOPSIS
  Back up Felix's per-user preferences before a QA run.
.DESCRIPTION
  Exports HKCU\Software\AssistantSuite\Felix and the whole AssistantSuite key
  (assistantsuite.reg: the add-in keys FelixWordInterface, FelixExcelInterface,
  ... live there), copies %LOCALAPPDATA%\Felix\prefs and \html, and writes hashes.txt (SHA-256 of every copied file). Read-only
  against the live profile. Stop Felix first so the files are not mid-write.
  Restore with Restore-FelixPrefs.ps1 -BackupDir <same folder>.
.EXAMPLE
  Backup-FelixPrefs.ps1 -BackupDir $env:TEMP\felix-prefs-backup
#>
param([Parameter(Mandatory)][string]$BackupDir)
$ErrorActionPreference = 'Stop'
$key = 'HKCU\Software\AssistantSuite\Felix'
$root = Join-Path $env:LOCALAPPDATA 'Felix'
New-Item -ItemType Directory -Force $BackupDir | Out-Null
if ((Get-ChildItem $BackupDir -Force | Measure-Object).Count) { throw "BackupDir '$BackupDir' is not empty; use a new folder." }
& reg.exe export $key (Join-Path $BackupDir 'felix.reg') /y | Out-Null
if ($LASTEXITCODE) { throw "reg export failed ($LASTEXITCODE); is $key present?" }
& reg.exe export 'HKCU\Software\AssistantSuite' (Join-Path $BackupDir 'assistantsuite.reg') /y | Out-Null
if ($LASTEXITCODE) { throw "reg export of AssistantSuite failed ($LASTEXITCODE)" }
foreach ($sub in 'prefs', 'html') {
    $src = Join-Path $root $sub
    if (Test-Path $src) { Copy-Item $src (Join-Path $BackupDir $sub) -Recurse }
}
$lines = Get-ChildItem $BackupDir -Recurse -File | Where-Object Name -ne 'hashes.txt' | ForEach-Object {
    '{0}  {1}' -f (Get-FileHash $_.FullName -Algorithm SHA256).Hash, $_.FullName.Substring($BackupDir.TrimEnd('\').Length + 1)
}
$lines | Set-Content (Join-Path $BackupDir 'hashes.txt') -Encoding utf8
$n = ($lines | Measure-Object).Count
"Backed up $n files to $BackupDir ($($n - 2) prefs/html files plus felix.reg and assistantsuite.reg; Restore-FelixPrefs counts only the $($n - 2))"
