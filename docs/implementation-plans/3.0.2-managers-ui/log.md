# Log

Plan: [index.md](index.md). Accumulates across steps: baseline test totals, the language-DLL build and copy commands, environment notes, step outcomes, review and QA records.

## Baseline test results
To be measured by step 01 before any change: the `Testing|Win32` build, then `tools\run-test-suites.ps1` (per-suite pass/fail from `Felix\Testing\test-results\summary.csv`). Record the failing suites, if any, so later steps compare against them.

## Language DLL build and copy
To be recorded by step 01: the exact MSBuild commands for `Felix/EngResource/Felix English.vcxproj` and `Felix/JpnResource/Felix Japanese.vcxproj` (`Unicode_Debug|Win32`), the output DLL names and paths, and the copy commands into `Felix\Testing\lang\`.

## Environment notes
- Python is not installed, so `runlog` is unavailable; commands are run directly and their exit codes recorded.

## Step outcomes
