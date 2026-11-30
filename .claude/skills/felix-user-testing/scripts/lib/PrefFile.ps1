# Read and change felix_prefs.fprefx. Dot-source QACommon.ps1,
# SafetyChecks.ps1 and then this file; it does nothing by itself. Every path and -System is a required argument.

# Load the XML with its whitespace. Throws if it isn't valid in its encoding:
# Felix can write a non-ASCII user_name in the Windows code page (CW2A), and
# saving a wrongly decoded copy would damage it.
function Read-PrefXml([string]$File) {
    $doc = New-Object Xml.XmlDocument
    $doc.PreserveWhitespace = $true
    $doc.XmlResolver = $null
    $stream = New-Object IO.MemoryStream (, [IO.File]::ReadAllBytes($File))
    try { $doc.Load($stream) } finally { $stream.Dispose() }
    $doc
}

# user_name (or username), and everything under an element named credentials, at any depth.
function Test-PrivatePref($Node) {
    if ((Test-SameName $Node.LocalName 'user_name') -or (Test-SameName $Node.LocalName 'username')) { return $true }
    for ($n = $Node; $n -is [Xml.XmlElement]; $n = $n.ParentNode) { if (Test-SameName $n.LocalName 'credentials') { return $true } }
    $false
}

function Get-FelixPref([Parameter(Mandatory)][string]$PrefsFile) {
    $ErrorActionPreference = 'Stop'
    $doc = Read-PrefXml (Resolve-QAPath $PrefsFile)
    foreach ($n in $doc.DocumentElement.SelectNodes('*/*[not(*)]')) {
        '{0}/{1} = {2}' -f $n.ParentNode.Name, $n.Name, $(if (Test-PrivatePref $n) { '(hidden)' } else { $n.InnerText })
    }
}

# Whether a file holds exactly these bytes: same, changed, missing or unreadable.
function Get-PrefFileState([string]$File, [byte[]]$Expected) {
    try { $now = [Convert]::ToBase64String([IO.File]::ReadAllBytes($File)) }
    catch {
        $e = $_.Exception
        while ($e.InnerException) { $e = $e.InnerException }
        if ($e -is [IO.FileNotFoundException] -or $e -is [IO.DirectoryNotFoundException]) { return 'missing' }
        return 'unreadable'
    }
    if (Test-SameText $now ([Convert]::ToBase64String($Expected))) { 'same' } else { 'changed' }
}

