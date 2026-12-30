# The parts of build-felix.ps1. Dot-source it; it does nothing by itself.
# tools\tests\BuildFelix.Tests.ps1 tests every function without running MSBuild.

# The projects to build, in order. -Platform is Office's bitness and only
# affects the add-ins: Felix and its resource DLLs are always Win32.
function Get-FelixBuildSteps {
    param([Parameter(Mandatory)][ValidateSet('Debug', 'Release', 'Testing')][string]$Configuration,
        [Parameter(Mandatory)][ValidateSet('Felix', 'Addins', 'All')][string]$Target,
        [Parameter(Mandatory)][ValidateSet('x64', 'Win32')][string]$Platform)
    if ($Configuration -eq 'Testing' -and $Target -ne 'Felix') {
        throw "The add-ins have no Testing configuration: their Debug build runs their tests after it builds. Use -Configuration Debug -Target Addins."
    }
    $felixConfig = @{ Debug = 'Unicode_Debug'; Release = 'Unicode_Release'; Testing = 'Testing' }[$Configuration]
    # The Testing build copies lang\*.dll from Felix\Unicode_Debug\lang.
    $resourceConfig = if ($Configuration -eq 'Testing') { 'Unicode_Debug' } else { $felixConfig }
    $steps = @()
    if ($Target -in 'Felix', 'All') {
        $steps += [pscustomobject]@{ Project = 'Felix\EngResource\Felix English.vcxproj'; Configuration = $resourceConfig; Platform = 'Win32' }
        $steps += [pscustomobject]@{ Project = 'Felix\JpnResource\Felix Japanese.vcxproj'; Configuration = $resourceConfig; Platform = 'Win32' }
        $steps += [pscustomobject]@{ Project = 'Felix\Felix.vcxproj'; Configuration = $felixConfig; Platform = 'Win32' }
    }
    if ($Target -in 'Addins', 'All') {
        foreach ($p in 'WordAssist\WordAssist\WordAssist.vcxproj', 'ExcelAssist\ExcelAssist\ExcelAssist.vcxproj', 'PowerPointAssist\PowerPointAssist\PowerPointAssist.vcxproj') {
            $steps += [pscustomobject]@{ Project = $p; Configuration = $Configuration; Platform = $Platform }
        }
    }
    $steps
}

# MSBuild.exe from vswhere, which isn't on PATH, by its full path; or, without
# it, from the Visual Studio folders, newest version folder first.
function Find-FelixMSBuild {
    param([Parameter(Mandatory)][string]$VsWhere, [Parameter(Mandatory)][AllowEmptyCollection()][string[]]$SearchRoots,
        [scriptblock]$RunVsWhere = { param($exe) & $exe -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find 'MSBuild\**\Bin\MSBuild.exe' })
    if ([IO.File]::Exists($VsWhere)) {
        $found = @(& $RunVsWhere $VsWhere | Where-Object { $_ }) | Select-Object -First 1
        if ($found) { return $found }
    }
    foreach ($root in $SearchRoots) {
        if (-not [IO.Directory]::Exists($root)) { continue }
        $found = @(Get-ChildItem -LiteralPath $root -Directory | Sort-Object Name -Descending | ForEach-Object {
                Get-ChildItem -LiteralPath $_.FullName -Directory | ForEach-Object { Join-Path $_.FullName 'MSBuild\Current\Bin\MSBuild.exe' }
            } | Where-Object { [IO.File]::Exists($_) }) | Select-Object -First 1
        if ($found) { return $found }
    }
    throw 'MSBuild not found: install Visual Studio 2026 (or its Build Tools) with the C++ workload.'
}

# The distinct error lines of an MSBuild log (compiler, linker, MSBuild and the
# add-ins' Boost.Test post-build tests), in order, and the number of distinct warnings.
function Get-BuildErrorSummary([AllowEmptyCollection()][string[]]$Lines) {
    $errors = New-Object Collections.Generic.List[string]
    $warnings = New-Object 'Collections.Generic.HashSet[string]'
    foreach ($line in $Lines) {
        $t = $line.Trim()
        if ($t -match ':\s*(fatal\s+)?error(\s+[A-Z]+\d+)?\s*:') { if (-not $errors.Contains($t)) { $errors.Add($t) } }
        elseif ($t -match ':\s*warning\s+[A-Z]+\d+\s*:') { [void]$warnings.Add($t) }
    }
    [pscustomobject]@{ Errors = @($errors); WarningCount = $warnings.Count }
}

