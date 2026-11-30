. "$PSScriptRoot\FakeSystem.ps1"
. "$PSScriptRoot\..\scripts\lib\QACommon.ps1"
. "$PSScriptRoot\..\scripts\lib\PrefFile.ps1"

# The shape Felix writes (Felix_properties.cpp): simple values, a free-text
# user name, and containers with repeated child elements.
$Xml = @'
<?xml version="1.0"?>
<properties>
	<properties_memory>
		<min_score>50</min_score>
		<ignore_case>false</ignore_case>
	</properties_memory>
	<properties_general>
		<user_name>Old Name</user_name>
	</properties_general>
	<properties_qc>
		<qc_glosses>
			<filename>C:\one.fgloss</filename>
			<filename>C:\two.fgloss</filename>
		</qc_glosses>
	</properties_qc>
</properties>
'@

function Use-PrefFile([scriptblock]$Body) {
    $root = New-Sandbox
    try {
        [void][IO.Directory]::CreateDirectory("$root\prefs")
        [IO.File]::WriteAllText("$root\prefs\felix_prefs.fprefx", $Xml)
        & $Body ([pscustomobject]@{ Root = $root; File = "$root\prefs\felix_prefs.fprefx"; Keep = "$root\keep"; Fake = [FakeQASystem]::new($root) })
    } finally { Remove-Sandbox $root }
}
function Invoke-Set($p, [string[]]$Items, $File = $p.File) {
    foreach ($path in $p.File, $p.Keep) { Assert-SandboxPath $path $p.Root }
    Set-FelixPref -System $p.Fake -PrefsFile $File -KeepDir $p.Keep -Set $Items
}
function Get-Value($p, [string]$Path) { $d = New-Object Xml.XmlDocument; $d.PreserveWhitespace = $true; $d.Load($p.File); $d.SelectSingleNode("/properties/$Path").InnerText }

