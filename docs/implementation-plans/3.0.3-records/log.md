# Log: 3.0.3 workstream H, records

Evidence folders are under `qa-runs\3.0.3-records\` in the main checkout (not committed).

| When (2026-12-05) | Run | Code | Result | Evidence |
|---|---|---|---|---|
| morning | Baseline, full Testing run (language DLLs rebuilt) | `origin/main` 16f93c7 | 387 suites, 3008 cases ran, 0 failed, 2 expected failures, 0 crashes, 0 timeouts | `baseline` |
| | First red attempt | tests only | Didn't compile (C4129: a backslash lost when the test file was written by a shell heredoc). Fixed the file; not a test result | `red-attempt1-compile-error` |
| 18:10 | Red, 13 related suites | tests, string and an `m_num_left` stub on unfixed code | `TestBulkActionKeepsRecords` 28 of 30 failed, `TestUndoAfterInterruptedBackup` 2 of 2, `TestSaveSearchResults` 5 of 5, `TestReplaceKeepsIds` 7 of 7; the other 9 suites passed | `red` |
| 18:18 | Green, 13 related suites | all three fixes | 189 cases, 0 failed, 0 crashes, 0 timeouts; no C4 warnings | `green` |
| 18:31 | Mutation run 1 | 21 mutations | 19 caught, 1 missed (120b), 1 invalid (122e); files restored, checksums match | `mutation` |
| 18:34 | Mutation run 2 | 122e rewritten, #120 test strengthened | 4 of 4 caught; checksums match | `mutation2` |
| | Commits | | 58f38a5 (#122), 1723c22 (#120), a11513c (#121) | |
| 18:35-18:50 | Final full Testing run | a11513c | 390 suites, 3046 cases ran, 2 expected failures, **`TestCorrectReplacedRecord` 4 of 8 aborted** (precondition expects Search Replace to change the ID; see step 04), 0 crashes, 0 timeouts | `final` |
| 18:50-19:02 | `Unicode_Release\|Win32` rebuild | a11513c | exit 0, 0 errors (one new C4840 warning at `action_trim_spaces.cpp(23)`); Felix.exe SHA-256 `F80922B1...5B67A06` | `release-build` |
| 19:04-19:06 | Red check of the changed `TestCorrectReplacedRecord` cases | test change on a11513c, with 121d and 121b mutations | unmutated 8 of 8 pass; each mutation: the 4 changed cases abort at the same-ID check, merge cases pass; checksums match | `redcorrect` |
| | Commits | | 0680883 (test follow-up), 24237e8 (C4840) | |
| 19:06-19:26 | Full Testing run | 24237e8 | 390 suites, 3050 cases ran, 0 failed, 2 expected failures, 0 crashes, 0 timeouts | `final2` |
| 19:26-19:33 | `Unicode_Release\|Win32` rebuild | 24237e8 | exit 0, 0 errors, 1505 C4 warnings (none from H); Felix.exe SHA-256 `C792AC84...637A0B6` | `release-build2` |
| 19:41-19:43 | Red check of review nit N2 | f69a6fe's test change on 24237e8, with 122h and 122j | unmutated: changed suites 32/32, 2/2, 8/8 pass; each mutation: the new `strip_empty_source_first`/`_last` abort; checksums match | `rednits` |
| | Commit | | f69a6fe (review nits N2-N4) | |
| 19:43-19:57 | Full Testing run | f69a6fe | 390 suites, 3052 cases ran, 0 failed, 2 expected failures, 0 crashes, 0 timeouts | `final3` |
