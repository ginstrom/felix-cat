# Felix 3.1.2 release plan

Status: **scope approved by the user on 2026-12-25.** **Published on 2026-12-26 (UTC)** (see [Progress](#progress) and the [verification record](release-3.1.2-verification.md)). Base: `origin/main` at 922279a (v3.1.1 plus documentation commits) for `files`, 6973e36 for the others. Upgrade and regression baseline: the published v3.1.1.

## Goal

3.1.2 is a patch release about files and records: exporting or failing to import a file no longer changes what is open in Felix, and edits aren't dropped. It also replaces the "Invalid class string" errors for tools that Felix doesn't ship. It has no new features.

The patch rule from the [3.0.3 plan](release-3.0.3-plan.md#what-counts-as-a-patch-change) applies.

## Scope

"Checked in code" means that the cause was read in the code at 922279a on 2026-12-25. Nothing was reproduced again in the app for this plan.

### A. Exports and failed imports

| # | Pri | Issue | Checked in code |
|---|---|---|---|
| 203 | P3 | Exporting to TMX renames the open memory | `MemoryWindowFrame::export_tmx` calls `set_location` before it writes. `export_trados` stopped doing this in 3.1.1 |
| 98 | P3 | Glossary Save As Multiterm renames the glossary; the next start fails to load it | `set_location` in `export_multiterm_6_sub` and `export_multiterm_55_sub` (`GlossaryWindowFrame.cpp`) |
| 140 | P3 | A failed TMX import leaves an empty memory open | `import_tmx` in `MemoryWindowFrame.cpp` and `ManagerWindow.cpp` adds the memory first and has no cleanup when loading throws |
| 180 | P3 | COM: a failed `Memories.Load` leaves an empty memory loaded | `CMemories::Load` (`Memories.cpp`) adds the memory before loading it |

The Trados imports in the same two files also add the memory before loading and leave it when `load` returns false. Fix them with #140.

### B. Tools that aren't installed

| # | Pri | Issue | Checked in code |
|---|---|---|---|
| 211 | P2 | Tools > Rule Manager fails with "Invalid class string" | `on_tools_rule_manager` (`MemoryWindowFrame.cpp`) creates `Felix.Preferences`, which the installer doesn't ship |
| 212 | P2 | Keyboard Shortcuts fails the same way in Word, Excel and PowerPoint | `OnShortcuts` in the three add-ins' `Properties.h` |

This is the message only, not the tools: check whether the component is registered (as `common/trans_history.h` does for translation history) and, if not, say in plain words that this version doesn't include the tool. A PC that has the component keeps using it. Restoring or replacing the tools stays in #14.

### C. Edit Mode records

| # | Pri | Issue | Checked in code |
|---|---|---|---|
| 131 | P3 | Editing only Creator or Modified By doesn't mark the memory as changed, so Felix may close it without asking | `record_contents` (`view_state.cpp`) leaves both fields out of the comparison |
| 135 | P3 | The glossary's new-entry page removes the record before it reads the page | `handle_leave_edit_mode_new_record_glossary` (`view_interface.cpp`) |
| 126 | P3 | "No context" can be saved as an extra field on a new glossary entry | Only part of the path was read: `context_tmp` is set in `view_state_new.cpp` and handled in one place in `view_interface.cpp` |

None of the three has been reproduced in Felix. If a failing test can't be written for one, it leaves the release.

### D. Search

| # | Pri | Issue | Checked in code |
|---|---|---|---|
| 209 | P3 | Quick Search calls a malformed regular expression a "C Runtime Error" | The regex constructor throws and the main window's `std::exception` handler reports it. A string ID for a bad regex, `IDS_SEARCH_BAD_REGEX`, already exists |
| 158 | P3 | "Saved search results" shows after Save Results is cancelled | `CSearchWindow::save_results` sets the message whatever `save_memory_as` did |

### E. Excel and PowerPoint

| # | Pri | Issue | Checked in code |
|---|---|---|---|
| 143 | P3 | Excel: Look up Next never moves to the next sheet | `checkNextSheet` (`FelixExcelIF.cpp`) compares two pointers that are never equal |
| 96 | P3 | PowerPoint: an out-of-range glossary number inserts entry 1 | `set_gloss_entry` (`PowerPointInterface.cpp`) doesn't check the number. Fix it in the add-in only; the COM behaviour (#89) stays |
| 216 | P3 | PowerPoint: Lookup and Get can do nothing, with no message | 17 `Active` checks return without logging. **Logging only**, so the next occurrence can be diagnosed; the issue stays open |

### F. Manual search

| # | Pri | Issue | Checked in code |
|---|---|---|---|
| 210 | P3 | English manual search misses capitalized words | `searchtools.js` stems the word before lowercasing it. The manual is published from `main`, so this can go out before the release |

**Total:** 15 issues. 13 were closed after the release; #96 (partly fixed) and #216 (logging only) stay open.

**If time runs short,** drop in this order: #126, #135, #158, #96. Keep A and B, which are the reason for the release.

## Work

Six branches from `origin/main`, one PR each. Every fix starts with a failing regression test, with Office and COM faked behind the existing interfaces.

| Branch | Issues | Main files | Size |
|---|---|---|---|
| `fix/3.1.2-files` | 203, 98, 140, 180 | `MemoryWindowFrame.cpp`, `GlossaryWindowFrame.cpp`, `ManagerWindow.cpp`, `Memories.cpp` | Medium |
| `fix/3.1.2-missing-tools` | 211, 212 | `MemoryWindowFrame.cpp`, a shared check in `common/`, three `Properties.h`, English and Japanese strings | Medium |
| `fix/3.1.2-edit-mode` | 131, 135, 126 | `view_state.cpp`, `view_state_new.cpp`, `view_interface.cpp` | Medium |
| `fix/3.1.2-search` | 209, 158 | `MemoryWindowFrame.cpp`, `match_tester.cpp`, `SearchWindow.cpp` | Small |
| `fix/3.1.2-office` | 143, 96, 216 | `FelixExcelIF.cpp`, `PowerPointInterface.cpp` | Small |
| `docs/manual-search-case` | 210 | `docs/manual/en/_static/searchtools.js` | Small |

`MemoryWindowFrame.cpp` is touched by three branches. Merge `files` first, then `missing-tools`, then `search`. The other three are independent.

Then, following `.claude/skills/create-felix-release/SKILL.md`:

1. Test the six branches together on a local integration branch that is never pushed.
2. Merge the PRs one at a time, each on the user's go.
3. Set version 3.1.2 in the eight version files; write `setup/release-notes-3.1.2.md` and What's New (English and Japanese). Update the manual pages that say 3.1.1 lacks Rule Manager.
4. Run the four test programs on the commit to be tagged.
5. Test the CI installer: upgrade from 3.1.1 on the Office PC, and install, run and uninstall on the clean VM.
6. Tag, check the draft, write the verification record, publish and follow up on issues, each on the user's go. The release is still unsigned, so winget stays on hold.

## Progress

| Branch | Pull request | Issues |
|---|---|---|
| `fix/3.1.2-files` | [219](https://github.com/ginstrom/felix-cat/pull/219) | #203, #98, #140, #180 |
| `fix/3.1.2-missing-tools` | [220](https://github.com/ginstrom/felix-cat/pull/220) | #211, #212 |
| `fix/3.1.2-edit-mode` | [221](https://github.com/ginstrom/felix-cat/pull/221) | #131, #135, #126 |
| `fix/3.1.2-search` | [222](https://github.com/ginstrom/felix-cat/pull/222) | #209, #158 |
| `fix/3.1.2-office` | [223](https://github.com/ginstrom/felix-cat/pull/223) | #143, #96, #216 (log line only) |
| `docs/manual-search-case` | [224](https://github.com/ginstrom/felix-cat/pull/224) | #210 |

All six were merged on 2026-12-26 after their CI checks passed. `main` at 3f85ef0 has the same content as the combined code tested below.

The version bump, `setup/release-notes-3.1.2.md` and What's New were written on the branch `release/3.1.2`, first tested at d46ecb8. On that commit: all 411 Felix suites (3,464 tests, 2 expected failures) and the three Office test programs passed, and CI run 51889478087 built `Felix_Setup_3.1.2.exe` (28,865,623 bytes, SHA-256 `5b7fac00268d8b54488610fafc0e097805285603b116f0056cfe27d31ed8b2ee`). With the "Modified By" fix below (044cec0), the branch was merged in [225](https://github.com/ginstrom/felix-cat/pull/225) and tagged `v3.1.2` on d37272d.

2026-12-26, all six branches applied to 6973e36 in the local worktree `integration-3.1.2`, clean build:

| Check | Result |
|---|---|
| Felix test suites | 411 suites, 3,464 tests, no failures or crashes; 2 expected failures (#139) |
| Test_WordAssist, Test_PPT, Test_Excel (`Debug, x64`) | 262, 185 and 94 tests, all passed |
| Source files of the three add-ins | Compile. Not linked or registered |
| `node tools/test-manual-search.cjs` | Passed. Not run by CI |
| Acceptance checks below | Done, see Installer checks |

Changes from the original scope, and limits:

- **#96:** the add-in can't read whether Felix numbers matches from 0 or 1, so it accepts 0 to the number of matches. One number just outside the real range can still insert the first match. No message is shown, only a log line.
- **#96:** `App.NumGlossMatches` now counts the list that the glossary window shows. It used to count the last lookup even while a search was showing, which could make PowerPoint refuse valid entries. Scripts can see the difference.
- **#131:** "Creator" and "Modified By" are saved only if the user changes them on the page. An emptied name keeps the old one.
- **#143:** Look up Next passes over chart sheets and hidden sheets, and Escape stops it.
- **#218** (glossaries imported from Multiterm and the load history) was found during this work and isn't in 3.1.2.
- **Not covered by automated tests:** the Keyboard Shortcuts buttons (A212), Look up Next's own code in the Excel add-in (A143), PowerPoint's use of the number check (A96), and Edit Mode in the real HTML view (A131, A126, A135). The acceptance checks cover these.

### Installer checks, 2026-12-26

CI installer from d46ecb8, upgraded from 3.1.1 on the maintainer's PC. Passed: A203, A98, A140, A180, A135/A126, A212, A143, A96, A216, A209, A158, and the A211 message in both languages.

**A131 failed for "Modified By".** Felix asks to save and writes the new name, but shows the current user again after reopening the file. Creator is kept. The full page also saves its `created`, `mem` and `refcount` rows as custom fields, and loading a custom field sets "Modified By". Fixed on `release/3.1.2` in 044cec0: loading an extra field keeps the name from the file, and the full page no longer saves those three rows. Three new tests failed before the fix; all 411 suites (3,467 tests, 2 expected failures) pass with it. **A131 passed with the 044cec0 installer:** a typed name is kept after reopening, and a file saved by the failing build opens with the right name.

The About box shows 3.1.2. Clean VM (Windows 11, no Office): install, start, look-up and uninstall passed, with the same files and registrations as 3.1.1. An existing replacement rule still works there (A211). Every acceptance check has passed; A210 was checked on the published manual. The final results are in [release-3.1.2-verification.md](release-3.1.2-verification.md). **Published 2026-12-26 23:34 UTC.**

## Acceptance checks (app)

| ID | Check |
|---|---|
| A203 | Save As TMX from a saved memory with an unsaved record: the title and location stay `.ftm`, the memory still counts as changed, and File > Save writes the `.ftm`. A memory opened from a `.tmx` can still be saved back to it |
| A98 | Save As Multiterm 5.5 and 6.0: the glossary keeps its name; after a restart with "Load previous glossaries" on, it loads with no error |
| A140 | Import a zero-byte and a damaged TMX from the memory window and from the manager: an error shows and the memory count doesn't change. A good TMX still imports |
| A180 | `App2.Memories.Load` on a locked file: the same error as in 3.1.1, `Count` unchanged, and the top memory is still the earlier one |
| A211 | Tools > Rule Manager in English and Japanese: a plain message, no COM error. Existing rules still apply |
| A212 | Keyboard Shortcuts in Word, Excel and PowerPoint, in both languages: the same plain message; Preferences and existing shortcuts still work |
| A131 | Full page, change only Creator, leave Edit Mode, close: Felix asks to save. With nothing changed, it doesn't ask. Repeat with a creator named `Smith & Co`, before and after saving and reopening |
| A135, A126 | New glossary entry, Edit Mode on and off, with and without a change: one record, no extra field after saving and reopening |
| A209 | Quick Search for `[` with regular expressions on: a message about the expression, the search fields are kept, and a corrected search works |
| A158 | Save Results, then Cancel: no "Saved" message. Save Results, then Save: the message shows |
| A143 | After Shift + Auto Translate Workbook has colored cells on both sheets, they get their old color back when translated. Two-sheet workbook: Look up Next goes from the last text cell of Sheet1 to the first of Sheet2, and stops at the end of the last sheet. Repeat with an empty sheet in between |
| A96 | Two glossary matches, entry 20: the slide doesn't change. Entries 1 and 2 still work, also while the glossary window shows a search |
| A216 | A command stopped by the `Active` check leaves a line in `ppt_assist.log` |
| A210 | `Installation` and `installation`, and `Ignore Width` and `ignore width`, give the same results |

Evidence stays in `qa-runs/3.1.2-release/` (not committed).

## Alongside the release

These don't change what users install:

- **#183** (QA scripts; CI passed, mergeable): merge before the app checks, which use those scripts. Fix #192, the outdated QA notes, at the same time.
- **#186** (README link; CI passed, mergeable): merge when convenient.
- **#187** (old site links): it conflicts with `main`, and all 107 of its files have also changed on `main` since it branched, where the links were replaced separately (ad24bd5). 15 files on `main` still mention the old site. Recommendation: close it and check those 15 files instead.

**Issues that look finished.** Check each one, then close it with a comment:

| # | Why |
|---|---|
| 165 | The import dialog now matches typed languages in any case, or shows a message (`LanguageHolder.cpp`, shipped in 3.1.1). The 3.1.1 notes still list it as a known issue. Needs one Multiterm 5.5 import to confirm |
| 193 | The 3.1.1 verification record covers its checklist; the two gaps were accepted |
| 213, 214 | bb268fa edited the pages they name. Compare the new text with each issue |
| 176 | Probably intended: setting a translation adds short sources to the glossary (see #213). Confirm with the auto-add length set to 0 |

## Not in 3.1.2

| Issues | Why |
|---|---|
| 14 | Restoring or replacing Rule Manager and the shortcut editor is a feature. Best candidate to lead 3.2 |
| 145 | HTTPS for Memory Serves is a feature |
| 83, 107, 89 | Locked memories and the COM API need decisions on who may unlock a memory and which errors scripts get |
| 208 | The manual now says that Ignore width applies only to plain searches. Supporting it in regular expressions changes search results |
| 204 | Needs a real Trados file to compare with |
| 124, 150 | Record IDs after undo need one design for both |
| 128, 130, 132, 134 | Edit Mode cases found by code review and not reproduced; 128 also needs a decision on what should happen |
| 66, 71, 90, 92, 172 | Installer and single-instance work; better as one release with its own VM testing |
| 164, 167, 177, 178 | Japanese interface and dialog layout; better done together |
| 44, 57, 117, 191 | Library upgrades and test refactoring |

The remaining open issues weren't assessed in detail and stay in the backlog.

## Decisions

1. **Scope:** approved on 2026-12-25, the 15 issues above.
2. **#211 and #212:** built as recommended: the commands stay and show a plain message. The user confirmed this choice on 2026-12-27.
3. **#187 (open):** close it (recommended), or rebase it.
