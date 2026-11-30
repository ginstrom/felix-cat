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
  felix process runs (another session's Felix shares this profile),
  copies the file to
  %TEMP%\felix-qa-prefs-before\ first (not into prefs, which Restore-FelixPrefs
  checks), and prints old and new values. -PrefsFile points at a copy for a dry run. Unknown names are refused rather than added.
  Take the prefs backup (Backup-FelixPrefs.ps1) before the first change.
.EXAMPLE
  Set-FelixPref.ps1 -List
  Set-FelixPref.ps1 -Set 'properties_memory/min_score=70','properties_view/single_screen_matches=true'
#>
param(
    [switch]$List,
    [string[]]$Set,
    [string]$PrefsFile = (Join-Path $env:LOCALAPPDATA 'Felix\prefs\felix_prefs.fprefx')
)
$ErrorActionPreference = 'Stop'
$file = $PrefsFile
if (-not (Test-Path $file)) { throw "$file not found; Felix writes it at its first exit." }
[xml]$doc = Get-Content -Raw -Encoding utf8 $file

if ($List -or -not $Set) {
    foreach ($sec in $doc.DocumentElement.ChildNodes) {
        foreach ($n in $sec.ChildNodes) { if ($n.NodeType -eq 'Element' -and -not $n.SelectSingleNode('*')) { '{0}/{1} = {2}' -f $sec.Name, $n.Name, $n.InnerText } }
    }
    if (-not $Set) { exit 0 }
}

$live = [IO.Path]::GetFullPath($file) -eq [IO.Path]::GetFullPath((Join-Path $env:LOCALAPPDATA 'Felix\prefs\felix_prefs.fprefx'))
$running = if ($live) { @(Get-Process felix -ErrorAction SilentlyContinue) } else { @() }
if ($running) { throw "Felix is running ($(($running | ForEach-Object { "$($_.Id) $($_.Path)" }) -join '; ')); it would overwrite the file at exit. Stop your own Felix; leave another session's alone." }

# -File passes 'a,b' as one string; accept both forms.
$Set = @($Set | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })
foreach ($item in $Set) {
    if ($item -notmatch '^([^/=]+)/([^=]+)=(.*)$') { throw "Bad item '$item'; use section/name=value." }
    $node = $doc.DocumentElement.SelectSingleNode("$($Matches[1])/$($Matches[2])")
    if (-not $node) { throw "No $($Matches[1])/$($Matches[2]) in $file (see -List)." }
    "{0}/{1}: '{2}' -> '{3}'" -f $Matches[1], $Matches[2], $node.InnerText, $Matches[3]
    $node.InnerText = $Matches[3]
}
$keep = Join-Path $env:TEMP 'felix-qa-prefs-before'; New-Item -ItemType Directory -Force $keep | Out-Null
Copy-Item $file (Join-Path $keep ('felix_prefs.fprefx.{0:yyyyMMdd-HHmmss}' -f [datetime]::Now))
$settings = New-Object Xml.XmlWriterSettings; $settings.Indent = $true; $settings.IndentChars = "`t"; $settings.Encoding = New-Object Text.UTF8Encoding($false)
$w = [Xml.XmlWriter]::Create($file, $settings); try { $doc.Save($w) } finally { $w.Dispose() }
"Saved $file. Launch Felix and confirm one value in Tools > Preferences before relying on it."
