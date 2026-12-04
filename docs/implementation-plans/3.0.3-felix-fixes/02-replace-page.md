# 02 - #111: Find and Replace on the Replace page

Index: [index.md](index.md). Source: release plan section "E. Felix fixes", #111. Feature record: [../../features/3.0.3-felix-fixes.md](../../features/3.0.3-felix-fixes.md). Depends on: 00.

## Objective
On the Search window's Replace page, Find goes back to the first match after saying it reached the end, and Replace changes exactly the record shown, then shows the next one.

## Requirements (local copy)
- **#111:** after the last match, `m_current_match` is set to 0 and then increased, so the next Find skips the first match. The page also shows no message (or "No records match") although records match.
- **Found from the code, to reproduce first with failing tests:** (a) Replace does nothing on the last or only match, because Find has already moved `m_current_match` past it; (b) Replace can skip a match: if the replaced record no longer matches, the list gets shorter but the position still moves on (with three matches, replacing the first shows the third).
- **Fix:** keep the shown match separate from the next position. Past the end, say so (C2) and make the next Find show the first match. Replace must change exactly the record on screen; Replace with no match shown changes nothing. Replace All doesn't change.
- **Tests:** one, two and three matches; records that still match after Replace and records that don't; Replace on the first and last match; a rejected value; Replace when no match is shown.
- **Rebase note:** workstream H (#121) also changes Replace (`replace_in_memory`, record IDs) and merges before E. Keep this change to `handle_replace_find`, `show_replace_results`, `handle_replace_replace`, `handle_replace_all`/`show_replace_page` resets and the new member, so the rebase is easy.
- Shared constraints: see the index (IDs 33250–33299, `.rc` byte-exact cp932, language DLLs rebuilt as `Unicode_Release` and copied, build lock, test first, mutation).
- Afterwards, draft (don't post) a comment for #111 with the results, and say whether to raise it to P2.

## Existing code (inspected at ba837e3)
- `Felix/SearchWindow.cpp`: `handle_replace_find` (~line 779) recomputes `m_replace_matches` with `get_replace_matches`, calls `show_replace_results`, then `m_current_match++`. `show_replace_results` (~line 803) shows `matches[m_current_match]`, or, past the end, nothing and `m_current_match = 0`. `handle_replace_replace` (~line 887) returns if `m_current_match >= size`, replaces `m_replace_matches[m_current_match-1]` through `replace_in_memory` (locked: message; `replacer::invalid_value`: message), then calls `handle_replace_find`. `handle_replace_all` sets `m_current_match = 0`. `m_current_match` is also reset or decremented by search-page code (`get_search_matches`, `newsearch`, `handle_deletefilter`, `handle_deleterecord`); leave that code alone.
- Matches come from a `search_match_container` (sorted multiset), so a replaced record that still matches can change position.
- `memory_local::replace(old, new)` erases `old` and stores the `new` record object; other stored records keep their pointers.
- Templates: `Felix/html/{en,jp}/replace_match.txt` (shows `{$message}`, and the match when `found`), `replacelinks.txt` (Replace link only when `found`).
- Tests: `Felix/SearchWindow_test.cpp` suite `test_handle_replace_all` (fake doc `make_doc(from, to)`, `add_controller`, `add_rec`); `Felix/locked_memory_test.cpp` `search_replace_one_says_locked` sets `m_current_match = 1` directly and expects the locked message (its setup must follow C3: a shown match).

## Contracts (copied from the index)
- C2: new string `IDS_REPLACE_NO_MORE_MATCHES` = **33250**. EN `"No more matches. Click Find to start again from the first match."`, JP `"これ以上一致するエントリはありません。[検索] をクリックすると、最初の一致から表示します。"`
- C3: `CSearchWindow` gets `mem_engine::search_match_ptr m_replace_shown`: the match shown on the Replace page, or null when none is shown. `m_current_match` stays the index that the next Find shows. Replace changes only `m_replace_shown`'s record.

## Steps
1. **Red:** new suite in `SearchWindow_test.cpp` driving Find (`handle_replace_find`) and Replace (`handle_replace_replace`) on a fake doc, reading the rendered `searchresults` text and the stored records: three matches that stop matching (each Replace changes the shown record, the next shown is one not yet changed, all three changed at the end); one match (Replace changes it); two still-matching records (Replace on the last changes it); Find past the end says C2 and the next Find shows `Match 1 of`; rejected value (record unchanged, next match shown); Replace with nothing shown (fresh window, after Replace All, after the end) changes nothing. Run and record failures.
2. **Green:** add C3 and C2. Find: recompute; if `m_current_match < size`, show it, set `m_replace_shown`, `++m_current_match`; else show C2 (or the existing no-matches text when the list is empty), `m_replace_shown` null, `m_current_match = 0`. Replace: if `m_replace_shown` is null, change nothing; else remember the record after it in the list, replace the shown record, recompute, set the next position to that record's new index (past the end if none; if it vanished, the shown position), and show it. Clear `m_replace_shown` in Replace All and when the Replace page is opened.
3. Update `search_replace_one_says_locked`'s setup for C3 (same expectations).
4. **Mutation:** each check (null shown match, the end reset, the next-record lookup, the clears).

## Not covered by unit tests
The real page (links, Enter key, message styling, Japanese page). App checks: the issue's two-match and one-match steps; three matches with Replace from the first, the middle and the last; a value that is rejected; a locked memory.

## Completion
- [ ] red, green, mutation recorded; suites `TestCSearchWindow`, `test_handle_replace_all`, the new suite and the locked-memory suites pass; index updated; committed; #111 comment drafted in the execution record.

## Execution record
