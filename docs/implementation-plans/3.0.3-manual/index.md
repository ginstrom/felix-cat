# Implementation plan: 3.0.3 manual corrections (issues #104, #113, #115, #116)

Source: `docs/release-3.0.3-plan.md`, workstream F (untracked in the main checkout). Feature record: [../../features/3.0.3-manual.md](../../features/3.0.3-manual.md). Branch: `docs/3.0.3-manual`, base `754c05f` (`origin/main`).

Purpose: correct four documentation issues in the manual, English first, then the matching Japanese pages. Corrections only. No code, resource or format changes.

## Shared constraints
- Check every claim against the source at `754c05f` and cite file and line. If it can only be seen in the running app, list it as a pending app check below.
- All pages in scope are UTF-8, without BOM, with CRLF line endings. Keep that. Edit by exact-string replacement on raw bytes. Check the CR count and line count against `HEAD` after each edit (`git show HEAD:<path>`).
- Japanese: change only names, numbers and one-clause facts. A page that needs new Japanese prose goes under #86 and its original issue stays open.
- Plain commit messages ending in the issue ref. No push, no PR, no comments on issues.

## Tasks

| ID | Task file | Outcome | Status |
|---|---|---|---|
| 01 | [01-issue-104-excel-scan.md](01-issue-104-excel-scan.md) | Excel next-cell scan stops at the end of the used area | done, 201b0e6 (EN and JP); A1 run (s37): cases 1 and 2 pass; case 3 fails (no move to Sheet2, a code bug, filed as #143; manual wording stands) |
| 02 | [02-issue-113-formats.md](02-issue-113-formats.md) | About lists memory and glossary formats separately | EN done, ef4f3ee; JP for #86; A2 run: file-type lists pass (s38); Excel Add Memory and Add Glossary pass (s37, recorded only in the release State line) |
| 03 | [03-issue-115-preferences.md](03-issue-115-preferences.md) | Segmentation controls, five pages, spaces | EN done, 2b34092; JP count and separator done, 0aa1c1b; JP controls for #86; A3 run: controls pass, Abbreviations... fails (0x800401F3, Felix.Preferences not registered), sentence reworded (b25ba2d), filed as #144 |
| 04 | [04-issue-116-word-review.md](04-issue-116-word-review.md) | Review Mode names, delete prompt, FAQ, backticks | EN done (item 3 unchanged), 4d8261e; JP Wordfast and tab count, d893caa; rest for #86; A4 run: menu names and captions pass (s37), Delete Record box pass (s38), Alt+Down pass (s40); Preferences names seen for Word and PowerPoint, Excel's not checked in the app |

Tasks are independent and were done in order 01 to 04.

## App checks

Run on 2026-12-05 in sessions s37 (by COM), s38 (COM and clicks) and s40 (Alt+Down from the keyboard), against installed Felix 3.0.2 with its Excel and PowerPoint add-ins, and in Word a Debug `WordAssist.dll` from the 3.0.3 Word work (SHA-256 821E8716...FB625). Evidence: `qa-runs/3.0.3-manual/app-checks-2026-12-05/` (s37), `qa-runs/3.0.3-manual/app-checks-s38/` (s38), `qa-runs/3.0.3-issue-73/fix/recheck-s40/result-review-shortcuts.txt` (s40, A4 Alt+Down). Results per check are in the feature record. Summary:

- A1: cases 1 and 2 pass. Case 3 fails: Felix stays on Sheet1 instead of activating Sheet2. Same in 3.0.2; a code bug, filed as #143. The manual does not mention moving to the next sheet, so its wording stands.
- A2: the four file-type lists pass (s38). Excel's Add Memory and Add Glossary pass (s37); that result is recorded only in the release State line (`docs/features/3.0.3-release.md`), not in a result file.
- A3: both controls present in Word and PowerPoint, and the space-after-period behavior, pass. Abbreviations... fails in both ("Invalid class string", 0x800401F3): filed as #144, sentence reworded (b25ba2d).
- A4: all pass. Word `Felix Preferences` and PowerPoint `User Preferences` were seen in the apps (s38, during A3). Still open: Excel's Preferences menu name was not checked in the app (resource only).

The steps as planned:

**A1 (#104), Excel.** Put text in A1 and AN80 of Sheet1, nothing between. Select A1, run Felix > Look up Next. Expect AN80 selected and looked up. Then on a sheet with text only in A1 and E3, run Look up Next from E3. Expect no move and no message. Add a Sheet2 with text in B2: on Sheet1 (text only in A1 and E3) run Look up Next from E3 and expect Sheet2 to become active (code: `checkNextSheet`, `FelixExcelIF.cpp:288-315`). Confirms the new wording.

**A2 (#113).** Memory window: File > Open, read the file-type list (expect Felix memory, TMX, Trados text, All files). Glossary window: File > Open (Felix glossary, Multiterm, Tab-separated text, All files) and File > Save As (six types). Memory Save As (six types). In Excel, confirm the Felix menu has Add Memory and Add Glossary.

**A3 (#115).** Word: Felix > Felix Preferences > Segmentation tab. Confirm Select space after period (checked by default) and Abbreviations... are there; same in PowerPoint. With a sentence `Done. Next.`, run Look up Next with the box checked and cleared; confirm the selection includes the space only when checked. Click Abbreviations... and confirm an editor opens (the code calls the `Felix.Preferences` COM server, a Python program, `python_tools/FelixPrefEditors/FelixPrefs.py`; the installer script does not obviously register it). If it fails, the Abbreviations sentence needs rewording, and the failure needs its own issue.

**A4 (#116).** Word Review Mode: open the Felix menu and confirm the names `Look Up Next Translation`, `Look Up Current Translation`, `Extend Lookup Selection`, `Delete Translation`, `Restore Translation`. Confirm the menu is `Felix [*]` in Review Mode and `Felix` in Translation Mode. Run Delete Translation and confirm the Delete Record box with `Are you sure you want to delete this record?`. Press Alt+Down in Review Mode and confirm it restores the translation (the manual's key). Check the Preferences menu name in Word (expect Felix Preferences), Excel and PowerPoint (expect User Preferences).

## For #86 (Japanese pages that need a human translator)
- `jp/about.html` and `jp/1_2.html`: the sentence on importing and exporting formats (#113). It must list the formats and the Excel Add Memory and Add Glossary commands in Japanese.
- `jp/5_5.html`, `jp/word/preferences.html`, `jp/ppt/preferences.html`: add the two Segmentation controls (#115). The Japanese resource labels are `ピリオド(".")の後の空白文字を選択` and `省略...` (`WordAssist/WordAssist/AddIn.rc`, `PowerPointAssist/PowerPointAssist/AddIn.rc`, code page 932).
- `jp/word/review-mode.html`: menu names in 6.2.1 (the page says `[次の文の検索]` and `[選択範囲の検索]`; the Japanese resource has `次の訳文の検索` and `訳文の検索`), the `[*]` note (Word 2003 only), and the delete prompt (#116 items 1, 2, 4). Compare against the running Japanese menu first.
- `jp/ppt/preferences.html` says three tabs; the English page says four. Check against the app.

Issues #113, #115 and #116 stay open until then. #104 can close with the PR: A1 passed for the manual's wording.

## Completion criteria
- [x] English corrections made for #104, #113, #115, #116 (item 3 of #116 deliberately unchanged, see the feature record).
- [x] Japanese pages reviewed; fixable items fixed, the rest listed above.
- [x] CRLF and encoding unchanged on every edited file.
- [x] App checks A1 to A4 run (s37, s38, s40), except Excel's Preferences menu name. Failures filed as #143 and #144.
