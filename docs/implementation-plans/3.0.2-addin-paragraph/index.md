# Implementation plan: Office add-ins, trailing paragraph mark (#51)

Source design: [../../release-3.0.2-plan.md](../../release-3.0.2-plan.md), section "C. Office add-ins: trailing paragraph mark (#51)" (approved 2026-11-29), plus GitHub issue #51. Feature record: [../../features/3.0.2-addin-paragraph.md](../../features/3.0.2-addin-paragraph.md). Branch: `fix/3.0.2-addin-paragraph` (base `main` 8b33385). Log: [log.md](log.md).

Purpose: in Word (confirmed) and PowerPoint (same code pattern, not reproduced), Look up Current Selection and Get Translation treat a selected trailing paragraph mark (¶) or end-of-cell mark as part of the segment. The lookup scores 96% instead of 100%, and Get overwrites the ¶, merging the paragraph with the next one. Find Concordance already trims these marks (PR #6, `common/word_boundary_marks.h`); this plan applies the same trimming to the lookup, set and correct paths, and keeps the marks out of the range a translation is written over. Felix.exe and Excel Assist do not change.

## Shared constraints (every step)
- **Tests are Boost.Test, test first:** write the failing test, see it fail, then implement. The add-in test programs build in `Debug|x64` (only 64-bit Office is installed); the 3.0.1 plan calls this the Testing build of the add-ins. Last recorded totals (end of 3.0.1): Test_WordAssist 175, Test_PPT 111. Step 01 measures the baseline on this branch and records it in [log.md](log.md).
- **Build with MSBuild called from PowerShell** (Git Bash mangles `/p:`), from the repository root:
  ```powershell
  $ms = "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe"
  & $ms <project> /p:Configuration=Debug /p:Platform=x64 /m /v:minimal /nologo
  ```
  Projects: `Test_WordAssist\Test_WordAssist\Test_WordAssist.vcxproj`, `Test_PPT\Test_PPT.vcxproj`, `WordAssist\WordAssist\WordAssist.vcxproj`, `PowerPointAssist\PowerPointAssist\PowerPointAssist.vcxproj`. After editing a shared header in `common/`, build the test projects with `/t:Rebuild` (incremental builds left stale objects in 3.0.1).
- **Test executables** (the post-build step runs them with `--result_code=no`, so a failing test does not fail the build; read the output or run by hand): `Test_WordAssist\Test_WordAssist\x64\Debug\Test_WordAssist.exe --report_level=short`, `Test_PPT\x64\Debug\Test_PPT.exe --report_level=short`. `tools/run-test-suites.ps1` runs Felix.exe's suites only; Felix does not change here, so it is not needed.
- **Encoding:** `common/word_boundary_marks.h` and the two test files are UTF-8 with BOM; keep it. `WordAssist/WordAssist/WordController.cpp` and `PowerPointAssist/PowerPointAssist/PowerPointInterface.cpp`/`.h` have no BOM; keep their encoding unchanged (no BOM added, no re-encoding). Never edit `WordAssist/WordAssist/WordParser.cpp` (UTF-16).
- **No Office in CI or in engineer steps.** COM code paths (Word `Selection`, PowerPoint `TextRange`) have no fakes; steps 02 and 03 verify them by building and by unit tests of the pure helpers. Live checks are step 04, run by QA with Office. Engineer steps record "deferred to QA" for them.
- Wrap builds and test runs with `runlog` when it works (`python --version` succeeds); otherwise run the commands directly and record each command and its exit code in the task file's execution record.
- Do not push, open PRs or comment on GitHub issues. Release notes are written later for the whole release (release plan, release step 3); not in this plan.
- Commit per step. End each commit message with the co-author line the executing role's brief names.

## Contracts (fixed here; task files copy them unchanged)

| # | Contract | Produced by | Consumed by |
|---|---|---|---|
| C1 | `common/word_boundary_marks.h` gains `inline bool is_only_word_boundary_marks( const std::wstring &text )`: true if `text` is non-empty and every character satisfies the existing `is_word_boundary_mark`; false for the empty string and for any text with another character (including space, tab, NBSP, `<`, `>`). Does not throw. Word reports the end-of-cell mark as one character whose text is `L"\r\x07"`; that returns true. | 01 | 02, 03 |
| C2 | **Query rule.** Text sent to Felix from a user selection for Lookup, Look up Translation, Set and Correct is trimmed with the existing `trim_concordance_query` (HTML-aware; on PowerPoint's escaped plain text it gives the same result as `trim_plain_concordance_query`). Word uses the existing `WordController::get_concordance_query( bool as_plaintext )` (= `trim_concordance_query` of `get_selection_text`). Lookup and Look up Translation pass the trimmed text on as today, even when empty (PowerPoint already skips empty queries). Set and Correct send nothing when the trimmed text is empty, so a mark-only selection never clears or replaces a translation. | 02 (Word), 03 (PowerPoint) | 04 |
| C3 | **Write rule.** Before a translation or glossary entry is written over a selection: while the target range is non-empty and its last character's text satisfies `is_only_word_boundary_marks`, move its end back one character; then, while it is non-empty and its first character's text satisfies it, move its start forward one character. Then write over the shrunken range. A mark-only selection becomes an empty range at its start, so the text is inserted before the mark. Word: in `WordController::write_translation`, on the selection, before `word_writer` is constructed (covers Get, Restore and glossary entries). PowerPoint: new private `PowerPoint::TextRangePtr CPowerPointInterface::excludeBoundaryMarks( PowerPoint::TextRangePtr range )`, used by `OnGetAction` (both the plain-text and the formatted path) and `set_gloss_entry`. | 02 (Word), 03 (PowerPoint) | 04 |

Existing code the contracts rely on (inspected at 8b33385): `is_word_boundary_mark`, `trim_word_boundary_marks`, `trim_concordance_query`, `trim_plain_concordance_query` in `common/word_boundary_marks.h`; their tests in `WordAssist/WordAssist/word_boundary_marks_test.cpp` (compiled by Test_WordAssist) and `Test_PPT/concordance_query_test.cpp`. Word: `OnLookupAction` (query at lines 727/733/740), `OnLookupTransAction` (1367/1371), `OnSetAction` (604), `OnCorrectAction` (1515), `get_concordance_query` (1664), `write_translation` (2173) in `WordAssist/WordAssist/WordController.cpp`. PowerPoint: `OnGetAction` (71), `writePlainText` (112), `OnLookupAction` (223), `OnLookupTransAction` (588), `setTransText` (1692), `setCorrectionText` (1709), `set_gloss_entry` (808) in `PowerPointAssist/PowerPointAssist/PowerPointInterface.cpp`; `CTextRangeParser::getSelectedText` returns HTML (formatted) or escaped plain text.

## Tasks

| ID | Task file | Outcome | Depends on | Size | Status |
|---|---|---|---|---|---|
| 01 | [01-boundary-mark-helper.md](01-boundary-mark-helper.md) | C1 helper and the #51 query-trim cases (trailing ¶, trailing cell mark, no mark, mark-only) in both test programs; baseline recorded | none | S, easy | done (3de99f0) |
| 02 | [02-word-lookup-and-write.md](02-word-lookup-and-write.md) | Word: C2 on Lookup / Look up Translation / Set / Correct, C3 in `write_translation` | 01 | S, moderate (COM, no unit coverage of the call sites) | done (7912f85; live checks deferred to 04) |
| 03 | [03-powerpoint-lookup-and-write.md](03-powerpoint-lookup-and-write.md) | PowerPoint: C2 on Lookup / Look up Translation / Set / Correct, C3 in Get and glossary entries | 01 | S, moderate (COM, no unit coverage of the call sites) | done (66fe115; review fix in the following "Step 03 review" commit) |
| 04 | [04-office-qa.md](04-office-qa.md) | **Manual QA, needs Word and PowerPoint (not an engineer step, not CI).** Issue #51 repro and edge cases in both apps | 02, 03 | S | pending |

## Execution order
01, then 02 and 03, then 04. Steps 02 and 03 touch disjoint files (Word vs PowerPoint sources) and may run in parallel; neither edits `common/word_boundary_marks.h` or the test projects' file lists. Integration checkpoint after 03: both test programs green, WordAssist and PowerPointAssist build `Debug|x64`. Step 04 needs the Debug add-ins registered with Office (`tools\register-felix.ps1`, see BUILDING.md section 6) and a running Felix.

## Requirement mapping
| Requirement (release plan C / issue #51) | Step |
|---|---|
| R1 Word lookup query trims trailing ¶ / cell mark (Score 100%) | 01 (helper tests), 02, 04 |
| R2 Word Get keeps the ¶ (no paragraph merge) | 01 (C1), 02, 04 |
| R3 Other Word `get_selection_text` callers (lines 1366, 1370, 1514; also Set at 604) fixed where it fits | 02, 04 |
| R4 PowerPoint `OnLookupAction` and `OnGetAction` same fix | 01, 03, 04 |
| R5 Tests: trailing ¶, trailing cell mark, no mark, mark-only selection | 01 |
| R6 Live verification in Word and PowerPoint (needs Office) | 04 |

## Overall completion criteria
Steps 01-03 done with Test_WordAssist and Test_PPT passing in `Debug|x64` (baseline plus the new cases), WordAssist and PowerPointAssist building `Debug|x64`; step 04 run by QA with results recorded in [log.md](log.md); each step on its own commit; nothing pushed.

## Blockers and open questions
None blocking. Planning decisions (recorded in the feature record):
- PowerPoint uses `trim_concordance_query`, not `trim_plain_concordance_query` as the release plan wrote, because `getSelectedText(false)` and the formatter return HTML, where the mark can sit inside a closing tag (`spam\r</b>`). On escaped plain text the two give the same result.
- Set and Correct are included (the ¶ would otherwise be stored in the memory); the write rule also trims a leading mark, for symmetry with the query trim.
- Out of scope: the translation-history paths (`m_trans_history->method(...)` in Word when `get_use_trans_hist()` is on), Register Glossary Entry, Auto Translate, Mem2Trans / Trans2Mem, Find Concordance (already fixed), the unused `CWordControllerHtml`.

## Instructions for implementers
Update the step's row in the Tasks table (status and commit hashes) here. Record evidence, deviations and blockers in the task file's Execution record. Put anything that accumulates across steps (baselines, test totals, QA results) in [log.md](log.md).
