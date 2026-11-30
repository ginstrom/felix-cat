# Backup and restore of Felix's preferences. Dot-source QACommon.ps1 and then
# this file; it does nothing by itself. Every live path and the registry and
# process layer (-System, see LiveSystem.ps1) is a required argument, so nothing
# here can reach the live profile unless the caller passes it.
#
# Scope: the prefs and html folders, the Felix key, and the *Interface keys
# directly under AssistantSuite. Nothing else is deleted or changed.
$FelixKey = 'HKCU\Software\AssistantSuite\Felix'
$SuiteKey = 'HKCU\Software\AssistantSuite'
$PrefsFolders = 'prefs', 'html'
$RegFiles = 'felix.reg', 'assistantsuite.reg'
$SafetyPrefix = 'Felix-qa-restore-'

function Assert-NothingRunning($System) {
    $found = @($System.ListProcesses(@('felix', 'winword', 'excel', 'powerpnt')))
    if ($found) { throw "Felix, Word, Excel and PowerPoint must be closed first. Running: $(($found | ForEach-Object { "$($_.Name) ($($_.Id))" }) -join ', ')." }
}

function Assert-SeparateFolders([string]$LiveRoot, [string]$BackupDir) {
    if ("$BackupDir\".StartsWith("$LiveRoot\", 'OrdinalIgnoreCase') -or "$LiveRoot\".StartsWith("$BackupDir\", 'OrdinalIgnoreCase')) {
        throw "The backup folder '$BackupDir' and the live Felix folder '$LiveRoot' can't be inside each other."
    }
}

# The safety folders that unfinished restores left next to the live folder.
function Get-SafetyFolder([string]$LiveRoot) {
    $parent = Split-Path $LiveRoot
    if ([IO.Directory]::Exists($parent)) { [IO.Directory]::GetDirectories($parent, "$SafetyPrefix*") }
}

