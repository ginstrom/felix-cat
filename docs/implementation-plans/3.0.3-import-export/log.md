# Log: 3.0.3 import and export

Evidence is in `qa-runs/3.0.3-import-export/` in the main checkout (not committed). The runner doesn't report skipped tests; "Ran" counts assertions and test cases together.

| Event | Result |
|---|---|
| Baseline full run, `origin/main` ba837e3 (`tests-baseline`) | 383 suites, Ran 2957, failed 0, crashes 0, timeouts 0 |
| Red run, new tests on unfixed code (`tests-red`, `tests-red3`) | #78: 4 failed. #84: 3 failed. #70/#77: 6 failed (dialog) + 2 failed (Multiterm frame exports). #72: 4 aborted (Multiterm 2, Trados 1, TMX 1). #112: 3 failed. |
| Full run on the final code (`tests-final`) | 383 suites, Ran 2983 (+26), failed 0, crashes 0, timeouts 0 |
| Mutation run (`mutation/mutation-results.txt`) | 19 mutations, all caught, every file restored byte-identical (SHA-256) |
| Step outcomes | Engineer only (no reviewer subagent in this run). Independent review came after, below. |

Mutations per step: 01: 4 (UTF-16 strip off, UTF-8 strip off, strip all leading marks, strip nothing). 02: 4 (old limit `< 20`, leave U+0014-U+001F, keep LF/CR, remove the tab exception). 03: 5 (case-sensitive compare, no source check, no translation check, add typed names to the list, return the typed spelling). 04: 5 (Multiterm check off, check only for 5.5, wrong message, Trados check off, TMX check off). 05: 2 (separator check off, list `Notes`). 03a is caught by tests that abort (an unexpected exception escapes) rather than fail a check.

## Review round 1 (changes needed on 7491369; fixes made after)

| Event | Result |
|---|---|
| Red, new tests on the code of 7491369 (`tests-rev-red`) | `unknown_language_message_is_in_the_resource_dll` failed (old DLL). The TMX output test failed because the test read the file with an ANSI-string view that stops at the first NUL (the exporters write UTF-16); the helper was fixed. |
| Resource DLLs rebuilt (`Unicode_Release|Win32`, both projects) and copied into `Felix\Testing\lang\` | the "Failed to load resource" warnings seen in `tests-final` and `tests-rev-red` are gone in `tests-rev-green` |
| Green, `TestCExportDialog`, `TestGlossaryFrameForeignSaveCancel`, `TestMemoryFrameForeignSaveCancel` | Ran 22, failed 0 |
| Mutation of the dialog fix (`mutation-review/mutation-results.txt`) | 7 of 7 caught (case, no throw, wrong message, typed names added, typed spelling, empty code for source, empty code for translation). TMX and Trados output tests catch the two empty-code mutations. |
| Full run on the head code (`tests-rev-final`) | 383 suites, Ran 2987 (+4), failed 0, crashes 0, timeouts 0 |
| Re-review of 07d7594 | Clean |
| Release build of 07d7594 (Felix, English and Japanese resource DLLs) | All three exit 0 |

## App checks (session s39, 2026-12-05)

Release build of 07d7594 with the rebuilt resource DLLs (string 33200 present in English and Japanese). Evidence: `app-checks-s39/` (`summary.txt`).

| Check | Result |
|---|---|
| #78, UTF-8 and UTF-16 with a byte order mark | Pass: first source `Hinge` (U+0048, length 5); lookup finds it |
| #84, tab in TMX | Pass: real tab in `<seg>`; kept on re-import |
| #70/#77, (a)-(e) for TMX, Trados text, Multiterm 5.5, Multiterm 6.0; Japanese message | Pass |
| #72, zero-byte Multiterm, Trados text, TMX | Pass: "The file is empty or corrupt"; the TMX import leaves an empty memory (#140) |
| #112, Multiterm 5.5 language list | Pass: English and Japanese only; a file with no final `***` lists its languages and imports 2 records |

Deviations: (b) used `english`, not `ENGLISH (UNITED STATES)` (the box stops at about 13 characters); for Multiterm 6.0, (d) cleared the source box only (clearing the target failed in the test tool; same code, and passed for the other three formats).

Issues filed 2026-12-05 from this work: #140 (TMX import leaves an empty memory), #141 (TMX export cuts at U+0000), #142 (UTF-16 tab-delimited file with no byte order mark). Comment on #77 posted.
