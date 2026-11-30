. "$PSScriptRoot\FakeSystem.ps1"
. "$PSScriptRoot\..\scripts\lib\QACommon.ps1"
. "$PSScriptRoot\..\scripts\lib\FelixPrefs.ps1"
$ScriptDir = (Resolve-Path "$PSScriptRoot\..\scripts").Path

# Characters that culture comparison ignores, and half of a surrogate pair.
$Zwj = [string][char]0x200D; $Shy = [string][char]0xAD; $Nul = [string][char]0
$Header = "Windows Registry Editor Version 5.00`r`n"
$RootLine = '[HKEY_CURRENT_USER\Software\AssistantSuite]'

Describe 'Registry text that looks the same' {
    $pairs = [ordered]@{
        'a zero-width joiner' = '"ab"', "`"a${Zwj}b`""; 'a soft hyphen' = '"ab"', "`"a${Shy}b`""; 'NUL' = '"ab"', "`"a${Nul}b`""
        'two different half surrogates' = "`"$([char]0xD800)`"", "`"$([char]0xD801)`""; 'letter case' = '"ab"', '"aB"'
    }
    foreach ($name in $pairs.Keys) {
        $inBackup, $other = $pairs[$name]
        It "-Verify reports a value that differs only by $name" {
            Use-Profile { param($p)
                $p.Fake.Keys["$Suite\Felix"]['Text'] = $inBackup
                Invoke-Backup $p
                (Invoke-Restore $p -Verify).Ok | Should Be $true
                $p.Fake.Keys["$Suite\Felix"]['Text'] = $other
                (Invoke-Restore $p -Verify).Ok | Should Be $false
            }
        }
    }
    It 'the check after the restore sees it, and rolls back' {
        Use-Profile { param($p)
            $p.Fake.Keys["$Suite\Felix"]['Lang'] = '"ab"'
            Invoke-Backup $p
            Set-StateB $p
            $b = Get-State $p
            $bad = "`"a${Zwj}b`""
            $p.Fake.After = [scriptblock]::Create("param(`$f, `$n, `$op, `$items) if (`$op -eq 'ImportFile' -and `$items[0] -notlike '*before.reg') { `$f.Keys['$Suite\Felix']['Lang'] = '$bad' }")
            (Invoke-Restore $p).Ok | Should Be $false
            Assert-Same (Get-State $p) $b
        }
    }
    It 'the check after a rollback sees it, and says NOT put back' {
        Use-Profile { param($p)
            Invoke-Backup $p
            Set-StateB $p
            $p.Fake.Keys["$Suite\Felix"]['Lang'] = '"ab"'
            $bad = "`"a${Zwj}b`""
            # The folder swap fails, and then each rollback import writes the wrong value.
            $p.Fake.Before = { param($f, $n, $op, $items) if ($op -eq 'MoveFolder' -and $items[0] -like '*\new\html') { throw 'simulated failure' } }
            $p.Fake.After = [scriptblock]::Create("param(`$f, `$n, `$op, `$items) if (`$op -eq 'ImportFile' -and `$items[0] -like '*before.reg') { `$f.Keys['$Suite\Felix']['Lang'] = '$bad' }")
            (Invoke-Restore $p).Text | Should Match 'registry: NOT put back'
        }
    }
    It 'treats key names as different unless only letter case differs' {
        $a = New-TextTable; $a["$SuiteKey\FelixInterface"] = 'x'
        $b = New-TextTable; $b["$SuiteKey\Felix${Zwj}Interface"] = 'x'
        $c = New-TextTable; $c["$($SuiteKey.ToUpperInvariant())\FELIXINTERFACE"] = 'x'
        @(Compare-RegKeys $a $b).Count | Should Be 2
        @(Compare-RegKeys $a $c).Count | Should Be 0
        Test-KeyInScope "$SuiteKey\Felix$Zwj" | Should Be $false
        Test-KeyInScope "$SuiteKey\fooINTERFACE\sub" | Should Be $true
        Test-KeyInScope "$SuiteKey\FelixOther" | Should Be $false
    }
    It 'keeps two files whose names differ only by a zero-width joiner' {
        Use-Profile { param($p)
            Write-TestFile "$($p.Live)\prefs\ab.txt" 'one'
            Write-TestFile "$($p.Live)\prefs\a${Zwj}b.txt" 'two'
            (Get-FolderFiles "$($p.Live)\prefs").Count | Should Be 4
            Invoke-Backup $p
            [IO.File]::Delete("$($p.Live)\prefs\a${Zwj}b.txt")
            (Invoke-Restore $p -Verify).Ok | Should Be $false
        }
    }
    It 'accepts only the exact manifest header' {
        Use-Profile { param($p)
            Invoke-Backup $p
            Edit-Manifest $p { param($t) $t.Replace('# felix-prefs-backup 2', "# felix-prefs$([char]0x200D)-backup 2") }
            (Invoke-Restore $p -Verify).Ok | Should Be $false
        }
    }
}

