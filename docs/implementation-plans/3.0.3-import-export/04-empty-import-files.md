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

