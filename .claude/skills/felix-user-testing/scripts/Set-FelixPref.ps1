<#
.SYNOPSIS
  Read or change Felix preferences in felix_prefs.fprefx while Felix is closed.
.DESCRIPTION
  Felix keeps most options in %LOCALAPPDATA%\Felix\prefs\felix_prefs.fprefx
  (the folder Backup-FelixPrefs.ps1 copies). It reads the file at startup and
  rewrites it at exit, so an edit made while any Felix runs is lost. Window
  placement, recent files, the UI language flag and the update-check state
  live in HKCU\Software\AssistantSuite\Felix instead.

  -List prints every <section>/<name> = value. -Set takes 'section/name=value'
  items (for example properties_memory/min_score=70). It refuses while any
  felix process runs (another session's Felix shares this profile). It writes
  all the changes to one new file, checks that file exactly, and then replaces
  the old file with it. If anything fails before the replace, the old file isn't
  changed. It then reads the replaced file back, and prints the changes only if
  that check passes too. If that check fails, something else, such as Felix, may
  have just written the file. The script doesn't put the old copy back; its
  error names the copy. Check both files, and whether Felix is running, before
  doing anything else. The previous file is first copied to
  %LOCALAPPDATA%\FelixQA\prefs-before\ (not into prefs, which
  Restore-FelixPrefs.ps1 checks). -PrefsFile points at a copy for a dry run.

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

  Take the prefs backup (Backup-FelixPrefs.ps1) before the first change.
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
$live = Join-Path $env:LOCALAPPDATA 'Felix\prefs\felix_prefs.fprefx'
$file = if ($PrefsFile) { Resolve-QAPath $PrefsFile } else { $live }
if (-not (Test-Path -LiteralPath $file)) { throw "$file not found; Felix writes it at its first exit." }

if ($List -or -not $Set) { Get-FelixPref -PrefsFile $file }
if ($Set) {
    Set-FelixPref -System ([LiveQASystem]::new((Join-Path $env:LOCALAPPDATA 'Felix'))) -PrefsFile $file -LivePrefsFile $live -KeepDir (Join-Path $env:LOCALAPPDATA 'FelixQA\prefs-before') -Set $Set
}
exit 0
