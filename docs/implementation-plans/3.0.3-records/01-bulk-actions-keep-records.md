# Step 01: Trim Spaces and Strip Tags keep every record (#122)

Index: [index.md](index.md). Design: release plan section "H", #122, and the decision approved on 2026-12-05.

## Objective

Trim Spaces and Strip Tags never lose a record, with or without Undo. A record whose source or translation is empty, or would be empty after trimming, is left as it was by Trim Spaces, and the Memory Manager says how many were left. Strip Tags still drops records that become empty, and Undo restores them. If the action fails, the memory is unchanged, and no Undo is offered.

## Context

- `ActionRevertible::back_up_tm` (`Felix/revertible_action.cpp`) changed each record's text as it backed it up, and added each copy to `m_old`, which throws for an empty source or translation. A failure there left earlier records changed and later ones not backed up; Undo then cleared the memory and put back only the backed-up ones (`TestUndoAfterInterruptedBackup` expected 1 of 3).
- `ActionTrimSpaces::redo` then cleared the memory and added every changed record back. A source or translation of only spaces became empty, `add_record` threw, and the memory was left without that record and every one after it. An empty source sorts first, so that could leave the memory empty.
- `CManagerWindow::redo` set the "Performed action ... Undo" message **before** calling `redo()`, so a failed action still offered Undo.
- `undo()` used `add_record`, which refuses an empty source or translation, so a record already empty (a script can make one: `Record.Trans = ""`) couldn't be put back.
- Contracts K1-K3 (copied from the index): K1 `restore_record`; K2 `change_records(text_change, if_empty)`, `m_done`, `m_num_left`; K3 `UndoableAction::notice()`, `IDS_TRIM_SPACES_LEFT` (33300), `CManagerWindow::redo` sets the message after `redo()`.

## Scope

- `Felix/TranslationMemory.h` (K1 default), `Felix/memory_local.h/.cpp` (K1).
- `Felix/revertible_action.h/.cpp` (K2), `Felix/action_trim_spaces.h/.cpp`, `Felix/action_strip_tags.cpp` (use K2), `Felix/undoable_action.h` (K3).
- `Felix/ManagerWindow.cpp` (K3).
- `Felix/resource.h`, `Felix/FelixENG.rc`, `Felix/FelixJPN.rc`: `IDS_TRIM_SPACES_LEFT`.
- Tests: `Felix/locked_memory_test.cpp`, new suite `TestBulkActionKeepsRecords`; `TestUndoAfterInterruptedBackup` changed to expect all three records.
- Not included: Trim Spaces and Strip Tags still free IDs (`clear_memory`), so a deleted record's ID can be reused after them (noted by A). Merging records that become the same is unchanged.

## Verification (test first)

`TestBulkActionKeepsRecords`:
1. Trim Spaces with a record whose translation, or source, was emptied directly, first, in the middle and last: after the action 3 records, the empty one unchanged, the others trimmed, all the same objects with the same IDs, the location kept, `m_num_left` 1; after Undo, all as before.
2. Strip Tags with an emptied translation first/middle/last and an emptied source: after the action 2 records (the empty one dropped); after Undo all 3 as before.
3. Trim Spaces with a source of only spaces, and with a translation of only spaces: left as they were; after Undo all as before. `strip_makes_empty` with Undo.
4. A backup that fails at the first, middle or last record (a record whose `clone()` throws), for both actions: the action throws, the memory is unchanged (text, IDs, location, saved flag), and Undo then changes nothing.
5. Refilling that fails at the first or last `add_record` (a memory that throws), for both actions: the memory is put back as it was; Undo changes nothing. A Redo that fails after an Undo leaves nothing to undo.
6. A record on screen after Trim Spaces and Undo can still be corrected, and the other records are unchanged.
7. Memory Manager (a window that records the messages its pages show): the message after Trim Spaces says how many were left; with none left, it's the plain Undo message; after a failed Trim Spaces or Strip Tags there is no Undo link and no page is shown, and following the Undo link anyway changes nothing.

Plus `TestUndoAfterInterruptedBackup`: the action now finishes; after Undo all three records are there.

Mutations (one at a time): keep the record in its place without checking for empty (drop the `LEAVE_AS_IT_WAS` branch); change text during the backup loop; don't restore on a failed refill; `undo()` ignores `m_done`; `m_done` not reset at the start; Undo message set before `redo()`; no notice; `restore_record` → `add_record` in Undo; `restore_record` drops a record with the same key; the left records restored before the changed ones.

## Completion

- [ ] Red count recorded, green all pass, mutations caught.
- [ ] Committed; index status and execution record updated.

## Execution record

- **Red (2026-12-05, unfixed code plus the new tests, the new string and an `m_num_left` stub so the tests compile; `qa-runs\3.0.3-records\red`):** `TestBulkActionKeepsRecords` 28 of 30 failed (13 aborted: `redo()` threw on the empty record or the record stayed lost; 15 failed: a failed backup or refill left the memory partly changed, Undo then changed it again, or the Manager showed the Undo link after the error). The 2 that passed are guards that hold on the old code too: `strip_makes_empty_then_undo` and `manager_says_nothing_when_none_left`. `TestUndoAfterInterruptedBackup` 2 of 2 aborted (the action threw). `TestBulkUndoKeepsRecords`, `TestTrimSpacesAction`, `TestStripTagsAction`, `TestLockedBulkActions`, `TestCManagerWindowNavTests` passed.
- **Green (all three fixes, `qa-runs\3.0.3-records\green`):** the 13 related suites, 189 cases, 0 failed, 0 crashes, 0 timeouts; no C4 warnings in the build.
- **Mutations (`qa-runs\3.0.3-records\mutation`, `mutation2`):** 14 tried, 14 caught: empty result not left (122a), left records never restored (122b), text changed during the backup loop (122c), no restore when the refill fails (122d), saved flag not kept after a failed refill (122e; INVALID in run 1 because the unused variable is a warning-as-error, rewritten as `(void)was_saved` and CAUGHT in run 2), `undo()` ignores `m_done` (122f), `m_done` not reset (122g), Undo uses `add_record` (122h), `restore_record` drops a record with the same key (122i), `restore_record` refuses an empty record (122j), Undo message set before `redo()` (122k), no notice (122l), no count kept (122m), left records restored before the changed ones (122n). Every file restored (checksums match).
- **Commit:** 58f38a5 "3.0.3 H #122: Trim Spaces and Strip Tags keep every record". Only the final state (after 03) was built; this commit alone wasn't built separately.
- [x] Red count recorded, green all pass, mutations caught. [x] Committed.
