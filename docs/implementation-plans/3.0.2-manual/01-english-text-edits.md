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
(to be filled in by the implementer)
