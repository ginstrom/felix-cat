# 05 - #32: the Save dialog pre-fills the memory's own name (and no Path.h:463 assertion)

Index: [index.md](index.md). Design: [release plan, section D, #32](../../release-3.0.2-plan.md). Issues: ginstrom/felix-cat#32 (P3), and the `common/Path.h:463` row of #43. Depends on: 04 (C4). Size: S. Tier: sonnet, moderate. This step also runs the final regression for the plan.

## Objective
In File > Save All, and in Ctrl+S on a never-saved memory, the Save dialog for each never-saved memory has an empty file name. It never shows another memory's name. It opens in the last folder used for that window type. Saving a never-saved memory, and Tools > Save Preferences to a new file, no longer raise the Debug assertion at `common/Path.h` line 463 (`CPath::RemoveFileSpec`).

## Requirements (local copy)
- Issue repro: create three new memories with one record each and save one of them as `renamed.ftm`. File > Save All. Each Save dialog has `renamed.ftm` pre-filled in Documents, so pressing Enter would overwrite it or write a misleadingly named file. Expected: an empty or neutral name for a never-saved memory.
- Release plan: in Save All, give a never-saved memory an empty or `New N` default name, not the last-used file name. While here, fix the `CPath::RemoveFileSpec` assertion (`common/Path.h:463`, from #43) by passing a full path.
- #43 row: the assertion fires when saving a never-saved memory (Ctrl+S, Save All) and on Tools > Save Preferences to a new file: "The caller passes a path with no directory part".
- D3 (planner assumption): the default name is **empty**, not `New N`.
- Open question 4 (planner assumption): fix the swapped start folders too.
- **Boundary with workstream E (#41):** E owns the Memory/Glossary Manager label (distinct `New N` names) and the "no format prompt on Save All for a new glossary" item (`GlossaryWindowFrame::do_save`). D owns only the Save dialog's default name and folder. Don't change `memory_local::get_location()`'s `IDS_NEW` text, `do_save`'s format prompt or `ManagerWindow.cpp`. If E later shows `New N` labels, nothing here depends on them, because D tests `is_new()`, not the name.

## Contracts produced (identical to the index: C6, C7)
- **C6:** `CString CCommonWindowFunctionality::get_save_destination(mem_engine::memory_pointer mem);` replaces the no-argument version. The Save dialog pre-fills the file name of **`mem`** (its full path when `!mem->is_new()`, otherwise empty, per D3), never the first memory's. The start folder comes from the history location of the **window's own type** (memory window: `m_history_props.m_memory_location`; glossary window: `m_glossary_location`; today these are swapped). The callers `save_memory`, `LetUserSaveMemory` and `check_location` pass the memory they are saving. A testable pure helper, `static CString CCommonWindowFunctionality::default_save_file_name(mem_engine::memory_pointer mem)`, returns the name to pre-fill.
- **C7:** `file_save_dialog::set_last_save(const wstring last_save)` (`Felix/file_dialog.h`) never calls `CPath::RemoveFileSpec` on a path with no directory part. For empty input, `m_last_save` is empty. For an existing directory, `m_last_save` is that directory. For a path with a directory part, `m_last_save` is its folder. For a bare file name such as `New`, `m_last_save` is empty. A new accessor `wstring get_last_save() const` is for tests. `save_file()` drops its redundant first `set_last_save(filename)` call. This removes the `common/Path.h:463` assertion on Ctrl+S / Save All of a never-saved memory and on Tools > Save Preferences. `common/Path.h` itself doesn't change.

## Contract consumed (from step 04, identical to the index: C4)
`bool CCommonWindowFunctionality::save_memory(mem_engine::memory_pointer mem);` changes its return type from `void` to `bool`: true only when the file was written. On false (Save dialog cancelled, or the write threw `CException`, which is still reported to the user as today), `mem`'s location is exactly what it was before the call: empty for a never-saved memory, so `is_new()` is true again. The extension-adding logic and the MRU update on success are unchanged. Existing callers that ignore the result still compile.

## Existing code (inspected at 8b33385)
- `Felix/CommonWindowFunctionality.cpp` `get_save_destination()` (~541): `filename = get_first_memory()->get_fullpath()` if that file exists. This is the #32 bug: the first memory is `renamed.ftm`. The glossary window then calls `save_glossary_file(history->m_memory_location, filename)` and the memory window `save_memory_file(history->m_glossary_location, filename)`, with the two history locations swapped. `MemoryManagerDlg.cpp` ~1053 uses them the right way round. Callers: `save_memory` (~492, `is_new()` branch), `LetUserSaveMemory` (~161), `check_location` (~190, which uses the first memory on purpose and should pass it). Declared in `CommonWindowFunctionality.h` ~251.
- Save All: `save_all_memories()` (~811) calls `do_save(mem)` for each memory, which calls `save_memory(mem)` and then `get_save_destination()`.
- `Felix/file_dialog.h`: `file_save_dialog::set_last_save` (~146) does `CPath(last_save).RemoveFileSpec()` unconditionally. For `""` or a bare name, `PathRemoveFileSpec` returns FALSE, which triggers `ATLASSERT(res)` at `common/Path.h:463`. `save_file(last_save, filename, …)` (~232) calls `set_last_save(filename)` and then `set_last_save(last_save)`; the first call is dead and asserts when `filename` is empty. `set_filename` already handles empty input. The dialog COM object is only created in `show()`, so `file_save_dialog` can be constructed and `set_last_save` called in unit tests. Other `set_last_save` callers: `MemoryWindowFrame.cpp` ~777, ~4405 (Save Preferences, `m_preferences_location` is often empty), ~4970; `GlossaryWindowFrame.cpp` ~812, ~2125; `ManagerWindow.cpp` ~840. All benefit from C7 without being edited.
- `memory_model::add_memory` pushes to the front, so `get_first_memory()` is the newest memory.
- Testing defines `_DEBUG`, so today a test calling `set_last_save(L"")` hits the assertion and blocks until the runner's timeout. Run that red test alone with `-Only <Suite> -TimeoutSec 30` and record it.

## Scope and implementation guidance
Tests first:
1. `default_save_file_name`: a never-saved memory gives empty. A memory with location `<temp>\renamed.ftm` (file present) gives that path. With a model of [new, renamed.ftm, new], each new memory gives empty (this is the #32 scenario).
2. `file_save_dialog::set_last_save` / `get_last_save`: `L""` gives empty; `L"New"` gives empty; `<temp>\sub\file.ftm` gives `<temp>\sub`; an existing directory `<temp>` gives `<temp>`. None of them asserts.
3. Start folder per window type: give the memory and glossary history locations different folders and check that each window type picks its own. This needs a small testable seam. For example, have `get_save_destination` build its arguments through a helper that returns `{last_save, filename}`, or test through whatever split you choose. Record the seam you chose.
4. Existing tests still pass.

Then implement C6 and C7 and update the three callers. The `save_memory` signature from step 04 is unchanged.

Exclusions: don't change `common/Path.h` (shared with the add-ins), the Save Preferences flow (C7 fixes it), the manager windows, or `do_save`.

## Final regression (plan completion)
After the step's own checks:
- Build both language DLLs (`Unicode_Debug|Win32`), copy them to `Felix\Testing\lang\`, build `Felix\Felix.vcxproj` `Testing|Win32` with `/t:Rebuild`, and run the full `tools\run-test-suites.ps1`. Record suites, cases and failures against the baseline in log.md.
- Build `Felix\Felix.vcxproj` `Unicode_Debug|Win32` (and `Unicode_Release|Win32` if it built at baseline).
- Check `git diff 8b33385 --stat -- Felix/FelixJPN.rc` shows only the 504/505 lines, and that it decodes as cp932.
- List the manual QA cases to re-run in log.md: GLS-007 (#27), GLS-010 (#36), MEM-004 and GLS-002 (#19), MEM-019 (#31), MEM-003 (#32 and the #43 `Path.h:463` row), and Save Preferences to a new file (#43).

## Shared constraints (copied from the index)
- Test first. Tests are Boost.Test in `Felix\Testing\Felix.exe` (`Testing|Win32` defines `_DEBUG`, so `ATLASSERT` is live).
- `Dependencies.local.props` must be in the worktree root.
- Build from PowerShell: `$ms = "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe"`. `& $ms "Felix\EngResource\Felix English.vcxproj" /p:Configuration=Unicode_Debug /p:Platform=Win32 /m /v:minimal /nologo`, the same for `"Felix\JpnResource\Felix Japanese.vcxproj"`, then `& $ms Felix\Felix.vcxproj /p:Configuration=Testing /p:Platform=Win32 /t:Rebuild /m /v:minimal /nologo` (rebuild: `file_dialog.h` and `CommonWindowFunctionality.h` change), then `New-Item -ItemType Directory -Force Felix\Testing\lang | Out-Null; Copy-Item Felix\Unicode_Debug\lang\*Resource.dll Felix\Testing\lang\ -Force`.
- Tests: `powershell -ExecutionPolicy Bypass -File tools\run-test-suites.ps1 [-Only …] [-TimeoutSec 30]`.
- No new strings in this step. New string IDs, if ever needed, use 504–519 only (504 and 505 are taken).
- Source files are UTF-8 with BOM. `runlog` is likely unavailable; record commands and exit codes here.
- Don't push or comment on GitHub. Commit message ends with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` unless your brief says otherwise.

## Verification
- Tests 1–3 fail first (1: other memory's name; 2: assertion/timeout; 3: swapped folders), then pass.
- Final regression as above.
- Manual (QA, deferred): MEM-003 / F-MEM-004. Save All with three new memories, one saved as `renamed.ftm`: every dialog has an empty name, and there is no Debug assertion. Also Tools > Save Preferences to a new file: no assertion.

## Completion criteria
- [x] Tests written first, failing, then passing.
- [x] C6 and C7 implemented; all three `get_save_destination` callers pass their memory.
- [x] Final regression recorded in log.md (full suite, Unicode_Debug build, .rc check, QA case list).
- [x] Committed (`#32`, `#43 Path.h:463`). Index row 05 updated.

## Execution record
Engineer: sonnet-tier role, 2026-11-29. Code commit cd3542c (also carries the step 04 housekeeping: log.md outcome line, index row 04 = fb62350).

**Added scope (orchestrator decision from the step 04 review):** `CCommonWindowFunctionality::LetUserSaveMemory` set the location from the Save dialog, called `do_save` (which ignores `save_memory`'s bool) and returned `IDYES` even when the write failed, so a close-time "Save changes? Yes" closed as if saved (data loss). Both callers (`MemoryWindowFrame::check_save_memory`, `GlossaryWindowFrame::check_save_memory`) cancel the close on `IDCANCEL` and need no change.

What changed:
- **C6:** `get_save_destination(memory_pointer mem)` replaces the no-argument version; the three callers (`save_memory`, `LetUserSaveMemory`, `check_location`) pass their memory (`check_location` passes the first memory, as before). Seam chosen for test 3: `get_save_dialog_defaults(mem)` returns `save_dialog_defaults { wstring m_folder; CString m_file_name; }`, and `get_save_destination` only passes those to `save_memory_file` / `save_glossary_file`. `m_folder` is the window's own history location (memory: `m_memory_location`, glossary: `m_glossary_location`; the swap is fixed). `m_file_name` is `static default_save_file_name(mem)`: empty if `mem->is_new()`, otherwise `mem->get_fullpath()` (per C6; the old `FileExists` check is dropped).
- **C7:** `file_save_dialog::set_last_save` returns empty for `""` and for a path with no `\`, `/` or `:`; the path itself for an existing folder; otherwise `PathRemoveFileSpecW` on a copy, and empty if that removes nothing. It never calls `CPath::RemoveFileSpec`. New `get_last_save() const`. `save_file()` no longer calls `set_last_save(filename)`. `common/Path.h` is unchanged.
- **Added scope:** `LetUserSaveMemory` now asks for the location (new memory only) and calls the new public `save_memory_at(mem, location)`, returning `IDCANCEL` when it returns false. `save_memory_at` sets the location (if given), checks clashes, calls `do_save`, and on a clash cancel or a failed write puts the previous location back (empty for a never-saved memory, so `is_new()` is true again) and returns false. Because `do_save` is a `void` virtual (owned in part by workstream E), `save_memory` records a failed write or a cancelled dialog in a private `m_save_failed` flag, which `save_memory_at` resets before `do_save` and reads after. `LetUserSaveMemory` moved from protected to public so tests can call it. I did not use `save_memory_as_file`, because it bypasses `do_save`'s foreign-format handling and changes the creator.

Tests (all red first, then green):
| Suite | Cases | Red result (before the fix) |
|---|---|---|
| `TestFileSaveDialogLastSave` (`CommonWindowFunctionality_test.cpp`) | empty, bare `New`, `<temp>\sub\file.ftm`, existing `<temp>` | `empty_gives_empty` aborted on `common\Path.h(463) : Assertion failed: res`; `existing_folder_gives_that_folder` gave the parent `%TEMP%`. Bare `New` already passed. Run alone with `-TimeoutSec 30` (the assertion was reported, not blocked) |
| `TestMemoryFrameSaveDialogDefaults` (`MemoryWindowFrame_test.cpp`) | default name new / saved; [new1, new2, renamed.ftm] scenario; memory window folder | scenario: both new memories got `...\renamed.ftm`; folder: got the glossary folder. The two `default_save_file_name` cases passed against the stub (characterization) |
| `TestGlossaryFrameSaveDialogDefaults` (`GlossaryWindowFrame_test.cpp`) | glossary window folder and empty name | got the memory folder |
| `TestMemoryFrameSaveFailure` (+4 cases) | `LetUserSaveMemory` on a held file → `IDCANCEL`, location unchanged, still dirty; on a free path → `IDYES`, saved; `save_memory_at` new memory + held file → false, `is_new()` again; new memory + free path → saved there | held file: `IDYES` (6) instead of `IDCANCEL` (2); new memory + held file: returned true, not new again |

There is no glossary `LetUserSaveMemory` test: `GlossaryWindowFrame::check_for_clashes` dereferences `m_listener`, which the test frame doesn't have. The code path is shared (`CCommonWindowFunctionality`).

Commands and results (runlog not used: Python missing):
- Red: `MSBuild Felix\Felix.vcxproj /p:Configuration=Testing /p:Platform=Win32 /t:Rebuild` exit 0; `run-test-suites.ps1 -Only TestMemoryFrameSaveFailure,TestMemoryFrameSaveDialogDefaults,TestGlossaryFrameSaveDialogDefaults -TimeoutSec 60` exit 1 (failures as in the table); `-Only TestFileSaveDialogLastSave -TimeoutSec 30` exit 1 (Path.h:463 assertion).
- Green: incremental Testing build exit 0; `-Only TestFileSaveDialogLastSave,TestMemoryFrameSaveFailure,TestMemoryFrameSaveDialogDefaults,TestGlossaryFrameSaveDialogDefaults,TestGlossaryFrameSaveFailure,CCommonWindowFunctionalityTest,TestMemoryFrameOpenWithMerge` exit 0, 7 suites, 32 cases, 0 failures.
- Final regression: both language DLLs `Unicode_Debug|Win32` exit 0 (up to date; `EngResource.dll` contains string 505), copied to `Felix\Testing\lang\`; Testing `/t:Rebuild` exit 0; full `run-test-suites.ps1` exit 0: **309 suites, 2417 ran (with assertions), 0 bare passes, 0 failures/crashes/timeouts** (last run at fb62350 after step 04: 306 suites, 2404). `Felix\Felix.vcxproj` `Unicode_Debug|Win32` exit 0, `Felix\Unicode_Debug\Felix.exe` rebuilt; the only warnings in the changed files are existing C4840s on untouched lines (the first attempt hung because a `Select -First` in the pipeline stopped reading MSBuild's output; rerun with output to a file). `git diff 8b33385 --stat -- Felix/FelixJPN.rc`: 2 insertions (504, 505), both decode with `iconv -f cp932`, and the whole file decodes.
- Unicode_Release was not built (the baseline didn't record it).

Notes for later / out of scope:
- `file_open_dialog::set_last_save`: fixed in a follow-up commit (orchestrator decision), see "Follow-up 1" below.
- `do_save`'s foreign-format prompt: if the user picks Cancel there during a close-time save, `save_memory` isn't called, `m_save_failed` stays false and the close proceeds without saving (as before this step). A failed foreign export (`export_tmx` etc.) also isn't detected. Fixing that means changing `do_save`, which workstream E owns.
- Manual QA deferred to QA: MEM-003 / F-MEM-004 (Save All with three new memories, one saved as `renamed.ftm`: every dialog has an empty name, no assertion), Save Preferences to a new file (no assertion), and close with "Save changes? Yes" onto a locked file (close is cancelled, memory unchanged).

**Follow-up 1 (orchestrator decision): `file_open_dialog::set_last_save`.** It called `CPath::RemoveFileSpec` unconditionally too (the same Path.h:463 assertion on the Open dialog). Both dialogs now share the free helper `dialog_start_folder(const wstring&)` in `file_dialog.h` (the C7 rules), and `file_open_dialog` gets `get_last_save() const`. New suite `TestFileOpenDialogLastSave` (empty, bare `New`, file path, existing folder), red first, run alone with `-TimeoutSec 30`: `empty_gives_empty` aborted on `common\Path.h(463) : Assertion failed: res` and `existing_folder_gives_that_folder` gave the parent. Green: incremental Testing build exit 0; `-Only TestFileOpenDialogLastSave,TestFileSaveDialogLastSave` 8 ran, 0 failures; full `run-test-suites.ps1` exit 0, 310 suites, 2421 ran, 0 failures/crashes/timeouts.

**Merge of origin/main (orchestrator decision), 6ea3268.** Brings in C (#51), F docs, E (#61: ManagerWindow, view_state, strings 520-521, `GlossaryWindowFrame::do_save`) and G (perf tooling). The only conflict was `Felix/resource.h` (504-505 next to 520-521); I kept both. The .rc files merged cleanly with both pairs present, and `FelixJPN.rc` still decodes as cp932. My first resolution doubled the CRs in `resource.h`, so I amended the unpushed merge commit (first c8bc69b) to fix that; the merge now differs from main by just the two 504/505 lines. Post-merge: both language DLLs `Unicode_Debug|Win32` rebuilt (exit 0) and copied to `Felix\Testing\lang\`; Testing `/t:Rebuild` exit 0; full `run-test-suites.ps1` exit 0, 310 suites, 2443 ran, 0 failures/crashes/timeouts.

**Follow-up 2 (orchestrator decision): `CManagerWindow::nav_remove`, #31-shaped.** Remove > "Save changes?" Yes on a never-saved memory: `getMemName` set the location from the Save dialog, and if `save_memory()` threw, the memory kept that name. It now remembers the previous location (empty for a new memory) and restores it before rethrowing. The exception is still reported by `OnBeforeNavigate2`, and the memory stays on the list. Tests in `TestCManagerWindowNavTests`: `test_nav_remove_failed_save_keeps_new_memory` (held file; red: 1 of 6 checks failed, the `is_new()` check) and `test_nav_remove_save_to_free_path_removes`. Green: suite exit 0; full `run-test-suites.ps1` exit 0, 310 suites, 2445 ran, 0 failures/crashes/timeouts.

**Follow-up 3 (orchestrator decision, overall D review finding 1): foreign-format cancels during a close-time save.** A memory loaded from `.tmx`/`.txt`/`.xls`, or a glossary from `.txt`/`.xls`: on "Save changes? Yes", cancelling the "save in native format?" prompt, `CMultitermConversionDlg` or `CExportDialog` never called `save_memory`, so `LetUserSaveMemory` returned `IDYES` and the window closed unsaved. The same applied to `on_memory_close` and Manager Remove all, which go through `check_save_memory`.
- New protected `CCommonWindowFunctionality::mark_save_failed()`. `MemoryWindowFrame::handle_foreign_file_save` calls it on prompt Cancel and when `export_tmx` / `export_trados` return false (export dialog cancelled). `GlossaryWindowFrame::do_save` calls it on prompt Cancel, on Multiterm dialog Cancel, and when `export_multiterm_55` / `export_multiterm_6` return false. Both of those now return `bool` instead of `void`.
- `save_memory_at` restores the previous location if `do_save` throws (for example from an export), then rethrows.
- Seams for tests: `wants_to_save_in_native_format` is now virtual; new virtuals `MemoryWindowFrame::show_export_dialog`, `GlossaryWindowFrame::show_export_dialog` and `show_multiterm_conversion_dialog` wrap the `DoModal` calls.
- Tests: `TestMemoryFrameForeignSaveCancel` (tmx prompt cancel, tmx export cancel, txt export cancel, the No / Felix-format control, and a save that throws) and `TestGlossaryFrameForeignSaveCancel` (txt prompt cancel, Multiterm dialog cancel, export dialog cancel). Red before the fix: every cancel case returned `IDYES` (6), the throw case left the location set; the IDNO control passed.
- Also tidied the indentation of `nav_remove`'s `case IDYES:` block (ManagerWindow.cpp); no behavior change. Finding 2 is recorded as a 3.0.3 note in log.md.

**Merge of origin/fix/3.0.2-no-beeps (orchestrator decision), 0feff50.** It also brings in current origin/main. Conflicts were only in `resource.h`, `FelixENG.rc` and `FelixJPN.rc`; all of 504-505, 520-521 and 540-543 are kept. Compared with the no-beeps branch, each file only adds the 504/505 lines; there are no doubled CRs, and `FelixJPN.rc` decodes as cp932. No `MessageBeep` remains outside `third_party`. Regression: language DLLs `Unicode_Debug|Win32` exit 0 and copied to `Felix\Testing\lang\`; `Testing|Win32 /t:Rebuild` exit 0; full `run-test-suites.ps1` exit 0, 312 suites, 2459 ran, 0 bare passes, 0 failures, crashes or timeouts; `Unicode_Release|Win32` exit 0.
