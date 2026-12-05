# 05 - #28 (part): slow Debug builds

Index: [index.md](index.md). Source: release plan section "E. Felix fixes", #28; `docs/features/3.0.2-perf-investigation.md`. Feature record: [../../features/3.0.3-felix-fixes.md](../../features/3.0.3-felix-fixes.md). Depends on: 00.

## Objective
The two follow-ups the 3.0.2 investigation moved to 3.0.3: the Debug heap check runs every 1024 allocations instead of every one, and adding records doesn't read the registry once per record.

## Requirements (local copy)
- In `CLeakChecker`, replace `_CRTDBG_CHECK_ALWAYS_DF` with `_CRTDBG_CHECK_EVERY_1024_DF`; keep the other flags. Debug builds only; heap corruption may be noticed later.
- In `modified_by_current_user`, use the saved user name from `get_record_username()`. If it's empty, call `get_current_user()` as today. A name changed in Preferences must be used for the next record.
- **Checks needing a Debug Felix (not built here; pending):** rerun the investigation's timing tests and the Debug lookup that hung. #28 closes only if that lookup works.
- Shared constraints: see the index.

## Existing code (inspected at ba837e3)
- `common/debugutilities.h` `CLeakChecker` (under `_DEBUG`): `_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_CHECK_ALWAYS_DF | _CRTDBG_LEAK_CHECK_DF)`. Created only in `Felix/Felix.cpp` (`CLeakChecker leak_checker;`, not in Testing). `Testing` defines `_DEBUG`, so the class compiles there.
- `Felix/perf_load_test.cpp` `debug_gui_heap_flags` copies the GUI flags (`_CRTDBG_CHECK_ALWAYS_DF`) for its timings, and says so in a comment.
- `Felix/memory_header.cpp` `modified_by_current_user()` sets `m_modified_by = get_current_user()`; `get_current_user()` reads `properties_general` from the registry and calls `set_record_username`.
- `Felix/record.cpp` `set_record_username` / `get_record_username` (a module global). Preferences OK (`MemoryWindowFrame.cpp` ~2191) and window start-up (~140) call `set_record_username`.

## Contract (copied from the index)
- C5: `CLeakChecker` (`common/debugutilities.h`) sets `_CRTDBG_ALLOC_MEM_DF | _CRTDBG_CHECK_EVERY_1024_DF | _CRTDBG_LEAK_CHECK_DF`. `memory_header::modified_by_current_user()` uses `get_record_username()`, and calls `get_current_user()` only when that is empty.

## Steps
1. **Red:** tests (restore the global user name and the CRT flags afterwards): with a saved name, `modified_by_current_user` sets that name; after the name changes (as Preferences does), the next call uses the new one; with an empty saved name it falls back to the registry name (as `get_current_user` returns). A `CLeakChecker` test reads the CRT flags it sets: `_CRTDBG_CHECK_EVERY_1024_DF` set, `_CRTDBG_CHECK_ALWAYS_DF` clear, `ALLOC_MEM` and `LEAK_CHECK` kept. Run; record failures.
2. **Green:** C5. Keep `perf_load_test.cpp`'s helper in step with `CLeakChecker` (use the same flags) and its comment true.
3. **Mutation:** each flag; the empty-name fallback; the saved-name use.

## Not covered by unit tests
Debug GUI timings and the hung Debug lookup (need a Debug Felix: pending checks for the supervised session).

## Completion
- [ ] red, green, mutation recorded; suites pass; index updated; committed.

## Execution record

Evidence: `MAIN\qa-runs\3.0.3-felix-fixes\` (`red\`, `green\`, `green2\`, `mutation\`).

- **Red** (`red\tests\TestDebugSpeedFollowUps.*`): 4 cases, **3 failed**: the saved name and the name changed in Preferences weren't used (the registry name was), and `CLeakChecker` set `_CRTDBG_CHECK_ALWAYS_DF` with no 1024 frequency. `modified_by_without_saved_name_reads_settings` passed (current behaviour).
- **Green:** C5. `CLeakChecker::flags()` holds the flags; `perf_load_test.cpp`'s `debug_gui_heap_flags` uses it, so `TestPerfLoadDebugHeap` times what the Debug GUI now does.
- **Test correction after the first green run:** `modified_by_uses_saved_name` set the name before creating the header, and creating a `memory_header` reads the settings and saves that name (`get_current_user`), so it failed for a reason that isn't the bug. The header is now created first. Mutation M3a (the old code) fails it.
- **Mutation:** M3a (always read the settings) killed by 2 cases; M3b (no fallback when the saved name is empty) killed by 1. `CLeakChecker` wasn't mutated (a header in the precompiled header, so every mutation is a full rebuild); the red run, with the old flags, is the equivalent check.
- **Pending (needs a Debug Felix, not built here):** rerun the 3.0.2 investigation's timings and the Debug lookup that hung in #28. #28 closes only if that lookup works.
- **Review fix N1 (Load Preferences):** Tools > Load Preferences never set the saved user name, so Modified by kept the old one. Test `TestLoadedPreferencesUserName/loaded_name_is_used_for_records` (in `MemoryWindowFrame_test.cpp`). `reflect_loaded_preferences`, where both load paths meet, now sets the name first, then returns early when the frame has no window (the first attempt aborted on `ATLASSERT(::IsWindow(m_hWndToolBar))`, as unit-test frames have no window; `set_menu_checkmark` does the same). Red (early return kept, name line removed; this is also the mutant): the check failed. Green: that suite and `TestDebugSpeedFollowUps`, `TestGlossaryWindowFrameWrapper`, `TestNoGlossaryOpenMessage`, `TestCMainFrame` passed (19 cases). Evidence: `review-n1b\` (`review-n1\` is the aborted attempt).
- **App check s39 (D1):** records still got the registry name. `get_current_user()` read the registry, which Felix no longer writes (preferences are in a file), and making or loading a memory reset the saved name. It now uses the in-memory preferences. Tests make a memory between setting the name and adding records; both failed red with `softw` and pass green. See the feature doc, "App checks (s39)".
