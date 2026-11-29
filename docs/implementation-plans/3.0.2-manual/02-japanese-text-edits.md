# 02 - Japanese manual and in-app help counterparts (#42, #20)

Index: [index.md](index.md). Source design: [release plan, section F and decision 2](../../release-3.0.2-plan.md). Depends on: 01 (reuse its wording and verified facts: read its execution record first). Item 4 depends on index question Q1. Size: M, moderate (correct Japanese, encodings).

## Objective
Apply the Japanese counterparts of #42 items 1-3 and 5-9 and the #20 wording, and fix item 4 (the Japanese Help opens a manual titled "Felix v. 1.7.1"), in `docs/manual/jp` and `Felix/html/jp`.

## Requirements (local copy)
The Japanese manual is the old 1.7.1 manual with a different layout, so counterparts differ from step 01. Candidate files found at 8b33385 (search for the text; line numbers are approximate). Reuse the page's own vocabulary.

| # | Japanese counterpart and current text | Edit |
|---|---|---|
| 1 | `docs/manual/jp/excel/review-mode.html` line ~78: 校正モード中は、括弧で囲まれたアスタリスク (*) がメニュー項目の右側に表示されます。 | Say the menu shows `Felix [*]` in review mode (校正モード) and `Felix` in translation mode (翻訳モード). `jp/ppt/review-mode.html` and `jp/word/review-mode.html` (~81) describe the Office 2003 menu, where `[*]` is already stated; leave them unless wrong |
| 2 | `docs/manual/jp/menus.html` section 4.1.6 ヘルプメニュー (~266-290): rows ヘルプの表示(H) F1, FAQ(よくある質問)の表示..., ソフトの登録(R)... | Match the real Japanese menu: read the Japanese menu strings in `Felix/FelixJPN.rc` (Help menu: オンライン ヘルプ / FAQ / 更新の確認 / バージョン情報, exact labels from the .rc). Drop the registration row |
| 3 | `docs/manual/jp/3_2_7.html` (~49): saved formats are "xml 形式（デフォルト）、TMX形式、Tradosテキスト形式、あるいはExcelファイル形式" | Check the Japanese Save dialog's filter list in `Felix/FelixJPN.rc` and the code (same facts as step 01 item 3). Add XML/タブ区切りテキスト or correct the list; `jp/3_2_6.html` is the Open counterpart: touch only if it claims Save formats |
| 5 | `docs/manual/jp/3_2_11.html` lines ~143-144 and ~193-194: ひらがなとカタカナを区別しない(H): 訳文一致のスコアを計算するときに大文字と小文字が区別されません。 / グロサリマッチのスコア...大文字と小文字を区別しません。 | Replace with: ひらがなとカタカナを同じ文字として扱う (scores for translation matches / glossary matches). Keep the two sentences parallel |
| 6 | `docs/manual/jp/3_3_6.html` line ~47: Trados Multiterm (version 5.0または6.0) | Multiterm 5.5 and Multiterm 6.0 (labels verified in step 01) |
| 7 | `docs/manual/jp/memwindow/quick-search.html` line ~88: メニューから、「編集(E)」→「検索(F)」→「簡易検索(Q)」 | Verify the Japanese menu names in `Felix/FelixJPN.rc` (the Find menu is 検索(F) in Japanese; the path may already be right: if so record "no change") |
| 8 | `Felix/html/jp/start_search.html` line ~77: 訳文、または原文にマッチ（一致）のある翻訳エントリを検索 | Add context: 原文、訳文、または文脈 |
| 9 | `Felix/html/jp/start_search.html` lines ~100 and ~104 (created-before, created-after) | State the same day semantics as the English text from step 01: the date means 00:00 of that day; `created-after` includes records created later that day, `created-before` excludes the day. Use the existing sentence about optional time (YYYY-MM-DD HH:MM:SS:UU) |
| #20 | `Felix/html/jp/start_replace.html` (~143: 原文と訳文にある 'aaa' という文字列を...; any intro sentence on untagged scope) and `docs/manual/jp/placement.html`, `3_4.html` (3.4.3 検索と置換) if they say untagged replace covers 原文と訳文 only | "原文、訳文、文脈" (source, translation and context) where a statement of default scope exists. If the Japanese page makes no such statement, record "no change" |
| 4 | Every `docs/manual/jp/**.html` carries "Felix v. 1.7.1 マニュアル" in `<title>`, the `rel="top"` link and the breadcrumb (about 45 files); also `jp/5_6.html`, `jp/6_5.html`, `jp/word/trans-history.html` say "Felix v. 1.4からの新機能" (that is history, leave it) | Per index Q1, recommended option (a): replace "Felix v. 1.7.1 マニュアル" with "Felix マニュアル" in those three places. Use a scripted replace of that exact string only; the app opens this manual via `IDS_ONLINE_HELPFILE_URL` in `Felix/FelixJPN.rc` (`.../manual/jp/`). If the orchestrator picks another option, follow it. If no answer, use (a) |

## Dependencies and prerequisites
Step 01's execution record (verified facts for items 3, 5, 6, 7, 8, 9). Menu and dialog strings are in `Felix/FelixJPN.rc`: read that file as UTF-16 or the code page it uses; do not modify it.

