# Log

Plan: [index.md](index.md). This log collects what builds up across steps: the baseline test totals, environment notes, step outcomes, timings, and review and QA records.

## Baseline
Recorded by step 01 before any change: the commit, the `run-test-suites.ps1` totals (suites, test cases, failures), and any suite that already fails.

- Commit f87bf3d (branch fix/3.0.2-import-save, no source changes), `Testing|Win32` Felix.exe built with the Unicode_Debug language DLLs copied to `Felix\Testing\lang\`.
- `tools\run-test-suites.ps1`: 302 suites, 2364 assertions ran, 0 bare passes, 0 suites with failures, crashes or timeouts. Exit 0. No suite failed at baseline.
- After step 01: 302 suites, 2372 assertions (+8 new `TestCImportMultitermFile` cases), 0 failures.

## Environment notes
- `third_party/wtl/` is git-ignored too: copy it from the main checkout (`cp -r third_party/wtl <worktree>/third_party/`) along with `Dependencies.local.props`, or the build stops at `atlapp.h` / `atlres.h`.
- PowerShell/MSBuild commands must start with `Set-Location <worktree>`; the tool's shell can start in another worktree.
- Cold build of Felix Testing|Win32 takes about 6 minutes; the full test run about 5 minutes.
- Copy `Dependencies.local.props` from the main checkout root into the worktree before the first build.
- Python isn't installed (only the WindowsApps stub), so `runlog` is likely unavailable. Run commands directly and record the exit codes.

## Step outcomes
- 01: engineer sonnet, reviewer sonnet, clean, 1 round (fa46135)
- 02: engineer sonnet, reviewer sonnet, clean, 1 round (6606ee3)

## Timings (#19 merge, for workstream G)

## Manual QA cases to re-run at release
Filled in by step 05.
