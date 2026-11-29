# Implementation plan: 3.0.2 workstream E, Manager windows and UI text

Source design: [../../release-3.0.2-plan.md](../../release-3.0.2-plan.md), section "E. Manager windows and UI text" (approved 2026-11-29; repo commit 8b33385). Feature record (findings, decisions in force): [../../features/3.0.2-managers-ui.md](../../features/3.0.2-managers-ui.md). Branch: `fix/3.0.2-managers-ui` (base `main` 8b33385). Log: [log.md](log.md).

Purpose: fix #30 (Remove, Cancel leaves "Can't reach this page"), #37 (Glossary Manager "Load File" does nothing) and all six items of #41 (cosmetic UI text). No new features, no build or toolchain changes.

## Shared constraints (every step)
- **String resources: IDs 520-539 only.** Workstream D uses 504-519 in parallel and B uses 500-503. This plan uses 520 and 521 (below); 522-539 stay free. Add each ID to `Felix/resource.h` (`#define IDS_... <n>`, CRLF), and the text to **both** `Felix/FelixENG.rc` and `Felix/FelixJPN.rc` (STRINGTABLE). Every English text change needs its Japanese counterpart checked and changed in the same step.
- **`.rc` encoding.** `Felix/FelixENG.rc` and `Felix/FelixJPN.rc` are code page 932 (Shift-JIS) with CRLF line endings; `resource.h` is CRLF. Edit them byte-exact (Git Bash: `perl -0pi` with raw I/O and `binmode`, or .NET `ReadAllBytes`/`WriteAllBytes` with encoding 932); never save as UTF-8, never convert line endings. After each edit, `git diff --stat` must show only the intended lines, and `git diff --text` must show no unrelated hunks. Check a Japanese string by decoding: `iconv -f cp932 -t utf-8 Felix/FelixJPN.rc | grep -n IDS_NAME`.
- **Language DLLs.** Strings load from the language DLLs, so after any `.rc` or `resource.h` change: build `Felix/EngResource/Felix English.vcxproj` and `Felix/JpnResource/Felix Japanese.vcxproj` (`Unicode_Debug|Win32`) and copy the resulting DLLs to `Felix\Testing\lang\` **before** running tests. Find the DLL names in the vcxproj output; record the exact copy commands in the log.
- **Build and tests** (Boost.Test, test first: write the failing test, see it fail, then implement). Run MSBuild from PowerShell or with the full path:
  ```
  "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" Felix\Felix.vcxproj /p:Configuration=Testing /p:Platform=Win32
  powershell -ExecutionPolicy Bypass -File tools\run-test-suites.ps1            (all suites)
  powershell -ExecutionPolicy Bypass -File tools\run-test-suites.ps1 -Only <suite>[,<suite>]
  ```
  (Git Bash mangles `/p:` arguments; use PowerShell for MSBuild.) Python is not installed, so `runlog` is unavailable: run commands directly and record the exact command and result in the task file's execution record. After a change to a shared header, build with `/t:Rebuild`.
- **Testing config defines `UNIT_TEST` and `DEBUG`; `Unicode_Debug` defines neither.** Code under `#ifdef DEBUG` or `#ifndef UNIT_TEST` is not exercised by the unit tests. Say so in the record when a change lives there, and leave it to live QA.
- Source files are UTF-8 with BOM unless they are the `.rc` files above (BUILDING.md "Source file encoding"). Do not push, open PRs or comment on GitHub issues. Live GUI checks are QA's: record "deferred to QA".
- Commit per step. End each commit message with `Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>` unless the executing role's brief names another line.

## Contracts (fixed here; task files copy them unchanged)

| # | Contract | Produced by | Consumed by |
|---|---|---|---|
| C1 | New string `IDS_NEW_NUMBERED` = **520**: EN `"New %1"`, JP `"新規 %1"` (JP file is cp932; `IDS_NEW` is `"新規"` in JP). Formatted with `CString::FormatMessage`, argument 1 = the 1-based number as a string. | 01 | 01 |
| C2 | New string `IDS_UPDATED_ENTRY` = **521**: EN `"Updated entry."`, JP `"エントリを更新しました。"`. Shown through `user_feedback(IDS_UPDATED_ENTRY)` on the replace (edit) branch only. | 02 | 02 |
| C3 | `CManagerWindow::get_save_prompt` becomes `CString get_save_prompt(mem_engine::memory_pointer mem, bool is_memory)` (declaration in `Felix/ManagerWindow.h`, ~line 103). The first format argument of `IDS_PROMPT_SAVE_MODIFIED` is `IDS_MEMORY` when `is_memory`, else `IDS_GLOSSARY`. The only caller is `nav_remove`. | 01 | 01 |
| C4 | Cancel contract for the HTML manager handlers: a handler that handles a link and decides to stay on the current page returns `true` (from `OnBeforeNavigate2`: cancel navigation). Applies to `nav_remove` (Cancel at the prompt, and Cancel at the Save dialog) and `remove_all` (Cancel at any prompt). | 01 | 01 |
| C5 | Add-in caption spelling: the text `Switch Menu to Japanese` (accelerator `S&witch`), and shortcut labels written `Alt + X` (not `ALT + X`). | 03 | 03 |

