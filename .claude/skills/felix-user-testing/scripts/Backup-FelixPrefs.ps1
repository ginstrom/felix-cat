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
. "$PSScriptRoot\lib\QACommon.ps1"
. "$PSScriptRoot\lib\LiveSystem.ps1"
. "$PSScriptRoot\lib\FelixPrefs.ps1"
New-FelixPrefsBackup -System ([LiveQASystem]::new()) -LiveRoot (Join-Path $env:LOCALAPPDATA 'Felix') -BackupDir $BackupDir
