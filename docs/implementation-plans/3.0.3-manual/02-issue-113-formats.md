# 02 - #113: import and export formats in About

Index: [index.md](index.md). Size: XS.

## Objective
About 1.1.2 says Felix imports memories and glossaries in Trados text and Excel formats and exports both as Trados text. The file dialogs offer something different.

## Code evidence (at 754c05f)
`common/ui.h`:
- `get_mem_open_filter` (line 110): Felix memory (`*.xml;*.ftm`), TMX, Trados text, All files.
- `get_gloss_open_filter` (54): Felix glossary (`*.fgloss;*.xml`), Multiterm, Tab-separated text, All files.
- `get_mem_save_filter` (79): Felix, XML, TMX, Trados text, Excel, Tab-separated text.
- `get_gloss_save_filter` (25): Felix, XML, Multiterm 5.5, Multiterm 6.0, Excel, Tab-separated text.

Dispatch to the exporters: `Felix/MemoryWindowFrame.cpp:5005-5031` (TMX, Trados, Excel, tabbed) and `Felix/GlossaryWindowFrame.cpp:2208-2225` (Multiterm 5.5 and 6, Excel, tabbed).

Excel add-in: `ExcelAssist/ExcelAssist/app_strings.xml:47-56` (`Add Glossary`, `Add Memory`; tooltips "Batch adds ... entries to the Felix glossary/memory window"). The manual's `en/excel/trans-mode.html` 8.1.7 and 8.1.8 already describe them.

## Changes
- English: `en/about.html` and `en/1_2.html`: the sentence is replaced by separate lists for opening and saving memories and glossaries, plus the Excel add-in commands.
- Not changed: `en/memwindow/open-memory.html`, `save-memory.html`, `glosswindow/open.html` and `save.html` already match `ui.h`. `jp/memwindow/open-memory.html` also matches.
- Japanese: `jp/about.html` line 104 and `jp/1_2.html` line 87 repeat the wrong claim. They need a translator (see the index, #86). #113 stays open.
- Not documented: opening an Excel file through `All files` (untested, as the issue says).

## Verification
`git diff --numstat`: `about.html` 1/1; `1_2.html` changes only that paragraph. CR counts equal `HEAD` plus added lines. App check A2 run: the four file-type lists pass (s38); Excel Add Memory and Add Glossary pass (s37, recorded only in the release State line).

## Completion criteria
- [x] English pages corrected. Commit ef4f3ee.
- [ ] Japanese sentence (#86).
- [x] A2 run (s37, s38).