Describe 'Registry values in every format' {
    # Raw .reg data, as reg.exe writes it.
    $values = [ordered]@{
        '' = '"default"'
        '@' = '"a value named @"'
        'Path' = '"C:\\dir\\"'
        'Quotes' = '"say \"hi\" \\"'
        'a]b=c' = '"name with ] and ="'
        'q\"uote\\' = '"name with a quote and a backslash"'
        'Lines' = "`"one`r`n`r`ntwo`n[HKEY_CURRENT_USER\\Software\\Classes]`r`n[-HKEY_CURRENT_USER\\Software\\AssistantSuite\\Felix]`r`n\`"x\`"=1`r`n`""
        'Number' = 'dword:0000002a'
        'Bytes' = "hex:00,01,\`r`n  02,03"
        'Multi' = "hex(7):\`r`n  61,00,00,00,\`r`n  00,00"
        'Empty' = 'hex(2):'
        'Blank' = '""'
    }
    function Add-Values($p) { foreach ($v in $values.Keys) { $p.Fake.Keys["$Suite\Felix"][$v] = $values[$v] } }

    It 'go through a backup and a restore' {
        Use-Profile { param($p)
            Add-Values $p
            $a = Get-State $p
            Invoke-Backup $p
            (Invoke-Restore $p -Verify).Ok | Should Be $true
            Set-StateB $p
            $r = Invoke-Restore $p
            $r.Text | Should Match '^OK'
            Assert-Same (Get-State $p) $a
        }
    }
    It 'are put back by a rollback' {
        Use-Profile { param($p)
            Invoke-Backup $p
            Set-StateB $p
            Add-Values $p
            $b = Get-State $p
            $p.Fake.Before = { param($f, $n, $op, $items) if ($op -eq 'MoveFolder' -and $items[0] -like '*\new\html') { throw 'simulated failure' } }
            $r = Invoke-Restore $p
            $r.Text | Should Match 'registry: put back'
            Assert-Same (Get-State $p) $b
        }
    }
    It 'are different if only a blank line or a line ending in a value differs' {
        foreach ($other in "`"one`r`ntwo`"", "`"one`n`r`ntwo`"") {
            Use-Profile { param($p)
                $p.Fake.Keys["$Suite\Felix"]['Lines'] = "`"one`r`n`r`ntwo`""
                Invoke-Backup $p
                $p.Fake.Keys["$Suite\Felix"]['Lines'] = $other
                (Invoke-Restore $p -Verify).Ok | Should Be $false
            }
        }
    }
    $bad = [ordered]@{
        'a deleted key' = "[-HKEY_CURRENT_USER\Software\AssistantSuite\Felix]`r`n"; 'a deleted value' = "`"x`"=-`r`n"; 'a deleted default value' = "@=-`r`n"
        'a key outside the root' = "[HKEY_CURRENT_USER\Software\Classes]`r`n"; 'another hive' = "[HKEY_LOCAL_MACHINE\Software\AssistantSuite]`r`n"
        'a similar key' = "[HKEY_CURRENT_USER\Software\AssistantSuiteX]`r`n"; 'an indented key' = " [HKEY_CURRENT_USER\Software\AssistantSuite\A]`r`n"
        'an empty key part' = "[HKEY_CURRENT_USER\Software\AssistantSuite\\A]`r`n"
        'an unfinished string' = "`"x`"=`"abc`r`n"; 'an unfinished name' = "`"x=`"abc`"`r`n"; 'text after a string' = "`"x`"=`"abc`"def`r`n"
        'a bad escape' = "`"x`"=`"a\nb`"`r`n"; 'a short dword' = "`"x`"=dword:12`r`n"; 'hex cut short' = "`"x`"=hex:00,\`r`n"; 'bad hex' = "`"x`"=hex:0g`r`n"
        'an unknown type' = "`"x`"=qword:1`r`n"; 'plain text' = "abc`r`n"; 'no final line break' = '"x"="abc"'
        'the same key twice' = "[HKEY_CURRENT_USER\software\ASSISTANTSUITE]`r`n"
    }
    foreach ($name in $bad.Keys) {
        $text = $bad[$name]
        It "refuses $name" {
            $root = New-Sandbox
            try {
                Write-Utf16 "$root\a.reg" "$Header`r`n$RootLine`r`n`"ok`"=`"1`"`r`n$text"
                { Read-RegFile "$root\a.reg" $SuiteKey } | Should Throw
            } finally { Remove-Sandbox $root }
        }
    }
    It 'refuses an odd number of bytes, a value before any key, and a missing root' {
        $root = New-Sandbox
        try {
            Write-Utf16 "$root\a.reg" "$Header`r`n$RootLine`r`n"
            (Read-RegFile "$root\a.reg" $SuiteKey).Count | Should Be 1
            [IO.File]::WriteAllBytes("$root\odd.reg", [byte[]]([IO.File]::ReadAllBytes("$root\a.reg") + 0))
            Write-Utf16 "$root\early.reg" "$Header`"x`"=`"1`"`r`n$RootLine`r`n"
            Write-Utf16 "$root\none.reg" "$Header`r`n[HKEY_CURRENT_USER\Software\AssistantSuite\Felix]`r`n"
            foreach ($f in 'odd', 'early', 'none') { { Read-RegFile "$root\$f.reg" $SuiteKey } | Should Throw }
        } finally { Remove-Sandbox $root }
    }
}

