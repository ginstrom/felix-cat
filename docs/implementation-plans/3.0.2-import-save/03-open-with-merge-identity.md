# 03 - #19: Open with Merge merges into the memory that was already open

Index: [index.md](index.md). Design: [release plan, section D, #19, and Decision 1](../../release-3.0.2-plan.md). Issue: ginstrom/felix-cat#19 (P2, data loss). Depends on: none. Run it after 02, because both edit the .rc files, `resource.h` and `GlossaryWindowFrame.cpp`. Size: M. Tier: **opus, judgment-heavy**. This is the data-loss path: two frames, failure handling, and the memory engine's load semantics.

## Objective
With memory A open, File > Open B followed by **Merge** leaves one memory that is still A: A's name, path and header, with B's records added. Save writes A's file. B's file is never touched. The same holds for glossaries.

## Requirements (local copy)
- Issue repro (memories): create `one.ftm` (2 records) and `other-c.ftm` (2 records, different sources). Open `one.ftm`, then File > Open `other-c.ftm` and choose Merge. Today the result has 4 records but is titled with B's name, Ctrl+S writes `Wrote 4 records to file (other-c.ftm)`, and A's file still has 2. Glossaries: open glossary A (2 records), open B with Merge, then File > Save All. Today the Glossary Manager shows `gloss-b` with 4 records, and Save All writes 4 records to B's file while A's file stays at 2.
- **Decision 1 (approved):** merge into the memory that was already open (A). A keeps its name and path, Save writes to A's file, and B's file is unchanged. Apply the same rule to glossaries.
- **D1 (planner assumption, index "Open questions" 1):** A also keeps its header: creator, client, field, source and target language, created-on date, lock state. Only B's records come in.
- Release plan test: open A, then open B with Merge. A's name and path are kept, Save writes to A's file, and B's file is unchanged.
- After a merge, A is unsaved (dirty) in both windows. Today only the memory window marks it dirty; the glossary window doesn't.
- A failed merge must not lose A. Today, on `success == false`, `GlossaryWindowFrame::load` removes `mem` from the model even on the MERGE branch, which removes A.

## Contract produced (identical to the index: C3)
`bool CCommonWindowFunctionality::merge_file_into(mem_engine::memory_pointer target, const CString &file_name);` (public). It loads `file_name` into a temporary memory from `get_memory_model()->create_memory()` (same memory/glossary type), with `this` as the listener, then adds each loaded record to `target` with `target->add_record`. `target`'s location, `MemoryInfo` header (creator, languages, created date, lock) and identity are unchanged (Decision 1, D1). `target` is marked unsaved (`set_saved_flag(false)`). If `target->is_locked()` or the temporary load returns false, it returns false and leaves `target` unchanged. Exceptions from the load propagate, and `target` is unchanged because no record has been added yet. On success it shows string **505** `IDS_MERGED_RECORDS` in the status bar: EN `"Merged %1 records from [%2] into [%3]."`, JP `"[%2]の %1 エントリを[%3]に整合しました。"`. `%1` = records loaded from the file, `%2` = the opened file's name, `%3` = the target's file name (`FindFileName` of `get_location()`, so "New" for a never-saved target). It returns true. `MemoryWindowFrame::load_felix_memory` and `GlossaryWindowFrame::load` call it on the MERGE branch instead of `get_first_memory()->load(file_name)`. On a merge failure, neither frame removes the target from its model.

## Existing code (inspected at 8b33385)
- Root cause, `Felix/memory_local.cpp` `memory_local::load` (~506): it reads the file's header into the memory's own header (`load_text` → `load_header_raw_text`), sets created-on from the file (`detect_date_created`), adds records (`loadRecords`, with `m_is_loading` true so `make_dirty` is suppressed), calls `postLoadCleanup` (sets the location only if `is_new()`), and then **always** calls `set_location(file_name)` (~550). So loading B into A renames A to B.
- `Felix/MemoryWindowFrame.cpp` `load_felix_memory(bool check_empty, const CString&)` (~3895). MERGE branch: `mem = m_model->get_first_memory(); make_dirty = true;`, then `mem->load(file_name)`, then `set_saved_flag(false)`. On an exception it removes `mem` only for SEPARATE. Its caller `MemoryWindowFrame::load` (~2506) sets the title, adds `file_name` to the MRU and sets `m_history_props.m_memory_location = file_name`. That history value is only the dialogs' start folder; keeping B there is fine.
- `Felix/GlossaryWindowFrame.cpp` `load(const CString file_name, const bool check_empty)` (~560). MERGE branch: `mem = m_model->get_first_memory()`, no dirty flag. On `success == false` it calls `m_model->remove_memory_by_id(mem->get_id())` on both branches. Fix this for MERGE.
- `check_empty_on_load` (both frames) shows `CQueryMergeDlg` naming `get_first_memory()`. `memory_model::add_memory` pushes to the front, so the first memory is the most recently added one. That memory is the merge target ("A") the dialog names; don't change this.
- Merge choice in tests: `CCommonWindowFunctionality::get_merge_choice` skips `DoModal` under `UNIT_TEST` and returns MERGE when `props->m_gen_props.m_data.m_merge_choice == IDC_MERGE` (the default). Set it explicitly in tests, along with `m_query_merge`.
- Memory API (`Felix/TranslationMemory.h`): `get_records()` (a map; iterate with `| ad::map_values` as `memory_local.cpp` does), `add_record`, `is_locked`, `set_saved_flag`, `is_saved`, `get_location`, `is_new`, `get_memory_info()` (`MemoryInfo`: `get_creator`, `get_source_language`, …). `memory_model_mem::create_memory()` / `memory_model_gloss::create_memory()` create a `memory_local` of the right type **without** adding it to the model.
- Test helpers: `TestTempDir` (`test_temp_dir.h`: `write_file`, `path`); `test_data_files.h`. The simplest way to make A's and B's files is to build a `memory_local`, `set_location(temp.path(...))` and call `save_memory()`. Frame tests construct frames without a window: `GlossaryWindowFrame gloss_dlg(props)` (see `GlossaryWindowFrame_test.cpp`) and `MAKE_TEST_FRAME(frame)` in `MemoryWindowFrame_test.cpp`. `CException::notify_user` returns IDOK under `UNIT_TEST`.
- Other `load` callers that are not merges (`load_history`, `check_command_line`, MRU open with `check_empty=false`) keep calling `memory_local::load` and must behave as before.

## Scope and implementation guidance
Tests first:
1. **Memory window** (`MemoryWindowFrame_test.cpp`, new suite, for example `TestMemoryFrameOpenWithMerge`): write A (2 records, creator `alice`, source language set) and B (2 different records, creator `bob`) into a `TestTempDir`. `frame->load(A, false)`, then `frame->load(B, true)` with the merge choice set to MERGE. Expect: 1 memory in the model; its location equals A's path; 4 records; creator and languages still A's; `is_saved() == false`. Then save (`frame->save_memory(mem)`, or `do_save`). Expect: A's file reloaded into a fresh `memory_local` has 4 records, and B's file bytes are identical to before (compare the contents read before and after).
2. **Glossary window** (`GlossaryWindowFrame_test.cpp`): the same with `.fgloss` files through `gloss_dlg.load(A, false)` / `gloss_dlg.load(B, true)`, including the dirty flag (today it is wrong), Save, and B unchanged.
3. **Failure keeps A:** merge a file that fails to load (zero-byte file, which throws `CException`). A is still in the model with its 2 records, its location and its saved state. Do this for both windows, and include the glossary `success == false` path if you can reach it (for example a locked target).
4. **Never-saved A:** A new, unsaved memory with records, merged with B. Location stays empty (`is_new()`), 4 records, dirty. Saving would then ask for a file name, which is not testable here.
5. `merge_file_into` directly: records added, header untouched, false for a locked target with nothing added.
6. Existing load tests (`TestMemory`, frame load tests) still pass. In particular, a plain `memory_local::load` of a file into a new memory still takes the file's location and header.

Then implement C3 in `CommonWindowFunctionality.h/.cpp` and switch both frames' MERGE branches to it. Remove `make_dirty` handling that becomes redundant. Keep the SEPARATE branches unchanged.

Judgment points (record what you decide in the execution record):
- Performance: the temporary-memory approach holds B twice while merging, and calls `add_record` (with `make_dirty`) per record. If merging a 10k-record file is visibly slower than today's load (time it once with a generated file), you may instead add a merge mode to `memory_local` (load records only: no header, no created-on date, no `set_location`), as long as C3's observable behaviour is unchanged. The index contract C3 stays the interface either way. Workstream G (#28) is measuring load performance, so note your numbers in log.md.
- Duplicate keys: `add_record` already decides what happens when B has a record with A's key, as today's load does. Don't change that rule.
- Lock: today a locked A makes `load` return false. Keep that (C3).

### String resource 505
- `Felix/resource.h` (ASCII, CRLF): `#define IDS_MERGED_RECORDS              505`, after 504 (`IDS_IMPORT_SKIPPED_LINES`, step 02).
- `Felix/FelixENG.rc` (CRLF) STRINGTABLE, next to 503/504 (~1478): `    IDS_MERGED_RECORDS      "Merged %1 records from [%2] into [%3]."`.
- `Felix/FelixJPN.rc` (**cp932**, CRLF), next to 503/504 (~1511): the JP text from C3, as cp932 bytes. The JP dialog already uses 整合 for "merge" (`IDS_MERGE_MEM_TEXT`).
- Edit byte-exact with perl raw I/O under Git Bash. Check `git diff --stat` and `iconv -f cp932 -t utf-8 Felix/FelixJPN.rc | grep IDS_MERGED_RECORDS`. Rebuild both language DLLs and copy them to `Felix\Testing\lang\`.

Exclusions: don't change `CQueryMergeDlg`, the merge prompt or the choice of target. Don't add merge support to TMX/Trados imports. Don't touch `ManagerWindow.cpp` (workstream E).

## Shared constraints (copied from the index)
- Test first. Tests are Boost.Test in `Felix\Testing\Felix.exe` (`Testing|Win32` defines `_DEBUG`: `ATLASSERT` is live, and a test that asserts blocks until `run-test-suites.ps1 -TimeoutSec` kills it; run such red tests alone with `-Only <Suite> -TimeoutSec 30`).
- `Dependencies.local.props` must be in the worktree root.
- Build from PowerShell: `$ms = "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe"`. `& $ms "Felix\EngResource\Felix English.vcxproj" /p:Configuration=Unicode_Debug /p:Platform=Win32 /m /v:minimal /nologo`, the same for `"Felix\JpnResource\Felix Japanese.vcxproj"`, then `& $ms Felix\Felix.vcxproj /p:Configuration=Testing /p:Platform=Win32 /m /v:minimal /nologo` (use `/t:Rebuild` after changing `CommonWindowFunctionality.h`), then `New-Item -ItemType Directory -Force Felix\Testing\lang | Out-Null; Copy-Item Felix\Unicode_Debug\lang\*Resource.dll Felix\Testing\lang\ -Force`.
- Tests: `powershell -ExecutionPolicy Bypass -File tools\run-test-suites.ps1` (full run required for this step; it is an integration checkpoint).
- New string IDs: 504–519 only (E uses 520–539). This step uses 505.
- Source files are UTF-8 with BOM. `runlog` is likely unavailable; record commands and exit codes here.
- Coordination: E owns `ManagerWindow.cpp`, the manager labels (`New N`) and `GlossaryWindowFrame::do_save`'s format prompt. Don't change those.
- Don't push or comment on GitHub. Commit message ends with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` unless your brief says otherwise.

## Verification
- Tests 1–3 fail first on today's code: wrong location, B's file overwritten, glossary not dirty, A removed on failure. Then all pass.
- Full `run-test-suites.ps1` run green against the baseline in log.md plus the new cases. Felix also builds `Unicode_Debug|Win32`.
- Manual (QA, deferred): MEM-004 (F-MEM-005) and GLS-002 (F-MEM-005, glossary), the issue's repro. After Merge the title shows A, Ctrl+S / Save All reports writing to A's file, B's file is unchanged on disk, and the status bar shows `Merged 2 records from [other-c.ftm] into [one.ftm].`.

## Completion criteria
- [ ] Tests written first, failing for the reasons above, then passing.
- [ ] C3 implemented; both frames' MERGE branches use it; a failed merge never removes A.
- [ ] String 505 in resource.h, FelixENG.rc and FelixJPN.rc (cp932 intact); DLLs rebuilt.
- [ ] Judgment points recorded (approach, timing, anything deferred).
- [ ] Full suite run green; Unicode_Debug build OK. Commands and exit codes recorded.
- [ ] Committed on its own (`#19`). Index row 03 updated.

## Execution record
