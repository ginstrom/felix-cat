# Implementation plan: 3.0.2 documentation (#42, #20, #18)

Source design: [../../release-3.0.2-plan.md](../../release-3.0.2-plan.md), section "F. Documentation" and decision 2 (main 8b33385). Feature record: [../../features/3.0.2-manual.md](../../features/3.0.2-manual.md). Branch `docs/3.0.2-manual`. Log: [log.md](log.md).

Purpose: correct the nine manual statements in issue #42 (English and Japanese), apply the #20 wording (untagged Replace changes "source, translation and context"), and, as a stretch, make Japanese manual search work (#18). Text and static-site files only.

## Where things live
- Published manual (GitHub Pages, served from `docs/`): `docs/manual/en/` and `docs/manual/jp/`. Sphinx-generated HTML; the Sphinx sources are not in the repository, so the HTML is edited directly. Some pages exist twice: a legacy flat page (`3_2_11.html`) and a newer page (`memwindow/preferences.html`). The issue asks for both.
- In-app help (Felix's Search and Replace panes): `Felix/html/en/start_search.html`, `start_replace.html` and the `Felix/html/jp/` counterparts. UTF-8 with BOM.
- English search index: `docs/manual/en/searchindex.js`, regenerated with `node docs/manual/en/_static/build-search-index.cjs` (last done in 22dbe28, branch docs/refresh-search-index). Regenerate it after the English edits.
- The Japanese manual is the old v1.7.1 manual (titles read "Felix v. 1.7.1 マニュアル", about 45 pages) with a different layout: it has no `search-command-help`/`replace-command-help` pages and no `save-memory` or `glosswindow/open|save` pages. Japanese edits go on the counterpart that exists (see step 02's table). `docs/manual/jp/_static` has no `searchtools.js` and there is no `jp/searchindex.js` (that is #18).

## Shared constraints (every step)
- Edit byte-safely and keep each file's encoding and line endings. `docs/manual/**` is UTF-8 without BOM; `Felix/html/**` is UTF-8 with BOM. Working-tree files are CRLF (git autocrlf), blobs are LF. Do not save with a tool that rewrites line endings or drops the BOM. After editing, `git diff --stat` must show only the intended lines (a whole-file diff means line endings changed: undo and redo).
- Japanese text must be correct, natural Japanese in the register of the surrounding page. Read the surrounding paragraph and reuse its terminology (the manual says 翻訳メモリ, グロサリ, 訳文) before writing.
- Make minimal edits: change only the incorrect statement. Do not reflow or regenerate pages.
- Verify each claimed app behaviour from the code or the running app, not only from the issue (#42 is a QA report). Issues are read-only: `gh issue view <n> --repo ginstrom/felix-cat --comments`; do not comment on or close them.
- Do not push or open PRs. Commit per step; end each commit message with `Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>`.
- No automated tests exist for the manual. Verification is by grep, diff review and (for #18) browser checks. No build is needed except `node` for the search indexes.

## Tasks

| ID | Task file | Outcome | Depends on | Size | Status |
|---|---|---|---|---|---|
| 01 | [01-english-text-edits.md](01-english-text-edits.md) | #42 items 1-3, 5-9 and the #20 wording on the English manual and English in-app help; English search index regenerated | none | S-M, easy | done (commit: see git log, subject "3.0.2 manual: English text edits") |
| 02 | [02-japanese-text-edits.md](02-japanese-text-edits.md) | The same corrections on the Japanese counterparts, plus item 4 (Japanese manual title) | 01 (shared wording); Q1 for item 4 | M, moderate (Japanese, encoding care) | pending (item 4 depends on Q1) |
| 03 | [03-japanese-search.md](03-japanese-search.md) | #18 stretch: `jp/searchindex.js` and a Japanese-aware `jp/_static/searchtools.js`, browser-checked. Time box: one day | 02 (the index must reflect the final Japanese HTML) | L, hard (time-boxed) | pending (stretch) |

## Execution order
01, 02, 03 sequentially. 01 and 02 edit disjoint files, but 02 reuses the wording chosen in 01 for items 5-9, so run 01 first. 03 comes last because it indexes the final Japanese HTML. Steps 01 and 02 are the committed deliverable; if 03 hits its deferral criterion, mark it `deferred to 3.0.3` and ship 01-02 alone.

## Requirement mapping
The nine items of #42 are numbered as in the issue table: 1 asterisk in review-mode, 2 Help menu, 3 Save formats, 4 Japanese help title, 5 Ignore Hiragana & Katakana, 6 Multiterm versions, 7 Quick Search path, 8 untagged search includes context, 9 created-after/before day.

| Requirement | Step |
|---|---|
| #42 items 1, 2, 3, 5, 6, 7, 8, 9 on English pages | 01 |
| #42 item 4 (Japanese Help manual title) | 02 (depends on Q1) |
| #42 Japanese counterparts of items 1, 2, 3, 5, 6, 7, 8, 9 | 02 |
| #20 wording (untagged Replace = source, translation and context): manual 4.5, Replace Command Help, Search Help | 01 (English), 02 (Japanese, where they say it) |
| English search index matches edited HTML | 01 |
| #18 Japanese search (stretch) | 03 |

## Overall completion criteria
- 01 and 02 done: every item of #42 and the #20 wording corrected, or recorded as "no counterpart exists" with the reason; `git diff` shows only intended lines; encodings and line endings unchanged; English index regenerated.
- 03 either done (all four browser checks from #18 pass) or explicitly deferred to 3.0.3 with the reason in `log.md` and in the table above.
- Nothing pushed.

## Blockers and open questions
- **Q1 (item 4, step 02).** The Japanese manual says "Felix v. 1.7.1" on every page because its content is the 1.7.1 manual. Options: (a) drop the version from every title and top link ("Felix マニュアル"), recommended: true, minimal, and does not claim the old content is current; (b) change it to "v. 3.0": misleading, since the Japanese content is not refreshed; (c) a full Japanese refresh: out of scope for 3.0.2. Step 02 proceeds with (a) unless the orchestrator decides otherwise. The other items do not depend on it.
- Not blocking: the exact `created-after`/`created-before` day semantics (item 9) are verified from the search code in step 01.

## Instructions for implementers
Update the step's row in the Tasks table (status and commit hashes) here. Record evidence, deviations and blockers in the task file's Execution record. Put anything shared (environment notes, the #18 time-box record) in [log.md](log.md).
