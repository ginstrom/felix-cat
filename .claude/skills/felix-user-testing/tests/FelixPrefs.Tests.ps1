. "$PSScriptRoot\FakeSystem.ps1"
. "$PSScriptRoot\..\scripts\lib\QACommon.ps1"
. "$PSScriptRoot\..\scripts\lib\FelixPrefs.ps1"

$Suite = 'HKCU\Software\AssistantSuite'
$Mutating = 'DeleteKey', 'ImportFile', 'MoveFolder', 'RemoveTree', 'CopyTree'

function Write-TestFile([string]$Path, [string]$Text) {
    [void][IO.Directory]::CreateDirectory((Split-Path $Path))
    [IO.File]::WriteAllText($Path, $Text)
}

# The fake live profile in state A. The backup is made from it.
function New-Profile {
    $root = New-Sandbox
    $fake = [FakeQASystem]::new($root)
    $live = "$root\appdata\Felix"
    Write-TestFile "$live\prefs\felix_prefs.fprefx" 'prefs A'
    Write-TestFile "$live\prefs\rules.frules" 'rules A'
    Write-TestFile "$live\html\en\start.txt" 'html A'
    Write-TestFile "$live\logs\felix.log" 'log'
    $fake.Keys[$Suite] = [ordered]@{}
    $fake.Keys["$Suite\Felix"] = [ordered]@{ Lang = '"A"' }
    $fake.Keys["$Suite\Felix\Recent"] = [ordered]@{ One = '"A"' }
    $fake.Keys["$Suite\FelixWordInterface\PROPERTIES"] = [ordered]@{ Raise = 'dword:00000001' }
    $fake.Keys["$Suite\FelixWordInterface"] = [ordered]@{}
    [void][IO.Directory]::CreateDirectory("$root\tmp")
    [pscustomobject]@{ Root = $root; Fake = $fake; Live = $live; Backup = "$root\safe\prefs-backup"; Temp = "$root\tmp" }
}

# State B: what a QA run leaves behind.
function Set-StateB($p) {
    Write-TestFile "$($p.Live)\prefs\felix_prefs.fprefx" 'prefs B'
    Remove-Item -LiteralPath "$($p.Live)\prefs\rules.frules"
    Write-TestFile "$($p.Live)\html\en\added.txt" 'html B'
    $p.Fake.Keys["$Suite\Felix"] = [ordered]@{ Lang = '"B"'; Extra = '"B"' }
    $p.Fake.Keys["$Suite\FelixExcelInterface"] = [ordered]@{ New = '"B"' }
    $p.Fake.Keys["$Suite\FelixWordInterface\PROPERTIES"] = [ordered]@{ Raise = 'dword:00000000' }
    $p.Fake.Calls.Clear()
}

function Get-State($p) {
    $out = @()
    foreach ($sub in 'prefs', 'html') {
        $d = Join-Path $p.Live $sub
        $out += "$sub exists: $([IO.Directory]::Exists($d))"
        if ([IO.Directory]::Exists($d)) {
            foreach ($f in ([IO.Directory]::GetFiles($d, '*', 'AllDirectories') | Sort-Object)) { $out += $f.Substring($p.Live.Length) + '=' + [IO.File]::ReadAllText($f) }
        }
    }
    foreach ($k in ($p.Fake.Keys.Keys | Sort-Object)) {
        $out += $k
        foreach ($v in ($p.Fake.Keys[$k].Keys | Sort-Object)) { $out += "  $v=" + $p.Fake.Keys[$k][$v] }
    }
    $out -join "`n"
}

function Invoke-Backup($p, $dir = $p.Backup) { New-FelixPrefsBackup -System $p.Fake -LiveRoot $p.Live -BackupDir $dir }

