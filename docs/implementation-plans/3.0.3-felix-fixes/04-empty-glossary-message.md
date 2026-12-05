# 04 - #74: "The glossary is empty" appears only when no glossary is open

Index: [index.md](index.md). Source: release plan section "E. Felix fixes", #74, and decision 3. Feature record: [../../features/3.0.3-felix-fixes.md](../../features/3.0.3-felix-fixes.md). Depends on: 03 (same `.rc` files).

## Objective
The message says what really happened: no glossary is open. Saving an open but empty glossary keeps working.

## Requirements (local copy)
- Decision 3: **change the message to "No glossary is open"** and the Japanese text. Keep the check (`m_model->empty()`) and the string ID.
- Test that an open but empty glossary can still be saved.
- Shared constraints: see the index (`.rc` cp932 byte-exact; language DLLs rebuilt as `Unicode_Release` and copied before tests).

## Existing code (inspected at ba837e3)
- `Felix/GlossaryWindowFrame.cpp` `on_file_save_as` (~line 478): if `m_model->empty()`, logs and calls `user_feedback(IDS_GLOSSARY_EMPTY_NO_SAVE)`; otherwise `save_memory_as(first memory)`, which shows a real file dialog (not usable in unit tests).
- `IDS_GLOSSARY_EMPTY_NO_SAVE` = 543. EN (`FelixENG.rc` ~1486) `"The glossary is empty, so there is nothing to save"`; JP (`FelixJPN.rc` ~1519) `"用語集が空のため、保存するものがありません"`.
- Test: `Felix/GlossaryWindowFrame_test.cpp` `test_save_as_empty_glossary_gives_feedback` compares the sensing variable with the string.
- `CCommonWindowFunctionality::save_memory_as_file(mem, file_name)` saves without a dialog.

## Contract (copied from the index)
- C4: `IDS_GLOSSARY_EMPTY_NO_SAVE` (543) text: EN `"No glossary is open"`, JP `"開いている用語集がありません"`. The check (`m_model->empty()`) doesn't change.

## Steps
1. **Red:** a test that the English text is `No glossary is open` and the Japanese one (loaded from `JpnResource.dll`) is C4's. Tests that an open, empty glossary isn't treated as "no glossary" (`m_model->empty()` is false) and that `save_memory_as_file` writes it (file exists, reloads with 0 records). Run; record which fail.
2. **Green:** change both strings; rebuild and copy the DLLs.
3. **Mutation:** revert each string in turn (rebuild the DLL each time).

## Not covered by unit tests
The Save As dialog itself. App check: with no glossary open, the message reads as C4 (EN and JP); with an empty glossary open, Save As shows the Save dialog and writes a 0-record file.

## Completion
- [ ] red, green, mutation recorded; suite passes; index updated; committed.

## Execution record

Evidence: `MAIN\qa-runs\3.0.3-felix-fixes\` (`red\`, `green\`, `mutation\`).

- **Red** (`red\tests\TestNoGlossaryOpenMessage.*`): 4 cases, **2 failed** (both texts). `empty_open_glossary_is_not_refused` and `empty_open_glossary_saves` passed (behaviour kept, as required).
- **Green:** C4 in both `.rc` files; all 4 pass, and the existing `test_save_as_empty_glossary_gives_feedback` still passes.
- **Mutation:** M4e (English text back) and M4f (Japanese text changed) killed.
- **Not covered:** the Save As dialog itself (a real file dialog); the save test uses `save_memory_as_file`, the step after the dialog.
- **Review nit:** the log message for #74 now reads "Glossary Save As: no glossary is open", matching the new text.
