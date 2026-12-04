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

Evidence: `MAIN\qa-runs\3.0.3-felix-fixes\` (`red\`, `green\`, `mutation\`).

- **Red** (`red\tests\TestScoreBoxTyping.*`, unfixed language DLLs): 4 cases, **4 failed**. Typing `100` over `84` gave **`10`** in the English Minimum fuzzy score box **and** in the English Minimum Match Score box, at this test process's scale (Felix isn't DPI-aware, so 96 DPI). In Japanese, typing gave `100` in both boxes; only the style check failed.
- **Decision:** Minimum Match Score has the same problem in English, so `ES_AUTOHSCROLL` was added to `IDC_MIN_MATCH_EDIT` too, in both languages (the Japanese boxes are just as narrow, and 150% wasn't tested). Four `.rc` lines changed; nothing else in the dialogs.
- **Green:** all 4 pass.
- **Mutation:** M4a–M4d remove the style from one box at a time (one language DLL rebuilt each time): each killed by its own case. The script copied both DLLs after each build, so a mutated DLL of the other language stayed in place until it was rebuilt; that explains the extra failures listed in `mutation\results.txt`. Each case loads only its own language's DLL.
- **Not covered:** 150% scale and the real Preferences sheet.
- **Review notes:** in Japanese, `100` can be typed without the fix, so only the `has_style(ES_AUTOHSCROLL)` check fails there on the unfixed code. `mutate.ps1` rebuilt both language DLLs from the restored files only at the end, so each M4 run also carried the previous mutation in the other language's DLL; that explains the extra failures for M4b, M4c and M4f. Each case loads only its own language's DLL, so each intended kill stands.
