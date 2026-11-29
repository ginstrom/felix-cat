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
- [ ] Tests written first, failing, then passing.
- [ ] C6 and C7 implemented; all three `get_save_destination` callers pass their memory.
- [ ] Final regression recorded in log.md (full suite, Unicode_Debug build, .rc check, QA case list).
- [ ] Committed (`#32`, `#43 Path.h:463`). Index row 05 updated.

## Execution record
