# Implementation plan: 3.0.2 workstream D, import, merge and save

Source design: [../../release-3.0.2-plan.md](../../release-3.0.2-plan.md), section "D. Import, merge and save" and Decision 1. Scope and decisions approved 2026-11-29, at `main` 8b33385. Feature record: [../../features/3.0.2-import-save.md](../../features/3.0.2-import-save.md). Branch: `fix/3.0.2-import-save` (base 8b33385). Worktree: `.claude/worktrees/3.0.2-import-save`. Log: [log.md](log.md).

Purpose: fix five import, merge and save bugs found in QA sessions 6–9. Everything is in `Felix/` (Felix.exe). The Office add-ins don't change.

- #27 (P2): Multiterm 5.5 import gives each record the Notes (context) of the record before it.
- #19 (P2): Open with Merge gives the merged memory the opened file's name and path, so Save writes A's records into B's file. This is the data-loss bug.
- #36 (P3): tab-delimited glossary import drops lines that have no tab and doesn't say so.
- #31 (P3): a failed Save As renames the memory anyway.
- #32 (P3): Save All pre-fills another memory's file name; the same save path raises the `common/Path.h:463` `CPath::RemoveFileSpec` Debug assertion (from #43).

## Decisions in force
- **Decision 1 (#19, user-approved 2026-11-29):** merge into the memory that was already open (A). A keeps its name and path, Save writes A's file, and B's file is unchanged. The same rule applies to glossaries.
- **D1 (planner assumption, see "Open questions"):** when merging, A also keeps its header (creator, client, languages, created date, lock state). Only B's records come in.
- **D2 (planner assumption):** in a Multiterm 5.5 file, a Notes value of exactly `-` means "no context", because Felix's own Multiterm 5.5 exporter writes `-` for an empty context. It is imported as an empty context.
- **D3 (planner assumption):** the Save dialog for a never-saved memory has an empty file name, not `New N`. This doesn't depend on workstream E.
- **D4 (planner assumption):** #36 reports the skipped lines in the status bar, which is where the "Loaded N records" message already appears. It doesn't show a message box.

**Orchestrator decisions, 2026-11-29:** the orchestrator accepted all four recommendations in "Open questions": (1) #19 A keeps its header (D1); (2) #27 a Notes value of `-` imports as an empty context (D2); (3) #32 the Save dialog default name is empty for a never-saved memory (D3); (4) #32 the swapped start folders in `get_save_destination` are fixed too.

## Shared constraints (every step)
- **Tests are Boost.Test, test first:** write the failing test, watch it fail, then implement. Tests compile into `Felix\Testing\Felix.exe` (configuration `Testing|Win32`). `Testing` defines `_DEBUG`, so `ATLASSERT` is live. A test that hits an assertion opens a dialog and blocks until `run-test-suites.ps1` kills it after `-TimeoutSec` (default 120). When a red test is expected to assert, run it alone with `-Only <Suite> -TimeoutSec 30` and record that it failed that way.
- **Setup once per worktree:** copy `Dependencies.local.props` (git-ignored) from the main checkout `C:\Users\softw\Downloads\ginstrom-felix-0eb229b09823\ginstrom-felix-0eb229b09823\` to the worktree root. Without it the build can't find Boost.
- **Build with MSBuild from PowerShell.** Git Bash mangles `/p:`. Commands, from the worktree root:
  ```powershell
  $ms = "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe"
  # Language DLLs: needed once, and again after any .rc string change
  & $ms "Felix\EngResource\Felix English.vcxproj" /p:Configuration=Unicode_Debug /p:Platform=Win32 /m /v:minimal /nologo
  & $ms "Felix\JpnResource\Felix Japanese.vcxproj" /p:Configuration=Unicode_Debug /p:Platform=Win32 /m /v:minimal /nologo
  # Felix unit-test build
  & $ms Felix\Felix.vcxproj /p:Configuration=Testing /p:Platform=Win32 /m /v:minimal /nologo
  # Language DLLs next to the test exe (the Testing post-build also copies them from Felix\Unicode_Debug\lang\ if present)
  New-Item -ItemType Directory -Force Felix\Testing\lang | Out-Null
  Copy-Item Felix\Unicode_Debug\lang\*Resource.dll Felix\Testing\lang\ -Force
  # Tests: every suite in its own process
  powershell -ExecutionPolicy Bypass -File tools\run-test-suites.ps1
  powershell -ExecutionPolicy Bypass -File tools\run-test-suites.ps1 -Only TestCImportMultitermFile,TestCTabbedTextImporter
  ```
  `run-test-suites.ps1` writes `<suite>.txt`, `<suite>.debug.txt` and `summary.csv` to `Felix\Testing\test-results\` and exits 1 if any suite failed. Use `/t:Rebuild` after changing a widely included header (for example `CommonWindowFunctionality.h` or `file_dialog.h`), because incremental builds have left stale objects before.
- **String resources:** new IDs use **504–519 only**. Workstream E uses 520–539 in parallel, and B used 497–503. Each new string goes into `Felix/resource.h` (ASCII, CRLF), `Felix/FelixENG.rc` (CRLF) and `Felix/FelixJPN.rc` (**cp932**, CRLF), in the STRINGTABLE block next to `IDS_REPLACE_REJECTED_MSG` (503). Edit the .rc files byte-exact, using perl with raw I/O under Git Bash (`perl -0777 -pi -e '...'` with `binmode` / `:raw`). Write the Japanese text as cp932 bytes, never as UTF-8. Check with `git diff --stat`, and check that `iconv -f cp932 -t utf-8 Felix/FelixJPN.rc` decodes the new line. Strings are loaded from the language DLLs, so rebuild both DLLs and copy them to `Felix\Testing\lang\` before running tests.
- Source files are UTF-8 with BOM (BUILDING.md, "Source file encoding"); keep the BOM on files you edit. A new source file must also be added to `Felix\Felix.vcxproj` and `Felix.vcxproj.filters`. This plan doesn't need new source files.
- **runlog:** Python isn't installed (only the WindowsApps stub), so `runlog` is very likely unavailable. Run commands directly and record each command and its exit code in the task file's execution record.
- **Coordination with workstream E** (branch `fix/3.0.2-managers-ui`, in parallel): E owns `Felix/ManagerWindow.cpp` (#30, #37), the Memory/Glossary Manager labels including "distinct `New N` names" (#41), and the "no format prompt on Save All for a new glossary" item (#41, `GlossaryWindowFrame::do_save`). D owns the Save dialog's default file name and folder (#32). D's only edit in `ManagerWindow.cpp` is the body of `CManagerWindow::import_tabbed_text` (step 02). Keep that edit small so the merge is trivial. Don't change `do_save`'s foreign-format prompt or `memory_local::get_location()`'s "New" text.
- Don't push, open PRs, comment on GitHub issues or edit release notes. `setup/release-notes-3.0.2.md` belongs to the release step. Manual QA in the real UI is QA's job; steps record it as "deferred to QA".
- Commit per step. End each commit message with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`, unless the executing role's brief gives a different line.

## Contracts (fixed here; task files copy them unchanged)

| # | Contract | Produced by | Consumed by |
|---|---|---|---|
| C1 | `CImportMultitermFile::import_multiterm_55_text(textstream_reader<char>&, const std::string& source_lang, const std::string& trans_lang, mem_engine::memory_pointer& mem)`, signature unchanged. A record is committed (added to `mem` if `is_valid_record()`) when (a) a `***` record-separator line is reached, (b) a line arrives for a field (source, trans or Notes) that the current record already has (a new record without a separator), or (c) input ends. Each record's Notes goes to that record's context. A Notes value of exactly `-` (after `massage_line`) becomes an empty context (D2). | 01 | 01 |
| C2 | `CTabbedTextImporter` gains `size_t skipped_lines() const;`. It counts the lines passed to `add_record` that are not blank (after trimming whitespace and a U+FEFF BOM) and contain no tab. Blank lines, including the empty pieces that splitting on `"\r\n"` produces, are not counted. Lines that have a tab behave as today. String **504** `IDS_IMPORT_SKIPPED_LINES`: EN `"Loaded %1 records from file [%2]; skipped %3 lines without a tab."`, JP `"ファイル[%2]から %1 エントリを読み込みました。タブのない %3 行をスキップしました。"`. `%1` = records loaded, `%2` = the file's name (`file::CPath::FindFileName`), `%3` = `skipped_lines()`. `GlossaryWindowFrame::import_tabbed_text` and `CManagerWindow::import_tabbed_text` show it in the status bar after the import, only when `skipped_lines() > 0`. | 02 | 02 |
| C3 | `bool CCommonWindowFunctionality::merge_file_into(mem_engine::memory_pointer target, const CString &file_name);` (public). It loads `file_name` into a temporary memory from `get_memory_model()->create_memory()` (same memory/glossary type), with `this` as the listener, then adds each loaded record to `target` with `target->add_record`. `target`'s location, `MemoryInfo` header (creator, languages, created date, lock) and identity are unchanged (Decision 1, D1). `target` is marked unsaved (`set_saved_flag(false)`). If `target->is_locked()` or the temporary load returns false, it returns false and leaves `target` unchanged. Exceptions from the load propagate, and `target` is unchanged because no record has been added yet. On success it shows string **505** `IDS_MERGED_RECORDS` in the status bar: EN `"Merged %1 records from [%2] into [%3]."`, JP `"[%2]の %1 エントリを[%3]に整合しました。"`. `%1` = records loaded from the file, `%2` = the opened file's name, `%3` = the target's file name (`FindFileName` of `get_location()`, so "New" for a never-saved target). It returns true. `MemoryWindowFrame::load_felix_memory` and `GlossaryWindowFrame::load` call it on the MERGE branch instead of `get_first_memory()->load(file_name)`. On a merge failure, neither frame removes the target from its model. | 03 | 03 |
| C4 | `bool CCommonWindowFunctionality::save_memory(mem_engine::memory_pointer mem);` changes its return type from `void` to `bool`: true only when the file was written. On false (Save dialog cancelled, or the write threw `CException`, which is still reported to the user as today), `mem`'s location is exactly what it was before the call: empty for a never-saved memory, so `is_new()` is true again. The extension-adding logic and the MRU update on success are unchanged. Existing callers that ignore the result still compile. | 04 | 04, 05 |
| C5 | `bool CCommonWindowFunctionality::save_memory_as_file(mem_engine::memory_pointer mem, const CString &file_name);` (public) is the native-format tail of Save As (`.ftm`/`.xml` for memories, `.fgloss`/`.xml` for glossaries). It sets `mem`'s location to `file_name`; if the name changed (case-insensitive), it sets the creator to the current user before writing; then it calls `save_memory(mem)` (C4). On success it returns true. On failure it restores the previous location and the previous creator (`get_memory_info()->get_creator()` / `set_creator`) and returns false. `MemoryWindowFrame::save_memory_as` and `GlossaryWindowFrame::save_memory_as` call it after the dialog, for the native cases. Only on true do they update `m_history_props.m_memory_location` / `m_glossary_location`. They call `set_window_title()` in both cases. | 04 | 04 |
| C6 | `CString CCommonWindowFunctionality::get_save_destination(mem_engine::memory_pointer mem);` replaces the no-argument version. The Save dialog pre-fills the file name of **`mem`** (its full path when `!mem->is_new()`, otherwise empty, per D3), never the first memory's. The start folder comes from the history location of the **window's own type** (memory window: `m_history_props.m_memory_location`; glossary window: `m_glossary_location`; today these are swapped). The callers `save_memory`, `LetUserSaveMemory` and `check_location` pass the memory they are saving. A testable pure helper, `static CString CCommonWindowFunctionality::default_save_file_name(mem_engine::memory_pointer mem)`, returns the name to pre-fill. | 05 | 05 |
| C7 | `file_save_dialog::set_last_save(const wstring last_save)` (`Felix/file_dialog.h`) never calls `CPath::RemoveFileSpec` on a path with no directory part. For empty input, `m_last_save` is empty. For an existing directory, `m_last_save` is that directory. For a path with a directory part, `m_last_save` is its folder. For a bare file name such as `New`, `m_last_save` is empty. A new accessor `wstring get_last_save() const` is for tests. `save_file()` drops its redundant first `set_last_save(filename)` call. This removes the `common/Path.h:463` assertion on Ctrl+S / Save All of a never-saved memory and on Tools > Save Preferences. `common/Path.h` itself doesn't change. | 05 | 05 |

Existing code the contracts rely on (inspected at 8b33385):
- `Felix/ImportMultitermFile.cpp`: `get_multiterm55_line` starts with `reader.find("<", true)`, so the `***` separator line is skipped silently and never seen as a line.
- `Felix/TabbedTextImporter.cpp`: `add_record` returns early when `items.size() < 2`.
- `Felix/memory_local.cpp`: `memory_local::load` reads B's header (`load_header_raw_text`), sets created-on from B's file (`detect_date_created`) and finally always calls `set_location(file_name)`. That last call is the root cause of #19.
- `Felix/MemoryWindowFrame.cpp`: `load_felix_memory` (~3895).
- `Felix/GlossaryWindowFrame.cpp`: `load` (~560). It never marks the merged glossary dirty, and on `success == false` it removes `mem` from the model even on the MERGE branch, which would drop A.
- `Felix/CommonWindowFunctionality.cpp`: `save_memory` (~484) swallows `CException` and returns. `get_save_destination` (~541) uses `get_first_memory()->get_fullpath()` and the other window type's history location.
- `Felix/file_dialog.h`: `file_save_dialog::set_last_save` (~146), `save_file` (~232).
- `memory_model::add_memory` pushes to the front, so `get_first_memory()` is the most recently added memory. The merge target is that memory, the one the Merge dialog names.

## Tasks

| ID | Task file | Outcome | Depends on | Size, tier | Status |
|---|---|---|---|---|---|
| 01 | [01-multiterm-55-notes.md](01-multiterm-55-notes.md) | #27: Multiterm 5.5 import keeps each record's Notes on that record; export → import round trip; baseline test run | none | S; sonnet, routine | done (fa46135) |
| 02 | [02-tabbed-import-skipped-lines.md](02-tabbed-import-skipped-lines.md) | #36: count lines without a tab and report them (string 504) | none | XS; sonnet, routine (encoding care in .rc) | done (6606ee3) |
| 03 | [03-open-with-merge-identity.md](03-open-with-merge-identity.md) | #19: Open with Merge merges into A for memories and glossaries (C3, string 505) | none (run after 02: both edit the .rc files and `GlossaryWindowFrame.cpp`) | M; **opus, judgment-heavy** (data-loss path, two frames, failure handling) | done (8637350) |
| 04 | [04-save-as-failure-keeps-name.md](04-save-as-failure-keeps-name.md) | #31: a failed save leaves the name, path and creator unchanged (C4, C5) | none (run after 03: both edit `CommonWindowFunctionality.*`) | S; sonnet, moderate | done (fb62350) |
| 05 | [05-save-all-default-name.md](05-save-all-default-name.md) | #32: Save dialog pre-fills the saved memory's own name (empty for new) and its own type's folder; no `Path.h:463` assertion (C6, C7); full regression | 04 (C4 `save_memory` returns bool) | S; sonnet, moderate | done (cd3542c); scope added `LetUserSaveMemory` failure handling (orchestrator decision from the step 04 review) |

## Execution order
01, 02, 03, 04, 05, in sequence, in the one worktree. 01 and 02 touch disjoint files and could run in parallel, but they share the worktree and the build output, so don't. #19 (step 03) has its own step and its own commit, so it can be reviewed and reverted alone. Integration checkpoints: the full `run-test-suites.ps1` run passes after 03 and again after 05 (the final regression). Step 01 records the baseline in [log.md](log.md).

## Requirement mapping
| Requirement | Step |
|---|---|
| #27: Notes stay on their record; last record flushed at EOF; Notes-after-terms test; export → import round trip from the issue | 01 |
| #36: "Loaded N records; skipped M lines without a tab" | 02 |
| #19 / Decision 1, memories: A keeps its name and path, Save writes A's file, B's file unchanged | 03 |
| #19 / Decision 1, glossaries (same rule) | 03 |
| #31: rename only after the write succeeds | 04 |
| #32: never-saved memory gets an empty default name, not another memory's | 05 |
| #43 (part): `common/Path.h:463` `RemoveFileSpec` assertion on saving a never-saved memory and on Save Preferences | 05 |
| Exit criteria of the release plan: each issue closed with a test or a recorded QA check; all unit tests pass in Testing | every step's tests; full run in 03 and 05 |
| QA cases to re-run at release (MEM-002/003/004/019, GLS-002/007/010) | deferred to release QA; each step lists its case |

## Overall completion criteria
All five steps done. `tools\run-test-suites.ps1` passes every suite in `Testing|Win32`, with the new cases added to the baseline from step 01. `Felix\Felix.vcxproj` also builds `Unicode_Debug|Win32`, and both language DLLs build. Strings 504 and 505 are in `resource.h`, `FelixENG.rc` and `FelixJPN.rc` (cp932 intact). Each issue has its own commit. Nothing pushed. Manual checks in the real UI are recorded as deferred to QA.

## Open questions (none blocking)
Each has a recommendation, and the plan proceeds on it (D1–D4 above). The orchestrator may overrule any of them before the step that uses it.
1. #19: does A also keep its header (creator, client, languages, created date), or does B's header win as today? **Recommend: A keeps it** (D1). This follows from "merge into A". Step 03.
2. #27: should a Notes value of `-` import as an empty context? **Recommend: yes** (D2). Felix writes `-` for an empty context, so without this a round trip turns empty contexts into `-`. Step 01.
3. #32: empty default name or `New N`? **Recommend: empty** (D3). It doesn't depend on E's `New N` work, and it is what the issue asks for ("empty or neutral"). Step 05.
4. #32: also fix the swapped start folders in `get_save_destination` (memory Save uses the last glossary folder, and the reverse)? **Recommend: yes**. It is the same dialog and a one-line change, inside "default name". Step 05.

## Instructions for implementers
Update the step's row in the Tasks table here (status and commit hashes). Record evidence, deviations and blockers in the task file's Execution record. Put anything that accumulates across steps (baseline counts, environment findings, review records) in [log.md](log.md). Keep this index short.
