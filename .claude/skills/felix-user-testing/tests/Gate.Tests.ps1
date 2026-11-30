. "$PSScriptRoot\FakeSystem.ps1"
$SkillDir = (Resolve-Path "$PSScriptRoot\..").Path
$Guide = [IO.File]::ReadAllText("$SkillDir\references\environment.md") -replace "`r`n", "`n"

# The examples in a guide that need the gate, and whether each has it: a
# Restore-FelixPrefs.ps1 command with -BackupDir but not -Verify, or
# Set-FelixPref.ps1 with -Set. A command ends at a backtick, comma, ;, |, & or #,
# so a later -Verify doesn't hide a full restore. The text "First use gate" must
# be on the example's own line or, for a code block, in the paragraph or list
# item just above the block. Headings and other items don't count. First use is
# exempt, because it's the supervised exception.
# This can't check instructions without a command, or other forms of these
# commands. It checks only where the text is, not whether it means the right thing.
function Get-GateExample([string[]]$Lines) {
    $inFirstUse = $false; $inBlock = $false; $intro = ''; $item = ''
    for ($i = 0; $i -lt $Lines.Count; $i++) {
        $line = $Lines[$i]
        if ($line -cmatch '^\s*```') {
            $inBlock = -not $inBlock
            if ($inBlock) { $intro = $item }
            continue
        }
        if (-not $inBlock) {
            if ($line -cmatch '^#{1,6} ') {
                if ($line -cmatch '^#{1,3} ') { $inFirstUse = $line -ceq '### First use' }
                $item = ''
            }
            elseif ($line -cmatch '^\s*(?:[-*]|[0-9]+\.|[a-z]\.)\s' -or ($line.Trim() -and $i -gt 0 -and -not $Lines[$i - 1].Trim())) { $item = $line }
            elseif ($line.Trim()) { $item += "`n$line" }
        }
        $needs = @([regex]::Matches($line, 'Restore-FelixPrefs\.ps1[^`,;|&#]*') | Where-Object { $_.Value -cmatch '\s-BackupDir\b' -and $_.Value -cnotmatch '\s-Verify\b' }).Count +
            [regex]::Matches($line, 'Set-FelixPref\.ps1[^`,;|&#]*\s-Set\b').Count
        if ($needs -and -not $inFirstUse) {
            [pscustomobject]@{ Line = $i + 1; HasGate = $line.Contains('First use gate') -or ($inBlock -and $intro.Contains('First use gate')) }
        }
    }
}

