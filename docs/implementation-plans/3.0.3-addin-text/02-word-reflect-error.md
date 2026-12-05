# 02 - #94 (part): Word, the error from Reflect Trans Edits names the wrong command

Index: [index.md](index.md). Source: release plan section "D. Office add-in text", #94. Feature record: [../../features/3.0.3-addin-text.md](../../features/3.0.3-addin-text.md).

## Objective
When Reflect Trans Edits fails after `OnAutoTransFuzzyAction` runs it (Review Mode, menu item or shortcut), the error names Reflect Trans Edits, not "Auto translating until next fuzzy segment". Translate to Fuzzy keeps its text. Nothing else changes.

## Requirements (local copy)
- Give Reflect Trans Edits its own error text when `OnAutoTransFuzzyAction` runs it.
- **Stays open:** whether to disable translation history while it's unavailable (#14), and the COM error on Get.
- Tests: fake Word/Felix behind the existing `translation_host` interface (one shared fake, `fake_host`).

## Existing code (inspected at 9ef408b, which includes #73)
- `WordAssist/WordAssist/WordController.cpp` `OnAutoTransFuzzyAction`: if `! ( get_classic_if() || m_is_trans_mode )` it returns `OnTrans2MemAction( as_plaintext )` inside the same `try`, so the shared `CATCH_ALL("Action: Auto translating until next fuzzy segment")` reports its errors. `OnTrans2MemAction` has no `try` of its own.
- The menu item `m_menu_auto_trans_fuzzy` is labelled "Reflect Tr&ans Edits" (`IDS_MENU_TRANS_TO_MEMORY`) in the new menu; `OnAutoTransFuzzy` (menu) and the key mapper call `OnAutoTransFuzzyAction`.
- Every `CATCH_ALL` action text in `WordController.cpp` is an English literal, and the error box around it ("COM Error", "Call to Felix.WordInterface on automation server failed.") is English only.

## Design
- `translation_host` gets `reflect_trans_edits( bool )` (runs `OnTrans2MemAction`; errors are thrown) and `report_error( action )` (called inside a catch block; reports the exception being handled, naming `action`).
- `translation_commands` gets `runs_reflect_trans_edits( classic_if, trans_mode )` (the old condition, unchanged), the two action texts, and `translate_to_fuzzy_or_reflect( reflect, as_plaintext )`, which runs one command and, if it throws, calls `report_error` with that command's text.
- `WordController::report_current_exception( action )` rethrows inside `try` and uses the same handlers as `CATCH_ALL` (`CATCH_ALL_TEXT`), so the dialogs, logging and return values are as before; only the action line differs. Exception types that `CATCH_ALL` didn't catch still go to the caller.
- New text: `Action: Reflecting translation edits in the memory (Reflect Trans Edits)`. **English only, as a literal, like every other action line** (the dialog around it is English only), so no string IDs were added (the 910-929 range is unused).

## Steps
1. **Red:** five tests in `translation_commands_test.cpp` (suite `test_translate_to_fuzzy_or_reflect`), with `fake_host` extended. The first version of `translate_to_fuzzy_or_reflect` uses the old text for both commands. Record the failures.
2. **Green:** the Reflect Trans Edits text; tests unchanged (checksums compared).
3. **Mutation:** break each part in turn.

## Not covered by unit tests
`WordController.cpp` (not compiled by `Test_WordAssist`): passing the classic-menu setting and mode, `command_host::reflect_trans_edits`/`report_error`, and `report_current_exception` with the real handlers. App check: see the feature record.

## Completion
- [x] red, green, mutation recorded; WordAssist builds; committed.

## Execution record

Evidence: `MAIN\qa-runs\3.0.3-addin-text\` (`baseline\addins-word`, `red\addins`, `green\addins`, `mutation\mutation-Word.txt`, `final\addins`).

- **Baseline** (9ef408b): Test_WordAssist 216 of 216 (653 assertions). A first baseline run was spoiled by edits made during the build and was rerun on the original files.
- **Red:** 5 new cases; **1 failed** (`reflect_error_names_reflect_trans_edits`, 2 assertions); the other 220 passed. WordAssist `Debug|x64` built with the wiring.
- **Green:** 221 of 221 (672 assertions); test file unchanged (SHA-256).
- **Mutation:** W1-W6, 6 of 6 caught; header restored (hash compared).
- **Final** (7112ece, full rebuild): 221 of 221 (672 assertions). Commit daf142e.
