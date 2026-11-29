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
Step 03, `Testing|Win32` (Debug CRT, `_DEBUG`), generated `.ftm` with N short records merged into a 1-record target, 3 reps each, from a temporary Boost test that was not committed. "Old" is today's merge path (`memory_local::load` straight into A); "new" is `merge_file_into` (load into a temporary memory, then `add_record` into A).

| N | old load into A | load into a fresh memory | add loop into A | merge_file_into total |
|---|---|---|---|---|
| 1,000 | 420–760 ms | 530–630 ms | 340–460 ms | 730–1,270 ms |
| 10,000 | 4.4–7.4 s | 5.2–6.7 s | 3.5–4.1 s | 7.6–11.8 s (one 20 s outlier under machine load) |

- The merge costs about 1.6–1.8x the old in-place load. The extra time is the add loop: each `add_record` outside a load calls `memory_local::make_dirty` → `memory_header::modified_by_current_user` → `get_current_user`, which reads all of `properties_general` from the registry, once per record (about 0.35 ms per record here).
- Not optimized in step 03 (kept the data-loss fix small). Candidate fix for #28: mark the target dirty once per batch (or cache the user name) instead of a registry read per record. That also speeds up any other bulk `add_record` outside `load`.

## Manual QA cases to re-run at release
Filled in by step 05.
03: engineer opus, reviewer opus, clean, 1 round (8637350); per-record registry read in add_record deferred to G (#28)
04: engineer sonnet, reviewer sonnet, clean, 1 round (fb62350)
