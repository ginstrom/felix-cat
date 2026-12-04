# Log: 3.0.3 import and export

Evidence is in `qa-runs/3.0.3-import-export/` in the main checkout (not committed). The runner doesn't report skipped tests; "Ran" counts assertions and test cases together.

| Event | Result |
|---|---|
| Baseline full run, `origin/main` ba837e3 (`tests-baseline`) | 383 suites, Ran 2957, failed 0, crashes 0, timeouts 0 |
| Red run, new tests on unfixed code (`tests-red`, `tests-red3`) | #78: 4 failed. #84: 3 failed. #70/#77: 6 failed (dialog) + 2 failed (Multiterm frame exports). #72: 4 aborted (Multiterm 2, Trados 1, TMX 1). #112: 3 failed. |
| Full run on the final code (`tests-final`) | 383 suites, Ran 2983 (+26), failed 0, crashes 0, timeouts 0 |
| Mutation run (`mutation/mutation-results.txt`) | 19 mutations, all caught, every file restored byte-identical (SHA-256) |
| Step outcomes | Engineer only (no reviewer subagent in this run). Not reviewed independently. |

Mutations per step: 01: 4 (UTF-16 strip off, UTF-8 strip off, strip all leading marks, strip nothing). 02: 4 (old limit `< 20`, leave U+0014-U+001F, keep LF/CR, remove the tab exception). 03: 5 (case-sensitive compare, no source check, no translation check, add typed names to the list, return the typed spelling). 04: 5 (Multiterm check off, check only for 5.5, wrong message, Trados check off, TMX check off). 05: 2 (separator check off, list `Notes`). 03a is caught by tests that abort (an unexpected exception escapes) rather than fail a check.