# Ok is false whether the restore throws or reports a failure.
function Invoke-Restore($p, [switch]$Verify) {
    foreach ($path in $p.Live, $p.Backup, $p.Temp) { Assert-SandboxPath $path $p.Root }
    try {
        $r = Restore-FelixPrefsBackup -System $p.Fake -LiveRoot $p.Live -BackupDir $p.Backup -TempRoot $p.Temp -Verify:$Verify
        [pscustomobject]@{ Ok = $r.Ok; Text = ($r.Lines -join "`n") }
    } catch { [pscustomobject]@{ Ok = $false; Text = "$_" } }
}
function Get-Changes($p) { @($p.Fake.Calls | Where-Object { ($_ -split ' ')[0] -in 'DeleteKey', 'ImportFile' -or $_ -match "^(MoveFolder|RemoveTree|CopyTree) .*appdata\\Felix\\" }) }
function Get-SafetyFolders($p) { @(Get-ChildItem -LiteralPath (Split-Path $p.Live) -Directory | Where-Object Name -ne 'Felix') }

# Run one test body with a profile that is always cleaned up.
function Use-Profile([scriptblock]$Body) {
    $p = New-Profile
    try { & $Body $p } finally { Remove-Sandbox $p.Root }
}
function Edit-Manifest($p, [scriptblock]$Edit) {
    $f = "$($p.Backup)\hashes.txt"
    $text = (& $Edit ([IO.File]::ReadAllText($f))) -join ''
    # Keep the file count right, so each case fails for its own reason.
    $n = [regex]::Matches($text, '(?m)^\S+  .+$').Count
    [IO.File]::WriteAllText($f, ($text -replace '(?m)^# end \d+', "# end $n"))
}
# Add a line to either manifest format.
function Add-ManifestLine($p, [string]$Line) {
    Edit-Manifest $p { param($t) if ($t -match '(?m)^# end') { $t -replace '(?m)^# end', "$Line`r`n# end" } else { $t + "$Line`r`n" } }
}
# Rewrite the manifest in the format used before the state lines were added.
function ConvertTo-OldFormat($p) { Edit-Manifest $p { param($t) (($t -split "`r?`n" | Where-Object { $_ -and $_ -notmatch '^#' }) -join "`r`n") + "`r`n" } }

Describe 'Restore: success' {
    It 'puts back every file and key, removes the extra ones and leaves no safety copy' {
        Use-Profile { param($p)
            $a = Get-State $p
            Invoke-Backup $p
            Set-StateB $p
            $r = Invoke-Restore $p
            $r.Text | Should Match 'OK'
            $r.Ok | Should Be $true
            Get-State $p | Should Be $a
            (Get-SafetyFolders $p).Count | Should Be 0
            [IO.File]::ReadAllText("$($p.Live)\logs\felix.log") | Should Be 'log'
        }
    }
    It 'verifies without changing anything' {
        Use-Profile { param($p)
            Invoke-Backup $p
            (Invoke-Restore $p -Verify).Ok | Should Be $true
            Set-StateB $p
            $b = Get-State $p
            $r = Invoke-Restore $p -Verify
            $r.Ok | Should Be $false
            $r.Text | Should Match 'MISMATCH'
            Get-State $p | Should Be $b
            (Get-Changes $p).Count | Should Be 0
            (Get-ChildItem -LiteralPath $p.Temp).Count | Should Be 0
        }
    }
    It 'treats a live registry key that is already missing as normal' {
        Use-Profile { param($p)
            $a = Get-State $p
            Invoke-Backup $p
            Set-StateB $p
            foreach ($k in @($p.Fake.Keys.Keys | Where-Object { $_ -like "$Suite\Felix*" })) { $p.Fake.Keys.Remove($k) }
            (Invoke-Restore $p).Ok | Should Be $true
            Get-State $p | Should Be $a
        }
    }
    It 'restores into a profile whose Felix folder was deleted' {
        Use-Profile { param($p)
            $a = Get-State $p
            Invoke-Backup $p
            Remove-Item -LiteralPath $p.Live -Recurse
            (Invoke-Restore $p).Ok | Should Be $true
            Get-State $p | Should Be $a
        }
    }
    foreach ($sub in 'prefs', 'html') {
        It "removes $sub only when the backup records that it did not exist" {
            Use-Profile { param($p)
                Remove-Item -LiteralPath "$($p.Live)\$sub" -Recurse
                $a = Get-State $p
                Invoke-Backup $p
                Write-TestFile "$($p.Live)\$sub\new.txt" 'made by QA'
                $r = Invoke-Restore $p
                $r.Ok | Should Be $true
                Get-State $p | Should Be $a
                [IO.File]::ReadAllText("$($p.Backup)\hashes.txt") | Should Match "# $sub absent"
            }
        }
    }
    It 'removes the registry keys only when the backup records that they did not exist' {
        Use-Profile { param($p)
            $p.Fake.Keys.Clear()
            Invoke-Backup $p
            $p.Fake.Keys[$Suite] = [ordered]@{}
            $p.Fake.Keys["$Suite\Felix"] = [ordered]@{ Lang = '"B"' }
            $p.Fake.Keys["$Suite\FelixWordInterface"] = [ordered]@{ X = '"B"' }
            (Invoke-Restore $p).Ok | Should Be $true
            @($p.Fake.Keys.Keys) -join ',' | Should Be $Suite
            (Invoke-Restore $p -Verify).Ok | Should Be $true
        }
    }
}

