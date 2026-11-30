<#
.SYNOPSIS
  Run the tests of the felix-user-testing scripts (Pester 3.4, included with Windows PowerShell 5.1).
.DESCRIPTION
  The tests use only new folders under the system temp folder, and a fake in
  place of the registry, processes and Office. They never load LiveSystem.ps1
  or run a script that uses it. Run this in a new process. It exits 1 if a
  test fails, none run, or the real layer's class is loaded by the end.
  -TestFolder is for this runner's own tests.
.EXAMPLE
  powershell -NoProfile -ExecutionPolicy Bypass -File .claude/skills/felix-user-testing/tests/Invoke-SkillTests.ps1
#>
param([string]$Name = '*', [string]$TestFolder = $PSScriptRoot)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\FakeSystem.ps1"
Import-Module Pester -RequiredVersion 3.4.0

# In this process only, point the live folder's variable at a folder that
# doesn't exist. Also block some live commands when called by their plain names
# (see Install-LiveGuards for what that doesn't block).
$env:LOCALAPPDATA = Join-Path ([IO.Path]::GetTempPath()) ('skilltests-no-profile-' + [guid]::NewGuid().ToString('N'))
Install-LiveGuards

$r = Invoke-Pester -Script $TestFolder -TestName $Name -PassThru
"TOTAL $($r.TotalCount)  PASSED $($r.PassedCount)  FAILED $($r.FailedCount)  SKIPPED $($r.SkippedCount)"
if (Test-LiveLayerLoaded) { 'FAILED: LiveQASystem was loaded in this process.'; exit 1 }
if ($r.FailedCount -or -not $r.PassedCount) { exit 1 }
exit 0
