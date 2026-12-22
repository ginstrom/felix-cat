# Felix 3.1.1 verification record

Release step 8 for Felix 3.1.1. Written 2026-12-22, before publishing. **Published the same day;** see [Step 9](#step-9-publish).

## Summary

- **What was tested:** tag `v3.1.1` on 38b8546, the merge of #206. Its files are identical to 8de0553, the commit that the four test programs (step 4) and the CI installer (step 5) were built from.
- **App checks (phase 2)** ran on a local integration build of the six fix PRs, before they were merged. Its app source matches `main` after the merges.
- **Step 7:** the draft's own installer passed its hash, attestation, clean-VM and Office PC checks. The user viewed the draft page signed in and confirmed it.
- **No release check failed.** Word crashed once during the app checks; the cause is unknown and it wasn't reproduced (gap G4).
- **Gaps:** all closed or accepted by the user before publishing; see [Gaps that need approval](#gaps-that-need-approval).

## What was tested

| Item | Value |
|---|---|
| Tag | `v3.1.1`, annotated (tag object 23f383d2, message "Felix 3.1.1"), on 38b8546 (merge of #206; parents f10c796 and 8de0553) |
| Tested commit | 8de0553 (steps 4 and 5). `git diff --stat 8de0553 v3.1.1` is empty |
| Draft release | "Felix 3.1.1 (unsigned)", made by `release.yml` run 50984954401 (success) |
| Draft installer | `Felix_Setup_3.1.1.exe`, 28,860,481 bytes, SHA-256 `976AC2A9709900DEF97CFF0DD8E65E239A185A191D1A31A46F4E3D2FDDF1F29D`. Matches `SHA256SUMS.txt` and the asset digest GitHub shows. `gh attestation verify` OK: `release.yml@refs/tags/v3.1.1`, source 38b8546 |
| CI installer for step 5 | Artifact from CI run 50957597706, built from 8de0553: 28,861,038 bytes, SHA-256 `5EA168AF21E5371A6AED5F9656781F69F97FB0763920BBB61A3547CB281DC946`. Not the file to be published; step 7 covers that |
| App-check build | `local/integration-3.1.1` at 4e9bf1a (PRs #197 to #202) plus a test-only `#ifdef` guard that was then committed to #202 as 4031232 |
| Signing | Unsigned, as before. The winget submission stays on hold |

Evidence is under `qa-runs/3.1.1-release/` (not committed) and, for the VM, `C:\VMs\FelixTest\results\r311\` and `r311d\`.

## Step 4: test programs on 8de0553 (PASS)

| Program | Configuration | Result |
|---|---|---|
| Felix | Testing\|Win32 | 410 suites, 3,419 ran, 0 suites with failures, crashes or timeouts. 2 expected failures (known #139). 1 test passed without assertions (`test_winhttp_transport`, which only fails on error paths) |
| Test_WordAssist | Debug\|x64 | 259/259 (861 assertions), exit 0 |
| Test_PPT | Debug\|x64 | 182/182 (712 assertions), exit 0 |
| Test_Excel | Debug\|x64 | 91/91 (265 assertions), exit 0 |

The phase 2 log recorded 181 PowerPoint and 88 Excel cases on the integration branch. The test code is the same as on `main`, so those counts probably come from an earlier run (gap G6).

## Phase 2: fixes checked in the app

Integration build of PRs #197 to #202, on the Office PC (Windows 11, Office 16.0.20625 x64, English system locale). Synthetic data only.

| Area | Result |
|---|---|
| #160 emoji and rare kanji | PASS. Memory and glossary saved by 3.1.0 open with the right characters and are saved as valid UTF-8; TMX import and export; a Shift_JIS TMX is refused with the new message. **NOT RUN:** tab-delimited import (gap G3) |
| #21 TMX properties and notes | PASS. Kept through import, save, reload and TMX export |
| #156 Load Preferences | PASS. Asks for the changed memory and glossary; Cancel keeps everything |
| #157 "New" in preferences | PASS. 3.1.0 preferences with "New" load and the entry is logged; 3.1.1 doesn't write it |
| #163, #129 page edits | PASS. Edit on a closed memory's page is refused; an edit is kept when a new memory is created in Edit Mode |
| #154 Register to Glossary | PASS. Japanese shown and stored correctly on an English system locale |
| #77 Trados text | PASS. Title kept after export; import with a typed `ja` loaded 3 of 3 records |
| #170 Memory Serves messages | PASS. Server stopped (then saved from the same dialog), password changed, no permission, `https://` address |
| #195 Word menu | PASS. The toolbar data in `Normal.dotm` (`attachedToolbars.bin`, 18,544,845 bytes) didn't change by a byte after mode, shortcut and language switches; one Felix menu |
| #80, #155, #173, #196 PowerPoint labels | PASS. Both modes and languages, after Preferences > OK, and one click and one shortcut for each renamed command |
| #94 translation history hidden | PASS in Word and Excel |
| #193 checklist: several windows (#162, #79, #103) | PASS in Word, Excel and PowerPoint, except the classic Word interface (gap G1) and "no redraw in the same mode" (gap G2) |

## Step 5: CI installer from 8de0553 (PASS)

### Office PC: upgrade from 3.1.0

| ID | Result |
|---|---|
| O0 | PASS. Nothing running; settings backed up |
| U1 | PASS. Elevated `/SILENT` install succeeded, `/RegServer` exit 0; Felix and the three add-ins 3.1.0.0 → 3.1.1.0 |
| U2 | PASS. Registry and prefs match the backup after the install |
| U3 | PASS. Felix and the three add-ins registered in Program Files, LoadBehavior 3 |
| U4 | PASS. About shows "Felix version 3.1.1" |
| W, X, P | PASS. Lookup (100%) and Get in Word, Excel and PowerPoint; mode switch in Word. Excel kept running without a window after it was closed; it closed normally in a control run without the test script's COM connection (gap G7) |
| O9 | PASS. Only `loaded_mems` differs in Felix's settings: the backup listed a scratch memory and the list is now empty. Word re-saved `Normal.dotm` (gap G5) |

### Clean VM (no Office)

| ID | Result |
|---|---|
| V1, V2 | PASS. Hash matches; silent install exit 0; files 3.1.1.0; COM classes, add-in keys, file types, runtimes, Start menu |
| V3 | PASS. Felix started non-elevated; a record added over COM was found with score 1 |
| V4 | PASS. Uninstall exit 0 removes the program, COM classes, add-in keys and file types. Left, as in 3.1.0: `%LOCALAPPDATA%\Felix`, `HKCU\Software\AssistantSuite`, VC++ runtimes |

## Step 7: the draft release's installer

| Check | Result |
|---|---|
| Hash, digest, attestation | PASS (see [What was tested](#what-was-tested)) |
| Notes in the draft body | PASS. The text is the tagged `setup/release-notes-3.1.1.md` plus "Installing and verifying"; all 48 links answer 200. The notes have no images |
| Rendering of the draft body | PASS. Rendered with GitHub's Markdown API: 6 headings, no comment text visible. The user viewed the draft page signed in (gap G9) |
| Clean VM: install, run, uninstall | PASS. Same hash inside the VM; silent install exit 0; Felix and the add-ins 3.1.1.0; Felix started non-elevated and found a record added over COM with score 1; uninstall exit 0. `felix.log` has only the known "File does not exist." lines |
| Office PC: install over the 3.1.1 CI build | PASS. The install log names the draft file; install succeeded; `/RegServer` exit 0; all files 3.1.1.0; settings match the backup; Felix and the three add-ins registered in Program Files |
| Office PC: Felix | PASS. About shows "Felix version 3.1.1"; File > Exit closes it |
| Office PC: Word | PASS. Add-in connected; one Felix menu (18 items), 8 toolbar controls; Lookup 100%; Get replaced the text; Review Mode and back; Word closed normally |
| Office PC: Excel | PASS. Lookup 100%; Get wrote the cell; Excel closed normally (this run used no script connection) |
| Office PC: PowerPoint | PASS on the second try. The first Lookup and Get after start-up reached the add-in but did nothing, with no message (gap G10). After the slide text was clicked, Lookup (100%) and Get worked; PowerPoint closed normally |
| Office PC: afterwards | PASS. Felix's settings match the backup, so no restore was needed. The Felix toolbar data in `Normal.dotm` is unchanged. No errors in the add-in logs |

## Release-notes claims

These lines go further than the app checks on this release. The notes in the tag can't change without moving the tag; any fix goes into the draft body only, with the user's go.

| # | Notes say | What was checked | Recommendation |
|---|---|---|---|
| 1 | Tab-delimited files saved by 3.1.0 or earlier open with the right characters | Unit tests only | Keep |
| 2 | Japanese, Korean and Chinese font names are written correctly in Trados exports | Unit tests; not recorded in the app-check log | Keep |
| 3 | Abbreviations... works again (#144), PowerPoint keeps its own preferences (#82) and disconnects cleanly (#174), Excel menu failures go to the log | Not repeated in this release's app-check log; these came in with the Office add-in PRs merged earlier | Keep |

## Issues filed from testing

| Issue | In the notes? |
|---|---|
| [#203](https://github.com/ginstrom/felix-cat/issues/203) (P3) Exporting to TMX renames the open memory | Yes, known issue |
| [#204](https://github.com/ginstrom/felix-cat/issues/204) (P3) Trados text export writes characters above U+7FFF as unsigned `\u` codes | Yes, known issue |

The language box that stops at about 13 characters is [#178](https://github.com/ginstrom/felix-cat/issues/178), also in the notes.

## Gaps that need approval

**Accepted by the user on 2026-12-22: G1 to G8 and G10, as recommended.** **G9 closed 2026-12-22:** the user viewed the draft page signed in and confirmed that it looks right.

| # | Gap | Recommendation |
|---|---|---|
| G1 | The classic Word interface wasn't checked: nothing in the code can turn it on (`set_classic_if` has no callers) | **Accept.** Users can't reach it either |
| G2 | "The toolbar isn't redrawn when switching windows in the same mode" wasn't checked in Word or PowerPoint: there's no reliable way to see a redraw | **Accept.** At worst it costs an extra redraw |
| G3 | Tab-delimited import with emoji was checked by unit tests only | **Accept.** The same conversion code passed in the app for memories, glossaries and TMX |
| G4 | Word crashed once (`wwlib.dll`, 0xc0000005) when a script closed a document, after the two-window checks. Not reproduced, cause unknown. An Office update was pending, and Windows classed the crash as an Office module version mismatch | **Accept.** The add-in log shows no error, and Word closed normally in the step 5 check. Watch for reports |
| G5 | Word re-saves `Normal.dotm` when it closes, so the file on the Office PC changed | **Accept.** The Felix toolbar data in it is identical to the backup, and a full copy was kept |
| G6 | The phase 2 log has lower PowerPoint and Excel test counts than step 4 (181 and 88, against 182 and 91) | **Accept.** Step 4 is the record for the tagged files; nothing failed in either run |
| G7 | Excel stayed open without a window after the scripted checks | **Accept.** Caused by the test script's COM connection, as the control run and the step 7 run without one showed |
| G8 | The new Japanese messages weren't reviewed by a native speaker | **Accept.** The notes say so for the Memory Serves messages, and that the "isn't valid UTF-8" message is in English |
| G9 | Draft page not viewed signed in | **View it before publishing**: open the draft while signed in and look at headings and links |
| G10 | PowerPoint: right after start-up, the first Lookup and Get did nothing and showed no message. Probable cause, not proven: the add-in returns silently when PowerPoint doesn't report itself as the active application. PowerPoint had been started in the background by a script. 3.1.0 has the same check | **Accept.** Not new in 3.1.1, and clicking the slide and trying again works. File a P3 issue if it can be reproduced |

## Step 9: publish

- **Published 2026-12-22 06:28 UTC** (user's go): `gh release edit v3.1.1 --draft=false --latest`. "Felix 3.1.1 (unsigned)" at https://github.com/ginstrom/felix-cat/releases/tag/v3.1.1; `releases/latest` answers `v3.1.1`. The notes weren't changed after tagging.
- The public download has the tested installer's SHA-256 (`976AC2A9…1F29D`).
- Manual pages live: `whats-new.html` in English and Japanese answers 200 and mentions 3.1.1.
- **Update check from 3.1.0: PASS.** On the clean VM, the published `Felix_Setup_3.1.0.exe` (hash matches its `SHA256SUMS.txt`) was installed, exit 0, files 3.1.0.0. Help > Check Updates: "A new version of Felix is available: v3.1.1 / You have version 3.1.0. / Open the download page?" Not answered; the VM was then powered off. Evidence: `qa-runs/3.1.1-release/step9/vm-7-check-updates.png`.
