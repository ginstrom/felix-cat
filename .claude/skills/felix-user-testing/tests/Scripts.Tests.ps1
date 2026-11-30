. "$PSScriptRoot\FakeSystem.ps1"
$ScriptDir = (Resolve-Path "$PSScriptRoot\..\scripts").Path
. "$ScriptDir\lib\QACommon.ps1"
. "$ScriptDir\lib\PptDeck.ps1"
. "$ScriptDir\lib\ReleaseLoad.ps1"
. "$ScriptDir\lib\FelixWindows.ps1"

function Use-Sandbox([scriptblock]$Body) {
    $root = New-Sandbox
    try { & $Body ([pscustomobject]@{ Root = $root; Fake = [FakeQASystem]::new($root) }) } finally { Remove-Sandbox $root }
}
$Ppt = [pscustomobject]@{ Name = 'powerpnt'; Id = 77 }

Describe 'New-QAPptDeck' {
    $deck = 'One.|@10,20:Two.||G:Left.|G:Right.'

    It 'saves the deck, closes it, releases every COM object and never calls Quit' {
        Use-Sandbox { param($s)
            $s.Fake.ProcessesAfterStart = @($Ppt)
            $s.Fake.After = { param($f, $n, $op) if ($op -eq 'Presentation.Close') { $f.Processes = @() } }
            $out = New-QAPptDeck -System $s.Fake -Out "$($s.Root)\deck.pptx" -Deck $deck
            $out -join ' ' | Should Match 'saved'
            [IO.File]::Exists("$($s.Root)\deck.pptx") | Should Be $true
            $calls = $s.Fake.Calls -join "`n"
            $calls | Should Match 'Presentation.Close'
            $calls | Should Match 'ShapeRange.Group'
            $calls | Should Not Match 'Application.Quit'
            foreach ($o in $s.Fake.ComObjects) { if (-not $s.Fake.ComReleased.Contains($o)) { throw "not released: $($o.Kind)" } }
        }
    }
    It 'refuses while PowerPoint runs, before any COM call' {
        Use-Sandbox { param($s)
            $s.Fake.Processes = @($Ppt)
            { New-QAPptDeck -System $s.Fake -Out "$($s.Root)\deck.pptx" -Deck $deck } | Should Throw '77'
            @($s.Fake.Calls -like 'CreatePowerPoint*').Count | Should Be 0
        }
    }
    $badPaths = [ordered]@{
        'a relative path' = { param($s) 'deck.pptx' }; 'a drive-relative path' = { param($s) 'C:deck.pptx' }
        'a root-relative path' = { param($s) '\deck.pptx' }
        'another extension' = { param($s) "$($s.Root)\deck.pdf" }; 'a missing folder' = { param($s) "$($s.Root)\none\deck.pptx" }
        'an existing file' = { param($s) [IO.File]::WriteAllText("$($s.Root)\old.pptx", 'old'); "$($s.Root)\old.pptx" }
    }
    foreach ($name in $badPaths.Keys) {
        $make = $badPaths[$name]
        It "refuses $name, before any COM call" {
            Use-Sandbox { param($s)
                $path = & $make $s
                { New-QAPptDeck -System $s.Fake -Out $path -Deck $deck } | Should Throw
                @($s.Fake.Calls -like 'CreatePowerPoint*').Count | Should Be 0
            }
        }
    }
    foreach ($case in 'visible', 'open', 'two', 'none') {
        It "adds no presentation if it may have attached to another PowerPoint ($case)" {
            Use-Sandbox { param($s)
                $s.Fake.ProcessesAfterStart = @($Ppt)
                switch ($case) {
                    'visible' { $s.Fake.PowerPointVisible = $true }
                    'open' { $s.Fake.OpenPresentations = 1 }
                    'two' { $s.Fake.ProcessesAfterStart = @($Ppt, [pscustomobject]@{ Name = 'powerpnt'; Id = 78 }) }
                    'none' { $s.Fake.ProcessesAfterStart = @() }
                }
                { New-QAPptDeck -System $s.Fake -Out "$($s.Root)\deck.pptx" -Deck $deck } | Should Throw 'may belong'
                $calls = $s.Fake.Calls -join "`n"
                $calls | Should Not Match 'Presentations.Add|Close|Quit'
                foreach ($o in $s.Fake.ComObjects) { if (-not $s.Fake.ComReleased.Contains($o)) { throw "not released: $($o.Kind)" } }
            }
        }
    }
    foreach ($op in 'Slides.AddSlide', 'Shapes.AddTextbox', 'ShapeRange.Group', 'Presentation.SaveAs', 'Presentation.Close') {
        It "closes its presentation and releases everything when $op fails" {
            Use-Sandbox { param($s)
                $s.Fake.ProcessesAfterStart = @($Ppt)
                $s.Fake.Before = [scriptblock]::Create("param(`$f, `$n, `$o) if (`$o -eq '$op') { throw 'simulated failure' }")
                { New-QAPptDeck -System $s.Fake -Out "$($s.Root)\deck.pptx" -Deck $deck } | Should Throw 'simulated failure'
                $calls = $s.Fake.Calls -join "`n"
                $calls | Should Match 'Presentation.Close'
                $calls | Should Not Match 'Application.Quit'
                foreach ($o in $s.Fake.ComObjects) { if (-not $s.Fake.ComReleased.Contains($o)) { throw "not released: $($o.Kind)" } }
            }
        }
    }
    It 'reports a PowerPoint that stays open, and leaves it alone' {
        Use-Sandbox { param($s)
            $s.Fake.ProcessesAfterStart = @($Ppt)
            $out = New-QAPptDeck -System $s.Fake -Out "$($s.Root)\deck.pptx" -Deck $deck
            $out -join ' ' | Should Match 'still running.*77'
            $s.Fake.Calls -join "`n" | Should Not Match 'Application.Quit|StopStarted'
        }
    }
}