# Every file under a folder: relative path -> SHA-256. Refuses links, which
# could lead outside the folder. Empty subfolders aren't recorded.
function Get-FolderFiles([string]$Folder) {
    $files = @{}
    $todo = New-Object Collections.Stack
    $root = New-Object IO.DirectoryInfo $Folder
    $todo.Push($root)
    while ($todo.Count) {
        $dir = $todo.Pop()
        if ($dir.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "'$($dir.FullName)' is a link; not supported." }
        foreach ($item in $dir.GetFileSystemInfos()) {
            if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "'$($item.FullName)' is a link; not supported." }
            if ($item -is [IO.DirectoryInfo]) { $todo.Push($item) }
            else { $files[$item.FullName.Substring($root.FullName.TrimEnd('\').Length + 1)] = (Get-FileHash -LiteralPath $item.FullName -Algorithm SHA256 -ErrorAction Stop).Hash }
        }
    }
    $files
}

# prefs and html under a root: folder name -> its files, or null if the folder doesn't exist.
function Get-PrefsFolders([string]$Root) {
    $out = @{}
    foreach ($sub in $PrefsFolders) {
        $dir = Join-Path $Root $sub
        if ([IO.File]::Exists($dir)) { throw "'$dir' is a file, not a folder." }
        $out[$sub] = if ([IO.Directory]::Exists($dir)) { Get-FolderFiles $dir } else { $null }
    }
    $out
}

function Compare-PrefsFolder([string]$Name, $Expected, $Actual) {
    if ($null -eq $Expected) { if ($null -ne $Actual) { "folder should not exist: $Name" }; return }
    if ($null -eq $Actual) { "folder is missing: $Name"; return }
    foreach ($f in $Expected.Keys) {
        if (-not $Actual.ContainsKey($f)) { "missing: $Name\$f" }
        elseif ($Actual[$f] -ne $Expected[$f]) { "differs: $Name\$f" }
    }
    foreach ($f in $Actual.Keys) { if (-not $Expected.ContainsKey($f)) { "extra: $Name\$f" } }
}

# Read a reg.exe export: key (HKCU\...) -> its text. Throws unless every key is
# the root key or below it. A deletion line ([-...]) is refused too.
function Read-RegFile([string]$File, [string]$RootKey) {
    $bytes = [IO.File]::ReadAllBytes($File)
    if ($bytes.Length -lt 4 -or $bytes[0] -ne 0xFF -or $bytes[1] -ne 0xFE) { throw "'$File' is empty or is not a registry export." }
    $lines = [Text.Encoding]::Unicode.GetString($bytes, 2, $bytes.Length - 2) -split "`r?`n"
    if ($lines[0] -cne 'Windows Registry Editor Version 5.00') { throw "'$File' is not a registry export." }
    $keys = @{}; $key = $null
    foreach ($line in $lines[1..($lines.Count - 1)]) {
        if ($line -match '^\s*\[') {
            if ($line -notmatch '^\[HKEY_CURRENT_USER(\\.+)\]$') { throw "Unexpected line in '$File': $line" }
            $key = 'HKCU' + $Matches[1]
            if (-not "$key\".StartsWith("$RootKey\", 'OrdinalIgnoreCase')) { throw "Unexpected registry key in '$File': $key" }
            if ($keys.ContainsKey($key)) { throw "Registry key listed twice in '$File': $key" }
            $keys[$key] = ''
        } elseif ($line) {
            if (-not $key) { throw "Unexpected line in '$File': $line" }
            $keys[$key] += "$line`n"
        }
    }
    if (-not $keys.ContainsKey($RootKey)) { throw "'$File' doesn't contain $RootKey." }
    $keys
}

# The keys that differ. An AssistantSuite key with no values counts as missing,
# because a restore never deletes that key itself.
function Compare-RegKeys($Expected, $Actual) {
    foreach ($key in @($Expected.Keys) + @($Actual.Keys | Where-Object { -not $Expected.ContainsKey($_) })) {
        if ($key -eq $SuiteKey -and -not $Expected[$key] -and -not $Actual[$key]) { continue }
        if (-not $Expected.ContainsKey($key) -or -not $Actual.ContainsKey($key) -or $Expected[$key] -cne $Actual[$key]) { $key }
    }
}

function Test-KeyInScope([string]$Key) { $Key -match '^HKCU\\Software\\AssistantSuite\\(Felix|[^\\]*Interface)(\\|$)' }

# The live AssistantSuite key, exported to a file (no file if the key is missing).
function Export-LiveKeys($System, [string]$File) {
    if (-not $System.TestKey($SuiteKey)) { return @{} }
    $code = $System.ExportKey($SuiteKey, $File)
    if ($code) { throw "reg export of $SuiteKey failed ($code)." }
    Read-RegFile $File $SuiteKey
}

# Check a whole backup and return what it holds. Throws if anything is wrong.
#
# hashes.txt starts with '# felix-prefs-backup 2' and a '# <part> present' or
# '# <part> absent' line for each part, lists '<SHA-256>  <path>' for every
# file, and ends with '# end <file count>'. The older format has only the file
# lines, so it can't tell a folder that never existed from a lost one. An
# older backup is accepted only if it has all four parts.
function Read-FelixPrefsBackup([string]$BackupDir) {
    $manifest = Join-Path $BackupDir 'hashes.txt'
    if (-not [IO.File]::Exists($manifest)) { throw "No hashes.txt in '$BackupDir': the backup is incomplete." }
    $lines = @([IO.File]::ReadAllLines($manifest) | Where-Object { $_ })
    if (-not $lines) { throw "'$manifest' is empty: the backup is incomplete." }
    $parts = $RegFiles + $PrefsFolders

    $has = @{}
    $new = $lines[0] -eq '# felix-prefs-backup 2'
    if ($new) {
        if ($lines.Count -lt 6 -or $lines[-1] -notmatch '^# end (\d+)$') { throw "'$manifest' is cut short: the backup is incomplete." }
        $count = [int]$Matches[1]
        for ($i = 0; $i -lt 4; $i++) {
            if ($lines[$i + 1] -notmatch "^# $([regex]::Escape($parts[$i])) (present|absent)$") { throw "Bad line in '$manifest': $($lines[$i + 1])" }
            $has[$parts[$i]] = $Matches[1] -eq 'present'
        }
        $lines = @($lines | Select-Object -Skip 5 | Select-Object -SkipLast 1)
        if ($lines.Count -ne $count) { throw "'$manifest' should list $count files but lists $($lines.Count)." }
    }

    $listed = @{}
    foreach ($line in $lines) {
        if ($line -notmatch '^([0-9A-Fa-f]{64})  (felix\.reg|assistantsuite\.reg|(?:prefs|html)\\.+)$') { throw "Bad line in '$manifest': $line" }
        $hash, $rel = $Matches[1], $Matches[2]
        foreach ($part in $rel -split '\\') {
            if ($part -match '^$|[<>:"/|?*\x00-\x1f]|[. ]$') { throw "Unsafe path in '$manifest': $rel" }
        }
        if ($listed.ContainsKey($rel)) { throw "Path listed twice in '$manifest': $rel" }
        $listed[$rel] = $hash
    }
    if (-not $new) {
        foreach ($part in $parts) {
            $has[$part] = @($listed.Keys | Where-Object { ($_ -split '\\')[0] -eq $part }).Count -gt 0
            if (-not $has[$part]) { throw "This backup is in the older format and has no $part, which may have been lost. It can't be restored safely." }
        }
    }

    $actual = Get-FolderFiles $BackupDir
    $actual.Remove('hashes.txt')
    foreach ($rel in $listed.Keys) {
        if (-not $actual.ContainsKey($rel)) { throw "Missing from the backup: $rel" }
        if ($actual[$rel] -ne $listed[$rel]) { throw "Changed in the backup: $rel" }
    }
    foreach ($rel in $actual.Keys) { if (-not $listed.ContainsKey($rel)) { throw "Not listed in '$manifest': $rel" } }
    foreach ($part in $RegFiles) { if ($has[$part] -ne $listed.ContainsKey($part)) { throw "The backup's record of $part is wrong." } }
    $folders = Get-PrefsFolders $BackupDir
    foreach ($part in $PrefsFolders) { if ($has[$part] -ne ($null -ne $folders[$part])) { throw "The backup's record of the $part folder is wrong." } }

    $keys = if ($has['assistantsuite.reg']) { Read-RegFile (Join-Path $BackupDir 'assistantsuite.reg') $SuiteKey } else { @{} }
    $felix = if ($has['felix.reg']) { Read-RegFile (Join-Path $BackupDir 'felix.reg') $FelixKey } else { @{} }
    # assistantsuite.reg includes the Felix key, so the two must agree.
    $inSuite = @{}
    foreach ($key in $keys.Keys) { if ("$key\".StartsWith("$FelixKey\", 'OrdinalIgnoreCase')) { $inSuite[$key] = $keys[$key] } }
    $diff = @(Compare-RegKeys $felix $inSuite)
    if ($diff) { throw "felix.reg and assistantsuite.reg don't agree: $($diff -join ', ')" }

    [pscustomobject]@{ Has = $has; Folders = $folders; Keys = $keys; FileCount = @($listed.Keys | Where-Object { $_ -notin $RegFiles }).Count }
}

function New-FelixPrefsBackup {
    param([Parameter(Mandatory)]$System, [Parameter(Mandatory)][string]$LiveRoot, [Parameter(Mandatory)][string]$BackupDir)
    $ErrorActionPreference = 'Stop'
    $LiveRoot = Resolve-QAPath $LiveRoot
    $BackupDir = Resolve-QAPath $BackupDir
    Assert-SeparateFolders $LiveRoot $BackupDir
    if (Test-Path -LiteralPath $BackupDir) { throw "'$BackupDir' already exists; use a new folder." }
    $left = @(Get-SafetyFolder $LiveRoot)
    if ($left) { throw "A restore left a safety copy, so the live profile may be incomplete: $($left -join ', '). Check it and remove it first." }
    Assert-NothingRunning $System

    # Build the backup under another name, and rename it only once it's checked.
    $partial = "$BackupDir.partial-" + [guid]::NewGuid().ToString('N').Substring(0, 8)
    try {
        [void][IO.Directory]::CreateDirectory($partial)
        $before = Get-PrefsFolders $LiveRoot
        $has = @{}
        foreach ($export in @('felix.reg', $FelixKey), @('assistantsuite.reg', $SuiteKey)) {
            $name, $key = $export
            $has[$name] = $System.TestKey($key)
            if ($has[$name]) {
                $code = $System.ExportKey($key, (Join-Path $partial $name))
                if ($code) { throw "reg export of $key failed ($code)." }
            }
        }
        foreach ($sub in $PrefsFolders) {
            $has[$sub] = $null -ne $before[$sub]
            if ($has[$sub]) { $System.CopyTree((Join-Path $LiveRoot $sub), (Join-Path $partial $sub)) }
        }
        $copied = Get-PrefsFolders $partial
        $after = Get-PrefsFolders $LiveRoot
        $bad = @(foreach ($sub in $PrefsFolders) {
                Compare-PrefsFolder $sub $before[$sub] $copied[$sub]
                Compare-PrefsFolder $sub $before[$sub] $after[$sub]
            })
        if ($bad) { throw "The live files changed during the backup, or the copy is wrong: $($bad -join '; ')" }

        $files = Get-FolderFiles $partial
        $lines = @('# felix-prefs-backup 2')
        $lines += $RegFiles + $PrefsFolders | ForEach-Object { "# $_ " + $(if ($has[$_]) { 'present' } else { 'absent' }) }
        $lines += $files.Keys | Sort-Object | ForEach-Object { "$($files[$_])  $_" }
        $lines += "# end $($files.Count)"
        [IO.File]::WriteAllLines((Join-Path $partial 'hashes.txt'), [string[]]$lines)
        $result = Read-FelixPrefsBackup $partial
        Assert-NothingRunning $System
        $System.MoveFolder($partial, $BackupDir)
    } finally {
        if ([IO.Directory]::Exists($partial)) {
            try { $System.RemoveTree($partial) } catch { Write-Warning "Couldn't remove the unfinished backup '$partial'." }
        }
    }
    "Backed up $($result.FileCount) prefs and html files to $BackupDir. " + (($RegFiles + $PrefsFolders | ForEach-Object { "${_}: " + $(if ($has[$_]) { 'present' } else { 'absent' }) }) -join ', ')
}

# How the live profile differs from a backup. Nothing if they match.
function Compare-LiveWithBackup($System, [string]$LiveRoot, $Backup, [string]$ExportFile) {
    Compare-RegKeys $Backup.Keys (Export-LiveKeys $System $ExportFile) | ForEach-Object { "registry key: $_" }
    $live = Get-PrefsFolders $LiveRoot
    foreach ($sub in $PrefsFolders) { Compare-PrefsFolder $sub $Backup.Folders[$sub] $live[$sub] }
}

# Delete the Felix and *Interface keys, then import a file ('' if there were no keys).
# The import only merges, so the deletion is what removes extra values.
function Set-FelixKeys($System, [string]$File) {
    $keys = @($System.ListSubKeys($SuiteKey) | Where-Object { $_ -like '*Interface' } | ForEach-Object { "$SuiteKey\$_" }) + $FelixKey
    foreach ($key in $keys) {
        if (-not $System.TestKey($key)) { continue }
        $code = $System.DeleteKey($key)
        if ($System.TestKey($key)) { throw "reg delete of $key failed ($code)." }
    }
    if ($File) {
        $code = $System.ImportFile($File)
        if ($code) { throw "reg import of '$File' failed ($code)." }
    }
}

# Put back everything a failed restore changed, and check it. It works from
# what is on disk, not from which steps reported success, and tries each part
# twice. It deletes no folders: the rejected ones go to the safety folder.
# Returns one line per part.
function Undo-FelixRestore($System, [string]$LiveRoot, [string]$Safety, $Folders, $Keys, [string]$KeysFile) {
    foreach ($sub in $PrefsFolders) {
        $live = Join-Path $LiveRoot $sub
        $old = Join-Path $Safety "old\$sub"
        $problem = ''
        foreach ($try in 1, 2) {
            try {
                $haveOld = [IO.Directory]::Exists($old)
                if ([IO.Directory]::Exists($live) -and ($haveOld -or $null -eq $Folders[$sub])) {
                    $System.MoveFolder($live, (Join-Path $Safety "rejected\$sub-$try"))
                }
                if ($haveOld) { $System.MoveFolder($old, $live) }
                $problem = @(Compare-PrefsFolder $sub $Folders[$sub] (Get-PrefsFolders $LiveRoot)[$sub]) -join '; '
            } catch { $problem = "$_" }
            if (-not $problem) { break }
        }
        if (-not $problem) { "${sub}: put back" }
        elseif ([IO.Directory]::Exists($old)) { "${sub}: NOT put back ($problem). The previous folder is $old" }
        else { "${sub}: NOT put back or not checked ($problem). Compare $live with the folders in $Safety" }
    }

    $problem = ''
    foreach ($try in 1, 2) {
        try {
            $now = Join-Path $Safety "check-$try.reg"
            $same = $false
            try { $same = -not @(Compare-RegKeys $Keys (Export-LiveKeys $System $now)) } catch { }
            if (-not $same) {
                Set-FelixKeys $System $KeysFile
                $problem = @(Compare-RegKeys $Keys (Export-LiveKeys $System $now)) -join ', '
            } else { $problem = '' }
        } catch { $problem = "$_" }
        if (-not $problem) { break }
    }
    if (-not $problem) { 'registry: put back' }
    else { "registry: NOT put back or not checked ($problem). " + $(if ($KeysFile) { "The previous keys are in $KeysFile" } else { 'There were no keys before.' }) }
}

# Restore a backup, or only compare it with the live profile (-Verify).
# Returns Ok and Lines (the text to print). Throws if it refuses to start.
# See 'How the restore works' in references/environment.md.
function Restore-FelixPrefsBackup {
    param([Parameter(Mandatory)]$System, [Parameter(Mandatory)][string]$LiveRoot, [Parameter(Mandatory)][string]$BackupDir,
        [Parameter(Mandatory)][string]$TempRoot, [switch]$Verify)
    $ErrorActionPreference = 'Stop'
    $LiveRoot = Resolve-QAPath $LiveRoot
    $BackupDir = Resolve-QAPath $BackupDir
    Assert-SeparateFolders $LiveRoot $BackupDir
    $backup = Read-FelixPrefsBackup $BackupDir
    $notes = @(Get-SafetyFolder $LiveRoot | ForEach-Object { "NOTE: an earlier restore left a safety copy: $_" })
    $match = "OK: the registry keys and $($backup.FileCount) prefs and html files match the backup."

    if ($Verify) {
        $work = Join-Path (Resolve-QAPath $TempRoot) ('felix-verify-' + [guid]::NewGuid().ToString('N'))
        [void][IO.Directory]::CreateDirectory($work)
        try { $diff = @(Compare-LiveWithBackup $System $LiveRoot $backup (Join-Path $work 'live.reg')) }
        finally { $System.RemoveTree($work) }
        if ($diff) { return [pscustomobject]@{ Ok = $false; Lines = @($diff | ForEach-Object { "MISMATCH $_" }) + $notes } }
        return [pscustomobject]@{ Ok = $true; Lines = @($match) + $notes }
    }

    Assert-NothingRunning $System
    # Next to the live folder, so every swap is a rename on one volume, but not
    # inside it.
    $safety = Join-Path (Split-Path $LiveRoot) ($SafetyPrefix + [datetime]::Now.ToString('yyyyMMdd-HHmmss-') + [guid]::NewGuid().ToString('N').Substring(0, 8))
    $changing = $false; $done = $false; $problem = 'The restore was interrupted.'; $late = ''; $undo = @()
    $folders = $null; $keys = $null; $keysFile = ''
    try {
        # Prepare. Nothing live changes here.
        foreach ($dir in 'new', 'old', 'rejected') { [void][IO.Directory]::CreateDirectory((Join-Path $safety $dir)) }
        foreach ($sub in $PrefsFolders) {
            if ($backup.Has[$sub]) { $System.CopyTree((Join-Path $BackupDir $sub), (Join-Path $safety "new\$sub")) }
        }
        $staged = Get-PrefsFolders (Join-Path $safety 'new')
        $bad = @(foreach ($sub in $PrefsFolders) { Compare-PrefsFolder $sub $backup.Folders[$sub] $staged[$sub] })
        if ($bad) { throw "The staged copy is wrong: $($bad -join '; ')" }
        $folders = Get-PrefsFolders $LiveRoot
        $before = Join-Path $safety 'before.reg'
        $keys = Export-LiveKeys $System $before
        if ([IO.File]::Exists($before)) { $keysFile = $before }
        $outside = @(Compare-RegKeys $backup.Keys $keys | Where-Object { -not (Test-KeyInScope $_) })
        if ($outside) { throw "These keys are outside the restore's scope but differ from the backup: $($outside -join ', ')." }
        Assert-NothingRunning $System

        # Change. From here on, any failure is rolled back.
        $changing = $true
        Set-FelixKeys $System $(if ($backup.Has['assistantsuite.reg']) { Join-Path $BackupDir 'assistantsuite.reg' } else { '' })
        [void][IO.Directory]::CreateDirectory($LiveRoot)
        foreach ($sub in $PrefsFolders) {
            $live = Join-Path $LiveRoot $sub
            if ([IO.Directory]::Exists($live)) { $System.MoveFolder($live, (Join-Path $safety "old\$sub")) }
            if ($backup.Has[$sub]) { $System.MoveFolder((Join-Path $safety "new\$sub"), $live) }
        }
        $diff = @(Compare-LiveWithBackup $System $LiveRoot $backup (Join-Path $safety 'after.reg'))
        if ($diff) { throw "The restored profile doesn't match the backup: $($diff -join '; ')" }
        $late = @($System.ListProcesses(@('felix', 'winword', 'excel', 'powerpnt')) | ForEach-Object { "$($_.Name) ($($_.Id))" }) -join ', '
        $done = $true
    } catch { $problem = "$_" }
    finally {
        # In 'finally', so that Ctrl+C is handled too.
        if (-not $done) {
            if ($changing) { $undo = @(Undo-FelixRestore $System $LiveRoot $safety $folders $keys $keysFile) }
            elseif ([IO.Directory]::Exists($safety)) {
                try { $System.RemoveTree($safety) } catch { $notes += "NOTE: couldn't remove $safety (it holds only copies)." }
            }
        }
    }

    if (-not $done) {
        $lines = @("FAILED: $problem")
        if (-not $changing) { $lines += 'Nothing was changed.' }
        else {
            $lines += $undo
            $lines += "The safety copies are in $safety (before.reg: the previous keys, if there were any; old: previous folders not put back). Keep them until the profile has been checked."
        }
        return [pscustomobject]@{ Ok = $false; Lines = $lines + $notes }
    }
    if ($late) {
        return [pscustomobject]@{ Ok = $false; Lines = @("$match But these started during the restore and may have old settings, which they write at exit: $late. Close them, then run -Verify. The previous profile is in $safety") + $notes }
    }
    try { $System.RemoveTree($safety) } catch { $notes += "NOTE: couldn't remove the previous profile's copy; remove it yourself: $safety" }
    [pscustomobject]@{ Ok = $true; Lines = @($match) + $notes }
}
