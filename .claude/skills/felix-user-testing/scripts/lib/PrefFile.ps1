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

# Change values. All the changes are in one new file, which must match exactly
# what should be in it before it replaces the old file. Until then, any
# failure leaves the old file unchanged. After the replace, the file is read
# back. If it differs, something else may have just written it, so this only
# reports that: it doesn't put the old copy back. It prints the changes only
# if both checks pass.
function Set-FelixPref {
    param([Parameter(Mandatory)]$System, [Parameter(Mandatory)][string]$PrefsFile, [Parameter(Mandatory)][string]$LivePrefsFile,
        [Parameter(Mandatory)][string]$KeepDir, [Parameter(Mandatory)][string[]]$Set)
    $ErrorActionPreference = 'Stop'
    $file = Resolve-QAPath $PrefsFile
    $KeepDir = Resolve-QAPath $KeepDir
    $live = Test-SameName $file (Resolve-QAPath $LivePrefsFile)
    function Assert-FelixClosed {
        $running = if ($live) { @($System.ListProcesses(@('felix'))) } else { @() }
        if ($running) { throw "Felix is running ($(($running | ForEach-Object { "$($_.Id) $($_.Path)" }) -join '; ')); it would overwrite the file at exit. Stop your own Felix; leave another session's alone." }
    }
    Assert-FelixClosed
    $doc = Read-PrefXml $file

    # powershell -File passes 'a,b' as one string, so split at a comma, but only
    # if section/name= follows: a value can contain commas and outer spaces.
    # Errors don't repeat an item, because its value can be private.
    $number = 0
    $changes = @(foreach ($item in ($Set | ForEach-Object { $_ -split ',(?=\s*[\w.-]+/[\w.-]+=)' })) {
            if ($item -notmatch '(?s)^\s*([\w.-]+)/([\w.-]+)=(.*)$') { throw "Item $($number + 1) is not section/name=value." }
            $number++
            $path = "$($Matches[1])/$($Matches[2])"; $value = $Matches[3]
            $nodes = $doc.DocumentElement.SelectNodes($path)
            if ($nodes.Count -eq 0) { throw "No $path in $file (see -List)." }
            if ($nodes.Count -gt 1) { throw "$path appears $($nodes.Count) times in $file; change it in Felix." }
            if ($nodes.Item(0).SelectSingleNode('*')) { throw "$path is a list, not a value; change it in Felix." }
            [pscustomobject]@{ Path = $path; Old = $nodes.Item(0).InnerText; New = $value; Private = Test-PrivatePref $nodes.Item(0) }
            $nodes.Item(0).InnerText = $value
        })

    [void][IO.Directory]::CreateDirectory($KeepDir)
    $kept = Join-Path $KeepDir ('felix_prefs.fprefx.{0:yyyyMMdd-HHmmss-fff}' -f [datetime]::Now)
    [IO.File]::Copy($file, $kept)

    # In the same folder, because the replace must stay on one volume.
    $temp = "$file.new-" + [guid]::NewGuid().ToString('N')
    try {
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
        # The last step before the replace.
        $same = $false
        try {
            $same = (Test-SameText ([Convert]::ToBase64String([IO.File]::ReadAllBytes($temp))) ([Convert]::ToBase64String($expected))) -and
                (Test-SameText (Read-PrefXml $temp).DocumentElement.OuterXml $doc.DocumentElement.OuterXml)
        } catch { }
        if (-not $same) { throw "The new file isn't what should have been written, so $file was not changed." }
        [IO.File]::Replace($temp, $file, [NullString]::Value)
    } finally { if ([IO.File]::Exists($temp)) { [IO.File]::Delete($temp) } }

    $same = $false
    try { $same = Test-SameText (Read-PrefXml $file).DocumentElement.OuterXml $doc.DocumentElement.OuterXml } catch { }
    if (-not $same) {
        throw "$file was replaced, but it now differs from what was written, or it can't be read. Something else, such as Felix, may have changed it, so the old copy was not put back. The copy made before the change is $kept. Check both files, and whether Felix is running, before doing anything else."
    }
    foreach ($c in $changes) {
        if ($c.Private) { "$($c.Path): changed (values hidden)" } else { "{0}: '{1}' -> '{2}'" -f $c.Path, $c.Old, $c.New }
    }
    "Saved $file (previous file: $kept). Launch Felix and confirm one value in Tools > Preferences before relying on it."
}
