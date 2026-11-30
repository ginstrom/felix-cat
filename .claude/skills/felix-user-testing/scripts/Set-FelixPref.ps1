<#
.SYNOPSIS
  Read or change Felix preferences in felix_prefs.fprefx while Felix is closed.
.DESCRIPTION
  Felix keeps most options in %LOCALAPPDATA%\Felix\prefs\felix_prefs.fprefx
  (the folder Backup-FelixPrefs.ps1 copies). It reads the file at startup and
  rewrites it at exit, so an edit made while any Felix runs is lost. Window
  placement, recent files, the UI language flag and the update-check state
  live in HKCU\Software\AssistantSuite\Felix instead.

  First use gate: don't use -Set on the live file until the gate in
  references/environment.md ("First use gate") has passed. Until then, change
  settings in Felix. -Set is allowed on a copy (-PrefsFile) with Felix closed,
  and in the First use steps, with the user supervising every one. -List is
  allowed. This script doesn't enforce the gate: if you use -Set, it runs.

  -List prints every <section>/<name> = value. -Set takes 'section/name=value'
  items (for example properties_memory/min_score=70). -Set always refuses while
  any felix process runs, whatever -PrefsFile is, because a path can't show
  whether a file is the live one. -List doesn't need Felix closed. For a dry
  run, give a copy as -PrefsFile. Felix must be closed for that too.

  -Set first copies the file to %LOCALAPPDATA%\FelixQA\prefs-before\ (not into
  prefs, which Restore-FelixPrefs.ps1 checks). It writes all the changes to one
  new file. Just before that replaces the old file, it checks the new file, the
  copy and the old file. Then it reads the result back, and prints the changes
  only if every check passes. After a failure, it puts nothing back. Its error
  says whether the file was not changed, has changed, is missing or can't be
  read, or was replaced and now differs. It also names the copy, and any new
  file still there. If the file is missing or can't be read, don't start
  Felix, and tell the user. If it has changed, check both files, and whether
  Felix is running, before doing anything else.

  If -Set is interrupted, look for felix_prefs.fprefx.new-* next to the file.
  If the preferences file itself is missing, that new file may be needed: tell
  the user, and don't delete it. It can hold credentials, so keep it private.

  Saving can change the XML declaration and how some characters are written,
  but not the values. Felix's handling of the result hasn't been tested.

  Values keep their commas and outer spaces. One string can hold several items,
  separated by a comma followed by the next section/name=, so a value can't
  contain that pattern. Felix reads a value of only spaces as empty. Unknown
  or repeated names, and lists such as properties_qc/qc_glosses, are refused.
  So is a file that isn't valid UTF-8, which Felix can write when user_name has
  non-ASCII characters: change those settings in Felix.

  -List and -Set never print the value of user_name or anything under
  credentials. Other values, such as file paths, can also be private, so check
  the output before sharing it. The copies in prefs-before and the session
  backups can hold credentials and the user's name: keep them private, and
  never share or commit them. They're needed until a restore has been verified.
  Nothing deletes them automatically; ask the user before deleting any.

  Take the prefs backup (Backup-FelixPrefs.ps1) before the first change. The
  -Set example below is only for after the First use gate has passed.
.EXAMPLE
  Set-FelixPref.ps1 -List
  Set-FelixPref.ps1 -Set 'properties_memory/min_score=70','properties_view/single_screen_matches=true'
#>
param(
    [switch]$List,
    [string[]]$Set,
    [string]$PrefsFile
)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\lib\QACommon.ps1"
. "$PSScriptRoot\lib\SafetyChecks.ps1"
. "$PSScriptRoot\lib\LiveSystem.ps1"
. "$PSScriptRoot\lib\PrefFile.ps1"
$file = if ($PrefsFile) { Resolve-QAPath $PrefsFile } else { Join-Path $env:LOCALAPPDATA 'Felix\prefs\felix_prefs.fprefx' }
if (-not (Test-Path -LiteralPath $file)) { throw "$file not found; Felix writes it at its first exit." }

if ($List -or -not $Set) { Get-FelixPref -PrefsFile $file }
if ($Set) {
    Set-FelixPref -System ([LiveQASystem]::new((Join-Path $env:LOCALAPPDATA 'Felix'))) -PrefsFile $file -KeepDir (Join-Path $env:LOCALAPPDATA 'FelixQA\prefs-before') -Set $Set
}
exit 0
