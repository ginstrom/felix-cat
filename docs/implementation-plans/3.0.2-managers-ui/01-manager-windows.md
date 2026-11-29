# 01 - Manager windows: #30, #37, and the manager parts of #41

Index: [index.md](index.md). Source: [release plan, section E](../../release-3.0.2-plan.md). Feature record: [../../features/3.0.2-managers-ui.md](../../features/3.0.2-managers-ui.md). Depends on: none. Size: M.

## Objective
In the HTML Memory Manager and Glossary Manager (one class, `CManagerWindow`): Remove and Remove All stay on the list after Cancel (#30); Load File opens the file dialog (#37); the Remove prompt says "Glossary" for glossaries; unsaved memories show as `New 1`, `New 2`, ... (#41 items 3 and 5); and the "Glosary" typo in the templates is gone.

## Requirements (local copy)
- **#30:** Add a record so a memory/glossary is modified; Tools > Memory Manager (or Glossary Manager); Remove it; at "Do you wish to save it now?" choose Cancel. Today the manager is replaced by "Can't reach this page". Expected: back to the manager list, memory still present, unchanged.
- **#37:** In the Glossary Manager, Load File opens no dialog and shows nothing (link turns visited). Expected: a file dialog (File > Open in the window works). The Memory Manager's Load File link was never compared; check it.
- **#41-3:** Remove on a modified glossary says `The Memory file [New] has been modified since your last save`. Expected `The Glossary file [<name>]` (Remove All already says "Glossary").
- **#41-5:** every unsaved memory is listed as `New`. Expected distinct names.
- Constraints: see index "Shared constraints" (IDs 520-539 only; EN and JP strings; `.rc` byte-exact; rebuild and copy language DLLs before tests).

## Existing code (inspected at 8b33385)
- `Felix/ManagerWindow.cpp`:
  - `CManagerWindow::OnBeforeNavigate2(_bstr_t)` (~line 187) splits the URL on `/` and `\`, reverses the tokens, dispatches on `tokens[0]`, and returns the handler's bool: `true` = cancel navigation (handled), `false` = let the browser navigate. A link for a handled command that returns `false` navigates to a non-existent page.
  - `nav_remove` (~line 713): `IDCANCEL` case does `SetMsgHandled(TRUE); return false;` (bug); the `IDYES` case returns `false` if `getMemName(mem)` (Save dialog) is cancelled (same bug). Ends with `m_current_state->show_content()` and `return true`.
  - `remove_all` (~line 903) returns `false` when `m_listener->check_save_memory(mem) == IDCANCEL` (same bug).
  - `get_save_prompt(mem)` (~line 811) always uses `resource_string(IDS_MEMORY)` and `file::name(mem->get_location()).file_name()`. Declared in `Felix/ManagerWindow.h` ~line 103.
  - `nav_load` (~line 928): calls `m_current_state->show_content()` first, builds a `file_open_dialog`, then **`#ifdef DEBUG return true; #else ... #endif`** around the dialog and the `add_memory_files` / import calls. `DEBUG` is defined only in the `Testing` configuration (`UNIT_TEST;DEBUG`), not in `Unicode_Debug`, so this guard does not explain a report from a `Unicode_Debug` build. Link markup: `Felix/html/en/manager/datalist.txt` line ~39 `<a href="/{$memtype}/load" ...>`; `memtype` is `mem` or `gloss` (`ManagerView.cpp`, `ManagerViewBrowse.cpp`).
- `Felix/ManagerView.cpp` `set_memory_info(mem, item)` (~line 87): `loc = R2WSTR(IDS_NEW)` when the path is empty; sets `item[L"mem"]` and `item[L"memory"]`. Called from `ManagerViewBrowse.cpp:75` and `ManagerViewQCBrowse.cpp:56`. The list view that renders the names is `Felix/html/{en,jp}/manager/datalist.txt`.
- Tests: `Felix/ManagerWindow_test.cpp` (`test_nav_load` at ~412 only checks the sensing variable; there are `test_nav_addnew`-style tests using `ManagerWindowTestSetup`), `ManagerViewBrowse_test.cpp`, `ManagerView*_test.cpp`, `MemoryManagerDlg_test.cpp` (legacy dialog, has its own `get_save_prompt` test; it is not changed).
- Templates misspell `Glosary`: `Felix/html/en/manager/add.txt` line 4, `datalist.txt` lines 6 and 40. Check `Felix/html/jp/manager/` for the same.

## Contracts (copied from the index)
- C1: `IDS_NEW_NUMBERED` = 520: EN `"New %1"`, JP `"新規 %1"`; formatted with `CString::FormatMessage`, argument 1 = the 1-based number as a string.
- C3: `CString CManagerWindow::get_save_prompt(mem_engine::memory_pointer mem, bool is_memory)`; first format argument is `IDS_MEMORY` if `is_memory` else `IDS_GLOSSARY`. Only caller: `nav_remove`.
- C4: a manager handler that handles a link and stays on the page returns `true`. Applies to `nav_remove` (both cancel paths) and `remove_all`.

## Scope and implementation guidance
1. **Baseline first.** Build `Testing|Win32`, rebuild and copy the language DLLs, run `tools\run-test-suites.ps1`; record results and the DLL commands in `log.md`.
2. **#30 (test first).** Make cancelling testable: `CManagerWindow::MessageBox` is the window's own (ATL); check how existing tests avoid modal boxes (look at `UNIT_TEST` branches in `ManagerWindow.cpp`/`.h` and `ManagerWindowTestSetup` in `ManagerWindow_test.cpp`, and at `frame_listener_fake.h` `check_save_memory`) and add the smallest seam you need (for example a virtual or `UNIT_TEST`-controlled prompt result). Tests: with a modified memory and a modified glossary, `OnBeforeNavigate2` for `.../0/mem/remove` and `.../0/gloss/remove` with the prompt answered Cancel returns `true`, leaves the model's size unchanged and does not mark the memory saved; same for Cancel in the Save dialog after Yes; same for `removeall` with `check_save_memory` returning `IDCANCEL` (the fake listener may need a settable result). Then change the three `return false` paths to `return true` (C4); keep `SetMsgHandled(TRUE)` as is.
3. **#37 (diagnose, then fix).** (a) Try to reproduce in a `Unicode_Debug|Win32` Felix: Tools > Glossary Manager (and Memory Manager) > Load File. If you cannot drive the GUI, reason from code and say so. (b) Check, in order: whether `OnBeforeNavigate2` is reached for `.../gloss/load` (add a temporary log line); whether `file_open_dialog::show()` returns false at once or throws (read `Felix/file_dialog.h`/`.cpp`; the dialog needs a valid owner window); whether the re-render `show_content()` that runs before the dialog (inside the navigation callback) cancels or hides it. (c) Fix the cause in `nav_load`; the likeliest fix is to move `show_content()` after the load (so the callback returns promptly and the list re-renders with the loaded files) and always `return true`. (d) Replace `#ifdef DEBUG return true;` with a guard that is true only under `UNIT_TEST`, **if** that is what makes the Testing build skip the dialog (keep `test_nav_load` from blocking on a modal dialog: Testing defines both macros, so `#ifdef UNIT_TEST` keeps the tests safe and lets `Unicode_Debug` show the dialog). Record the cause you found. Add a unit test if the cause is testable (for example that `nav_load` returns `true` and calls `show_content()` after loading). The Memory Manager shares this path: check it in the same run and say what you saw.
4. **#41-3.** Implement C3. Pass `is_mem` from `nav_remove`. Test: the prompt for a glossary contains `Glossary` and the file name (use `get_save_prompt` directly with both values; `MemoryManagerDlg_test.cpp` shows the existing style).
5. **#41-5.** Add `IDS_NEW_NUMBERED` (C1) to `resource.h`, `FelixENG.rc`, `FelixJPN.rc`. In `ManagerView.cpp` give new memories distinct names by position: the n-th memory (1-based, counting only memories with an empty path, in list order) is `New n`. `set_memory_info` currently has no list position: add the minimal parameter or a small helper that the two callers (`ManagerViewBrowse.cpp:75`, `ManagerViewQCBrowse.cpp:56`) use, so both list views agree. Saved memories keep their file name. The Remove prompt (item 4) may keep using the file-name-only text. Test through `ManagerViewBrowse_test.cpp`: three unsaved memories give `New 1`, `New 2`, `New 3`; an unsaved memory between two saved ones is `New 1`.
6. **Templates.** Fix "Glosary" to "Glossary" in the three English template lines; check `jp/manager/*.txt` (UTF-8 with BOM) for the same typo and fix; do not alter anything else. Check the manager tests that compare template text (grep `Glosary`, `Glossary` in `*_test.cpp`).
7. **Japanese.** Confirm the JP `IDS_PROMPT_SAVE_MODIFIED` already takes `%1` as the kind word (it does: `"%1 ファイル [%2] が変更されています。..."`); `IDS_GLOSSARY` JP is `用語集`-style text from the JP `.rc`; no other JP string changes besides C1.

Exclusions: legacy `CMemoryManagerDlg`; the Save All default file name (workstream D); `Felix/ManagerWindow.cpp` code unrelated to `nav_remove`, `remove_all`, `nav_load`, `get_save_prompt`.

## Verification
- `Testing|Win32` build succeeds (command in the index). Rebuild and copy the language DLLs. Run the suites that cover these files, then all: `tools\run-test-suites.ps1 -Only <suites containing ManagerWindow, ManagerViewBrowse tests>` (find suite names from `Felix\Testing\test-results\summary.csv`), then the full run. Expected: new tests fail before the change and pass after; no new failing suites versus the baseline.
- `git diff --stat` shows the `.rc` files changed only by the one string each, and no whole-file diffs (encoding/line-ending check).
- Deferred to QA: Remove then Cancel in both managers (list stays, memory present); Load File in both managers opens the dialog and loads; two unsaved memories listed `New 1`, `New 2`; Remove prompt on a glossary says Glossary (EN and JP).

## Completion criteria
- [ ] Baseline and DLL commands recorded in `log.md`.
- [ ] #30 tests written first, failing, then passing; the three `return false` paths fixed.
- [ ] #37 root cause identified and recorded here (or live confirmation explicitly deferred with the code-level reason); fix in `nav_load`; `test_nav_load` still passes.
- [ ] `get_save_prompt(mem, is_memory)` and its test; `IDS_NEW_NUMBERED` in all three files with correct encoding; `New N` tests pass.
- [ ] "Glosary" typo gone (EN and JP templates).
- [ ] One commit; index row updated (status, hash); log updated.

## Execution record

### Step 01 execution record (engineer)
- Baseline (before changes): `Testing|Win32` build OK; `tools\run-test-suites.ps1`: 302 suites, 2364 assertions, 0 failing. After: 302 suites, 2377 assertions, 0 failing (13 more assertions).
- Environment: the worktree lacked `Dependencies.local.props` and `third_party\wtl`; both copied from the main checkout (git-ignored, not committed).
- #30: seams added to `CManagerWindow`: `virtual INT_PTR prompt_save_modified(const CString&)` (wraps the MessageBox) and `getMemName` made virtual; `FrameListenerFake::m_check_save_result` (default IDOK). Tests (`ManagerWindow_test.cpp`): Cancel at the prompt for mem and gloss, Cancel at the Save dialog after Yes, Cancel in Remove All, plus No-removes and Remove All OK. The four cancel tests failed first (returned false), then passed after the three `return false` became `return true` (C4).
- #37: ROOT CAUSE NOT CONFIRMED (no GUI use). Findings from code: the link dispatch (`/gloss/load` -> `nav_load`) is correct and the open filter is the same one File > Open uses. `#ifdef DEBUG` is defined only in `Testing`, so it does not affect Unicode_Debug/Release (it was only a unit-test guard; replaced by `#ifdef UNIT_TEST`). Most likely cause: `nav_load` called `m_current_state->show_content()` (re-navigating the HTML view) from inside `OnBeforeNavigate2`, before showing the dialog. Fix: removed that early re-render; the dialog is shown first and the list re-rendered after loading. The Memory Manager shares the path, so it is covered equally. The non-UNIT_TEST branch of `nav_load` is not compiled in `Testing`; live confirmation of Load File in both managers is deferred to QA. If QA still sees no dialog, next suspects: `file_open_dialog::show()` uses `::GetForegroundWindow()` as owner, and its HRESULT failure is returned as a silent "cancel".
- #41-3: `get_save_prompt(mem, is_memory)` (C3); tests for glossary and memory wording.
- #41-5: `IDS_NEW_NUMBERED`=520 added to `resource.h`, `FelixENG.rc` ("New %1"), `FelixJPN.rc` (cp932 "新規 %1"); `git diff --text --stat` shows +1 line each. New `mgrview::get_memname(mem, model)` numbers unsaved memories (by `is_new()`) by position in their model; used by the manager list (`make_mem_list`, which previously showed "New" via `get_location`), `set_memory_info`, `set_mem_tmpl_info`, `config_gen_data` and the "Edited details" message (signatures gained a `model` parameter). A memory not found in the model, or a null model, falls back to plain "New". Tests in `ManagerViewBrowse_test.cpp` and `ManagerViewStart_test.cpp`.
- Templates: "Glosary" -> "Glossary" in `html/en/manager/add.txt` and `datalist.txt`; `html/jp/manager` has no such typo.
- Language DLLs: rebuilt `Felix\EngResource\Felix English.vcxproj` and `Felix\JpnResource\Felix Japanese.vcxproj` (`/p:Configuration=Unicode_Debug /p:Platform=Win32`), outputs `Felix\Unicode_Debug\lang\EngResource.dll`, `JpnResource.dll`, copied to `Felix\Testing\lang\`.
- Deferred to QA: Remove/Cancel in both managers; Load File in both; `New 1`/`New 2` in the list; Glossary wording in the Remove prompt (EN and JP).
- Python missing, so `runlog` not used; commands run directly.
