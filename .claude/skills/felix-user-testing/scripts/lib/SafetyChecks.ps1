# Checks shared by the real system layer (LiveSystem.ps1) and the tests' fake.
# Dot-source it. It uses only its arguments and the files they name, and it
# changes nothing.
#
# Use these functions for any comparison that decides success or safety.
# PowerShell's -eq, -ceq, -in and @{} follow culture rules, which ignore some
# characters: zero-width joiners, soft hyphens, NUL and others.
$FelixKey = 'HKCU\Software\AssistantSuite\Felix'
$SuiteKey = 'HKCU\Software\AssistantSuite'

# Text must match exactly. Names (files, registry keys, processes) ignore only letter case.
function Test-SameText([string]$A, [string]$B) { [string]::Equals($A, $B, [StringComparison]::Ordinal) }
function Test-SameName([string]$A, [string]$B) { [string]::Equals($A, $B, [StringComparison]::OrdinalIgnoreCase) }
# A table whose keys are names. Use get_Keys() and get_Count() on it, not .Keys
# and .Count: those return the entry with that name, if there is one.
function New-TextTable { New-Object Collections.Hashtable ([StringComparer]::OrdinalIgnoreCase) }

# C:\... or \\server\..., but not C:name, \name or \\?\.
function Test-FullPath([string]$Path) { $Path -cmatch '\A(?:[A-Za-z]:\\|\\\\[^\\?.])' }

function Test-InterfaceName([string]$Name) { $Name.EndsWith('Interface', [StringComparison]::OrdinalIgnoreCase) }

