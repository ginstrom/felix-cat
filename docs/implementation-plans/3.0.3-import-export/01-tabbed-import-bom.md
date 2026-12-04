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