# Runs -Body while holding the named mutex, so only one build or test run uses
# MSBuild and the compiler's PDB server at a time. Acquired is false, and the
# body doesn't run, if the lock stays busy for -WaitSec.
function Invoke-WithBuildLock {
    param([Parameter(Mandatory)][string]$Name, [Parameter(Mandatory)][int]$WaitSec, [Parameter(Mandatory)][scriptblock]$Body)
    $mutex = New-Object Threading.Mutex($false, $Name)
    $sw = [Diagnostics.Stopwatch]::StartNew()
    try {
        # A holder that died without releasing it leaves it abandoned: it's ours now.
        try { $got = $mutex.WaitOne([TimeSpan]::FromSeconds($WaitSec)) } catch [Threading.AbandonedMutexException] { $got = $true }
        if (-not $got) { return [pscustomobject]@{ Acquired = $false; WaitedSec = [int]$sw.Elapsed.TotalSeconds; Result = $null } }
        $waited = [int]$sw.Elapsed.TotalSeconds
        try { $result = & $Body } finally { $mutex.ReleaseMutex() }
        [pscustomobject]@{ Acquired = $true; WaitedSec = $waited; Result = $result }
    } finally { $mutex.Dispose() }
}

# Runs MSBuild with its output and errors in -Log, and returns its exit code.
# Not PowerShell's own redirection: in Windows PowerShell 5.1 that writes
# UTF-16, and throws under 'Stop' when the program writes to stderr.
function Invoke-MSBuildToLog([string]$MSBuild, [string[]]$Arguments, [string]$Log) {
    foreach ($a in $Arguments) { if ($a -match '"' -or $a -match '\\$') { throw "Can't pass '$a' safely to MSBuild." } }
    $info = New-Object Diagnostics.ProcessStartInfo $MSBuild
    $info.Arguments = ($Arguments | ForEach-Object { '"' + $_ + '"' }) -join ' '
    $info.UseShellExecute = $false
    $info.CreateNoWindow = $true
    $info.RedirectStandardOutput = $true
    $info.RedirectStandardError = $true
    $p = [Diagnostics.Process]::Start($info)
    try {
        $err = $p.StandardError.ReadToEndAsync()
        $out = $p.StandardOutput.ReadToEnd()
        $p.WaitForExit()
        [IO.File]::WriteAllText($Log, $out + $err.Result)
        $p.ExitCode
    } finally { $p.Dispose() }
}

# Runs MSBuild once per step, each with its own log file in -LogDir, and stops
# at the first failure. -Runner is called as (msbuild, arguments, log file) and
# returns the exit code.
function Invoke-FelixBuild {
    param([Parameter(Mandatory)][string]$MSBuild, [Parameter(Mandatory)][string]$Repo, [Parameter(Mandatory)][object[]]$Steps,
        [Parameter(Mandatory)][string]$LogDir, [switch]$NoPostBuild,
        [scriptblock]$Runner = { param($msbuild, $arguments, $log) Invoke-MSBuildToLog $msbuild $arguments $log })
    $n = 0
    foreach ($s in $Steps) {
        $n++
        $log = Join-Path $LogDir ('{0:00}-{1}-{2}-{3}.log' -f $n, [IO.Path]::GetFileNameWithoutExtension($s.Project).Replace(' ', '_'), $s.Configuration, $s.Platform)
        $arguments = @((Join-Path $Repo $s.Project), "/p:Configuration=$($s.Configuration)", "/p:Platform=$($s.Platform)", '/m', '/nr:false', '/nologo', '/v:minimal')
        # The add-ins register themselves and run their tests after building.
        if ($NoPostBuild -and $s.Project -like '*Assist*') { $arguments += '/p:PostBuildEventUseInBuild=false' }
        $sw = [Diagnostics.Stopwatch]::StartNew()
        $code = & $Runner $MSBuild $arguments $log
        $lines = if ([IO.File]::Exists($log)) { [IO.File]::ReadAllLines($log) } else { @() }
        $summary = Get-BuildErrorSummary $lines
        [pscustomobject]@{
            Project = $s.Project; Configuration = $s.Configuration; Platform = $s.Platform; ExitCode = [int]$code
            Seconds = [int]$sw.Elapsed.TotalSeconds; Log = $log; Errors = $summary.Errors; WarningCount = $summary.WarningCount
        }
        if ($code -ne 0) { break }
    }
}
