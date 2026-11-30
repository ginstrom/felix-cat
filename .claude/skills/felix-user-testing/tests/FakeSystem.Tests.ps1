. "$PSScriptRoot\FakeSystem.ps1"

Describe 'Test safety' {
    $sandbox = New-Sandbox
    try {
        It 'refuses the live Felix folder and everything in it' {
            { Assert-SandboxPath $RealFelixRoot (Split-Path $RealFelixRoot) } | Should Throw 'live Felix folder'
            { Assert-SandboxPath "$RealFelixRoot\prefs" (Split-Path $RealFelixRoot) } | Should Throw 'live Felix folder'
            { Assert-SandboxPath "$sandbox\..\..\Felix" $sandbox } | Should Throw 'OUTSIDE SANDBOX'
        }
        It 'refuses relative paths and paths outside the sandbox' {
            $fake = [FakeQASystem]::new($sandbox)
            { $fake.MoveFolder('prefs', "$sandbox\x") } | Should Throw 'OUTSIDE SANDBOX'
            { $fake.RemoveTree('C:\somewhere-else') } | Should Throw 'OUTSIDE SANDBOX'
            { $fake.RemoveTree($sandbox) } | Should Throw 'OUTSIDE SANDBOX'
            { [FakeQASystem]::new($RealFelixRoot) } | Should Throw 'OUTSIDE SANDBOX'
        }
        It 'refuses registry keys other than AssistantSuite' {
            $fake = [FakeQASystem]::new($sandbox)
            { $fake.DeleteKey('HKCU\Software') } | Should Throw 'OUTSIDE SANDBOX'
            { $fake.TestKey('HKCU\Software\AssistantSuiteOther') } | Should Throw 'OUTSIDE SANDBOX'
        }
        It 'blocks live commands in this process (looked up, never called)' {
            foreach ($name in $GuardedCommands) {
                $c = Get-Command $name
                "$($c.CommandType)" | Should Be 'Function'
                "$($c.Definition)" | Should Match 'LIVE CALL BLOCKED'
            }
        }
        It 'makes no sandbox in a process without the guards' {
            # A new process that only defines the helpers and asks for a sandbox.
            $helper = "$PSScriptRoot\FakeSystem.ps1"
            $out = powershell -NoProfile -ExecutionPolicy Bypass -Command ". '$helper'; try { Remove-Sandbox (New-Sandbox); 'MADE' } catch { 'REFUSED' }"
            "$out" | Should Be 'REFUSED'
        }
        It 'starts without the real layer (the runner checks again at the end)' {
            Test-LiveLayerLoaded | Should Be $false
        }
    } finally { Remove-Sandbox $sandbox }

    foreach ($case in 'no class', 'a dummy class') {
        It "the runner $(if ($case -eq 'no class') { 'passes' } else { 'fails' }) after a test file defines $case" {
            # The dummy only shares the real class's name. The real file is never loaded.
            $root = New-Sandbox
            try {
                $class = if ($case -eq 'a dummy class') { 'class LiveQASystem { [int]$Dummy }' } else { '' }
                [IO.File]::WriteAllText("$root\Dummy.Tests.ps1", "$class`r`nDescribe 'Dummy' { It 'passes' { 1 | Should Be 1 } }`r`n")
                $out = powershell -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot\Invoke-SkillTests.ps1" -TestFolder $root
                $code = $LASTEXITCODE
                "$out" | Should Match 'TOTAL 1  PASSED 1  FAILED 0'
                if ($case -eq 'no class') { $code | Should Be 0 }
                else { $code | Should Be 1; "$out" | Should Match 'LiveQASystem was loaded' }
            } finally { Remove-Sandbox $root }
        }
    }

    It 'has the same methods in the fake and the live adapter (read from source)' {
        function Get-Signature([string]$File, [string]$Class) {
            $ast = [Management.Automation.Language.Parser]::ParseFile($File, [ref]$null, [ref]$null)
            $type = $ast.Find({ param($n) $n -is [Management.Automation.Language.TypeDefinitionAst] -and $n.Name -eq $Class }, $true)
            @($type.Members | Where-Object { $_ -is [Management.Automation.Language.FunctionMemberAst] -and -not $_.IsHidden -and -not $_.IsConstructor } |
                ForEach-Object { '{0} {1}({2})' -f $_.ReturnType.TypeName.Name, $_.Name, (($_.Parameters | ForEach-Object { $_.StaticType.Name }) -join ',') } | Sort-Object)
        }
        $live = Get-Signature "$PSScriptRoot\..\scripts\lib\LiveSystem.ps1" 'LiveQASystem'
        $fake = Get-Signature "$PSScriptRoot\FakeSystem.ps1" 'FakeQASystem'
        $live.Count -gt 5 | Should Be $true
        ($fake -join "`n") | Should Be ($live -join "`n")
    }
}
