# Felix 3.0.2 release plan

Status: scope and decisions approved, 2026-11-29. Base: `origin/main` = v3.0.1. 26 issues are open.

## Goal

3.0.2 is a correctness release. It fixes the P2 bugs that corrupt or lose data, or that silently give wrong results, and closes a batch of cheap P3 annoyances found in QA sessions 6–9. No new features and no build or toolchain changes.

**In scope: 22 issues** (10 of the 11 open P2s, plus 12 P3s). One more, #43, is partly closed by those fixes.
**Deferred: 4 issues, plus 1 time-boxed investigation (#28).**

## Scope at a glance

Size: XS = a few lines plus a test; S = under a day; M = one to two days.

| # | Pri | Issue | Size | Workstream |
|---|---|---|---|---|
| 23 | P2 | Regex Quick Search applies Minimum Reliability as an upper bound | XS | A |
| 29 | P3 | About dialog: `about.html` missing | XS | A |
| 50 | P3 | FAQ and add-in Help open legacy manual pages | XS | A |
| 34 | P3 | Out-of-range auto glossary length silently resets to 0 | XS | A |
| 35 | P3 | Empty import says "The operation completed successfully" | XS | A |
| 33 | P3 | Blank Add Entry field shows an Exception dialog | XS | A |
| 24 | P2 | Replace `tag:*` matches nothing | S | B |
| 25 | P2 | Replace accepts invalid date/validated/reliability values | S | B |
| 26 | P3 | Search with no results or a bad command shows a blank page | S | B |
| 40 | P3 | Replace preview shows Created by changing | S | B |
| 20 | P2 | Untagged Replace also changes context (decision: document it) | XS | B/F |
| 51 | P2 | Word/PowerPoint Lookup and Get with ¶ selected: 96% and paragraphs merge | M | C |
| 27 | P2 | Multiterm 5.5 import shifts notes down one record | S | D |
| 19 | P2 | Open with Merge: result takes the opened file's name, Save overwrites the wrong file | M | D |
| 36 | P3 | Tab-delimited import silently drops lines without a tab | XS | D |
| 31 | P3 | Failed Save As renames the memory anyway | S | D |
| 32 | P3 | Save All pre-fills another memory's file name | S | D |
| 30 | P3 | Manager Remove → Cancel leaves "Can't reach this page" | S | E |
| 37 | P3 | Glossary Manager "Load File" does nothing | S | E |
| 41 | P3 | Cosmetic UI text (typos, wrong labels) | S | E |
| 42 | P3 | Manual text that doesn't match the app | S | F |
| 18 | P2 | Japanese manual search returns nothing | S–M | F (stretch) |
| 43 | P3 | Debug assertions (close only the cases fixed above) | — | partial |
| 28 | P2 | Large memory load / glossary import is very slow | ? | G (investigate) |

## Decisions (approved 2026-11-29)

All three recommendations below were approved as written.

1. **#19 Open with Merge: whose identity wins?** Decision: **merge into the memory that was already open (A)**. A keeps its name and path, and Save writes to A's file. This matches the manual's wording and the user's intent. Today's behavior writes A's records into B's file, which loses data. Apply the same rule to glossaries.
2. **#20 Untagged Replace scope: change the code or the docs?** Decision: **change the docs**. `replacer.cpp` `none_specified` replaces source, trans *and* context on purpose. Untagged Search also matches context (#42 item 8), so Search and Replace already agree. Changing the code would make Replace touch fewer records than Search lists. Update manual 4.5, Replace Command Help and Search Help to say "source, translation and context".
3. **#24 `tag:*`: change the code or the docs?** Decision: **change the code**. `replacer.cpp` already handles `from == L"*"` for created-by/modified-by and has tests. Only the matcher that picks candidate records fails to treat `*` as "any value".

## Workstreams

Each workstream is one PR, following the 3.0.1 pattern: a feature doc in `docs/features/`, a plan folder in `docs/implementation-plans/`, and unit tests in the Testing configuration. A–E are mostly independent and can run in parallel. B and D both touch `Felix/` but different files.

### A. Quick fixes (one PR, XS each)

- **#23** `Felix/match_tester.cpp:296` `search_match_tester_regex::test_reliability` has `>=` reversed. It should be `rec->get_reliability() >= m_params.m_min_reliability`, as the non-regex tester at line 130 does. Add a test with reliabilities 0/5/8.
- **#29** Move `setup/html-templates/{en,jp}/about.html` into `Felix/html/{en,jp}/`, which the post-build xcopy and the installer (`FelixSetup.iss:117`) already ship. Check the accept/cancel/cross PNGs that are also only in `setup/html-templates`. Add a build or CI check that `html\en\about.html` exists.
- **#50** Point `IDS_FAQ_PATH` (EN/JP) at `faq.html`, and the Word/Excel/PowerPoint Help URLs at `word.html`/`excel.html`/`powerpoint.html`. Use `jp/` when the add-in UI is Japanese. Optional: add redirect stubs on the legacy `1.html`–`8.html` pages.
- **#34** Clamp the value to 0–50 in `PropertiesDlg.cpp` (around line 258) when `GetPos32` reports an error, or keep the old value and show a message. This also removes that #43 assertion.
- **#35** Check for a zero-byte file before mapping it (`common/file.h:1264`) and show "The file is empty". This also removes that #43 assertion.
- **#33** Check for a blank source/translation in Add Entry before committing, and show a plain message instead of the "Failed to edit record" exception.

### B. Search and Replace correctness

- **#24** Make `get_matcher` (`Felix/matcher.cpp`) treat a `*` needle as match-all for created-by, modified-by and context. Test through Replace All.
- **#25** Validate before committing in `replacer.cpp` `reliability()` (integer 0–9), `validated()` (true/false) and `date_created`/`date_modified` (a real calendar date). Skip invalid TUs and report "N invalid values rejected". Also make the Search rendering survive a bad value already in memory (the `bad lexical cast` path), so an older memory doesn't blank the page.
- **#26** Show "No matches" for an empty result, and the parse error (for example an invalid regex) on the results page instead of only in `felix.log`. Do this together with #25, since both reach the same blank-page path.
- **#40** Make the preview use the same modification path as the commit, so Created by isn't shown changing. A test compares preview and commit records.
- **#20** Docs only (see decision 2). Done in workstream F.

### C. Office add-ins: trailing paragraph mark (#51)

- Word: run the lookup query (`WordController.cpp` `OnLookupAction`, lines 726/732/739) through the existing `trim_concordance_query`/`common/word_boundary_marks.h`. In `write_translation` (line 2171), shrink the target range to exclude a trailing ¶ or cell mark before replacing. Check the other `get_selection_text` callers (lines 1366, 1370, 1514) and apply the same fix where it fits.
- PowerPoint: do the same in `PowerPointInterface.cpp` `OnLookupAction` (line 222) and `OnGetAction` (line 71), using `trim_plain_concordance_query`.
- Add tests next to `word_boundary_marks_test.cpp`: trailing ¶, trailing cell mark, no mark, mark-only selection. Verify live in Word and PowerPoint with the felix-user-testing skill. This needs Office, so it can't run in CI.

### D. Import, merge and save

- **#27** `ImportMultitermFile.cpp` `import_multiterm_55_text` adds the record as soon as it has source and trans, so the `<Notes>` line that follows lands on the next record. Commit the record at the record separator (`***`) or at the next source line, and flush the last one at EOF. Extend `ImportMultitermFile_test.cpp` with a Notes-after-terms record, then do the export → import round trip from the issue.
- **#19** Implement decision 1 for memories and glossaries. Test: open A, then open B with Merge. A's name and path are kept, Save writes to A's file, and B's file is unchanged.
- **#36** Count lines that have no tab and report "Loaded N records; skipped M lines without a tab".
- **#31** Rename the memory only after the write succeeds.
- **#32** In Save All, give a never-saved memory an empty or `New N` default name, not the last-used file name. While here, fix the `CPath::RemoveFileSpec` assertion (`common/Path.h:463`, from #43) by passing a full path.

### E. Manager windows and UI text

- **#30** After Cancel at the "save now?" prompt, re-render the manager list instead of navigating to a non-existent page. Fix it in both the Memory Manager and the Glossary Manager.
- **#37** Wire up the Glossary Manager's "Load File" link. Check whether the Memory Manager's link has the same problem.
- **#41** Fix all six items: PowerPoint "Swith" (probably a UTF-16 resource or the ribbon XML) and its shortcut labels, glossary wording in the Glossary window menus, "The Glossary file [...]" in Remove, an "Updated entry." status after Edit, distinct `New N` names in the manager (shared with #32), and no format prompt on Save All for a new glossary.

### F. Documentation

- **#42** Make all nine text edits on the English pages and their Japanese counterparts, including the #20 wording from decision 2.
- **#18 (stretch)** Japanese manual search: generate `jp/searchindex.js` and `_static/searchtools.js`, using a Japanese-aware splitter (Sphinx `ja` search language, or a bigram index). Run the browser checks from the issue. If this takes more than a day, move it to 3.0.3. It is a docs-site change, so it can ship any time after the release.

### G. Performance investigation (#28, time-boxed to one day)

The numbers in #28 are from a Debug build. Before committing to a fix:

1. Measure the Release build on the same generated inputs (1k/10k `.ftm`, 500/10k tab-separated rows).
2. If Release is roughly linear and acceptable (10k records in under ~10 s), relabel #28 as Debug-only, lower its priority, and stop.
3. If Release is also superlinear, profile it. If the hot spot is a single, local cause (for example a per-record duplicate check that scans every record), fix it in 3.0.2 and add the timing test from the issue. Otherwise, split the issue and target 3.0.3.

## Deferred

| # | Why not in 3.0.2 |
|---|---|
| 21 TMX props and notes | This is a new round-trip feature: reader, data model and TMX writer. Better in 3.0.3 with its own design. |
| 38 Old Memory Manager Move Down | Only affects the legacy manager behind a preference. Low reach. |
| 39 MAIN glossary label | Needs Office to check which window really becomes Main. Pair it with the next add-in QA pass. |
| 44 Scintilla 5 + Lexilla | Large build and migration work. Its own track, before signing resumes. |
| 14 Python tools suite | Investigation. Its own track. |
| 43 (remainder) | Keep it open for the assertions not fixed above (atlwin 3238/1294, atluser 610, file_logger, empty CDATA). |

## Release steps

1. Merge workstreams A–F (and G, if it produces a fix) into `main`.
2. Bump the version to 3.0.2 in the same 8 files as the 3.0.1 bump (`5a13d86`): `Felix/Felix.rc`, `FelixENG.rc`, `FelixJPN.rc`, `Felix/stdafx.h`, the Word/Excel/PowerPoint `AddIn.rc`, and `setup/FelixSetup.iss`.
3. Write `setup/release-notes-3.0.2.md`, grouped as Data safety (#19, #25, #27), Search and Replace, Office add-ins, Import/Save, UI and Help, and Manual. Keep the "Known issues" list from 3.0.1 and add #21, #28 (if deferred) and #44.
4. Use the CI installer build (unsigned, as for 3.0.1) and install it on the clean VirtualBox VM.
5. Release QA with the felix-user-testing skill. Re-run the QA cases that found each fixed issue (SRC-001/002/004/005/007, MEM-002/003/004/017/019, GLS-006/007/008/010, plus the #51 Word/PowerPoint steps) and a short smoke pass of 3.0.1 behavior. Record results in `docs/release-3.0.2-verification.md`.
6. Tag `v3.0.2` and publish the GitHub Release. The update checker built into 3.0.1 will then offer 3.0.2 to existing users. Close the fixed issues with links to their PRs.

## Exit criteria

- Every in-scope issue is closed with a test or a recorded QA check, or explicitly moved to 3.0.3 with a reason.
- All unit tests pass in the Testing configuration in CI.
- No new Debug assertions in the re-run QA cases.
- Release QA on the clean VM finds no new P1/P2 issues.
