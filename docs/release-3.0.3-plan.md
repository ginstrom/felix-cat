# Felix 3.0.3 release plan

Status: scope and decisions approved, 2026-11-30. #73 must be fixed; its design was approved the same day. Base: `origin/main` at d6bb737, which is v3.0.2 plus documentation commits. 60 issues were open when the scope was approved.

**Changed 2026-12-01, with approval:** six older bugs (#120–#125) were found or confirmed during workstream A and filed that day. **#125** was added to workstream E. **#120, #121 and #122** were added to the new workstream H. **#123** is investigated first, in H. **#124** is deferred. The choices for #120–#124 come from reading the code on `main` (de2d206) and the workstream A branch. No fixes have been tried. The issues say what has been tested.

Code notes marked **Checked** come from reading the source at d6bb737. Nothing was built or run to choose the original issues. #125 was reproduced in 3.0.2 before it was added, and its code was read at de2d206. The released 3.0.1 and 3.0.2 were later compared for #73 (see workstream G). Other causes and fixes come from the issues and still need confirming.

## Goal

3.0.3 is a bug-fix release about **keeping data intact and making Felix do what it says**. It fixes locked memories that can be changed, record IDs that change, Undo and Trim Spaces losing records, formatting that spreads from one edited record to the next, imports and exports that lose or mislabel data, two scripting bugs, and wrong labels. It has no new features.

| | Issues |
|---|---|
| Fix in full | 20 code issues (9 of them P2), including #73, which 3.0.3 must fix, and #120, #121, #122 and #125, which were added on 2026-12-01 |
| Fix in part, issue stays open | 4 (#77, #80, #94, #28; the first two are P2). #28 can close if its retest passes |
| Manual text | 4 |
| Investigate first | 2 (#79 and #123, both P2, up to a day each) |
| Deferred | 36 (4 of them P2) |

## What counts as a patch change

Every bug fix changes what a user sees, so "no behavior changes" needs a working rule. An issue qualifies for 3.0.3 only if **all** of these are true:

1. It restores behavior that the manual, the interface or the code clearly intends, or corrects text. If it isn't clear whether the code or the manual is right, it waits.
2. It adds no command, option or prompt to normal use, and doesn't change defaults, shortcuts or matching scores. An error message in place of bad output is allowed.
3. File formats, settings locations, and COM method signatures and error codes stay the same. Existing files and scripts that use the documented API keep working.
4. The fix is small and can be tested. If the cause isn't known, it gets an investigation, not a promised fix.

Features and design decisions go to 3.1.0. Bugs that only need more investigation can go in a later 3.0.x release.

## Scope at a glance

Size: XS = a few lines plus a test; S = under a day; M = one to two days. Sizes are estimates.

| # | Pri | Issue | Size | Workstream |
|---|---|---|---|---|
| 83 | P2 | Locked memory: Edit adds a duplicate, Delete falsely reports success | M | A |
| 75 | P2 | Updating a record changes its ID, so the next update adds a duplicate | M | A |
| 108 | P3 | Save As on a locked memory keeps the old creator and writes a wrong record count | S | A |
| 78 | P2 | Tab-delimited import keeps the byte order mark, so the first term never matches | XS | B |
| 84 | P2 | TMX export drops tabs | XS | B |
| 77 | P2 | Trados export writes empty codes for typed languages (**part**) | S, with #70 | B |
| 70 | – | Multiterm 5.5 export writes blank tags for typed languages | S, with #77 | B |
| 72 | – | Empty Multiterm 5.5 file shows a raw exception | XS | B |
| 112 | P3 | Multiterm 5.5 import lists `***` as a language | XS | B |
| 76 | P2 | `ActiveMemory` and `ActiveGlossary` return an empty object | S | C |
| 114 | P2 | Reading `Records` again during a For Each loop can crash Felix (seen only in Debug) | S | C |
| 80 | P2 | PowerPoint: Set and Get and Next labels are swapped (**part**) | XS | D |
| 105 | P3 | PowerPoint: `To Review Mode` stays in English | S | D |
| 94 | P3 | Word: Reflect Trans Edits error names another command (**part**) | XS | D |
| 41 | P3 | Two remaining text errors | XS | D |
| 125 | P2 | Edit Record carries bold and italic over to the next record | S | E |
| 111 | P3 | Replace page: Find skips matches after the last one | S | E |
| 102 | P3 | 100 can't be typed in Minimum fuzzy score | XS | E |
| 74 | – | "The glossary is empty" appears only when no glossary is open | XS | E |
| 28 | P3 | Slow Debug builds, and a repeated registry read (**part**) | XS | E |
| 104, 113, 115, 116 | P3 | Manual text corrections | S | F |
| 73 | – | Word: Get across two table cells damages both (**required for 3.0.3**) | S–M | G |
| 79 | P2 | PowerPoint: Review Mode fails after the first window closes | investigate | G |
| 122 | P2 | Undo and Trim Spaces can lose records | S | H |
| 120 | P2 | Saving search results can change record IDs, even in locked memories | XS–S | H |
| 121 | P3 | Replace, and editing a blank glossary record, store ID 0 | S | H |
| 123 | P2 | Edit Mode in review uses the wrong record | investigate | H |

## Decisions (approved 2026-11-30)

All five recommendations below were approved as written.

1. **#84: which characters should TMX export keep?** Decision: **keep tabs, and also remove U+0014–U+001F, which XML 1.0 doesn't allow. Keep removing line breaks (LF and CR).** The issue proposes keeping line breaks too, but that would change the layout of exported segments and isn't part of the reported bug. An existing test, `cleanUpForTmx`, expects tabs to be removed, so **this fix deliberately reverses tested behavior**.
2. **#70 and #77: what happens when someone types a language?** Decision: **accept a name that matches the list, ignoring case. Otherwise, show a message and keep the dialog open.** Typed text currently produces a broken file. Accepting names that aren't in the list would be a new feature.
3. **#74: change the message or the behavior?** Decision: **change the message to "No glossary is open"** (and the Japanese text). Saving an empty glossary keeps working.
4. **#76: what should a script get when nothing is loaded?** Decision: **the same blank object as today**, not a new error.
5. **#73: what if it's a regression?** Decision: **if 3.0.2 made it worse than 3.0.1, 3.0.3 doesn't ship without a fix.** If 3.0.1 does the same thing, defer it: refusing the selection or handling each cell separately is a design choice. **Applied 2026-11-30: a fix is required.** Get does the same damage in both versions, but with the issue's steps only 3.0.2 finds a match and damages the cells. The design in workstream G was approved the same day.

## Workstreams

Use one PR per workstream, with a feature doc, a plan folder and unit tests, as for 3.0.2. The #73 comparison is done. Its fix must be in the release. A to F can run in parallel, with the limits below. H starts after A and C are merged, but the #123 test in 3.0.2 can be done at any time.

- A, C, E and H share some Felix source files. **Merge them in the order A, C, H, E, and rebase each one onto those before it.** H builds on A's changes to record IDs and Undo. H and E both change Replace in `SearchWindow.cpp`, for #121 and #111. Leave A's reviewed commits as they are.
- D and G may both edit `WordController.cpp` and PowerPoint's `Connect.cpp`. **Do the #73 fix first and build D on top of it.** Build any #79 fix on top of D. The #73 fix also needs its own range of string IDs.
- B, D and E edit resource files, and H may too. Give each one its own range of string IDs. Keep each `.rc` file's existing encoding: several contain Japanese text that isn't UTF-8.

### A. Locked memories and record IDs

- **#83: locked memories can be changed.** `memory_local::replace` ignores the failed `erase` and adds the new record anyway. `ViewState::erase_from_memory` also ignores the result.
  - **Fix:** make `replace` do nothing when the memory is locked. In every Edit and Delete path, check the lock before changing anything, show `IDS_MEMORY_LOCKED` instead of a success message, and leave the displayed match alone. `replace` is called from the match, concordance, initial, new-record and review views, so fixing only the match view isn't enough. Check both windows.
  - **Checked, not in the issue:** `add_by_id` ignores the failed `erase`, then changes the stored record directly, so **it can change a locked record**. `MemoryWindowFrame::correct_trans` follows the same pattern in three places. Check the lock before changing the record in all four.
  - **Unchanged:** COM `AddRecord` and `RemoveRecord` still return success on a locked memory (#89).
  - **Tests:** in a locked memory, Edit, Delete, `add_by_id` and Correct leave the count, text and ID unchanged, and no success message appears. The same actions still work when it's unlocked.
- **#75: updates change the record ID.** `erase` leaves the ID in `m_ids`, so adding the record back gives it a new one. The Excel result in the issue's comment fits the same pattern in `correct_trans`.
  - **Fix:** add one update function that keeps the ID, and use it for `add_by_id` and `correct_trans`.
  - **Checked: don't use the issue's suggestion to free the ID in `erase`.** `get_next_id` could then give a deleted record's ID to a new record, and a script holding the old ID would update the wrong one. `replace` doesn't put an ID back in `m_ids` either, so an ID still in use could be given out again.
  - **Unchanged:** an unknown ID still adds a record.
  - **Tests:** update the same record twice through `add_by_id`, COM and each `correct_trans` path; the count and ID stay the same. Delete the newest record and add another; the old ID isn't reused. Also cover an update whose new text matches another record.
- **#108: Save As on a locked memory.** `LOCK_PROTECT` blocks Felix's own updates to the creator and record count.
  - **Fix:** let only the save code update those two values while the memory is locked. Other changes stay blocked. If Save As fails, restore the old creator even though the memory is locked.
  - **Tests:** check the creator, lock and `num_records` after a locked save, an unlocked save and a failed save. Save over the same name too: the creator must not change. Check that files already saved with a count of `4294967295` still open.
  - **Not included:** who is allowed to unlock a memory (#107).

### B. Import and export

- **#78: byte order mark.** Remove one U+FEFF from the start of the converted text in `CTabbedTextImporter`, for both UTF-8 and UTF-16. Leave any others alone. Existing `.fgloss` files aren't repaired, so the release notes should tell users to re-import the file or fix the first term. **Tests:** UTF-8 and UTF-16 files with and without a byte order mark, including a lookup of the first term.
- **#84: tabs in TMX.** Change `CTMXWriter::cleanUpForTMX` as in decision 1, and update the `cleanUpForTmx` test. **Tests:** tabs survive a TMX export and import; LF, CR and forbidden control characters are still removed.
- **#70 and #77 (part): typed language names.** **Checked:** both exports get their languages from `CExportDialog`. `get_combo_sel` reads the selected list item, so typed text with no selection comes back empty, and `m_languages[...]` then returns an empty code.
  - **Fix:** apply decision 2 in the dialog, without adding unknown names to `m_languages`. This confirms the cause suggested in #70. **Checked:** TMX export and both Multiterm exports use this dialog too, so the fix covers all of them.
  - **Tests:** a listed name, the same name typed in another case, an unknown name and an empty box, for both languages. Check the Trados, TMX, Multiterm 5.5 and Multiterm 6.0 output.
  - **Stays open in #77:** valid Trados exports that re-import 0 records (cause unknown), the garbled font names, and the memory being renamed after export. **Keep #77 open, or move these to a new issue before closing it.** The release notes must not say that Trados files now round-trip.
- **#72: empty Multiterm file.** Check for a zero-byte file before mapping it, and show the existing `IDS_CORRUPT_FILE` message. Do the same for Multiterm 6.0. Check the TMX and Trados importers, but file a separate issue if either needs more than the same check. **Tests:** zero-byte 5.5 and 6.0 files.
- **#112: `***` listed as a language.** **Checked:** the import uses `next_is_record_separator`, but the code that builds the language list doesn't. Use the same check there, and move that code into a function that can be tested without the dialog. **Tests:** files with and without a final `***`.

### C. Scripting (COM)

Both fixes keep the current interfaces. Merge them together, because both change how COM objects are returned.

- **#76: active memory and glossary.** Nothing connects these objects to the loaded memory or glossary. Return a new wrapper connected to the first one on each read, so a script's earlier reference doesn't switch to a different memory.
  - **Checked:** `get_first_memory()` **creates** a memory when none is loaded. Check `empty()` first, so reading the property never adds one (decision 4).
  - **Tests:** with a memory and a glossary loaded, check the record counts and `IsMemory`. With nothing loaded, reading either property adds nothing. After the first memory changes, an earlier reference still points to the old one.
  - **Release note:** scripts that write through `ActiveMemory` will now change the loaded memory, as documented.
- **#114: crash while looping over records.** **Checked:** `get_Records` clears and refills the same collection on each read, and the loop uses that collection directly. Return a new `CRecords` each time, so reading it again can't affect a running loop. **Tests:** start a loop, read `Records` again and finish the loop, for both a memory and a glossary. Repeat the issue's script in Debug and Release.
  - `CMemories::load_memories` also refills a collection. Test it the same way, and file a separate issue if it fails.

### D. Office add-in text

These are text changes only. The commands stay the same.

- **#80 (part): swapped labels.** In `Connect.cpp`, swap the two assignments back in `set_english_trans_menu_text()` and `set_english_review_menu_text()`.
  - **Checked: the issue's other suggestion wouldn't add the Review Mode names.** `set_english_review_menu_text()` also loads the Translation Mode labels.
  - **Stays open in #80:** the Review Mode names. Restore does nothing yet (#81), so the menu shouldn't offer it. Do both in 3.1.0.
- **#105: mode menu item.** Set its caption and tooltip from the current mode and language when the menu is created, and after every mode or language change. This also fixes the `To Review Mode` label in #80.
  - **Checked:** four checks in the mode-switch code compare the saved language with `LANG_JAPANESE`, but the add-in saves `PREF_LANG_JAPANESE`. Fix all four, or switching modes will put the menu back into English.
  - **Tests (#80 and #105):** check each label and the command it runs, in both languages and both modes, at startup and after a mode switch, a language change and Preferences › OK. Unit-test the choice of label if it can be separated from Office.
- **#94 (part): wrong command in the error.** Give Reflect Trans Edits its own error text when `OnAutoTransFuzzyAction` runs it. **Stays open:** whether to disable translation history while it's unavailable (#14), and the error on Get.
- **#41: last two text errors.** Change `GLOSARY TRANSLATION` to `GLOSSARY TRANSLATION` (`FelixENG.rc`). Change the PowerPoint error title `Abbreviations Error` to `Shortcuts Error`, but only for the Keyboard Shortcuts command. The issue's original six items were fixed in 3.0.2.

### E. Felix fixes

- **#125: formatting carried over by Edit Record (added 2026-12-01).** After a formatted record has been opened, even if the user then clicks Cancel, the next plain record opens with that formatting. Clicking OK saves it, even in fields the user didn't change. Editing formatted records in a row adds another set of tags each time.
  - **Reproduced** in the installed 3.0.2: in the glossary window, and with Cancel in the memory window. The glossary steps gave the same results in the workstream A build. The editor code is the same in v3.0.2 and `main` at de2d206, so workstream A didn't cause this.
  - **Confirm the cause first.** From the code, `CSourceAndHtmlEdit::SetText` uses `pasteHTML` to replace the old text, which probably leaves the old tags around the new text. The editor's HTML hasn't been inspected. If the cause is different, or the fix isn't small, move #125 to a later release (rule 4).
  - **Fix (not tested):** in `SetText`, replace everything in the editor's body, as `load_source_into_html` does with `put_inner_html`. Do this for empty text too. Check the cursor position, Undo, and switching between the Editor and Source tabs. Register Glossary Entries also uses `SetText`, so check that too.
  - **Unchanged:** formatting that belongs to the record, and records already saved with extra formatting. The fix doesn't repair them.
  - **Tests:** write the failing test first. `SetText` does nothing in `UNIT_TEST` builds, so either use a real HTML editor control or put the code that replaces the body behind an interface. If it's behind an interface, the test with a fake won't show that the real editor drops the old tags, so the checks in the app are also needed. Load formatted, then plain text; formatted text three times; and formatted, then empty, then plain text. Only the current text's own tags may be left.
  - **Checks in the app:** test OK and Cancel in both windows, including OK without any changes. Also test Add, the context field, other formatting such as colors and fonts, Register Glossary Entries, and saving and reopening.
- **#111: Find and Replace on the Replace page.** After the last match, `m_current_match` goes back to 0 and is then increased, so the next Find skips the first match.
  - **Checked, not in the issue; not reproduced.** From the code, the Replace button has two more serious problems:
    - **Replace does nothing on the last match, or on the only one.** Find has already moved `m_current_match` past it, so `handle_replace_replace` stops early.
    - **Replace can skip a match.** If the replaced record no longer matches, the list gets shorter but the position still moves forward. With three matches, replacing the first one would show the third.
  - **Before fixing:** reproduce both problems and add them to #111. If confirmed, consider raising it to P2.
  - **Fix:** keep the displayed match separate from the next position. Past the end, say so, and make the next Find show the first match. Replace must change exactly the record on screen. Replace All doesn't change.
  - **Tests:** one, two and three matches; records that still match after Replace and records that don't; Replace on the first and last match; a rejected value; and Replace when no match is shown, which must change nothing.
- **#102: Minimum fuzzy score.** Add `ES_AUTOHSCROLL` to the box in both languages. Check Minimum Match Score too, and change it only if it has the same problem. Test typing 100 and saving it, in both languages, at 100% and 150% display scale.
- **#74: empty glossary message.** Change the English and Japanese text as in decision 3. Keep the check and the string ID, and test that an open but empty glossary can still be saved.
- **#28 (part): slow Debug builds.** The 3.0.2 investigation moved both of these follow-ups to 3.0.3:
  - In `CLeakChecker`, replace `_CRTDBG_CHECK_ALWAYS_DF` with `_CRTDBG_CHECK_EVERY_1024_DF`. Keep the other flags. This affects only Debug builds, where heap corruption may be noticed later.
  - In `modified_by_current_user`, use the saved user name from `get_record_username()`. If it's empty, call `get_current_user()` as today. Check that a name changed in Preferences is used for the next record.
  - **Checks:** rerun the investigation's timing tests and the Debug lookup that hung in the issue. **Close #28 only if that lookup works;** its cause isn't known.

### F. Manual

These are corrections only. Check each one against the app and review the matching Japanese page. If a Japanese page needs a human translator, list it under #86 and keep the original issue open.

- **#104:** Excel's next-cell search covers the sheet's whole used area. It has no maximum number of cells.
- **#113:** list the import and export formats for memories and glossaries separately. Mention the Excel add-in's import commands.
- **#115:** describe the two missing Segmentation controls, change four pages to five, and say words are separated by spaces, not commas.
- **#116:** correct the seven Word Review Mode, FAQ and Preferences items.

### G. Word table cells and the PowerPoint investigation

- **#73: Word selection across two cells.** The comparison was to run the issue's steps on the same document in released 3.0.1 and 3.0.2. Record the lookup text, the selection, and both cells before and after Get. Also try a single cell, and a selection that includes the paragraph mark. **Checked:** the #51 change in 3.0.2 makes `write_translation` call the new `exclude_boundary_marks`, which moves the ends of the selection before writing. That makes a regression **possible, but doesn't prove it**. Use decision 5. Any fix must keep the #51 fix working.
  - **Result (2026-11-30): compared; a fix is required (decision 5).** This used the published 3.0.1 and 3.0.2 installers (SHA-256 checked) and Word 16.0.20625 on this PC. The add-in's toolbar buttons were run through COM, and selections were set through COM. The minimum score wasn't changed. Evidence: `qa-runs/3.0.3-issue-73/` (local).
    - **Get does the same damage in both versions when there is a match to insert.** It empties cell 1 and puts the translation before cell 2's text. This happened 2 of 2 times in each version with a match from cell 1 (E), and 2 of 2 with a record for the joined text (F). The #51 change to `write_translation` didn't change these results.
    - **The issue's exact steps have a worse result in 3.0.2.** In 3.0.1, the lookup text ends with a cell mark, there's no match, and Get changes nothing (A, 2 of 2; B, 1 of 1). In 3.0.2, the final mark is removed, so the lookup matches at 51% and Get damages the cells (A, 2 of 2; B, 1 of 1). The likely reason is that removing the mark raises the score above the minimum. 3.0.1 also damages the cells when the score is high enough (F: 92% in 3.0.1, 96% in 3.0.2).
    - **The #51 fix works.** With one cell or a whole paragraph selected (C and D, one run each in the final set), 3.0.1 damages the text. 3.0.2 matches at 100% and replaces only the selected text.
    - **Limits:** B didn't test a different selection, because Word expanded it to both whole cells. Mouse selection, keyboard shortcuts, other table shapes, and smart paragraph selection turned off weren't tested.
  - **Required fix (3.0.3 can't ship without it). Design approved 2026-11-30:** when the selection covers more than one table cell, don't write anything. Show a short message in Word's status bar, in English or Japanese, with no dialog. Look up and its scores don't change, so the #51 fix stays as it is. Handling each cell separately would be a new feature.
    - **Check the selection before changing anything.** Do this before `exclude_boundary_marks` runs, because it moves the ends of the selection. Count the selected cells instead of looking for cell marks in the text. Also handle selections that start or end outside the table, and don't block selections within a single cell.
    - **Checked: refusing the write isn't enough.** `write_translation` returns nothing, and `OnGetAndNextAction` ignores the result of `OnGetAction`. After a match below 100%, it calls `OnSetAction`, **which would save the selected cell text as the translation**. Make `write_translation` report whether it wrote anything, and pass that result back through Get and Restore. If nothing was written, the command must not call Set, record translation history, move the selection or look up the next segment. Always reset `m_isAndSetAction`. The two automatic translation loops that call `OnGetAction` must stop too.
    - **Covers:** Get, Get And Next, Restore, Restore And Next and all glossary entry commands, with and without formatting. `write_translation` is virtual, so update the version in `CWordControllerHtml` too. `OnMem2TransAction` has its own writer; check whether it can write to a selection across cells.
    - **Tests:** unit-test the decision to refuse and the stop-after-refusal behavior, as far as they can be separated from Word. Then rerun `issue73.ps1` in Word. A, B, E and F must leave both cells, the selection and the memory unchanged; C and D must still give their 3.0.2 results. Run Get And Next below 100% and at 100%, and check that no record is added or changed and the selection doesn't move. Also test the other commands, the Japanese message, selections across rows, merged cells, selections partly outside a table, mouse selection, and smart paragraph selection on and off.
- **#79: PowerPoint Review Mode (up to one day).** Reproduce it by closing the first window with its close button, and again through COM. Then find out which saved menu or toolbar object has stopped working. The suggested fixes haven't been tested. Include a fix only if it is small, stays within the add-in's current menu and toolbar code, and works in both languages after windows are opened and closed in different orders. Otherwise, record the findings and move #79 to a later release. It doesn't hold up 3.0.3. Don't combine it with the Excel problem in #103 unless the cause is the same.

### H. Records: Undo, saved results and IDs (added 2026-12-01)

Build this on merged A and C, and merge it before E. Start each fix with a failing test. Each fix must also be checked in Felix.

- **#122: Undo and Trim Spaces can lose records.**
  - **Incomplete backup:** if the backup stops at a record that can't be copied, Undo still uses it, and loses every record that wasn't backed up. Unit tests on the workstream A branch show this for Trim Spaces and Strip Tags. From the code, `main` does too.
  - **Trim Spaces with a complete backup (from the code, not tested):** a source or translation of only spaces becomes empty, so that record can't be added back. The memory has already been cleared, and the error isn't caught. That record and any still waiting are then missing until Undo is used. An empty source sorts first, so **that leaves the memory empty**. Saving instead of using Undo would save it like that.
  - **Fix:** finish the backup and prepare every changed record before changing or clearing the memory. If either step fails, leave the memory unchanged, and don't offer Undo or show its message.
  - **Decide before starting:** whether a record that's empty, or would become empty, stops the action or is left as it was. Whichever is chosen, no records may be lost. **Keep Strip Tags' behavior:** it drops records that become empty, as the `strip_makes_empty` test expects. Undo must still restore them.
  - **Tests:** cover both actions with an empty record first, in the middle and last. For Trim Spaces, also use a source and then a translation of only spaces. Check the records before and after Undo, and that records on screen still work. `TestUndoAfterInterruptedBackup` on the A branch currently expects one record; it must expect all three. Also check that a failed action doesn't show an Undo link.
- **#120: saving search results.** `save_results` adds the stored records themselves to a temporary memory. This can change their IDs, even in locked memories. In the unit test, one changed from 1 to 2. From the code, it also happens if the save is cancelled, and the records keep pointers to comparison settings that no longer exist.
  - **Fix:** add copies. `clone()` doesn't copy the ID, but saved files include IDs, so give each copy its original ID before adding it. If two results have the same ID, only the copy's ID may change.
  - **Tests:** check the stored records' IDs after saving and after cancelling, with the memories locked and unlocked. Check that the temporary memory contains only copies. Saved files must keep the IDs, unless two results have the same one.
- **#121: ID 0.** `replace()` doesn't check the new record's ID. Search Replace gives it a clone, which has no ID. Editing a blank glossary record gives it a new record with ID 0. Both were seen in the workstream A build.
  - **Fix:** Search Replace keeps the record's ID. A new ID wouldn't be enough, because scripts may still use the old one. In `replace()`, give a record an unused ID only if it has none, and add that ID to `m_ids`. Keep any ID it already has. Don't change `clone()`: it has many other callers.
  - **Tests:** use Replace and Replace All, then call `ReflectChanges` with the same ID. There must still be one record. Give `replace()` a record with no ID, then add another record; their IDs must be different. IDs must stay the same in ordinary edits in each view. Also check that a deleted record's ID isn't reused (#75).
  - **Not included:** Replace doing nothing on the only or last match. That's part of #111, in E.
- **#123: Edit Mode in review (investigate for up to a day).** On the workstream A branch, turning on Edit Mode in review showed the last lookup instead of the record in review. **What happens when Edit Mode is turned off with the memory unlocked hasn't been tested.**
  - **From the code:** if there are no matches, turning it off reads the first item of an empty list. That's undefined behavior, so it could cause an error or a crash. If all matches are shown on one page, turning it on can do the same. With matches shown one at a time, the current match's text is saved to the **first** match, which may be a different one.
  - **Test first in released 3.0.2,** using only new memories and test files, and backing up the settings. Turn Edit Mode off with the memory unlocked: with no match, with one, and with several while the second one is shown. Repeat with all matches shown on one page. Record any crash, error or changed record.
  - **If it crashes or changes the wrong record,** get a decision before release. **The recommendation is to fix it in 3.0.3, even if the fix is bigger than a patch normally allows (rule 4).** Otherwise, include a fix only if it meets the rules above. If not, move #123 to a later release and list it under known issues.
  - **If fixed:** both page functions must use the record in review and update it in its own memory, whatever the lookup found. Keep the lock checks from #83. The current tests can't load the real page, so use a fake view to check which record is passed, and test the real page in Felix. Blocking Edit Mode in review would remove a feature, so it doesn't meet rule 2.

## Deferred

**3.1.0 or later: features, or changes to behavior or settings**

| # | Why it's not in 3.0.3 |
|---|---|
| 21 (P2) TMX properties and notes | **The 3.0.2 plan suggested 3.0.3.** Keeping this data through import and export is a new feature, so it needs a minor release and its own design. |
| 81 (P2) PowerPoint Restore | Restore was never written, so this means adding it or removing the command. Do it with the rest of #80. |
| 82 (P2) PowerPoint settings | Moves settings to a new registry key, so existing ones must be copied. #91 found that Felix 2.0 used `FelixPptInterface`, so check old settings there before choosing a name. |
| 65 Concordance in inactive memories | Changes search results for memories and glossaries. |
| 66 Second Felix instance | Changes how Felix starts, opens files and works with COM. |
| 88, 89 COM prompts, errors and setters | Changes when scripts see prompts and errors. Separate the manual fixes and the failed-load bug (#89 item 13) so they can be considered for a patch. |
| 96 PowerPoint glossary entry number | Entries can be numbered from 0 or 1, and with 1-based numbering, 0 means the tenth. Checking only against `NumGlossMatches` could reject valid entries, so fix it with #89 item 3. |
| 98 Multiterm Save As | Decide whether an export should change the open glossary's file. Just leaving the export out of the history would stop the glossary reloading, with no explanation. |
| 97 Grouped shapes | Look up Next would visit more text. The manual text can be fixed separately. |
| 106, 107 Menu states, unlocking | Both could be fixed in the code or the manual. #107 would also add a permission check. |
| 109 Accessible names | Worth doing, but it needs its own pass in both languages, with a screen reader. |
| 38 Old Memory Manager | OK would start adding, removing and reordering memories, and Cancel would need to undo edits. Needs a design. |
| 14, 44, 57 Python tools, Scintilla 5, cpptempl | Separate projects. #44 should still come before code signing. |

**Could go in a later 3.0.x release, after more work**

| # | Why it's not in 3.0.3 |
|---|---|
| 103 (P2) Excel with two windows | The cause of the dead Lookup button isn't known. Moving to a new ribbon interface would be too big for a patch. **This is the first one to investigate after 3.0.3.** |
| 63, 64 Match colors, formatting penalty | Neither cause is known. #64 also affects match scores. |
| 95, 100, 101 Word hyphens and fonts | #95 and #100 change the lookup text, so they can affect matches. #101 changes the formatting of inserted text. Test all three together in Word. |
| 39 MAIN glossary label | **Checked:** this isn't only a title fix. When MAIN closes, the next window takes over its functions because it's now first in the list, but `m_is_main` isn't set until another glossary window is added. That flag also decides whether the glossary history is saved for the next startup, so setting it changes more than the title. |
| 124 Undoing a delete changes record IDs | Restoring the old ID needs rules for when another record already has it, in both local and remote memories. Workstream A deliberately doesn't free deleted IDs, so that a script can't update the wrong record. List this under known issues. |
| 110 Edit Mode Find | The starting position hasn't been confirmed. Going back to the top would be new behavior. |
| 71, 90, 92 Installer and log | All three affect installing or uninstalling. Test them together on the clean VM, including silent installs and uninstalls. |
| 93 Connect dialog | Low impact: it needs a Memory Serves server, which isn't included with Felix. |
| 43 Remaining Debug assertions | Covers many separate causes. Crash #114 is in scope. |
| 42, 85, 86, 87, 91 Other manual work | Larger cleanup or translation work that can be published separately. Some #42 items need a decision on whether to change the code or the manual. The What's New update in #87 is a release step below. |

## Release steps

1. **Finish and test the #73 fix.** Merge it and the other workstreams, plus any fixes for #79 and #123. Follow the merge order under Workstreams.
2. **Change the version to 3.0.3** in the same eight files as last time: `Felix/Felix.rc`, `FelixENG.rc`, `FelixJPN.rc`, `Felix/stdafx.h`, the three add-ins' `AddIn.rc` files and `setup/FelixSetup.iss`.
3. **Write the release notes** in `setup/release-notes-3.0.3.md`. Include the notes for #76, #78 and #84. For #125, say that records already saved with extra formatting aren't repaired. Say the same for records already lost because of #122, or whose IDs were changed by #120 or #121. **Don't say that record IDs never change:** #124 isn't fixed, and workstream A's note lists other cases. Add #124 to known issues, and #123 too if it isn't fixed. Describe #77, #80, #94 and #28 as partial fixes, and list what's left under known issues. Add 3.0.1, 3.0.2 and 3.0.3 to What's New.
4. **Run all tests on the exact commit to be tagged:** Felix in `Testing|Win32`, and the Word, PowerPoint and Excel tests in `Debug|x64`. **CI only builds Felix; it doesn't run these tests.** Save the commit and results. Adding tests to CI would be useful, but is separate work. If the commit changes, run them again.
5. **Test before tagging:** test a CI installer built from that commit. On the Office PC, upgrade from 3.0.2 and check that settings are kept, then run the Office checks. On the clean VM, test install, Felix and uninstall. Repeat each fixed issue's steps, and repeat the affected ones in a Debug build to look for new assertions. Repeat the 3.0.2 checks for #51 (paragraph marks), #19 and #31 (saving), #25 and #40 (Replace), and #27 (Multiterm notes).
6. **Tag `v3.0.3` after approval.** This makes `release.yml` build the installer again and create a **draft** release.
7. **Test the draft's installer before publishing.** Check its SHA-256 and build attestation. Install that exact file on the clean VM and the Office PC, then run a short check of Felix and all three add-ins. For 3.0.2, the published installer wasn't tested. If this one fails, don't publish it. Don't move the tag either: fix the problem and decide on a new version number.
8. **Record every result** in `docs/release-3.0.3-verification.md`, including failed, partial and skipped checks. Get approval for any gaps before publishing.
9. **Publish, then check that 3.0.2's update checker offers 3.0.3.** Close only the issues that are completely fixed, with links to their PRs. On the partly fixed ones, comment on what's left.

This release is unsigned, like 3.0.2. The winget submission stays on hold until releases are signed.

## Exit criteria

- **#73 is fixed and has passed the Word checks in workstream G, including Get And Next leaving the memory unchanged.** The #79 and #123 results are recorded. If #123 crashes Felix or changes the wrong record, the decision about it is recorded too.
- Every code fix has an automated test where practical, **and** a recorded check in the app. If a fix in Office or a dialog can't be unit-tested, the record says why. Every manual change has been checked against the app.
- All four test programs pass on the tagged commit, and the results are saved.
- The Debug checks show no new assertions.
- Testing finds no P1 or P2 bugs that are new since 3.0.2, and no regression from 3.0.2.
- **Every older P1 or P2 bug found during testing has a recorded decision to fix or defer it.** If #123 isn't fixed, shipping without the fix must be approved before publishing.
- The exact installer being published has passed step 7.
- Any check that was skipped or only partly done has been approved **before** publishing. "No bugs found" doesn't replace a check that wasn't run.

If time runs short, cut #28, #102 and the manual changes first. Don't cut the new lock checks from #83, the ID-reuse tests from #75, the #73 fix, or the #122 fix. Move an issue out rather than releasing a partial fix that isn't listed here.
