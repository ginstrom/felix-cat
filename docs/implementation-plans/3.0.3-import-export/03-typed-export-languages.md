# Step 03: typed language names in the export dialog (#70, #77 part)

Index: [index.md](index.md). Design: release plan section B, #70 and #77, decision 2.

## Objective

In the Export dialog (Trados, TMX, Multiterm 5.5, Multiterm 6.0), a language typed into either box works when it matches a listed name, ignoring case. Otherwise Felix shows a message and the dialog stays open. No export gets an empty language code or tag.

## Context

`CExportDialog` (`Felix/ImportDialog.h`, `.cpp`) holds `m_languages` (name to code, e.g. "Japanese" to "JA"). The combos are `CBS_DROPDOWN`, so the user can type. `OnOK` calls `get_combo_sel`, which reads the selected list item (`GetLBText(GetCurSel())`). With typed text and no selection that is empty, and `m_languages[""]` adds an empty entry and returns an empty code. All four exports read the dialog through `get_source_plain`/`get_trans_plain` (codes: Trados, TMX) and `get_source_full`/`get_trans_full` (names: Multiterm 5.5 and 6.0). Callers: `MemoryWindowFrame::export_tmx`, `export_trados`, and `GlossaryWindowFrame::export_multiterm_55`, `export_multiterm_6`; each calls the virtual `show_export_dialog`, which tests override.

**Decision 2 (approved):** accept a name that matches the list, ignoring case; otherwise show a message and keep the dialog open. Don't add unknown names to `m_languages`.

## Contract produced

In `CExportDialog` (public):

```cpp
// Sets source/trans (code) and source_full/trans_full (the list's spelling of the name)
// from the two texts. Throws except::CProgramException(IDS_MSG_UNKNOWN_LANGUAGE)
// via TRUE_ENFORCE if either text isn't in the list (ignoring case); then nothing is changed.
void set_languages_from_text(const tstring &source_text, const tstring &trans_text);
```

`OnOK` reads each combo's window text (`GetWindowText`, which is the selected item or the typed text) and calls it. The throw is caught by the message map's `MSG_CATCH`, which shows the message and leaves the dialog open (the same way `CImportDialog::OnOK` handles `IDS_MSG_S_T_MUST_DIFFER`). `m_languages` is never extended.

New string `IDS_MSG_UNKNOWN_LANGUAGE` = 33200 in `Felix/resource.h`. English: `"%1 isn't one of the languages in the list. Choose a language from the list."` Japanese: write natural Japanese for the same meaning. Because the throw takes a message id, check how `CProgramException`/`TRUE_ENFORCE` formats the text; if `%1` can't be filled that way, use a fixed text without `%1`: `"That isn't one of the languages in the list. Choose a language from the list."`. `.rc` encoding: `FelixENG.rc` is ANSI with CRLF, `FelixJPN.rc` is Shift-JIS (code page 932). Edit by bytes (PowerShell with `[Text.Encoding]::GetEncoding(932)` or equivalent), keep CRLF, and compare the bytes of the rest of each file before and after.

## Verification (write these first)

In `Felix/ImportDialog_test.cpp` (suite `TestCExportDialog`):
1. A listed name: "Japanese" and "English" give codes "JA" and "EN", full names unchanged.
2. The same names in other cases ("japanese", "ENGLISH") give the same codes, and `get_source_full()` returns the list's spelling ("Japanese").
3. An unknown name ("Klingon") for the source throws, and the dialog's values are unchanged. Same for the translation.
4. An empty source and an empty translation each throw.
5. After a throw, `m_languages` hasn't grown (no empty-key entry).

Frame-level, to check the four outputs get real codes when names are typed (the fake dialog callback calls `set_languages_from_text(L"japanese", L"english")` and returns `IDOK`): in `GlossaryWindowFrame_test.cpp` for `export_multiterm_55` and `export_multiterm_6`, in `MemoryWindowFrame_test.cpp` for `export_tmx` and `export_trados`. Read the written file and check the language tags/codes are non-empty and match (`JA`/`EN` for TMX and Trados, `Japanese`/`English` for both Multiterm files). The existing fakes (`ForeignSaveGlossary`, `ForeignSaveFrame`) override `show_export_dialog(CExportDialog &)`; add a callback field to the existing fake rather than a new class. If a frame method can't run in a test without a window, say which, and cover it at the exporter level (the exporters' `set_source`/`set_target`) instead.

Expected before the fix: `set_languages_from_text` doesn't exist, so the test file doesn't compile. Make the red result real by first adding the empty method (does nothing), then record how many tests fail. For the frame-level tests, the typed-name path must fail on the unfixed code: record it in the execution record, with what the file contained (empty code or tag). If the frame tests can't reproduce it on unfixed code, record why.

Mutations: skip the case-insensitive compare (exact match only); skip the unknown-name check; skip the empty check; add unknown names to `m_languages`; return the typed spelling instead of the list's. Each must fail a test.

Not covered by unit tests: `OnOK` reading the real combo box and the message box. These are app checks (feature doc).

## Completion criteria

- [ ] Red, green and mutation results in the execution record.
- [ ] `.rc` files: only the new line added in each, other bytes unchanged (checksum or diff evidence).
- [ ] Committed with the step ID; index updated.

## Execution record