Describe 'Limits on registry changes' {
    foreach ($key in $FelixKey, "$SuiteKey\FelixWordInterface", 'hkcu\software\assistantsuite\felixexcelinterface') {
        It "lets $key be deleted" { Assert-DeletableKey $key }
    }
    foreach ($key in 'HKCU', 'HKCU\Software', $SuiteKey, "$SuiteKey\", "$FelixKey\", "$FelixKey\Recent", "$SuiteKey\FelixX", "$SuiteKey\Felix$Zwj", "$SuiteKey\Other",
        "$SuiteKey\FelixWordInterface\PROPERTIES", "$SuiteKey\Sub\XInterface", "$SuiteKey\Interfaces", "$SuiteKey\X${Zwj}Interface$Zwj", "HKLM\Software\AssistantSuite\Felix", '', "$FelixKey`n", "$SuiteKey\a`"Interface") {
        It "refuses to delete '$($key -replace '[^ -~]', '?')'" {
            $fake = $null
            { Assert-DeletableKey $key } | Should Throw
        }
    }
    It 'exports only AssistantSuite and Felix' {
        Assert-ExportableKey $SuiteKey
        Assert-ExportableKey $FelixKey
        foreach ($key in 'HKCU', 'HKCU\Software', "$FelixKey\Recent", "$SuiteKey\FelixWordInterface", "$SuiteKey$Zwj", '') { { Assert-ExportableKey $key } | Should Throw }
    }
    It 'imports only a full path to a valid AssistantSuite export' {
        $root = New-Sandbox
        try {
            Write-Utf16 "$root\a.reg" "$Header`r`n$RootLine`r`n`"ok`"=`"1`"`r`n"
            Copy-Item "$root\a.reg" "$root\a.txt"
            Write-Utf16 "$root\other.reg" "$Header`r`n$RootLine`r`n[HKEY_CURRENT_USER\Software\Classes]`r`n"
            Write-Utf16 "$root\delete.reg" "$Header`r`n$RootLine`r`n[-HKEY_CURRENT_USER\Software\AssistantSuite\Felix]`r`n"
            Assert-ImportableFile "$root\a.reg"
            foreach ($f in "$root\a.txt", "$root\other.reg", "$root\delete.reg", "$root\none.reg", 'a.reg', '\a.reg', 'C:a.reg', $root, '') { { Assert-ImportableFile $f } | Should Throw }
            Push-Location -LiteralPath $root
            try { { Assert-ImportableFile 'a.reg' } | Should Throw } finally { Pop-Location }
        } finally { Remove-Sandbox $root }
    }
}