Describe 'Set-FelixPref' {
    It 'changes the values, keeps a copy and reports after saving' {
        Use-PrefFile { param($p)
            $out = Invoke-Set $p @('properties_memory/min_score=70', 'properties_memory/ignore_case=true')
            ($out -join "`n") | Should Match "min_score: '50' -> '70'"
            Get-Value $p 'properties_memory/min_score' | Should Be '70'
            Get-Value $p 'properties_memory/ignore_case' | Should Be 'true'
            @(Get-ChildItem -LiteralPath $p.Keep).Count | Should Be 1
            @(Get-ChildItem -LiteralPath "$($p.Root)\prefs").Count | Should Be 1
        }
    }
    It 'gives the kept copy an ASCII name in any culture' {
        Use-PrefFile { param($p)
            Use-HebrewCalendar { Invoke-Set $p @('properties_memory/min_score=70') } | Out-Null
            Get-Value $p 'properties_memory/min_score' | Should Be '70'
            $kept = @(Get-ChildItem -LiteralPath $p.Keep)
            $kept.Count | Should Be 1
            $kept[0].Name | Should MatchExactly '\Afelix_prefs\.fprefx\.[0-9]{8}-[0-9]{6}-[0-9]{3}\z'
        }
    }
    foreach ($path in './x', 'x/..', '../properties', 'x/.') {
        It "refuses . or .. as a name, before it writes anything: $path" {
            Use-PrefFile { param($p)
                $text = '<properties><x>OLD</x><y>OLD</y></properties>'
                [IO.File]::WriteAllText($p.File, $text)
                $message = ''
                try { Invoke-Set $p @("$path=SECRET") | Out-Null } catch { $message = "$_" }
                $message | Should Match "isn't a name"
                $message | Should Not Match 'SECRET'
                [IO.File]::ReadAllText($p.File) | Should BeExactly $text
                [IO.Directory]::Exists($p.Keep) | Should Be $false
                @([IO.Directory]::GetFiles("$($p.Root)\prefs")).Count | Should Be 1
            }
        }
    }
    It 'accepts names that contain dots' {
        Use-PrefFile { param($p)
            [IO.File]::WriteAllText($p.File, '<properties><a.b><c.d>1</c.d><e..f>1</e..f></a.b></properties>')
            Invoke-Set $p @('a.b/c.d=2', 'a.b/e..f=3') | Out-Null
            Get-Value $p 'a.b/c.d' | Should Be '2'
            Get-Value $p 'a.b/e..f' | Should Be '3'
        }
    }
    It 'saves even if the output pipe stops after the first line' {
        Use-PrefFile { param($p)
            Invoke-Set $p @('properties_memory/min_score=70', 'properties_memory/ignore_case=true') | Select-Object -First 1 | Out-Null
            Get-Value $p 'properties_memory/min_score' | Should Be '70'
            Get-Value $p 'properties_memory/ignore_case' | Should Be 'true'
        }
    }
    It 'prints no change when the save fails, and leaves the file alone' {
        Use-PrefFile { param($p)
            $out = New-Object Collections.ArrayList
            (Get-Item -LiteralPath $p.File).IsReadOnly = $true
            try { { Invoke-Set $p @('properties_memory/min_score=70') | ForEach-Object { [void]$out.Add($_) } } | Should Throw }
            finally { (Get-Item -LiteralPath $p.File).IsReadOnly = $false }
            $out.Count | Should Be 0
            [IO.File]::ReadAllText($p.File) | Should Be $Xml
            @(Get-ChildItem -LiteralPath "$($p.Root)\prefs").Count | Should Be 1
        }
    }
    It 'saves and prints nothing if any item is invalid' {
        Use-PrefFile { param($p)
            $out = New-Object Collections.ArrayList
            { Invoke-Set $p @('properties_memory/min_score=70', 'properties_memory/nope=1') | ForEach-Object { [void]$out.Add($_) } } | Should Throw 'nope'
            $out.Count | Should Be 0
            [IO.File]::ReadAllText($p.File) | Should Be $Xml
        }
    }
    It 'accepts several items in one string, as powershell -File passes them' {
        Use-PrefFile { param($p)
            Invoke-Set $p @('properties_memory/min_score=70,properties_memory/ignore_case=true')
            Get-Value $p 'properties_memory/min_score' | Should Be '70'
            Get-Value $p 'properties_memory/ignore_case' | Should Be 'true'
        }
    }
    It 'keeps commas and outer spaces in a value' {
        Use-PrefFile { param($p)
            Invoke-Set $p @('properties_general/user_name= Smith, Ann ')
            Get-Value $p 'properties_general/user_name' | Should Be ' Smith, Ann '
            Invoke-Set $p @('properties_general/user_name=A, B, properties_memory/min_score=71')
            Get-Value $p 'properties_general/user_name' | Should Be 'A, B'
            Get-Value $p 'properties_memory/min_score' | Should Be '71'
        }
    }
    It "keeps another value's outer spaces when it changes one value" {
        Use-PrefFile { param($p)
            [IO.File]::WriteAllText($p.File, $Xml.Replace('Old Name', '  Old  Name '))
            Invoke-Set $p @('properties_memory/min_score=70')
            Get-Value $p 'properties_general/user_name' | Should Be '  Old  Name '
        }
    }
    foreach ($item in 'properties_qc/qc_glosses=x', 'properties_qc/qc_glosses/filename=x', 'properties_memory/*=x', 'properties_memory/min_score[1]=x') {
        It "refuses a container or a path: $item" {
            Use-PrefFile { param($p)
                { Invoke-Set $p @($item) } | Should Throw
                [IO.File]::ReadAllText($p.File) | Should Be $Xml
            }
        }
    }
    It 'refuses a name that appears twice' {
        Use-PrefFile { param($p)
            $twice = $Xml.Replace('<min_score>50</min_score>', '<min_score>50</min_score><min_score>60</min_score>')
            [IO.File]::WriteAllText($p.File, $twice)
            { Invoke-Set $p @('properties_memory/min_score=70') } | Should Throw
            [IO.File]::ReadAllText($p.File) | Should Be $twice
        }
    }
    It 'refuses a file that is not valid UTF-8, which it would damage' {
        # Felix writes user_name in the Windows code page (CW2A).
        Use-PrefFile { param($p)
            $bytes = [Text.Encoding]::GetEncoding(1252).GetBytes($Xml.Replace('Old Name', "Ren$([char]0xE9)e"))
            [IO.File]::WriteAllBytes($p.File, $bytes)
            { Invoke-Set $p @('properties_memory/min_score=70') } | Should Throw
            [Convert]::ToBase64String([IO.File]::ReadAllBytes($p.File)) | Should Be ([Convert]::ToBase64String($bytes))
        }
    }
    It 'uses the PowerShell location for a relative path' {
        Use-PrefFile { param($p)
            $cwd = [Environment]::CurrentDirectory
            [void][IO.Directory]::CreateDirectory("$($p.Root)\other")
            Push-Location -LiteralPath $p.Root
            try {
                [Environment]::CurrentDirectory = "$($p.Root)\other"
                $p.Fake.Processes = @([pscustomobject]@{ Name = 'felix'; Id = 42 })
                { Invoke-Set $p @('properties_memory/min_score=70') 'prefs\felix_prefs.fprefx' } | Should Throw 'running'
                $p.Fake.Processes = @()
                Invoke-Set $p @('properties_memory/min_score=70') 'prefs\felix_prefs.fprefx'
            } finally { Pop-Location; [Environment]::CurrentDirectory = $cwd }
            Get-Value $p 'properties_memory/min_score' | Should Be '70'
        }
    }
    It 'sees a saved value that differs only by a zero-width joiner' {
        Use-PrefFile { param($p)
            # The second process check comes just before the new file replaces the old one.
            $p.Fake.Before = { param($f, $n, $op)
                if ($n -eq 2) {
                    $new = [IO.Directory]::GetFiles("$($f.Root)\prefs", '*.new-*')[0]
                    [IO.File]::WriteAllText($new, [IO.File]::ReadAllText($new).Replace('Old Name', 'Old' + [char]0x200D + ' Name'))
                }
            }
            $out = New-Object Collections.ArrayList
            $bytes = [Convert]::ToBase64String([IO.File]::ReadAllBytes($p.File))
            $message = ''
            try { Invoke-Set $p @('properties_memory/min_score=70') | ForEach-Object { [void]$out.Add($_) } } catch { $message = "$_" }
            $out.Count | Should Be 0
            [Convert]::ToBase64String([IO.File]::ReadAllBytes($p.File)) | Should BeExactly $bytes
            $message | Should Match 'was not changed'
            @(Get-ChildItem -LiteralPath "$($p.Root)\prefs").Count | Should Be 1
        }
    }
    foreach ($case in 'only whitespace outside the values differs', 'the new file is cut short') {
        It "leaves the file unchanged when $case" {
            Use-PrefFile { param($p)
                $p.Fake.Before = if ($case -like 'the new*') {
                    { param($f, $n, $op) if ($n -eq 2) { $new = [IO.Directory]::GetFiles("$($f.Root)\prefs", '*.new-*')[0]; [IO.File]::WriteAllText($new, '<properties>') } }
                } else {
                    { param($f, $n, $op) if ($n -eq 2) { $new = [IO.Directory]::GetFiles("$($f.Root)\prefs", '*.new-*')[0]; [IO.File]::AppendAllText($new, " `n") } }
                }
                $out = New-Object Collections.ArrayList
                $message = ''
                try { Invoke-Set $p @('properties_memory/min_score=70') | ForEach-Object { [void]$out.Add($_) } } catch { $message = "$_" }
                $out.Count | Should Be 0
                [IO.File]::ReadAllText($p.File) | Should BeExactly $Xml
                $message | Should Match 'was not changed'
            }
        }
    }
    foreach ($text in '<properties><by_felix/></properties>', 'not XML') {
        It "reports a file that changes after the replace, and leaves it alone ($text)" {
            Use-PrefFile { param($p)
                # Something else writes the file just before it is read back.
                # This function hides the real one while this test runs.
                $real = (Get-Command Read-PrefXml).ScriptBlock
                $reads = @{ Count = 0 }
                function Read-PrefXml([string]$File) {
                    if ([string]::Equals($File, $p.File, 'OrdinalIgnoreCase')) { $reads.Count++; if ($reads.Count -eq 2) { [IO.File]::WriteAllText($File, $text) } }
                    & $real $File
                }
                $out = New-Object Collections.ArrayList
                $message = ''
                try { Invoke-Set $p @('properties_memory/min_score=70') | ForEach-Object { [void]$out.Add($_) } } catch { $message = "$_" }
                $reads.Count | Should Be 2
                $out.Count | Should Be 0
                [IO.File]::ReadAllText($p.File) | Should BeExactly $text
                $message | Should Match 'was replaced, but it now differs'
                $message | Should Match '[Cc]heck'
                $kept = @([IO.Directory]::GetFiles($p.Keep))
                $kept.Count | Should Be 1
                $message.Contains($kept[0]) | Should Be $true
                [IO.File]::ReadAllText($kept[0]) | Should BeExactly $Xml
            }
        }
    }
    $private = [ordered]@{
        'user_name' = '<properties_general><user_name>SECRET-OLD</user_name></properties_general>', 'properties_general/user_name'
        'another letter case' = '<Properties_General><USER_Name>SECRET-OLD</USER_Name></Properties_General>', 'Properties_General/USER_Name'
        'credentials' = '<properties_general><Credentials>SECRET-OLD</Credentials></properties_general>', 'properties_general/Credentials'
        'a section named credentials' = '<CREDENTIALS><username>SECRET-OLD</username></CREDENTIALS>', 'CREDENTIALS/username'
    }
    foreach ($name in $private.Keys) {
        $section, $path = $private[$name]
        It "never prints the value of $name" {
            Use-PrefFile { param($p)
                [IO.File]::WriteAllText($p.File, "<properties><properties_memory><min_score>50</min_score></properties_memory>$section</properties>")
                $list = (Get-FelixPref $p.File) -join "`n"
                $list | Should Match 'min_score = 50'
                $list | Should Match "$path = \(hidden\)"
                $list | Should Not Match 'SECRET'
                $out = (Invoke-Set $p @("$path=SECRET-NEW", 'properties_memory/min_score=70')) -join "`n"
                $out | Should Match "min_score: '50' -> '70'"
                $out | Should Match "${path}: changed \(values hidden\)"
                $out | Should Not Match 'SECRET'
                Get-Value $p $path | Should BeExactly 'SECRET-NEW'
            }
        }
    }
    It 'never prints nested credentials' {
        Use-PrefFile { param($p)
            [IO.File]::WriteAllText($p.File, '<properties><general><credentials><credential><connection>SECRET</connection><username>SECRET</username></credential></credentials></general><credentials><a><b>SECRET</b></a><c>SECRET</c></credentials></properties>')
            (Get-FelixPref $p.File) -join "`n" | Should Not Match 'SECRET'
        }
    }
    foreach ($item in 'user_name=SECRET', 'SECRET', 'a/b/user_name=SECRET', 'properties_general/none=SECRET') {
        It "doesn't print a value in an error ($($item -replace 'SECRET', '...'))" {
            Use-PrefFile { param($p)
                $message = ''
                try { Invoke-Set $p @($item) } catch { $message = "$_" }
                $message | Should Not BeNullOrEmpty
                $message | Should Not Match 'SECRET'
            }
        }
    }
    foreach ($when in 1, 2) {
        It "refuses while Felix runs, whatever the path looks like (check $when)" {
            Use-PrefFile { param($p)
                $link = "$($p.Root)\alias"
                [void](New-Item -ItemType Junction -Path $link -Value "$($p.Root)\prefs")
                try {
                    $p.Fake.Before = [scriptblock]::Create("param(`$f, `$n, `$op) if (`$n -eq $when) { `$f.Processes = @([pscustomobject]@{ Name = 'felix'; Id = 45 }) }")
                    $message = ''
                    try { Invoke-Set $p @('properties_memory/min_score=70') "$link\felix_prefs.fprefx" } catch { $message = "$_" }
                    $message | Should Match 'running.*45'
                    [IO.File]::ReadAllText($p.File) | Should BeExactly $Xml
                } finally { [IO.Directory]::Delete($link) }
            }
        }
    }

    # Run Set-FelixPref on a file with private values. $Before and $After are
    # hooks, and $Locks holds any files they lock. Returns the output, the
    # error, the kept copies and any new file still there.
    function Invoke-PrivateSet($p, $Before, $After) {
        [IO.File]::WriteAllText($p.File, $Xml.Replace('Old Name', 'SECRET-OLD'))
        $p.Fake.Before = $Before
        $p.Fake.After = $After
        $global:Locks = New-Object Collections.ArrayList
        $out = New-Object Collections.ArrayList
        $message = ''
        try {
            try { Invoke-Set $p @('properties_general/user_name=SECRET-NEW', 'properties_memory/min_score=70') | ForEach-Object { [void]$out.Add($_) } } catch { $message = "$_" }
        } finally { foreach ($l in $global:Locks) { $l.Dispose() } }
        if ("$message $($out -join ' ')" -match 'SECRET') { throw 'a private value was printed' }
        [pscustomobject]@{
            Output = $out -join "`n"; Error = $message; Kept = @([IO.Directory]::GetFiles($p.Keep)); New = @([IO.Directory]::GetFiles("$($p.Root)\prefs", '*.new-*'))
        }
    }
    # A full path to a real file. Without this, part of a path could pass.
    function Assert-Named([string]$Text, [string]$Path) {
        if (-not (Test-FullPath $Path) -or -not [IO.File]::Exists($Path)) { throw "not a full path to a file: $Path" }
        if (-not $Text.Contains($Path)) { throw "the text does not name $Path" }
    }
    function Assert-KeptCopy($p, $r) {
        $r.Kept.Count | Should Be 1
        Assert-Named $r.Error $r.Kept[0]
        [IO.File]::ReadAllText($r.Kept[0]) | Should BeExactly $Xml.Replace('Old Name', 'SECRET-OLD')
    }
    It 'reports an unchanged file when the replace fails' {
        Use-PrefFile { param($p)
            $r = Invoke-PrivateSet $p { param($f, $n, $op) if ($op -eq 'ReplaceFile') { throw 'replace failed' } }
            $r.Output | Should Be ''
            $r.Error | Should Match 'replace failed'
            $r.Error | Should Match 'was not changed'
            Assert-KeptCopy $p $r
            $r.New.Count | Should Be 0
        }
    }
    It 'keeps the new file when the replace fails and the file is missing' {
        Use-PrefFile { param($p)
            $r = Invoke-PrivateSet $p { param($f, $n, $op, $items) if ($op -eq 'ReplaceFile') { [IO.File]::Delete($items[1]); throw 'replace failed' } }
            $r.Output | Should Be ''
            $r.Error | Should Match 'replace failed'
            $r.Error | Should Match 'MISSING'
            $r.Error | Should Match "Don't start Felix"
            $r.Error | Should Match 'tell the user'
            $r.Error | Should Not Match 'was not changed'
            [IO.File]::Exists($p.File) | Should Be $false
            Assert-KeptCopy $p $r
            $r.New.Count | Should Be 1
            Assert-Named $r.Error $r.New[0]
            $r.Error | Should Match 'private'
        }
    }
    foreach ($case in 'before', 'after') {
        It "reports a changed file, and leaves it alone, when the replace fails $case it takes effect" {
            Use-PrefFile { param($p)
                $r = if ($case -eq 'before') { Invoke-PrivateSet $p { param($f, $n, $op, $items) if ($op -eq 'ReplaceFile') { [IO.File]::WriteAllText($items[1], 'by someone else'); throw 'replace failed' } } }
                else { Invoke-PrivateSet $p $null { param($f, $n, $op) if ($op -eq 'ReplaceFile') { throw 'replace failed' } } }
                $r.Output | Should Be ''
                $r.Error | Should Match 'replace failed'
                $r.Error | Should Match 'has changed'
                $r.Error | Should Not Match 'was not changed'
                if ($case -eq 'before') { [IO.File]::ReadAllText($p.File) | Should BeExactly 'by someone else'; $r.New.Count | Should Be 1; Assert-Named $r.Error $r.New[0] }
                else { Get-Value $p 'properties_memory/min_score' | Should Be '70' }
                Assert-KeptCopy $p $r
            }
        }
    }
    It 'keeps the new file when the replace fails and the file can''t be read' {
        Use-PrefFile { param($p)
            $r = Invoke-PrivateSet $p { param($f, $n, $op, $items)
                if ($op -eq 'ReplaceFile') { [void]$global:Locks.Add((New-Object IO.FileStream($items[1], 'Open', 'Read', 'None'))); throw 'replace failed' }
            }
            $r.Error | Should Match 'replace failed'
            $r.Error | Should Match "couldn't be read"
            $r.Error | Should Not Match 'was not changed'
            Assert-KeptCopy $p $r
            $r.New.Count | Should Be 1
            Assert-Named $r.Error $r.New[0]
        }
    }
    # A lock that allows reading but not deleting.
    $lock = '[void]$global:Locks.Add((New-Object IO.FileStream($new, "Open", "Read", "Read")));'
    It 'keeps the replace error when the new file is locked and can''t be removed' {
        Use-PrefFile { param($p)
            $r = Invoke-PrivateSet $p ([scriptblock]::Create("param(`$f, `$n, `$op, `$items) if (`$op -eq 'ReplaceFile') { `$new = `$items[0]; $lock throw 'replace failed' }"))
            $r.Error | Should Match 'replace failed'
            $r.Error | Should Match 'was not changed'
            $r.New.Count | Should Be 1
            Assert-Named $r.Error $r.New[0]
            Assert-KeptCopy $p $r
        }
    }
    It 'keeps an earlier error when the new file can''t be removed' {
        Use-PrefFile { param($p)
            $r = Invoke-PrivateSet $p ([scriptblock]::Create("param(`$f, `$n, `$op) if (`$n -eq 2) { `$new = [IO.Directory]::GetFiles(`"`$(`$f.Root)\prefs`", '*.new-*')[0]; $lock `$f.Processes = @([pscustomobject]@{ Name = 'felix'; Id = 46 }) }"))
            $r.Error | Should Match 'running.*46'
            $r.Error | Should Match 'was not changed'
            $r.New.Count | Should Be 1
            Assert-Named $r.Error $r.New[0]
            Assert-KeptCopy $p $r
        }
    }
    It 'keeps a good result when a leftover new file can''t be removed' {
        Use-PrefFile { param($p)
            $r = Invoke-PrivateSet $p $null ([scriptblock]::Create("param(`$f, `$n, `$op, `$items) if (`$op -eq 'ReplaceFile') { `$new = `$items[0]; [IO.File]::WriteAllText(`$new, 'x'); $lock }"))
            $r.Error | Should Be ''
            $r.Output | Should Match "min_score: '50' -> '70'"
            $r.Output | Should Match '(?m)^Saved'
            $r.New.Count | Should Be 1
            Assert-Named $r.Output $r.New[0]
        }
    }
    It 'doesn''t replace the file when the kept copy is wrong' {
        Use-PrefFile { param($p)
            $r = Invoke-PrivateSet $p { param($f, $n, $op) if ($n -eq 2) { [IO.File]::WriteAllText([IO.Directory]::GetFiles("$($f.Root)\keep")[0], 'damaged') } }
            $r.Output | Should Be ''
            @($p.Fake.Calls -like 'ReplaceFile*').Count | Should Be 0
            $r.Error | Should Match 'was not changed'
            $r.Error | Should Match 'does NOT match'
            Assert-Named $r.Error $r.Kept[0]
            Get-Value $p 'properties_memory/min_score' | Should Be '50'
        }
    }
    It 'doesn''t overwrite a change made to the file since it was read' {
        Use-PrefFile { param($p)
            $r = Invoke-PrivateSet $p { param($f, $n, $op) if ($n -eq 2) { [IO.File]::WriteAllText("$($f.Root)\prefs\felix_prefs.fprefx", 'by someone else') } }
            $r.Output | Should Be ''
            @($p.Fake.Calls -like 'ReplaceFile*').Count | Should Be 0
            [IO.File]::ReadAllText($p.File) | Should BeExactly 'by someone else'
            $r.Error | Should Match 'has changed'
            $r.Error | Should Not Match 'was not changed'
            Assert-KeptCopy $p $r
        }
    }
    It 'refuses when Felix starts between the check and the save' {
        Use-PrefFile { param($p)
            $p.Fake.Before = { param($f, $n, $op) if ($n -eq 2) { $f.Processes = @([pscustomobject]@{ Name = 'felix'; Id = 44 }) } }
            { Invoke-Set $p @('properties_memory/min_score=70') } | Should Throw 'running'
            [IO.File]::ReadAllText($p.File) | Should Be $Xml
        }
    }
}
