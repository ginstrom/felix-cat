# 01 - #80 (part) and #105: PowerPoint Felix menu labels

Index: [index.md](index.md). Source: release plan section "D. Office add-in text", #80 and #105. Feature record: [../../features/3.0.3-addin-text.md](../../features/3.0.3-addin-text.md).

## Objective
In both languages and both modes, at startup and after a mode switch, a language change or Preferences > OK, the Get/Set items and the mode item of the PowerPoint Felix menu name the command they run. Text only: the commands, their order, icons and shortcuts don't change.

## Requirements (local copy)
- #80 (part): swap back the two swapped assignments in `set_english_trans_menu_text()` and `set_english_review_menu_text()`. **Stays open in #80:** the Review Mode names (Restore, Correct, ...); Restore does nothing yet (#81).
- #105: set the mode item's caption and tooltip from the current mode and language when the menu is created and after every mode or language change. Fix the four checks that compare the saved language with `LANG_JAPANESE` (the add-in saves `PREF_LANG_JAPANESE`).
- Tests: unit-test the choice of label, separated from Office; fake the menu behind an interface (one shared fake).

## Existing code (inspected at 9ef408b)
- `PowerPointAssist/PowerPointAssist/Connect.cpp`: `add_menu` creates the items with the right English text, and the mode item with `IDS_TO_REVIEW_MODE_E`, never changed afterwards (only its picture is). `set_english_trans_menu_text()` puts `IDB_SET` on `m_menu_get_and_next` and `IDB_GET_AND_NEXT` on `m_menu_set`; `set_english_review_menu_text()` has the same swap, but nothing calls it (nor `set_japanese_review_menu_text()`). The Japanese functions are right.
- `switch_to_review_toolbar`, `switch_to_review_menu`, `switch_to_translation_toolbar`, `switch_to_translation_menu` compare `get_preferred_gui_lang()` with `LANG_JAPANESE` (0x11). `PREF_LANG_JAPANESE` is `IDC_LANG_JAPANESE` (206, `app_state.h`), so a mode switch always used the English text.
- **Plan's "Checked" note confirmed:** `set_english_review_menu_text()` loads the Translation Mode labels (`IDB_GET`, `IDB_SET`, ...), so calling it wouldn't add the Review names.
- Strings: `IDS_TO_REVIEW_MODE_E/J` (103/104), `IDS_TO_TRANS_MODE_E/J` (106/107), already in `AddIn.rc` in both languages. No new string IDs.

## Design
- `PowerPointAssist/PowerPointAssist/mode_menu_text.h` (header only, no Office types): `gui_is_japanese(lang)` (`== PREF_LANG_JAPANESE`); `mode_menu_text(item, translation_mode, lang)` returns the caption and tooltip string IDs of the Get, Get and Next, Set, Set and Next and mode items; `mode_menu_target` (interface); `set_mode_menu_text(target, translation_mode, lang)` sets all five.
- `Connect.cpp`: `CConnect::set_mode_menu_text()` applies it to the five command bar buttons through a small adapter (`mode_menu_buttons`). Called at the end of `add_menu`, in `gui_to_english`/`gui_to_japanese` after the new language is stored (language menu item, Preferences > OK, and startup in Japanese through `init_properties`), and at the end of `switch_to_review_menu`/`switch_to_translation_menu` (after `OnSwitchModeAction` has changed the mode).
- The four `set_*_menu_text` functions no longer set the four Get/Set items, so `mode_menu_text` is the only place their text is chosen. In English this is the same as swapping the two assignments back, as the plan says; doing it in one tested place lets the tests cover the fix, and the Review names (3.1.0) can be added there.
- The four language checks call `gui_is_japanese`.

## Steps
1. **Red:** `Test_PPT/mode_menu_text_test.cpp` and the shared fake `Test_PPT/mode_menu_target_fake.h`, against a first `mode_menu_text.h` that behaves like 9ef408b (English Get and Next/Set swapped, mode item never set, `== LANG_JAPANESE`). Record the failures.
2. **Green:** fix the header; tests unchanged (checksums compared).
3. Wire `Connect.cpp`/`Connect.h`; build `PowerPointAssist` `Debug|x64` (post-build off).
4. **Mutation:** break each check in `mode_menu_text.h` in turn.

## Not covered by unit tests
`Connect.cpp`: the adapter, the calls after creation, mode switch and language change, and the four `gui_is_japanese` calls (Test_PPT doesn't compile `Connect.cpp`). App checks: see the feature record, "Checks still needed".

## Completion
- [x] red, green, mutation recorded; PowerPointAssist builds; committed.

## Execution record
Evidence: `MAIN\qa-runs\3.0.3-addin-text\` (`baseline\addins`, `red\addins`, `green\addins-ppt`, `mutation\mutation-PPT.txt`, `final\addins`).

- **Baseline** (9ef408b): Test_PPT 114 of 114 (373 assertions).
- **Red:** 13 new cases; **12 failed** (44 assertions). Only `saved_english_is_not_japanese` passed, as expected. The 114 old cases passed.
- **Green:** 127 of 127 (446 assertions); test files unchanged (SHA-256). The first build of the `Connect.cpp` wiring failed (`&` on a `_com_ptr_t` gives the raw interface pointer); the adapter now keeps copies of the smart pointers. PowerPointAssist `Debug|x64` then built.
- **Mutation:** P1-P8, 8 of 8 caught; header restored (hash compared).
- **Final** (7112ece, full rebuild): 127 of 127 (446 assertions). Commit 9a6260c.
- **Deviation:** the swap is fixed by moving the four Get/Set assignments out of the four `set_*_menu_text` functions into `mode_menu_text`, not by swapping them in place; the English result is the same.
