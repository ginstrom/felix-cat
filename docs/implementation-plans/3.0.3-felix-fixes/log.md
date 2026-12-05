# Log: 3.0.3 workstream E

Evidence folder: `MAIN\qa-runs\3.0.3-felix-fixes\` (local only).

## Runs

| When | Commit | What | Suites | Result | Log |
|---|---|---|---|---|---|
| 2026-12-05 | dd35efe (clean tree) | 00 baseline: language DLLs (`Unicode_Release`) + `Testing\|Win32` rebuild; all suites, from a copy of that build (`Felix\TestingBaseline\`, untracked) | 383 | 2957 cases ran with assertions, 0 bare passes, 0 suites with failures, crashes or timeouts; 5 minutes | `qa-runs\3.0.3-felix-fixes\baseline\` |
| 2026-12-05 | red (seam + new tests + C2 string) | red build (rebuild) and the new and neighbouring suites | 11 | 61 ran; 5 suites failed, all failures in new cases: 21 of the 30 new cases failed; neighbouring suites passed | `qa-runs\3.0.3-felix-fixes\red\` |
| 2026-12-05 | green (uncommitted) | rebuild + all suites | 388 | 2986 ran; 1 failure (`modified_by_uses_saved_name`, test setup; see step 05) | `green\` |
| 2026-12-05 | green2 / green3 | incremental builds + affected suites; mutation runs 1 and 2 | 2 / 4 | 0 failures; 17 mutations, all killed (M2d, M2e only in run 2) | `green2\`, `green3\`, `mutation\`, `mutation-run2\` |
| 2026-12-05 | 889d64c | final: language DLLs + rebuild + all suites | 388 | 2988 ran with assertions, 0 failed, 0 crashes, 0 timeouts, 0 bare | `final\` |
| 2026-12-05 | review fixes (uncommitted) | N1 red and green: incremental builds; red with the name line removed; green with 5 suites | 1 / 5 | red: the new case failed; green: 19 ran, 0 failed | `review-n1b\` |
| 2026-12-05 | 46920de (clean tree) | final after review: language DLLs + rebuild + all suites | 389 | 2989 ran with assertions, 0 failed, 0 crashes, 0 timeouts, 0 bare | `final-review\` |
| 2026-12-05 | s39 fixes (uncommitted) | D1-D3 red, green and mutation: incremental builds | 2 / 5 / 1 | red: 6 new cases failed (2 D1, 3 D2, 1 D3); green: 35 ran, 0 failed; mutation D2 (filters left out) killed | `s39-fixes\` |
| 2026-12-05 | b7bc7a1 (clean tree) | final after s39: language DLLs + `Testing` rebuild + all suites; `Unicode_Release` Felix rebuild (post-build off). Release `Felix.exe` SHA-256 4247FEFCF12A8AA8C6A959439DACB701AB09DB6B4A440342EA5D719D31C6DDE5 | 389 | 2996 ran with assertions, 0 failed, 0 crashes, 0 timeouts, 0 bare | `final-s39\` |
| 2026-12-05 | review2 (uncommitted) | Replace after criteria change: red, green, mutation; incremental builds | 1 / 2 / 1 | red: 2 new cases failed; green: 24 ran, 0 failed; mutation killed | `review2-replace\` |
| 2026-12-05 | aebc0b1 (clean tree) | final after review2: language DLLs + `Testing` rebuild + all suites; `Unicode_Release` Felix rebuild (post-build off). Release `Felix.exe` SHA-256 C74B37B5972677EAB08C13F42F4C9F0290725D58B4D90C08DBD649254642E835 | 389 | 2998 ran with assertions, 0 failed, 0 crashes, 0 timeouts, 0 bare | `final-review2\` |
| 2026-12-05 | s40 Undo fix (committed right after) | red, green, mutation; language DLLs + `Testing` rebuild + all suites; `Unicode_Release` rebuild (post-build off). Release `Felix.exe` SHA-256 C3A1D7A7BCB154B3D2D4F05A979D8B81B4EFC9EE93927036B8160522B94BED12 | 1 / 2 / 1; 389 | red `2 != 0`; green 9 ran, 0 failed; mutation killed; full: 2999 ran, 0 failed, 0 crashes, 0 timeouts, 0 bare | `s40-undo-fix\run2\` |
| 2026-12-05 | rebased on H 48aa60c; b353ccd | rebase (conflicts in `resource.h`, `FelixENG.rc`, `FelixJPN.rc`; IDs kept from both); H's `replace_page_then_reflect_changes` red on the rebased head, fixed in b353ccd (Find first); language DLLs + `Testing` rebuild + all suites; `Unicode_Release` rebuild (post-build off). Release `Felix.exe` SHA-256 00D52B0EBF35E22EEE8927A34BCB010040052EC8B996942C54DF4751A3F28B31 | 2 / 2; 396 | red `bbb source != aaa source`; green 18 ran, 0 failed; full: 3094 ran with assertions, 0 failed, 0 crashes, 0 timeouts, 0 bare, 2 expected (`TestApp2MemoriesReread`) | `rebase-on-h\` |
