# Step 03: Replace keeps IDs, and gives one when there is none (#121)

Index: [index.md](index.md). Design: release plan section "H", #121.

## Objective

A record never gets ID 0 from `replace()`, and an ID it has is kept and can't be given to another record. Search Replace keeps the record's ID, so a script that later uses that ID (`ReflectChanges`) still updates the same record.

## Context

- `memory_local::replace` (`Felix/memory_local.cpp`) stored the new record without looking at its ID, and didn't add the ID to `m_ids`.
- Search Replace (`CSearchWindow::replace_in_memory`, `Felix/SearchWindow.cpp`) passes a `replacer::replaced_copy`, which is a `clone()`, so it had ID 0. `ReflectChanges` with the old ID then found nothing and added a second record.
- Editing a blank glossary record passes a new record with ID 0 to `replace()`.
- Contract K4 (copied from the index): `replace` gives `new` an unused ID only if it has none, keeps an ID it has, and adds the ID to `m_ids`. `replace_in_memory` gives the replaced copy the record's ID. `clone()` is unchanged (many other callers).
- Not included: Replace doing nothing on the only or last match (#111, workstream E).

## Scope

- `Felix/memory_local.cpp`: `replace`.
- `Felix/SearchWindow.cpp`: `replace_in_memory`, one line.
- Tests: `Felix/locked_memory_test.cpp`, new suite `TestReplaceKeepsIds`.
- `memory_fake::replace` (a test fake) is left as it is.

## Verification (test first)

1. **replace_gives_unused_id:** `replace()` with a record with no ID, then add another record: all three IDs nonzero and different.
2. **replace_keeps_id:** a record with an unused ID keeps it, and a record added later doesn't get it.
3. **replace_does_not_reuse_deleted_id (#75):** delete a record, then `replace()` with a record with no ID: it doesn't get the deleted record's ID.
4. **edit_in_each_view:** an edit in each of the nine view states keeps the ID; an edit with a record with no ID gives it an unused, nonzero ID.
5. **replace_then_reflect_changes / replace_page_then_reflect_changes / replace_all_then_reflect_changes:** Replace (directly, through the Replace link on the page with two matches, and through Replace All), then `App2.ReflectChanges` with the record's ID: still one record, with that ID and the reflected text.

Mutations: no ID given when there is none; ID always replaced; ID not added to `m_ids`; Search Replace doesn't copy the ID.

## Completion

- [ ] Red count recorded, green all pass, mutations caught.
- [ ] Committed; index status and execution record updated.

## Execution record

- **Red (`qa-runs\3.0.3-records\red`):** `TestReplaceKeepsIds` 7 of 7 failed (4 failed: the replaced record had ID 0, or a later record got the same ID; 3 aborted: `ReflectChanges` added a second record).
- **Green:** passes in the 13-suite run; `TestRecordIdsKept`, `TestLockedMemory`, `TestCSearchWindow`, `test_handle_replace_all` pass.
- **Mutations:** 4 tried, 4 caught: no ID when there is none (121a), ID always replaced (121b, caught by `TestLockedMemory`), ID not added to `m_ids` (121c), Search Replace doesn't keep the ID (121d).
- **Full run (step 04):** `TestCorrectReplacedRecord` (workstream A's) fails 4 of 8 cases: its setup expects Search Replace to give the record another ID, which this step stops. Fixed in 0680883 after the coordinator's go-ahead: the Search Replace cases now expect the same ID (red with 121d and 121b, see step 04).
- **Commit:** a11513c "3.0.3 H #121: replace() and Search Replace keep record IDs".
- [x] Red count recorded, green all pass, mutations caught. [x] Committed.
