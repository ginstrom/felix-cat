<#
.SYNOPSIS
  Build Felix and/or the Office add-ins in one checkout or worktree, one build
  on the machine at a time, and print only what went wrong.
.DESCRIPTION
  Holds the machine-wide lock Global\FelixBuildLock for the whole build, so
  parallel agents or worktrees don't fight over MSBuild and the compiler's PDB
  server. Finds MSBuild without vswhere on PATH. Writes each project's full
  MSBuild output to its own log in -LogDir and prints one line per project,
  plus the distinct error lines of a failed one.

  -Target Felix builds the two resource DLLs and Felix (always Win32).
  -Target Addins builds Word, Excel and PowerPoint for -Platform (Office's
  bitness); their Debug build runs their unit tests after building, and they
  try to register themselves. -NoPostBuild skips that step (no tests, no
  registration). -Configuration Testing builds Felix's unit-test exe; run it
  with tools\run-test-suites.ps1.

  Exit codes: 0 built, 1 a project failed, 124 the lock stayed busy.
.EXAMPLE
  powershell -NoProfile -ExecutionPolicy Bypass -File tools\build-felix.ps1 -Configuration Debug -Target All -Platform x64
.EXAMPLE
  powershell -NoProfile -ExecutionPolicy Bypass -File C:\felix-cat\.claude\worktrees\<name>\tools\build-felix.ps1 -Configuration Testing
#>
param(
    [ValidateSet('Debug', 'Release', 'Testing')][string]$Configuration = 'Debug',
    [ValidateSet('Felix', 'Addins', 'All')][string]$Target = 'Felix',
    [ValidateSet('x64', 'Win32')][string]$Platform = 'x64',
    [string]$LogDir,
    [ValidateRange(0, 86400)][int]$LockWaitSec = 7200,
    [switch]$NoPostBuild
)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\lib\BuildFelix.ps1"
$repo = Split-Path -Parent $PSScriptRoot
if (-not $LogDir) { $LogDir = Join-Path $env:TEMP ('felix-build\' + (Get-Date -Format 'yyyyMMdd-HHmmss') + "-$Configuration-$Target") }
[void][IO.Directory]::CreateDirectory($LogDir)

$steps = @(Get-FelixBuildSteps -Configuration $Configuration -Target $Target -Platform $Platform)
$msbuild = Find-FelixMSBuild -VsWhere "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" `
    -SearchRoots @("$env:ProgramFiles\Microsoft Visual Studio", "${env:ProgramFiles(x86)}\Microsoft Visual Studio")
"repo:    $repo"
"msbuild: $msbuild"
"logs:    $LogDir"
$env:MSBUILDDISABLENODEREUSE = '1'
$lock = Invoke-WithBuildLock -Name 'Global\FelixBuildLock' -WaitSec $LockWaitSec -Body {
    @(Invoke-FelixBuild -MSBuild $msbuild -Repo $repo -Steps $steps -LogDir $LogDir -NoPostBuild:$NoPostBuild)
}
if (-not $lock.Acquired) { "BUSY: another build held Global\FelixBuildLock for $($lock.WaitedSec)s."; exit 124 }
"lock:    waited $($lock.WaitedSec)s"
$failed = $false
foreach ($r in $lock.Result) {
    $mark = if ($r.ExitCode -eq 0) { 'ok  ' } else { 'FAIL'; $failed = $true }
    "[$mark] $($r.Project) $($r.Configuration)|$($r.Platform)  $($r.Seconds)s  warnings: $($r.WarningCount)"
    if ($r.ExitCode -ne 0) {
        "       exit $($r.ExitCode); log: $($r.Log)"
        $shown = @($r.Errors | Select-Object -First 25)
        foreach ($e in $shown) { "       $e" }
        if ($r.Errors.Count -gt $shown.Count) { "       ... $($r.Errors.Count - $shown.Count) more in the log" }
        if (-not $r.Errors.Count) { '       no error lines found: read the end of the log' }
    }
}
if ($failed) { exit 1 }
if ($lock.Result.Count -ne $steps.Count) { 'FAIL: not every project ran'; exit 1 }
exit 0