Describe 'Restore: an unusable backup changes nothing' {
    $cases = [ordered]@{
        'no hashes.txt' = { param($p) Remove-Item -LiteralPath "$($p.Backup)\hashes.txt" }
        'an empty hashes.txt' = { param($p) Edit-Manifest $p { '' } }
        'a malformed line' = { param($p) Edit-Manifest $p { param($t) $t -replace '(?m)^[0-9A-F]{64}  prefs', 'XYZ  prefs' } }
        'a truncated manifest' = { param($p) Edit-Manifest $p { param($t) $t.TrimEnd().Substring(0, $t.TrimEnd().LastIndexOf("`n") + 1) } }
        'a lost prefs folder' = { param($p) Remove-Item -LiteralPath "$($p.Backup)\prefs" -Recurse }
        'a lost html folder' = { param($p) Remove-Item -LiteralPath "$($p.Backup)\html" -Recurse }
        'a lost folder and its manifest lines' = { param($p)
            Remove-Item -LiteralPath "$($p.Backup)\html" -Recurse
            Edit-Manifest $p { param($t) ($t -split "`r?`n" | Where-Object { $_ -notmatch '  html\\' }) -join "`r`n" } }
        'a changed file' = { param($p) Write-TestFile "$($p.Backup)\prefs\felix_prefs.fprefx" 'changed' }
        'an unlisted file' = { param($p) Write-TestFile "$($p.Backup)\prefs\extra.txt" 'extra' }
        'an unlisted file at the top' = { param($p) Write-TestFile "$($p.Backup)\extra.txt" 'extra' }
        'a duplicate path' = { param($p) Edit-Manifest $p { param($t) $t -replace '(?m)^([0-9A-F]{64}  html.*)$', "`$1`r`n`$1" } }
        'a path with ..' = { param($p)
            Write-TestFile "$($p.Root)\safe\outside.txt" 'outside'
            $h = (Get-FileHash -LiteralPath "$($p.Root)\safe\outside.txt").Hash
            Add-ManifestLine $p "$h  prefs\..\..\outside.txt" }
        'a rooted path' = { param($p) Add-ManifestLine $p ('A' * 64 + '  C:\x.txt') }
        'an unexpected folder' = { param($p)
            Write-TestFile "$($p.Backup)\logs\x.txt" 'x'
            $h = (Get-FileHash -LiteralPath "$($p.Backup)\logs\x.txt").Hash
            Add-ManifestLine $p "$h  logs\x.txt" }
        'no felix.reg' = { param($p) Remove-Item -LiteralPath "$($p.Backup)\felix.reg" }
        'no assistantsuite.reg' = { param($p) Remove-Item -LiteralPath "$($p.Backup)\assistantsuite.reg" }
    }
    # The .reg cases keep the manifest hash right, so only the content is wrong.
    $regCases = [ordered]@{
        'an empty felix.reg' = 'felix.reg', { '' }
        'a felix.reg with another key' = 'felix.reg', { param($t) $t + "[HKEY_CURRENT_USER\Software\AssistantSuite\Other]`r`n`r`n" }
        'an assistantsuite.reg with a key outside AssistantSuite' = 'assistantsuite.reg', { param($t) $t + "[HKEY_CURRENT_USER\Software\Classes]`r`n`r`n" }
        'an assistantsuite.reg with a deletion' = 'assistantsuite.reg', { param($t) $t + "[-HKEY_CURRENT_USER\Software\AssistantSuite\Felix]`r`n`r`n" }
        'an assistantsuite.reg without the Felix key' = 'assistantsuite.reg', { param($t) "Windows Registry Editor Version 5.00`r`n`r`n[HKEY_CURRENT_USER\Software\AssistantSuite]`r`n`r`n" }
    }
    foreach ($name in $regCases.Keys) {
        $file, $edit = $regCases[$name]
        $cases[$name] = { param($p)
            $f = "$($p.Backup)\$file"
            [IO.File]::WriteAllText($f, ((& $edit ([IO.File]::ReadAllText($f))) -join ''), [Text.Encoding]::Unicode)
            $h = (Get-FileHash -LiteralPath $f).Hash
            Edit-Manifest $p { param($t) $t -replace "(?m)^[0-9A-F]{64}  $([regex]::Escape($file))", "$h  $file" }
        }.GetNewClosure()
    }
    foreach ($name in $cases.Keys) {
        $break = $cases[$name]
        It "refuses $name" {
            Use-Profile { param($p)
                Invoke-Backup $p
                Set-StateB $p
                # Closures look up functions globally, so make these available.
                foreach ($f in 'Edit-Manifest', 'Add-ManifestLine', 'Write-TestFile') { Set-Item "function:global:$f" (Get-Item "function:$f").ScriptBlock }
                & $break $p
                $b = Get-State $p
                $r = Invoke-Restore $p
                $r.Ok | Should Be $false
                $r.Text | Should Not Match 'OUTSIDE SANDBOX'
                Get-State $p | Should Be $b
                (Get-Changes $p).Count | Should Be 0
                (Get-SafetyFolders $p).Count | Should Be 0
                (Invoke-Restore $p -Verify).Ok | Should Be $false
            }
        }
    }
    It 'refuses a backup inside the live folder' {
        Use-Profile { param($p)
            $inside = "$($p.Live)\prefs-backup"
            { Invoke-Backup $p $inside } | Should Throw 'live'
            [IO.Directory]::Exists($inside) | Should Be $false
        }
    }
}

