# Step 02: Save Results adds copies with their IDs (#120)

Index: [index.md](index.md). Design: release plan section "H", #120.

## Objective

Saving search results never changes a stored record, in a locked memory or not, whether the save goes ahead or is cancelled. The saved file keeps the records' IDs, except that a copy whose ID another result already has gets a new one.

## Context

- `CSearchWindow::save_results` (`Felix/SearchWindow.cpp`) added each result's own record to a new `memory_local`. `add_record` gives a record a new ID if its ID is already used, and points it at that memory's comparison settings. Results from two memories can share an ID, so a stored record's ID changed, even in a locked memory. It happens before the Save As dialog opens, so cancelling doesn't help.
- `clone()` copies everything except the ID (and the comparison settings pointer). Saved `.ftm` files include IDs.
- Contract K5 (copied from the index): `save_results` adds a copy of each result (`clone()` plus the original ID). Only a copy whose ID another result already has gets a new ID.

## Scope

- `Felix/SearchWindow.cpp`: `save_results` only (a few lines; E rebases onto this file).
- `Felix/frame_listener_fake.h`: the shared fake keeps the memory passed to `save_memory_as` (`m_saved_as`), so tests can look at it. It still saves nothing, which is what a cancel does.
- Tests: `Felix/locked_memory_test.cpp`, new suite `TestSaveSearchResults`.

## Verification (test first)

Two memories; the first holds `apple` and `banana`, the second `cherry`, which has the same ID as `apple`:
1. **cancel_unlocked / cancel_locked:** `save_results` with all three: the stored records keep their IDs and stay in their memories; the temporary memory holds 3 copies (none of them the stored records), `apple` and `banana` with their IDs, `cherry` with a new, unused, nonzero ID; the same after the temporary memory is gone.
2. **save_unlocked / save_locked:** the same, then the temporary memory is saved to a file (`save_memory_as_file`) and reloaded: the reloaded records have the same IDs as the saved copies.
3. **save_through_link:** the `/save_results` link does the same.

Mutations: add the record itself (old code); copy without setting the ID; give the copy the ID after adding it.

## Completion

- [ ] Red count recorded, green all pass, mutations caught.
- [ ] Committed; index status and execution record updated.

## Execution record

- **Red (`qa-runs\3.0.3-records\red`):** `TestSaveSearchResults` 5 of 5 failed: the stored record's ID changed (1 to 3 in the temporary memory), and the temporary memory held the stored records themselves.
- **Green:** passes in the 13-suite run (189 cases, 0 failed).
- **Mutations:** 3 tried. Run 1: add the record itself (120a) CAUGHT; copy without its ID (120b) **MISSED**, because the copies' new IDs happened to equal the originals'; ID set after adding (120c) CAUGHT. The test was strengthened (stored IDs 5, 9 and 5, made with `add()` and checked) and run 2 caught all three (120a, 120b, 120c). The strengthened test wasn't rerun on the unfixed code itself, but 120a is the old code and was caught.
- **Commit:** 1723c22 "3.0.3 H #120: Save Results adds copies with their IDs".
- [x] Red count recorded, green all pass, mutations caught. [x] Committed.