Describe 'First use gate text' {
    $gate = 'See the First use gate.'
    $fence = '```'
    $cases = [ordered]@{
        'the gate on its own line' = $true, @("Run ``Set-FelixPref.ps1 -Set 'a/b=1'`` ($gate)")
        'the gate in the paragraph above a block' = $true, @($gate, '', $fence, 'Restore-FelixPrefs.ps1 -BackupDir x', $fence)
        'the gate in the list item above a block' = $true, @("- $gate", '', $fence, 'Restore-FelixPrefs.ps1 -BackupDir x', $fence)
        'the gate only in a heading' = $false, @('### First use gate', '', 'Run this:', '', $fence, 'Restore-FelixPrefs.ps1 -BackupDir x', $fence)
        'the gate only in another list item' = $false, @("- $gate", '- Run this:', $fence, 'Restore-FelixPrefs.ps1 -BackupDir x', $fence)
        'the gate only in an earlier paragraph' = $false, @($gate, '', "Run ``Set-FelixPref.ps1 -Set 'a/b=1'``.")
        '-Verify later on the line' = $false, @('Run `Restore-FelixPrefs.ps1 -BackupDir x`, then add `-Verify`.')
        'another command with -Verify later on the line' = $false, @('Restore-FelixPrefs.ps1 -BackupDir x; Restore-FelixPrefs.ps1 -BackupDir x -Verify')
    }
    foreach ($name in $cases.Keys) {
        $expected, $lines = $cases[$name]
        It "is judged correctly: $name" {
            $r = @(Get-GateExample $lines)
            $r.Count | Should Be 1
            $r[0].HasGate | Should Be $expected
        }
    }
    It 'ignores -Verify and -List commands' {
        @(Get-GateExample @('Restore-FelixPrefs.ps1 -BackupDir x -Verify', 'Set-FelixPref.ps1 -List')).Count | Should Be 0
    }

    $found = 0
    foreach ($d in Get-ChildItem -LiteralPath $SkillDir -Recurse -File -Filter *.md) {
        foreach ($use in @(Get-GateExample ([IO.File]::ReadAllLines($d.FullName)))) {
            $found++
            $has = $use.HasGate
            It "is with the example at $($d.Name):$($use.Line)" { $has | Should Be $true }
        }
    }
    It 'finds the examples' { $found -ge 4 | Should Be $true }

    foreach ($name in 'Restore-FelixPrefs.ps1', 'Set-FelixPref.ps1') {
        It "is in the help for $name, which says the script doesn't enforce it" {
            $help = ([IO.File]::ReadAllText("$SkillDir\scripts\$name") -split '(?m)^#>')[0]
            $help | Should Match 'First use gate'
            $help | Should Match "doesn't\s+enforce"
        }
    }
    It 'has both parts of First use, and says they are the supervised exception' {
        $part = [regex]::Match($Guide, '(?s)\n### First use\n(.*?)\n### ').Groups[1].Value
        $part | Should Match 'supervised exception'
        $part | Should MatchExactly '(?m)^#### Part 1: VM or spare account$'
        $part | Should MatchExactly '(?m)^#### Part 2: first restore on this profile$'
        $part | Should Match "gate doesn't have to have passed yet"
    }
    It 'says where the result is recorded, and is linked from both guides' {
        $Guide | Should MatchExactly '(?m)^### First use gate$'
        $Guide | Should Match 'FelixQA\\first-use\.md'
        $Guide | Should Match '\(#first-use-gate\)'
        [IO.File]::ReadAllText("$SkillDir\SKILL.md") | Should Match 'references/environment\.md#first-use-gate'
    }
    It 'has the Windows difference in Part 2 of the record' {
        $template = [regex]::Match($Guide, '(?s)```text\n(Part 1: .*?)\n```').Groups[1].Value
        $one, $two = $template -split '(?m)^Part 2: '
        $one | Should Not Match 'Windows differs'
        $two | Should Match '(?m)^Windows differs from Part 1''s \('
        $two | Should Match 'not compared yet'
    }
    It 'sends every hand edit of a live file to the hand edit rules' {
        $lines = @($Guide -split "`n" | Where-Object { $_ -cmatch '^- ' -and $_ -cmatch 'felix_rules\.frules|style\.css|template under test' })
        $lines.Count -ge 3 | Should Be $true
        foreach ($line in $lines) { $line | Should Match '\(#hand-edits\)' }
    }
    It 'sends each start and end rule in SKILL.md to the pending restore rules' {
        $lines = @([IO.File]::ReadAllLines("$SkillDir\SKILL.md") | Where-Object { $_ -cmatch '^(\*\*Resuming|1\. First check|2\. If no|- \*\*Session folders|- \*\*Preferences)' })
        $lines.Count | Should Be 5
        foreach ($line in $lines) { $line | Should Match 'environment\.md#pending-restores' }
    }
}

