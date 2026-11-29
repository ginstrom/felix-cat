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
- [x] Time box respected (start and end recorded in log.md), or deferred with the reason.
- [x] `jp/searchindex.js`, `jp/_static/searchtools.js` and the builder committed; four browser checks pass.
- [x] Index regenerated after any later Japanese HTML change (note this in the commit message so the next doc edit refreshes it).
- [x] One commit; index.md status and hash updated.

## Execution record
Engineer: opus. Started 2026-11-29 14:23, ended 14:27 local (log.md). Not deferred.

Files (all new, UTF-8 without BOM; the two scripts are CRLF like their English counterparts, the generated index is LF like `en/searchindex.js`):
- `docs/manual/jp/_static/searchtools.js`: the English Sphinx search module with the Porter stemmer replaced by `JaTokenizer`. Text is NFKC-normalised and lower-cased, then split into runs of hiragana/katakana (including ー)/kanji (including 々) and runs of Latin letters/digits. Index terms: every Japanese character, every overlapping bigram, every Latin word. A query word needs its bigrams (or the single character) and Latin words, all of them (AND); `-word` excludes. Pages whose title has every term are listed first. ES5 only; `String.prototype.normalize` is used when present. The Japanese UI messages are defined in the file (`SearchMessages`) because `translations.js` has no search strings. The `_sources` excerpt fetch was dropped: the Japanese `search.html` says `HAS_SOURCE: true` but there are no `_sources`, and in the English code a failed fetch stops the list after the first result. Results show titles only. `search.html` is unchanged.
- `docs/manual/jp/_static/build-search-index.cjs`: the English builder, with terms taken from `JaTokenizer.terms` loaded out of searchtools.js, so index and query tokenisation cannot drift.
- `docs/manual/jp/searchindex.js`: generated; 33 pages, 4485 terms, 103 KB.

Verification (runlog not used, Python is absent; commands run directly):
- `node docs/manual/jp/_static/build-search-index.cjs`: exit 0, "Indexed 33 Japanese manual pages." A second run is byte-identical (`cmp`).
- The indexed set equals every jp page with the current layout (has a sidebar) minus genindex and search: 33 = 33, `diff` empty. Legacy flat pages (`3_2_11.html` etc.) are not linked from index.html and are not indexed, as in English.
- Local static server (Node `http` on 127.0.0.1:8765 serving `docs/`, stopped afterwards): HTTP 200 for `/manual/jp/_static/searchtools.js`, `/manual/jp/searchindex.js`, `/manual/jp/search.html`.
- Browser (built-in pane), over HTTP:
  1. `用語集`: "検索が完了しました。条件に一致するページが 16 件見つかりました。", first result "3.2.12. TM・用語集を管理する" (memwindow/manage.html). PASS.
  2. `メモリ`: 29 pages, first "3.2.6. 翻訳メモリの開き方" (memwindow/open-memory.html). PASS.
  3. `存在しない語句`: heading "検索結果", 0 items, "検索条件に一致するページは見つかりませんでした。キーワードが正しく入力されているか確認してください。" PASS.
  4. Clicking "3.2.6. 翻訳メモリの開き方" opened `memwindow/open-memory.html?highlight=メモリ` (h1 "3.2.6. 翻訳メモリの開き方", 9 highlighted matches). PASS.
  - Extra queries: `Felix` 30; full-width `ＦＥＬＩＸ` 30 (NFKC); `用語集 -Excel` 9; single kanji `表` 28; `グロサリ　ウィンドウ` (full-width space) 12, "3.2.10. 新しいグロサリ ウィンドウを開く" first; `memory` 3. The sidebar search box on memwindow/manage.html (`簡易検索`) goes to `../search.html`: 3 results, "3.2.3. 簡易検索" first.
  - Console: no script errors. The only errors are 404s for `_static/bgtop.png` and `_static/file.png`, images referenced by agogo.css that were never in jp/_static (pre-existing, out of scope).
- English regression: `/manual/en/search.html?q=glossary` gives "Search finished, found 46 page(s) matching the search query." No English file changed.

Deviations: none from the chosen approach. Known limitation: bigram AND matching can return pages that contain every bigram of a long query but not the whole phrase; ranking polish is out of scope.

For later doc edits: after any change to the Japanese manual HTML, rerun `node docs/manual/jp/_static/build-search-index.cjs` and commit the regenerated `docs/manual/jp/searchindex.js`.
