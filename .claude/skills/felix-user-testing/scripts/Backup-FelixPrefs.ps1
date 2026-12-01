<#
.SYNOPSIS
  Back up Felix's per-user preferences before a QA run.
.DESCRIPTION
  Exports HKCU\Software\AssistantSuite\Felix (felix.reg) and the whole
  AssistantSuite key (assistantsuite.reg, which includes the add-in keys such
  as FelixWordInterface), copies %LOCALAPPDATA%\Felix\prefs and \html, and
  writes hashes.txt: whether each of the four parts existed, and the SHA-256 of
  every file. It changes nothing in the live profile.

  Close Felix, Word, Excel and PowerPoint first; it refuses to run otherwise.
  It builds and checks the backup in a '<BackupDir>.partial-*' folder and then
  renames it, so a failed backup never looks complete. If it's killed, that
  folder can be left behind. It's private, like a backup. It refuses registry
  values with line breaks (references/environment.md, "How the restore works"). -BackupDir must not
  exist. Use a private folder that cleanup tools leave alone: not %TEMP%, not
  the repository, and not %LOCALAPPDATA%\Felix, which the Felix 2.0 uninstaller
  deletes. Keep it until a restore from it has been verified (see
  "First use gate" in references/environment.md: until the gate passes, only a
  restore supervised by the user counts). A new backup can't replace an older
  one that is still waiting to be restored. A backup can hold credentials and
  the user's name: never share or commit it, and ask the user before deleting
  it.

  Check the present/absent line it prints every time. If a part that should
  exist is absent (if Felix has been used on this account, expect all four),
  stop and ask the user. Don't run anything else: a restore would remove that
  part.
.EXAMPLE
  Backup-FelixPrefs.ps1 -BackupDir $env:LOCALAPPDATA\FelixQA\s01\prefs-backup
#>
param([Parameter(Mandatory)][string]$BackupDir)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\lib\QACommon.ps1"
. "$PSScriptRoot\lib\SafetyChecks.ps1"
. "$PSScriptRoot\lib\LiveSystem.ps1"
. "$PSScriptRoot\lib\FelixPrefs.ps1"
New-FelixPrefsBackup -System ([LiveQASystem]::new((Join-Path $env:LOCALAPPDATA 'Felix'))) -LiveRoot (Join-Path $env:LOCALAPPDATA 'Felix') -BackupDir $BackupDir
