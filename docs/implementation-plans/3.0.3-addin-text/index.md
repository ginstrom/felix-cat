# Implementation plan: 3.0.3 workstream D, Office add-in text

Source design: `docs/release-3.0.3-plan.md` (untracked, in the main checkout), section "D. Office add-in text", approved 2026-11-30. Feature record: [../../features/3.0.3-addin-text.md](../../features/3.0.3-addin-text.md). Branch `fix/3.0.3-addin-text`, base `origin/main` 9ef408b (includes the #73 Word fix, as the plan requires).

Purpose: text fixes only. #80 (part) and #105 in PowerPoint's Felix menu, #94 (part) in Word's error text, and #41's last two text errors (Felix and PowerPoint). The commands stay the same; no new commands, options or prompts.

## Shared constraints (every step)
- **Test first.** Write the failing test, run it on code that behaves like 9ef408b and record how many checks fail; then fix; then break each check of the fix in turn (mutation) and show a test fails. Back up a file before a mutation and restore it from the backup (compare SHA-256); never use Git to restore or reset files.
- **Builds through the build lock only**, one at a time (`with-build-lock.ps1`), with a timeout per step; post-build steps off (`/p:PostBuildEventUseInBuild=false`), `MSBUILDDISABLENODEREUSE=1`; full rebuild after header changes; `mspdbsrv` ended between mutation builds; mutation scripts stop after 3 invalid results in a row.
- **Add-in tests:** `Test_PPT` and `Test_WordAssist` in `Debug|x64` (WordAssist built first: it generates `AddIn.h`). **Felix tests:** `Testing|Win32` through `tools\run-test-suites.ps1`, one process per suite; the language DLLs rebuilt as `Unicode_Release` and copied to `Felix\Testing\lang` after the Testing build.
- **Never build `Unicode_Debug`.** Don't start Felix, Word, Excel or PowerPoint; don't run `/RegServer` or `regsvr32`. Checks in the apps go to the feature record's "Checks still needed".
- **Resources:** `.rc` files keep their encoding byte for byte. String IDs reserved for D (Felix 33350-33399, WordAssist 910-929, PowerPointAssist 300-329) are **not used**: every text needed was already in the resources, or (Word) is an English literal like its neighbours.
- Evidence in `MAIN\qa-runs\3.0.3-addin-text\` (local, not committed). Commit locally per step, staging by path; no push, no PR, no GitHub changes, no Claude attribution.

## Contracts

| # | Contract | Produced by | Consumed by |
|---|---|---|---|
| C1 | `PowerPointAssist/PowerPointAssist/mode_menu_text.h` (header only): `bool gui_is_japanese(int)`; `enum mode_menu_item { mode_menu_get, mode_menu_get_and_next, mode_menu_set, mode_menu_set_and_next, mode_menu_switch_mode, mode_menu_item_count }`; `struct menu_item_text { int caption_id, tooltip_id; }`; `menu_item_text mode_menu_text(item, bool translation_mode, int lang)`; `class mode_menu_target { virtual void set_item_text(mode_menu_item, const menu_item_text&) = 0; }`; `void set_mode_menu_text(mode_menu_target&, bool translation_mode, int lang)` sets all five items. | 01 | 01 (`Connect.cpp`, `Test_PPT`) |
| C2 | `translation_host` (WordAssist) gains `bool reflect_trans_edits(bool)` and `bool report_error(const std::wstring &action)` (called inside a catch block). `translation_commands` gains `static bool runs_reflect_trans_edits(bool classic_if, bool trans_mode)`, `static const wchar_t *translate_to_fuzzy_action()`, `static const wchar_t *reflect_trans_edits_action()` and `bool translate_to_fuzzy_or_reflect(bool reflect, bool as_plaintext)`. | 02 | 02 (`WordController.cpp`, `Test_WordAssist`) |

## Tasks

| ID | Task file | Outcome | Depends on | Status |
|---|---|---|---|---|
| 00 | (this index) | Baselines on 9ef408b: Test_PPT, Test_WordAssist, Felix `Testing` all suites | none | done (feature record) |
| 01 | [01-ppt-menu-labels.md](01-ppt-menu-labels.md) | #80 (part), #105 | 00 | done |
| 02 | [02-word-reflect-error.md](02-word-reflect-error.md) | #94 (part) | 00 | done |
| 03 | [03-text-errors.md](03-text-errors.md) | #41 | 00 | done |

## Execution order
00, then 01, 02 and 03 (independent; their red runs were done together), then the final runs and the release builds.

## Requirement mapping (release plan section D)

| Requirement | Step |
|---|---|
| #80: swap back the two assignments in both English functions; Review names stay open | 01 |
| #105: mode item caption and tooltip from mode and language, at creation and after every mode or language change; the four `LANG_JAPANESE` checks | 01 |
| Tests for #80 and #105: each label, both languages and modes; unit-test the choice of label | 01 (unit), feature record "Checks still needed" (app) |
| #94: Reflect Trans Edits' own error text when `OnAutoTransFuzzyAction` runs it | 02 |
| #41: `GLOSSARY TRANSLATION` (`FelixENG.rc`); `Shortcuts Error` only for Keyboard Shortcuts (PowerPoint) | 03 |

## Overall completion criteria
All steps done with red, green and mutation results recorded; final runs of Test_PPT, Test_WordAssist and all Felix suites with no new failures against the baseline; release builds recorded with hashes; app checks listed in the feature record.
