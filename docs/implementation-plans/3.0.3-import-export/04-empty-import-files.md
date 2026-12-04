# Step 04: empty import files (#72)

Index: [index.md](index.md). Design: release plan section B, #72.

## Objective

A zero-byte Multiterm 5.5 or 6.0 file gives the existing "The file is empty or corrupt" message (`IDS_CORRUPT_FILE`), not a raw exception. Trados and TMX importers get the same check if it's all they need.

## Context

`CTabbedTextImporter::load_file` already does this (#35):
```cpp
if (input->get_size(filename) == 0) { throw except::CException( IDS_CORRUPT_FILE ) ; }
```
`CImportMultitermFile::import` (`Felix/ImportMultitermFile.cpp`) calls `input->ensure_file_exists`, then picks Multiterm 6 (BOM_LE) or 5.5. Both then map the file with `file::view::create_view_readonly`, which fails on a zero-byte file with a raw error. A zero-byte file has no byte order mark, so it goes the 5.5 way; one check at the top of `import` covers both versions. Callers: `GlossaryWindowFrame::import_multiterm` and `CManagerWindow` (line ~1213).

Other importers, same cause: `trados_data_importer::open_data_source` (`Felix/data_importer.cpp`: `m_view.create_view_readonly` after `get_size`) and `CTMXReader::load_tmx_memory` (`Felix/TMXReader.cpp`: `create_view_char` and friends).

## Scope

1. `CImportMultitermFile::import`: after `ensure_file_exists`, `if (input->get_size(file_name) == 0) throw except::CException(IDS_CORRUPT_FILE);`.
2. **Trados and TMX:** write the failing tests first. If a zero-byte file there is fixed by the same check at the top of `open_data_source` / `load_tmx_memory` (throwing `IDS_CORRUPT_FILE`), add it, and check the callers show the message (read `MemoryWindowFrame::import_trados`, `import_tmx` and the `CManagerWindow` versions: do they catch `CException` and notify?). **If either needs more than that check** (for example a caller doesn't catch and the fix means changing the caller, or the file also needs another check), **don't fix it**: leave that importer alone and write a draft issue text in the execution record and the feature doc ("Draft issues"), not posted.
3. Don't change what happens for non-empty files.

## Verification (write these first)

- `ImportMultitermFile_test.cpp`: `InputDeviceFake` with `m_size = 0` (its default), `m_bom` `file::BOM_UNKNOWN`: `importer.import(name, input)` throws `except::CException`; check the exception's message is the `IDS_CORRUPT_FILE` text (see how other tests inspect `CException`, or use `BOOST_CHECK_EXCEPTION`). Also with `m_bom = file::BOM_LE` and size 0. Also: a non-empty fake still doesn't throw this error (use the 6.0 text path; `import_multiterm_6_text` has `UNIT_TEST` handling that skips the dialog; `import_multiterm_55` pops a dialog, so only check the empty cases through `import`).
- Trados: a real zero-byte temp file (`test_temp_dir.h`, `TestTempDir`) passed to `open_data_source` throws `CException`. `data_importer_test.cpp` shows how.
- TMX: `InputDeviceFake` with size 0 passed to `load_tmx_memory` throws `CException`.

Expected before the fix: the 5.5 and 6.0 tests fail (no exception from the fake, because the fake's view is null, or a different failure: record exactly what happens); likewise the Trados and TMX ones. Record the counts. Mutations: remove the check; check `< 1` vs `== 0` is equivalent, so instead mutate to check the size only for 5.5 (not BOM_LE); throw a different message id. Each must fail a test.

## Completion criteria

- [ ] Red, green and mutation results in the execution record, per importer.
- [ ] For each of Trados and TMX: either fixed and tested, or a draft issue text with the reason.
- [ ] Committed with the step ID; index updated.

## Execution record

Evidence folder: `qa-runs/3.0.3-import-export/` (main checkout, not committed). "Ran" is the runner's count for the suite.

- **Red** (`tests-red`, `tests-red3`, unfixed code): all four new tests were aborted by an assertion in `common/File.h` while mapping the file (`file_handle.is_valid()` for the Multiterm tests, `! map_handle.is_null()` for Trados), which is the raw failure the issue shows:
  - `TestCImportMultitermFile`: `multiterm_zero_byte_file_is_corrupt` and `multiterm_zero_byte_file_with_utf16_marker_type_is_corrupt` (2 aborted).
  - `test_trados_data_importer/zero_byte_file_is_corrupt` (1 aborted).
  - `CTMXReaderTestCase/zero_byte_file_is_corrupt` (1 aborted; the test was first put in the wrong suite, saw no failure, and was moved before the red run recorded here).
- **Green** (`tests-green-full`): `TestCImportMultitermFile` Ran 20, `test_trados_data_importer` Ran 6, `CTMXReaderTestCase` Ran 8; no failures.
- **Trados and TMX:** both needed only the same check at the top of `trados_data_importer::open_data_source` and `CTMXReader::load_tmx_memory`, so both are fixed here. The Trados callers (`MemoryWindowFrame::import_trados`, `CManagerWindow::import_trados`) already catch `CException` and show it. The TMX callers don't catch: the exception goes to the window's message handler, which shows it. **Observation, not fixed:** `MemoryWindowFrame::import_tmx(file, input)` adds an empty memory to the model before loading, so any exception while loading a TMX file (this one, or a broken file) leaves that empty memory open. That was true before this step. Draft issue text is in the feature doc.
- **Not covered:** a Multiterm 6.0 file that holds only a byte order mark (2 bytes) is not "zero-byte" and isn't tested. A zero-byte file has no byte order mark, so the check in `CImportMultitermFile::import` covers 5.5 and 6.0 together; the `BOM_LE` test checks the check isn't skipped for that marker type.
