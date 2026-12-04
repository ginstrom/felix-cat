# 03 - #102: 100 can't be typed in Minimum fuzzy score

Index: [index.md](index.md). Source: release plan section "E. Felix fixes", #102. Feature record: [../../features/3.0.3-felix-fixes.md](../../features/3.0.3-felix-fixes.md). Depends on: 02 (same `.rc` files).

## Objective
In Tools > Preferences > Glossary, typing `100` in Minimum fuzzy score gives `100`, in both languages.

## Requirements (local copy)
- Reported at 150% display scale, English: typing `100` leaves `10`. The edit has `ES_NUMBER` but no `ES_AUTOHSCROLL`, and the spin button (`UDS_ALIGNRIGHT`) takes part of its width, so Windows refuses text that doesn't fit.
- **Fix:** add `ES_AUTOHSCROLL` to `IDC_FUZZY_EDIT` in both languages. Check Minimum Match Score (`IDC_MIN_MATCH_EDIT`, Memory page) too, and change it only if it has the same problem.
- No other dialog change. Shared constraints: see the index (`.rc` cp932 byte-exact; language DLLs rebuilt as `Unicode_Release` and copied before tests).

## Existing code (inspected at ba837e3)
- `Felix/FelixENG.rc` ~line 331 `EDITTEXT IDC_FUZZY_EDIT,18,33,29,13,ES_NUMBER` (dialog `IDD_PROPPAGE_GLOSSARY`, font 8 Tahoma); ~line 304 `EDITTEXT IDC_MIN_MATCH_EDIT,8,8,27,13,ES_NUMBER` (`IDD_PROPPAGE_MEMORY`, font 10 Tahoma).
- `Felix/FelixJPN.rc` ~line 578 `EDITTEXT IDC_FUZZY_EDIT,17,33,29,12,ES_NUMBER`; ~line 327 `EDITTEXT IDC_MIN_MATCH_EDIT,9,10,27,13,ES_NUMBER`.
- `Felix/PropertiesDlg.cpp` `init_fuzzy_spin` sets the range 0–100. Tests: `Felix/PropertiesDlg_test.cpp`.
- The Testing build loads `Felix\Testing\lang\EngResource.dll`; `JpnResource.dll` is beside it.

## Steps
1. **Red:** tests that load each dialog template from `EngResource.dll` and `JpnResource.dll` (as data files from `Felix\Testing\lang`). (a) Behaviour: create the page hidden with a minimal dialog procedure (its spin control attaches to the edit as in Felix), put `84` in the box, select it, send the characters `1`, `0`, `0`, and check the box reads `100`. (b) Style: the edit has `ES_AUTOHSCROLL`. Run both on the unfixed DLLs. The behaviour test depends on the display scale and font, so it may pass at this machine's scale; record what happened. Decide from (a) whether Minimum Match Score has the problem.
2. **Green:** add `ES_AUTOHSCROLL` (`ES_NUMBER | ES_AUTOHSCROLL`), rebuild and copy the DLLs, rerun.
3. **Mutation:** remove the style from one box at a time (rebuild the DLL each time).

## Not covered by unit tests
Typing at the real scale in Felix. App checks: type `100` and click OK, reopen, in English and Japanese, at 100% and 150% display scale; same for Minimum Match Score.

## Completion
- [ ] red, green, mutation recorded; suite passes; index updated; committed.

## Execution record
