# Backup and restore of Felix's preferences. Dot-source QACommon.ps1,
# SafetyChecks.ps1 and then this file; it does nothing by itself. Every live path and the registry and
# process layer (-System, see LiveSystem.ps1) is a required argument, so nothing
# here can reach the live profile unless the caller passes it.
#
# Scope: the prefs and html folders, the Felix key, and the *Interface keys
# directly under AssistantSuite. Nothing else is deleted or changed.
$PrefsFolders = 'prefs', 'html'
$RegFiles = 'felix.reg', 'assistantsuite.reg'
$SafetyPrefix = 'Felix-qa-restore-'

function Assert-NothingRunning($System) {
    $found = @($System.ListProcesses(@('felix', 'winword', 'excel', 'powerpnt')))
    if ($found) { throw "Felix, Word, Excel and PowerPoint must be closed first. Running: $(($found | ForEach-Object { "$($_.Name) ($($_.Id))" }) -join ', ')." }
}

# An early check of the path text. A link or another drive letter can get
# around it, so the backup and the restore also look inside the live folder.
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
    $files = New-TextTable
    $todo = New-Object Collections.Stack
    $root = New-Object IO.DirectoryInfo $Folder
    $todo.Push($root)
    while ($todo.Count) {
        $dir = $todo.Pop()
        if ($dir.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "'$($dir.FullName)' is a link; not supported." }
        foreach ($item in $dir.GetFileSystemInfos()) {
            if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "'$($item.FullName)' is a link; not supported." }
            if ($item -is [IO.DirectoryInfo]) { $todo.Push($item) }
            else {
                # Add throws if two names differ only in letter case.
                $files.Add($item.FullName.Substring($root.FullName.TrimEnd('\').Length + 1), (Get-FileHash -LiteralPath $item.FullName -Algorithm SHA256 -ErrorAction Stop).Hash)
            }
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
    foreach ($f in $Expected.get_Keys()) {
        if (-not $Actual.ContainsKey($f)) { "missing: $Name\$f" }
        elseif (-not (Test-SameName $Actual[$f] $Expected[$f])) { "differs: $Name\$f" }
    }
    foreach ($f in $Actual.get_Keys()) { if (-not $Expected.ContainsKey($f)) { "extra: $Name\$f" } }
}

# The live AssistantSuite key, exported to a file (no file if the key is missing).
function Export-LiveKeys($System, [string]$File) {
    if (-not $System.TestKey($SuiteKey)) { return (New-TextTable) }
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
    $new = Test-SameText $lines[0] '# felix-prefs-backup 2'
    if ($new) {
        if ($lines.Count -lt 6 -or $lines[-1] -cnotmatch '\A# end ([0-9]{1,9})\z') { throw "'$manifest' is cut short: the backup is incomplete." }
        $count = [int]$Matches[1]
        for ($i = 0; $i -lt 4; $i++) {
            if ($lines[$i + 1] -cnotmatch "\A# $([regex]::Escape($parts[$i])) (present|absent)\z") { throw "Bad line in '$manifest': $($lines[$i + 1])" }
            $has[$parts[$i]] = Test-SameText $Matches[1] 'present'
        }
        $lines = @($lines | Select-Object -Skip 5 | Select-Object -SkipLast 1)
        if ($lines.Count -ne $count) { throw "'$manifest' should list $count files but lists $($lines.Count)." }
    }

    $listed = New-TextTable
    foreach ($line in $lines) {
        if ($line -cnotmatch '\A([0-9A-Fa-f]{64})  (felix\.reg|assistantsuite\.reg|(?:prefs|html)\\.+)\z') { throw "Bad line in '$manifest': $line" }
        $hash, $rel = $Matches[1], $Matches[2]
        foreach ($part in $rel -split '\\') {
            if ($part -match '^$|[<>:"/|?*\x00-\x1f]|[. ]$') { throw "Unsafe path in '$manifest': $rel" }
        }
        if ($listed.ContainsKey($rel)) { throw "Path listed twice in '$manifest': $rel" }
        $listed[$rel] = $hash
    }
    if (-not $new) {
        foreach ($part in $parts) {
            $has[$part] = @($listed.get_Keys() | Where-Object { Test-SameName $_.Split('\')[0] $part }).Count -gt 0
            if (-not $has[$part]) { throw "This backup is in the older format and has no $part, which may have been lost. It can't be restored safely." }
        }
    }

    $actual = Get-FolderFiles $BackupDir
    $actual.Remove('hashes.txt')
    foreach ($rel in $listed.get_Keys()) {
        if (-not $actual.ContainsKey($rel)) { throw "Missing from the backup: $rel" }
        if (-not (Test-SameName $actual[$rel] $listed[$rel])) { throw "Changed in the backup: $rel" }
    }
    foreach ($rel in $actual.get_Keys()) { if (-not $listed.ContainsKey($rel)) { throw "Not listed in '$manifest': $rel" } }
    foreach ($part in $RegFiles) { if ($has[$part] -ne $listed.ContainsKey($part)) { throw "The backup's record of $part is wrong." } }
    $folders = Get-PrefsFolders $BackupDir
    foreach ($part in $PrefsFolders) { if ($has[$part] -ne ($null -ne $folders[$part])) { throw "The backup's record of the $part folder is wrong." } }

    $keys = if ($has['assistantsuite.reg']) { Read-RegFile (Join-Path $BackupDir 'assistantsuite.reg') $SuiteKey } else { New-TextTable }
    $felix = if ($has['felix.reg']) { Read-RegFile (Join-Path $BackupDir 'felix.reg') $FelixKey } else { New-TextTable }
    # assistantsuite.reg includes the Felix key, so the two must agree.
    $inSuite = New-TextTable
    foreach ($key in $keys.get_Keys()) { if ("$key\".StartsWith("$FelixKey\", 'OrdinalIgnoreCase')) { $inSuite[$key] = $keys[$key] } }
    $diff = @(Compare-RegKeys $felix $inSuite)
    if ($diff) { throw "felix.reg and assistantsuite.reg don't agree: $($diff -join ', ')" }

    [pscustomobject]@{ Has = $has; Folders = $folders; Keys = $keys; FileCount = @($listed.get_Keys() | Where-Object { $_.Contains('\') }).Count }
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
        # Its name is random, so finding it there means that it's the same folder.
        if ([IO.Directory]::Exists($LiveRoot) -and [IO.Directory]::GetDirectories($LiveRoot, (Split-Path -Leaf $partial), 'AllDirectories').Count) {
            throw "'$BackupDir' is inside the live Felix folder, under another path."
        }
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
        $lines += $files.get_Keys() | Sort-Object | ForEach-Object { "$($files[$_])  $_" }
        $lines += "# end $($files.get_Count())"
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

# The Felix key and the live *Interface keys.
function Get-KeysToDelete($System) {
    $System.ListSubKeys($SuiteKey) | Where-Object { Test-InterfaceName $_ } | ForEach-Object { "$SuiteKey\$_" }
    $FelixKey
}

# Why a file can't be used to set these recorded keys. Nothing if it can.
# No file is right only if there were no keys.
function Get-KeysFileProblem([string]$File, $Keys) {
    if (-not $File) {
        if ($Keys.get_Count()) { 'there is no file for the recorded keys' }
        return
    }
    try {
        Assert-ImportableFile $File
        $diff = @(Compare-RegKeys $Keys (Read-RegFile $File $SuiteKey))
        if ($diff) { "these keys differ from the recorded ones: $($diff -join ', ')" }
    } catch { "$_" }
}

# Delete the Felix and *Interface keys, then import a file ('' if there were no keys).
# The import only merges, so the deletion is what removes extra values. A
# failed delete stops it before the import. Only the restore uses this, not its
# rollback. It deletes nothing unless the file still holds exactly these keys.
function Set-FelixKeys($System, [string]$File, $Keys) {
    $delete = @(Get-KeysToDelete $System)
    $bad = Get-KeysFileProblem $File $Keys
    if ($bad) { throw "Can't import '$File', so no keys were changed: $bad" }
    foreach ($key in $delete) {
        if (-not $System.TestKey($key)) { continue }
        $code = $System.DeleteKey($key)
        if ($System.TestKey($key)) { throw "reg delete of $key failed ($code)." }
    }
    if ($File) {
        $code = $System.ImportFile($File)
        if ($code) { throw "reg import of '$File' failed ($code)." }
    }
}

# The rollback's version: no failure stops a later step. It always tries the
# import, because that's what brings the previous keys and values back.
# The exception: if the file doesn't hold exactly the recorded keys, it
# deletes and imports nothing. Returns the problems. Only a comparison afterwards can show that it worked.
function Reset-FelixKeys($System, [string]$File, $Keys) {
    $children = @()
    try { $children = @($System.ListSubKeys($SuiteKey)) } catch { "couldn't list the keys under ${SuiteKey}: $_" }
    $bad = Get-KeysFileProblem $File $Keys
    if ($bad) { return "nothing was deleted or imported, because '$File' can't be used: $bad" }
    foreach ($key in @($children | Where-Object { Test-InterfaceName $_ } | ForEach-Object { "$SuiteKey\$_" }) + $FelixKey) {
        # If the check fails, still try to delete the key.
        try { if (-not $System.TestKey($key)) { continue } } catch { }
        try {
            $code = $System.DeleteKey($key)
            if ($code) { "reg delete of $key failed ($code)" }
        } catch { "couldn't delete ${key}: $_" }
    }
    if ($File) {
        try {
            $code = $System.ImportFile($File)
            if ($code) { "reg import of '$File' failed ($code)" }
        } catch { "couldn't import '${File}': $_" }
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

    # Only a comparison that finds no difference counts as put back.
    $same = $false; $problems = @()
    foreach ($try in 1, 2) {
        $now = Join-Path $Safety "check-$try.reg"
        try { $same = @(Compare-RegKeys $Keys (Export-LiveKeys $System $now)).Count -eq 0 } catch { $same = $false }
        if ($same) { break }
        $problems = @(Reset-FelixKeys $System $KeysFile $Keys)
        try {
            $diff = @(Compare-RegKeys $Keys (Export-LiveKeys $System $now))
            $same = $diff.Count -eq 0
            if (-not $same) { $problems += "these keys differ: $($diff -join ', ')" }
        } catch { $problems += "couldn't compare the keys: $_" }
        if ($same) { break }
    }
    $bad = Get-KeysFileProblem $KeysFile $Keys
    $copy = if ($bad) { "$KeysFile does NOT match the keys recorded before the changes ($bad). Don't use it to put them back." }
    elseif ($KeysFile) { "$KeysFile matched the keys recorded before the changes when last checked." }
    else { 'There were no keys before.' }
    if ($same) { "registry: put back. $copy" }
    else { "registry: NOT put back or not checked ($($problems -join '; ')). $copy" }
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
        $failure = $null
        try { $diff = @(Compare-LiveWithBackup $System $LiveRoot $backup (Join-Path $work 'live.reg')) }
        catch { $failure = $_ }
        finally {
            # A failed cleanup must not hide the result above.
            try { $System.RemoveTree($work) } catch { }
            if ([IO.Directory]::Exists($work)) { $notes += "NOTE: couldn't remove '$work'. It can hold a private registry export: don't share it, and tell the user." }
        }
        if ($failure) { return [pscustomobject]@{ Ok = $false; Lines = @("FAILED: $failure") + $notes } }
        if ($diff) { return [pscustomobject]@{ Ok = $false; Lines = @($diff | ForEach-Object { "MISMATCH $_" }) + $notes } }
        return [pscustomobject]@{ Ok = $true; Lines = @($match) + $notes }
    }

    Assert-NothingRunning $System
    # Next to the live folder, so every swap is a rename on one volume, but not
    # inside it.
    $safety = Join-Path (Split-Path $LiveRoot) ($SafetyPrefix + [datetime]::Now.ToString('yyyyMMdd-HHmmss-', [Globalization.CultureInfo]::InvariantCulture) + [guid]::NewGuid().ToString('N').Substring(0, 8))
    $changing = $false; $done = $false; $problem = ''; $late = ''; $report = @()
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
        # The swap would take a backup in prefs or html with it, and the cleanup
        # would then delete it. Felix never creates a file with this name.
        if ([IO.Directory]::Exists($LiveRoot) -and [IO.Directory]::GetFiles($LiveRoot, 'hashes.txt', 'AllDirectories').Count) {
            throw "There is a hashes.txt inside the live Felix folder, so a backup may be there. Move it out first."
        }
        $folders = Get-PrefsFolders $LiveRoot
        $before = Join-Path $safety 'before.reg'
        $keys = Export-LiveKeys $System $before
        # Not whether the file exists: a lost file must not look like no keys.
        if ($keys.get_Count()) { $keysFile = $before }
        $outside = @(Compare-RegKeys $backup.Keys $keys | Where-Object { -not (Test-KeyInScope $_) })
        if ($outside) { throw "These keys are outside the restore's scope but differ from the backup: $($outside -join ', ')." }
        # A key name that can't be deleted would block the rollback too.
        foreach ($key in @(Get-KeysToDelete $System)) { Assert-DeletableKey $key }
        Assert-NothingRunning $System

        # Change. From here on, any failure is rolled back.
        $changing = $true
        Set-FelixKeys $System $(if ($backup.Has['assistantsuite.reg']) { Join-Path $BackupDir 'assistantsuite.reg' } else { '' }) $backup.Keys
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
            $stopped = -not $problem
            if ($stopped) { $problem = 'The restore was interrupted.' }
            if ($changing) {
                $report = @("FAILED: $problem") + @(Undo-FelixRestore $System $LiveRoot $safety $folders $keys $keysFile) +
                    "The safety copies are in $safety (before.reg: see the registry line; old: previous folders not put back). Keep them until the profile has been checked."
                # Ctrl+C stops normal output, so write the report to a file and the screen.
                try { [IO.File]::WriteAllLines((Join-Path $safety 'result.txt'), [string[]]$report) } catch { $notes += "NOTE: couldn't write result.txt in $safety." }
                if ($stopped) { foreach ($line in $report + $notes) { Write-Host $line } }
            }
            elseif ([IO.Directory]::Exists($safety)) {
                try { $System.RemoveTree($safety) } catch { $notes += "NOTE: couldn't remove $safety (it holds only copies)." }
            }
        }
    }

    if (-not $done) {
        $lines = if ($changing) { $report } else { @("FAILED: $problem", 'Nothing was changed.') }
        return [pscustomobject]@{ Ok = $false; Lines = $lines + $notes }
    }
    if ($late) {
        return [pscustomobject]@{ Ok = $false; Lines = @("$match But these started during the restore and may have old settings, which they write at exit: $late. Close them, then run -Verify. The previous profile is in $safety") + $notes }
    }
    try { $System.RemoveTree($safety) } catch { $notes += "NOTE: couldn't remove the previous profile's copy; remove it yourself: $safety" }
    [pscustomobject]@{ Ok = $true; Lines = @($match) + $notes }
}
