# Log: 3.0.3 workstream C

| Run | Commit | Suites | Ran (with assertions) | Failed | Notes |
|---|---|---|---|---|---|
| baseline | df32c36 (= ba837e3 code) | 383 (2 skipped: test_memory_remote, test_record_remote) | 2957 | 0 | `qa-runs\3.0.3-com\baseline\results` |
| red01 | tests only | 5 | 44 | 3 (expected) | `red01` |
| green01 | bcadb28 | 13 | 57 | 0 | `green01` |
| red02b | getters reverted from backup | 2 | 6 | 6 (expected) | `red02b`; earlier `red02`/`diag02` invalid (test refcount bug) |
| green02b | 4237f66 | 14 | 65 | 0 | `green02b` |
| mutation | 4237f66 | 6 | - | 6 caught, 0 missed, 0 invalid | `mutation.txt`; checksums OK |
| red03 | tests without expected_failures | 1 | 0 | 2 (bug confirmed, not fixed) | `red03` |
| expected03 | 5b18d00 | 3 | 17 | 0 (2 expected failures) | `expected03` |
| final | 5b18d00, full rebuild | 386 (2 skipped as on main) | 2971 | 0 (2 expected failures) | `final-full\results` |
| review-red | tests only (review round 1) | 2 | 12 | 2 (expected) | `review-red` |
| review-green | 018a026 code, rebuild | 13 | 69 | 0 (2 expected failures) | `review-green` |
| mutation (review) | 018a026 code | 8 | - | 9 caught, 0 missed, 0 invalid | `mutation-review.txt`; checksums OK |
| final (review) | 018a026, full rebuild | 387 (2 skipped as on main) | 2978 | 0 (2 expected failures) | `final-review\results` |
| release build | 13e1abc, Unicode_Release rebuild + both lang DLLs | - | - | 0 errors | `release-build`; Felix.exe SHA-256 C090C53E69BA4AB807FFA8D09F9D0D5FBEBA8DC9987A3563B852218EDAC4B6A3 |
| final | 13e1abc, Testing rebuild | 387 (2 skipped as on main) | 2978 | 0 (2 expected failures) | `final-13e1abc\results` |
| mutation | 13e1abc | 8 | - | 9 caught, 0 missed, 0 invalid | `mutation-13e1abc.txt`; checksums OK |
