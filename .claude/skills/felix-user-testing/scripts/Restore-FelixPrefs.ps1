<#
.SYNOPSIS
  Restore (or just verify) Felix preferences saved by Backup-FelixPrefs.ps1.
.DESCRIPTION
  First use gate: don't run this without -Verify until the gate in
  references/environment.md ("First use gate") has passed. Until then, run only
  -Verify, report the differences and keep the backup. The only exceptions are
  the First use steps and recovery after a restore was interrupted, with the
  user supervising every step. -Verify is allowed. This script doesn't enforce
  the gate: without -Verify, it runs the full restore.

  Both modes check the whole backup first and stop if anything is wrong.

  -Verify compares the live registry keys and the prefs and html files with the
  backup. It changes nothing in the live profile.

  Without -Verify it refuses to run while Felix, Word, Excel or PowerPoint runs.
  It deletes only the Felix key and the *Interface keys directly under
  HKCU\Software\AssistantSuite, then imports the backup's keys. It refuses to
  start if other AssistantSuite keys differ from the backup. It replaces the
  prefs and html folders by renaming, checks the result and, if anything
  failed, puts the previous keys and folders back. If that happens, it prints
  what was put back and where the safety copies are.

  It removes a live folder or key that the backup doesn't have only if the
  backup records that it didn't exist. A backup in the older format, without
  those records, must have all four parts.

  Run it in the foreground with a long timeout: if PowerShell is killed,
  nothing is put back. Before it deletes any keys, it checks that the file it
  will import still holds the keys it read earlier. A rollback makes the same
  check with before.reg. It refuses registry values with line breaks.

  Exits 1 if anything differs or fails. Doesn't touch COM registration or Office.
.EXAMPLE
  Restore-FelixPrefs.ps1 -BackupDir $env:LOCALAPPDATA\FelixQA\s01\prefs-backup -Verify
#>
param([Parameter(Mandatory)][string]$BackupDir, [switch]$Verify)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\lib\QACommon.ps1"
. "$PSScriptRoot\lib\SafetyChecks.ps1"
. "$PSScriptRoot\lib\LiveSystem.ps1"
. "$PSScriptRoot\lib\FelixPrefs.ps1"
$r = Restore-FelixPrefsBackup -System ([LiveQASystem]::new((Join-Path $env:LOCALAPPDATA 'Felix'))) -LiveRoot (Join-Path $env:LOCALAPPDATA 'Felix') -BackupDir $BackupDir -TempRoot ([IO.Path]::GetTempPath()) -Verify:$Verify
$r.Lines
if (-not $r.Ok) { exit 1 }
exit 0