Describe 'Measure-ReleaseLoad' {
    function Invoke-Measure($s, [string]$Expect, [hashtable]$With = @{}) {
        foreach ($f in 'felix.exe', 'big.tmx') { if (-not [IO.File]::Exists("$($s.Root)\$f")) { [IO.File]::WriteAllText("$($s.Root)\$f", 'x') } }
        $a = @{ System = $s.Fake; Exe = "$($s.Root)\felix.exe"; LogFile = "$($s.Root)\felix.log"; File = "$($s.Root)\big.tmx"; Expect = $Expect; Out = "$($s.Root)\result.txt"; TimeoutSec = 1 }
        foreach ($k in $With.Keys) { $a[$k] = $With[$k] }
        Measure-ReleaseLoad @a
    }
    It 'reports a title that contains the text, and stops only the process it started' {
        Use-Sandbox { param($s)
            $s.Fake.Titles = { param($f, $id) if ($id -eq 4321) { 'big.tmx - Felix' } }
            (Invoke-Measure $s 'big.tmx') -join "`n" | Should Match 'titleMatched: True'
            @($s.Fake.Calls -like 'StopStarted*') -join ',' | Should Be 'StopStarted 4321'
            [IO.File]::Exists("$($s.Root)\result.txt") | Should Be $true
        }
    }
    It 'matches brackets and wildcards literally' {
        Use-Sandbox { param($s)
            $s.Fake.Titles = { 'Memory - new text' }
            (Invoke-Measure $s '[New]') -join "`n" | Should Match 'titleMatched: False'
        }
        Use-Sandbox { param($s)
            $s.Fake.Titles = { 'Memory [New]' }
            (Invoke-Measure $s '[New]') -join "`n" | Should Match 'titleMatched: True'
        }
    }
    foreach ($expect in '', '  ') {
        It "refuses an empty -Expect ('$expect'), before it starts anything" {
            Use-Sandbox { param($s)
                $s.Fake.Titles = { 'Memory' }
                { Invoke-Measure $s $expect } | Should Throw
                @($s.Fake.Calls -like 'StartProgram*').Count | Should Be 0
            }
        }
    }
    $bad = [ordered]@{ File = 'none.tmx'; Exe = 'none.exe'; Out = 'none\result.txt' }
    foreach ($name in $bad.Keys) {
        $leaf = $bad[$name]
        It "checks -$name before it starts anything" {
            Use-Sandbox { param($s)
                { Invoke-Measure $s 'x' @{ $name = "$($s.Root)\$leaf" } } | Should Throw
                @($s.Fake.Calls -like 'StartProgram*').Count | Should Be 0
            }
        }
    }
    It 'refuses to overwrite a result' {
        Use-Sandbox { param($s)
            [IO.File]::WriteAllText("$($s.Root)\result.txt", 'old')
            { Invoke-Measure $s 'x' } | Should Throw
            [IO.File]::ReadAllText("$($s.Root)\result.txt") | Should Be 'old'
        }
    }
    It 'refuses while a Felix runs' {
        Use-Sandbox { param($s)
            $s.Fake.Processes = @([pscustomobject]@{ Name = 'felix'; Id = 42 })
            { Invoke-Measure $s 'x' } | Should Throw '42'
            @($s.Fake.Calls -like 'StartProgram*').Count | Should Be 0
        }
    }
    It 'stops the process it started when reading the titles fails' {
        Use-Sandbox { param($s)
            $s.Fake.Titles = { throw 'simulated failure' }
            { Invoke-Measure $s 'x' } | Should Throw 'simulated failure'
            @($s.Fake.Calls -like 'StopStarted*').Count | Should Be 1
        }
    }
    It 'keeps the result, and reports the process, when it can''t be stopped' {
        Use-Sandbox { param($s)
            $s.Fake.Titles = { 'big.tmx - Felix' }
            $s.Fake.Before = { param($f, $n, $op) if ($op -eq 'StopStarted') { throw 'access denied' } }
            $out = (Invoke-Measure $s 'big.tmx') -join "`n"
            $out | Should Match 'titleMatched: True'
            $out | Should Match 'NOTE: .*4321.*access denied'
            [IO.File]::ReadAllText("$($s.Root)\result.txt") | Should Match '4321'
        }
    }
    It 'keeps the first error when the process can''t be stopped either' {
        Use-Sandbox { param($s)
            $s.Fake.Titles = { throw 'first failure' }
            $s.Fake.Before = { param($f, $n, $op) if ($op -eq 'StopStarted') { throw 'access denied' } }
            $message = ''
            $WarningPreference = 'SilentlyContinue'
            try { Invoke-Measure $s 'x' } catch { $message = "$_" }
            $message | Should Match 'first failure'
        }
    }
    It 'lists every window title, even one that is a table member name' {
        Use-Sandbox { param($s)
            $s.Fake.Titles = { 'Keys', 'Values', 'Memory', 'Count', 'big.tmx' }
            $out = (Invoke-Measure $s 'big.tmx') -join "`n"
            foreach ($title in 'Keys', 'Values', 'Memory', 'Count', 'big.tmx') { $out | Should Match "$([regex]::Escape($title)) @ \d+s" }
        }
    }
    It 'makes the inputs of the script mandatory' {
        $ast = [Management.Automation.Language.Parser]::ParseFile("$ScriptDir\Measure-ReleaseLoad.ps1", [ref]$null, [ref]$null)
        foreach ($name in 'File', 'Expect', 'Out') {
            $p = $ast.ParamBlock.Parameters | Where-Object { $_.Name.VariablePath.UserPath -eq $name }
            ($p.Attributes | ForEach-Object { $_.Extent.Text }) -join ' ' | Should Match 'Mandatory'
        }
    }
}