Describe 'Restore: a live key that can''t be deleted' {
    It 'refuses before any change' {
        Use-Profile { param($p)
            Invoke-Backup $p
            Set-StateB $p
            $p.Fake.Keys["$Suite\a`"Interface"] = (New-FakeKeys)
            $b = Get-State $p
            $r = Invoke-Restore $p
            $r.Ok | Should Be $false
            $r.Text | Should Match 'Refusing to delete'
            $r.Text | Should Match 'Nothing was changed'
            (Get-Changes $p).Count | Should Be 0
            Assert-Same (Get-State $p) $b
        }
    }
}

Describe 'Limits on folder removal' {
    $id = 'a1b2c3d4'
    $names = "Felix-qa-restore-20300102-030405-$id", ('felix-verify-' + 'a' * 32), "prefs-backup.partial-$id"
    foreach ($name in $names) {
        It "lets $name be removed" {
            $root = New-Sandbox
            try {
                [void][IO.Directory]::CreateDirectory("$root\$name")
                Assert-RemovableFolder "$root\$name" "$root\Felix"
            } finally { Remove-Sandbox $root }
        }
    }
    foreach ($name in 'prefs', 'Felix', "x$($names[0])", "$($names[0])x", 'Felix-qa-restore-1', ('felix-verify-' + 'a' * 31), "prefs.partial-${id}0", ".partial-$id", "$($names[0])$Zwj") {
        It "refuses '$($name -replace '[^ -~]', '?')'" {
            $root = New-Sandbox
            try {
                [void][IO.Directory]::CreateDirectory("$root\$name")
                { Assert-RemovableFolder "$root\$name" "$root\Live" } | Should Throw
            } finally { Remove-Sandbox $root }
        }
    }
    It 'refuses a drive, a relative path, a missing folder, a file, a link, and paths that need resolving' {
        $root = New-Sandbox
        try {
            $good = $names[0]
            [void][IO.Directory]::CreateDirectory("$root\$good\sub")
            [IO.File]::WriteAllText("$root\$($names[1])", 'a file')
            $link = "$root\$($names[2])"
            [void](New-Item -ItemType Junction -Path $link -Value "$root\$good")
            try {
                foreach ($path in 'C:\', 'C:', '\', '', $good, "\$good", "C:$good", "$root\none\$good", "$root\$($names[1])", $link, "$root\x\..\$good", "$root\$good\sub\..") {
                    { Assert-RemovableFolder $path "$root\Live" } | Should Throw
                }
            } finally { [IO.Directory]::Delete($link) }
        } finally { Remove-Sandbox $root }
    }
    It 'refuses the live folder, and anything inside or above it, even if the name matches' {
        $root = New-Sandbox
        try {
            $dir = "$root\$($names[0])"
            [void][IO.Directory]::CreateDirectory("$dir\Felix\$($names[1])")
            { Assert-RemovableFolder $dir $dir } | Should Throw
            { Assert-RemovableFolder $dir $dir.ToUpperInvariant() } | Should Throw
            { Assert-RemovableFolder $dir "$dir\Felix" } | Should Throw
            { Assert-RemovableFolder "$dir\Felix\$($names[1])" "$dir\Felix" } | Should Throw
            foreach ($live in '', 'Felix') { { Assert-RemovableFolder $dir $live } | Should Throw }
        } finally { Remove-Sandbox $root }
    }
}

Describe 'Finding processes' {
    $all = @([pscustomobject]@{ Name = 'Felix'; Id = 1 }, [pscustomobject]@{ Name = 'felix2'; Id = 2 }, [pscustomobject]@{ Name = 'WINWORD'; Id = 3 })
    It 'matches whole names and ignores letter case' {
        @(Select-ProcessByName $all @('felix', 'winword') | ForEach-Object Id) -join ',' | Should Be '1,3'
        @(Select-ProcessByName $all @('excel')).Count | Should Be 0
        @(Select-ProcessByName $all @("felix$Zwj")).Count | Should Be 0
        @(Select-ProcessByName $all @('felix*')).Count | Should Be 0
    }
    It 'never takes an empty or unreadable list to mean that nothing is running' {
        { Select-ProcessByName @() @('felix') } | Should Throw
        { Select-ProcessByName $null @('felix') } | Should Throw
        { Select-ProcessByName ($all + [pscustomobject]@{ Name = ''; Id = 9 }) @('felix') } | Should Throw
        { Select-ProcessByName ($all + $null) @('felix') } | Should Throw
    }
}

Describe 'The real system layer (read from source, never loaded)' {
    $ast = [Management.Automation.Language.Parser]::ParseFile("$ScriptDir\lib\LiveSystem.ps1", [ref]$null, [ref]$null)
    $type = $ast.Find({ param($n) $n -is [Management.Automation.Language.TypeDefinitionAst] }, $true)
    $first = @{ ExportKey = 'Assert-ExportableKey $Key'; DeleteKey = 'Assert-DeletableKey $Key'; ImportFile = 'Assert-ImportableFile $File'; RemoveTree = 'Assert-RemovableFolder $Path $this.LiveRoot' }
    foreach ($name in $first.Keys) {
        It "$name checks its arguments before anything else" {
            $m = $type.Members | Where-Object { $_.Name -eq $name }
            $m.Body.EndBlock.Statements[0].Extent.Text | Should BeExactly $first[$name]
        }
    }
    It 'ListProcesses lists every process, stops on an error, and uses the shared filter' {
        $text = ($type.Members | Where-Object { $_.Name -eq 'ListProcesses' }).Body.Extent.Text
        $text | Should Match ([regex]::Escape('Select-ProcessByName @(Get-Process -ErrorAction Stop) $Names'))
    }
    foreach ($file in Get-ChildItem -LiteralPath $ScriptDir -Recurse -Filter *.ps1) {
        $file = $file.FullName
        It "$(Split-Path $file -Leaf) hides no Get-Process error, and asks for no name or ID" {
            $a = [Management.Automation.Language.Parser]::ParseFile($file, [ref]$null, [ref]$null)
            foreach ($c in $a.FindAll({ param($n) $n -is [Management.Automation.Language.CommandAst] -and $n.GetCommandName() -eq 'Get-Process' }, $true)) {
                $c.Extent.Text | Should BeExactly 'Get-Process -ErrorAction Stop'
            }
        }
    }
}

Describe 'Files the reviewer checked by hand' {
    It 'refuses before any change when a live file can''t be read' {
        Use-Profile { param($p)
            Invoke-Backup $p
            Set-StateB $p
            $b = Get-State $p
            $lock = New-Object IO.FileStream("$($p.Live)\prefs\felix_prefs.fprefx", 'Open', 'Read', 'None')
            try {
                (Invoke-Restore $p).Ok | Should Be $false
                (Get-Changes $p).Count | Should Be 0
                { Invoke-Backup $p "$($p.Root)\safe\second" } | Should Throw
                [IO.Directory]::Exists("$($p.Root)\safe\second") | Should Be $false
            } finally { $lock.Dispose() }
            Assert-Same (Get-State $p) $b
        }
    }
    It 'puts everything back when a live file is readable but its folder can''t be renamed' {
        Use-Profile { param($p)
            Invoke-Backup $p
            Set-StateB $p
            $b = Get-State $p
            $lock = New-Object IO.FileStream("$($p.Live)\html\en\added.txt", 'Open', 'Read', 'Read')
            try { $r = Invoke-Restore $p } finally { $lock.Dispose() }
            $r.Ok | Should Be $false
            foreach ($part in 'prefs', 'html', 'registry') { $r.Text | Should Match "${part}: put back" }
            Assert-Same (Get-State $p) $b
        }
    }
    It 'backs up and restores read-only and hidden files' {
        Use-Profile { param($p)
            $file = Get-Item -LiteralPath "$($p.Live)\prefs\rules.frules"
            $file.Attributes = 'ReadOnly, Hidden'
            $a = Get-State $p
            Invoke-Backup $p
            $file.Attributes = 'Normal'
            Set-StateB $p
            (Get-Item -LiteralPath "$($p.Live)\prefs\felix_prefs.fprefx").Attributes = 'ReadOnly, Hidden'
            $r = Invoke-Restore $p
            $r.Text | Should Not Match 'NOTE'
            $r.Ok | Should Be $true
            Assert-Same (Get-State $p) $a
            (Get-SafetyFolders $p).Count | Should Be 0
        }
    }
    It 'reads an old-format manifest with a UTF-8 BOM' {
        Use-Profile { param($p)
            $a = Get-State $p
            Invoke-Backup $p
            ConvertTo-OldFormat $p
            $f = "$($p.Backup)\hashes.txt"
            [IO.File]::WriteAllText($f, [IO.File]::ReadAllText($f), (New-Object Text.UTF8Encoding($true)))
            [IO.File]::ReadAllBytes($f)[0] | Should Be 0xEF
            Set-StateB $p
            (Invoke-Restore $p).Ok | Should Be $true
            Assert-Same (Get-State $p) $a
        }
    }
    It 'restores an empty prefs folder as an empty folder' {
        Use-Profile { param($p)
            Remove-Item -LiteralPath "$($p.Live)\prefs\*" -Force
            $a = Get-State $p
            Invoke-Backup $p
            [IO.File]::ReadAllText("$($p.Backup)\hashes.txt") | Should Match '# prefs present'
            Write-TestFile "$($p.Live)\prefs\new.txt" 'B'
            (Invoke-Restore $p).Ok | Should Be $true
            Assert-Same (Get-State $p) $a
        }
    }
}
