# Felix 3.0.2 release verification

**Result:** release QA found no new P1/P2 defects in the checks it ran. **Several exit criteria in the release plan were not fully met** (see "Exit criteria"). v3.0.2 was published on 2026-11-29.

**Corrected 2026-11-30, after the release.** The first version of this document overstated the results:
- It said CI runs the unit tests. CI only builds.
- It said every issue had a unit test and a QA check.
- It said Debug assertions had been covered.
- It marked some partial checks as PASS.
- It said the two-cell behavior in Word (#73) was already there before 3.0.2, which nobody tested.

Correcting the document did not involve rerunning any release check. P1, which had been missed, was run after the release (see section 3).

**Build under test:**
- Installer `Felix_Setup_3.0.2.exe`, file version 3.0.2.0, 27.4 MB.
- SHA256 `28B2B0B0FAB9330C976E1A59C96E2143E99C4B816652EF04479787BF8A7A2C91`.
- Built on this PC from `release/3.0.2` at 1840458, which is `main` da52aba plus the version bump, the release notes and the release record.
- Built with `tools\build-installer.ps1 -Unsigned -AllPlatforms -NoRegister`, the same command as `.github/workflows/build.yml`. The plan called for CI's own installer; QA used this local build instead.
- **The published installer is a different build and was not itself installed or tested.** `release.yml` built it from tag `v3.0.2` (4723453), which adds only this document to 1840458. Its SHA256 is `179842d6427526ffb77ecce10cbfd8ec519a4b40a978ebf3fa9c67cf14ded24e`.

**Automated tests, run on this PC.** Neither CI nor the release workflow runs unit tests; they only build.
- **Felix, Testing|Win32:** 312 suites, 2,459 test cases, 0 failures, at 0feff50 (workstream D with `main` and the beep removal merged in). Between that commit and the tag, only the version bump, the release notes and docs changed. The full suite was not rerun on the tagged commit.
- **Add-in test programs, Debug|x64:** Test_WordAssist 184 cases, Test_PPT 114, Test_Excel 84. All pass at b978906 (beep removal). They were not rerun after the status-text commit (3e2e387) or on the tagged commit.
- **CI:** the Release builds of Felix and the add-ins passed on PRs #59–#62 and #67–#69.

## 1. This PC: upgrade over 3.0.1, with Office (2026-11-29)

**Setup:**
- Silent install over the installed 3.0.1, after UAC approval. `Felix.exe` is now 3.0.2.0.
- The install log shows WordAssist, PowerPointAssist and ExcelAssist being registered. The Felix menu appears in Word and PowerPoint. Excel was not opened.
- Shortcut keys weren't available to computer use in this session, so the steps were driven through menus and COM.

| Area | Check | Result |
|---|---|---|
| #51 Word | Paragraph selected by triple-click, including ¶: Lookup 100%, Get keeps paragraphs separate (check 1) | PASS |
| #51 Word | No ¶ selected; whole table cell; mark-only selection (Get inserts before ¶, Set stores nothing) | PASS |
| #51 Word | Set and Correct (review mode) with ¶ selected: stored text has no mark | PASS |
| #51 Word | Glossary entry with ¶; selection starting with ¶ (W1); Find Concordance | PASS |
| #51 Word | Formatted mode | PARTIAL: formatted storage was in use, but it was not compared with plain-text mode |
| #51 Word | Selection across two cells (W3) | OBSERVATION (#73): no hang. Get empties cell 1 and writes into cell 2. Not compared with 3.0.1, so it may be a regression |
| #51 PowerPoint | Paragraph including its mark | PASS |
| #51 PowerPoint | Table cell (check 11) | PARTIAL: the notes page was not run |
| #51 PowerPoint | Mark-only selection (check 12) | PARTIAL: Set stored nothing. Lookup and Get were not run |
| #51 both | Get and Next across paragraphs (R1) | PASS |
| E #37 | Load File in the Glossary Manager and the combined manager | PASS |
| E #30 | Remove → Cancel keeps the list (memory and glossary) | PASS |
| E #41 | "New 1 / New 2" names; "Glossary file" Remove prompt (EN); Glossary window Edit menu (EN, JP); "Updated entry."; Save All on a new glossary without a format prompt; Word and PowerPoint captions ("Switch", "Alt + X") | PASS |
| D #19 | Glossary Open with Merge: A keeps its name and creator; Save writes A; B's SHA256 unchanged | PASS |
| D #36 | Tab import: "skipped 2 lines without a tab" | PASS |
| D #31 | Glossary Save As onto a locked file keeps the old name | PASS |
| D #32 | Glossary Save As pre-fills its own name; empty for a new one | PASS |
| D | Save Preferences to a new file | PASS (Release build, so it can't show the #43 assertion) |
| B | `created-by:*` replace; `reliability:abc` rejected; `regex:[` error; "No Matches" | PASS |
| #28 | Release import of a 10,000-row tab glossary | PASS (about 8–10 s, rough timing) |
| Smoke | About 3.0.2; Online Help and FAQ pages (EN); Check Updates | PASS |

## 2. Clean VM: fresh install, no Office (2026-11-29)

**Setup:**
- VirtualBox "FelixTest", restored to "Clean Windows 11" (build 26300). The QA installer's hash matched.
- SmartScreen → Run anyway → consent UAC → the wizard installed Felix and the add-ins. Launching Felix after setup works.

| Area | Check | Result |
|---|---|---|
| Install | Version 3.0.2.0; Start menu; `html\en\about.html`; COM, Word add-in and `.ftm` registrations; Japanese UI switch | PASS |
| A #29 | Help > About renders and shows 3.0.2 | PASS |
| D #19 | MEM-004 memory Open with Merge: "Merged 4 records from [B.ftm] into [A.ftm]"; title stays [A]; Save writes 7 records to A; B's hash unchanged; A keeps its created date | PASS |
| D #27 | GLS-007 Multiterm 5.5 Notes | PARTIAL: a hand-written file in the exporter's layout imported correctly, including the last record. The real export → import round trip was not run |
| D #32 | MEM-003 Save All | PARTIAL: with three new memories, each dialog had an empty name and opened in the memory folder. The planned mix of saved and new memories was not shown, because Save All saves already-saved memories without a dialog. Save As on a named memory pre-fills its name |
| D #31 | MEM-019 memory Save As onto a held file: error 32, title unchanged | PASS |
| D | Close → "Save changes? Yes" onto a held file: error shown, close cancelled, memory stays open | PASS |
| #67 | "No more matches" in the status bar | PARTIAL: shown by Find Next in the Edit Mode **Replace** dialog (Ctrl+H). The Find dialog and the other new messages were not checked |
| B | `reliability:abc` rejected; "No Matches"; `created-by:*` replace | PASS |
| A #35, #33 | Empty tab file → "The file is empty or corrupt"; Add Entry with a blank source → plain warning | PASS (a blank translation was not run) |
| D #36 | Tab import skipped-line count | PASS |
| Smoke | Create, add, look up, save, close, reopen (memory and glossary); About, FAQ, Online Help, Check Updates | PASS |
| Uninstall | Apps → Uninstall | PARTIAL (#71): Felix was left running, so `Felix.exe`, `SciLexer.dll` and `lang\EngResource.dll` stayed behind ("Some elements could not be removed"). Everything else was removed. Uninstalling with Felix closed was not run |

## 3. Post-release check: P1 in PowerPoint (2026-11-30)

P1 checks the fix for the blocking bug found in the #51 review (29888e3). It was run after the release. **It tested the released code in a Debug build, not the released program files.**

**Build:**
- Felix (Unicode_Debug, Win32) and the PowerPoint add-in (Debug, x64), built from a clean checkout of 4723453, the `v3.0.2` commit. They were already registered on this PC for other QA.
- `Felix.exe` SHA256 `8B9141CEDEC48B2DFE6A3CC69308799166F1F3B51C4974ED6B0277AB69050585`.
- `PowerPointAssist.dll` SHA256 `50FE66B096489DD089A6F3281108ADBB980CC9A4DB8905F865A05F29642AF6B2`. PowerPoint's loaded modules confirmed it was using this DLL.

**Method:**
- The test deck had one text box: `The blue lantern is on.`, `Inspect the copper handle.`, an empty paragraph and `Last line.`
- Selections were made through COM and checked: each mark was one character, code 13. Without the fix, Set with paragraph 2's mark selected would have sent both sentences.
- Lookup was clicked on the toolbar, and Review Mode was chosen from the Felix menu. Set on paragraph 2's mark was also clicked. Because clicks can be dropped, the results below come from running the add-in's toolbar buttons through PowerPoint (`CommandBarButton.Execute`). Review was also run this way.
- The control used the same button and method on real text, to show that the button was running.

| Step | Result |
|---|---|
| Look up paragraph 1, then Set with only paragraph 2's mark selected | PASS: no record or shown translation changed |
| Set with only the empty paragraph's mark selected | PASS: no record or shown translation changed |
| Control: Set on `Last line.` | Added a record, as expected |
| Review Mode: Review paragraph 1, then Correct with only paragraph 2's mark selected | PASS: no record changed |
| Correct with only the empty paragraph's mark selected | PASS: no record changed |
| Control: Correct on `Last line.` | Changed the reviewed record, as expected |

The deck's text did not change, and no error or Debug assertion boxes appeared. The older code was not run for comparison. Keyboard shortcuts were not used.

## Coverage by issue

"Unit tests" means the fix has tests in the repository. "Release QA" means a check on the installed 3.0.2 build, as listed in sections 1 and 2.

| Issue | Unit tests | Release QA |
|---|---|---|
| #18 Japanese manual search | No. Checked in a browser on a local server, by the engineer and the reviewer | No; not checked on the live site |
| #19 Open with Merge | Yes | Yes: memory and glossary |
| #20 untagged Replace (docs only) | Not applicable | No; text reviewed |
| #23 regex reliability | Yes | **No** |
| #24 `tag:*` | Yes | Partial: `created-by:*` only |
| #25 invalid Replace values | Yes | Partial: `reliability:abc` only. Dates, `validated:` and memories that already hold a bad date were not checked |
| #26 no results or a bad command | Yes | Yes: "No Matches" and `regex:[` |
| #27 Multiterm Notes | Yes, including a round trip | Partial |
| #29 About | Yes | Yes |
| #30 Remove → Cancel | Yes | Yes |
| #31 failed Save As | Yes | Yes: memory and glossary. The Manager's Remove → Yes path was not checked |
| #32 Save All names | Yes | Partial |
| #33 blank Add Entry | Yes | Partial: blank source only |
| #34 spin box range | Yes | **No** |
| #35 empty import | Yes | Yes: tab-delimited import |
| #36 lines without a tab | Yes | Yes: Glossary window import. The Manager's import was not checked separately |
| #37 Load File | No for the dialog path, which isn't compiled into the test build. The test covers only its stand-in | Yes |
| #40 Replace preview | Yes | **No** |
| #41 UI text | Partial: items 3–6. Items 1 and 2 are text only | Partial: no Japanese Remove prompt |
| #42 manual text | Not applicable | No; text reviewed |
| #50 help links | Yes, for the shared add-in help URLs | Partial: Help > FAQ in English only. The Japanese FAQ and add-in Help were not checked |
| #51 Word and PowerPoint ¶ | Partial: the text-trimming helpers. The Word and PowerPoint (COM) code has no unit tests | Partial, see "Not run". P1 passed after the release, in a Debug build (section 3) |
| #43 (partly fixed) | Yes, for the assertions fixed in 3.0.2 | No; a Release build can't show assertions |

## Not run

**Office, on this PC** (the VM has no Office):
- **P1 was not part of release QA.** It passed after the release in a Debug build (section 3), but has not been run on the released program files. The fix it covers (29888e3) has no unit test.
- PowerPoint: P2, checks 13 and 14, mark-only Lookup and Get (part of 12), and the notes page (part of 11).
- Word: W5 (smart paragraph selection on and off). W4 (triple-click) was not run separately, but check 1 used a triple-click. W6 applies only if the other W checks fail.
- R2, Auto Translate across paragraphs, in Word and PowerPoint.
- The Excel menu and its captions.

**Felix:**
- The real Multiterm 5.5 export → import round trip.
- Save All with a mix of saved and new memories.
- Cancelling a foreign-format save prompt or export dialog while closing (unit tests only).
- The Edit Mode Find dialog's "No more matches", Replace with no match selected, and the old Memory Manager with nothing selected.
- The save-a-new-glossary, modify it, then Remove check (F-GLS-007).
- The Japanese Remove prompt, and the Japanese text of the new messages.
- The issue checks marked "No" or "Partial" in the coverage table.

**Also not checked:**
- **Sound:** whether Felix is now silent can't be checked from screenshots.
- **Debug build:** none of the release QA cases were rerun in a Debug build, so new assertions wouldn't have been seen. P1, run after the release, is the only check here that used one.

## Findings

Release QA filed these as issues. None looked like a P1 or P2 at the time, but **none was compared with 3.0.1, so this document doesn't say whether they are regressions.**

1. **#70, Multiterm 5.5 export (unconfirmed):** when the language names were typed into the "Select Source and Target Languages" combo boxes instead of picked from the list, the file had blank tags (`<>Hinge`). Later QA reported a similar problem with typed language names in Trados export (#77).
2. **#71, uninstall with Felix running:** leaves three files behind. Possible fix: make the uninstaller check for a running Felix in `setup/FelixSetup.iss`.
3. **#72, empty file imported as Multiterm 5.5:** shows "Failed to create file mapping … error 1006" instead of "The file is empty or corrupt". #35 covered only the tab-delimited importer.
4. **#73, Word selection across two cells (W3):** Get empties the first cell and writes into the second. #51 changed the code that handles the selection, so check this against 3.0.1.
5. **#74, "The glossary is empty" message:** it appears only when no glossary is open. An open but empty glossary still gets the Save dialog. The old beep used the same condition.

## Exit criteria (from the release plan)

| Criterion | Status |
|---|---|
| Every in-scope issue is closed with a test or a recorded QA check, or moved to 3.0.3 with a reason | **Not fully met.** All in-scope fix issues are closed, and most have unit tests or a release QA check. #18, #20 and #42 have neither: #18 was checked in a browser during development, and #20 and #42 were reviewed as text. When 3.0.2 was released, the #51 fix that P1 covers had neither. P1 passed after the release, in a Debug build. #28 moves to 3.0.3 because it only affects Debug builds |
| All unit tests pass in the Testing configuration in CI | **Not met.** CI doesn't run unit tests. They passed on this PC, but not on the tagged commit (see "Automated tests") |
| No new Debug assertions in the re-run QA cases | **Not checked.** Release QA used Release builds. The unit tests don't replace rerunning those cases in Debug |
| Release QA on the clean VM finds no new P1/P2 issues | **Met for the checks that were run.** Some were partial, and the published installer was not itself tested. #73 was found on this PC, not the VM, and wasn't compared with 3.0.1 |

## Follow-ups

1. Run the other Office checks listed above, and repeat P1 on the released build.
2. Compare #73 with 3.0.1.
3. Run the rest of the "Not run" list, including the QA cases in a Debug build.
4. Add a unit-test step to CI.
