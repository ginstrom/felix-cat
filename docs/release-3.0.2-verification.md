# Felix 3.0.2 release verification

**Result:** QA found no new P1/P2 defects. The release meets the plan's exit criteria, with the gaps listed under "Not run".

**Build under test:**
- Installer `Felix_Setup_3.0.2.exe`, file version 3.0.2.0, 27.4 MB.
- SHA256 `28B2B0B0FAB9330C976E1A59C96E2143E99C4B816652EF04479787BF8A7A2C91`.
- Built from `release/3.0.2` at 1840458, which is `main` da52aba plus the version bump and release notes.
- Built with `tools\build-installer.ps1 -Unsigned -AllPlatforms -NoRegister`, the same command as `.github/workflows/build.yml`.
- The `v3.0.2` tag build (`release.yml`) produces the shipped installer from the same sources.

**Automated checks** (Testing|Win32 and the add-in test programs, final state of each branch):
- Felix: 312 suites, 2,459 test cases, 0 failures. Run on D merged with all of `main`.
- Test_WordAssist: 184 cases. Test_PPT: 114 cases. Test_Excel: 84 cases. All pass.
- Unicode_Release|Win32 and the Release add-ins build in CI for every PR: #59, #60, #61, #62, #67, #68 and #69.

## 1. This PC: upgrade over 3.0.1, with Office (2026-11-29)

**Setup:**
- Silent install over the installed 3.0.1 (after UAC approval). `Felix.exe` is now 3.0.2.0.
- WordAssist, PowerPointAssist and ExcelAssist re-registered. The Felix menu is present in Word and PowerPoint.
- Shortcut keys weren't available to computer use in this session, so all steps were driven through menus and COM.

| Area | Check | Result |
|---|---|---|
| #51 Word | Paragraph selected including ¶: Lookup 100%, Get keeps paragraphs separate | PASS |
| #51 Word | No ¶ selected; whole table cell; mark-only selection (Get inserts before ¶, Set stores nothing) | PASS |
| #51 Word | Set and Correct (review mode) with ¶ selected: stored text has no mark | PASS |
| #51 Word | Glossary entry with ¶; selection starting with ¶ (W1); Find Concordance | PASS |
| #51 Word | Formatted mode | PASS (formatted storage only) |
| #51 Word | Selection across two cells (W3) | OBSERVATION: no hang. Get writes into cell 2 and empties cell 1. Already like this before 3.0.2 |
| #51 PowerPoint | Paragraph including mark; table cell; mark-only Set | PASS |
| #51 both | Get and Next across paragraphs (R1) | PASS |
| E #37 | Load File in the Glossary Manager and the combined manager | PASS |
| E #30 | Remove → Cancel keeps the list (memory and glossary) | PASS |
| E #41 | "New 1 / New 2" names; "Glossary file" Remove prompt; Glossary window Edit menu (EN, JP); "Updated entry."; Save All on a new glossary without a format prompt; add-in captions "Switch" and "Alt + X" | PASS |
| D #19 | Glossary Open with Merge: A keeps name and header; Save writes A; B's SHA256 unchanged | PASS |
| D #36 | Tab import: "skipped 2 lines without a tab" | PASS |
| D #31 | Glossary Save As onto a locked file keeps the old name | PASS |
| D #32 | Save As pre-fills the glossary's own name; empty for a new one | PASS |
| B | `created-by:*` replace; `reliability:abc` rejected; `regex:[` error; "No Matches" | PASS |
| #28 | Release import of a 10,000-row tab glossary | PASS (about 10 s) |
| Smoke | About 3.0.2; Online Help and FAQ pages; Check Updates | PASS |

## 2. Clean VM: fresh install, no Office (2026-11-29)

**Setup:**
- VirtualBox "FelixTest", restored to "Clean Windows 11" (build 26300). The installer hash matched.
- SmartScreen → Run anyway → consent UAC → wizard installed Felix and the add-ins. Launch after finish works.

| Area | Check | Result |
|---|---|---|
| Install | Version 3.0.2.0; Start menu; `html\en\about.html`; COM, add-in and `.ftm` registrations; Japanese UI switch | PASS |
| D #19 | MEM-004 memory Open with Merge: "Merged 4 records from [B.ftm] into [A.ftm]"; title stays [A]; Save writes 7 records to A; B's hash unchanged; A keeps its created date | PASS |
| D #27 | Multiterm 5.5 import with Notes after the terms: each record keeps its own context, including the last | PASS (hand-written file in the exporter's layout) |
| D #32 | MEM-003 Save All with new memories: empty name, memory folder; Save As on a named memory pre-fills its name | PASS |
| D #31 | MEM-019 memory Save As onto a held file: error 32, title unchanged | PASS |
| D | Close → "Save changes? Yes" onto a held file: error shown, close cancelled, memory stays open | PASS |
| #67 | Edit Mode Find with no match: "No more matches" in the status bar | PASS |
| B | Search/Replace spot checks | PASS |
| A #35, #33 | Empty tab file → "The file is empty or corrupt"; Add Entry with blank source → plain warning | PASS |
| #36 | Tab import skipped-line count | PASS |
| Smoke | 3.0.1 behaviour: create, add, look up, save, close, reopen (memory and glossary); About, FAQ, Online Help, Check Updates | PASS |
| Uninstall | Apps → Uninstall | PASS with a known gap: Felix was left running, so `Felix.exe`, `SciLexer.dll` and `lang\EngResource.dll` stayed behind ("Some elements could not be removed"). Everything else was removed |

## Not run

- **Office checks the VM can't run** (no Office there), not reached on this PC:
  - Word smart paragraph selection (W4–W6)
  - Auto Translate (R2)
  - PowerPoint review-mode Set/Correct (checks 13–14, P1, P2)
  - the Excel menu
- **Multiterm round trip:** a true Multiterm export → import (see finding 1).
- **Sound:** whether Felix is silent can't be checked by screenshot.
- **Debug-only:** the assertions (`Path.h:463`) don't exist in a Release build. They are covered by unit tests.

## Findings (minor, not regressions, not blocking)

1. **Multiterm 5.5 export, unconfirmed:**
   - When the language names were typed into the "Select Source and Target Languages" combo boxes rather than picked from the list, the file had blank tags (`<>Hinge`).
   - It may be a harness artifact.
   - The exporter was not changed in 3.0.2.
2. **Uninstall with Felix running** leaves three files behind. Candidate fix: `CloseApplications` in `setup/FelixSetup.iss`, or a running-instance check.
3. **Empty file opened as Multiterm 5.5** shows "Failed to create file mapping … error 1006" instead of "The file is empty or corrupt". #35 covered only the tab importer.
4. **Word selection across two cells:** Get writes into the second cell (W3 above).
5. **"Glossary is empty" message:** it shows only when no glossary is open. An open but empty glossary still gets the Save dialog. This is the same condition the old beep used.

## Exit criteria (from the release plan)

- **In-scope issues:** each one has a unit test and, except #43's remainder and the Office items listed above, a recorded QA check.
- **Moved to 3.0.3:** #28, which only affects Debug.
- **CI:** all unit tests pass in the Testing configuration.
- **No new Debug assertions** in the re-run cases. This is covered by the Testing-configuration suites.
- **Clean-VM QA:** no new P1/P2 issues.
