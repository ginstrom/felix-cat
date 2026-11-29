# 02 - Glossary window text: #41 items 2, 4 and 6

Index: [index.md](index.md). Source: [release plan, section E](../../release-3.0.2-plan.md). Feature record: [../../features/3.0.2-managers-ui.md](../../features/3.0.2-managers-ui.md). Depends on: 01 (both edit `resource.h`, `FelixENG.rc`, `FelixJPN.rc`; run after 01 so the IDs and files are in a known state). Size: S-M.

## Objective
In the Glossary window: the Edit menu says Glossary, not Memory (#41-2, EN and JP); after an Edit dialog OK the status bar says the entry was updated, not "Added new entry." (#41-4, Memory and Glossary windows); File > Save All on a never-saved glossary goes straight to the Save dialog like File > Save, with no "not in Felix format" prompt (#41-6).

## Requirements (local copy)
- **#41-2:** Glossary window, Edit > Find > `Search Memory`, and Edit > `Add Entry` use Memory wording. Expected `Search Glossary` and `Add Glossary Entry`. (The opened window is correctly titled "Search Glossaries".)
- **#41-4:** Status bar after Edit dialog OK, in both windows, shows `Added new entry.` (5 of 5 edits). Expected a message about the entry being updated: `Updated entry.`
- **#41-6:** File > Save All on a never-saved glossary shows `This Glossary is not in Felix format. Do you wish to save in this format?` (Yes/No/Cancel); File > Save on the same glossary goes straight to the Save dialog. Expected no format prompt for a new glossary.
- Constraints: index "Shared constraints" (IDs 520-539; EN and JP; `.rc` byte-exact; rebuild and copy language DLLs before tests). Boundary with D: do not change `save_all_memories` or any Save dialog file-name logic (workstream D, #32).

## Existing code (inspected at 8b33385)
- Menus in `Felix/FelixENG.rc` and `Felix/FelixJPN.rc` (cp932): `IDR_GLOSSARYMENU MENU`. EN: `MENUITEM "Search &Memory\tCtrl+F", ID_EDIT_FIND` and `MENUITEM "&Add Entry\tF2", ID_EDIT_ADD` (EN lines ~132 and ~144). JP: `メモリの検索(&M)\tCtrl+F` (line ~752 when decoded) and `エントリの追加(&A)\tF2` (~764). `IDR_MAINFRAME` (the Memory window) has the same texts at EN lines ~54 and ~66 and they stay as they are. Existing glossary strings you can reuse for wording: EN `IDS_ADD_GLOSS_ENTRY "Add Glossary Entry"`, `IDS_GLOSS_SEARCH "Find Glossary Entry"`; JP `IDS_ADD_GLOSS_ENTRY "用語の追加"`. Menu items need no string ID. Toolbar/status strings `ID_EDIT_FIND "Find\nSearch the glossary"` are already glossary wording.
- Edit status: after the Edit dialog OK the replace branch calls `user_feedback(IDS_ADDED_TRANSLATION)` in `Felix/view_state_new.cpp` (~line 31, the `else` of `is_add`), `view_state_match.cpp` (~285, replace branch), `view_state_concordance.cpp` (~157 and ~248). `IDS_ADDED_TRANSLATION` (345) EN `"Added new entry."`, JP `"訳文をメモリに登録しました。"`. Add path and `IDS_ENTRY_EXISTED` stay unchanged. Tests: `Felix/view_state_concordance_test.cpp` (~163 checks the feedback id as a string), `view_state_*_test.cpp`.
- Save All: `CCommonWindowFunctionality::on_file_save_all` -> `save_all_memories()` -> `do_save(mem)` for each memory (`Felix/CommonWindowFunctionality.cpp`, ~800). `GlossaryWindowFrame::do_save` (`Felix/GlossaryWindowFrame.cpp` ~382): if the extension is not xml/`.fgloss` it calls `wants_to_save_in_native_format()` (the prompt, `IDS_QUERY_NATIVE`). A new glossary has an empty location, hence the prompt. `GlossaryWindowFrame::on_file_save` (~360) already does `if (mem->is_new()) return on_file_save_as();`. `MemoryWindowFrame::do_save` (~955) only prompts for `.txt`/`.tmx`/`.xls`, so a new memory is not affected.

## Contracts (copied from the index)
- C2: `IDS_UPDATED_ENTRY` = 521: EN `"Updated entry."`, JP `"エントリを更新しました。"`. Shown through `user_feedback(IDS_UPDATED_ENTRY)` on the replace (edit) branch only.

## Scope and implementation guidance
1. **Menus (EN and JP).** Edit only the `IDR_GLOSSARYMENU` entries. EN: `Search &Glossary\tCtrl+F` (check the `&G` accelerator does not clash with another item in the same Find popup: Quick Search `&Q`, Concordance `&C`; if it clashes pick another letter) and `&Add Glossary Entry\tF2` (check the accelerator against the Edit popup's `&Edit Entry`, `&Delete Entry`, `&Add`, `&Copy`, `C&ut`, `&Paste`, `&Replace`; `&A` stays free if no other item uses it). JP: `用語集の検索(&G)\tCtrl+F` style wording consistent with the glossary words already used in the JP file (`IDS_GLOSSARY`, `用語集の管理(&M)...` in the Tools menu, `用語の追加`); and the add item `用語の追加(&A)\tF2`. Keep the JP accelerators unique within their popups. Decode the JP file to check surrounding wording before choosing (`iconv -f cp932 -t utf-8`). Also check `ID_EDIT_ADD` status text ("新しいエントリを作成して追加します\n追加" in JP) and the glossary toolbar/accelerator tables need no change.
2. **Updated entry.** Add `IDS_UPDATED_ENTRY` (C2) to `resource.h`, `FelixENG.rc`, `FelixJPN.rc`. Test first: in `view_state_new_test`/`view_state_match_test`/`view_state_concordance_test` (find the existing cases that exercise the edit-OK handlers with `is_add` false) assert the feedback id is `IDS_UPDATED_ENTRY` on replace and still `IDS_ADDED_TRANSLATION` on add. Then change the replace branches. Check `GlossaryWindowFrame::give_added_record_feedback` and `MemoryWindowFrame` (~3370): those are add paths and stay. Search for any other `user_feedback(IDS_ADDED_TRANSLATION)` that runs after an edit (grep the other `view_state_*` and `*Gloss*` files) and apply the same rule. Japanese: the JP `IDS_ADDED_TRANSLATION` mentions "メモリ" even in the glossary window; leave it unless the add path is also reported (not in scope), but note it in the record.
3. **Save All for a new glossary.** Test first in `GlossaryWindowFrame` tests (look for an existing `GlossaryWindowFrame_test.cpp`; `on_file_save` is under `#ifndef UNIT_TEST`, so test through a small extracted helper, for example `bool GlossaryWindowFrame::needs_native_format_prompt(mem)` returning false when `mem->is_new()` or the extension is xml/`.fgloss`, and true otherwise). Change `do_save`: if `mem->is_new()`, do not prompt; reach the same Save dialog that File > Save uses (call `on_file_save_as()` as `on_file_save` does, or `save_memory(mem)` if that already shows the dialog for a new memory; read `save_memory` and `on_file_save_as` and pick the one that gives the same dialog as File > Save). Do not touch `save_all_memories` or the Save dialog's suggested file name (D). Existing behavior for a loaded `.txt`/`.xls` glossary (prompt) must not change: add a test for that.
4. **Japanese check.** Every English text change above has its JP counterpart changed or recorded as "no change needed" with the reason, in this task's record.

Exclusions: the Memory window's menus and strings; the add path's status text; Save All's file-name logic; `wants_to_save_in_native_format`'s wording.

## Verification
- Build `Testing|Win32`, rebuild and copy the language DLLs, run `tools\run-test-suites.ps1 -Only <suites for view_state and GlossaryWindowFrame>` then the full run. New tests fail before and pass after; no new failing suites versus the baseline in `log.md`.
- `git diff --stat` and `git diff --text` on the `.rc` files: only the intended lines change; decode the JP lines to confirm.
- Deferred to QA: Glossary window Edit menu wording (EN and JP UI); status bar after Edit OK in both windows; File > Save All with a new glossary opens the Save dialog with no format prompt; Save All with an imported `.txt` glossary still prompts.

## Completion criteria
- [x] Glossary menu items fixed in EN and JP; Memory window menus untouched.
- [x] `IDS_UPDATED_ENTRY` in all three files, byte-exact; tests for edit vs add feedback pass.
- [x] New-glossary Save All no longer prompts; foreign-format glossaries still prompt; tests pass.
- [x] JP counterparts recorded for each change.
- [x] One commit; index row updated; log updated.

## Execution record

Step 02, engineer (sonnet).

Changes:
- Glossary menu (`IDR_GLOSSARYMENU` only) EN: `Search &Glossary\tCtrl+F`, `&Add Glossary Entry\tF2` (accelerators `&G` and `&A` unique in their popups). JP: `用語集の検索(&G)\tCtrl+F`, `用語の追加(&A)\tF2` (matches `IDS_ADD_GLOSS_ENTRY` "用語の追加" and the existing 用語集 wording). Memory window menus untouched.
- `IDS_UPDATED_ENTRY` = 521 (C2) in `resource.h`, `FelixENG.rc` ("Updated entry."), `FelixJPN.rc` ("エントリを更新しました。"). `git diff --stat` shows only the intended lines in the three files (CRLF/cp932 preserved; JP lines decoded and checked).
- Edit feedback: `user_feedback( is_add ? IDS_ADDED_TRANSLATION : IDS_UPDATED_ENTRY )` in `ViewStateNew`, `ViewStateMatchGloss`, `ViewStateConcordanceMain`, `ViewStateConcordanceGloss`. `ViewStateMatchMain` and `ViewStateReview` already use `IDS_CORRECTED_TRANS` after an edit and are unchanged.
- Save All: new `GlossaryWindowFrame::needs_native_format_prompt(mem)` (false for a new glossary, `.xml`, `.fgloss`; true otherwise). `do_save` on a new glossary calls `save_memory_as(mem)` (the dialog File > Save reaches via `on_file_save_as`), no format prompt; foreign-format glossaries still prompt. `save_all_memories` and file-name logic untouched (D).

Tests: updated the three existing `retrieve_edit_record_listener` cases (concordance main, concordance gloss, match gloss; edit path now expects 521); new `retrieve_edit_record_replace_feedback`/`_add_feedback` in `view_state_new_test`; five `needs_native_format_prompt_*` cases in `GlossaryWindowFrame_test`. Red observed first: after the string was added and before the code change, `view_state_new_test/retrieve_edit_record_replace_feedback` and `view_state_concordance_test/retrieve_edit_record_listener` failed (the gloss match case is reported under the same name pattern; all passed after the change).

Commands and results:
- `MSBuild Felix\Felix.vcxproj /p:Configuration=Testing /p:Platform=Win32` -> success.
- Language DLLs rebuilt (`Unicode_Debug|Win32`, both vcxprojs) and copied to `Felix\Testing\lang\` (commands in log.md).
- `tools\run-test-suites.ps1` (all): 302 suites, 2384 assertions, 0 failures (baseline 2377 after step 01; +7 new).

Notes for later steps and QA:
- JP `IDS_ADDED_TRANSLATION` ("訳文をメモリに登録しました。") still says "memory" in the glossary window's add path; out of scope, unchanged.
- `do_save` for a new glossary lives outside `#ifdef UNIT_TEST` but calls UI (`save_memory_as`); only the predicate is unit tested. Deferred to QA: Edit menu wording (EN/JP), status bar after Edit OK in both windows, Save All with a new glossary opens the Save dialog with no format prompt, Save All with an imported `.txt` glossary still prompts.
