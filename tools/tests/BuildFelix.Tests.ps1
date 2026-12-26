# Pester 3.4 (included with Windows PowerShell 5.1). Run:
#   powershell -NoProfile -ExecutionPolicy Bypass -Command "Invoke-Pester tools\tests"
# Nothing here runs MSBuild: the build runner is replaced by a script block.
. "$PSScriptRoot\..\lib\BuildFelix.ps1"

Describe 'Get-FelixBuildSteps' {
    function Format-Steps($Steps) { ($Steps | ForEach-Object { "$($_.Project) $($_.Configuration)|$($_.Platform)" }) -join "`n" }
    It 'builds both resource DLLs before Felix' {
        Format-Steps (Get-FelixBuildSteps -Configuration Debug -Target Felix -Platform x64) | Should Be (@(
                'Felix\EngResource\Felix English.vcxproj Unicode_Debug|Win32'
                'Felix\JpnResource\Felix Japanese.vcxproj Unicode_Debug|Win32'
                'Felix\Felix.vcxproj Unicode_Debug|Win32') -join "`n")
    }
    It 'builds the add-ins for the Office platform' {
        Format-Steps (Get-FelixBuildSteps -Configuration Release -Target Addins -Platform Win32) | Should Be (@(
                'WordAssist\WordAssist\WordAssist.vcxproj Release|Win32'
                'ExcelAssist\ExcelAssist\ExcelAssist.vcxproj Release|Win32'
                'PowerPointAssist\PowerPointAssist\PowerPointAssist.vcxproj Release|Win32') -join "`n")
    }
    It 'builds Felix, then the add-ins, for All' {
        $steps = @(Get-FelixBuildSteps -Configuration Debug -Target All -Platform x64)
        $steps.Count | Should Be 6
        $steps[2].Project | Should Be 'Felix\Felix.vcxproj'
        $steps[3].Configuration | Should Be 'Debug'
    }
    It 'builds the Testing exe on top of the Debug resource DLLs it copies' {
        Format-Steps (Get-FelixBuildSteps -Configuration Testing -Target Felix -Platform x64) | Should Be (@(
                'Felix\EngResource\Felix English.vcxproj Unicode_Debug|Win32'
                'Felix\JpnResource\Felix Japanese.vcxproj Unicode_Debug|Win32'
                'Felix\Felix.vcxproj Testing|Win32') -join "`n")
    }
    It 'refuses Testing for the add-ins, which test themselves after a Debug build' {
        { Get-FelixBuildSteps -Configuration Testing -Target Addins -Platform x64 } | Should Throw 'Debug'
    }
    It 'names only projects that exist' {
        $repo = Resolve-Path "$PSScriptRoot\..\.."
        foreach ($s in Get-FelixBuildSteps -Configuration Debug -Target All -Platform x64) { Test-Path -LiteralPath (Join-Path $repo $s.Project) | Should Be $true }
    }
}

Describe 'Find-FelixMSBuild' {
    It 'uses vswhere when it is there' {
        $vswhere = Join-Path $TestDrive 'vswhere.exe'
        [IO.File]::WriteAllText($vswhere, '')
        $found = Find-FelixMSBuild -VsWhere $vswhere -SearchRoots @() -RunVsWhere { param($exe) 'C:\VS\MSBuild\Current\Bin\MSBuild.exe' }
        $found | Should Be 'C:\VS\MSBuild\Current\Bin\MSBuild.exe'
    }
    It 'searches the Visual Studio folders without vswhere, newest first' {
        foreach ($v in '2022\Community', '18\Community') {
            $dir = Join-Path $TestDrive "vs\$v\MSBuild\Current\Bin"
            [void][IO.Directory]::CreateDirectory($dir); [IO.File]::WriteAllText("$dir\MSBuild.exe", '')
        }
        $found = Find-FelixMSBuild -VsWhere (Join-Path $TestDrive 'none.exe') -SearchRoots @(Join-Path $TestDrive 'vs') -RunVsWhere { throw 'not called' }
        $found | Should Be (Join-Path $TestDrive 'vs\2022\Community\MSBuild\Current\Bin\MSBuild.exe')
    }
    It 'falls back to the search when vswhere finds nothing' {
        $dir = Join-Path $TestDrive 'vs2\18\BuildTools\MSBuild\Current\Bin'
        [void][IO.Directory]::CreateDirectory($dir); [IO.File]::WriteAllText("$dir\MSBuild.exe", '')
        $vswhere = Join-Path $TestDrive 'vswhere.exe'; [IO.File]::WriteAllText($vswhere, '')
        Find-FelixMSBuild -VsWhere $vswhere -SearchRoots @(Join-Path $TestDrive 'vs2') -RunVsWhere { param($exe) } | Should Be "$dir\MSBuild.exe"
    }
    It 'says what to install when there is none' {
        { Find-FelixMSBuild -VsWhere (Join-Path $TestDrive 'none.exe') -SearchRoots @(Join-Path $TestDrive 'empty') -RunVsWhere { } } | Should Throw 'C++ workload'
    }
}

