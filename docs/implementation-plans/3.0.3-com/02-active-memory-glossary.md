# Step 02: `ActiveMemory` and `ActiveGlossary` return the loaded one (#76)

Index: [index.md](index.md). Design: release plan section "C. Scripting (COM)", #76, and decision 4.

## Objective

`App2.ActiveMemory` / `App2.ActiveGlossary` return a new `Memory` object connected to the first loaded memory / glossary on each read. With nothing loaded they return the same blank object as before, and reading them never adds a memory.

## Context

- `CApp2::FinalConstruct` (`Felix/App2.cpp`) creates `m_active_memory` / `m_active_glossary`; the getters return them, never connected (`CComMemory` wraps its own empty `memory_local`).
- `memory_model::get_first_memory()` **adds** a memory when there is none; `FelixModelInterface::empty()` checks first.
- Contract **K2** (copied from the index): `CApp2::get_ActiveMemory(IMemory**)` / `get_ActiveGlossary(IMemory**)`, signatures unchanged. Model: `app::get_app().get_model()` / `app::get_app().get_glossary_window()->get_model()`. If `model->empty()`, return the existing blank member `m_active_memory` / `m_active_glossary` as today (decision 4); `get_first_memory()` is never called then. Otherwise create a new `CComObject<CComMemory>`, `set_memory(model->get_first_memory())`, and return it with one reference owned by the caller.
- Uses K1 from step 01 (`Records` is a new collection per read); the tests count records through it.
- `add_memory()` puts the new memory first.
- Lifetime: a returned object holds a `memory_pointer`, so a memory closed in Felix stays alive in that object until the script releases it; writes to it then reach nothing loaded.

## Scope

- `Felix/App2.cpp` only (header unchanged). Tests in `Felix/App2_test.cpp`, new suite `TestApp2ActiveLoaded`.

## Verification (test first)

1. **active_memory_is_first_loaded:** memory model cleared, one memory with 2 records: `GetSize` 2, `Records.Count` 2, `IsMemory` true. Red expected (0).
2. **active_glossary_is_first_loaded:** glossary model cleared, one glossary with 3 records: `GetSize` 3, `IsMemory` false. Red expected.
3. **nothing_loaded_adds_nothing (memory and glossary):** cleared models: call succeeds, object non-null, size 0, model still `empty()`. Passes before the fix (guard for the `empty()` check).
4. **earlier_reference_keeps_its_memory (memory and glossary):** A with 2 records, read → r1; add B (first) with 1 record, read → r2: r1 size 2, r2 size 1. Red expected.
5. **add_record_reaches_loaded_memory:** `AddRecord` through `ActiveMemory` grows the model's first memory. Red expected.

Run `-Only TestApp2ActiveLoaded,TestApp2,TestApp2ActiveMemory,TestApp2ActiveGlossary,TestApp2Memories,TestApp2Glossaries,TestComMemory,TestComRecordsReread`. Mutations: drop the `empty()` check (memory, then glossary); rebind the shared member instead of a new object (memory, then glossary); glossary getter uses the memory model.

## Completion

- [ ] Red count recorded, green all pass, mutations caught.
- [ ] Committed; index status and execution record updated.

## Execution record

- **First red run invalid** (`qa-runs\3.0.3-com\red02`, `red02-cases`, `green02`, `diag02`): every run crashed with an access violation at 0xdddddde5. Checkpoints (`diag02`) put it in `application.Release()`. Cause: the test helper did `CreateInstance(&ccomptr)`, which leaves the object with no references, so the returned copy freed `CApp2` early. A test bug, not a product bug: the existing `App2_test.cpp` tests use the same pattern but never release the object, so they leak instead. Fixed with helpers that give the object its first reference (`make_app2`, and `make_mem`/`make_app2` in `TestComRecordsReread`, separate commit). The per-case runner (`cases.ps1`) was dropped: its filter didn't isolate cases.
- **Red** (`red02b`): the two getters put back to the old behaviour from a backup (`return m_active_memory->QueryInterface(pVal)`), App2.cpp restored afterwards, checksum OK. `TestApp2ActiveLoaded`: 6 of 8 failed for the expected reasons (sizes 0, `IsMemory` true for the glossary, `AddRecord` didn't reach the loaded memory); the two `nothing_loaded_*` guards passed. No crash. `TestComRecordsReread` 4 of 4 passed with the reference fix.
- **Green** (`green02b`): 14 suites, 65 cases, 0 failed.
- Mutation: see the log (`qa-runs\3.0.3-com\mutation.txt`).