# The script check from the guide, run in temporary Git repositories. It never
# runs the separate Windows block, which reads the registry.
Describe 'First use gate script check' {
    $base = '.claude/skills/felix-user-testing/scripts'
    $blocks = @([regex]::Matches($Guide, '(?ms)^```powershell\n(.*?)^```') | ForEach-Object { $_.Groups[1].Value } | Where-Object { $_ -cmatch 'git' -and $_ -cmatch 'Part 1 commit' })
    $code = if ($blocks.Count -eq 1) { $blocks[0] } else { '' }

    # These two checks guard against accidents in the guide's block. They aren't
    # a security boundary. They don't cover type casts, changed definitions of
    # allowed commands, the values of variables, or what Git itself does, such
    # as its filters.
    #
    # Only these commands, with no .NET or method calls, registry, redirections
    # or increments. Assignments only to simple local variables.
    function Test-SafeBlock([string]$Text) {
        $errors = $null
        $ast = [Management.Automation.Language.Parser]::ParseInput($Text, [ref]$null, [ref]$errors)
        if (@($errors).Count -or $Text -cmatch 'HK(LM|CU)|Registry|reg\.exe|HKEY_') { return $false }
        foreach ($c in $ast.FindAll({ param($n) $n -is [Management.Automation.Language.CommandAst] }, $true)) {
            $name = $c.GetCommandName()
            if (-not $name) { if ($c.CommandElements[0] -is [Management.Automation.Language.ScriptBlockExpressionAst]) { continue }; return $false }
            if ($name -cnotin 'git', 'Invoke-Git', 'Test-Path', 'ForEach-Object') { return $false }
            # ForEach-Object takes only one script block. A member name could call a method.
            if ($name -ceq 'ForEach-Object' -and ($c.CommandElements.Count -ne 2 -or $c.CommandElements[1] -isnot [Management.Automation.Language.ScriptBlockExpressionAst])) { return $false }
        }
        foreach ($a in $ast.FindAll({ param($n) $n -is [Management.Automation.Language.AssignmentStatementAst] }, $true)) {
            if ($a.Left -isnot [Management.Automation.Language.VariableExpressionAst] -or -not $a.Left.VariablePath.IsUnqualified) { return $false }
        }
        @($ast.FindAll({ param($n)
                    $n -is [Management.Automation.Language.InvokeMemberExpressionAst] -or $n -is [Management.Automation.Language.RedirectionAst] -or
                    ($n -is [Management.Automation.Language.UnaryExpressionAst] -and "$($n.TokenKind)" -cmatch 'PlusPlus|MinusMinus')
                }, $true)).Count -eq 0
    }
    # Git is called only once, inside Invoke-Git, exactly as below. Each use of
    # Invoke-Git has one argument: an array, or an array that ends in '--' plus
    # $paths. The array starts with a subcommand that only reads. After that, it
    # can hold only $commit, $path and the exact options that the block needs.
    function Test-ReadOnlyGit([string]$Text) {
        $ast = [Management.Automation.Language.Parser]::ParseInput($Text, [ref]$null, [ref]$null)
        $commands = @($ast.FindAll({ param($n) $n -is [Management.Automation.Language.CommandAst] }, $true))
        $git = @($commands | Where-Object { $_.GetCommandName() -ceq 'git' })
        $uses = @($commands | Where-Object { $_.GetCommandName() -ceq 'Invoke-Git' })
        if ($git.Count -ne 1 -or $git[0].Extent.Text -cne '& git --no-optional-locks --no-replace-objects -c core.fsmonitor=false @GitArgs' -or -not $uses.Count) { return $false }
        $options = '--', '--is-inside-work-tree', '--show-prefix', '-v', '--porcelain', '--untracked-files=all', '-t', '--quiet', '--no-ext-diff', '--no-textconv'
        foreach ($use in $uses) {
            if ($use.CommandElements.Count -ne 2) { return $false }
            $arg = $use.CommandElements[1]; $addsPaths = $false
            if ($arg -is [Management.Automation.Language.ParenExpressionAst]) {
                $sum = $arg.Pipeline.PipelineElements[0].Expression
                if ($sum -isnot [Management.Automation.Language.BinaryExpressionAst] -or $sum.Right.Extent.Text -cne '$paths') { return $false }
                $arg = $sum.Left; $addsPaths = $true
            }
            if ($arg -isnot [Management.Automation.Language.ArrayExpressionAst] -or $arg.SubExpression.Statements.Count -ne 1) { return $false }
            $list = $arg.SubExpression.Statements[0].PipelineElements[0].Expression
            if ($list -isnot [Management.Automation.Language.ArrayLiteralAst]) { return $false }
            $items = @($list.Elements)
            if ($items[0] -isnot [Management.Automation.Language.StringConstantExpressionAst] -or
                $items[0].Value -cnotin 'rev-parse', 'ls-files', 'status', 'cat-file', 'diff') { return $false }
            foreach ($item in $items | Select-Object -Skip 1) {
                $known = if ($item -is [Management.Automation.Language.StringConstantExpressionAst]) { $item.Value -cin $options } else { $item.Extent.Text -cin '$commit', '$path' }
                if (-not $known) { return $false }
            }
            if ($addsPaths -and $items[-1].Extent.Text -cne "'--'") { return $false }
        }
        $true
    }
    $safe = $code -and (Test-SafeBlock $code) -and (Test-ReadOnlyGit $code)
    It 'is one block, and uses only Git reads and simple checks' {
        $blocks.Count | Should Be 1
        $safe | Should Be $true
    }
    It 'would refuse to run a block that writes, reads the registry or calls something else' {
        foreach ($change in @('''cat-file''', '''checkout'''), @('--no-optional-locks', '--no-optional-locks commit'), @('''-t'', $commit', '''-t'', (Remove-Item x)'),
            @('try {', 'try { [IO.File]::Delete(''x'');'), @('try {', 'try { Get-Item HKCU:\Software;'), @('try {', 'try { git gc;')) {
            $code.Contains($change[0]) | Should Be $true
            $text = $code.Replace($change[0], $change[1])
            ((Test-SafeBlock $text) -and (Test-ReadOnlyGit $text)) | Should Be $false
        }
    }
    $call = "@('cat-file', '-t', `$commit)"
    $gaps = [ordered]@{
        'a redirection to a file' = 'try {', 'try { ''x'' > out.txt;'
        'a redirected command' = 'Test-Path -LiteralPath $path)', 'Test-Path -LiteralPath $path 2> out.txt)'
        'a property assignment' = 'try {', 'try { $paths.Length = 1;'
        'an index assignment' = 'try {', 'try { $paths[0] = ''x'';'
        'a property increment' = 'try {', 'try { $paths.Length++;'
        'an environment variable' = 'try {', 'try { $env:PATH = ''x'';'
        'a global variable' = 'try {', 'try { $global:x = 1;'
        'a function assignment' = 'try {', 'try { $function:x = ''y'';'
        'ForEach-Object with a member name' = 'try {', 'try { ''x'' | ForEach-Object Delete;'
        'ForEach-Object -MemberName' = 'try {', 'try { ''x'' | ForEach-Object -MemberName Delete;'
        'ForEach-Object with two script blocks' = 'try {', 'try { ''x'' | ForEach-Object { 1 } { 2 };'
        '--output' = "'--quiet'", "'--output=out.txt'"
        '--output and a file name' = "'--quiet'", "'--output', 'out.txt'"
        'an option that runs other programs' = "'--no-ext-diff'", "'--ext-diff'"
        'a variable before the subcommand' = $call, "@(`$commit, 'cat-file', '-t')"
        'built text before the subcommand' = $call, "@(`"-c`$commit`", 'cat-file', '-t')"
        'another array before the subcommand' = $call, "(@(`$commit) + @('cat-file', '-t'))"
        'an extra argument' = $call, "$call 'x'"
        'paths that aren''t after --' = "'--porcelain', '--untracked-files=all', '--')", "'--porcelain', '--untracked-files=all')"
        # These were refused before this list was added.
        'a variable instead of an array' = $call, '$paths'
        'an option before the subcommand' = $call, "@('-c', 'x=y', 'cat-file')"
        'a changed git call' = '& git ', '& git -c x=y '
        'replace refs allowed' = ' --no-replace-objects', ''
        'file monitor hooks allowed' = ' -c core.fsmonitor=false', ''
    }
    foreach ($name in $gaps.Keys) {
        $find, $put = $gaps[$name]
        It "would refuse to run a block with $name" {
            $code.Contains($find) | Should Be $true
            $text = $code.Replace($find, $put)
            $errors = $null
            $null = [Management.Automation.Language.Parser]::ParseInput($text, [ref]$null, [ref]$errors)
            @($errors).Count | Should Be 0
            ((Test-SafeBlock $text) -and (Test-ReadOnlyGit $text)) | Should Be $false
        }
    }
    It 'runs as one command, so a pasted part can''t run alone' {
        $ast = [Management.Automation.Language.Parser]::ParseInput($code, [ref]$null, [ref]$null)
        @($ast.EndBlock.Statements).Count | Should Be 1
    }
    It 'reads Windows in a separate block' {
        $code | Should Not Match 'HKLM'
        @([regex]::Matches($Guide, '(?ms)^```powershell\n(.*?)^```') | Where-Object { $_.Groups[1].Value -cmatch 'HKLM:.*CurrentVersion' -and $_.Groups[1].Value -cnotmatch '\bgit\b' }).Count | Should Be 1
    }
    It 'says exactly what a pass prints' {
        $Guide | Should MatchExactly '`SCRIPT CHECK PASSED, commits checked: 2`'
        $Guide | Should MatchExactly '`SCRIPT CHECK PASSED, commits checked: 1`'
    }

    # Runs the body with Git limited to the sandbox: no outside settings, no
    # search above the sandbox, made-up author details. Puts the variables back.
    function Use-GitSandbox([scriptblock]$Body) {
        $root = New-Sandbox
        # Unusual names, because the body can see this function's variables.
        $sandboxOld = @{}
        foreach ($sandboxVar in @(Get-ChildItem Env: | Where-Object { $_.Name -like 'GIT_*' -or $_.Name -in 'HOME', 'XDG_CONFIG_HOME' })) { $sandboxOld[$sandboxVar.Name] = $sandboxVar.Value }
        $cwd = (Get-Location).ProviderPath
        try {
            foreach ($sandboxVar in @($sandboxOld.get_Keys())) { Remove-Item -LiteralPath "Env:$sandboxVar" }
            [IO.File]::WriteAllText("$root\empty.config", '')
            $env:GIT_CONFIG_NOSYSTEM = '1'; $env:GIT_CONFIG_SYSTEM = "$root\empty.config"; $env:GIT_CONFIG_GLOBAL = "$root\empty.config"
            $env:HOME = $root; $env:XDG_CONFIG_HOME = $root; $env:GIT_CEILING_DIRECTORIES = $root.Replace('\', '/'); $env:GIT_TERMINAL_PROMPT = '0'
            foreach ($sandboxVar in 'AUTHOR', 'COMMITTER') {
                Set-Item "Env:GIT_${sandboxVar}_NAME" 'Test'; Set-Item "Env:GIT_${sandboxVar}_EMAIL" 'none'; Set-Item "Env:GIT_${sandboxVar}_DATE" '2030-01-02T03:04:05Z'
            }
            & $Body $root
        } finally {
            Set-Location -LiteralPath $cwd
            foreach ($sandboxVar in @(Get-ChildItem Env: | Where-Object { $_.Name -like 'GIT_*' -or $_.Name -in 'HOME', 'XDG_CONFIG_HOME' })) { Remove-Item -LiteralPath "Env:$($sandboxVar.Name)" }
            foreach ($sandboxVar in $sandboxOld.get_Keys()) { Set-Item -LiteralPath "Env:$sandboxVar" -Value $sandboxOld[$sandboxVar] }
            Remove-Sandbox $root
        }
    }
    # Every Git command that writes goes through this, and names its repository.
    function Invoke-TestGit([string]$Repo, [string[]]$GitArgs) {
        Assert-SandboxPath $Repo ([IO.Path]::GetTempPath().TrimEnd('\'))
        if ($Repo -notmatch '\\skilltests-[0-9a-f]{32}\\') { throw "OUTSIDE SANDBOX: $Repo" }
        # Without its own .git, Git could look for another repository.
        if ($GitArgs[0] -cne 'init' -and -not [IO.Directory]::Exists("$Repo\.git")) { throw "OUTSIDE SANDBOX: no repository in $Repo" }
        $out = @(& git -C $Repo -c gc.auto=0 -c maintenance.auto=false -c core.autocrlf=false @GitArgs)
        if ($LASTEXITCODE -ne 0) { throw "git $($GitArgs -join ' ') failed ($LASTEXITCODE)" }
        $out
    }
    function Get-TestHash([string]$Repo, [string]$Name) {
        $hash = "$(Invoke-TestGit $Repo @('rev-parse', $Name))"
        if ($hash -cnotmatch '\A[0-9a-f]{40}\z') { throw "not a hash: $hash" }
        $hash
    }
    function New-TestRepo([string]$Repo) {
        [void][IO.Directory]::CreateDirectory($Repo)
        $null = Invoke-TestGit $Repo @('init', '--quiet', '--template=', '--initial-branch=main')
    }
    function Save-TestCommit([string]$Repo) {
        $null = Invoke-TestGit $Repo @('add', '--all')
        $null = Invoke-TestGit $Repo @('commit', '--quiet', '--allow-empty', '--no-verify', '-m', 'test')
        Get-TestHash $Repo 'HEAD'
    }
    # An older commit with other scripts, and HEAD, which matches the files.
    function New-SkillRepo([string]$Root) {
        $repo = "$Root\repo"
        New-TestRepo $repo
        foreach ($f in 'Backup-FelixPrefs.ps1', 'Restore-FelixPrefs.ps1', 'Set-FelixPref.ps1', 'lib/A.ps1') { Write-TestFile "$repo\$base\$f" "# old $f" }
        $older = Save-TestCommit $repo
        foreach ($f in 'Backup-FelixPrefs.ps1', 'lib/A.ps1') { Write-TestFile "$repo\$base\$f" "# new $f" }
        $head = Save-TestCommit $repo
        [pscustomobject]@{ Path = $repo; Older = $older; Head = $head; Scripts = "$repo\$base" }
    }
    # Run the guide's block as it would be pasted. Each commit is PowerShell text.
    function Invoke-ScriptCheck([string]$Folder, [string[]]$Commits) {
        Assert-SandboxPath $Folder ([IO.Path]::GetTempPath().TrimEnd('\'))
        if (-not $safe) { throw 'The block did not pass the safety check, so it was not run.' }
        $list = '@(''<Part 1 commit>'', ''<Part 2 commit>'')'
        if ([regex]::Matches($code, [regex]::Escape($list)).Count -ne 1) { throw 'The commit list was not found exactly once.' }
        Push-Location -LiteralPath $Folder
        try { @(& ([scriptblock]::Create($code.Replace($list, "@($($Commits -join ', '))")))) | ForEach-Object { "$_" } } finally { Pop-Location }
    }
    function Assert-Check($Out, [string]$Expected) {
        $Out = @($Out)
        if ($Expected -ceq 'FAILED') {
            $Out.Count | Should Be 1
            $Out[0] | Should MatchExactly '\ASCRIPT CHECK FAILED: '
            ($Out -join "`n") | Should Not Match 'PASSED'
        } else { ($Out -join "`n") | Should BeExactly $Expected }
    }
    $pass = 'SCRIPT CHECK PASSED, commits checked: '

    It 'passes at the root with two matching commits, with one, and with the same commit twice' {
        Use-GitSandbox { param($root)
            $r = New-SkillRepo $root
            # A later commit that changes nothing in the scripts.
            Write-TestFile "$($r.Path)\other.txt" 'x'
            $later = Save-TestCommit $r.Path
            Assert-Check (Invoke-ScriptCheck $r.Path @("'$($r.Head)'", "'$later'")) "${pass}2"
            Assert-Check (Invoke-ScriptCheck $r.Path @("'$($r.Head)'", "'$($r.Head)'")) "${pass}2"
            Assert-Check (Invoke-ScriptCheck $r.Path @("'$($r.Head)'")) "${pass}1"
        }
    }
    foreach ($sub in '.claude', '.claude\skills\felix-user-testing', '.claude\skills\felix-user-testing\scripts') {
        It "fails in a subfolder: $sub" {
            Use-GitSandbox { param($root)
                $r = New-SkillRepo $root
                Assert-Check (Invoke-ScriptCheck "$($r.Path)\$sub" @("'$($r.Older)'", "'$($r.Older)'")) 'FAILED'
            }
        }
    }
    It 'fails in another repository, and outside any repository' {
        Use-GitSandbox { param($root)
            New-TestRepo "$root\other"
            Write-TestFile "$root\other\a.txt" 'a'
            $h = Save-TestCommit "$root\other"
            Assert-Check (Invoke-ScriptCheck "$root\other" @("'$h'", "'$h'")) 'FAILED'
            [void][IO.Directory]::CreateDirectory("$root\none")
            Assert-Check (Invoke-ScriptCheck "$root\none" @("'$h'", "'$h'")) 'FAILED'
        }
    }
    It 'fails in an untracked copy of the skill inside another repository' {
        Use-GitSandbox { param($root)
            $r = New-SkillRepo $root
            $copy = "$($r.Path)\copy"
            [void][IO.Directory]::CreateDirectory($copy)
            Copy-Item -LiteralPath "$($r.Path)\.claude" -Destination "$copy\.claude" -Recurse
            Assert-Check (Invoke-ScriptCheck $copy @("'$($r.Head)'", "'$($r.Head)'")) 'FAILED'
        }
    }
    foreach ($name in 'Backup-FelixPrefs.ps1', 'Restore-FelixPrefs.ps1', 'Set-FelixPref.ps1', 'lib') {
        It "fails when a path is missing, even if that is committed: $name" {
            Use-GitSandbox { param($root)
                $r = New-SkillRepo $root
                Remove-Item -LiteralPath "$($r.Scripts)\$name" -Recurse
                $h = Save-TestCommit $r.Path
                Assert-Check (Invoke-ScriptCheck $r.Path @("'$h'", "'$h'")) 'FAILED'
            }
        }
    }
    foreach ($name in 'Set-FelixPref.ps1', 'lib') {
        It "fails when a path has no tracked files, even if Git ignores it: $name" {
            Use-GitSandbox { param($root)
                $r = New-SkillRepo $root
                $null = Invoke-TestGit $r.Path @('rm', '-r', '--quiet', '--cached', '--', "$base/$name")
                Write-TestFile "$($r.Path)\.git\info\exclude" "$base/$name"
                $h = Save-TestCommit $r.Path
                Assert-Check (Invoke-ScriptCheck $r.Path @("'$h'", "'$h'")) 'FAILED'
            }
        }
    }
    foreach ($case in 'changed', 'staged', 'untracked', 'hidden from Git') {
        It "fails when a script file is $case" {
            Use-GitSandbox { param($root)
                $r = New-SkillRepo $root
                if ($case -eq 'hidden from Git') { $null = Invoke-TestGit $r.Path @('update-index', '--assume-unchanged', "$base/lib/A.ps1") }
                Write-TestFile "$($r.Scripts)\lib\$(if ($case -eq 'untracked') { 'B' } else { 'A' }).ps1" '# edited'
                if ($case -eq 'staged') { $null = Invoke-TestGit $r.Path @('add', '--all') }
                Assert-Check (Invoke-ScriptCheck $r.Path @("'$($r.Head)'", "'$($r.Head)'")) 'FAILED'
            }
        }
    }
    It 'accepts only full hashes of commits' {
        Use-GitSandbox { param($root)
            $r = New-SkillRepo $root
            $null = Invoke-TestGit $r.Path @('branch', 'same')
            $null = Invoke-TestGit $r.Path @('tag', 'light')
            $null = Invoke-TestGit $r.Path @('tag', '-a', '-m', 'x', 'heavy')
            $tag = Get-TestHash $r.Path 'heavy'
            $tree = Get-TestHash $r.Path 'HEAD^{tree}'
            $h = $r.Head
            $bad = [ordered]@{
                'HEAD' = "'HEAD'"; 'a branch' = "'same'"; 'a tag' = "'light'"; 'an annotated tag' = "'heavy'"; 'a short hash' = "'$($h.Substring(0, 12))'"
                'extra text' = "'$h^0'"; 'more extra text' = "'$h~0'"; 'a space' = "'$h '"; 'a newline' = "('$h' + `"``n`")"; 'an unknown hash' = "'$('0123456789' * 4)'"
                'an annotated tag hash' = "'$tag'"; 'a tree hash' = "'$tree'"; 'an empty hash' = "''"; 'a placeholder' = "'<Part 2 commit>'"
            }
            $failed = @(foreach ($name in $bad.Keys) {
                    foreach ($commits in @($bad[$name], "'$h'"), @("'$h'", $bad[$name])) {
                        $out = @(Invoke-ScriptCheck $r.Path $commits)
                        if ($out.Count -ne 1 -or -not $out[0].StartsWith('SCRIPT CHECK FAILED: ', 'Ordinal')) { "${name}: $($out -join ' / ')" }
                    }
                })
            $failed -join "`n" | Should Be ''
            Assert-Check (Invoke-ScriptCheck $r.Path @()) 'FAILED'
        }
    }
    It 'fails with one matching commit and one that differs, in either order' {
        Use-GitSandbox { param($root)
            $r = New-SkillRepo $root
            Assert-Check (Invoke-ScriptCheck $r.Path @("'$($r.Head)'", "'$($r.Older)'")) 'FAILED'
            Assert-Check (Invoke-ScriptCheck $r.Path @("'$($r.Older)'", "'$($r.Head)'")) 'FAILED'
            Assert-Check (Invoke-ScriptCheck $r.Path @("'$($r.Older)'")) 'FAILED'
        }
    }
    It 'fails when a replace ref makes an old commit look like the current one' {
        Use-GitSandbox { param($root)
            $r = New-SkillRepo $root
            $null = Invoke-TestGit $r.Path @('replace', $r.Older, $r.Head)
            # The setup works: without the option, Git sees no difference.
            $null = Invoke-TestGit $r.Path @('diff', '--quiet', $r.Older, '--', $base)
            Assert-Check (Invoke-ScriptCheck $r.Path @("'$($r.Head)'", "'$($r.Older)'")) 'FAILED'
        }
    }
    It 'fails when a file monitor hook hides a change, and doesn''t run the hook' {
        Use-GitSandbox { param($root)
            $r = New-SkillRepo $root
            # Harmless: it says that nothing has changed, and writes a marker in
            # this sandbox repository's own .git folder.
            [IO.File]::WriteAllText("$($r.Path)\.git\qa-hook", "#!/bin/sh`nprintf x >> .git/qa-hook-ran`nprintf 'token\0'`n")
            $null = Invoke-TestGit $r.Path @('config', 'core.fsmonitor', './.git/qa-hook')
            $null = Invoke-TestGit $r.Path @('config', 'core.fsmonitorHookVersion', '2')
            $null = Invoke-TestGit $r.Path @('update-index', '--fsmonitor')
            $null = Invoke-TestGit $r.Path @('status')
            $null = Invoke-TestGit $r.Path @('update-index', '--fsmonitor-valid', "$base/lib/A.ps1")
            Write-TestFile "$($r.Scripts)\lib\A.ps1" '# changed, but hidden by the hook'
            # The setup works: the hook ran, and Git sees no change.
            $marker = "$($r.Path)\.git\qa-hook-ran"
            if (@(Invoke-TestGit $r.Path @('status', '--porcelain', '--', $base)).Count -or -not [IO.File]::Exists($marker)) { throw 'The hook did not hide the change.' }
            [IO.File]::Delete($marker)
            Assert-Check (Invoke-ScriptCheck $r.Path @("'$($r.Head)'", "'$($r.Head)'")) 'FAILED'
            [IO.File]::Exists($marker) | Should Be $false
        }
    }
    It 'fails when a variable points Git at another repository' {
        Use-GitSandbox { param($root)
            $r = New-SkillRepo $root
            foreach ($name in 'GIT_DIR', 'GIT_WORK_TREE', 'GIT_INDEX_FILE') {
                $value = @{ GIT_DIR = "$($r.Path)\.git"; GIT_WORK_TREE = $r.Path; GIT_INDEX_FILE = "$($r.Path)\.git\index" }[$name]
                Set-Item "Env:$name" $value
                try { $out = Invoke-ScriptCheck $r.Path @("'$($r.Head)'", "'$($r.Head)'") } finally { Remove-Item "Env:$name" }
                Assert-Check $out 'FAILED'
            }
        }
    }
}
