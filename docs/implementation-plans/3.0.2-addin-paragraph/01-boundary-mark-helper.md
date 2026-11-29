# Step 01: boundary-mark helper and query-trim tests

Plan: [index.md](index.md). Source design: [../../release-3.0.2-plan.md](../../release-3.0.2-plan.md) section C, issue #51.

## Objective
Add the pure helper the write paths need (C1), and pin the #51 query cases with tests in both add-in test programs. Measure the test baseline first.

## Requirements and context
- #51: with the paragraph mark selected, Word's Look up Current Selection sends `The blue lantern is on.` plus a trailing mark (Score 96%), and Get Translation overwrites the ¶. Find Concordance already trims the marks with `trim_concordance_query`; steps 02 and 03 reuse it for lookups and need a way to tell whether one character of a Word or PowerPoint range is a structural mark, to shrink the range they write over.
- Release plan C asks for tests next to `word_boundary_marks_test.cpp`: trailing ¶, trailing cell mark, no mark, mark-only selection.
- **C1 (copy, unchanged):** `common/word_boundary_marks.h` gains `inline bool is_only_word_boundary_marks( const std::wstring &text )`: true if `text` is non-empty and every character satisfies the existing `is_word_boundary_mark`; false for the empty string and for any text with another character (including space, tab, NBSP, `<`, `>`). Does not throw. Word reports the end-of-cell mark as one character whose text is `L"\r\x07"`; that returns true.

## Dependencies and prerequisites
None. Existing code (inspected): `common/word_boundary_marks.h` (header-only: `is_word_boundary_mark` for 0x07, 0x0A-0x0E; `trim_word_boundary_marks`; `has_text_outside_tags`; `trim_concordance_query`; `trim_plain_concordance_query`). Tests: `WordAssist/WordAssist/word_boundary_marks_test.cpp` (compiled by `Test_WordAssist.vcxproj`; defines `CR`, `BEL`, `VT`, etc.) and `Test_PPT/concordance_query_test.cpp` (suite `TrimPlainConcordanceQueryTest`).

## Scope and implementation guidance
1. Baseline: build and run Test_WordAssist and Test_PPT (`Debug|x64`) before any change; record totals in [log.md](log.md).
2. Tests first, in `word_boundary_marks_test.cpp`:
   - `is_only_word_boundary_marks`: true for `CR`, `CR + BEL` (Word cell mark), `BEL`, each of VT/FF/LF/SO; false for `L""`, `L" "`, `L"\t"`, `L"\x00A0"`, `L"x"`, `CR + L"x"`, `L"<"`, `L">"`.
   - #51 query cases through `trim_concordance_query`, plain and HTML: `L"The blue lantern is on." + CR` -> `L"The blue lantern is on."`; cell `L"cell" + CR + BEL` -> `L"cell"`; no mark -> unchanged; mark-only `CR` and `CR + BEL` -> empty; HTML `L"<b>The blue lantern is on." + CR + L"</b>"` -> `L"<b>The blue lantern is on.</b>"`. Skip any case an existing test already covers exactly; name new cases after #51.
3. Tests in `Test_PPT/concordance_query_test.cpp` (new suite, e.g. `PptLookupQueryTest`): PowerPoint's plain lookup text is escaped (`&amp;`, `&lt;`) and paragraph ends are `\r`, line breaks `\x0B`. Show `trim_concordance_query` gives the same as `trim_plain_concordance_query` for `L"spam\r"`, `L"a &lt; b > c\r"`, `L"\x0Bspam\r"`, `L"\r"`; and trims the formatted form `L"<b>spam\r</b>"` -> `L"<b>spam</b>"`. Add `is_only_word_boundary_marks` cases for `L"\r"` (true) and `L"spam"` (false).
4. Implement C1 in `common/word_boundary_marks.h` with a short doc comment in the file's style. Do not change the existing functions.

Exclusions: no add-in source changes (steps 02, 03); no new files or project-file edits (both test files are already compiled).

## Verification
```powershell
$ms = "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe"
& $ms Test_WordAssist\Test_WordAssist\Test_WordAssist.vcxproj /t:Rebuild /p:Configuration=Debug /p:Platform=x64 /m /v:minimal /nologo
Test_WordAssist\Test_WordAssist\x64\Debug\Test_WordAssist.exe --report_level=short
& $ms Test_PPT\Test_PPT.vcxproj /t:Rebuild /p:Configuration=Debug /p:Platform=x64 /m /v:minimal /nologo
Test_PPT\x64\Debug\Test_PPT.exe --report_level=short
```
Red first: the new tests fail to compile (`is_only_word_boundary_marks` undeclared). Green: both programs pass, totals = baseline plus the new cases. Use `runlog` if it works; else record commands and exit codes.

## Completion criteria
- [ ] Baseline totals in log.md.
- [ ] C1 implemented exactly as in the index; existing functions untouched; BOM kept.
- [ ] New tests in both files; red then green recorded.
- [ ] Both test programs pass in `Debug|x64`; totals recorded in log.md.
- [ ] One commit; index row updated with status and hash.

## Execution record
### Run (engineer, 2026-11-29)
- Baseline (before changes), Debug|x64 /t:Rebuild, run directly (no Python, so no runlog): Test_WordAssist 177 cases / 528 assertions pass; Test_PPT 111 / 366 pass. Builds first needed `Dependencies.local.props` in the worktree (not committed) and a one-time WordAssist.vcxproj build for the generated AddIn.h.
- Red: tests added first; incremental Test_WordAssist build failed with C3861 `is_only_word_boundary_marks` identifier not found.
- Green: C1 added to `common/word_boundary_marks.h` (existing functions untouched, BOM kept). Test_WordAssist /t:Rebuild: 184 cases / 549 assertions pass (+7). Test_PPT /t:Rebuild: 114 / 373 pass (+3).
- New tests: `word_boundary_marks_test.cpp` (2 for the helper, 5 `issue_51_*` query cases); `concordance_query_test.cpp` suite `PptLookupQueryTest` (3).
- Deviations: none. Later steps: Test_WordAssist build needs WordAssist.vcxproj built first in a fresh worktree; `Dependencies.local.props` needs FelixTlbDir for Test_PPT/PowerPointAssist.
