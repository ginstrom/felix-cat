# 03 - Japanese manual search (#18, stretch)

Index: [index.md](index.md). Source design: [release plan, section F (#18)](../../release-3.0.2-plan.md). Depends on: 02 (index the final Japanese HTML). Size: L, hard. **Time box: one working day.**

## Objective
Make search on `docs/manual/jp/search.html` return results for Japanese queries: generate `docs/manual/jp/searchindex.js` and add `docs/manual/jp/_static/searchtools.js` with a Japanese-aware splitter. If it cannot be finished in a day, defer to 3.0.3 (it is a docs-site change and can ship any time after the release).

## Requirements (local copy)
Issue #18 (`gh issue view 18 --repo ginstrom/felix-cat --comments`). At 8b33385: `docs/manual/jp/search.html` loads `_static/searchtools.js` (line 29) and calls `Search.loadIndex("searchindex.js")` (line 34); both files are missing (HTTP 404), so queries return an empty result container. Required behaviour, checked in a browser with `docs/` served over HTTP at `/manual/jp/search.html`:
1. `用語集` finds the glossary management page (`memwindow/manage.html`, "TM・用語集を管理する").
2. `メモリ` finds the memory-opening page (`memwindow/open-memory.html`, "翻訳メモリの開き方").
3. An unmatched query shows a clear no-results message (in Japanese: use the string from `jp/_static/translations.js` if present).
4. A result link opens the cited page.

## Dependencies and prerequisites
Existing precedent (inspected): the English manual has `docs/manual/en/_static/searchtools.js` (custom, includes an English stemmer), `docs/manual/en/_static/build-search-index.cjs` (Node: follows links from `index.html`, reads each page's `<div class="body">`, strips tags, tokenises, stems, writes `Search.setIndex({filenames, titles, terms, objects: {}, objnames: {}})` to `searchindex.js`) and a generated `searchindex.js`, last refreshed in 22dbe28. Node v24 is installed; Python and Sphinx are not and the Sphinx sources are not in the repository. `docs/manual/jp/_static` has `jquery.js`, `underscore.js`, `doctools.js`, `translations.js`, no `searchtools.js`. `jp/search.html` is CRLF UTF-8 without BOM, and its markup needs no change if the new script exposes the same `Search` API (`Search.loadIndex`, `Search.setIndex`, `Search.init` behaviour as the English page).

## Scope and implementation guidance
1. Start the clock: record the start time in [log.md](log.md) ("#18 time-box record").
2. Chosen approach (recommended, simplest that works without Sphinx): reuse the English pair. Copy `build-search-index.cjs` to `docs/manual/jp/_static/` (adapted) and write `jp/_static/searchtools.js`, based on the English one, with the English stemmer replaced by a Japanese tokenizer: split into runs of CJK characters (hiragana, katakana, kanji) and Latin words; index every CJK run as overlapping bigrams (a single-character run as a unigram) plus lower-cased Latin words; at query time apply the same tokenization and require all of the query's terms (AND), ranking title hits first. Normalise full-width Latin/digits (NFKC) in both. A prolonged sound mark (ー) stays part of katakana runs. The alternative is Sphinx's `ja` search language, but it needs Sphinx and the sources: do not pursue it.
3. The index builder follows links from `index.html`; the Japanese index page's links should reach all pages. Check that the number of indexed pages equals the number of linked content pages (exclude `genindex.html`, `search.html`).
4. Keep the generated `jp/searchindex.js` header comment style of the English file. Files are UTF-8 without BOM; the `.js` and generated file line endings follow the English counterparts (check with `file`). The builder must write UTF-8 (Node default).
5. Run the four browser checks above with a local static server (for example `node -e` with `http` serving `docs/`, or the browser tools) and record the results with the observed result counts and titles in the execution record. Also check there is no console error, and that an English query like `Felix` still works.
6. Out of scope: search ranking polish, a Japanese stemmer, changing the English search, other Japanese pages.

## Deferral criterion
Stop and defer to 3.0.3 if, at the end of one working day, checks 1 and 2 do not pass, or the approach needs Sphinx. Then: do not commit partial search code (or commit it on a separate unreferenced branch only if the orchestrator asks), record what was learned in `log.md`, mark this step `deferred to 3.0.3` in the index, and report. Steps 01-02 are unaffected.

## Verification
- Browser checks 1-4 above pass over HTTP; screenshots or page-text excerpts recorded.
- `node docs/manual/jp/_static/build-search-index.cjs` exits 0 and prints the page count; running it twice gives an identical `searchindex.js` (git diff empty).
- HTTP 200 for `/manual/jp/_static/searchtools.js` and `/manual/jp/searchindex.js`.
- English search (`/manual/en/search.html?q=glossary`) unaffected.
- Final `git status` shows only the new/changed files under `docs/manual/jp`.

## Completion criteria
- [ ] Time box respected (start and end recorded in log.md), or deferred with the reason.
- [ ] `jp/searchindex.js`, `jp/_static/searchtools.js` and the builder committed; four browser checks pass.
- [ ] Index regenerated after any later Japanese HTML change (note this in the commit message so the next doc edit refreshes it).
- [ ] One commit; index.md status and hash updated.

## Execution record
(to be filled in by the implementer)