Describe 'Restore: backups in the older format' {
    It 'accepts one that has both registry files, prefs and html' {
        Use-Profile { param($p)
            $a = Get-State $p
            Invoke-Backup $p
            ConvertTo-OldFormat $p
            Set-StateB $p
            (Invoke-Restore $p).Ok | Should Be $true
            Get-State $p | Should Be $a
        }
    }
    foreach ($part in 'prefs', 'html', 'assistantsuite.reg') {
        It "refuses one without $part, because it may have been lost" {
            Use-Profile { param($p)
                Invoke-Backup $p
                ConvertTo-OldFormat $p
                Edit-Manifest $p { param($t) ($t -split "`r?`n" | Where-Object { $_ -notmatch "  $([regex]::Escape($part))" }) -join "`r`n" }
                Remove-Item -LiteralPath "$($p.Backup)\$part" -Recurse
                Set-StateB $p
                $b = Get-State $p
                (Invoke-Restore $p).Ok | Should Be $false
                Get-State $p | Should Be $b
            }
        }
    }
}

Describe 'Restore: running processes' {
    foreach ($name in 'felix', 'winword', 'excel', 'powerpnt') {
        It "refuses while $name runs" {
            Use-Profile { param($p)
                Invoke-Backup $p
                Set-StateB $p
                $b = Get-State $p
                $p.Fake.Processes = @([pscustomobject]@{ Name = $name; Id = 42 })
                $r = Invoke-Restore $p
                $r.Ok | Should Be $false
                $r.Text | Should Match "$name.*42"
                Get-State $p | Should Be $b
            }
        }
    }
    It 'refuses when Word starts between the two checks' {
        Use-Profile { param($p)
            Invoke-Backup $p
            Set-StateB $p
            $b = Get-State $p
            $p.Fake.Before = { param($f, $n, $op)
                if ($op -eq 'ListProcesses' -and @($f.Calls -like 'ListProcesses*').Count -eq 2) { $f.Processes = @([pscustomobject]@{ Name = 'winword'; Id = 43 }) }
            }
            $r = Invoke-Restore $p
            $r.Ok | Should Be $false
            $r.Text | Should Match 'winword.*43'
            Get-State $p | Should Be $b
            (Get-Changes $p).Count | Should Be 0
        }
    }
    It 'reports a Felix that starts during the changes and keeps the safety copy' {
        Use-Profile { param($p)
            Invoke-Backup $p
            Set-StateB $p
            $p.Fake.After = { param($f, $n, $op) if ($op -eq 'MoveFolder') { $f.Processes = @([pscustomobject]@{ Name = 'felix'; Id = 44 }) } }
            $r = Invoke-Restore $p
            $r.Ok | Should Be $false
            $r.Text | Should Match 'felix.*44'
            (Get-SafetyFolders $p).Count | Should Be 1
        }
    }
    It 'lets -Verify run while Felix and Office run' {
        Use-Profile { param($p)
            Invoke-Backup $p
            $p.Fake.Processes = @([pscustomobject]@{ Name = 'felix'; Id = 42 })
            (Invoke-Restore $p -Verify).Ok | Should Be $true
        }
    }
}

