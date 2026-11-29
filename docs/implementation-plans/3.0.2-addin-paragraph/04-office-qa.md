# Step 04: manual QA in Word and PowerPoint (needs Office)

Plan: [index.md](index.md). Source design: [../../release-3.0.2-plan.md](../../release-3.0.2-plan.md) section C, issue #51.

**Owner: QA, not an engineer step. Needs 64-bit Word and PowerPoint; cannot run in CI.** The release plan's release QA (release step 5) re-runs these "#51 Word/PowerPoint steps" on the installer build; this step runs them first on the branch's Debug build.

## Objective
Show in the real apps that a selected paragraph or end-of-cell mark no longer lowers the lookup score or gets overwritten, and that selections without marks behave as before.

## Requirements and context
- Expected behavior (C2, C3 in the index): Lookup, Look up Translation, Set and Correct ignore structural marks at either end of the selection; Set and Correct with a mark-only selection send nothing. Get, Restore and glossary entries write over the selection minus its end marks; a mark-only selection gets the text inserted before the mark.
- Word's call sites: `OnLookupAction`, `OnLookupTransAction`, `OnSetAction`, `OnCorrectAction`, `write_translation`. PowerPoint's: `OnLookupAction`, `OnLookupTransAction`, `setTransText`, `setCorrectionText`, `OnGetAction`, `set_gloss_entry`. Step 02's record says which Word shrink call was used.

## Dependencies and prerequisites
Steps 02 and 03 done. Debug `x64` WordAssist and PowerPointAssist built from this branch and registered with Office (`tools\register-felix.ps1`; check with `-Status`, BUILDING.md section 6). Registration writes to HKLM: run it from an Administrator prompt for both the Debug `WordAssist.dll` and the Debug PowerPoint add-in; the build's post-build registration fails without elevation (`warning FELIXREG`). A Felix build running, with a memory holding `The blue lantern is on.` -> `La lanterne bleue est allumée.`. Use the menu (Add-ins > Felix) as well as shortcuts. Show Word's formatting marks (¶) to see the result.

## Checks
Word (in translation mode unless noted):
1. Issue repro: document `The blue lantern is on.¶Inspect the copper handle.¶`; select paragraph 1 including its ¶ (triple-click). Look up Current Selection: Query has no trailing mark, Score 100%. Get Translation: `La lanterne bleue est allumée.¶Inspect the copper handle.¶` (two paragraphs).
2. Same without the ¶ selected: 100%, Get as before (regression).
3. Table cell holding the sentence; select the whole cell (cell mark included): 100%; Get keeps the cell and table intact.
4. Mark-only: select only an empty paragraph's ¶. Lookup sends an empty query without an error dialog; Get inserts before the ¶; Set does not replace the current translation in Felix.
5. Set with the ¶ selected: the translation stored in Felix has no trailing mark.
6. Review mode: Look up Translation and Correct with the ¶ selected; no trailing mark reaches Felix.
7. Glossary entry (Alt+1 or menu) with a word plus ¶ selected: the ¶ stays.
8. Formatted (non-plain-text) variant of Lookup and Get where the menu or shortcuts offer it.
9. Find Concordance still works as in 3.0.1.

PowerPoint:
10. Text box with two paragraphs; select paragraph 1 including its paragraph end. Lookup: 100%. Get: two paragraphs remain.
11. Same in a table cell, and in the notes page if Set uses it.
12. Mark-only selection (an empty paragraph) for Lookup, Get and Set, as in check 4.
13. Set and Correct (review mode) with the mark selected: no mark in the stored text.
14. Selection without a mark: unchanged behavior.

Word, added after the step 02 review (the shrink in `write_translation` uses `sel->End = sel->End - 1` / `sel->Start = sel->Start + 1`, and stops if Word does not move the boundary):
- W1. Fuzzy Get and Restore on a selection that starts with a ¶ (`¶Text`): the leading ¶ is kept. The caret is expected to land before the mark, because `OnGetAction` / `OnRestoreAction` read `Start` before the shrink. This is accepted; record the observed caret position.
- W2. A whole table cell selected (cell mark included): Lookup 100%, Get keeps the cell mark and the table intact, no hang.
- W3. A selection across two or more cells: Lookup and Get do not hang or raise an error dialog; record what is sent and written.
- W4. A paragraph selected by triple-click: same results as check 1.
- W5. Checks 1 and W4 with Word's "Use smart paragraph selection" (File > Options > Advanced) on, then off; record both.
- W6. If any of W1-W5 shows the mark still overwritten (Word undoing the shrink), report it as a defect; the planned fallback is `MoveEnd(wdCharacter, -1)` in the same loop.

PowerPoint, added by step 03 review:
- P1. Set after a lookup in the same text frame: text box `The blue lantern is on.` / `Inspect the copper handle.`; look up paragraph 1, then select only paragraph 2's (or an empty paragraph's) paragraph mark and Set. Nothing is sent: the translation shown in Felix is unchanged, and the text from the lookup's start through the mark is not stored. Repeat with Correct in review mode.
- P2. Selection that starts with a mark: select from paragraph 1's end mark through the end of paragraph 2, Lookup, then Get and Set. Lookup shows paragraph 2 only (100%); note where Get writes and what Set stores. The lookup start (`m_queryStart`) is still the untrimmed selection start, so report any wrong extent as a defect.

Regression, added by the overall review (Word and PowerPoint, each in a two-paragraph text):
- R1. Get and Next across two paragraphs: look up paragraph 1, then Get and Next, then Get for paragraph 2. Each translation lands in its own paragraph, both paragraph marks are preserved, and after each Get and Next the caret and the next selection advance to the following segment.
- R2. Auto Translate across the same two paragraphs: each translation lands in its own paragraph, marks preserved, and the selection advances to the next segment after each one.
- Watch item for check 10 (and R1-R2 in PowerPoint): existing code, not changed by this plan. `CPPTWriter::select_end` (`PowerPointAssist/PowerPointAssist/PPTWriter.cpp` line 72) calls `m_range->Characters( start+text_len, 0 )`, where `Characters` is relative to `m_range` but `start` may be an absolute position. With the shrunken range, record where the caret lands after a formatted Get; a caret past the written text or in the next paragraph is a defect.

For each check record PASS/FAIL, the app version, and a screenshot or the Felix Query/Score shown; watch for Debug assertions. Record results in [log.md](log.md) (section "QA").

## Completion criteria
- [ ] Checks 1-14, W1-W6, P1-P2 and R1-R2 run, results in log.md; failures reported as defects with repro steps (QA does not fix).
- [ ] Index row updated (done, or blocked with the failing checks named).

## Execution record
