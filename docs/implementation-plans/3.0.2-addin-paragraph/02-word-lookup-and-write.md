# Step 02: Word, trim the lookup query and keep the mark when writing

Plan: [index.md](index.md). Source design: [../../release-3.0.2-plan.md](../../release-3.0.2-plan.md) section C, issue #51.

## Objective
In Word Assist, lookups, Set and Correct send the selection without trailing or leading structural marks, and Get / Restore / glossary-entry writes leave a selected ¶ or end-of-cell mark in place.

## Requirements and context
- #51 repro: memory `The blue lantern is on.` -> `La lanterne bleue est allumée.`; document `The blue lantern is on.¶Inspect the copper handle.¶`; select paragraph 1 with its ¶; Look up gives 96%, Get gives `La lanterne bleue est allumée.Inspect the copper handle.¶`. Expected: 100%, and the ¶ kept.
- Release plan C: run the lookup query through the existing trimming; in `write_translation` shrink the target range to exclude a trailing ¶ or cell mark; check the other `get_selection_text` callers (Look up Translation 1366/1370, Correct 1514) and apply the fix where it fits.
- **C1 (from step 01, copy):** `common/word_boundary_marks.h` gains `inline bool is_only_word_boundary_marks( const std::wstring &text )`: true if `text` is non-empty and every character satisfies the existing `is_word_boundary_mark`; false for the empty string and for any text with another character (including space, tab, NBSP, `<`, `>`). Does not throw. Word reports the end-of-cell mark as one character whose text is `L"\r\x07"`; that returns true.
- **C2 (copy):** Text sent to Felix from a user selection for Lookup, Look up Translation, Set and Correct is trimmed with the existing `trim_concordance_query` (HTML-aware; on PowerPoint's escaped plain text it gives the same result as `trim_plain_concordance_query`). Word uses the existing `WordController::get_concordance_query( bool as_plaintext )` (= `trim_concordance_query` of `get_selection_text`). Lookup and Look up Translation pass the trimmed text on as today, even when empty (PowerPoint already skips empty queries). Set and Correct send nothing when the trimmed text is empty, so a mark-only selection never clears or replaces a translation.
- **C3 (copy):** Before a translation or glossary entry is written over a selection: while the target range is non-empty and its last character's text satisfies `is_only_word_boundary_marks`, move its end back one character; then, while it is non-empty and its first character's text satisfies it, move its start forward one character. Then write over the shrunken range. A mark-only selection becomes an empty range at its start, so the text is inserted before the mark. Word: in `WordController::write_translation`, on the selection, before `word_writer` is constructed (covers Get, Restore and glossary entries). PowerPoint: new private `PowerPoint::TextRangePtr CPowerPointInterface::excludeBoundaryMarks( PowerPoint::TextRangePtr range )`, used by `OnGetAction` (both the plain-text and the formatted path) and `set_gloss_entry`.

## Dependencies and prerequisites
Step 01 (C1 in `common/word_boundary_marks.h`, already included by `WordController.cpp` line 33). If step 01 is not done, stop: this step does not define C1.

## Scope and implementation guidance
File: `WordAssist/WordAssist/WordController.cpp` (no BOM; keep its encoding). Line numbers are at 8b33385.
1. **Queries (C2).** Replace `get_selection_text(as_plaintext)` with `get_concordance_query(as_plaintext)` in `OnLookupAction` (727, 733, 740) and `OnLookupTransAction` (1367, 1371). In `OnSetAction` (604) and the non-history branch of `OnCorrectAction` (1515), compute the trimmed text once and skip the `app->Trans = ...` / `app->CorrectTrans(...)` call when it is empty. The doc comment on `get_concordance_query` (1663) should say it is used for lookups too; a rename is optional and must update `WordController.h` (154) and the concordance callers (805, 1412).
2. **Write (C3).** In `write_translation` (2173), before `word_writer writer( selection )`, shrink the selection. Suggested: take `MSWord::SelectionPtr` from `m_word_object.get_selection()`, loop while `End > Start` and `is_only_word_boundary_marks( BSTR2wstring( sel->Characters->Last->Text ) )`, `sel->End = sel->End - 1`; then while `End > Start` and the first character qualifies, `sel->Start = sel->Start + 1`. Re-read the selection (`WordSelection selection = m_word_object.get_selection()`) after shrinking, so `word_writer` captures the shrunken range. Use the character's text rather than offsets from `Selection.Text`: Word's end-of-cell mark is one position but two characters of text. If `End = End - 1` on a cell mark does not exclude it in practice, `MoveEnd(wdCharacter, -1)` is the alternative; note which one you used for QA.
3. `OnGetAction` and `OnRestoreAction` read `Start` before calling `write_translation` (for the fuzzy-match caret reset); leave that as is.

Exclusions: translation-history paths (`m_trans_history->method(...)`), `OnRegisterGlossAction`, Auto Translate, `OnMem2TransAction` / `OnTrans2MemAction`, the concordance actions, `CWordControllerHtml` (unused), `WordParser.cpp`.

## Verification
```powershell
$ms = "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe"
& $ms WordAssist\WordAssist\WordAssist.vcxproj /p:Configuration=Debug /p:Platform=x64 /m /v:minimal /nologo
& $ms Test_WordAssist\Test_WordAssist\Test_WordAssist.vcxproj /p:Configuration=Debug /p:Platform=x64 /m /v:minimal /nologo
Test_WordAssist\Test_WordAssist\x64\Debug\Test_WordAssist.exe --report_level=short
```
Expected: WordAssist builds (exit 0); Test_WordAssist passes with step 01's total. The changed call sites need Word, so no unit test covers them: record "live check deferred to QA (step 04)". If WordAssist's post-build re-registers the add-in, note it (QA needs the Debug build registered). Use `runlog` if it works; else record commands and exit codes.

## Completion criteria
- [x] C2 applied at the six Word call sites; Set and Correct skip an empty trimmed text.
- [x] C3 in `write_translation`, before `word_writer` is constructed.
- [x] WordAssist builds `Debug|x64`; Test_WordAssist passes; totals in log.md.
- [x] Encoding of `WordController.cpp` unchanged (`git diff` shows only intended lines).
- [x] One commit; index row updated; which shrink call was used noted for QA.

## Execution record
Engineer, 2026-11-29, worktree `.claude/worktrees/3.0.2-addin-para`, branch `fix/3.0.2-addin-paragraph`.

**Changes** (`WordAssist/WordAssist/WordController.cpp` only; `WordController.h` unchanged):
- C2: `OnLookupAction` (auto `Query`, `LookupDeferred`, fallback `fresh_app->Query`) and `OnLookupTransAction` (`LookupTrans`, `LookupTransDeferred`) now pass `get_concordance_query(as_plaintext)`. `OnSetAction` and the non-history branch of `OnCorrectAction` compute it once and skip `app->Trans = ...` / `app->CorrectTrans(...)` when it is empty. The translation-history branches are unchanged (out of scope). Doc comment on `get_concordance_query` says it serves lookups, Set and Correct; no rename.
- C3: new file-static `exclude_boundary_marks( MSWord::SelectionPtr )`, called at the top of `write_translation` before the selection is re-read and `word_writer` is constructed. **Shrink call used: `sel->End = sel->End - 1` and `sel->Start = sel->Start + 1` (property puts), not `MoveEnd`.** Each loop also stops if Word does not move the boundary (guard against an endless loop if Word snaps a selection in a table). If QA finds a trailing end-of-cell mark is still overwritten, the fallback is `sel->MoveEnd(wdCharacter, -1)` in the same loop.
- Not changed: the `OnGetAction` / `OnRestoreAction` start read before `write_translation`; exclusions as listed above.

**Verification** (Python missing, so no `runlog`; run directly from the worktree root in PowerShell):
- Baseline before changes: `Test_WordAssist.exe --report_level=short` exit 0, 184 cases / 549 assertions passed.
- `MSBuild WordAssist\WordAssist\WordAssist.vcxproj /p:Configuration=Debug /p:Platform=x64 /m /v:minimal /nologo`: exit 0, no compiler warnings. Post-build "Performing registration" printed `warning FELIXREG: Could not register WordAssist.dll with Office` (needs an Administrator prompt). QA must register this worktree's Debug `WordAssist.dll` as administrator before step 04.
- `MSBuild Test_WordAssist\Test_WordAssist\Test_WordAssist.vcxproj` (same flags): exit 0. `Test_WordAssist.exe --report_level=short`: exit 0, 184 / 549 passed (unchanged; the test program does not compile `WordController.cpp`).
- Encoding: `WordController.cpp` still has no BOM, CRLF line endings, and no bytes above 0x7F; `git diff` shows only the intended hunks.
- No unit test covers the changed call sites (COM `Selection`, no fakes): **live check deferred to QA (step 04)**. Budgets: none used beyond local builds.

**For step 04:** check Look up (100%), Get (¶ kept), Set / Correct on a mark-only selection (nothing sent), and a selected table cell (end-of-cell mark kept, no endless loop or hang).