Describe 'Get-BuildErrorSummary' {
    $lines = @(
        'Felix.vcxproj -> C:\r\Felix\Unicode_Debug\Felix.exe'
        'C:\r\Felix\a.cpp(12,5): error C2065: ''x'': undeclared identifier [C:\r\Felix\Felix.vcxproj]'
        'C:\r\Felix\a.cpp(14,1): warning C4996: ''strcpy'': deprecated [C:\r\Felix\Felix.vcxproj]'
        'LINK : fatal error LNK1104: cannot open file ''Felix.exe'' [C:\r\Felix\Felix.vcxproj]'
        'C:\r\WordAssist\test.cpp(9): error: in "suite/case": check a == b has failed'
        'C:\r\Felix\a.cpp(12,5): error C2065: ''x'': undeclared identifier [C:\r\Felix\Felix.vcxproj]'
        'C:\Program Files\VS\Microsoft.CppCommon.targets(254,5): error MSB3073: The command "x" exited with code 1.'
        '    1 Warning(s)'
        '    an error in a comment line: not an MSBuild error'
    )
    $r = Get-BuildErrorSummary $lines
    It 'keeps each compiler, linker, MSBuild and Boost.Test error once, in order' {
        $r.Errors.Count | Should Be 4
        $r.Errors[0] | Should Match 'C2065'
        $r.Errors[1] | Should Match 'LNK1104'
        $r.Errors[2] | Should Match 'check a == b'
        $r.Errors[3] | Should Match 'MSB3073'
    }
    It 'counts the distinct warnings' { $r.WarningCount | Should Be 1 }
    It 'returns no errors for a clean log' { (Get-BuildErrorSummary @('Build succeeded.')).Errors.Count | Should Be 0 }
}

Describe 'Invoke-WithBuildLock' {
    $name = 'Local\FelixBuildLockTest-' + [guid]::NewGuid().ToString('N')
    It 'runs the body while holding the lock and returns its result' {
        $r = Invoke-WithBuildLock -Name $name -WaitSec 5 -Body { 42 }
        $r.Acquired | Should Be $true
        $r.Result | Should Be 42
    }
    It 'gives up after -WaitSec while another holder has it, without running the body' {
        $holder = [powershell]::Create()
        [void]$holder.AddScript({ param($n) $m = New-Object Threading.Mutex($false, $n); [void]$m.WaitOne(); Start-Sleep -Seconds 4; $m.ReleaseMutex(); $m.Dispose() }).AddArgument($name)
        $async = $holder.BeginInvoke()
        try {
            Start-Sleep -Milliseconds 700
            $ran = $false
            $r = Invoke-WithBuildLock -Name $name -WaitSec 1 -Body { $ran = $true }
            $r.Acquired | Should Be $false
            $ran | Should Be $false
        } finally { [void]$holder.EndInvoke($async); $holder.Dispose() }
    }
    It 'releases the lock when the body throws' {
        { Invoke-WithBuildLock -Name $name -WaitSec 5 -Body { throw 'boom' } } | Should Throw 'boom'
        $holder = [powershell]::Create()
        [void]$holder.AddScript({ param($n) $m = New-Object Threading.Mutex($false, $n); $got = $m.WaitOne(0); if ($got) { $m.ReleaseMutex() }; $m.Dispose(); $got }).AddArgument($name)
        try { $holder.Invoke()[0] | Should Be $true } finally { $holder.Dispose() }
    }
}

Describe 'Invoke-FelixBuild' {
    $steps = @(Get-FelixBuildSteps -Configuration Debug -Target Felix -Platform x64)
    It 'runs each step with its own log, and stops at the first failure' {
        $script:seen = @()
        $runner = { param($msbuild, $arguments, $log)
            $script:seen += , $arguments
            if ($arguments[0] -like '*Felix.vcxproj') { [IO.File]::WriteAllText($log, "a.cpp(1): error C2065: 'x'`r`n"); return 1 }
            [IO.File]::WriteAllText($log, "ok`r`n"); 0 }
        $r = @(Invoke-FelixBuild -MSBuild 'C:\msbuild.exe' -Repo 'C:\repo' -Steps ($steps + $steps[0]) -LogDir $TestDrive -Runner $runner)
        $r.Count | Should Be 3
        $r[2].ExitCode | Should Be 1
        $r[2].Errors[0] | Should Match 'C2065'
        Test-Path -LiteralPath $r[2].Log | Should Be $true
        $script:seen.Count | Should Be 3
    }
    It 'passes the configuration and platform, no node reuse, and a quiet console' {
        $script:args1 = $null
        $runner = { param($msbuild, $arguments, $log) if (-not $script:args1) { $script:args1 = $arguments }; 0 }
        $null = Invoke-FelixBuild -MSBuild 'C:\msbuild.exe' -Repo 'C:\repo' -Steps $steps -LogDir $TestDrive -Runner $runner
        $script:args1[0] | Should Be 'C:\repo\Felix\EngResource\Felix English.vcxproj'
        $script:args1 -contains '/p:Configuration=Unicode_Debug' | Should Be $true
        $script:args1 -contains '/p:Platform=Win32' | Should Be $true
        $script:args1 -contains '/nr:false' | Should Be $true
        $script:args1 -contains '/m' | Should Be $true
    }
    It 'turns off the add-ins'' post-build step when asked' {
        $script:all = @()
        $runner = { param($msbuild, $arguments, $log) $script:all += , ($arguments -join ' '); 0 }
        $null = Invoke-FelixBuild -MSBuild 'C:\m.exe' -Repo 'C:\repo' -Steps (Get-FelixBuildSteps -Configuration Debug -Target All -Platform x64) -LogDir $TestDrive -Runner $runner -NoPostBuild
        @($script:all | Where-Object { $_ -match 'PostBuildEventUseInBuild=false' }).Count | Should Be 3
        @($script:all | Where-Object { $_ -match 'Felix\.vcxproj.*PostBuildEventUseInBuild' }).Count | Should Be 0
    }
}

Describe 'build-felix.ps1 (read from source, never run)' {
    $text = [IO.File]::ReadAllText("$PSScriptRoot\..\build-felix.ps1")
    It 'uses the one machine-wide build lock' { $text | Should Match ([regex]::Escape("'Global\FelixBuildLock'")) }
    It 'exits 124 when the lock stays busy' { $text | Should Match 'exit 124' }
}