## Scope and implementation guidance
- Japanese must be correct, natural and terminologically consistent with the page it is in. After writing, re-read each changed line in isolation. Prefer minimal wording close to the English meaning. Do not use machine-garbled phrasing; if unsure about a term, copy it from the .rc file or a neighbouring page.
- Encodings: `docs/manual/jp/**` is UTF-8 without BOM (three pages that were Shift-JIS were converted to UTF-8 in dc24b10; do not change that). `Felix/html/jp/**` is UTF-8 with BOM. Both are CRLF in the working tree. Do not use tools or shell pipelines that re-encode (PowerShell `Get-Content`/`Set-Content` default to ANSI; avoid them). Use the Edit tool or .NET `[IO.File]::ReadAllText/WriteAllText` with an explicit `UTF8Encoding` (`$false` for the manual, `$true` for `Felix/html`). The item 4 mass replace can be a short `node` script that reads and writes buffers as UTF-8 and replaces only that string.
- Check after every file: `git diff --stat` shows the intended small line counts; `file` reports the same encoding and line endings as before; open one Japanese page in a browser or `git diff` to confirm no mojibake (the Japanese characters read correctly).
- Out of scope: refreshing the Japanese manual to 3.0 content, the Japanese search (step 03), `Felix/FelixJPN.rc`, the legacy `Felix Help.chm`.

## Verification
- `git grep -n "v. 1.7.1" docs/manual/jp` returns nothing (if option a); `git grep -c "Felix マニュアル" docs/manual/jp` counts match the old file count.
- `git grep -n "ソフトの登録\|version 5.0または6.0" docs/manual/jp` returns nothing; `git grep -n "大文字と小文字" docs/manual/jp/3_2_11.html` shows only the real case options.
- `git diff --stat`: only intended files; no whole-file diffs. Spot-check three edited Japanese files by viewing the diff.
- Every item recorded as "edited" or "no change, reason" in the execution record.

## Completion criteria
- [ ] Items 1, 2, 3, 5, 6, 7, 8, 9, #20 and 4 done or recorded as no change, each with the source of its wording (the .rc label or the English text).
- [ ] Item 4 applied per the Q1 answer (or recommended option a).
- [ ] Encodings, BOMs, line endings unchanged; Japanese reads correctly.
- [ ] One commit; index.md status and hash updated.

## Execution record
Python and runlog unavailable; commands run directly. Edits by exact-string node/perl replacement on UTF-8 bytes; CRLF kept, BOM kept on Felix/html/jp (checked with `file` and `git diff --stat`: small line counts only). Item 4 followed Q1 option (a). Japanese menu labels were read from Felix/FelixJPN.rc decoded as cp932 (not modified).

- 1: excel/review-mode.html and legacy 6_3.html now say the menu shows 「Felix [*]」 (翻訳モードでは「Felix」). 5_3, ppt/word review-mode already said 角括弧 [*] (no change).
- 2: .rc Help menu: ヘルプの表示(&H) F1 / FAQ（良くある質問）の表示... / バージョンアップの確認(&U)... / Felixのバージョン情報...(&A); no registration. menus.html 4.1.6 and legacy 4.html 4.1.6 rewritten in menu order; registration row dropped; F1 row now "Felixのマニュアルを別のブラウザ ウィンドウに表示します。" (same meaning as step 01).
- 3: Japanese save filter (common/ui.h): Felix TMファイル(.ftm), XML, TMX, Trados, エクセル, タブ区切りテキスト. 3_2_7.html list updated (also fixed typo 選択しください). 3_2_6.html (Open) not touched.
- 5: 3_2_11.html both places (translation and glossary matches): ひらがなとカタカナを同じ文字として扱います. There is no jp memwindow/preferences.html.
- 6: 3_3_6.html: Multiterm 5.5またはMultiterm 6.0. (English glosswindow/save.html also gained XML and tab-separated rows; the Japanese 3_3_6 has no counterpart page for it, left as is.)
- 7: memwindow/quick-search.html path 編集(E)→検索(F)→簡易検索(Q) matches the .rc: no change. Found the same Ctrl+F error as English in jp/3_4.html (legacy 編集モード 3.4.3 "Ctrl+F" and a stale note): changed to the 簡易検索 menu path and Ctrl+Q, note says Ctrl+F opens the search window.
- 8: Felix/html/jp/start_search.html and getting-around.html (3.5 sentence): 原文、訳文、または文脈.
- 9: start_search.html created-before/created-after: date without time = 00:00:00 of that day; before excludes the day, after includes later records of that day. Matches step 01 semantics.
- #20: Felix/html/jp/start_replace.html example 原文、訳文、文脈; getting-around.html default replace fields 原文、訳文、文脈. start_replace.html intro has no scope statement (no change); placement.html and 3_4.html make no untagged-replace scope statement; getting-around.html 3.5.4 already says 原文、訳文、コンテキスト.
- 4: "Felix v. 1.7.1 マニュアル" -> "Felix マニュアル" in 35 files x 3 places (105 replacements; the plan's "about 45 files" was high, legacy flat pages have no version in titles). index.html title additionally collapsed to "Felix マニュアル". "Felix v. 1.4" history lines and `VERSION: '1.7.1'` JS option left alone.

Checks: `git grep "v. 1.7.1" docs/manual/jp` empty; "ソフトの登録" only in getting-started.html (registration instructions, outside the table); "version 5.0" none. git diff --stat: 43 files, no whole-file diffs.

Noticed, out of scope: jp/getting-started.html:94 tells users to register via ヘルプ→ソフトの登録, which no longer exists; jp/3_2_6.html says Open formats "Felixメモリ（xml形式）".
