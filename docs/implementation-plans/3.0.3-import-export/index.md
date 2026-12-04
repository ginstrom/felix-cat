# Implementation plan: 3.0.3 import and export

Source design: [`../../release-3.0.3-plan.md`](../../release-3.0.3-plan.md) is untracked on purpose; read section "B. Import and export" and decisions 1 and 2 from the main checkout. The feature doc is [`../../features/3.0.3-import-export.md`](../../features/3.0.3-import-export.md). Base: `origin/main` ba837e3. Log: [`log.md`](log.md).

Purpose: fix five import and export bugs without changing file formats, defaults or adding options.

## Shared constraints (every step)

- **Test first.** Write the failing test, run it on the unfixed code and record how many tests fail and why. Fix. Then break each of the fix's checks one at a time (mutation, from a backup of the file, restored from the backup) and show the tests catch each one.
- Unit tests: `Testing|Win32`, one process per suite through `tools/run-test-suites.ps1`. Every build and test run goes through `with-build-lock.ps1`. Evidence goes in `qa-runs/3.0.3-import-export/` in the main checkout (never committed).
- Don't start Felix or Office, don't register anything, don't push. No Claude attribution in commits.
- `.rc` files keep their encoding (`FelixJPN.rc` is Shift-JIS, not UTF-8). New string IDs only in 33200-33249.

## Tasks

| Step | Task file | Outcome | Depends on | Status |
|---|---|---|---|---|
| 01 | [01-tabbed-import-bom.md](01-tabbed-import-bom.md) | #78: the first term of a tab-delimited import has no byte order mark | none | done (see git log) |
| 02 | [02-tmx-keep-tabs.md](02-tmx-keep-tabs.md) | #84: TMX export keeps tabs and still removes forbidden characters | none | done (see git log) |
| 03 | [03-typed-export-languages.md](03-typed-export-languages.md) | #70, #77 (part): typed language names in the export dialog | none | done (see git log) |
| 04 | [04-empty-import-files.md](04-empty-import-files.md) | #72: zero-byte Multiterm files give the "empty or corrupt" message; same check for Trados and TMX | none | done (see git log) |
| 05 | [05-multiterm-language-list.md](05-multiterm-language-list.md) | #112: `***` isn't offered as a language | none | done (see git log) |

Execution order: 01, 02, 03, 04, 05. The steps edit different code and can run in parallel, except that 04 and 05 both edit `ImportMultitermFile.cpp` and its test file, so run them one after the other. Only step 03 touches resource files.

## Requirement map

| Issue | Step |
|---|---|
| #78 | 01 |
| #84, decision 1 | 02 |
| #70, #77 (part), decision 2 | 03 |
| #72 | 04 |
| #112 | 05 |

## Completion criteria

- All five steps done, each with its red result, green result and mutation result in its execution record.
- Full unit-test run on the head commit with no new failures against the baseline; counts in the feature doc.
- The feature doc lists the app checks still to run, and the text for what stays open in #77.

## Open questions

None blocking. Assumption: the typed name is compared exactly except for case (no trimming of spaces), as decision 2 says.

## For implementers

Set your step's status and commits in the table above. Record evidence, deviations and blockers in the task file's execution record. Anything the whole plan accumulates (test counts, outcome lines) goes in `log.md`.
