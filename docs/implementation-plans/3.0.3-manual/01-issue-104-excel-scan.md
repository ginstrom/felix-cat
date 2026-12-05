# 01 - #104: Excel next-cell scan description

Index: [index.md](index.md). Size: XS.

## Objective
The Excel Review Mode page and the legacy pages say Set and Next and Get and Next scan "until a cell with text is found or a maximum number of cells has been searched". There is no such number. Say the scan stops at the end of the sheet's used area.

## Code evidence (at 754c05f)
- `ExcelAssist/ExcelAssist/excel_scan_bounds.h:15-25`: last row to scan is `max(LastUsedRow, active row + 30)`, last column `max(LastUsedColumn, 30)`.
- `ExcelAssist/ExcelAssist/FelixExcelIF.cpp:321-366` (`OnLookupNext`): loops from the active cell to those bounds; skips ignored cells (`IsIgnoreCell`, line 712) and hidden cells; if nothing is found it calls `checkNextSheet()` (`:288-315`), which activates the next sheet and repeats, or does nothing on the last sheet.
- `OnSetAndNext` and `OnGetAndNext` (`:428`, `:460`) call `OnLookupNext`.

## Changes
- English: `en/excel/review-mode.html` (2 lines), `en/6_2.html` (2), `en/6_3.html` (2): "a maximum number of cells has been searched" becomes "the end of the sheet's used area is reached".
- Japanese: `jp/excel/review-mode.html`, `jp/6_2.html`, `jp/6_3.html` (2 each): the clause "スキャンの最大範囲（左右上下に5セル×5セルの範囲）に達する" becomes "シートの使用範囲の末尾に達する". The old Japanese text was also wrong (5 x 5 cells). A native-speaker wording check is welcome; it does not block.

## Verification
`git diff --numstat` shows 2/2 per file. CR counts equal `HEAD`. App check A1 run in s37: cases 1 and 2 pass; case 3 (move to Sheet2) fails, a code bug filed as #143; the manual wording stands.

## Completion criteria
- [x] Six files edited, nothing else. Commit 201b0e6.
- [x] A1 run (s37; case 3 failure filed as #143).
