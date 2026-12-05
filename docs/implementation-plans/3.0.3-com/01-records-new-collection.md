# Step 01: `Records` gives a new collection on each read (#114)

Index: [index.md](index.md). Design: release plan section "C. Scripting (COM)", #114.

## Objective

Reading `IMemory.Records` again while a `For Each` loop over an earlier read is running must not affect that loop. Each read returns its own `CRecords`.

## Context

- `CComMemory::get_Records` (`Felix/ComMemory.cpp`) calls `m_records->set_records(...)` on one member `CRecords`. `CRecords::set_records` (`Felix/ComRecords.cpp`) clears and refills `m_coll`. The `For Each` enumerator (`CComEnumOnSTL`, `Felix/ComRecords.h`) iterates `m_coll` directly and holds a reference to the collection's `IUnknown`. A second read invalidates its iterators: Debug shows `vector iterators incompatible`, then Felix stops.
- Contract **K1** (copied from the index): `STDMETHODIMP CComMemory::get_Records(IRecords **pVal)`, signature unchanged. Each call creates a new `CComObject<CRecords>`, fills it with `set_records(m_memory->get_records())` and returns it with one reference, owned by the caller. The member `CComMemory::m_records` and its `FinalConstruct`/`FinalRelease` code are removed. If creating or filling the collection fails, it returns that `HRESULT` and the new object is freed.
- Lifetime: the enumerator keeps its own collection alive, so a loop still works after the script drops its `Records` reference. Each `CRecord` holds a `record_pointer` (shared), so records stay valid if the memory changes.
- Visible change for scripts: a `Records` list read earlier no longer changes when `Records` is read again.

## Scope

- `Felix/ComMemory.h`, `Felix/ComMemory.cpp`: as K1.
- Tests in `Felix/ComMemory_test.cpp`, new suite `TestComRecordsReread`.
- Not included: `CSearchResults::set_matches` and `CMemories::load_memories` refill the same way. Step 03 tests `CMemories`; report `CSearchResults`.

## Verification (test first)

New tests, each with a memory of 3 records:
1. **memory_reread_during_loop:** get `Records`, get `_NewEnum`, `Next` one item, read `Records` again. `BOOST_REQUIRE` that the first collection still has 3 items and that its item 1 is the same `IRecord` as before. Then finish the loop: 3 records visited, in order, sources correct. Expected red: the identity/count `REQUIRE` fails (same object refilled).
2. **glossary_reread_during_loop:** the issue's path: `App2.Glossaries.Item(1)`, loop over its `Records`, read `.Records.Count` at item 2, finish the loop. Same checks. Expected red: same.
3. **earlier_list_unchanged_when_memory_grows:** read `Records`, add a record to the memory, read again: first has 3, second has 4. Expected red: first has 4.
4. **loop_outlives_records_reference (guard):** release the `IRecords` pointer after `_NewEnum`, then enumerate all 3. Passes before and after; checks K1's lifetime.

Run `-Only TestComRecordsReread,TestComMemory,TestComRecords,TestComMemories,TestApp2` red, then green. Mutations (one at a time, backup and restore, checksums): skip `set_records`; return the collection without its reference (must not be committed; may crash, counted as caught only if the suite fails); keep a shared static collection that is refilled.

## Completion

- [ ] Red count recorded (expected 3 of 4 fail), green all pass, mutations caught.
- [ ] Committed; index status and execution record updated.

## Execution record

- Baseline (df32c36, full rebuild): 383 suites, 2957 cases, 0 failed (`qa-runs\3.0.3-com\baseline`).
- **Red** (tests only, unfixed code): `TestComRecordsReread` 3 of 4 failed, as expected: `memory_reread_during_loop` and `glossary_reread_during_loop` stopped at `REQUIRE item_at(records, 1).IsEqualObject(first_item)` (the loop's collection was refilled); `earlier_list_unchanged_when_memory_grows` got 4, not 3. `loop_outlives_records_reference` passed (guard). No assertion or crash (`qa-runs\3.0.3-com\red01`).
- **Green** (fix, full rebuild after the header change): 13 suites (`TestComRecordsReread`, `TestComMemory`, `TestComRecords`, `TestComMemories`, all `TestApp2*`), 57 cases, 0 failed (`qa-runs\3.0.3-com\green01`).
- Mutation: run together with step 02's, see the log and step 02's record.
- Deviation: `get_Records` now checks for a NULL out pointer with `CHECK_OUT_PTR` (`E_POINTER`, as the old `QueryInterface` gave).
- **Deviation (mutation):** the planned mutation "return the collection without its reference" was **not run**. It would free the collection while the test still uses it, so the result would be undefined behaviour (a crash or nothing), not a clean CAUGHT or MISSED. The two other planned mutations ran and were caught (`qa-runs\3.0.3-com\mutation.txt`).
