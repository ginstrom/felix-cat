# Step 03: test `CMemories::load_memories` the same way

Index: [index.md](index.md). Design: release plan section "C. Scripting (COM)", last bullet of #114.

## Objective

Find out, with a unit test, whether reading `App2.Memories` / `App2.Glossaries` again during a `For Each` loop over an earlier read breaks that loop. **If it does, don't fix it:** keep the test as a documented known failure and draft an issue text.

## Context

- `CApp2::get_Memories` / `get_Glossaries` (`Felix/App2.cpp`) call `set_model` on one member `CMemories`, and `CMemories::load_memories` (`Felix/Memories.cpp`) clears and refills `m_coll`, the vector the enumerator iterates. Same pattern as #114.
- K1 (from step 01, unchanged): `CComMemory::get_Records` returns a new collection per read. Not used directly here.

## Scope

- Tests only, in `Felix/App2_test.cpp`, new suite `TestApp2MemoriesReread`: memories and glossaries. Two memories loaded; get `Memories`, `_NewEnum`, `Next` one, read `Memories` again, then check the first collection's item 1 is the same `IMemory` as before. Use `BOOST_CHECK` and return early on failure, so the test never uses an invalidated enumerator.
- If it fails as expected: mark each case `*boost::unit_test::expected_failures(n)` with a comment naming the draft issue, so the suite stays green and the test reports a change once someone fixes it. Draft the issue in `qa-runs\3.0.3-com\issue-draft-memories-reread.md` (main checkout). Don't file it.
- No production code changes.

## Verification

Run `-Only TestApp2MemoriesReread`: record the raw failure first (before adding `expected_failures`), then the passing run with expected failures.

## Completion

- [ ] Result recorded; issue text drafted if it fails.
- [ ] Committed; index status and execution record updated.

## Execution record

- **Raw run** (no `expected_failures`, `qa-runs\3.0.3-com\red03`): both cases failed at the identity check, "the list a loop is using was refilled". So `CMemories::load_memories` has the #114 problem for `App2.Memories` and `App2.Glossaries`. No crash (the tests stop before using the enumerator).
- Not fixed, as the plan says. Issue text drafted in `qa-runs\3.0.3-com\issue-draft-memories-reread.md`, then filed (user-approved, 2026-12-05) as **#139** (open). Debug Felix reproduced it in the s39 app check (assertion `vector iterators incompatible`). It also lists, from the code only, `CSearchResults::set_matches` (`CurrentMatches`, `CurrentGlossMatches`) and the shared `CurrentMatch` object.
- **With `expected_failures(1)`** (`qa-runs\3.0.3-com\expected03`): `TestApp2MemoriesReread`, `TestApp2ActiveLoaded`, `TestApp2`: 17 cases, 0 failed; each new case reports "1 expected failure".
- The test helper gives `CApp2` its first reference (`make_list_app2`), see step 02's record.
