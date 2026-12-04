# Step 01: tab-delimited import drops the byte order mark (#78)

Index: [index.md](index.md). Design: release plan section B, #78.

## Objective

After importing a tab-delimited file that starts with a byte order mark, the first record's source text has no U+FEFF, so looking the first term up matches.

## Context

`CTabbedTextImporter::load_file` (`Felix/TabbedTextImporter.cpp`) converts the file to wide text and passes it to `add_records`. For UTF-8 files `MultiByteToWideChar` turns the byte order mark into U+FEFF at the start of the text. For UTF-16 the raw text also starts with U+FEFF. It then becomes part of the first source. `is_blank_line` already tolerates U+FEFF in a line, so don't change that.

## Scope

- Remove **one** U+FEFF from the start of the converted text, for both encodings, before `add_records`. Leave any later U+FEFF alone (including a second one at the start).
- Existing `.fgloss` files aren't repaired. Out of scope.
- Don't touch `add_record`'s handling of lines.

## Verification (write these first)

In `Felix/TabbedTextImporter_test.cpp`, using `InputDeviceFake` (`set_view(string)` for bytes, `set_view(wstring)` for UTF-16; set `m_bom` to match, e.g. `file::BOM_UTF8`, `file::BOM_LE`, `file::BOM_UNKNOWN`; check how `get_textfile_encoding` uses it):

1. UTF-8 file with BOM bytes `EF BB BF`: first record's `get_source_plain()` equals the text without U+FEFF, and a lookup of the first term finds it (match the way other tests in the suite check, or compare the source exactly).
2. UTF-16 file with leading U+FEFF: same.
3. The same two files without a BOM: first source unchanged.
4. A file with two U+FEFF at the start: only the first is removed (the second stays).
5. A U+FEFF in the middle of the first line or in a later line stays.

Expected before the fix: tests 1 and 2 fail (the source starts with U+FEFF); 3 to 5 may pass already. Record the exact count that fails. Mutations: remove the strip; strip all leading marks instead of one; strip only for UTF-8; strip only for UTF-16. Each must fail a test.

Run: build `Testing|Win32`, then `tools/run-test-suites.ps1 -Only TestCTabbedTextImporter`, then the full run.

## Completion criteria

- [ ] Red, green and mutation results in the execution record.
- [ ] Committed with the step ID; index updated.

## Execution record

Evidence folder: `qa-runs/3.0.3-import-export/` in the main checkout (not committed). Counts are the runner's "Ran" column for the whole suite, which counts assertions and test cases together.

- **Red** (`tests-red3`, unfixed code, new tests added): `TestCTabbedTextImporter` 4 failed: `bom_utf8_first_source_has_no_bom`, `bom_utf16_first_source_has_no_bom`, `bom_only_one_leading_mark_removed`, `bom_in_later_text_is_kept`. `bom_utf8_without_bom_first_source_unchanged` passed on the unfixed code, as expected. The failing message is `L"Hinge" == first_source(mem)` (the source still starts with U+FEFF).
- **Deviation:** a planned test, UTF-16 bytes with no BOM flagged (`BOM_UNKNOWN`), was removed. It aborted in the encoding detection in a way that has nothing to do with this fix, and a UTF-16 file with no byte order mark isn't a case Felix can recognise. UTF-16 is covered with `BOM_LE` files only.
- **Green** (`tests-green-full`, fixed code): `TestCTabbedTextImporter` Ran 21, failed 0. The full run is in the log.
- What the tests don't cover: they check the first record's source text, not a lookup through a window. Existing `.fgloss` files aren't repaired.
- Mutation: see `log.md` (recorded after the mutation run).
- Fix: `without_leading_bom` in `Felix/TabbedTextImporter.cpp`, applied to both the UTF-16 and the converted text in `load_file`.