Describe 'Restore: registry data outside its scope' {
    It 'refuses before any change when it differs from the backup' {
        Use-Profile { param($p)
            Invoke-Backup $p
            Set-StateB $p
            $p.Fake.Keys["$Suite\OtherTool"] = [ordered]@{ Keep = '"me"' }
            $b = Get-State $p
            $r = Invoke-Restore $p
            $r.Ok | Should Be $false
            $r.Text | Should Match 'OtherTool'
            Get-State $p | Should Be $b
            (Get-Changes $p).Count | Should Be 0
        }
    }
    It 'keeps it when it matches the backup' {
        Use-Profile { param($p)
            $p.Fake.Keys["$Suite\OtherTool"] = [ordered]@{ Keep = '"me"' }
            $a = Get-State $p
            Invoke-Backup $p
            Set-StateB $p
            (Invoke-Restore $p).Ok | Should Be $true
            Get-State $p | Should Be $a
            @($p.Fake.Calls -like '*DeleteKey*OtherTool*').Count | Should Be 0
        }
    }
}

Describe 'Restore: a failure at every step' {
    # Count the calls in a restore that works, then fail each one in turn.
    $calls = Use-Profile { param($p)
        Invoke-Backup $p | Out-Null
        Set-StateB $p
        [void](Invoke-Restore $p)
        , @($p.Fake.Calls | ForEach-Object { ($_ -split ' ')[0] })
    }
    It 'makes enough calls for this test to mean something' {
        @($calls | Where-Object { $_ -in $Mutating }).Count -gt 5 | Should Be $true
    }

    foreach ($i in 1..$calls.Count) {
        foreach ($when in 'before', 'after') {
            It "leaves state A or B when call $i ($($calls[$i - 1])) fails $when it takes effect" {
                Use-Profile { param($p)
                    $a = Get-State $p
                    Invoke-Backup $p
                    Set-StateB $p
                    $b = Get-State $p
                    $hook = [scriptblock]::Create("param(`$f, `$n, `$op) if (`$n -eq $i) { if (`$op -like '*Key' -and `$op -ne 'TestKey' -or `$op -eq 'ImportFile') { throw 'exit 5' }; throw 'simulated failure' }")
                    if ($when -eq 'before') { $p.Fake.Before = $hook } else { $p.Fake.After = $hook }
                    $r = Invoke-Restore $p
                    $r.Text | Should Not Match 'OUTSIDE SANDBOX'
                    $now = Get-State $p
                    if ($r.Ok) { $now | Should Be $a }
                    else {
                        $now | Should Be $b
                        if ((Get-Changes $p).Count) {
                            $safety = Get-SafetyFolders $p
                            $safety.Count | Should Be 1
                            $r.Text.Contains($safety[0].FullName) | Should Be $true
                            $r.Text | Should Match 'prefs: put back'
                            $r.Text | Should Match 'html: put back'
                            $r.Text | Should Match 'registry: put back'
                        }
                    }
                }
            }
        }
    }

    It 'keeps every file and key of state B when the rollback fails too, at any pair of steps' {
        # 'all' is the nearest thing to the process dying at call $i.
        $runs = 0
        foreach ($i in 1..$calls.Count) {
            foreach ($j in @('all') + @(($i + 1)..($i + 22))) {
                $stop = $false
                Use-Profile { param($p)
                    Invoke-Backup $p | Out-Null
                    Set-StateB $p
                    $b = Get-State $p
                    $second = if ($j -eq 'all') { "`$n -gt $i" } else { "`$n -eq $j" }
                    $p.Fake.Before = [scriptblock]::Create("param(`$f, `$n, `$op) if (`$n -eq $i -or $second) { if (`$op -in 'ExportKey','DeleteKey','ImportFile') { throw 'exit 5' }; throw 'simulated failure' }")
                    $r = Invoke-Restore $p
                    if ($r.Text -match 'OUTSIDE SANDBOX') { throw $r.Text }
                    $now = Get-State $p
                    if ($j -ne 'all' -and $p.Fake.Calls.Count -lt $j) { Set-Variable stop $true -Scope 2 }
                    if (-not $r.Ok -and $now -ne $b) {
                        $safety = Get-SafetyFolders $p
                        if ($safety.Count -ne 1) { throw "calls $i and ${j}: $($safety.Count) safety folders" }
                        if (-not $r.Text.Contains($safety[0].FullName)) { throw "calls $i and ${j}: the report doesn't name the safety folder: $($r.Text)" }
                        if ($r.Text -notmatch 'NOT put back') { throw "calls $i and ${j}: the report says everything was put back: $($r.Text)" }
                        # Each file of state B is in the live folder or the safety folder.
                        $all = @([IO.Directory]::GetFiles((Split-Path $p.Live), '*', 'AllDirectories') | ForEach-Object { [IO.File]::ReadAllText($_) })
                        foreach ($text in 'prefs B', 'html A', 'html B') { if ($all -notcontains $text) { throw "calls $i and ${j}: '$text' is lost" } }
                        $reg = @([IO.Directory]::GetFiles($safety[0].FullName, '*.reg') | ForEach-Object { [IO.File]::ReadAllText($_) }) -join "`n"
                        foreach ($text in '"Extra"="B"', '"New"="B"', '"Raise"=dword:00000000') { if (-not $reg.Contains($text)) { throw "calls $i and ${j}: registry value $text is lost" } }
                    }
                }
                $runs++
                if ($stop) { break }
            }
        }
        "    ($runs pairs)" | Write-Host
        $runs -gt 100 | Should Be $true
    }

    It 'rolls back when a file that was swapped in is wrong' {
        Use-Profile { param($p)
            Invoke-Backup $p
            Set-StateB $p
            $b = Get-State $p
            $p.Fake.After = { param($f, $n, $op, $items)
                if ($op -eq 'MoveFolder' -and $items[0] -like '*\new\prefs') { [IO.File]::WriteAllText("$($items[1])\felix_prefs.fprefx", 'corrupt') }
            }
            $r = Invoke-Restore $p
            $r.Ok | Should Be $false
            $r.Text | Should Match 'felix_prefs.fprefx'
            Get-State $p | Should Be $b
        }
    }
    It 'changes nothing when a live folder is a link' {
        Use-Profile { param($p)
            Invoke-Backup $p
            Set-StateB $p
            $link = "$($p.Live)\html"
            [IO.Directory]::Move($link, "$($p.Root)\target")
            [void](New-Item -ItemType Junction -Path $link -Value "$($p.Root)\target")
            try {
                $r = Invoke-Restore $p
                $r.Ok | Should Be $false
                $r.Text | Should Match 'is a link'
                (Get-Changes $p).Count | Should Be 0
                [IO.File]::ReadAllText("$($p.Root)\target\en\added.txt") | Should Be 'html B'
            } finally { [IO.Directory]::Delete($link) }
        }
    }
    It 'changes nothing when a staged file is wrong' {
        Use-Profile { param($p)
            Invoke-Backup $p
            Set-StateB $p
            $b = Get-State $p
            $p.Fake.After = { param($f, $n, $op, $items) if ($op -eq 'CopyTree' -and $items[1] -like '*prefs') { [IO.File]::WriteAllText("$($items[1])\felix_prefs.fprefx", 'corrupt') } }
            (Invoke-Restore $p).Ok | Should Be $false
            Get-State $p | Should Be $b
            (Get-Changes $p).Count | Should Be 0
        }
    }
    It 'rolls back when an import reports success but writes the wrong value' {
        Use-Profile { param($p)
            Invoke-Backup $p
            Set-StateB $p
            $b = Get-State $p
            $p.Fake.After = { param($f, $n, $op, $items)
                if ($op -eq 'ImportFile' -and $items[0] -notlike '*before.reg') { $f.Keys['HKCU\Software\AssistantSuite\Felix']['Lang'] = '"wrong"' }
            }
            $r = Invoke-Restore $p
            $r.Ok | Should Be $false
            Get-State $p | Should Be $b
        }
    }
    foreach ($n in 1) {
        It "fails -Verify when the registry export fails" {
            Use-Profile { param($p)
                Invoke-Backup $p
                $p.Fake.Calls.Clear()
                $p.Fake.Before = [scriptblock]::Create("param(`$f, `$n, `$op) if (`$op -eq 'ExportKey' -and @(`$f.Calls -like 'ExportKey*').Count -eq $n) { throw 'exit 1' }")
                (Invoke-Restore $p -Verify).Ok | Should Be $false
            }
        }
    }
}

