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
| 01 | [01-issue-104-excel-scan.md](01-issue-104-excel-scan.md) | Excel next-cell scan stops at the end of the used area | done, 201b0e6 (EN and JP); check A1 pending |
| 02 | [02-issue-113-formats.md](02-issue-113-formats.md) | About lists memory and glossary formats separately | EN done, ef4f3ee; JP for #86; check A2 pending |
| 03 | [03-issue-115-preferences.md](03-issue-115-preferences.md) | Segmentation controls, five pages, spaces | EN done, 2b34092; JP count and separator done, 0aa1c1b; JP controls for #86; A3 run: controls pass, Abbreviations... fails (0x800401F3, Felix.Preferences not registered), sentence reworded, issue being drafted |
| 04 | [04-issue-116-word-review.md](04-issue-116-word-review.md) | Review Mode names, delete prompt, FAQ, backticks | EN done (item 3 unchanged), 4d8261e; JP Wordfast and tab count, d893caa; rest for #86; check A4 pending |

Tasks are independent and were done in order 01 to 04.

## Pending app checks (not run: no Felix, Word, Excel or PowerPoint in this task)

**A1 (#104), Excel.** Put text in A1 and AN80 of Sheet1, nothing between. Select A1, run Felix > Look up Next. Expect AN80 selected and looked up. Then on a sheet with text only in A1 and E3, run Look up Next from E3. Expect no move and no message. Add a Sheet2 with text in B2: on Sheet1 (text only in A1 and E3) run Look up Next from E3 and expect Sheet2 to become active (code: `checkNextSheet`, `FelixExcelIF.cpp:288-315`). Confirms the new wording.

**A2 (#113).** Memory window: File > Open, read the file-type list (expect Felix memory, TMX, Trados text, All files). Glossary window: File > Open (Felix glossary, Multiterm, Tab-separated text, All files) and File > Save As (six types). Memory Save As (six types). In Excel, confirm the Felix menu has Add Memory and Add Glossary.

**A3 (#115).** Word: Felix > Felix Preferences > Segmentation tab. Confirm Select space after period (checked by default) and Abbreviations... are there; same in PowerPoint. With a sentence `Done. Next.`, run Look up Next with the box checked and cleared; confirm the selection includes the space only when checked. Click Abbreviations... and confirm an editor opens (the code calls the `Felix.Preferences` COM server, a Python program, `python_tools/FelixPrefEditors/FelixPrefs.py`; the installer script does not obviously register it). If it fails, the Abbreviations sentence needs rewording, and the failure needs its own issue.

**A4 (#116).** Word Review Mode: open the Felix menu and confirm the names `Look Up Next Translation`, `Look Up Current Translation`, `Extend Lookup Selection`, `Delete Translation`, `Restore Translation`. Confirm the menu is `Felix [*]` in Review Mode and `Felix` in Translation Mode. Run Delete Translation and confirm the Delete Record box with `Are you sure you want to delete this record?`. Press Alt+Down in Review Mode and confirm it restores the translation (the manual's key). Check the Preferences menu name in Word (expect Felix Preferences), Excel and PowerPoint (expect User Preferences).

## For #86 (Japanese pages that need a human translator)
- `jp/about.html` and `jp/1_2.html`: the sentence on importing and exporting formats (#113). It must list the formats and the Excel Add Memory and Add Glossary commands in Japanese.
- `jp/5_5.html`, `jp/word/preferences.html`, `jp/ppt/preferences.html`: add the two Segmentation controls (#115). The Japanese resource labels are `ピリオド(".")の後の空白文字を選択` and `省略...` (`WordAssist/WordAssist/AddIn.rc`, `PowerPointAssist/PowerPointAssist/AddIn.rc`, code page 932).
- `jp/word/review-mode.html`: menu names in 6.2.1 (the page says `[次の文の検索]` and `[選択範囲の検索]`; the Japanese resource has `次の訳文の検索` and `訳文の検索`), the `[*]` note (Word 2003 only), and the delete prompt (#116 items 1, 2, 4). Compare against the running Japanese menu first.
- `jp/ppt/preferences.html` says three tabs; the English page says four. Check against the app.

Issues #113, #115 and #116 stay open until then. #104 can close after A1.

## Completion criteria
- [x] English corrections made for #104, #113, #115, #116 (item 3 of #116 deliberately unchanged, see the feature record).
- [x] Japanese pages reviewed; fixable items fixed, the rest listed above.
- [x] CRLF and encoding unchanged on every edited file.
- [ ] Pending app checks A1 to A4 run (owner).