# Change values. All the changes are in one new file. Just before it replaces
# the old file, three files are checked: the kept copy, the old file and the new
# one. Afterwards, the file is read back. After any failure, it reports what is
# there and puts nothing back, because something else may have written the file.
# It deletes the new file only after a good save, or if the old file is
# unchanged: otherwise the new one may be needed. It prints the changes only
# after every check has passed.
function Set-FelixPref {
    param([Parameter(Mandatory)]$System, [Parameter(Mandatory)][string]$PrefsFile,
        [Parameter(Mandatory)][string]$KeepDir, [Parameter(Mandatory)][string[]]$Set)
    $ErrorActionPreference = 'Stop'
    $file = Resolve-QAPath $PrefsFile
    $KeepDir = Resolve-QAPath $KeepDir
    # Always, whatever the path: a link, another drive letter or a share can make
    # the live file's path look like any other.
    function Assert-FelixClosed {
        $running = @($System.ListProcesses(@('felix')))
        if ($running) { throw "Felix is running ($(($running | ForEach-Object { "$($_.Id) $($_.Path)" }) -join '; ')), and may overwrite the file at exit. Close Felix first, even for a copy. Stop only your own Felix; leave another session's alone." }
    }
    Assert-FelixClosed
    $original = [IO.File]::ReadAllBytes($file)
    $doc = Read-PrefXml $file

    # powershell -File passes 'a,b' as one string, so split at a comma, but only
    # if section/name= follows: a value can contain commas and outer spaces.
    # Errors don't repeat an item, because its value can be private.
    $number = 0
    $changes = @(foreach ($item in ($Set | ForEach-Object { $_ -split ',(?=\s*[\w.-]+/[\w.-]+=)' })) {
            if ($item -notmatch '(?s)^\s*([\w.-]+)/([\w.-]+)=(.*)$') { throw "Item $($number + 1) is not section/name=value." }
            $number++
            $path = "$($Matches[1])/$($Matches[2])"; $value = $Matches[3]
            foreach ($part in $path.Split('/')) {
                if ((Test-SameText $part '.') -or (Test-SameText $part '..')) { throw "'$part' in item $number isn't a name; use section/name=value." }
            }
            $nodes = $doc.DocumentElement.SelectNodes($path)
            if ($nodes.Count -eq 0) { throw "No $path in $file (see -List)." }
            if ($nodes.Count -gt 1) { throw "$path appears $($nodes.Count) times in $file; change it in Felix." }
            if ($nodes.Item(0).SelectSingleNode('*')) { throw "$path is a list, not a value; change it in Felix." }
            [pscustomobject]@{ Path = $path; Old = $nodes.Item(0).InnerText; New = $value; Private = Test-PrivatePref $nodes.Item(0) }
            $nodes.Item(0).InnerText = $value
        })

    $kept = Join-Path $KeepDir ('felix_prefs.fprefx.' + [datetime]::Now.ToString('yyyyMMdd-HHmmss-fff', [Globalization.CultureInfo]::InvariantCulture))
    # In the same folder, because the replace must stay on one volume.
    $temp = "$file.new-" + [guid]::NewGuid().ToString('N')
    $problem = ''; $replaced = $false; $saved = $false; $state = ''; $notes = @()
    try {
        [void][IO.Directory]::CreateDirectory($KeepDir)
        [IO.File]::Copy($file, $kept)
        $settings = New-Object Xml.XmlWriterSettings
        $settings.Encoding = New-Object Text.UTF8Encoding($false)
        $settings.NewLineHandling = 'None'
        $memory = New-Object IO.MemoryStream
        $w = [Xml.XmlWriter]::Create($memory, $settings)
        try { $doc.Save($w) } finally { $w.Dispose() }
        $expected = $memory.ToArray()
        $stream = New-Object IO.FileStream($temp, 'CreateNew')
        try {
            $stream.Write($expected, 0, $expected.Length)
            $stream.Flush($true)
        } finally { $stream.Dispose() }
        Assert-FelixClosed
        # The last steps before the replace.
        if ((Get-PrefFileState $kept $original) -ne 'same') { throw "The copy made before the change doesn't match the file as first read." }
        if ((Get-PrefFileState $file $original) -ne 'same') { throw "The file is no longer what was first read." }
        if ((Get-PrefFileState $temp $expected) -ne 'same' -or -not (Test-SameText (Read-PrefXml $temp).DocumentElement.OuterXml $doc.DocumentElement.OuterXml)) {
            throw "The new file isn't what should have been written."
        }
        $System.ReplaceFile($temp, $file)
        $replaced = $true
        try { $saved = Test-SameText (Read-PrefXml $file).DocumentElement.OuterXml $doc.DocumentElement.OuterXml } catch { }
    } catch { $problem = "$_" }
    finally {
        if (-not $replaced) { $state = Get-PrefFileState $file $original }
        if ([IO.File]::Exists($temp)) {
            # A failed cleanup is only a note. It must not replace the result.
            if ($saved -or $state -eq 'same') { try { [IO.File]::Delete($temp) } catch { } }
            if ([IO.File]::Exists($temp)) { $notes += "NOTE: the new file is still there: $temp. It can hold private data, so don't share it. Tell the user." }
        }
    }

    if (-not $saved) {
        $found = if ($replaced) { "$file was replaced, but it now differs from what was written, or it can't be read. Something else, such as Felix, may have changed it. Nothing was put back. Check it and the copy, and whether Felix is running, before doing anything else." }
        else {
            switch ($state) {
                'same' { "$file was not changed." }
                'changed' { "$file has changed since it was first read. Nothing was put back. Check it and the copy, and whether Felix is running, before doing anything else." }
                'missing' { "$file is MISSING. Nothing was put back. Don't start Felix, and tell the user." }
                default { "$file couldn't be read, so its state is unknown. Nothing was put back. Don't start Felix, and tell the user." }
            }
        }
        $copy = switch (Get-PrefFileState $kept $original) {
            'same' { "The copy made before the change is $kept (private)." }
            'missing' { "There is no copy at $kept." }
            default { "The copy $kept does NOT match the file as first read, or can't be read. Don't rely on it (private)." }
        }
        throw (@($problem, $found, $copy) + $notes | Where-Object { $_ }) -join ' '
    }
    foreach ($c in $changes) {
        if ($c.Private) { "$($c.Path): changed (values hidden)" } else { "{0}: '{1}' -> '{2}'" -f $c.Path, $c.Old, $c.New }
    }
    "Saved $file (previous file: $kept). Launch Felix and confirm one value in Tools > Preferences before relying on it."
    $notes
}
