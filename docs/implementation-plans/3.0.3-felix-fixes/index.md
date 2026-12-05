# Implementation plan: 3.0.3 workstream E, Felix fixes

Source design: `docs/release-3.0.3-plan.md` (untracked, in the main checkout), section "E. Felix fixes" and decision 3, approved 2026-11-30 (#125 added 2026-12-01). Feature record: [../../features/3.0.3-felix-fixes.md](../../features/3.0.3-felix-fixes.md). Branch `fix/3.0.3-felix-fixes`, base `origin/main` ba837e3. Log: [log.md](log.md).

Purpose: fix #125 (Edit Record carries formatting over), #111 (Replace page Find and Replace), #102 (100 can't be typed in Minimum fuzzy score), #74 (empty-glossary message), and part of #28 (Debug heap check, repeated registry read). No new features.

## Shared constraints (every step)
- **Test first.** Write the failing test, run it on the unfixed code and record how many checks fail; then fix; then break each check of the fix in turn (mutation) and show a test fails. Back up a file before a mutation and restore it from the backup (compare SHA-256); never use Git to restore or reset files.
- **Builds through the build lock only**, one at a time: put the commands in a `.ps1` in the scratch folder and run `powershell -NoProfile -ExecutionPolicy Bypass -File <scratch>\with-build-lock.ps1 -Label 'E: <what>' -Script <your.ps1>`, in the foreground, with a `timeout` per step inside. Mutation scripts stop after 3 invalid results in a row and end `mspdbsrv` between builds.
- **Build and tests:** `MSBuild Felix\Felix.vcxproj /p:Configuration=Testing /p:Platform=Win32` (`C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe`); `/t:Rebuild` after a header change. Suites: `tools\run-test-suites.ps1 [-Only A,B] -OutDir <dir>`, one process per suite; after a crash look for failed/aborted tests and `.debug.txt` files. `runlog` is unavailable (no Python): keep every log in `MAIN\qa-runs\3.0.3-felix-fixes\` and cite paths and counts.
- **Never build `Unicode_Debug`.** Don't start Felix, Word, Excel or PowerPoint; don't run `/RegServer` or `regsvr32`. Checks in the app go to the feature doc's "Checks still needed".
- **Resources:** new string IDs **33250–33299** only, in `Felix/resource.h` (CRLF). `Felix/FelixENG.rc` and `Felix/FelixJPN.rc` are cp932 with CRLF: edit byte-exact, check with `git diff --text` and decode JP with `iconv -f cp932 -t utf-8`. After an `.rc` or `resource.h` change, rebuild `Felix\EngResource\Felix English.vcxproj` and `Felix\JpnResource\Felix Japanese.vcxproj` as **`Unicode_Release|Win32`** (outputs `Felix\Unicode_Release\lang\*.dll`) and copy both to `Felix\Testing\lang\` before running tests; then rebuild Felix `Testing` with `/t:Rebuild`.
- `UNIT_TEST` and `DEBUG` and `_DEBUG` are defined in `Testing`. Code under `#ifndef UNIT_TEST` isn't run by unit tests; say so where it matters.
- Commit locally per step, staging by path; no push, no PR, no GitHub changes, no Claude attribution in commits.

## Contracts (fixed here; task files copy them unchanged)

| # | Contract | Produced by | Consumed by |
|---|---|---|---|
| C1 | Free function `void set_editor_html(html::document_ptr doc, const _bstr_t &text)` declared in `Felix/SourceAndHtmlEdit.h`, defined in `SourceAndHtmlEdit.cpp` outside any `UNIT_TEST` guard. It makes `text` the whole content of the document's body, for empty text too. `CSourceAndHtmlEdit::SetText` (non-test build) calls `ensure_document_complete()`, then `set_editor_html(m_html_edit.get_document(), text)`, then sets the Source tab as now. | 01 | 01 |
| C2 | New string `IDS_REPLACE_NO_MORE_MATCHES` = **33250**. EN `"No more matches. Click Find to start again from the first match."`, JP `"これ以上一致するエントリはありません。[検索] をクリックすると、最初の一致から表示します。"` | 02 | 02 |
| C3 | `CSearchWindow` gets `mem_engine::search_match_ptr m_replace_shown`: the match shown on the Replace page, or null when none is shown. `m_current_match` stays the index that the next Find shows. Replace changes only `m_replace_shown`'s record. | 02 | 02 |
| C4 | `IDS_GLOSSARY_EMPTY_NO_SAVE` (543) text: EN `"No glossary is open"`, JP `"開いている用語集がありません"`. The check (`m_model->empty()`) doesn't change. | 04 | 04 |
| C5 | `CLeakChecker` (`common/debugutilities.h`) sets `_CRTDBG_ALLOC_MEM_DF \| _CRTDBG_CHECK_EVERY_1024_DF \| _CRTDBG_LEAK_CHECK_DF`. `memory_header::modified_by_current_user()` uses `get_record_username()`, and calls `get_current_user()` only when that is empty. | 05 | 05 |

## Tasks

| ID | Task file | Outcome | Depends on | Status |
|---|---|---|---|---|
| 00 | (this index) | Baseline: full `Testing` run on ba837e3 plus the plan commit | none | done (log.md) |
| 01 | [01-editor-settext.md](01-editor-settext.md) | #125: `SetText` replaces the whole body | 00 | done (1ecd8a3) |
| 02 | [02-replace-page.md](02-replace-page.md) | #111: Find after the last match, Replace on the shown record | 00 | done (52c605c) |
| 03 | [03-fuzzy-score-box.md](03-fuzzy-score-box.md) | #102: `ES_AUTOHSCROLL` on the score boxes | 02 (shares `.rc` files) | done (7d9425a) |
| 04 | [04-empty-glossary-message.md](04-empty-glossary-message.md) | #74: message text | 03 (shares `.rc` files) | done (4ba48cf) |
| 05 | [05-debug-speed.md](05-debug-speed.md) | #28 part: heap-check frequency and saved user name | 00 | done (889d64c) |

## Execution order
00, 01, 02, 03, 04, 05, then the final full run. 02, 03 and 04 edit the same `.rc` files, so run them in order. Each step runs its own suites; the final run covers all suites on the head commit and is recorded in the feature doc and `log.md`.

## Requirement mapping (release plan section E)

| Requirement | Step |
|---|---|
| #125 confirm the cause; replace the whole body, empty text too; tests: formatted then plain, formatted three times, formatted then empty then plain | 01 (cause confirmed in the feature doc) |
| #111 reproduce the two Replace problems first; displayed match separate from next position; say so past the end; next Find shows the first; Replace changes exactly the shown record; Replace All unchanged; tests for 1/2/3 matches, still matching or not, first and last, rejected value, nothing shown | 02 |
| #102 `ES_AUTOHSCROLL` in both languages; check Minimum Match Score | 03 |
| #74 decision 3 text, EN and JP; keep the check and ID; empty open glossary can still be saved | 04 |
| #28 `_CRTDBG_CHECK_EVERY_1024_DF`; saved user name first; Preferences name used next | 05 |

## Overall completion criteria
All steps done with red, green and mutation results recorded; full `Testing` run on the head commit with no new failures against the baseline; language DLLs rebuilt and copied; the app checks and pending Debug checks listed in the feature doc.

## For implementers
Update the step's status and commits in the table above. Record evidence, deviations and blockers in the task file's execution record, and run tables in `log.md`. Keep this index short.
