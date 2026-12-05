# 03 - #115: Preferences pages

Index: [index.md](index.md). Size: S.

## Objective
1. The Word and PowerPoint Segmentation tab has two controls the manual omits.
2. The legacy Preferences page says four property pages and lists five.
3. The Algorithms text says word-based matching suits words separated by commas.

## Code evidence (at 754c05f)
1. `WordAssist/WordAssist/AddIn.rc:122-123` and `PowerPointAssist/PowerPointAssist/AddIn.rc:113-114`: `Select space after &period` (`IDC_SELECT_SPACES`) and `Abbre&viations...` (`IDC_ABBREVIATIONS`). Excel's dialog (`ExcelAssist/ExcelAssist/AddIn.rc:64-75`) has neither, so `en/excel/preferences.html` is left alone.
   - Default on: `WordAssist/WordAssist/app_state.cpp:86`, `PowerPointAssist/PowerPointAssist/app_state.cpp:90`.
   - Effect: `WordAssist/WordAssist/WordParser.cpp` (a UTF-16 file) lines 1046 and 1100 add the following space to the selection when set; `PowerPointAssist/PowerPointAssist/TextRangeParser.cpp:151` drops it when cleared.
   - Abbreviations: `common/abbreviations.h` ("abbreviations that do not signify segment-end"), defaults in `common/abbreviations.cpp:21-26` (Mr., Mrs., Ms., Dr., e.g., i.e.), loaded from `abbreviations.txt` (`WordAssist/WordAssist/WordController.cpp:253`). The button calls the `Felix.Preferences` COM method `EditAbbreviations` (`WordAssist/WordAssist/Properties.h:272-283`), implemented in Python (`python_tools/FelixPrefEditors/abbrev_editor.py`, one abbreviation per line).
2. The legacy page `en/3_2_11.html` lists five links; `en/memwindow/preferences.html:79` already says five.
3. `Felix/match_maker.h:20-33` (`detect_match_algo`): Asian text uses the character algorithm; text with spaces uses the word algorithm.

## Changes
- English: `en/word/preferences.html` and `en/ppt/preferences.html` (two entries each, after Double-byte Characters), `en/5_5.html` (two list items), `en/3_2_11.html` (count and separator), `en/memwindow/preferences.html` (separator).
- Japanese: `jp/3_2_11.html`: `4つの` to `5つの`, and `カンマで区切ることができる` to `空白で区切られている` (the character-based entry on the same page already uses `空白`).
- Japanese, not done (#86): the two controls on `jp/5_5.html`, `jp/word/preferences.html` and `jp/ppt/preferences.html`. #115 stays open.

## Verification
CR counts equal `HEAD` plus the added lines. App check A3 run in s38: both controls and the space-after-period behavior pass in Word and PowerPoint; Abbreviations... fails in both ("Invalid class string", `Felix.Preferences` not registered), filed as #144, and the manual sentence was reworded (b25ba2d).

## Completion criteria
- [x] English pages. Commit 2b34092.
- [x] Japanese count and separator. Commit 0aa1c1b.
- [ ] Japanese control entries (#86).
- [x] A3 run (s38; Abbreviations... failure filed as #144).
