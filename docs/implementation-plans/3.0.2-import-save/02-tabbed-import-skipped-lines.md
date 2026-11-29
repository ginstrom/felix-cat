# 02 - #36: tab-delimited import reports lines without a tab

Index: [index.md](index.md). Design: [release plan, section D, #36](../../release-3.0.2-plan.md). Issue: ginstrom/felix-cat#36 (P3). Depends on: none. Size: XS. Tier: sonnet, routine (take care with the .rc encoding).

## Objective
When a tab-delimited glossary import skips lines that have no tab, the status bar says how many it skipped. Today it only says `Loaded 2 records from file [text file]`.

## Requirements (local copy)
- Issue repro: a 4-line text file, 2 lines `term<TAB>translation` and 2 lines without a tab, imported as tab-delimited text into a glossary. Expected: a note that 2 lines were skipped.
- Release plan: count lines that have no tab and report "Loaded N records; skipped M lines without a tab".
- D4 (planner assumption): the note goes in the status bar, where the "Loaded N records" message is today. No message box.
- Blank lines are not "lines without a tab". A file with a trailing newline, or with CRLF line ends, must not report skipped lines.

## Contract produced (identical to the index: C2)
`CTabbedTextImporter` gains `size_t skipped_lines() const;`. It counts the lines passed to `add_record` that are not blank (after trimming whitespace and a U+FEFF BOM) and contain no tab. Blank lines, including the empty pieces that splitting on `"\r\n"` produces, are not counted. Lines that have a tab behave as today. String **504** `IDS_IMPORT_SKIPPED_LINES`: EN `"Loaded %1 records from file [%2]; skipped %3 lines without a tab."`, JP `"ファイル[%2]から %1 エントリを読み込みました。タブのない %3 行をスキップしました。"`. `%1` = records loaded, `%2` = the file's name (`file::CPath::FindFileName`), `%3` = `skipped_lines()`. `GlossaryWindowFrame::import_tabbed_text` and `CManagerWindow::import_tabbed_text` show it in the status bar after the import, only when `skipped_lines() > 0`.

## Existing code (inspected at 8b33385)
- `Felix/TabbedTextImporter.h/.cpp`: `add_record(const wstring line)` splits on `\t` and returns early if there are fewer than 2 items. `add_records(text)` splits on `is_any_of(L"\r\n")`, which yields an empty piece between `\r` and `\n`, then calls `OnProgressDoneLoad(m_memory->size())`. That call shows `IDS_DONE_LOADING` "...Done! Loaded %1 records from file [%2]." with the literal file name `text file`. `load_file(filename, input)` decodes the file and calls `add_records`. A Unicode file may keep its U+FEFF at the start of the first line.
- `Felix/TabbedTextImporter_test.cpp`, suite `TestCTabbedTextImporter`. `add_record` can be called with a `NULL` listener; `add_records`/`load_file` need `CMockListener`. `InputDeviceFake::set_view(string)` feeds file content.
- `Felix/GlossaryWindowFrame.cpp` `import_tabbed_text` (~228) and `Felix/ManagerWindow.cpp` `CManagerWindow::import_tabbed_text` (~1176). The glossary frame's status bar is reached through `user_feedback(CString / tstring)`; the manager's through its `m_statusbar` (`CFelixStatusBar`, which has `user_feedback`). Format with `CString::FormatMessage(IDS_IMPORT_SKIPPED_LINES, …)` or the existing `system_message(id, …)` helper. Number formatting like `CFelixStatusBar::final_feedback` (`CNumberFmt`) is optional.
- **`ManagerWindow.cpp` is owned by workstream E** (#30, #37), in parallel. Change only the body of `CManagerWindow::import_tabbed_text` (two or three lines) so the merge stays trivial.

## Scope and implementation guidance
Tests first, in `TabbedTextImporter_test.cpp`:
1. The issue's 4-line file (2 with a tab, 2 without), through `add_records` (CRLF) and through `load_file` with `InputDeviceFake`: 2 records, `skipped_lines() == 2`.
2. CRLF and LF files with a trailing newline and a blank line in the middle: `skipped_lines() == 0`.
3. A whitespace-only line is not counted. A line with a BOM and no tab is counted once.
4. Existing tests still pass.

Then implement C2 in the importer and add the status-bar note in both callers. Add string 504 (see below). Don't change `IDS_DONE_LOADING` or the progress listener interface.

### String resource 504
- `Felix/resource.h` (ASCII, CRLF): `#define IDS_IMPORT_SKIPPED_LINES        504`, after `IDS_REPLACE_REJECTED_MSG 503`.
- `Felix/FelixENG.rc` (CRLF): in the STRINGTABLE block that ends with `IDS_REPLACE_REJECTED_MSG` and `IDS_SCORE` (~1478), add `    IDS_IMPORT_SKIPPED_LINES "Loaded %1 records from file [%2]; skipped %3 lines without a tab."`.
- `Felix/FelixJPN.rc` (**cp932**, CRLF): the matching line, after `IDS_REPLACE_REJECTED_MSG` (~1511), with the JP text from C2, encoded as cp932.
- Edit byte-exact with perl raw I/O under Git Bash. For the JP line, generate the cp932 bytes, for example with `printf '%s' "<utf-8 text>" | iconv -f utf-8 -t cp932` captured into the perl substitution, or with perl's `Encode::encode('cp932', …)`. Then check `git diff --stat` (2–3 lines per file) and `iconv -f cp932 -t utf-8 Felix/FelixJPN.rc | grep IDS_IMPORT_SKIPPED_LINES`.
- Rebuild both language DLLs and copy them to `Felix\Testing\lang\` before running tests.

## Shared constraints (copied from the index)
- Test first. Tests are Boost.Test in `Felix\Testing\Felix.exe` (`Testing|Win32`, which defines `_DEBUG`, so `ATLASSERT` is live).
- `Dependencies.local.props` must be in the worktree root (copy it from the main checkout once).
- Build from PowerShell: `$ms = "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe"`. `& $ms "Felix\EngResource\Felix English.vcxproj" /p:Configuration=Unicode_Debug /p:Platform=Win32 /m /v:minimal /nologo`, the same for `"Felix\JpnResource\Felix Japanese.vcxproj"`, then `& $ms Felix\Felix.vcxproj /p:Configuration=Testing /p:Platform=Win32 /m /v:minimal /nologo`, then `New-Item -ItemType Directory -Force Felix\Testing\lang | Out-Null; Copy-Item Felix\Unicode_Debug\lang\*Resource.dll Felix\Testing\lang\ -Force`.
- Run tests with `powershell -ExecutionPolicy Bypass -File tools\run-test-suites.ps1 [-Only TestCTabbedTextImporter]`.
- New string IDs: 504–519 only (E uses 520–539). This step uses 504.
- Source files are UTF-8 with BOM. `runlog` is likely unavailable; record commands and exit codes here.
- Don't push or comment on GitHub. Commit message ends with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` unless your brief says otherwise.

## Verification
- New tests fail first (no `skipped_lines`, or it returns 0), then `TestCTabbedTextImporter` passes. The full `run-test-suites.ps1` run passes against the baseline in log.md plus the new cases.
- `Felix\Felix.vcxproj` also builds `Unicode_Debug|Win32` (it uses the new string ID).
- The .rc diff is exactly the new lines; FelixJPN.rc decodes as cp932.
- Manual (QA, deferred): GLS-010 / F-GLS-011. The status bar reads `Loaded 2 records from file [<name>]; skipped 2 lines without a tab.`, both from the Glossary window's File > Open (tab-delimited) and from the Glossary Manager's import.

## Completion criteria
- [x] Tests written first, failing, then passing.
- [x] `skipped_lines()` per C2; status-bar note in both callers only when > 0.
- [x] String 504 in resource.h, FelixENG.rc and FelixJPN.rc (cp932 intact); DLLs rebuilt.
- [x] Full suite run green against the baseline. Commands and exit codes recorded.
- [x] Committed (`#36`). Index row 02 updated.

## Execution record

### Step 02 (engineer, sonnet)
Red: added 9 `skipped_lines_*` cases to `TabbedTextImporter_test.cpp` (initial zero; the issue's 2-with/2-without file via `add_records` CRLF and via `load_file`; CRLF and LF with a blank line and trailing newline give 0; whitespace-only (incl. U+3000) and BOM-only lines give 0; BOM + text with no tab counts once; line with a tab not counted). With a stub `skipped_lines()` returning 0 (`Testing|Win32` build exit 0), `-Only TestCTabbedTextImporter` failed exactly the 3 cases that expect 2/2/1; the other 6 pass vacuously, as expected for a zero stub.

Green: `CTabbedTextImporter` has `m_skipped_lines` and `skipped_lines()`; `add_record` counts a line with fewer than 2 items unless it is blank (only whitespace, U+3000 or U+FEFF). `GlossaryWindowFrame::import_tabbed_text` and `CManagerWindow::import_tabbed_text` format string 504 (`IDS_IMPORT_SKIPPED_LINES`: records loaded, file name via `CPath::FindFileName`, skipped count) after the import, only when `skipped_lines() > 0`, using `user_feedback` / `m_statusbar.user_feedback`. String 504 added to `resource.h`, `FelixENG.rc` and `FelixJPN.rc` (cp932 bytes written with perl `Encode`; `iconv -f cp932 -t utf-8` shows the C2 text; each .rc diff is one added line). `IDS_DONE_LOADING` and the listener interface are unchanged.

Results: both language DLLs (`Unicode_Debug|Win32`) exit 0 and copied to `Felix\Testing\lang\`; `Felix.vcxproj Testing|Win32` exit 0; `-Only TestCTabbedTextImporter` 16 assertions, 0 failures; full `tools\run-test-suites.ps1` exit 0: 302 suites, 2381 assertions (2372 + 9 new), 0 failures. `Felix.vcxproj Unicode_Debug|Win32` exit 0. Manual GLS-010 / F-GLS-011 deferred to QA.

Deviations: none. Note for later steps: the `Felix\TabbedTextImporter.h` change recompiled everything including `ManagerWindow.cpp`, which is workstream E's file; my edit there is only the end of `CManagerWindow::import_tabbed_text`. Helper tip: bash command substitution strips CR, and perl `\r` in the tool call arrived mangled; use `chr(13)`/`chr(92)` and a splice script for CRLF files.
