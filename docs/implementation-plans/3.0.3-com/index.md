# Implementation plan: 3.0.3 workstream C, scripting (COM)

Source design: the release plan `docs/release-3.0.3-plan.md` in the main checkout (untracked), section "C. Scripting (COM)" and decision 4, approved 2026-11-30. Feature record: [../../features/3.0.3-com.md](../../features/3.0.3-com.md). Branch `fix/3.0.3-com`, base `origin/main` ba837e3. Log: [log.md](log.md).

Purpose: fix two COM bugs without changing any interface (no IDL, no new strings).

- **#114 (P2):** `IMemory.Records` refills one shared collection on every read, so reading it again during a `For Each` loop invalidates the loop's enumerator (Debug assertion, then crash).
- **#76 (P2):** `App2.ActiveMemory` and `App2.ActiveGlossary` return a blank object that isn't connected to the loaded memory or glossary.

## Shared constraints (every step)

- **Test first.** Write the regression test, build, run it on the unfixed code and record how many cases fail and why. Then fix, rerun, and run the suites around it. Then break each check of the fix one at a time (mutation) and show a test catches it. Never weaken a test to get green.
- **Tests** are Boost.Test in `Felix\Testing\Felix.exe` (`Testing|Win32`, defines `_DEBUG`, `/MTd`, so checked iterators assert). A red test must fail through a `BOOST_REQUIRE`/`BOOST_CHECK`, **before** it touches an invalidated enumerator, so red is a clean failure, not an assertion dialog.
- COM tests use the real ATL objects (`CComObject<...>::CreateInstance`) and, for `CApp2`, the real `app::get_app()` models, as the existing tests in `App2_test.cpp` and `ComMemory_test.cpp` do. There is no Office or out-of-process COM here, so no fake is needed.
- **Builds go through the build lock**, one at a time: a `.ps1` in the scratch folder run by `with-build-lock.ps1 -Label 'C: <what>' -Script <ps1>`. MSBuild: `C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe Felix\Felix.vcxproj /p:Configuration=Testing /p:Platform=Win32 /m /v:minimal /nologo`. Rebuild after a header change. Tests: `tools\run-test-suites.ps1 [-Only A,B] -OutDir <evidence>`.
- Source files here are ASCII with CRLF and no BOM; keep that. No new files in `Felix.vcxproj`.
- Evidence (logs, mutation scripts) goes to `qa-runs\3.0.3-com\` in the main checkout, never committed. Don't start Felix or Office, don't `regsvr32`/`/RegServer`, don't push.
- Commit per step, no attribution lines. Update this index (status, commits) and the task file's execution record in the step's last commit.

## Contracts (task files copy these unchanged)

| # | Contract | Produced by | Consumed by |
|---|---|---|---|
| K1 | `STDMETHODIMP CComMemory::get_Records(IRecords **pVal)`, signature unchanged. Each call creates a new `CComObject<CRecords>`, fills it with `set_records(m_memory->get_records())` and returns it with one reference, owned by the caller. The member `CComMemory::m_records` and its `FinalConstruct`/`FinalRelease` code are removed. If creating or filling the collection fails, it returns that `HRESULT` and the new object is freed. | 01 | 01, 03, 04 |
| K2 | `CApp2::get_ActiveMemory(IMemory**)` / `get_ActiveGlossary(IMemory**)`, signatures unchanged. Model: `app::get_app().get_model()` / `app::get_app().get_glossary_window()->get_model()`. If `model->empty()`, return the existing blank member `m_active_memory` / `m_active_glossary` as today (decision 4); `get_first_memory()` is never called then. Otherwise create a new `CComObject<CComMemory>`, `set_memory(model->get_first_memory())`, and return it with one reference owned by the caller. | 02 | 02, 04 |

## Steps

| Step | File | Outcome | Depends on | Status |
|---|---|---|---|---|
| 01 | [01-records-new-collection.md](01-records-new-collection.md) | #114: `Records` gives a new collection on each read (K1) | baseline run | done, bcadb28 |
| 02 | [02-active-memory-glossary.md](02-active-memory-glossary.md) | #76: `ActiveMemory`/`ActiveGlossary` connected to the first loaded one (K2) | 01 (same files' tests; order only) | done, 4237f66 (test fix 9161b29) |
| 03 | [03-memories-reread-test.md](03-memories-reread-test.md) | `CMemories::load_memories` tested the same way; issue text drafted if it fails | 01 | done, 5b18d00 |
| 04 | [04-final-run-and-app-checks.md](04-final-run-and-app-checks.md) | Full unit-test run on head; app-check scripts written (not run) | 01-03 | done (commit below) |

Order: 01, 02, 03, 04, one at a time (one build at a time on this machine).

## Requirement mapping

| Req (release plan C) | Step |
|---|---|
| #114: new `CRecords` per read; loop + re-read test, memory and glossary | 01 |
| #76: new wrapper per read; counts and `IsMemory`; nothing loaded adds nothing; earlier reference keeps old memory | 02 |
| `CMemories::load_memories` tested; separate issue if it fails (it failed: #139) | 03 |
| Repeat the #114 script in Debug and Release; release-note text | 04 (scripts), feature doc |

## Completion

All unit suites pass on the head commit, with counts in the feature doc. Red and green counts and mutation results recorded per step. App checks written as scripts in `qa-runs\3.0.3-com\` for the supervised session; they ran in s39 and s40 (2026-12-05), results in the feature doc's "App checks".

## Open questions

None blocking. Assumption A1: with nothing loaded, the property returns the **same** blank member object as before, not a new blank one (decision 4 read literally).

## For implementers

Set your step's status and commits here. Record commands, red/green counts, mutation results and deviations in the task file's execution record; cumulative figures go in [log.md](log.md).
