# Implementation plan: 3.0.3 workstream H, records (Undo, saved results and IDs)

Source design: the release plan `docs/release-3.0.3-plan.md` in the main checkout (untracked), section "H. Records: Undo, saved results and IDs", added 2026-12-01; the #122 choice was approved by the user on 2026-12-05 (below). Feature record: [../../features/3.0.3-records.md](../../features/3.0.3-records.md). Branch `fix/3.0.3-records`, base `origin/main` 16f93c7 (A, B, C, F and #73 merged). Log: [log.md](log.md).

Purpose: three record bugs, fixed test-first, without new commands, options, file-format or COM changes.

- **#122 (P2):** Undo and Trim Spaces can lose records.
- **#120 (P2):** saving search results can change stored records' IDs, even in locked memories.
- **#121 (P3):** Search Replace, and editing a blank glossary record, store ID 0.
- **Not in H:** #123 (the user decided A covers it), and "Replace does nothing on the only or last match" (#111, workstream E).

## Decision (#122, approved 2026-12-05)

A record whose source or translation is empty, or would become empty after trimming, is **left as it was** by Trim Spaces; the rest are trimmed, and the message says how many were left. No records are lost, and the action still finishes. Strip Tags keeps dropping records that become empty (`strip_makes_empty`); Undo must restore them. Both actions finish the backup and work out every new text before changing or clearing the memory; if either step fails, the memory is left unchanged, Undo isn't offered and its message isn't shown.

## Shared constraints (every step)

- **Test first.** Write the regression tests, build, run them on the unfixed code and record how many fail and how. Then fix, rerun, and run the suites around it. Then break each check of the fix one at a time (mutation) and show a test catches it; stop a mutation run after 3 INVALID results in a row. Never weaken a test to get green.
- Tests are Boost.Test in `Felix\Testing\Felix.exe` (`Testing|Win32`), run per suite through `tools\run-test-suites.ps1`. New suites go in `Felix\locked_memory_test.cpp`, which already has the record, frame, Manager and COM helpers (no new files in `Felix.vcxproj`).
- Builds go through the machine-wide build lock (`with-build-lock.ps1`), with `MSBUILDDISABLENODEREUSE=1`, a timeout on each step, and `mspdbsrv` ended between builds. Long runs get the silent watchdog.
- New strings use IDs 33300-33349 only, in both `FelixENG.rc` (Windows-1252) and `FelixJPN.rc` (Shift-JIS). Check the bytes before and after. Rebuild both language DLLs and copy them to `Felix\Testing\lang` before relying on test output.
- `SearchWindow.cpp` changes stay minimal: E (#111) rebases onto H.
- Evidence goes to `qa-runs\3.0.3-records\` in the main checkout, never committed. Don't start Felix or Office, don't `/RegServer`, don't push.
- Commit per step, messages "3.0.3 H #NNN: ...", no attribution lines.

## Contracts

| # | Contract | Produced by | Consumed by |
|---|---|---|---|
| K1 | `virtual bool CTranslationMemory::restore_record(record_pointer)`: puts a record back exactly as it is (an empty source or translation is kept; a record isn't dropped because another has the same text; the context isn't changed). Keeps the record's ID unless it is 0 or already used. Returns false, and changes nothing, if the memory is locked. The base class falls back to `add_record`; `memory_local` overrides it | 01 | 01 |
| K2 | `ActionRevertible::change_records(text_change, if_empty)`: backs up every record and works out every new text first; only then clears and refills the memory. A record whose new source or translation is empty is left as it was (`LEAVE_AS_IT_WAS`, Trim Spaces) or dropped (`DROP`, Strip Tags). If refilling fails, the memory is restored from the backup. On any failure the exception is passed on and `undo()` does nothing (`m_done` is false). `m_num_left` holds how many records were left | 01 | 01 |
| K3 | `virtual wstring UndoableAction::notice()`: extra text for the message after a successful `redo()`, empty by default. `ActionTrimSpaces` returns `IDS_TRIM_SPACES_LEFT` (33300) with the count when it left any. `CManagerWindow::redo` sets the Undo message only after `redo()` returns, and adds the notice | 01 | 01 |
| K4 | `memory_local::replace(old, new)`: gives `new` an unused ID only if it has none, keeps an ID it has, and adds the ID to `m_ids`. `CSearchWindow::replace_in_memory` gives the replaced copy the record's ID. `clone()` is unchanged | 03 | 03 |
| K5 | `CSearchWindow::save_results` adds a copy of each result (`clone()` plus the original ID) to the temporary memory. Only a copy whose ID another result already has gets a new ID | 02 | 02 |

## Steps

| Step | File | Outcome | Depends on | Status |
|---|---|---|---|---|
| 01 | [01-bulk-actions-keep-records.md](01-bulk-actions-keep-records.md) | #122: Trim Spaces and Strip Tags lose no records; a failed action changes nothing and offers no Undo (K1-K3) | baseline | done, 58f38a5 |
| 02 | [02-save-results-copies.md](02-save-results-copies.md) | #120: Save Results adds copies with their IDs (K5) | 01 (same test file; order only) | done, 1723c22 |
| 03 | [03-replace-keeps-ids.md](03-replace-keeps-ids.md) | #121: `replace()` and Search Replace keep or give IDs (K4) | 02 (order only) | done, a11513c; full run shows `TestCorrectReplacedRecord` failing (step 04) |
| 04 | [04-final-run.md](04-final-run.md) | Full Testing run, Release build, manual check steps | 01-03 | full run and Release build done; one suite failing, waiting for a decision |

Order: 01, 02, 03, 04, one at a time (one build at a time on this machine).

## Requirement mapping

| Req (release plan H) | Step |
|---|---|
| #122: finish backup and prepare changes before changing the memory; failure leaves it unchanged, no Undo | 01 |
| #122: empty record first/middle/last, both actions; source and translation of only spaces; before and after Undo; records on screen still work; `TestUndoAfterInterruptedBackup` expects all three; no Undo link after a failure | 01 |
| #122: Strip Tags still drops records that become empty; Undo restores them | 01 |
| #120: copies with original IDs; stored IDs unchanged after save and cancel, locked and unlocked; temporary memory holds only copies; saved file keeps IDs | 02 |
| #121: `replace()` gives an unused ID only when there is none and records it; keeps an existing ID; Search Replace keeps the ID; ReflectChanges after Replace / Replace All leaves one record; IDs kept in ordinary edits in each view; deleted ID not reused | 03 |
| App checks | 04 (steps written in the feature doc, run later in a desktop session) |

## Completion

All unit suites pass on the head commit, with counts in the feature doc and [log.md](log.md). Red and green counts and mutation results recorded per step. `Unicode_Release|Win32` builds with 0 errors. Manual check steps written in the feature doc.
