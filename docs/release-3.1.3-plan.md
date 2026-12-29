# Felix 3.1.3 release plan

Status: **scope approved by the user on 2026-12-28.** No fixes started yet. Base: `origin/main` at d14d7da (v3.1.2, its verification record, and the #228 fix). Upgrade and regression baseline: the published v3.1.2.

## Goal

3.1.3 is the last bug-fix release before 3.2.0. It fixes the open bugs that have a clear right answer, so that 3.2.0 can be about new features and changed behavior. It has no new features.

The patch rule from the [3.0.3 plan](release-3.0.3-plan.md#what-counts-as-a-patch-change) applies. In short: a fix restores what the manual or the interface clearly intends; it doesn't change defaults, scores, file formats or COM error codes; and it can be tested. Anything that fails the rule is listed under [Left for 3.2.0](#left-for-320).

## Scope

31 issues in eight groups, plus #228, which is already fixed on `main` but not released.

All 67 open issues were read for this plan. "Evidence" says what is known today:

- **App:** seen in Felix, Office or the installer, as recorded in the issue. The cause was also found in the code at d14d7da unless noted.
- **Code:** the cause was found in the code; nobody has seen it in the app.
- **Unclear:** the cause isn't known. Find it first.

Nothing was reproduced again for this plan.

### A. Files

| # | Issue | Evidence | What to do |
|---|---|---|---|
| 226 | Names with `&` or `<` make `.ftm` files invalid XML | App (`&`) | Write such names as CDATA; other names stay as they are. Record names in CDATA can already be read by 3.1.2. The memory's own creator (`memory_header.cpp`) has the same bug, and its reader must learn CDATA. TMX is separate: escape the names on export, including `"`, and decode them on import, which `CTag` doesn't do today |
| 218 | A glossary imported from Multiterm fails to load at the next start | Code | Mark imported glossaries and leave them out of the load history. Also catch errors per file in `GlossaryWindowFrame::load_history`: today one bad local file stops the rest from loading |
| 204 | Trados text: characters above U+7FFF. **Import only** | Code; new finding | Export writes unsigned codes, as the issue says. But import accepts only a digit after `\u`, so it can't read the signed codes (`\u-10179`) that RTF specifies. Make import read both. Export stays as it is until 3.2.0, because 3.1.2 and earlier couldn't read signed codes. The issue stays open |
| 142 | A UTF-16 tab-delimited file with no byte order mark aborts the import | Unclear | `get_textfile_encoding` needs more than 30 NULs in the first 100 bytes, which a short file can't have. Use a proportion instead. Find out why it aborts first |
| 141 | TMX export cuts text at U+0000 | Code | Remove NULs before `strip_html_symbols` reads the text as a C string |

### B. Record IDs and Undo

| # | Issue | Evidence | What to do |
|---|---|---|---|
| 124 | Undoing a delete gives records new IDs | App | One design for both: a memory remembers every ID it has given out, and Undo gives a record its own ID back unless a record in the memory has it now. The two delete actions should use `restore_record`, which must keep the ID |
| 150 | Trim Spaces, Strip Tags and Clear let a new record reuse a deleted record's ID | Code | These actions empty and refill the memory with `clear_memory`, which forgets the used IDs. Refill without forgetting them |
| 136 | Undo after Delete Search Results logs an exception if another memory was removed | App | Skip closed memories in undo, redo and the locked check, and refresh the page |
| 166 | Replace page: the first Find can say "No more matches" after the memory changes | App | Start again from the first match when the matching records change, not only when the From text or filters do |

This covers local memories only. On Memory Serves, the server gives out the IDs, so #124 stays a known issue there.

### C. Edit Mode

| # | Issue | Evidence | What to do |
|---|---|---|---|
| 127 | Saving a page with glossary rule matches adds them to the first glossary | Code | Leave rule matches out when saving. `AddRecordToList` falls back to the first memory for any memory it can't find, so check closed memories too |
| 132 | An error part way through saving search results leaves the list out of date | Code | Update the list on failure, and keep the first error |
| 134 | A QC warning on the new-entry page can change the record | Code | Escape the message in the page, and ignore the warning box when reading fields |
| 130 | A pasted copy of a whole row can be saved to the wrong record | Fake page only | Ignore a row that is inside another row |
| 110 | Find says "No more matches" right after Edit Mode is turned on | App | Start the first search at the top of the page |

### D. Word

| # | Issue | Evidence | What to do |
|---|---|---|---|
| 101 | Text after a font tag keeps the tagged font | App | The `word_writer` constructor reads the selection's formatting, then `init_state()` resets it. Swap the two and don't set an empty font name |
| 95 | A non-breaking hyphen is dropped from the lookup query | App; where it is lost is unclear | Trace it first, then send `-`. **Check records already saved from Word:** if they were stored without the hyphen or with Word's character 30, a sentence that scores 100% today could score less. If so, treat it as a scoring change and move it to 3.2.0 |

### E. Windows and managers

| # | Issue | Evidence | What to do |
|---|---|---|---|
| 38 | Old Memory Manager: OK ignores Move, Remove and Add; Cancel keeps Edit Info changes | App | Both windows ignore the result of `DoModal()` and never call `get_memories`. Apply the list on OK, and hold Edit Info changes until OK. `OnCmdAddMemory` also misspells the glossary extension (`flgoss`) |
| 39 | After the MAIN glossary closes, no window is labelled MAIN | App | Only `GlossWinCollection::add` sets MAIN, without changing the title. Set both when a window closes |
| 65 | Find Concordance skips inactive memories and glossaries | App | Remove the check in `perform_search` for local and server memories. The manual says twice that they stay searchable. See decision 2 |

### F. Dialogs and the Japanese interface

| # | Issue | Evidence | What to do |
|---|---|---|---|
| 164 | Japanese: Tools and Help are hidden in the menu overflow | App; cause unclear | Lead: the menu band isn't resized when the menu changes language |
| 167 | Add Glossary Entry stays in the old language | App | Destroy the kept editor window when the language changes, in both windows. Don't lose text if it is open |
| 93 | The Glossary window's Connect dialog says "Memory Server"; "Login required" is saved on Cancel | App | Neutral caption in both languages; save the setting on OK only |
| 178 | Typed language names stop at about 13 characters; messages are titled "Exception" | App | The language boxes lack `CBS_AUTOHSCROLL`. Give the message a proper title |
| 177 | The Memory score box cuts off the third digit at 150% | App | Widen it in both languages; check the glossary box |

### G. Scripting

| # | Issue | Evidence | What to do |
|---|---|---|---|
| 139 | Reading `App2.Memories` again inside `For Each` breaks the loop | App | Return a new collection on each read. Two tests already exist, marked as expected failures. Check `CurrentMatches`, `CurrentGlossMatches` and `CurrentMatch` for the same problem |
| 137 | `ReviewTranslation` fails until `ReflectChanges` has been called | App | `view_by_id` uses the memory ID left by the last review, which starts at 0. Use the first memory, as `add_by_id` does. Also cover a review memory that has since been closed |
| 175 | A memory created during startup gets the Windows user name | Unclear | Try the steps in the issue first. If it can't be reproduced, close it instead |

### H. Setup and logs

| # | Issue | Evidence | What to do |
|---|---|---|---|
| 71 | Uninstalling while Felix is running leaves files behind | App | Setup closes running programs, but the uninstaller doesn't check. Ask the user to close Felix; a silent uninstall must not hang |
| 90 | Clearing an add-in in setup leaves it installed and registered | App | Unregister and delete add-ins that are no longer selected |
| 92 | Installing or uninstalling replaces `felix.log` | App | Don't open `felix.log` for `/RegServer` and `/UnregServer`; use a separate setup log |
| 181 | `felix.log` says "File does not exist." twice on first start | App | Name the file, and don't log an expected missing file as an error |

### If the release has to shrink

Drop in this order: #177, #130, #141, #110, #175. Next, move all of F to 3.2.0. Keep A, B and #71/#90: they concern saved data and what is left on users' PCs.

If no failing test can be written for a fix marked **Code**, it leaves the release, as in 3.1.2. Dialog layout, setup and other parts that unit tests can't reach need a recorded failing check on 3.1.2 instead.

## Work

Eight branches from `origin/main`, one PR each. Every fix starts with a failing regression test, with Office and COM faked behind the existing interfaces.

| Branch | Issues | Main files | Size |
|---|---|---|---|
| `fix/3.1.3-files` | 226, 218, 204, 142, 141 | `data_converter.cpp`, `memory_header.cpp`, `TMXWriter.cpp`, `TMXReader.cpp`, `data_importer.cpp`, `ScintillaEdit.cpp`, `FelixModelInterface.cpp`, `GlossaryWindowFrame.cpp` | Large |
| `fix/3.1.3-records` | 124, 150, 136, 166 | `memory_local.cpp`, `action_delete_*.cpp`, `revertible_action.cpp`, `SearchWindow.cpp` | Medium |
| `fix/3.1.3-edit-mode` | 127, 132, 134, 130, 110 | `edit_page.cpp`, `ViewCollectionWalker.cpp`, `view_state_new.cpp`, `EditModeFindDlg.h` | Medium |
| `fix/3.1.3-word` | 101, 95 | `common/word_writer.cpp`, `WordAssist/WordAssist/WordParser.cpp` (the project doesn't build `common/WordParser.cpp`) | Small to medium |
| `fix/3.1.3-managers` | 38, 39, 65 | `MemoryManagerDlg.cpp`, `gloss_win_collection.cpp`, `memory_local.cpp`, `memory_remote.cpp`, both window frames | Medium |
| `fix/3.1.3-interface` | 164, 167, 93, 178, 177 | Both window frames, `ConnectionDlg.cpp`, `ImportDialog.cpp`, `FelixENG.rc`, `FelixJPN.rc` | Medium |
| `fix/3.1.3-scripting` | 139, 137, 175 | `App2.cpp`, `Memories.cpp`, `MemoryWindowFrame.cpp` | Small to medium |
| `fix/3.1.3-setup` | 71, 90, 92, 181 | `FelixSetup.iss`, `Felix.cpp`, `common/logging.cpp`, `common/config_file.cpp` | Medium |

**Order.** Start with `files` and `records`: they carry the most risk to saved data and need the most testing.

- `records` and `managers` both change `memory_local.cpp`. Merge `records` first.
- `managers`, `interface` and `scripting` all change `MemoryWindowFrame.cpp`; `files`, `managers` and `interface` all change `GlossaryWindowFrame.cpp`. Merge `files`, `managers`, `interface`, then `scripting`.
- `edit-mode`, `word` and `setup` can be merged at any time.

`FelixJPN.rc` is in code page 932. Edit it so that its encoding doesn't change.

Then, following `.claude/skills/create-felix-release/SKILL.md`:

1. Test the eight branches together on a local integration branch that is never pushed.
2. Merge the PRs one at a time, each on the user's go.
3. Set version 3.1.3 in the eight version files; write `setup/release-notes-3.1.3.md` and What's New (English and Japanese). Include #228, and take fixed known issues out of the notes. Also remove #165, which was fixed in 3.1.1 but is still listed.
4. Run the four test programs on the commit to be tagged.
5. Test the CI installer: upgrade from 3.1.2 on the Office PC, and the setup checks below on the clean VM. This release changes setup, so the VM needs more than the usual install and uninstall.
6. Tag, check the draft, write the verification record, publish and follow up on issues, each on the user's go. The release is still unsigned, so winget stays on hold.

## Acceptance checks (app)

| ID | Check |
|---|---|
| A228 | Import the Trados file from PR #229: names and dates are kept, also after saving and reopening |
| A226 | Creator `Smith & Co <x>` on a record, and as the user name for a new memory: the `.ftm` is valid XML, and the names are the same after reopening. Repeat with TMX and a `"` in the name. A 3.1.2 file with a plain `&` still opens. 3.1.2 shows a 3.1.3 file's record names correctly; note what it shows for the memory's creator |
| A218 | Import a Multiterm 6.0 file with "Load previous glossaries" on, restart: no error. With a damaged glossary in the history, the others still load |
| A204 | Import a Trados text file with signed and unsigned codes for kanji and emoji: the text is right. Felix's own export still reads back |
| A142, A141 | A short UTF-16 file with no byte order mark loads or gives a clear message. TMX export keeps the text after a NUL |
| A124, A150, A136 | Undo a single delete and Delete Search Results: the old IDs return, and `ReflectChanges` with an old ID updates that record. After Trim Spaces, a new record doesn't get a deleted ID. Undo with one memory closed: the page refreshes and nothing is logged as an exception |
| A166 | The short steps in the issue: Find shows "Match 1 of 3" |
| A127, A132, A134, A130 | Edit Mode on and off on a page with rule matches: no error and no new glossary record. A QC warning made from a term with markup doesn't change the record. Normal edits on search and glossary pages are still saved |
| A110 | Find right after turning on Edit Mode, in both windows, selects the first match; Find again goes on |
| A101, A95 | The issue's record: only `police` is in Courier New. `e‑mail` with a non-breaking hyphen scores 100% against `e-mail`, and a sentence saved from Word with 3.1.2 still scores 100% |
| A38, A39 | Move, Remove, Add and Edit Info in the old manager, with OK and with Cancel, from both windows. Removing an unsaved memory still asks to save. Close the MAIN glossary: another window shows MAIN and gets new entries |
| A65 | Concordance finds records in an inactive memory and glossary, from Felix and from Word; lookups still don't |
| A164, A167 | Switch to Japanese and back, then restart in Japanese: all six menus show, Alt+L and Alt+H work, and both Add Entry dialogs follow the language |
| A93, A178, A177 | Cancel in Connect saves nothing. A long language name can be typed; the message has a proper title. At 100% and 150%, `100` isn't cut off. Both languages |
| A139, A137, A175 | The scripts in the issues, on a fresh Felix |
| A71 | VM: uninstall with Felix open, reinstall, uninstall again: nothing is left in Program Files. Silent uninstall ends |
| A90 | VM: install all, run setup again with only Word: the other two are gone and unregistered. Add them back. A plain upgrade keeps all three. On the Office PC, Excel starts without the cleared add-in |
| A92, A181 | `felix.log` is the same after an upgrade and an uninstall. The first start has no "File does not exist." error |

**Checks for other open issues**, in the same Office session. These don't hold up the release:

- **#123 (P2):** the remaining Edit Mode checks in review: all matches on one page, full-format pages, custom templates, and saving and reopening. Close it if they pass.
- **#190:** Abbreviations with Notepad already open, in Word and PowerPoint.
- **#216:** PowerPoint Lookup and Get with all four programs open, started in the background, and with a physical mouse.

Evidence stays in `qa-runs/3.1.3-release/` (not committed).

## Alongside the release

These don't change what users install:

- **#183** (QA scripts; mergeable): merge before the app checks, and fix the outdated QA notes (#192) at the same time.
- **#187** (old site links): still open from the 3.1.2 plan, which recommended closing it. **#186** (README link): merge when convenient.
- **#91** (upgrading from 2.0): worth doing now. The manual's backup advice misses settings that the 2.0 uninstaller deletes. The manual is published from `main`, so it needn't wait. Add a line on removing a saved Memory Serves login after uninstalling (#172).
- **Issues to tidy:** #83 has only its scripting part left, which #89 covers. #94 has only translation history left, which #14 covers. Close both with a comment if the user agrees.

## Left for 3.2.0

| Issues | Why |
|---|---|
| 64, 100 | One piece of work. #100 adds font names to Word queries, which would make more matches lose points through #64. Fixing #64 changes scores |
| 83, 89, 88, 107 | Need decisions on who may unlock a memory, which errors scripts get, and which calls may show a dialog. The rest of #96 (entry numbers just outside the list) depends on #89 |
| 204 (export) | Changes the file format. By then, 3.1.3 can read the new form |
| 66 | One running Felix instead of two changes how it starts and how Office connects |
| 128, 106, 208 | Need a decision on what should happen |
| 172 | Whether uninstalling should delete saved passwords |
| 97 | Look up Next inside PowerPoint groups is an enhancement |
| 63, 109 | The colors problem has no known cause; the accessibility work needs screen-reader testing |
| 14, 145, 44, 57 | Features and library upgrades |
| 117, 191, 28, 43 | Test code and Debug builds only |
| 42, 85, 86, 87, 113, 115, 116 | Manual work that doesn't depend on a release; the Japanese pages need a translator |

## Decisions

1. **Scope:** approved on 2026-12-28, the 31 issues above.
2. **#65:** included, as part of the approved scope. The release notes must say that concordance now also finds records in inactive memories and glossaries.
3. **#218 (not confirmed separately):** build it as recommended: leave imported glossaries out of the load history. The alternative, importing them again at each start, would show the language dialog every time.
