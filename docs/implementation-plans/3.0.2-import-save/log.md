# Log

Plan: [index.md](index.md). This log collects what builds up across steps: the baseline test totals, environment notes, step outcomes, timings, and review and QA records.

## Baseline
Recorded by step 01 before any change: the commit, the `run-test-suites.ps1` totals (suites, test cases, failures), and any suite that already fails.

- Commit f87bf3d (branch fix/3.0.2-import-save, no source changes), `Testing|Win32` Felix.exe built with the Unicode_Debug language DLLs copied to `Felix\Testing\lang\`.
- `tools\run-test-suites.ps1`: 302 suites, 2364 assertions ran, 0 bare passes, 0 suites with failures, crashes or timeouts. Exit 0. No suite failed at baseline.
- After step 01: 302 suites, 2372 assertions (+8 new `TestCImportMultitermFile` cases), 0 failures.
- After step 04 (fb62350, from `summary.csv`): 306 suites, 2404 ran, 0 failures.
- **Final regression, step 05 (cd3542c):** language DLLs `Unicode_Debug|Win32` built, copied to `Felix\Testing\lang\`; `Testing|Win32` `/t:Rebuild`; full `run-test-suites.ps1`: 309 suites, 2417 ran (with assertions), 0 bare passes, 0 failures, crashes or timeouts (+7 suites and +53 vs the baseline). `Felix.vcxproj` `Unicode_Debug|Win32`: exit 0 (only existing C4840/C4458/C4838 warnings). `git diff 8b33385 -- Felix/FelixJPN.rc`: only the 504 and 505 lines, cp932 decodes.
- After the origin/main merge (6ea3268) and follow-ups 1 and 2 (open-dialog start folder, ManagerWindow remove-save): full `run-test-suites.ps1` with Testing `/t:Rebuild` after the merge and refreshed language DLLs: 310 suites, 2445 ran, 0 failures, crashes or timeouts.
- After follow-up 3 (6809374) and the merge of origin/fix/3.0.2-no-beeps (0feff50, which also brings in current origin/main; unit-test runs no longer beep): language DLLs `Unicode_Debug|Win32` rebuilt and copied, `Testing|Win32` `/t:Rebuild`, full `run-test-suites.ps1`: 312 suites, 2459 ran, 0 bare passes, 0 failures, crashes or timeouts. `Felix.vcxproj` `Unicode_Release|Win32` builds (exit 0).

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
- GLS-007: Multiterm 5.5 import, Notes stay on their record (#27, step 01).
- GLS-010: tab-delimited import reports lines skipped for having no tab (#36, step 02).
- MEM-004 and GLS-002: Open with Merge merges into the open memory/glossary, which keeps its name, path and header; B's file unchanged (#19, step 03).
- MEM-019: a failed Save As (locked target file) keeps the name, path and creator (#31, step 04).
- MEM-003 / F-MEM-004: Save All with three new memories, one saved as `renamed.ftm`: every Save dialog has an empty name and opens in the last memory folder (glossary: last glossary folder); no `common/Path.h:463` assertion (#32, #43, step 05).
- Tools > Save Preferences to a new file: no `common/Path.h:463` assertion (#43, step 05).
- Close with unsaved changes, answer Yes, save onto a locked file: the close is cancelled and the memory keeps its name (step 05 added scope).
03: engineer opus, reviewer opus, clean, 1 round (8637350); per-record registry read in add_record deferred to G (#28)
04: engineer sonnet, reviewer sonnet, clean, 1 round (fb62350)
05: engineer opus, reviewer opus, clean; follow-ups 1–3 (d3f33dc, 9db473e, 6809374), follow-up 3 review pending

## Notes for 3.0.3
- Overall D review, finding 2 (not fixed in 3.0.2): the manager window saves glossaries with memory rules. `CManagerWindow::remove_all` (~929) calls `m_listener->check_save_memory(mem)` for each unsaved item. When the listener is the memory window, a glossary goes through the memory window's `check_save_memory` / `LetUserSaveMemory` / `do_save`, so it gets the memory Save dialog, the `.ftm` extension and the memory history folder. `CManagerWindow::getMemName` (~834, used by `nav_remove`) always shows the memory Save dialog (memory title, memory filter, `ftm`, `m_memory_location`), even for a glossary. Fix in 3.0.3: route glossaries to the glossary window's save (or pass the type to `getMemName`), with tests for both Remove and Remove all.
