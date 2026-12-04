# Step 04: final unit-test run and app-check scripts

Index: [index.md](index.md). Design: release plan section "C. Scripting (COM)" and release step 5 (Debug checks).

## Objective

Run every unit suite on the head commit, record the counts in the feature doc, and write (don't run) the COM scripts for the supervised desktop session.

## Context

- K1: `Records` returns a new collection per read. K2: `ActiveMemory`/`ActiveGlossary` return a new object connected to the first loaded memory/glossary, or the old blank object when none is loaded.
- The app checks run later in a supervised session: Felix isn't started by workers. The #114 script must be repeated in Debug and Release Felix.

## Scope

- Full run: build `Testing|Win32` (rebuild), `tools\run-test-suites.ps1 -OutDir qa-runs\3.0.3-com\final-full`, through the build lock.
- Scripts in `qa-runs\3.0.3-com\` (main checkout): the issue's #114 loop for a glossary and for a memory; a #76 check (counts, `IsMemory`, earlier reference, write-through, nothing loaded); the `Memories` re-read from step 03. PowerShell 5.1, `New-Object -ComObject Felix.App2`, logging each step to a file.
- Feature doc: test counts and the exact app-check steps.

## Completion

- [ ] Full run counts (suites, ran, failed, skipped) in the feature doc.
- [ ] Scripts written, not run.
- [ ] Committed; index status updated.

## Execution record

- Full rebuild of 5b18d00 (`Testing|Win32`, 399 s, exit 0) and `run-test-suites.ps1`: 386 suites, 2971 cases ran, 0 failed, 0 crashes or timeouts, 0 bare passes; `test_memory_remote` and `test_record_remote` skipped as on main; 2 expected failures (`TestApp2MemoriesReread`). Log: `qa-runs\3.0.3-com\final-full`.
- Scripts written, not run: `check-114-records-reread.ps1`, `check-76-active-memory.ps1`, `check-memories-reread.ps1` (optional). Steps in the feature doc.