Describe 'Choosing a Felix process' {
    $one = [pscustomobject]@{ Name = 'felix'; Id = 10; Path = 'C:\a\felix.exe' }
    $two = [pscustomobject]@{ Name = 'felix'; Id = 20; Path = 'C:\b\felix.exe' }
    It 'uses the only one, or the one given' {
        Select-FelixProcessId 0 @($one) | Should Be 10
        Select-FelixProcessId 20 @($one, $two) | Should Be 20
    }
    It 'asks for -ProcessId when several run, and names them' {
        { Select-FelixProcessId 0 @($one, $two) } | Should Throw '10 C:\a\felix.exe; 20 C:\b\felix.exe'
    }
    It 'says when none runs' { { Select-FelixProcessId 0 @() } | Should Throw 'No Felix process is running' }
    It 'reads from every process' {
        (Select-FelixProcessIdsToRead 0 @($one, $two)) -join ',' | Should Be '10,20'
        (Select-FelixProcessIdsToRead 20 @($one, $two)) -join ',' | Should Be '20'
        @(Select-FelixProcessIdsToRead 0 @()).Count | Should Be 0
    }
    It 'has no process lookup in a default value' {
        $ast = [Management.Automation.Language.Parser]::ParseFile("$ScriptDir\Watch-QAAssertions.ps1", [ref]$null, [ref]$null)
        @($ast.ParamBlock.FindAll({ param($n) $n -is [Management.Automation.Language.CommandAst] -and $n.GetCommandName() -eq 'Get-Process' }, $true)).Count | Should Be 0
    }
}

Describe 'Invoke-AssertionSweep' {
    It 'keeps non-ASCII window titles and dialog text' {
        Use-Sandbox { param($s)
            # Stand-ins for Set-QAWindow.ps1 and Move-QADialog.ps1. They only print.
            $ja = -join [char[]](0x65E5, 0x672C, 0x8A9E)
            $bom = New-Object Text.UTF8Encoding($true)
            [IO.File]::WriteAllText("$($s.Root)\list.ps1", "param([int]`$ProcessId, [switch]`$List) `"1`t'$ja'`"; `"2`t'ERROR'`"; exit 0", $bom)
            [IO.File]::WriteAllText("$($s.Root)\move.ps1", "param([long]`$H, [int]`$X, [int]`$Y) `"Expression: $ja `$H `$X `$Y`"", $bom)
            # A console code page without Japanese, as on many PCs.
            $old = [Console]::OutputEncoding
            try {
                [Console]::OutputEncoding = [Text.Encoding]::GetEncoding(437)
                $out = Invoke-AssertionSweep -ProcessId 5 -LogFile "$($s.Root)\log.txt" -X 400 -Y 300 -ListScript "$($s.Root)\list.ps1" -MoveScript "$($s.Root)\move.ps1"
            } finally { [Console]::OutputEncoding = $old }
            $out -join "`n" | Should Match $ja
            $out -join "`n" | Should Match "MOVED ERROR: Expression: $ja 2 400 300"
            [IO.File]::ReadAllText("$($s.Root)\log.txt") | Should Match $ja
        }
    }
}

