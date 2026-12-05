# Step 04: full Testing run, Release build, manual check steps

Depends on: 01, 02, 03. Contracts: none new.

## Outcome

- Every unit suite run on the head commit, with counts compared to the baseline.
- `Unicode_Release|Win32` builds both language DLLs and Felix with 0 errors (post-build steps off, so nothing is registered).
- Manual check steps written in the feature doc for a later desktop session.

## Method

- Rebuild of both language DLLs (`Unicode_Release`, copied to `Felix\Testing\lang`) and `Testing|Win32`, then every suite through `tools\run-test-suites.ps1`, under the build lock and the silent watchdog.
- `Unicode_Release|Win32` rebuild of `Felix English`, `Felix Japanese` and `Felix` with `/p:PostBuildEventUseInBuild=false`, each step with a 40-minute timeout.

## Execution record

- **Full Testing run on a11513c (2026-12-05, 18:35-18:50, `qa-runs\3.0.3-records\final`, summary `final\results\summary.csv`):** build exit 0. 390 suites (387 at baseline plus the 3 new ones), 3046 cases ran, 0 bare passes, 2 expected failures (`TestApp2MemoriesReread`, as at baseline), **1 suite failed: `TestCorrectReplacedRecord`, 4 of 8 cases aborted**, 0 crashes, 0 timeouts. 3046 = 3008 at baseline + 42 new cases - 4 aborted.
- **The failure:** `replaced_reliability_match`, `replaced_reliability_new`, `replaced_reliability_review` and `replaced_validated` stop at `locked_memory_test.cpp(2509)`: `BOOST_REQUIRE(stored_id != shown->get_id())`. The test (workstream A, 0e1f630) sets up "the stored record was replaced by one with the same text and **another ID**" by running Search Replace (`replace_in_memory`). After #121, Search Replace keeps the ID, so that setup no longer happens through Search Replace. The test's own check (Correct Translation updates the stored record and adds nothing) wasn't reached. The 3 `merged_newer_copy_*` cases, which make a different ID by merging, pass. This suite wasn't in the 13 related suites run in steps 01-03, so the red, green and mutation runs didn't show it.
- **Not changed, waiting for a decision:** changing another workstream's precondition is a test change the plan doesn't cover. Suggested change: in the four Search Replace cases, expect the **same** ID after the replace (the #121 behaviour) and still check that Correct Translation leaves 2 records, the corrected one with that ID; keep the different-ID precondition for the merge cases. Then rerun the suite and the full run.
- **Release build:** `Unicode_Release|Win32` rebuild of both language DLLs and Felix on a11513c (`/p:PostBuildEventUseInBuild=false`, nothing registered; `qa-runs\3.0.3-records\release-build`): all three exit 0, **0 errors**; Felix took 662 s. Felix has 1506 C4 warnings, almost all in existing code; **one is new from H**: `action_trim_spaces.cpp(23)` C4840, a `CString` from `int_arg_w` passed to the variadic `system_message_w`. Harmless in MSVC and the same pattern as existing code, but `SearchWindow.cpp:58` shows the `static_cast<LPCWSTR>` that avoids it; suggested for the follow-up commit (not changed, so the tested code stays as built). Felix.exe SHA-256 `F80922B11E4215AA88D24BFAD3FE7420A283ABAF283BF11661C45F8C35B67A06` (4,636,672 bytes); EngResource.dll `0999DB4B766C90A04582F40198329F34B56A3B397A9A3580D3415D82A622F0FB`; JpnResource.dll `7B4B285BDF8259C64D4DB5CAF2FC6F23BD1F7AA25EC9ECDD82F850DB8A2B6770`.
- **Manual check steps:** in the feature doc, "Manual check steps". Not run (workers don't start Felix).