Describe 'Backup' {
    It 'leaves no folder that looks like a backup when any step fails' {
        $count = Use-Profile { param($p) Invoke-Backup $p | Out-Null; $p.Fake.Calls.Count }
        foreach ($i in 1..$count) {
            Use-Profile { param($p)
                $p.Fake.Before = [scriptblock]::Create("param(`$f, `$n, `$op) if (`$n -eq $i) { if (`$op -eq 'ExportKey') { throw 'exit 5' }; throw 'simulated failure' }")
                $failed = $false
                try { Invoke-Backup $p | Out-Null } catch { $failed = $true }
                if (-not $failed) { throw "call $i failed but the backup reported success" }
                if ([IO.Directory]::Exists($p.Backup)) { throw "call $i failed but left $($p.Backup)" }
            }
        }
    }
    It 'fails when an export is cut short' {
        Use-Profile { param($p)
            $p.Fake.After = { param($f, $n, $op, $items) if ($op -eq 'ExportKey') { [IO.File]::WriteAllText($items[1], '') } }
            { Invoke-Backup $p } | Should Throw
            [IO.Directory]::Exists($p.Backup) | Should Be $false
        }
    }
    It 'fails when a live file changes during the copy' {
        Use-Profile { param($p)
            $live = $p.Live
            $p.Fake.After = { param($f, $n, $op, $items) if ($op -eq 'CopyTree' -and $items[0] -like '*Felix\prefs') { [IO.File]::WriteAllText("$($items[0])\felix_prefs.fprefx", 'changed') } }
            { Invoke-Backup $p } | Should Throw
            [IO.Directory]::Exists($p.Backup) | Should Be $false
        }
    }
    foreach ($name in 'felix', 'winword', 'excel', 'powerpnt') {
        It "refuses while $name runs" {
            Use-Profile { param($p)
                $p.Fake.Processes = @([pscustomobject]@{ Name = $name; Id = 42 })
                { Invoke-Backup $p } | Should Throw $name
                [IO.Directory]::Exists($p.Backup) | Should Be $false
            }
        }
    }
    It 'fails when Felix starts during the copy' {
        Use-Profile { param($p)
            $p.Fake.After = { param($f, $n, $op) if ($op -eq 'CopyTree') { $f.Processes = @([pscustomobject]@{ Name = 'felix'; Id = 44 }) } }
            { Invoke-Backup $p } | Should Throw 'felix'
            [IO.Directory]::Exists($p.Backup) | Should Be $false
        }
    }
    It 'refuses a folder that exists, and keeps its contents' {
        Use-Profile { param($p)
            Write-TestFile "$($p.Backup)\keep.txt" 'keep'
            { Invoke-Backup $p } | Should Throw
            [IO.File]::ReadAllText("$($p.Backup)\keep.txt") | Should Be 'keep'
        }
    }
    It 'works when the key has never been created' {
        Use-Profile { param($p)
            $p.Fake.Keys.Clear()
            Invoke-Backup $p
            (Invoke-Restore $p -Verify).Ok | Should Be $true
        }
    }
    It 'writes correct paths for a folder given with ..' {
        Use-Profile { param($p)
            Invoke-Backup $p "$($p.Root)\tmp\..\safe\prefs-backup"
            [IO.File]::ReadAllText("$($p.Backup)\hashes.txt") | Should Match '(?m)^[0-9A-F]{64}  prefs\\felix_prefs.fprefx'
        }
    }
    It 'writes correct paths for a relative folder' {
        Use-Profile { param($p)
            Push-Location -LiteralPath $p.Root
            try { Invoke-Backup $p '.\safe\prefs-backup' } finally { Pop-Location }
            [IO.File]::ReadAllText("$($p.Backup)\hashes.txt") | Should Match '(?m)^[0-9A-F]{64}  prefs\\felix_prefs.fprefx'
            (Invoke-Restore $p -Verify).Ok | Should Be $true
        }
    }
    It 'refuses while a safety copy from an unfinished restore exists' {
        Use-Profile { param($p)
            Invoke-Backup $p
            Set-StateB $p
            $p.Fake.Before = { param($f, $n, $op) if ($op -eq 'MoveFolder') { throw 'simulated failure' } }
            (Invoke-Restore $p).Ok | Should Be $false
            $p.Fake.Before = $null
            { Invoke-Backup $p "$($p.Root)\safe\second" } | Should Throw 'restore'
        }
    }
}

Describe 'Invoke-NativeTool' {
    It 'returns the exit code of a program that writes to stderr, under Stop' {
        $root = New-Sandbox
        try {
            $tool = "$root\fake tool.cmd"
            [IO.File]::WriteAllText($tool, "@echo out %~1`r`n@echo ERROR: not found 1>&2`r`n@exit /b 7`r`n")
            $ErrorActionPreference = 'Stop'
            $r = Invoke-NativeTool $tool @('delete', 'some key')
            $r.ExitCode | Should Be 7
            $r.Output.Trim() | Should Be 'out delete'
            $r.Error | Should Match 'not found'
        } finally { Remove-Sandbox $root }
    }
}