Describe 'New-QAOfficeFile' {
    It 'writes every sheet, even one that has the name of a table member' {
        # This script only writes the file it is given.
        Use-Sandbox { param($s)
            & "$ScriptDir\New-QAOfficeFile.ps1" -Path "$($s.Root)\a.xlsx" -Lines @('#sheet Keys', 'one', '#sheet Values', 'two', '#sheet Count', 'three') | Out-Null
            Add-Type -AssemblyName System.IO.Compression.FileSystem
            $zip = [IO.Compression.ZipFile]::OpenRead("$($s.Root)\a.xlsx")
            try {
                @($zip.Entries | Where-Object { $_.FullName -like 'xl/worksheets/*' }).Count | Should Be 3
                $reader = New-Object IO.StreamReader ($zip.GetEntry('xl/workbook.xml').Open())
                try { $text = $reader.ReadToEnd() } finally { $reader.Dispose() }
            } finally { $zip.Dispose() }
            foreach ($name in 'Keys', 'Values', 'Count') { $text | Should Match "name=`"$name`"" }
        }
    }
}

Describe 'First use gate' {
    # An example is a Restore-FelixPrefs.ps1 command without -Verify, or
    # Set-FelixPref.ps1 with -Set. The gate must be on its line or in the 8
    # lines above it. First use is the supervised exception. Script help must
    # name the gate too. This can't check instructions without a command.
    $restore = 'Restore-FelixPrefs\.ps1"?\s+-BackupDir(?![^\r\n]*-Verify)'
    $set = 'Set-FelixPref\.ps1"?`?\s+(?:-[A-Z]\w*\s+\S+\s+)*-Set\b'
    $found = @(foreach ($d in Get-ChildItem -LiteralPath (Split-Path $ScriptDir) -Recurse -File -Filter *.md) {
            $lines = [IO.File]::ReadAllLines($d.FullName); $inFirstUse = $false
            for ($i = 0; $i -lt $lines.Count; $i++) {
                if ($lines[$i] -match '^#{1,3} ') { $inFirstUse = $lines[$i] -ceq '### First use' }
                if (-not $inFirstUse -and $lines[$i] -match "$restore|$set") {
                    [pscustomobject]@{ Where = "$($d.Name):$($i + 1)"; Near = $lines[[Math]::Max(0, $i - 8)..$i] -join "`n" }
                }
            }
        })
    It 'finds the examples' { $found.Count -ge 4 | Should Be $true }
    foreach ($use in $found) {
        $near = $use.Near
        It "is next to the example at $($use.Where)" { $near | Should Match 'First use gate' }
    }
    foreach ($name in 'Restore-FelixPrefs.ps1', 'Set-FelixPref.ps1') {
        It "is in the help for $name" {
            ([IO.File]::ReadAllText("$ScriptDir\$name") -split '(?m)^#>')[0] | Should Match 'First use gate'
        }
    }
    It 'has both parts of First use, and says they are the supervised exception' {
        $guide = [IO.File]::ReadAllText("$ScriptDir\..\references\environment.md")
        $part = [regex]::Match($guide, '(?s)\r?\n### First use\r?\n(.*?)\r?\n### ').Groups[1].Value
        $part | Should Match 'supervised exception'
        $part | Should Match '(?m)^#### Part 1: VM or spare account\r?$'
        $part | Should Match '(?m)^#### Part 2: first restore on this profile\r?$'
        $part | Should Match "gate doesn't have to have passed yet"
    }
    It 'says where the result is recorded, and is linked from both guides' {
        $guide = [IO.File]::ReadAllText("$ScriptDir\..\references\environment.md")
        $guide | Should MatchExactly '(?m)^### First use gate\r?$'
        $guide | Should Match 'FelixQA\\first-use\.md'
        $guide | Should Match '\(#first-use-gate\)'
        [IO.File]::ReadAllText("$ScriptDir\..\SKILL.md") | Should Match 'references/environment\.md#first-use-gate'
    }
}

Describe 'Dates in names (read from source)' {
    foreach ($file in Get-ChildItem -LiteralPath $ScriptDir -Recurse -Filter *.ps1) {
        $path = $file.FullName
        It "$($file.Name) uses the invariant culture for every date it formats" {
            foreach ($line in [IO.File]::ReadAllLines($path)) { if ($line -cmatch 'yyyy') { $line | Should Match 'InvariantCulture' } }
        }
    }
}

Describe 'Relative paths' {
    It 'New-QAOfficeFile writes to the PowerShell location' {
        # This script only writes the file it is given.
        Use-Sandbox { param($s)
            [void][IO.Directory]::CreateDirectory("$($s.Root)\here"); [void][IO.Directory]::CreateDirectory("$($s.Root)\process")
            $cwd = [Environment]::CurrentDirectory
            Push-Location -LiteralPath "$($s.Root)\here"
            try {
                [Environment]::CurrentDirectory = "$($s.Root)\process"
                & "$ScriptDir\New-QAOfficeFile.ps1" -Path 'a.docx' -Lines @('One.') | Out-Null
            } finally { Pop-Location; [Environment]::CurrentDirectory = $cwd }
            [IO.File]::Exists("$($s.Root)\here\a.docx") | Should Be $true
        }
    }
    foreach ($case in @('Capture-QAWindow.ps1', 'OutputPath'), @('Capture-QACrop.ps1', 'OutputPath'), @('Invoke-VMMouse.ps1', 'Screenshot')) {
        $file, $name = $case
        It "$file resolves -$name with Resolve-QAPath (read from source)" {
            $text = [IO.File]::ReadAllText("$ScriptDir\$file")
            $text | Should Match "\`$$name = Resolve-QAPath \`$$name"
            $text | Should Not Match 'GetFullPath'
        }
    }
    It 'Resolve-QAPath refuses a registry path' { { Resolve-QAPath 'HKCU:\Software' } | Should Throw 'not a file path' }
}

Describe 'Every script (read from source, never run)' {
    foreach ($file in Get-ChildItem -LiteralPath $ScriptDir, $PSScriptRoot -Recurse -File -Filter *.ps1) {
        $errors = $null
        $ast = [Management.Automation.Language.Parser]::ParseFile($file.FullName, [ref]$null, [ref]$errors)
        It "$($file.Name) parses, and has a BOM if it isn't ASCII" {
            @($errors).Count | Should Be 0
            $bytes = [IO.File]::ReadAllBytes($file.FullName)
            if (@($bytes | Where-Object { $_ -gt 127 }).Count) { ($bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF) | Should Be $true }
        }
        if ($file.FullName -notlike "$ScriptDir\*") { continue }
        It "$($file.Name) doesn't redirect stderr, which can throw under Stop" {
            @($ast.FindAll({ param($n) $n -is [Management.Automation.Language.RedirectionAst] -and "$($n.FromStream)" -in 'Error', 'All' }, $true)).Count | Should Be 0
        }
        It "$($file.Name) doesn't reuse a parameter name with different letter case" {
            function Get-Scope($Node) { while ($Node -and $Node -isnot [Management.Automation.Language.ScriptBlockAst] -and $Node -isnot [Management.Automation.Language.FunctionDefinitionAst]) { $Node = $Node.Parent }; $Node }
            $params = @($ast.FindAll({ param($n) $n -is [Management.Automation.Language.ParameterAst] }, $true))
            $bad = @($ast.FindAll({ param($n) $n -is [Management.Automation.Language.AssignmentStatementAst] -and $n.Left -is [Management.Automation.Language.VariableExpressionAst] }, $true) | ForEach-Object {
                    $name = $_.Left.VariablePath.UserPath; $scope = Get-Scope $_.Parent
                    $same = @($params | Where-Object { (Get-Scope $_.Parent) -eq $scope -or (Get-Scope $_.Parent).Body -eq $scope } | ForEach-Object { $_.Name.VariablePath.UserPath })
                    if ($name -in $same -and $name -cnotin $same) { $name }
                })
            $bad -join ',' | Should Be ''
        }
        # Compile the declarations, but never call them, and check how they pass text.
        $sources = @($ast.FindAll({ param($n) $n -is [Management.Automation.Language.StringConstantExpressionAst] -and $n.Value -match 'DllImport' }, $true) | ForEach-Object Value)
        foreach ($source in $sources) {
            It "$($file.Name) declares every Windows function that takes text as Unicode" {
                $n = 'T' + [guid]::NewGuid().ToString('N')
                $usings = ([regex]::Matches($source, '(?m)\busing [\w.]+;') | ForEach-Object Value) -join ' '
                $body = [regex]::Replace($source, '\busing [\w.]+;', '')
                $types = Add-Type -TypeDefinition "$usings namespace $n { $body }" -PassThru
                $checked = 0
                foreach ($m in $types | ForEach-Object { $_.GetMethods('Public,NonPublic,Static,DeclaredOnly') }) {
                    $import = [Runtime.InteropServices.DllImportAttribute]([Attribute]::GetCustomAttribute($m, [Runtime.InteropServices.DllImportAttribute]))
                    if (-not $import) { continue }
                    $checked++
                    if (@($m.GetParameters() | Where-Object { $_.ParameterType -in [string], [Text.StringBuilder] }).Count -and $import.CharSet -ne 'Unicode') { throw "$($m.Name) uses $($import.CharSet)" }
                }
                $checked -gt 0 | Should Be $true
            }
        }
    }
    foreach ($name in 'Capture-QACrop.ps1', 'Capture-QAWindow.ps1') {
        It "$name becomes DPI-aware before it copies the screen" {
            $ast = [Management.Automation.Language.Parser]::ParseFile("$ScriptDir\$name", [ref]$null, [ref]$null)
            function Get-CallOffset([string]$Method) {
                $ast.FindAll({ param($n) $n -is [Management.Automation.Language.InvokeMemberExpressionAst] -and "$($n.Member)" -eq $Method }.GetNewClosure(), $true) | Select-Object -First 1 | ForEach-Object { $_.Extent.StartOffset }
            }
            $aware = Get-CallOffset 'SetProcessDPIAware'
            $aware | Should Not BeNullOrEmpty
            $aware -lt (Get-CallOffset 'CopyFromScreen') | Should Be $true
        }
    }
    It 'Invoke-VMMouse always disposes of its image, and reports cleanup failures without hiding another error' {
        $ast = [Management.Automation.Language.Parser]::ParseFile("$ScriptDir\Invoke-VMMouse.ps1", [ref]$null, [ref]$null)
        foreach ($text in '.Dispose()', '$probe', '.UnlockMachine()') {
            $tries = @($ast.FindAll({ param($n) $n -is [Management.Automation.Language.TryStatementAst] -and $n.Finally -and $n.Finally.Extent.Text.Contains($text) }, $true))
            $tries.Count | Should Be 1
            if ($text -ne '.Dispose()') {
                $inner = @($tries[0].Finally.FindAll({ param($n) $n -is [Management.Automation.Language.TryStatementAst] -and $n.Body.Extent.Text.Contains($text) }, $true))
                $inner.Count | Should Be 1
                $inner[0].CatchClauses[0].Extent.Text | Should Match 'Write-Warning'
            }
        }
        $ast.Extent.Text | Should Not Match 'Remove-Item[^\r\n]*SilentlyContinue'
    }
    It 'names the Windows constants in <File>' -TestCases @(@{ File = 'Set-QAWindow.ps1' }, @{ File = 'Move-QADialog.ps1' }) {
        param($File)
        $text = [IO.File]::ReadAllText("$ScriptDir\$File")
        foreach ($n in 'HWND_TOPMOST', 'HWND_NOTOPMOST', 'SWP_NOSIZE', 'SWP_NOMOVE', 'SWP_NOACTIVATE') { $text | Should Match $n }
    }
    It 'explains the property IDs in Get-QAUia' {
        $text = [IO.File]::ReadAllText("$ScriptDir\Get-QAUia.ps1")
        foreach ($n in '30003 ControlType', '30005 Name', '30007 AccessKey', '30009 IsKeyboardFocusable', '30011 AutomationId', '30012 ClassName', '30018 LabeledBy') { $text | Should Match $n }
    }
    It 'Invoke-VMMouse needs a VM name' {
        $ast = [Management.Automation.Language.Parser]::ParseFile("$ScriptDir\Invoke-VMMouse.ps1", [ref]$null, [ref]$null)
        $p = $ast.ParamBlock.Parameters | Where-Object { $_.Name.VariablePath.UserPath -eq 'VM' }
        $p.DefaultValue | Should Be $null
        ($p.Attributes | ForEach-Object { $_.Extent.Text }) -join ' ' | Should Match 'Mandatory'
    }
}

Describe 'Guide examples' {
    $docs = Get-ChildItem -LiteralPath (Split-Path $ScriptDir) -Recurse -File | Where-Object { $_.Extension -in '.md', '.ps1' -and $_.FullName -notlike "$PSScriptRoot\*" }
    # Every use of Set-QAWindow.ps1 with parameters, up to the end of its line or code span.
    $uses = @(foreach ($d in $docs) {
            foreach ($m in [regex]::Matches([IO.File]::ReadAllText($d.FullName), 'Set-QAWindow\.ps1"?(\s+-[A-Za-z][^\r\n`]*)')) {
                # Not a command: the two parameters' names, and the sweep's own arguments.
                if ($m.Groups[1].Value.Trim() -notmatch '^-Left/-Top$|^-MoveScript') { [pscustomobject]@{ File = $d.Name; Text = $m.Groups[1].Value } }
            }
        })
    It 'finds the Set-QAWindow examples' { $uses.Count -gt 8 | Should Be $true }
    foreach ($use in $uses) {
        $text = $use.Text
        It "Set-QAWindow.ps1$($text -replace '[^ -~]', '?') ($($use.File)) has the parameters it needs" {
            if ($text -notmatch '(?i)(^|\s)-List\b') {
                foreach ($name in 'ProcessId', 'Left', 'Top') { $text | Should Match "(^|\s)-$name\s" }
            }
        }
    }
}

Describe 'Capture examples' {
    $run = 'powershell -NoProfile -ExecutionPolicy Bypass -File '
    $found = @(foreach ($d in Get-ChildItem -LiteralPath (Split-Path $ScriptDir) -Recurse -File | Where-Object { $_.Extension -in '.md', '.ps1' -and $_.FullName -notlike "$PSScriptRoot\*" }) {
            foreach ($line in [IO.File]::ReadAllLines($d.FullName)) {
                if ($line -match 'Capture-QA(Crop|Window)\.ps1"?\s+-[A-Z]') { [pscustomobject]@{ File = $d.Name; Text = $line } }
            }
        })
    It 'finds them' { $found.Count -ge 3 | Should Be $true }
    foreach ($use in $found) {
        $line = $use.Text
        It "starts a new process ($($use.File)): $($line.Trim())" { $line | Should Match "$([regex]::Escape($run))\S*Capture-QA" }
    }
}

Describe 'Set-QAWindow parameters (read from source)' {
    $ast = [Management.Automation.Language.Parser]::ParseFile("$ScriptDir\Set-QAWindow.ps1", [ref]$null, [ref]$null)
    foreach ($name in 'ProcessId', 'Left', 'Top', 'Width', 'Height') {
        It "-$name has no default, and the script checks whether it was given" {
            $p = $ast.ParamBlock.Parameters | Where-Object { $_.Name.VariablePath.UserPath -eq $name }
            $p.DefaultValue | Should Be $null
            $ast.EndBlock.Extent.Text | Should Match "ContainsKey\('$name'\)"
        }
    }
    It 'never treats a number as "not given"' {
        $bad = @($ast.EndBlock.FindAll({ param($n)
                    $n -is [Management.Automation.Language.BinaryExpressionAst] -and
                    $n.Left.Extent.Text -match '^\$(ProcessId|Left|Top|Width|Height)$' -and $n.Right -is [Management.Automation.Language.ConstantExpressionAst]
                }, $true) | ForEach-Object { $_.Extent.Text })
        $bad -join '; ' | Should Be ''
    }
    It 'reports half of a pair before it uses any window function' {
        $throws = @($ast.FindAll({ param($n) $n -is [Management.Automation.Language.ThrowStatementAst] }, $true))
        $addType = $ast.Find({ param($n) $n -is [Management.Automation.Language.CommandAst] -and $n.GetCommandName() -eq 'Add-Type' }, $true)
        foreach ($text in '-Left and -Top together', '-Width and -Height together') {
            $t = @($throws | Where-Object { $_.Extent.Text.Contains($text) })
            $t.Count | Should Be 1
            $t[0].Extent.StartOffset -lt $addType.Extent.StartOffset | Should Be $true
        }
    }
    It 'allows negative positions' {
        foreach ($name in 'Left', 'Top') {
            $p = $ast.ParamBlock.Parameters | Where-Object { $_.Name.VariablePath.UserPath -eq $name }
            @($p.Attributes | Where-Object { "$($_.TypeName)" -match 'Validate' }).Count | Should Be 0
        }
    }
}

Describe 'Get-QAUia parameters (read from source)' {
    $ast = [Management.Automation.Language.Parser]::ParseFile("$ScriptDir\Get-QAUia.ps1", [ref]$null, [ref]$null)
    It 'needs a handle other than 0, and stops on errors' {
        $h = $ast.ParamBlock.Parameters | Where-Object { $_.Name.VariablePath.UserPath -eq 'Handle' }
        ($h.Attributes | ForEach-Object { $_.Extent.Text }) -join ' ' | Should Match 'Mandatory'
        ($h.Attributes | ForEach-Object { $_.Extent.Text }) -join ' ' | Should Match 'ValidateScript\(\{ \$_ -ne 0 \}\)'
        $ast.EndBlock.Statements[0].Extent.Text | Should BeExactly "`$ErrorActionPreference = 'Stop'"
    }
    It 'adds its type only once' {
        $add = $ast.Find({ param($n) $n -is [Management.Automation.Language.CommandAst] -and $n.GetCommandName() -eq 'Add-Type' }, $true)
        $n = $add
        while ($n -and $n -isnot [Management.Automation.Language.IfStatementAst]) { $n = $n.Parent }
        $n | Should Not BeNullOrEmpty
        $n.Clauses[0].Item1.Extent.Text | Should Match "'NativeUia' -as \[type\]"
    }
}

Describe 'Move-QADialog and Measure-ReleaseLoad parameters (read from source)' {
    It 'Move-QADialog needs a handle other than 0, and stops on errors' {
        $ast = [Management.Automation.Language.Parser]::ParseFile("$ScriptDir\Move-QADialog.ps1", [ref]$null, [ref]$null)
        $h = $ast.ParamBlock.Parameters | Where-Object { $_.Name.VariablePath.UserPath -eq 'H' }
        ($h.Attributes | ForEach-Object { $_.Extent.Text }) -join ' ' | Should Match 'Mandatory'
        $check = $h.Attributes | Where-Object { "$($_.TypeName)" -eq 'ValidateScript' }
        $check | Should Not BeNullOrEmpty
        # Run only the check itself.
        $test = [scriptblock]::Create($check.PositionalArguments[0].ScriptBlock.EndBlock.Extent.Text)
        @(0 | ForEach-Object $test)[0] | Should Be $false
        @(5 | ForEach-Object $test)[0] | Should Be $true
        $ast.EndBlock.Statements[0].Extent.Text | Should BeExactly "`$ErrorActionPreference = 'Stop'"
    }
    It 'Measure-ReleaseLoad takes -Exe, the installed Felix by default' {
        $ast = [Management.Automation.Language.Parser]::ParseFile("$ScriptDir\Measure-ReleaseLoad.ps1", [ref]$null, [ref]$null)
        $p = $ast.ParamBlock.Parameters | Where-Object { $_.Name.VariablePath.UserPath -eq 'Exe' }
        "$($p.DefaultValue.Extent.Text)" | Should Match 'Felix\\Felix\.exe'
        $ast.EndBlock.Extent.Text | Should Match '-Exe \$Exe\b'
    }
    foreach ($exe in 'felix.exe', '\felix.exe', 'C:felix.exe', 'ROOT\other.exe', "ROOT\felix$([char]0x200D).exe", 'ROOT\felix.exe\felix.exe') {
        It "Measure-ReleaseLoad refuses $($exe -replace '[^ -~]', '?') before it starts anything" {
            Use-Sandbox { param($s)
                foreach ($f in 'felix.exe', 'other.exe', "felix$([char]0x200D).exe", 'a.tmx') { [IO.File]::WriteAllText("$($s.Root)\$f", 'x') }
                $message = ''
                Push-Location -LiteralPath $s.Root
                try {
                    Measure-ReleaseLoad -System $s.Fake -Exe $exe.Replace('ROOT', $s.Root) -LogFile "$($s.Root)\felix.log" -File "$($s.Root)\a.tmx" -Expect 'x' -Out "$($s.Root)\r.txt" -TimeoutSec 1
                } catch { $message = "$_" } finally { Pop-Location }
                $message | Should Match 'full path to Felix.exe'
                @($s.Fake.Calls -like 'StartProgram*').Count | Should Be 0
            }
        }
    }
}

Describe 'Test-ComServerPid' {
    # Load only this function: the rest of the script declares COM functions.
    $ast = [Management.Automation.Language.Parser]::ParseFile("$ScriptDir\Get-ComServerPid.ps1", [ref]$null, [ref]$null)
    $f = $ast.Find({ param($n) $n -is [Management.Automation.Language.FunctionDefinitionAst] -and $n.Name -eq 'Test-ComServerPid' }, $true)
    It 'exists' { $f | Should Not BeNullOrEmpty }
    if ($f) { . ([scriptblock]::Create($f.Extent.Text)) }
    It 'accepts only an exact match' {
        Test-ComServerPid 1234 1234 | Should Be $true
        Test-ComServerPid 1234 1236 | Should Be $false
    }
    It 'fails for an unknown ID, or one that may not fit in 16 bits' {
        Test-ComServerPid -1 1234 | Should Be $false
        Test-ComServerPid 0 0 | Should Be $false
        Test-ComServerPid 4464 70000 | Should Be $false
        Test-ComServerPid 65535 65535 | Should Be $false
        Test-ComServerPid 65535 70000 | Should Be $false
    }
}