# Whether a restore may change this key: Felix or a direct *Interface child of
# AssistantSuite, or any key below those.
function Test-KeyInScope([string]$Key) {
    if (-not $Key.StartsWith("$SuiteKey\", [StringComparison]::OrdinalIgnoreCase)) { return $false }
    $child = $Key.Substring($SuiteKey.Length + 1).Split('\')[0]
    (Test-SameName $child 'Felix') -or (Test-InterfaceName $child)
}

# Read a reg.exe export: key (HKCU\...) -> its values, exactly as written.
# Throws unless every key is the root key or below it, and all of the text is
# understood. Deletions ([-key] or "name"=-) are refused. So is a line break
# inside a quoted value or name: it isn't known how reg import reads one, and a
# line in it could be taken for a key. Only hex data can continue on the next
# line. Errors never give a value or its name, because those can be private.
function Read-RegFile([string]$File, [string]$RootKey) {
    $bytes = [IO.File]::ReadAllBytes($File)
    if ($bytes.Length -lt 4 -or $bytes.Length % 2 -or $bytes[0] -ne 0xFF -or $bytes[1] -ne 0xFE) { throw "'$File' is empty or is not a registry export." }
    # Copy the characters. Decoding would replace half surrogate pairs, so
    # different values could look the same.
    $chars = New-Object char[] ([int]($bytes.Length / 2 - 1))
    [Buffer]::BlockCopy($bytes, 2, $chars, 0, $bytes.Length - 2)
    $text = New-Object string (, $chars)

    $quoted = '"(?>[^"\\\r\n]*(?:\\["\\][^"\\\r\n]*)*)"'
    $break = '(?:\\\r?\n *)?'
    $hex = "hex(?:\([0-9a-fA-F]{1,8}\))?:(?>(?:$break[0-9a-fA-F]{2}(?:,$break[0-9a-fA-F]{2})*)?)"
    $blankLine = New-Object regex '\G\r?\n', 'CultureInvariant'
    $keyLine = New-Object regex '\G\[HKEY_CURRENT_USER((?:\\[^\\\r\n]+)+)\]\r?\n', 'CultureInvariant'
    $valueLine = New-Object regex "\G(?:@|$quoted)=(?:$quoted|dword:[0-9a-fA-F]{8}|$hex)\r?\n", 'CultureInvariant'

    $header = [regex]::Match($text, '\AWindows Registry Editor Version 5\.00\r?\n', 'CultureInvariant')
    if (-not $header.Success) { throw "'$File' is not a registry export." }
    $keys = New-TextTable; $key = $null
    $at = $header.Length
    while ($at -lt $text.Length) {
        $m = $blankLine.Match($text, $at)
        if (-not $m.Success) {
            $m = $keyLine.Match($text, $at)
            if ($m.Success) {
                $key = 'HKCU' + $m.Groups[1].Value
                if (-not "$key\".StartsWith("$RootKey\", [StringComparison]::OrdinalIgnoreCase)) { throw "Unexpected registry key in '$File': $key" }
                if ($keys.ContainsKey($key)) { throw "Registry key listed twice in '$File': $key" }
                $keys[$key] = ''
            } else {
                $m = $valueLine.Match($text, $at)
                if (-not $m.Success -or -not $key) {
                    $where = if ($key) { "in registry key $key" } else { 'before any registry key' }
                    throw "Can't read '$File' at line $($text.Substring(0, $at).Split("`n").Length), $where. There may be a line break inside a value or its name, which isn't supported, or a format that isn't known."
                }
                $keys[$key] += $m.Value
            }
        }
        $at += $m.Length
    }
    if (-not $keys.ContainsKey($RootKey)) { throw "'$File' doesn't contain $RootKey." }
    $keys
}

# The keys that differ, from two New-TextTable tables. An AssistantSuite key
# with no values counts as missing, because a restore never deletes that key.
function Compare-RegKeys($Expected, $Actual) {
    foreach ($key in @($Expected.get_Keys()) + @($Actual.get_Keys() | Where-Object { -not $Expected.ContainsKey($_) })) {
        if ((Test-SameName $key $SuiteKey) -and -not $Expected[$key] -and -not $Actual[$key]) { continue }
        if (-not $Expected.ContainsKey($key) -or -not $Actual.ContainsKey($key) -or -not (Test-SameText $Expected[$key] $Actual[$key])) { $key }
    }
}

# The next five checks limit what the real system layer does, whatever its
# caller asks:
# - ExportKey: the AssistantSuite or Felix key, to a .reg file directly inside
#   a folder whose name matches a pattern that these scripts use
#   (Assert-ScriptFolder).
# - DeleteKey: the Felix key, or a direct *Interface child of AssistantSuite.
# - ImportFile: an existing .reg file with keys only at or under AssistantSuite.
#   The file can be in any folder, and it can write any key there, even one
#   outside the restore's scope. The restore compares those keys first.
# - CopyTree: the destination must not exist. Its paths have no other limits.
# - RemoveTree: only a folder whose name matches one of those patterns
#   (Assert-RemovableFolder).
# The patterns can't show who created a folder, or which run it belongs to.
# ReplaceFile has no path limits.
# MoveFolder has no path limits of its own: it can rename any folder, but can't
# move it to another volume or over an existing one. Checks happen just before
# each step, so they can't catch a change made in between. For links, they check
# only the named folder and, for an export, its file: not parent folders, what
# a folder contains, or hard links.
function Assert-ExportableKey([string]$Key, [string]$File, [string]$LiveRoot) {
    # An existing file is allowed, because reg export replaces it (a rollback exports again).
    if (-not (Test-FullPath $File) -or -not (Test-SameText $File ([IO.Path]::GetFullPath($File))) -or
        $File -cnotmatch '\\[^\\]+\.[Rr][Ee][Gg]\z' -or [IO.Directory]::Exists($File)) {
        throw "Refusing to export to '$File': it isn't a plain full path to a .reg file."
    }
    Assert-ScriptFolder ([IO.Path]::GetDirectoryName($File)) $LiveRoot 'export to a file in'
    if ([IO.File]::Exists($File) -and ([IO.File]::GetAttributes($File) -band [IO.FileAttributes]::ReparsePoint)) {
        throw "Refusing to export to '$File': it is a link."
    }
    if (-not (Test-SameName $Key $SuiteKey) -and -not (Test-SameName $Key $FelixKey)) { throw "Refusing to export registry key '$Key'." }
}

function Assert-DeletableKey([string]$Key) {
    if (Test-SameName $Key $FelixKey) { return }
    if ($Key.StartsWith("$SuiteKey\", [StringComparison]::OrdinalIgnoreCase)) {
        $child = $Key.Substring($SuiteKey.Length + 1)
        if ($child -cnotmatch '[\\"\x00-\x1f]' -and (Test-InterfaceName $child)) { return }
    }
    throw "Refusing to delete registry key '$Key'."
}

function Assert-ImportableFile([string]$File) {
    if (-not (Test-FullPath $File) -or -not (Test-SameName ([IO.Path]::GetExtension($File)) '.reg') -or -not [IO.File]::Exists($File)) {
        throw "Refusing to import '$File': it isn't a full path to an existing .reg file."
    }
    [void](Read-RegFile $File $SuiteKey)
}

# A folder whose name matches a pattern that these scripts use: a restore's
# safety folder, -Verify's work folder, or an unfinished backup. Only the name
# is checked, not who created it. It can't be a link, the live Felix
# folder, or inside or above that folder. $Action is for the error text.
function Assert-ScriptFolder([string]$Path, [string]$LiveRoot, [string]$Action) {
    if (-not (Test-FullPath $LiveRoot)) { throw "Refusing to $Action '$Path': the live folder '$LiveRoot' isn't a full path." }
    if (-not (Test-FullPath $Path) -or -not (Test-SameText $Path ([IO.Path]::GetFullPath($Path)))) { throw "Refusing to $Action '$Path': it isn't a plain full path." }
    $name = [IO.Path]::GetFileName($Path)
    if ($name -cnotmatch '\A(?:Felix-qa-restore-[0-9]{8}-[0-9]{6}-[0-9a-f]{8}|felix-verify-[0-9a-f]{32}|.+\.partial-[0-9a-f]{8})\z') { throw "Refusing to $Action '$Path': its name doesn't match any pattern that these scripts use." }
    $dir = New-Object IO.DirectoryInfo $Path
    if (-not $dir.Exists) { throw "Refusing to $Action '$Path': it isn't an existing folder." }
    if ($dir.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Refusing to $Action '$Path': it is a link." }
    $live = [IO.Path]::GetFullPath($LiveRoot).TrimEnd('\')
    if ("$Path\".StartsWith("$live\", [StringComparison]::OrdinalIgnoreCase) -or "$live\".StartsWith("$Path\", [StringComparison]::OrdinalIgnoreCase)) {
        throw "Refusing to $Action '$Path': it overlaps the live Felix folder."
    }
}

function Assert-RemovableFolder([string]$Path, [string]$LiveRoot) { Assert-ScriptFolder $Path $LiveRoot 'remove' }

# Copy-Item would copy into an existing folder, or replace a file.
function Assert-NewPath([string]$Path) {
    if ([IO.File]::Exists($Path) -or [IO.Directory]::Exists($Path)) { throw "Refusing to copy to '$Path': it already exists." }
}

# The processes with one of these names, from a list of every process. Windows
# always has some, so an empty or unreadable list is an error. It never means
# that nothing is running.
function Select-ProcessByName([object[]]$All, [string[]]$Names) {
    if ($null -eq $All -or $All.Count -eq 0) { throw "Couldn't list the running processes." }
    foreach ($p in $All) {
        if ($null -eq $p -or [string]::IsNullOrEmpty($p.Name)) { throw "Couldn't read the name of a running process." }
    }
    foreach ($p in $All) {
        foreach ($name in $Names) { if (Test-SameName $p.Name $name) { $p; break } }
    }
}
