# Felix 3.0.3 verification record

Release step 8 of `docs/release-3.0.3-plan.md`. Written 2026-12-07, before publishing. The release is still a **draft**.

## Summary

- **What was tested:** tag `v3.0.3` on commit dac9ea3. Step 4 ran the four test programs on that commit. Step 5 tested a CI installer built from it on the Office PC and the clean VM. Step 7 tested the draft release's own installer on both.
- **No check failed on the release build.** Every MUST check that was run passed. The exact installer being published passed step 7 on the VM and the Office PC.
- **Not done:** the Debug checks (section 4 of the checklist) weren't run. Neither were 11 other checks: 10 SHOULD checks and FD1-JA. Six checks were only partly done: FA5, FH1, FB4, W8, RP3 and RF1. Four lines in the release notes claim more than was checked. Two new P2 bugs (#162, #163) were found, and neither was checked in 3.0.2.
- **Decisions needed before publishing:** see [Gaps that need approval](#gaps-that-need-approval). Each one has a recommendation.

## What was tested

| Item | Value |
|---|---|
| Tag | `v3.0.3`, annotated (tag object 701e9bf8, message "Felix 3.0.3"), on dac9ea3. dac9ea3 is reachable from main through the #161 merge, 5f2c278. main also has #159 (Memory Serves), which isn't in 3.0.3 |
| Draft release | "Felix 3.0.3 (unsigned)", made by `release.yml` run 47725801329 (success) |
| Draft installer | `Felix_Setup_3.0.3.exe`, 28,776,868 bytes, SHA-256 `8FA0E43A58E5EE2D22F0203344DE89F00FC250871E0AFCDDB62C2E4F7D78A84F`. Matches `SHA256SUMS.txt` and the asset digest GitHub shows. `gh attestation verify` OK: SLSA v1, `release.yml@refs/tags/v3.0.3`, source dac9ea3, run 47725801329 |
| CI installer for step 5 | Artifact from push run 47633340225, built from dac9ea3: 28,777,216 bytes, SHA-256 `CAF8D9D4…69F8`. Not the published file; step 7 covers that |
| Signing | Unsigned, as planned (SignPath declined). The winget submission stays on hold |

Evidence is under `qa-runs/3.0.3-release/`, which isn't committed.

## Step 4: test programs on dac9ea3 (PASS)

| Program | Configuration | Result |
|---|---|---|
| Felix | Testing\|Win32 | 397 suites, 3,099 ran, 0 failed, 0 crashed or timed out. 2 expected failures (`TestApp2MemoriesReread`, known #139) |
| Test_WordAssist | Debug\|x64 | 221/221 (672 assertions) |
| Test_PPT | Debug\|x64 | 127/127 (446 assertions) |
| Test_Excel | Debug\|x64 | 84/84 (223 assertions; the first saved baseline) |

Logs are in `step4-tests/`. To get the Testing `lang` DLLs, the worker built Felix's English and Japanese resource DLL projects in Unicode_Debug\|Win32. That broke the rule against building Unicode_Debug without asking; Felix itself wasn't built that way.

## Step 5: CI installer from dac9ea3

### Clean VM (PASS)

On the "Clean Windows 11" snapshot, a full install (Felix and the Word, Excel and PowerPoint add-ins) exited with code 0. The VM check found:

- the files, including the three add-in DLLs and the language DLLs;
- the `Felix.App` COM class, add-in keys with LoadBehavior 3, and the `.ftm` and `.fgloss` file types;
- the VC++ 14.52 runtimes (x86 and x64) and the uninstall entry.

Felix was running 20 seconds after the install and showed "Felix v. 3.0.3". `felix.log` had two "File does not exist." errors at the first start; the 3.0.1 clean run had the same two. Uninstall exited with code 0: it removed the program, the COM class, the add-in keys and the file type, and kept the user data. The VM has no Office, so the add-ins weren't loaded there. Evidence is in `step5-vm/`.

### Office PC: upgrade from 3.0.2 (PASS)

| ID | Result |
|---|---|
| U1 | PASS. All files are version 3.0.3.0, and the uninstall entry's DisplayVersion went from 3.0.2 to 3.0.3 (`u1-versions.txt`) |
| U2 | PASS. Settings were kept: no differences in AssistantSuite, the Office 16.0 Word, Excel and PowerPoint keys, the HKCU and HKLM add-in keys, or Felix's prefs. Normal.dotm was unchanged |
| U3 | PASS. The Word and PowerPoint add-in classes moved from the D worktree DLLs to `C:\Program Files\Felix`; Excel already pointed there. The type libraries and the App and App2 servers point to Program Files. No HKCU overrides, and no disabled-items keys |
| U4 | PASS. One Felix.exe, from Program Files. About shows 3.0.3. #76 with nothing loaded: `ActiveMemory` and `ActiveGlossary` sizes 0 and 0, `Memories` and `Glossaries` counts 0 and 0 |
| U5 | PASS. Preferences show the saved user name, minimum scores and language |
| U6 | **PASS after publishing** (12-07): 3.0.2's Help > Check Updates says "A new version of Felix is available: v3.0.3" (`qa-runs/3.0.3-release/step9/u6-*.png`) |
| U7 | **NOT RUN as a separate check** (SHOULD). `felix.log` was read during the Felix sessions: only the expected guard messages, no other errors. The Word, PowerPoint and Excel logs weren't checked for new errors |

### Office PC: fixed issues, Felix (English)

| ID | Issue | Pri | Result |
|---|---|---|---|
| FA1 | #83 | MUST | PASS |
| FA2 | #83 | SHOULD | **NOT RUN.** Last checked on A's build 0e1f630 |
| FA3 | #75 | MUST | PASS |
| FA4 | #108 | SHOULD | **NOT RUN.** Last checked on A's build 0e1f630 |
| FA5 | A G5 | MUST | **PARTIAL.** Steps 1 and 2 pass; the glossary variant (step 3) wasn't run. G5 had never been checked in the app before |
| FA6 | A F4 | MUST | PASS (concordance and match page; finished 12-07) |
| FA7 | A I1, H1, H2 | MUST | PASS. H2: the glossary record's ID changed from 1 to 2 with nothing typed, as the known issue about Edit Mode says |
| FA8 | A G7, L1 | MUST | PASS. The memory record's ID before G7 wasn't captured |
| FA9 | #123 | SHOULD | **NOT RUN.** See [#123 gaps](#123-gaps) |
| FE1 | #125 | MUST | PASS (three rounds; IDs unchanged) |
| FE2 | #125 | MUST | PASS (glossary) |
| FE3 | #125 | SHOULD | **NOT RUN.** Last checked on E's build from s39 |
| FE4 | #125 Undo | MUST | PASS (Editor and Source tabs) |
| FE5 | #111 | MUST | PASS (all parts, including the locked memory) |
| FE7 | #102 | MUST | PASS at one display scale |
| FE7b | #102 | SHOULD | **NOT RUN** at the other scale. E's s40 build passed at 100% and 150%, in English and Japanese |
| FE8 | #74 | MUST | PASS |
| FE9 | #28 part (D1) | MUST | PASS: records use the user name from Preferences |
| FH1 | #122 | MUST | **PARTIAL.** The first case passed, with Undo and Redo. The repeat with a `   `/`kara` record wasn't run |
| FH2 | #122 | SHOULD | **NOT RUN.** Last checked on H's build from s42 |
| FH3 | #120 | MUST | PASS (Cancel, and saves to locked and unlocked memories) |
| FH4 | #121 | MUST | PASS (Replace All, and Replace on match 2 of 3) |
| FH5 | #121 | SHOULD | **NOT RUN.** The blank glossary record path is covered only by unit tests (see the release-notes conflicts) |
| FB1 | #78 | MUST | PASS (UTF-8 and UTF-16 with a BOM) |
| FB2 | #84 | MUST | PASS |
| FB3 | #70, #77 part | MUST | PASS: TMX, Trados text, Multiterm 5.5 and 6.0 |
| FB4 | #72 | MUST | **PARTIAL.** Only the empty Multiterm file into a glossary. The Trados text, empty TMX and Multiterm 6.0 cases weren't run; B's s39 build passed them |
| FB5 | #112 | MUST | PASS |
| FC1 | #114 | MUST | PASS (glossary after Edit Mode, and memory) |
| FC2 | #76 | MUST | PASS (parts 2 to 4; part 1's expected result was a script mistake from s39) |
| FD1 | #41 | MUST | PASS (label on one line at three widths) |

### Office PC: Felix in Japanese

| ID | Result |
|---|---|
| FE8-JA (#74) | PASS |
| FE7-JA (#102) | PASS, but **weak**: both boxes were already 100 from FE7 |
| FH1-JA (#122) | PASS |
| FE6 (#111) | PASS |
| FB3-JA (#70) | PASS |
| FD1-JA (#41) | **NOT RUN.** The Add Glossary Entry window opened in English during FD1 was reused, so the Japanese resource wasn't shown. It needs a fresh start in Japanese. On this en-US PC that dialog shows `??` anyway (known #154) |

### Office PC: Word (WordAssist 3.0.3.0)

| ID | Result |
|---|---|
| W0 | PASS (DLL path, version and hash; add-in connected; menu and toolbar) |
| W1 to W7 | PASS. **#73 exit criterion met:** in W2, Get And Next at 96% and 100% was refused and changed nothing, including the memory (18/18) |
| W8 | **PARTIAL** (SHOULD). The Alt+1 part passed. Plain-text Restore by menu wasn't run separately; W3 covers Restore through COM |
| W9 | PASS (#94: the error names Reflect Trans Edits) |
| W10 | PASS |
| W11 | PASS (first check ever): with history off, Reflect Trans Edits updates the record |
| W13 | PASS on the rerun after restarting Word. The first run found #162 |
| RW1, RW4 | PASS (RW4's R2 run for the first time) |
| RW2 | **NOT RUN** (SHOULD; #51 Word checks 2 to 7 and 9). They passed for 3.0.2 |

### Office PC: PowerPoint and Excel

| ID | Result |
|---|---|
| P0 to P3 | PASS. The toolbar captions known from #155 were seen |
| P4 (#41) | PASS (first run ever). The text "Shortcuts Error" appears, but see the release-notes conflicts |
| RP1, RP2 | PASS (RP2 was run on released files for the first time) |
| RP3 | **PARTIAL** (SHOULD). The notes page wasn't run |
| X0 to X3 | PASS. X3's Sheet2 case stays on Sheet1, which is known #143 |

### 3.0.2 regression checks

| ID | Issue | Result |
|---|---|---|
| RF1 | #19 | **PARTIAL.** The memory part passed; the glossary part (SHOULD) wasn't run |
| RF2 | #31 | PASS (memory and glossary) |
| RF3 | #25 | PASS (also the first check of dates and `validated:`) |
| RF4 | #40 | PASS (first QA ever) |
| RF5 | #27 | PASS |
| RW1, RW4, RP1, RP2, RP3 | #51 | See the Word and PowerPoint tables above |

## Debug checks not run

None of section 4 of the checklist was run. The Debug build needed the user's approval, and the run on 12-07 recommended skipping it. So the exit criterion **"The Debug checks show no new assertions" is not met.**

| ID | Check | Earlier evidence |
|---|---|---|
| D1 | #28 timings: Debug GUI load of a 10,000-record memory, and the perf tests | None on the release code |
| D2 | #28: the Debug lookup that hung on a 600-record memory. The test file isn't defined; the original TMX is missing | None. **#28 stays open** (partly fixed), as the release notes say |
| D3 | Section 2.1's MUST checks in Debug Felix | None |
| D4 | C's Debug gaps: #114 after Edit Mode, #76 parts 2 to 4, `ActiveGlossary` after closing the glossary window by hand | C's Debug build passed #114 through COM in s39, with no assertion |
| D5 | Word and PowerPoint W1 to W3, P1 and RP2 with the Debug add-ins | #73's Debug WordAssist (821E8716) showed no assertions in s37, s38 and s40 |

## #123 gaps

#123 was fixed by workstream A (#138), as decided on 12-02; no test in 3.0.2 was needed. Checked at f3ce9bd: `ViewStateReview::get_edit_page()` builds the page from the record in review only, and saving uses that record's own memory. These tests cover it: `TestEditPageReview` (several cases), `TestEditPageReviewNoMatches/leave`, `TestEditPageReviewNoMatchesAllOnPage/enter`, and the closed-memory suites, which use a fake view.

Not covered:

- **Leaving Edit Mode with no matches** is tested only with all matches on one page turned off.
- **The real HTML page** was checked only in A's app check (the no-match and second-match cases). FA9 wasn't run on the release build.
- **Not tested in Felix** (A's doc, line 117): review with all matches on one page, full-format pages, custom templates, and saving and reopening after review.
- **The 3.0.2 comparison** was skipped (user decision, 12-02).

## Release-notes conflicts

The draft body says these things more strongly than the checks support. The notes file in the tag can't change without moving the tag, so any fix goes into the draft body only, as was done for #162. That edit needs the user's go.

| # | Notes say | What was checked | Proposed wording for the draft body |
|---|---|---|---|
| 1 | #41: "In PowerPoint, an error from Keyboard Shortcuts is titled "Shortcuts Error", not "Abbreviations Error"." Known issues mention only Abbreviations... failing with "Invalid class string" (#144) | P4: the box is titled `ERROR`. Its first line is `Shortcuts Error`, then `COM Exception`, `0x800401F3`, `Invalid class string`. On a normal install Keyboard Shortcuts **always** fails like this, because `Felix.Preferences` isn't registered (#144) | Under #41: "an error from Keyboard Shortcuts now says "Shortcuts Error", not "Abbreviations Error"." Under #144: "**Abbreviations... in the Word and PowerPoint preferences, and Keyboard Shortcuts... in the PowerPoint preferences, show "Invalid class string"** (#144). The abbreviations and shortcuts editors aren't available." Word's Keyboard Shortcuts wasn't checked, so it isn't named |
| 2 | #102: the boxes "stopped at two typed digits, so typing 100 gave 10" | E's unit tests found that in Japanese, typing 100 worked without the fix (at 96 DPI). The English failure is the one reproduced. FE7-JA was weak | Add "in the English interface": "...stopped at two typed digits in the English interface, so typing 100 gave 10." |
| 3 | #87: "What's New now lists 3.0.1, 3.0.2 and 3.0.3" | The English page has the entries. The Japanese page only has headings with links to the English release notes, plus a TODO for #86. Neither page has been checked on the published site | "The English What's New page now lists 3.0.1, 3.0.2 and 3.0.3 (#87). The Japanese page links to the release notes; translation is #86." |
| 4 | #121: "Editing the blank new-record entry in the glossary window no longer stores a record with ID 0." | Unit tests only. In H's app check (s42, step 10) the blank glossary page wasn't reached in the interface; FH5 wasn't run | **Keep the line** (a unit test covers it) and accept the gap, or drop the sentence. Recommendation: keep it |

Also seen: the Word history known issue names Get and Next and Reflect Trans Edits. W9 found that **Look Up in Review Mode** fails the same way with history on (#14). This could be added as "Look Up in Review Mode" in that line; it isn't required.

## New issues found during testing

| Issue | Pri | In the notes? | 3.0.2 checked? |
|---|---|---|---|
| [#162](https://github.com/ginstrom/felix-cat/issues/162) Word: switching modes fails with 0x800A01A8 after the first document window closes | P2 | Yes, known issue (added to the draft body) | No |
| [#163](https://github.com/ginstrom/felix-cat/issues/163) Felix: edits on a stale "Added New Entry" page are dropped after its memory is closed, and the status says they were kept | P2 | **No** | **Yes: same in 3.0.2** (12-07, clean VM) |
| [#164](https://github.com/ginstrom/felix-cat/issues/164) Felix in Japanese: the memory window hides Tools and Help in the menu overflow | P3 | No | No |

The exit criteria need **a recorded decision for each P1 or P2 bug found**, and **no P1 or P2 bug new since 3.0.2**. #162 wasn't checked in 3.0.2. #163 was checked afterwards:

- **#162** follows the same pattern as #79 (PowerPoint) and #103 (Excel), which come from cached Office command bars and existed before 3.0.3. The files that hold Word's mode switch and toolbar images (`Connect.cpp`, `Connect.h`, `WordInterface.cpp`, `WordInterface.h`) are unchanged between v3.0.2 and dac9ea3. So #162 is very likely in 3.0.2 too.
- **#163 is in 3.0.2 too, so it isn't a regression.** On the clean VM with released 3.0.2 and the same steps and test files, the edit was dropped the same way, with the same status "Finished editing records. Any changes have been reflected." No loaded memory or file got the `iss2` record. The only difference is that 3.0.2 logs nothing, while 3.0.3 logs `The record's memory has been closed` (a guard new in 3.0.3, `view_state.cpp:201`). Evidence: `qa-runs/3.0.3-release/c163-302/RESULT.md`.

Candidate issues that weren't filed (not pre-approved; draft and show first):

- a Multiterm import with a typed lower-case `japanese` loaded 0 records with no message (RF5);
- the Add Glossary Entry dialog keeps its old language after a UI switch (FD1-JA);
- Word's Felix Preferences opens in Japanese with no language selected when `PREFERRED_GUI_LANG`=0xCA;
- the Search window's first Find continues the old match list after the memory was replaced through COM (FH4).

## Observations

None of these were compared with 3.0.2, and none is a 3.0.3 fix area unless noted.

- Glossary Edit Mode with nothing typed changes the record's ID (FA7 H2, FA8). This is in the known issues ("Edit Mode in the concordance and glossary views").
- `ClearMemories` leaves memories created with `App2.Memories.Add()` in `App2.Memories`. This is likely #139.
- Record IDs in a new memory after `ClearMemories` continue from the previous memory's IDs instead of starting at 1.
- Excel's Set And Next in Translation Mode also added a glossary record. Not checked whether that is intended.
- Multiterm 5.5 export is single-byte/UTF-8 text with no BOM; Multiterm 6.0 export is UTF-16 LE with a BOM.
- "Saved search results" appears after Save Results is cancelled (known #158). The PowerPoint toolbar shows the other mode's captions (known #155).
- At 150% display scale the Memory score box clips its third digit slightly (cosmetic, s40).
- Word sends its lookup query with a `<FONT FACE="Aptos">` tag (step 7), and W11 stored the record with that tag (the formatted menu path).
- The draft installer's files have different SHA-256 hashes from the step 5 CI build. That's expected, because `release.yml` builds again from the tag.
- Test setup: Word re-saved Normal.dotm on close; Word's close button ignores computer-use clicks; and Excel's window was resized through COM. All settings were restored and compared afterwards.

## Step 7: the draft release's installer (PASS)

- **Clean VM:** "Clean Windows 11, signed in" with a full install exited with code 0. The check results match the step 5 run apart from the log path and times. Felix 3.0.3 started, with the same two startup messages. Uninstall wasn't repeated, because step 5 covered it on the same code. Evidence: `step7-vm/RESULT.md`.
- **Office PC:** installed over the 3.0.3 CI build, exit code 0; every installed file is 3.0.3.0. Registrations were unchanged apart from the install date. Felix's lookup and the Word, Excel and PowerPoint add-ins' Lookup and Get round trips all passed on test data. After the restore, the settings match the pre-install snapshot, apart from Office's own counters and Word's session data. Evidence: `step7-office/RESULT.md`.

## Exit criteria

| Criterion | Status |
|---|---|
| #73 fixed, Word checks passed, including Get And Next leaving the memory unchanged | **Met** (W1 to W7; W2 18/18). #79 is recorded as deferred with a known issue. #123 is fixed by A, with the gaps above |
| Every code fix has an automated test where practical, and a recorded app check | **Met, with gaps:** #121's blank glossary record (unit tests only); #28's Debug heap change (no Debug check); #122 step 7, a failed action (unit tests only, can't be forced); #73 refusal inside the auto-translate loops (unit tests only); #108 (checked on A's build, not the release build) |
| All four test programs pass on the tagged commit, with saved results | **Met** |
| The Debug checks show no new assertions | **Not met: not run** |
| No P1 or P2 bug new since 3.0.2, and no regression from 3.0.2 | **Met for #163** (same in 3.0.2). **Unknown for #162** (3.0.2 not checked; very likely older). The 3.0.2 regression checks passed |
| Every older P1 or P2 bug found has a recorded decision to fix or defer | **Needs decisions** for #162 and #163 |
| The exact installer passed step 7 | **Met** |
| Skipped or partial checks approved before publishing | **Pending:** the list below |

## Gaps that need approval

**Approved by the user on 2026-12-07: G1 to G9 as recommended.** The draft body edits for G5 (1 to 3) and G7 are applied to the draft release; #164 gets no known-issue line.

| # | Gap | Recommendation |
|---|---|---|
| G1 | Debug checks D1 to D5 not run | **Accept.** Debug builds are only for people who build Felix. #28 stays open (partly fixed) as the notes say, and C's and #73's earlier Debug runs showed no assertions |
| G2 | SHOULD checks not run: U6, U7, FA2, FA4, FA9, FE3, FE7b, FH2, FH5, RW2, FD1-JA, and RF1's glossary part | **Accept.** Each was checked on the workstream build or is covered by unit tests, except U6, U7 and FD1-JA. **Run U6 at step 9:** the plan's check that 3.0.2's update checker offers 3.0.3 covers it |
| G3 | Partial MUST checks: FA5 (glossary variant), FH1 (second case), FB4 (three file types) | **Accept.** The same code paths passed in the memory or first case, and on the workstream builds (B s39 for FB4) |
| G4 | #123 gaps listed above | **Accept** (decision of 12-02) |
| G5 | Release-notes conflicts 1 to 4 | **Approve edits 1 to 3 in the draft body**, and keep 4 as it is |
| G6 | #162 (P2, 3.0.2 not checked) | **Defer** to 3.0.4 with the existing known-issue line. It's very likely older, like #79 and #103 |
| G7 | #163 (P2, not in the notes). **Checked: same in 3.0.2**, so not a regression | **Defer** to a later 3.0.x, and add a known issue to the draft body: "**After you close a memory, its "Added New Entry" page stays on screen, and edits made there in Edit Mode are dropped without a warning** ([#163](https://github.com/ginstrom/felix-cat/issues/163)). Look up the record again before editing it." Also comment on #163 that 3.0.2 behaves the same (needs your go) |
| G8 | #164 (P3) | **Defer.** Optional known-issue line |
| G9 | Four candidate issues not filed | **File them after the release**, after you've seen the drafts. **Done 12-07:** #165 (RF5), #166 (FH4), #167 (FD1-JA); the Word 0xCA case is a comment on #82 |
