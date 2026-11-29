# 04 - #31: a failed save leaves the memory's name unchanged

Index: [index.md](index.md). Design: [release plan, section D, #31](../../release-3.0.2-plan.md). Issue: ginstrom/felix-cat#31 (P3). Depends on: none. Run it after 03, because both edit `CommonWindowFunctionality.h/.cpp`. Size: S. Tier: sonnet, moderate.

## Objective
When Save As (or the first Save of a never-saved memory) fails, for example because the target file is held by another process (Windows error 32), the memory keeps its previous name, path and creator. The window title doesn't change to a file that wasn't written.

## Requirements (local copy)
- Issue repro: create `held.ftm` and keep it open exclusively in another process. In Felix, File > Save As and choose `held.ftm`. The error dialog is clear, but the title reads `Memory [held]`. Expected: the memory keeps its previous name until a save succeeds.
- Release plan: rename the memory only after the write succeeds.
- Applies to the memory and glossary windows (both `save_memory_as`), and to the shared `save_memory` path used by Ctrl+S on a never-saved memory and by Save All.
- The error is still reported to the user as today (`IDS_SAVE_FAILED`).

## Contracts produced (identical to the index: C4, C5)
- **C4:** `bool CCommonWindowFunctionality::save_memory(mem_engine::memory_pointer mem);` changes its return type from `void` to `bool`: true only when the file was written. On false (Save dialog cancelled, or the write threw `CException`, which is still reported to the user as today), `mem`'s location is exactly what it was before the call: empty for a never-saved memory, so `is_new()` is true again. The extension-adding logic and the MRU update on success are unchanged. Existing callers that ignore the result still compile.
- **C5:** `bool CCommonWindowFunctionality::save_memory_as_file(mem_engine::memory_pointer mem, const CString &file_name);` (public) is the native-format tail of Save As (`.ftm`/`.xml` for memories, `.fgloss`/`.xml` for glossaries). It sets `mem`'s location to `file_name`; if the name changed (case-insensitive), it sets the creator to the current user before writing; then it calls `save_memory(mem)` (C4). On success it returns true. On failure it restores the previous location and the previous creator (`get_memory_info()->get_creator()` / `set_creator`) and returns false. `MemoryWindowFrame::save_memory_as` and `GlossaryWindowFrame::save_memory_as` call it after the dialog, for the native cases. Only on true do they update `m_history_props.m_memory_location` / `m_glossary_location`. They call `set_window_title()` in both cases.

Step 05 consumes C4: it changes how `save_memory` picks the default file name for a never-saved memory (a new `get_save_destination(mem)`), and relies on the bool result and the location restore described here.

## Existing code (inspected at 8b33385)
- `Felix/CommonWindowFunctionality.cpp` `save_memory(memory_pointer mem)` (~484): if `is_new()` it asks `get_save_destination()` and `set_location`s; then it adds `.ftm`/`.fgloss` if needed (`set_location` again), calls `mem->save_memory()` inside `try`, catches `CException`, calls `notify_user(IDS_SAVE_FAILED …)` and returns. On success it calls `m_mru.AddToList`. Declared in `CommonWindowFunctionality.h` (~250, public) as `void save_memory(...)`. No override in the frames.
- `memory_local::save_memory()` (`Felix/memory_local.cpp` ~300) opens the file with `OutputDeviceFile::open` before its own `try`. A sharing violation throws from there; check it arrives as an `except::CException` (or a subclass) so the caller's `catch (CException&)` sees it. `set_saved_flag(true)` runs only after a successful write.
- Raw location: `get_location()` returns the `IDS_NEW` text when the location is empty, so take the previous raw value as `mem->is_new() ? CString() : mem->get_location()` and restore it with `set_location`.
- `Felix/MemoryWindowFrame.cpp` `save_memory_as` (~4955): after the dialog and the format switch (cases 1/7 `.ftm`, 2 `.xml`; others export and return), it does `old_location = get_location(); set_location(new); save_memory(mem); history = new; if changed set_creator_to_current_user(); set_window_title()`. Note that the creator is set **after** the save, so today it isn't written to the file.
- `Felix/GlossaryWindowFrame.cpp` `save_memory_as` (~2110): same shape, but the creator is set **before** `save_memory`.
- `MemoryInfo` (`Felix/memory_info.h`): `get_creator()`, `set_creator(const wstring)`, `set_creator_to_current_user()`.
- Tests: `CException::notify_user` returns IDOK under `UNIT_TEST`, with no message box. `save_memory` calls `SetForegroundWindow`/`ATLASSERT(IsWindow())` only on the `is_new()` branch, so tests should use a memory that already has a location, or call `save_memory_as_file` directly. Hold a file exclusively with `::CreateFile(path, GENERIC_READ|GENERIC_WRITE, 0 /*no sharing*/, …)` and close the handle at the end of the test. Use `TestTempDir` for paths.

## Scope and implementation guidance
Tests first (in `MemoryWindowFrame_test.cpp` and `GlossaryWindowFrame_test.cpp`, or a new suite in one of them):
1. `save_memory_as_file` to a held file: returns false; location equals the old location; creator unchanged; `is_saved()` unchanged; the held file is untouched.
2. Same from a never-saved memory (no location): after failure `is_new()` is true again.
3. `save_memory_as_file` to a free path: returns true; the file exists and reloads with the records; location is the new path; creator is the current user when the name changed, and unchanged when saving to the same name.
4. `save_memory` on a memory whose location is a held file: returns false; the location (including any extension `save_memory` would have added) is back to what it was.
5. Glossary window: cases 1 and 3 through `GlossaryWindowFrame`.

Then implement C4 and C5, and change both `save_memory_as` functions to call `save_memory_as_file` for the native cases. Update the history location only on success. The memory window's creator is now set before the write. That is a small behaviour change (the creator is now written to the file, as the glossary window already does); record it.

Exclusions: don't change the export cases (TMX, Trados, Excel, tabbed, Multiterm). They write a different file and don't rename the memory. Don't change `ManagerWindow`'s save path (workstream E's file; see "Out of scope" below). Don't change `get_save_destination` (step 05).

Out of scope, report only: `CManagerWindow::getMemName` (`Felix/ManagerWindow.cpp` ~824) sets the location before the save in the same way. Note in the execution record whether the manager's save has the same #31 problem, for a later fix.

## Shared constraints (copied from the index)
- Test first. Tests are Boost.Test in `Felix\Testing\Felix.exe` (`Testing|Win32` defines `_DEBUG`, so `ATLASSERT` is live).
- `Dependencies.local.props` must be in the worktree root.
- Build from PowerShell: `$ms = "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe"`. `& $ms Felix\Felix.vcxproj /p:Configuration=Testing /p:Platform=Win32 /t:Rebuild /m /v:minimal /nologo` (rebuild, because `CommonWindowFunctionality.h` changes). The language DLLs must already be in `Felix\Testing\lang\` (built in step 02/03: `"Felix\EngResource\Felix English.vcxproj"` and `"Felix\JpnResource\Felix Japanese.vcxproj"`, `Unicode_Debug|Win32`, then `Copy-Item Felix\Unicode_Debug\lang\*Resource.dll Felix\Testing\lang\ -Force`).
- Tests: `powershell -ExecutionPolicy Bypass -File tools\run-test-suites.ps1 [-Only …]`.
- No new strings in this step. New string IDs, if ever needed, use 504–519 only (504 and 505 are taken).
- Source files are UTF-8 with BOM. `runlog` is likely unavailable; record commands and exit codes here.
- Don't push or comment on GitHub. Commit message ends with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` unless your brief says otherwise.

## Verification
- Tests 1, 2 and 4 fail first (the location changes and isn't restored), then all pass.
- The full `run-test-suites.ps1` run passes against the baseline plus new cases. Felix builds `Unicode_Debug|Win32`.
- Manual (QA, deferred): MEM-019 / F-MEM-013, the issue's repro. After the error the title keeps the old name, and a later Save As to a free name works.

## Completion criteria
- [x] Tests written first, failing, then passing.
- [x] C4 and C5 implemented; both `save_memory_as` use C5; history updated only on success.
- [x] Manager save path checked and noted (not changed).
- [x] Full suite run green; Unicode_Debug build OK. Commands and exit codes recorded.
- [x] Committed (`#31`). Index row 04 updated.

## Execution record

- Red: added suites `TestMemoryFrameSaveFailure` (5 cases) and `TestGlossaryFrameSaveFailure` (2 cases) with `save_memory`/`save_memory_as_file` first stubbed with the old behaviour (bool return, plain set_location + save). `run-test-suites.ps1 -Only TestMemoryFrameSaveFailure,TestGlossaryFrameSaveFailure -TimeoutSec 30` failed: memory suite 4 of 5 cases failed (both held-file cases, the held `save_memory` case, and the free-path case, whose creator wasn't set); only same-name was green, glossary suite failed (both cases reported failed, 0 ran with assertions: it stopped after the first failure/assertion). The held-file write throws a `CFileException`, which `save_memory` already catches (confirmed in the debug log: "Failed to open file ... held.ftm").
- Green: implemented C4 (`save_memory` returns bool; restores the raw previous location, empty for a new memory, on a `CException`; cancel returns false with the location untouched) and C5 (`save_memory_as_file`: sets location, sets creator to the current user only if the name changed, calls `save_memory`; on failure restores location and creator). Both `save_memory_as` now call C5 for the native cases, update the history location only on success, and call `set_window_title()` either way. Edits: `Felix/CommonWindowFunctionality.{h,cpp}`, `MemoryWindowFrame.cpp`, `GlossaryWindowFrame.cpp`, and the two test files. No strings added.
- Results: `Testing|Win32` rebuild exit 0; full `run-test-suites.ps1`: 306 suites, 2404 ran, 0 failures/crashes/timeouts (exit 0). `Unicode_Debug|Win32` Felix build: exit 0.
- Behaviour change (as the task predicted): the memory window now sets the creator before the write, so a Save As to a new name writes the new creator into the file (the glossary window already did). Previously the memory window set it after the write, so the file kept the old creator until the next save.
- Manager save path (not changed): `CManagerWindow::getMemName` (`ManagerWindow.cpp` ~824) does `mem->set_location(save_as_file_name)` and returns true; the caller (~738-748) then calls `mem->save_memory()` and lets any exception propagate. So a failed save there also leaves the memory renamed to the new file, with no restore: the same #31 problem. Candidate fix for a later step (workstream E owns that file): remember the old location and restore it when `save_memory()` throws.
- For step 05: `save_memory` now returns bool and restores the location on failure; the cancelled-dialog path returns false without touching the location.
