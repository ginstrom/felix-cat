# 04 - #116: Word Review Mode, FAQ and Preferences wording

Index: [index.md](index.md). Size: S.

## Items and outcome

| # | Item | Result | Code evidence (at 754c05f) |
|---|---|---|---|
| 1 | Command names in 7.2.1 | Changed to `Look Up Next Translation`, `Look Up Current Translation`, `Extend Lookup Selection` | `WordAssist/WordAssist/AddIn.rc:439`, `:437`, `:381`; used by `Connect.cpp:1444-1448`. `IDS_MENU_EXTEND_TRANS` (`:443`) exists, but the issue saw `Extend Lookup Selection` in the running menu |
| 2 | `[*]` note limited to Word 2003 | Rewritten: Review Mode shows `Felix [*]`, Translation Mode `Felix` | `Connect.cpp:1812` (review menu, `add_menu_review`, called from `switch_to_review_menu` at `:1497`) against `:499` and `:1528` |
| 3 | Restore key | **No change.** The manual's `Alt + ↓` is right | `keyboard_shortcuts_word.cpp:51` binds ALT+DOWN to `CmdGetAction`; the Restore command has no shortcut of its own (`:84`). The label `Alt + D ARR` (`AddIn.rc:459`) is the typo, and Alt+D is Delete |
| 4 | Delete prompt | Box titled `Delete Record`: `Are you sure you want to delete this record?` | `Felix/FelixENG.rc:1180`, `:1448`; `Felix/CommonWindowFunctionality.cpp:275-282`; Review Mode calls it at `Felix/view_state_review.cpp:137` |
| 5 | FAQ 10.2.1 | `Felix > Felix Preferences` (Word), `Felix > User Preferences` (Excel, PowerPoint); stray "the" removed | Word `AddIn.rc:463`; PowerPoint `AddIn.rc:298` and `Connect.cpp:588`; Excel `english_strings.htm:128` and `en/excel/preferences.html:73` |
| 6 | `Worfast` | `Wordfast` | typo |
| 7 | Backtick | Removed in `en/word/preferences.html`. In `en/ppt/preferences.html` removed, and the name changed to `User Preferences`, because PowerPoint's menu item is that, not `Felix Preferences` as the issue says | as item 5; PowerPoint menu `User Preferences` seen in the app (s38, during A3) |

## Changes
- English: `en/word/review-mode.html`, `en/faq.html`, `en/word/preferences.html`, `en/ppt/preferences.html`. Commit 4d8261e.
- Japanese: `jp/faq.html` `Worfast Classic` to `Wordfast Classic`; `jp/word/preferences.html` three tabs to four (the page has four sections). Commit d893caa.
- Japanese, not done (#86): `jp/word/review-mode.html` names, `[*]` note and delete message (see the index). #116 stays open.

## Out of scope, not changed
The same old names remain on `en/5_2.html`, `5_3.html`, `5_4.html`, `8.html` and `word/trans-mode.html`. `en/ppt/review-mode.html` has the same Word 2003 note. The `AddIn.rc:459` label typo.

## Completion criteria
- [x] English items 1, 2, 4 to 7 done; item 3 decided.
- [x] Japanese fixes made and listed.
- [ ] Japanese review page (#86).
- [x] A4 run (s37, s38, s40); Excel's Preferences menu name not checked in the app.
