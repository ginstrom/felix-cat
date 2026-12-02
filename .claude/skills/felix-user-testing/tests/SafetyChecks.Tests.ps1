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

Describe 'Line breaks inside registry values are refused' {
    # Raw .reg text. Each has SECRET, which must never be printed.
    $texts = [ordered]@{
        'CRLF' = 'a', "`"SECRET`r`ntwo`""; 'LF' = 'a', "`"SECRET`ntwo`""; 'CR' = 'a', "`"SECRET`rtwo`""
        'a blank line' = 'a', "`"SECRET`r`n`r`ntwo`""
        'a key-like line' = 'a', "`"SECRET`r`n[HKEY_CURRENT_USER\\Software\\Classes]`r`n\`"x\`"=\`"y\`"`r`n`""
        'a deletion-like line' = 'a', "`"SECRET`r`n[-HKEY_CURRENT_USER\\Software\\AssistantSuite\\Felix]`r`n`""
        'a line break in the value name' = "SECRET`r`nname", '"x"'
        'an LF in the value name' = "SECRET`nname", 'dword:00000001'
    }
    function Assert-Refused([string]$Text, [string]$File) {
        $Text | Should Match ([regex]::Escape($File))
        $Text | Should Match 'line \d+'
        $Text | Should Match ([regex]::Escape($FelixKey))
        $Text | Should Match 'line break'
        $Text | Should Not Match 'SECRET'
    }
    foreach ($name in $texts.Keys) {
        $value, $data = $texts[$name]
        It "by a backup, which leaves nothing behind: $name" {
            Use-Profile { param($p)
                $p.Fake.Keys[$FelixKey][$value] = $data
                $b = Get-State $p
                $message = ''
                try { Invoke-Backup $p } catch { $message = "$_" }
                Assert-Refused $message '.reg'
                @([IO.Directory]::GetFileSystemEntries((Split-Path $p.Backup))).Count | Should Be 0
                Assert-Same (Get-State $p) $b
            }
        }
        It "by -Verify and a restore, when the live registry has one: $name" {
            Use-Profile { param($p)
                Invoke-Backup $p
                Set-StateB $p
                $p.Fake.Keys[$FelixKey][$value] = $data
                $b = Get-State $p
                $r = Invoke-Restore $p -Verify
                $r.Ok | Should Be $false
                Assert-Refused $r.Text 'live.reg'
                $r = Invoke-Restore $p
                $r.Ok | Should Be $false
                Assert-Refused $r.Text 'before.reg'
                $r.Text | Should Match 'Nothing was changed'
                (Get-Changes $p).Count | Should Be 0
                (Get-SafetyFolders $p).Count | Should Be 0
                Assert-Same (Get-State $p) $b
            }
        }
        It "by -Verify, a restore and an import, when the backup has one: $name" {
            Use-Profile { param($p)
                Invoke-Backup $p
                foreach ($file in 'felix.reg', 'assistantsuite.reg') {
                    $f = "$($p.Backup)\$file"
                    Write-Utf16 $f ((Read-Utf16 $f).Replace("\AssistantSuite\Felix]`r`n", "\AssistantSuite\Felix]`r`n`"$value`"=$data`r`n"))
                    $h = (Get-FileHash -LiteralPath $f).Hash
                    Edit-Manifest $p { param($x) $x -replace "(?m)^[0-9A-F]{64}  $([regex]::Escape($file))", "$h  $file" }
                }
                Set-StateB $p
                $b = Get-State $p
                foreach ($verify in $true, $false) {
                    $r = Invoke-Restore $p -Verify:$verify
                    $r.Ok | Should Be $false
                    Assert-Refused $r.Text '.reg'
                }
                $message = ''
                try { $p.Fake.ImportFile("$($p.Backup)\assistantsuite.reg") } catch { $message = "$_" }
                Assert-Refused $message 'assistantsuite.reg'
                (Get-Changes $p).Count | Should Be 0
                (Get-SafetyFolders $p).Count | Should Be 0
                Assert-Same (Get-State $p) $b
            }
        }
        It "in a rollback, which says what it couldn't check: $name" {
            Use-Profile { param($p)
                Invoke-Backup $p
                Set-StateB $p
                $global:HookData = @{ Value = $value; Data = $data; Key = $FelixKey }
                $p.Fake.Before = { param($f, $n, $op, $items) if ($op -eq 'MoveFolder' -and $items[0] -like '*\new\html') { throw 'simulated failure' } }
                # Something writes the value again after each rollback import.
                $p.Fake.After = { param($f, $n, $op, $items) if ($op -eq 'ImportFile' -and $items[0] -like '*before.reg') { $f.Keys[$global:HookData.Key][$global:HookData.Value] = $global:HookData.Data } }
                $r = Invoke-Restore $p
                $r.Ok | Should Be $false
                $r.Text | Should Not Match '(?m)^registry: put back'
                $r.Text | Should Match "(?m)^registry: NOT put back.*couldn't compare the keys"
                Assert-Refused $r.Text 'check-2.reg'
            }
        }
    }
}

Describe 'Limits on registry changes' {
    foreach ($key in $FelixKey, "$SuiteKey\FelixWordInterface", 'hkcu\software\assistantsuite\felixexcelinterface') {
        It "lets $key be deleted" { Assert-DeletableKey $key }
    }
    foreach ($key in 'HKCU', 'HKCU\Software', $SuiteKey, "$SuiteKey\", "$FelixKey\", "$FelixKey\Recent", "$SuiteKey\FelixX", "$SuiteKey\Felix$Zwj", "$SuiteKey\Other",
        "$SuiteKey\FelixWordInterface\PROPERTIES", "$SuiteKey\Sub\XInterface", "$SuiteKey\Interfaces", "$SuiteKey\X${Zwj}Interface$Zwj", "HKLM\Software\AssistantSuite\Felix", '', "$FelixKey`n", "$SuiteKey\a`"Interface") {
        It "refuses to delete '$($key -replace '[^ -~]', '?')'" {
            { Assert-DeletableKey $key } | Should Throw
        }
    }
    It 'exports only AssistantSuite and Felix' {
        $root = New-Sandbox
        try {
            $dir = "$root\felix-verify-" + 'a' * 32
            [void][IO.Directory]::CreateDirectory($dir)
            foreach ($key in $SuiteKey, $FelixKey) { Assert-ExportableKey $key "$dir\a.reg" "$root\Felix" }
            foreach ($key in 'HKCU', 'HKCU\Software', "$FelixKey\Recent", "$SuiteKey\FelixWordInterface", "$SuiteKey$Zwj", '') {
                { Assert-ExportableKey $key "$dir\a.reg" "$root\Felix" } | Should Throw 'Refusing to export registry key'
            }
        } finally { Remove-Sandbox $root }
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

Describe 'Rollback when registry steps fail' {
    $three = 'FelixExcelInterface', 'FelixWordInterface', 'Felix'   # in the order they are deleted

    # With -Always, the hook applies from the start. Otherwise the html swap
    # fails, and the hook applies only in the rollback. With -Leftover, each key
    # in the backup has a value that isn't in state B, so a key the rollback
    # can't delete keeps that value.
    function Test-Rollback([string]$Hook, [string]$Expect, [switch]$Always, [switch]$Leftover) {
        Use-Profile { param($p)
            $p.Fake.Keys["$Suite\FelixExcelInterface"] = New-FakeKeys
            if ($Leftover) { foreach ($name in $three) { $p.Fake.Keys["$Suite\$name"]['OnlyInA'] = '"A"' } }
            Invoke-Backup $p
            Set-StateB $p
            foreach ($name in $three) { $p.Fake.Keys["$Suite\$name"].Remove('OnlyInA') }
            $b = Get-State $p
            $before = New-FakeKeys
            foreach ($key in $p.Fake.Keys.Keys) { $before[$key] = New-FakeKeys $p.Fake.Keys[$key] }

            $code = 'param($f, $n, $op, $items) '
            if ($Always) { $code += $Hook }
            else {
                $code += 'if ($op -eq "MoveFolder" -and $items[0] -like "*\new\html") { throw "simulated failure" }; '
                $code += 'if (@($f.Calls -like "MoveFolder*\new\html*").Count) { ' + $Hook + ' }'
            }
            $p.Fake.Before = [scriptblock]::Create($code)
            $r = Invoke-Restore $p
            $r.Ok | Should Be $false
            $r.Text | Should Not Match 'OUTSIDE SANDBOX'
            foreach ($part in 'prefs', 'html') { $r.Text | Should Match "(?m)^${part}: put back" }

            # Every key and value of state B is live again.
            foreach ($key in $before.Keys) {
                if (-not $p.Fake.Keys.Contains($key)) { throw "key is missing: $key" }
                foreach ($v in $before[$key].Keys) {
                    if (-not $p.Fake.Keys[$key].Contains($v) -or -not (Test-SameText $p.Fake.Keys[$key][$v] $before[$key][$v])) { throw "value is missing or wrong: $key $v" }
                }
            }
            # A failed delete must stop the restore before its own import.
            if ($Always) { @($p.Fake.Calls | Where-Object { $_ -like 'ImportFile*' -and $_ -notlike '*before.reg' }).Count | Should Be 0 }

            $same = [string]::Equals((Get-State $p), $b, 'Ordinal')
            if ($Expect -ceq 'put back') {
                $same | Should Be $true
                $r.Text | Should Match '(?m)^registry: put back'
            } else {
                $r.Text | Should Not Match '(?m)^registry: put back'
                $r.Text | Should Match '(?m)^registry: NOT put back.*before\.reg'
                if ($Expect) { $r.Text | Should Match $Expect }
            }
        }
    }

    foreach ($name in $three) {
        foreach ($how in "throw 'exit 5'", "throw 'access denied'") {
            $hook = "if (`$op -eq 'DeleteKey' -and `$items[0] -like '*\$name') { $how }"
            $shown = if ($name -eq 'Felix') { 'Suite\\Felix\b' } else { $name }
            It "puts everything back when $name can never be deleted ($how)" { Test-Rollback $hook 'put back' -Always }
            It "brings back every value, and reports the leftover, when the rollback can't delete $name ($how)" { Test-Rollback $hook $shown -Leftover }
            It "says 'put back' when the rollback can't delete $name ($how) but nothing is left over" { Test-Rollback $hook 'put back' }
        }
    }
    It 'brings back every value when the rollback can''t delete any key' { Test-Rollback "if (`$op -eq 'DeleteKey') { throw 'exit 5' }" 'reg delete of .*FelixWordInterface failed \(5\).*Suite\\Felix failed \(5\)' -Leftover }
    It 'brings back every value when listing the keys throws' { Test-Rollback "if (`$op -eq 'ListSubKeys') { throw 'no listing' }" 'no listing' -Leftover }
    It 'puts everything back when listing the keys throws but nothing is left over' { Test-Rollback "if (`$op -eq 'ListSubKeys') { throw 'no listing' }" 'put back' }
    It 'still deletes a key when checking that it exists throws' { Test-Rollback "if (`$op -eq 'TestKey' -and `$items[0] -ne '$Suite') { throw 'no check' }" 'put back' -Leftover }
    It 'still imports, but doesn''t say put back, when nothing can be checked' { Test-Rollback "if (`$op -eq 'TestKey') { throw 'no check' }" 'no check' -Leftover }
    It 'brings back every value when a key with a name that can''t be deleted appears' {
        Test-Rollback "`$f.Keys['$Suite\a`"Interface'] = New-FakeKeys" 'Refusing to delete' -Leftover
    }
}

Describe 'Registry files that go bad after they were checked' {
    $damage = [ordered]@{
        'damaged' = { param($f) [IO.File]::WriteAllText($f, 'not a registry export') }
        'missing' = { param($f) [IO.File]::Delete($f) }
        'valid but different' = { param($f) Write-Utf16 $f ((Read-Utf16 $f).Replace('"Lang"=', '"Lang2"=')) }
        'valid but without a key' = { param($f) Write-Utf16 $f ((Read-Utf16 $f) -replace '(?s)\[[^\]]*\\Recent\][^\[]*', '') }
    }
    # A hook runs outside this scope, so keep what it needs in a global.
    function Set-Hook($p, $Break) { $global:HookData = @{ Break = $Break; Keys = $null; At = 0; Profile = $p } }

    foreach ($name in $damage.Keys) {
        It "the rollback deletes nothing when before.reg is $name" {
            Use-Profile { param($p)
                Invoke-Backup $p
                Set-StateB $p
                Set-Hook $p $damage[$name]
                $p.Fake.Before = { param($f, $n, $op, $items)
                    if ($op -eq 'MoveFolder' -and $items[0] -like '*\new\html') {
                        & $global:HookData.Break "$(Split-Path (Split-Path $items[0]))\before.reg"
                        $global:HookData.Keys = (Get-State $global:HookData.Profile) -replace '(?s)\A.*?(?=HKCU)', ''
                        $global:HookData.At = $n
                        throw 'simulated failure'
                    }
                }
                $r = Invoke-Restore $p
                $r.Ok | Should Be $false
                $later = @($p.Fake.Calls | Select-Object -Skip $global:HookData.At)
                @($later -like 'DeleteKey*').Count | Should Be 0
                @($later -like 'ImportFile*').Count | Should Be 0
                # The rollback left the keys as they were when the swap failed.
                Assert-Same ((Get-State $p) -replace '(?s)\A.*?(?=HKCU)', '') $global:HookData.Keys
                foreach ($part in 'prefs', 'html') { $r.Text | Should Match "(?m)^${part}: put back" }
                $r.Text | Should Not Match '(?m)^registry: put back'
                $r.Text | Should Match '(?m)^registry: NOT put back.*nothing was deleted or imported'
                $r.Text | Should Match 'before\.reg does NOT match'
                $r.Text | Should Not Match 'before\.reg matched'
                $r.Text | Should Not Match 'before\.reg: the previous keys'
            }
        }
        It "the restore changes no keys when the backup's file is $name just before the deletes" {
            Use-Profile { param($p)
                Invoke-Backup $p
                Set-StateB $p
                $b = Get-State $p
                Set-Hook $p $damage[$name]
                $p.Fake.Before = { param($f, $n, $op)
                    # The first listing is the check before the changes. The second is just before the deletes.
                    if ($op -eq 'ListSubKeys' -and @($f.Calls -like 'ListSubKeys*').Count -eq 2) { & $global:HookData.Break "$($global:HookData.Profile.Backup)\assistantsuite.reg" }
                }
                $r = Invoke-Restore $p
                $r.Ok | Should Be $false
                @($p.Fake.Calls -like 'DeleteKey*').Count | Should Be 0
                @($p.Fake.Calls -like 'ImportFile*').Count | Should Be 0
                Assert-Same (Get-State $p) $b
                $r.Text | Should Match 'assistantsuite\.reg'
                $r.Text | Should Match '(?m)^registry: put back.*before\.reg matched'
            }
        }
    }
    It 'the second attempt checks before.reg again' {
        Use-Profile { param($p)
            Invoke-Backup $p
            Set-StateB $p
            Set-Hook $p $damage['damaged']
            $p.Fake.Before = { param($f, $n, $op, $items)
                if ($op -eq 'MoveFolder' -and $items[0] -like '*\new\html') { throw 'simulated failure' }
                if ($op -eq 'ImportFile' -and $items[0] -like '*before.reg') { $global:HookData.At = $n; & $global:HookData.Break $items[0]; throw 'exit 5' }
            }
            $r = Invoke-Restore $p
            $later = @($p.Fake.Calls | Select-Object -Skip $global:HookData.At)
            @($later -like 'DeleteKey*').Count | Should Be 0
            @($later -like 'ImportFile*').Count | Should Be 0
            $r.Text | Should Match '(?m)^registry: NOT put back.*nothing was deleted or imported'
            $r.Text | Should Match 'before\.reg does NOT match'
        }
    }
    It 'doesn''t call before.reg a good copy even when the keys never changed' {
        Use-Profile { param($p)
            Invoke-Backup $p
            Set-StateB $p
            Set-Hook $p $damage['damaged']
            $p.Fake.Before = { param($f, $n, $op)
                if ($op -eq 'ListSubKeys' -and @($f.Calls -like 'ListSubKeys*').Count -eq 2) {
                    & $global:HookData.Break "$($global:HookData.Profile.Backup)\assistantsuite.reg"
                    & $global:HookData.Break ([IO.Directory]::GetFiles("$($f.Root)\appdata", 'before.reg', 'AllDirectories')[0])
                }
            }
            $r = Invoke-Restore $p
            $r.Text | Should Match '(?m)^registry: put back.*before\.reg does NOT match'
            $r.Text | Should Not Match 'before\.reg matched|before\.reg: the previous keys'
        }
    }
    It 'still deletes the new keys when there were none before' {
        Use-Profile { param($p)
            Invoke-Backup $p
            Set-StateB $p
            $p.Fake.Keys.Clear()
            $p.Fake.Before = { param($f, $n, $op, $items) if ($op -eq 'MoveFolder' -and $items[0] -like '*\new\html') { throw 'simulated failure' } }
            $r = Invoke-Restore $p
            $r.Text | Should Match '(?m)^registry: put back'
            @($p.Fake.Keys.Keys) -join ',' | Should Be $Suite
        }
    }
    It 'never takes a missing file name to mean that there were no keys' {
        Use-Profile { param($p)
            $keys = New-TextTable; $keys[$SuiteKey] = ''; $keys[$FelixKey] = 'x'
            $b = Get-State $p
            (@(Reset-FelixKeys $p.Fake '' $keys) -join '; ') | Should Match 'nothing was deleted or imported'
            Assert-Same (Get-State $p) $b
        }
    }
}

# Search results: checks that depended only on the text of a path.
Describe 'A backup folder inside the live folder, under another path' {
    foreach ($sub in 'prefs', 'html') {
        It "a restore refuses a backup in $sub, and keeps it" {
            Use-Profile { param($p)
                Invoke-Backup $p
                $inside = "$($p.Live)\$sub\backup"
                [IO.Directory]::Move($p.Backup, $inside)
                $link = "$($p.Root)\alias"
                [void](New-Item -ItemType Junction -Path $link -Value "$($p.Live)\$sub")
                try {
                    $p.Backup = "$link\backup"
                    $p.Fake.Calls.Clear()
                    $b = Get-State $p
                    $r = Invoke-Restore $p
                    $r.Ok | Should Be $false
                    $r.Text | Should Match 'inside'
                    (Get-Changes $p).Count | Should Be 0
                    Assert-Same (Get-State $p) $b
                    [IO.File]::Exists("$inside\hashes.txt") | Should Be $true
                } finally { [IO.Directory]::Delete($link) }
            }
        }
        It "a new backup refuses a folder in $sub, before it copies anything" {
            Use-Profile { param($p)
                $link = "$($p.Root)\alias"
                [void](New-Item -ItemType Junction -Path $link -Value "$($p.Live)\$sub")
                try {
                    $b = Get-State $p
                    # Stop before a copy into itself, in case the check is missing.
                    $p.Fake.Before = { param($f, $n, $op) if ($op -eq 'CopyTree') { throw 'reached the copy' } }
                    { Invoke-Backup $p "$link\backup" } | Should Throw 'inside'
                    Assert-Same (Get-State $p) $b
                    @([IO.Directory]::GetDirectories("$($p.Live)\$sub", 'backup*')).Count | Should Be 0
                } finally { [IO.Directory]::Delete($link) }
            }
        }
    }
}

Describe 'Files with the same name as a table member' {
    foreach ($name in 'Keys', 'keys', 'Values', 'Count') {
        It "go through a backup, -Verify, a restore and a rollback, and differences are found: $name" {
            Use-Profile { param($p)
                foreach ($sub in 'prefs', 'html') { Write-TestFile "$($p.Live)\$sub\$name" "$sub A" }
                $a = Get-State $p
                Invoke-Backup $p
                [IO.File]::ReadAllText("$($p.Backup)\hashes.txt") | Should MatchExactly "(?m)^[0-9A-F]{64}  prefs\\$name\r?$"
                (Invoke-Restore $p -Verify).Text | Should Match '^OK'

                foreach ($sub in 'prefs', 'html') {
                    $f = "$($p.Live)\$sub\$name"
                    # Changed, missing, and a difference in another file.
                    [IO.File]::WriteAllText($f, 'changed')
                    (Invoke-Restore $p -Verify).Text | Should Match "(?m)^MISMATCH differs: $sub\\$name\r?$"
                    [IO.File]::Delete($f)
                    (Invoke-Restore $p -Verify).Text | Should Match "(?m)^MISMATCH missing: $sub\\$name\r?$"
                    [IO.File]::WriteAllText($f, "$sub A")
                    Write-TestFile "$($p.Live)\$sub\other.txt" 'new'
                    (Invoke-Restore $p -Verify).Text | Should Match "(?m)^MISMATCH extra: $sub\\other\.txt\r?$"
                    [IO.File]::Delete("$($p.Live)\$sub\other.txt")
                }
                [IO.File]::WriteAllText("$($p.Live)\prefs\rules.frules", 'changed')
                (Invoke-Restore $p -Verify).Text | Should Match '(?m)^MISMATCH differs: prefs\\rules\.frules'

                Set-StateB $p
                foreach ($sub in 'prefs', 'html') { [IO.File]::WriteAllText("$($p.Live)\$sub\$name", "$sub B") }
                $b = Get-State $p
                $p.Fake.Before = { param($f, $n, $op, $items) if ($op -eq 'MoveFolder' -and $items[0] -like '*\new\html') { throw 'simulated failure' } }
                $r = Invoke-Restore $p
                foreach ($part in 'prefs', 'html', 'registry') { $r.Text | Should Match "(?m)^${part}: put back" }
                Assert-Same (Get-State $p) $b
                $p.Fake.Before = $null
                (Invoke-Restore $p).Ok | Should Be $true
                Assert-Same (Get-State $p) $a
            }
        }
        It "that exist only in the live folder are reported: $name" {
            Use-Profile { param($p)
                Invoke-Backup $p
                foreach ($sub in 'prefs', 'html') { Write-TestFile "$($p.Live)\$sub\$name" 'new' }
                $r = Invoke-Restore $p -Verify
                foreach ($sub in 'prefs', 'html') { $r.Text | Should Match "(?m)^MISMATCH extra: $sub\\$name\r?$" }
            }
        }
        It "at the top of the backup are refused by name: $name" {
            Use-Profile { param($p)
                Invoke-Backup $p
                Write-TestFile "$($p.Backup)\$name" 'extra'
                $p.Fake.Calls.Clear()
                $r = Invoke-Restore $p
                $r.Ok | Should Be $false
                $r.Text | Should Match 'Not listed in'
                $r.Text.TrimEnd().EndsWith(": $name", 'Ordinal') | Should Be $true
                (Get-Changes $p).Count | Should Be 0
            }
        }
        It "don't affect registry values with that name: $name" {
            Use-Profile { param($p)
                $p.Fake.Keys["$Suite\Felix"][$name] = '"A"'
                $p.Fake.Keys["$Suite\Felix"]['Other'] = '"A"'
                Invoke-Backup $p
                foreach ($v in $name, 'Other', 'Lang') { [IO.File]::ReadAllText("$($p.Backup)\felix.reg") | Should Match "(?m)^`"$v`"=`"A`"" }
                $p.Fake.Keys["$Suite\Felix"]['Other'] = '"B"'
                (Invoke-Restore $p -Verify).Ok | Should Be $false
                (Invoke-Restore $p).Ok | Should Be $true
                $p.Fake.Keys["$Suite\Felix"][$name] | Should BeExactly '"A"'
            }
        }
    }
}

Describe 'A culture with another calendar' {
    $pattern = '\AFelix-qa-restore-[0-9]{8}-[0-9]{6}-[0-9a-f]{8}\z'
    It 'doesn''t stop a full restore' {
        Use-Profile { param($p)
            $a = Get-State $p
            Use-HebrewCalendar { Invoke-Backup $p }
            Set-StateB $p
            $r = Use-HebrewCalendar { Invoke-Restore $p }
            $r.Text | Should Match '^OK'
            $r.Text | Should Not Match 'NOTE'
            Assert-Same (Get-State $p) $a
            # The safety folder is gone, so get its name from the calls.
            $removed = @($p.Fake.Calls -like 'RemoveTree *')[-1].Substring(11)
            (Split-Path -Leaf $removed) | Should MatchExactly $pattern
            (Get-SafetyFolders $p).Count | Should Be 0
        }
    }
    It 'doesn''t stop a rollback' {
        Use-Profile { param($p)
            Invoke-Backup $p
            Set-StateB $p
            $b = Get-State $p
            $p.Fake.Before = { param($f, $n, $op, $items) if ($op -eq 'MoveFolder' -and $items[0] -like '*\new\html') { throw 'simulated failure' } }
            $r = Use-HebrewCalendar { Invoke-Restore $p }
            foreach ($part in 'prefs', 'html', 'registry') { $r.Text | Should Match "(?m)^${part}: put back" }
            Assert-Same (Get-State $p) $b
            $safety = @(Get-SafetyFolders $p)
            $safety.Count | Should Be 1
            $safety[0].Name | Should MatchExactly $pattern
        }
    }
}

Describe 'Limits on the export file' {
    $name = 'Felix-qa-restore-20300102-030405-a1b2c3d4'
    function Use-ExportFolder([scriptblock]$Body) {
        $root = New-Sandbox
        try { [void][IO.Directory]::CreateDirectory("$root\$name\old"); & $Body $root } finally { Remove-Sandbox $root }
    }
    foreach ($folder in $name, ('felix-verify-' + 'a' * 32), 'prefs-backup.partial-a1b2c3d4') {
        It "allows a new or existing .reg file in $folder" {
            Use-ExportFolder { param($root)
                [void][IO.Directory]::CreateDirectory("$root\$folder")
                Assert-ExportableKey $SuiteKey "$root\$folder\check-1.reg" "$root\Felix"
                [IO.File]::WriteAllText("$root\$folder\check-1.reg", 'x')
                Assert-ExportableKey $SuiteKey "$root\$folder\check-1.reg" "$root\Felix"
            }
        }
    }
    It 'refuses any other file' {
        Use-ExportFolder { param($root)
            $dir = "$root\$name"
            [void][IO.Directory]::CreateDirectory("$dir\folder.reg")
            [void][IO.Directory]::CreateDirectory("$root\prefs-backup")
            foreach ($file in '', 'a.reg', '\a.reg', 'C:a.reg', "$dir\a.txt", "$dir\a", "$dir\a.reg$([char]0x200D)", "$root\a.reg", "$root\prefs-backup\a.reg", "$root\none\a.reg",
                "$dir\old\a.reg", "$dir\old\..\a.reg", "$dir\folder.reg", "$dir\.reg") {
                { Assert-ExportableKey $SuiteKey $file "$root\Felix" } | Should Throw
            }
        }
    }
    It 'refuses links, and files in, under or above the live folder' {
        Use-ExportFolder { param($root)
            $dir = "$root\$name"
            $link = "$root\prefs-backup.partial-a1b2c3d4"
            $fileLink = "$dir\link.reg"
            [void](New-Item -ItemType Junction -Path $link -Value $dir)
            [void](New-Item -ItemType Junction -Path $fileLink -Value "$dir\old")
            try {
                foreach ($file in "$link\a.reg", $fileLink) { { Assert-ExportableKey $SuiteKey $file "$root\Felix" } | Should Throw }
            } finally { [IO.Directory]::Delete($link); [IO.Directory]::Delete($fileLink) }
            foreach ($live in $dir, "$dir\old", $dir.ToUpperInvariant(), '', 'Felix') { { Assert-ExportableKey $SuiteKey "$dir\a.reg" $live } | Should Throw }
            { Assert-ExportableKey $SuiteKey "$dir\a.reg" $root } | Should Throw
        }
    }
    It 'lets the second rollback attempt export again' {
        Use-Profile { param($p)
            Invoke-Backup $p
            Set-StateB $p
            $b = Get-State $p
            # The swap fails, and then the first rollback import fails.
            $p.Fake.Before = { param($f, $n, $op, $items)
                if ($op -eq 'MoveFolder' -and $items[0] -like '*\new\html') { throw 'simulated failure' }
                if ($op -eq 'ImportFile' -and @($f.Calls -like 'ImportFile*before.reg').Count -eq 1) { throw 'exit 5' }
            }
            $r = Invoke-Restore $p
            $r.Text | Should Match 'registry: put back'
            Assert-Same (Get-State $p) $b
            foreach ($i in 1, 2) { @($p.Fake.Calls -like "ExportKey*check-$i.reg").Count | Should Be 2 }
        }
    }
}

Describe 'CopyTree' {
    It 'refuses a destination that exists, and changes nothing' {
        $root = New-Sandbox
        try {
            $fake = [FakeQASystem]::new($root)
            Write-TestFile "$root\from\a.txt" 'a'
            Write-TestFile "$root\to\b.txt" 'b'
            Write-TestFile "$root\file" 'file'
            foreach ($to in "$root\to", "$root\file") { { $fake.CopyTree("$root\from", $to) } | Should Throw 'already exists' }
            @([IO.Directory]::GetFileSystemEntries("$root\to")).Count | Should Be 1
            [IO.File]::ReadAllText("$root\file") | Should BeExactly 'file'
            $fake.CopyTree("$root\from", "$root\new")
            [IO.File]::ReadAllText("$root\new\a.txt") | Should BeExactly 'a'
        } finally { Remove-Sandbox $root }
    }
}

Describe 'Verify: cleanup that fails' {
    foreach ($case in 'match', 'mismatch', 'error') {
        It "keeps the result and names the leftover folder ($case)" {
            Use-Profile { param($p)
                Invoke-Backup $p
                if ($case -eq 'mismatch') { Set-StateB $p }
                $export = if ($case -eq 'error') { "if (`$op -eq 'ExportKey') { throw 'exit 5' }; " }
                $p.Fake.Before = [scriptblock]::Create("param(`$f, `$n, `$op) ${export}if (`$op -eq 'RemoveTree') { throw 'cleanup failed' }")
                $r = Invoke-Restore $p -Verify
                $r.Ok | Should Be ($case -eq 'match')
                switch ($case) {
                    'match' { $r.Text | Should Match '(?m)^OK:' }
                    'mismatch' { $r.Text | Should Match '(?m)^MISMATCH' }
                    'error' { $r.Text | Should Match 'reg export of .* failed \(5\)' }
                }
                $left = @([IO.Directory]::GetDirectories($p.Temp))
                $left.Count | Should Be 1
                $note = @($r.Text -split "`n" | Where-Object { $_ -match '^NOTE' }) -join ' '
                $note.Contains($left[0]) | Should Be $true
                $note | Should Match 'private registry export'
            }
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
            # Short names, so a long temp path still fits within Windows' limit.
            $name = "a.partial-$id"
            $dir = "$root\$name"
            [void][IO.Directory]::CreateDirectory("$dir\Felix\$name")
            { Assert-RemovableFolder $dir $dir } | Should Throw
            { Assert-RemovableFolder $dir $dir.ToUpperInvariant() } | Should Throw
            { Assert-RemovableFolder $dir "$dir\Felix" } | Should Throw
            { Assert-RemovableFolder "$dir\Felix\$name" "$dir\Felix" } | Should Throw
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
    $first = @{ ExportKey = 'Assert-ExportableKey $Key $File $this.LiveRoot'; CopyTree = 'Assert-NewPath $To'; DeleteKey = 'Assert-DeletableKey $Key'; ImportFile = 'Assert-ImportableFile $File'; RemoveTree = 'Assert-RemovableFolder $Path $this.LiveRoot' }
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

Describe 'Locked, hidden and empty files, and a BOM in the manifest' {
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
