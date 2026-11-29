# 01 - English manual and in-app help text edits (#42, #20)

Index: [index.md](index.md). Source design: [release plan, section F and decision 2](../../release-3.0.2-plan.md). Depends on: none. Size: S-M, easy.

## Objective
Correct the eight English-side statements of issue #42 (items 1-3 and 5-9; item 4 is Japanese-only) and apply the #20 wording, in both the published manual (`docs/manual/en`) and the in-app help (`Felix/html/en`). Regenerate the English search index.

## Requirements (local copy)
Issue #42, "Documentation: manual text that does not match the current app" (read it: `gh issue view 42 --repo ginstrom/felix-cat --comments`). Each item with the files found in the repository at 8b33385. Line numbers are approximate; search for the quoted text.

| # | Current text | Correct to | Files |
|---|---|---|---|
| 1 | Review-mode page says "When you're in translation mode, an asterisk (*) appears next to the menu" (line ~77) | The menu reads `Felix [*]` in Review Mode and plain `Felix` in Translation Mode. Reword so it says the asterisk in square brackets appears in Review Mode. Keep the sentence about inverted toolbar colours as it is, only if it is still true: check the neighbouring text. | `docs/manual/en/excel/review-mode.html`; check `docs/manual/en/word/review-mode.html` and `ppt/review-mode.html` for the same sentence |
| 2 | Help menu table lists `About Felix...`, `View Help F1`, `FAQ...`, `Register...` | Menu has `Online Help... F1`, `FAQ...`, `Check Updates...`, `About Felix...`; no View Help, no Register. Replace the rows (description for Online Help: opens the online manual in the browser; Check Updates: checks for a newer Felix version, see the existing update-check text from PR #47 and reuse its words). Verify the labels in `Felix/FelixENG.rc` (menu resource) | `docs/manual/en/menus.html` (section 5.1.6, table near line 276), `docs/manual/en/memwindow/change-language.html` (mentions Register or View Help: check and fix any menu names) |
| 3 | Save formats listed: Felix .ftm (default), TMX, Trados Text | The Save dialog also offers XML and Tab-separated text. Add both. Verify the filter list in the Save dialog code (search `Felix/` for the file filter string, e.g. "Tab-separated" or "tab-delimited" in the `.rc` files) and copy the exact labels | `docs/manual/en/memwindow/save-memory.html` (section 4.2.8). The legacy pages `3_2_6.html`, `3_2_7.html` and `memwindow/open-memory.html` list formats too: update them only where they claim to list Save formats |
| 5 | `Ignore Hiragana & Katakana`: "Ignore case when calculating the scores for translation matches/glossary matches" (a copy of the case option) | Say that hiragana and katakana are treated as equal when calculating the scores. Two occurrences per file (memory and glossary) | `docs/manual/en/memwindow/preferences.html` (section 4.2.12.4, lines ~137 and ~169), `docs/manual/en/3_2_11.html` (legacy) |
| 6 | Multiterm "version 5.0 or 6.0" | The dialogs say `Multiterm 5.5` and `Multiterm 6.0`. Verify in the Open/Save glossary dialogs in `Felix/` and copy the exact labels | `docs/manual/en/glosswindow/open.html` (check: grep found no match, so the text may differ), `docs/manual/en/glosswindow/save.html` (line ~77), `docs/manual/en/3_3_6.html` (legacy, line ~52) |
| 7 | "Edit > Search > Quick Search" | The menu is Edit > Find > Quick Search, which opens `Find Text`; Edit > Find > Search Memory opens the Search window in Edit Mode. Fix the path, and keep the sentence that follows consistent | `docs/manual/en/edit-mode/search.html` (section 4.4.3.1, line ~76). Legacy `3_4.html` has no matching text in the repository now: confirm and note "no change" |
| 8 | Untagged term matches "a source or translation" | An untagged search also matches the context field. Write "source, translation or context" | `docs/manual/en/search-command-help.html` (line ~43), `docs/manual/en/getting-around.html` (line ~172, the Search pane paragraph), `Felix/html/en/start_search.html` (line ~67, Search Help) |
| 9 | Search Command Help does not say whether `created-after` and `created-before` include the given day | Both compare against midnight at the start of that date, so a record created at 10:00 on 2009-10-01 counts as after 2009-10-01, and `created-before:2009-10-01` excludes that whole day. Verify in the search code (grep `created-before`/`created_before` under `Felix/` and `common/`; confirm the comparison and that a time can be appended, see the Japanese in-app text) before writing | `docs/manual/en/search-command-help.html` (table near line 65), `Felix/html/en/start_search.html` (table near line 89) |
| #20 | Replace help and manual 4.5 say untagged Replace changes source and translation only (the app also changes context; decision 2: update the docs, not the code) | "source, translation and context" | `docs/manual/en/getting-around.html` section 4.5 (line ~171, "By default, replacements are made for matching source and translation fields"), `docs/manual/en/replace-command-help.html` (line ~43 "anywhere in a source or translation" and the example at ~90 "Replace 'aaa' in source and translation segments with 'bbb'"), `Felix/html/en/start_replace.html` (lines ~96 and any example text) |

Behaviour to verify before writing each statement (the issue is a QA report, the code decides): untagged Replace scope is `none_specified` in `replacer.cpp` (source, trans and context, on purpose). Untagged Search matching context is #42 item 8.

## Dependencies and prerequisites
None. Node v24 is installed. Python and Sphinx are not: the HTML is edited directly.

## Scope and implementation guidance
- Edit only the statements above. Keep the surrounding markup. Do not regenerate pages.
- Both `docs/manual/en/**` (UTF-8, no BOM) and `Felix/html/en/**` (UTF-8 with BOM) are CRLF in the working tree. Use an editor or script that preserves bytes: for example PowerShell `[IO.File]::ReadAllText` with `UTF8Encoding($false)` for the manual (and `UTF8Encoding($true)` for `Felix/html`), `.Replace()` on the exact text, `WriteAllText`; or the Edit tool, which keeps CRLF. After each file, `git diff --stat` shows only a handful of changed lines.
- Pages use curly quotes in places (`you’re`, `&#8220;`): match the exact bytes when replacing.
- Out of scope: the Replace `tag:*` and other help contradictions tracked in their own issues; items already fixed (Merge Memories dialog, scripting appendix link, template engine term, legacy download link); Japanese files (step 02).
- After the HTML edits, regenerate the English index: `node docs/manual/en/_static/build-search-index.cjs` from the repository root. It rewrites only `docs/manual/en/searchindex.js`. Check the diff is a single changed line and plausible (new words such as "Online", "context" counts only).

## Verification
- Per item: `git grep -n` the old text over `docs/manual/en Felix/html/en` returns nothing (excluding `searchindex.js`), and the new text appears on every file in the table. Examples: `git grep -n "View Help\|Register\.\.\." docs/manual/en -- ':!*searchindex.js'`; `git grep -n "version 5.0 or 6.0" docs/manual/en`; `git grep -n "Search . Quick Search" docs/manual/en`.
- `git diff --stat` lists only the intended files with small line counts; `git diff` of one file shows CRLF intact (no `^M` churn, no whole-file diff) and the BOM still present on `Felix/html/en/*.html` (`file` reports "UTF-8 (with BOM)").
- Open edited pages in a browser from the local `docs/` folder (or `python`-free `node -e` static server) only if a markup change is non-trivial; plain text swaps need no browser check.
- `node docs/manual/en/_static/build-search-index.cjs` exits 0 and prints `Indexed N English manual pages.`
- If an item's text is already correct, or its page does not exist, do not invent an edit: record "no change" and why in the execution record.

## Completion criteria
- [ ] Items 1, 2, 3, 5, 6, 7, 8, 9 and the #20 wording corrected in every listed file, each verified against the code or app labels (evidence in the record).
- [ ] No item left silently untouched: each is "edited" or "no change, reason".
- [ ] Encodings, BOMs and line endings unchanged; `git diff --stat` reviewed.
- [ ] `docs/manual/en/searchindex.js` regenerated.
- [ ] One commit; index.md status and hash updated.

## Execution record
Python and runlog unavailable; commands run directly. Edits made with the Edit tool (CRLF kept; BOM kept on Felix/html/en, confirmed with `file`). Item numbers as in the table.

Verified against code, then edited:
- 1: ExcelAssist/Connect.cpp:767 appends " [*]" when not in translation mode (Word: "Feli&x [*]"). Fixed excel/review-mode.html and legacy 6_3.html (said "translation mode"; now review mode, square brackets). word/ppt review-mode and 5_3.html were already correct (no change).
- 2: FelixENG.rc Help menu is Online Help... F1, FAQ..., Check Updates..., About Felix... (no Register, no View Help). ID_HELP opens the local help file, else the PDF, else the online manual (system_paths.cpp), so the row says "Opens the Felix manual in a separate browser window". menus.html 5.1.6 rows replaced and reordered to menu order; memwindow/change-language.html now "Help > Online Help". Also fixed the legacy 4.1.6 Help table in 4.html (same wrong rows; not in the task table).
- 3: common/ui.h get_mem_save_filter: Felix memory files, XML, TMX, Trados text, Excel, Tab-separated text. save-memory.html list gained XML and Tab-separated text (Excel was already listed). Legacy 3_2_7.html sentence updated the same way and its stale "Felix xml format (the default)" corrected to .ftm. open-memory.html and 3_2_6.html do not list Save formats (no change).
- 5: preferences.html (2 places) and 3_2_11.html (2 places): now "Treat hiragana and katakana as equal when calculating the scores for ... matches". Code: m_ignore_hira_kata feeds the match comparator (MemoryWindowFrame.cpp:3381).
- 6: common/ui.h get_gloss_save_filter labels are "Multiterm 5.5" and "Multiterm 6.0". glosswindow/save.html and 3_3_6.html fixed. glosswindow/open.html says only "MultiTerm text format" (no version): no change. Beyond the table: glosswindow/save.html list also lacked XML and Tab-separated text (both are in the glossary save filter), so I added them (3_3_6.html legacy only got the version fix).
- 7: Edit > Find > Quick Search is ID_FIND_QUICKSEARCH, Ctrl+Q (accelerator table); it opens Find Text (IDD_EDIT_FIND_DIALOG) in Edit Mode. Ctrl+F is ID_EDIT_FIND (Search Memory, opens the Search window in any mode; on_user_edit_search only syncs params). edit-mode/search.html: path fixed, shortcut changed from Ctrl+F to Ctrl+Q, and the note rewritten to say Ctrl+F opens the Search window (the old "context-sensitive" note was stale). Legacy 3_4.html has no Quick Search text: no change.
- 8: matcher_generic::is_match checks source, trans and context. search-command-help.html, getting-around.html (4.5 Search paragraph), start_search.html now say "source, translation or context". (getting-around 4.5.1 text at ~248/258 already said source, translation and context.)
- 9: matcher.cpp get_date_compare: before = std::less; after = date_after (false if dates_match, else rec > query); an omitted time parses as 00:00:00 (misc_wrappers::date zero-initialised). So created-before:D excludes all of day D, and created-after:D includes records created after midnight on D (only a record at exactly 00:00:00 is excluded by dates_match). Added to both table rows in search-command-help.html and start_search.html: "A date without a time means the start of that day (00:00:00), so records created on that day are not included" (before) / "...created later on that day are included" (after).
- #20: replacer.cpp none_specified changes source, trans and context. getting-around.html 4.5 ("source, translation and context fields"; example "in source, translation and context segments"), replace-command-help.html (From-field sentence and example), start_replace.html (sentence ~96 and example ~145). Note: start_replace.html line 96 is a copy of the Search sentence (about searching); I reworded it to the same "source, translation and context" form as the Replace Command Help.

Index: node docs/manual/en/_static/build-search-index.cjs exit 0, "Indexed 67 English manual pages.", searchindex.js diff is one line.

Checks: git grep for "View Help", "Register...", "version 5.0 or 6.0", "Search > Quick Search", "in translation mode, an asterisk" over docs/manual/en and Felix/html/en returns nothing; remaining "source and translation" hits are unrelated text. git diff --stat: 18 files, 50 insertions, 46 deletions, no whole-file diffs. Felix/html/en files still UTF-8 with BOM, CRLF.

Deviations: extra edits beyond the table (4.html Help table, glosswindow/save.html extra formats, 3_2_7 default format). Semantics of created-after are slightly narrower than the plan text suggests (exact-midnight records are excluded); the manual wording does not claim otherwise.
