# Log

Plan: [index.md](index.md). Accumulates across steps: baseline test totals, the language-DLL build and copy commands, environment notes, step outcomes, review and QA records.

## Baseline test results
To be measured by step 01 before any change: the `Testing|Win32` build, then `tools\run-test-suites.ps1` (per-suite pass/fail from `Felix\Testing\test-results\summary.csv`). Record the failing suites, if any, so later steps compare against them.

## Language DLL build and copy
To be recorded by step 01: the exact MSBuild commands for `Felix/EngResource/Felix English.vcxproj` and `Felix/JpnResource/Felix Japanese.vcxproj` (`Unicode_Debug|Win32`), the output DLL names and paths, and the copy commands into `Felix\Testing\lang\`.

## Environment notes
- Python is not installed, so `runlog` is unavailable; commands are run directly and their exit codes recorded.

## Step outcomes

## Step 01 notes
- Baseline (3.0.2-managers-ui, before changes): 302 suites, 2364 assertions, 0 failures. After step 01: 2377 assertions, 0 failures.
- Language DLLs: `MSBuild "Felix\EngResource\Felix English.vcxproj" /p:Configuration=Unicode_Debug /p:Platform=Win32`, same for `Felix\JpnResource\Felix Japanese.vcxproj`; outputs `Felix\Unicode_Debug\lang\EngResource.dll` and `JpnResource.dll`; `Copy-Item Felix\Unicode_Debug\lang\*.dll Felix\Testing\lang\ -Force`.
- A fresh worktree needs `Dependencies.local.props` and `third_party\wtl` copied from the main checkout. Overlapping test runs lock `Felix\Testing\Felix.exe` (LNK1168).
