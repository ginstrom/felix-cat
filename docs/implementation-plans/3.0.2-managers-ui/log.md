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

## Step 01 notes
- Baseline (3.0.2-managers-ui, before changes): 302 suites, 2364 assertions, 0 failures. After step 01: 2377 assertions, 0 failures.
- Language DLLs: `MSBuild "Felix\EngResource\Felix English.vcxproj" /p:Configuration=Unicode_Debug /p:Platform=Win32`, same for `Felix\JpnResource\Felix Japanese.vcxproj`; outputs `Felix\Unicode_Debug\lang\EngResource.dll` and `JpnResource.dll`; `Copy-Item Felix\Unicode_Debug\lang\*.dll Felix\Testing\lang\ -Force`.
- A fresh worktree needs `Dependencies.local.props` and `third_party\wtl` copied from the main checkout. Overlapping test runs lock `Felix\Testing\Felix.exe` (LNK1168).
