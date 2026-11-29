# Log

Plan: [index.md](index.md). Accumulates across steps: baseline test totals, the language-DLL build and copy commands, environment notes, step outcomes, review and QA records.

## Baseline test results
302 suites, 2364 assertions, 0 failures (3.0.2-managers-ui, before changes). After step 01: 2377 assertions, 0 failures.

## Language DLL build and copy
`MSBuild "Felix\EngResource\Felix English.vcxproj" /p:Configuration=Unicode_Debug /p:Platform=Win32`, same for `Felix\JpnResource\Felix Japanese.vcxproj`; outputs `Felix\Unicode_Debug\lang\EngResource.dll` and `JpnResource.dll`; copy: `Copy-Item Felix\Unicode_Debug\lang\*.dll Felix\Testing\lang\ -Force`.

## Environment notes
- Python is not installed, so `runlog` is unavailable; commands are run directly and their exit codes recorded.

## Step outcomes
- 01: engineer sonnet, reviewer sonnet, clean, 1 round (906e946)
- 02: engineer sonnet, reviewer sonnet, clean, 1 round (680ecb4)
- 03: engineer sonnet, reviewer opus, clean, 1 round (02b9143)
- Overall review: opus, clean (78c59c7)

## Step 01 notes
- Baseline (3.0.2-managers-ui, before changes): 302 suites, 2364 assertions, 0 failures. After step 01: 2377 assertions, 0 failures.
- Language DLLs: `MSBuild "Felix\EngResource\Felix English.vcxproj" /p:Configuration=Unicode_Debug /p:Platform=Win32`, same for `Felix\JpnResource\Felix Japanese.vcxproj`; outputs `Felix\Unicode_Debug\lang\EngResource.dll` and `JpnResource.dll`; `Copy-Item Felix\Unicode_Debug\lang\*.dll Felix\Testing\lang\ -Force`.
- A fresh worktree needs `Dependencies.local.props` and `third_party\wtl` copied from the main checkout. Overlapping test runs lock `Felix\Testing\Felix.exe` (LNK1168).

## Step 03 notes and final regression
- Add-in baseline before the edit (Debug|x64): Test_PPT 111 test cases, Test_WordAssist 177; after the edit the same, both builds exit 0 (registration warnings without admin, expected).
- Final regression (Felix Testing|Win32, language DLLs rebuilt and copied, `tools\run-test-suites.ps1`): 302 suites, 2384 assertions, 0 failures/crashes/timeouts. Baseline 2364; +13 in step 01 (2377), +7 in step 02 (2384). No suite differs in pass/fail.
- `git diff --stat release/3.0.2...HEAD` touches only files named by steps 01-03 and plan docs.

## Follow-ups (out of scope)
- 3.0.3 candidate: the Japanese `IDS_ADDED_TRANSLATION` says メモリ in the glossary add path.