## Tasks

| ID | Task file | Outcome | Depends on | Size | Status |
|---|---|---|---|---|---|
| 01 | [01-manager-windows.md](01-manager-windows.md) | #30 and #37 fixed in `ManagerWindow.cpp`; #41 items 3 and 5 (Glossary wording in Remove prompt, `New N` in the manager list); "Glosary" typo in manager templates; tests and baseline | none | M, moderate (#37 needs diagnosis) | done (906e946) |
| 02 | [02-glossary-window-text.md](02-glossary-window-text.md) | #41 items 2, 4 and 6: glossary menu wording EN/JP, "Updated entry." status after Edit, no format prompt on Save All for a new glossary | 01 (shares `resource.h`/`.rc` edits; run after it) | S-M, moderate | done (680ecb4) |
| 03 | [03-office-addin-labels.md](03-office-addin-labels.md) | #41 item 1: "Swith" fixed in PowerPoint and Word; shortcut label spelling made consistent; final regression for the workstream | none (final regression needs 01, 02) | S, easy | done (02b9143) |

## Execution order
01, 02, 03 sequentially. 01 and 02 both edit `Felix/resource.h`, `FelixENG.rc` and `FelixJPN.rc` (different IDs), so do not run them in parallel. 03 touches only the add-in projects and could run alongside 01 or 02; its final regression step runs last. Integration checkpoint after 02: Felix builds `Testing|Win32`, language DLLs rebuilt and copied, all suites run with no new failures.

## Requirement mapping (release plan section E)

| Requirement | Step |
|---|---|
| #30 Cancel re-renders the manager list, Memory and Glossary Manager | 01 |
| #37 Wire up the Glossary Manager "Load File"; check the Memory Manager's link | 01 |
| #41 "Swith" and shortcut labels (PowerPoint; also Word) | 03 |
| #41 Glossary wording in Glossary window menus (EN and JP) | 02 |
| #41 "The Glossary file [...]" in Remove | 01 |
| #41 "Updated entry." status after Edit | 02 |
| #41 distinct `New N` names in the manager (D owns the Save All default file name) | 01 |
| #41 no format prompt on Save All for a new glossary | 02 |

## Boundary with workstream D (#32)
D owns the Save All default file name: `CCommonWindowFunctionality::save_all_memories`, the Save dialog's suggested name and the `CPath::RemoveFileSpec` assertion. E owns the name **shown in the manager list** (`ManagerView.cpp`) and the Remove prompt. Step 02 changes only `GlossaryWindowFrame::do_save` (and its callers' behavior for a new glossary), not the file-name logic. Expect a textual merge conflict only in `resource.h`, `FelixENG.rc` and `FelixJPN.rc` (adjacent additions); resolve by keeping both sets of IDs.

## Overall completion criteria
All three steps done; Felix builds `Testing|Win32` and the suites show no new failures against the `log.md` baseline; language DLLs rebuilt and copied; Word and PowerPoint add-ins build and their test programs pass; every changed English string has its Japanese counterpart checked; each step is its own commit; nothing pushed. Live QA checks listed in the feature record are QA's.

## Blockers and open questions
None blocking. For the orchestrator (recommendations in brackets):
1. **`New N` numbering** (#41-5): positional and always numbered ("New 1" even when there is only one unsaved memory). [Accept. A stable per-session number would need new state on the memory; not worth it for a cosmetic fix.]
2. **#37 root cause is unknown** (the `DEBUG` guard in `nav_load` is not defined in `Unicode_Debug`). Step 01 must reproduce it in a real build first. If the reproduction needs a GUI session the engineer cannot drive, the step records the code-level hypothesis it fixed and marks the live confirmation "deferred to QA". [Accept; ask QA to confirm Load File in both managers.]
3. **Word also has "Swith"** (`AddIn.rc`), which the issue says it does not. Step 03 fixes it too. [Accept.]

## Instructions for implementers
Update the step's row in the Tasks table (status and commit hashes) here. Record evidence, deviations and blockers in the task file's Execution record. Put anything that accumulates across steps (baseline counts, DLL copy commands, environment notes) in [log.md](log.md).
