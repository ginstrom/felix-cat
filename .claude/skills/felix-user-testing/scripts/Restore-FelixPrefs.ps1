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
. "$PSScriptRoot\lib\QACommon.ps1"
. "$PSScriptRoot\lib\LiveSystem.ps1"
. "$PSScriptRoot\lib\FelixPrefs.ps1"
$r = Restore-FelixPrefsBackup -System ([LiveQASystem]::new()) -LiveRoot (Join-Path $env:LOCALAPPDATA 'Felix') -BackupDir $BackupDir -TempRoot ([IO.Path]::GetTempPath()) -Verify:$Verify
$r.Lines
if (-not $r.Ok) { exit 1 }
