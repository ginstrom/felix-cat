<#
.SYNOPSIS
  Run the tests of the felix-user-testing scripts (Pester 3.4, included with Windows PowerShell 5.1).
.DESCRIPTION
  The tests use only new folders under the system temp folder, and a fake in
  place of the registry, processes and Office. They never load LiveSystem.ps1
  or run a script that uses it. Run this in a new process. It exits 1 if a
  test fails or none run.
.EXAMPLE
  powershell -NoProfile -ExecutionPolicy Bypass -File .claude/skills/felix-user-testing/tests/Invoke-SkillTests.ps1
#>
param([string]$Name = '*')
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\FakeSystem.ps1"
Import-Module Pester -RequiredVersion 3.4.0

# In this process only, point the live folder's variable at a folder that
# doesn't exist, and block the commands that could reach live state.
$env:LOCALAPPDATA = Join-Path ([IO.Path]::GetTempPath()) ('skilltests-no-profile-' + [guid]::NewGuid().ToString('N'))
Install-LiveGuards

$r = Invoke-Pester -Script $PSScriptRoot -TestName $Name -PassThru
"TOTAL $($r.TotalCount)  PASSED $($r.PassedCount)  FAILED $($r.FailedCount)  SKIPPED $($r.SkippedCount)"
if ($r.FailedCount -or -not $r.PassedCount) { exit 1 }
exit 0
