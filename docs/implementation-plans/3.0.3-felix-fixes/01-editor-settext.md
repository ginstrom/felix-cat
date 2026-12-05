# 01 - #125: Edit Record carries formatting over to the next record

Index: [index.md](index.md). Source: release plan section "E. Felix fixes", #125. Feature record: [../../features/3.0.3-felix-fixes.md](../../features/3.0.3-felix-fixes.md). Depends on: 00 (baseline).

## Objective
The editor control used by the Edit Record, Add Record and Register Glossary Entries dialogs shows only the current text's own formatting. `SetText` replaces everything in the editor's body.

## Requirements (local copy)
- After a formatted record has been opened (OK or Cancel), the next plain record opens plain; formatted records edited in a row don't gain extra tags; empty text leaves no old tags.
- **Cause (confirmed before planning, see the feature doc):** `SetText` selects the old text (`range.expand("Textedit")`) and calls `pasteHTML` (or `put_text` for empty text); the new text goes inside the old elements. Loading `<b>B</b>` three times gives `<B><B><B>B</B></B></B>`.
- **Fix:** replace the body's content, as `load_source_into_html` does with `put_inner_html`, for empty text too.
- **Unchanged:** formatting that belongs to the record; records already saved with extra tags aren't repaired.
- Shared constraints: see the index (build lock, test first, mutation, never `Unicode_Debug`, no app runs).

## Existing code (inspected at ba837e3)
- `Felix/SourceAndHtmlEdit.cpp` `CSourceAndHtmlEdit::SetText` (~line 210): returns at once under `UNIT_TEST`; otherwise `ensure_document_complete()`, selection range, `expand(L"Textedit")`, `put_plain_text` (empty) or `put_html_text`, then `m_text_edit.SetText(...)`.
- `load_source_into_html` (~line 346): `doc.get_body().put_inner_html(...)`.
- `Felix/sourceandhtmledit_test.cpp`: suite `TestCSourceAndHtmlEdit`, two tests.
- A real in-memory MSHTML document is already used in tests: `Felix/edit_page_test.cpp` suite `TestRealPageElements` (`CoCreateInstance(L"htmlfile")`, `raw_write`, `raw_close`).

## Contract (copied from the index)
- C1: free function `void set_editor_html(html::document_ptr doc, const _bstr_t &text)` declared in `Felix/SourceAndHtmlEdit.h`, defined in `SourceAndHtmlEdit.cpp` outside any `UNIT_TEST` guard. It makes `text` the whole content of the document's body, for empty text too. `CSourceAndHtmlEdit::SetText` (non-test build) calls `ensure_document_complete()`, then `set_editor_html(m_html_edit.get_document(), text)`, then sets the Source tab as now.

## Steps
1. **Seam without behavior change:** move the body of `SetText`'s non-test branch that changes the HTML into `set_editor_html`, unchanged (selection range of `doc`, `expand`, `put_plain_text`/`put_html_text`).
2. **Red:** in `sourceandhtmledit_test.cpp`, a fixture creates a real `htmlfile` document with an empty, `contentEditable` body. Tests through `set_editor_html`, reading `body.innerHTML`: formatted then plain gives only the plain text; formatted three times gives one set of tags; formatted, empty, plain gives the plain text and empty leaves an empty body; a colour `<span>` then plain. Also a "normal" test: formatted text keeps its own tags. Run, record failures.
3. **Green:** `set_editor_html` uses the body's `put_inner_html(text)`.
4. **Mutation:** e.g. restore the paste path for non-empty text; restore `put_text` for empty text. Each must fail a test.

## Not covered by unit tests
The hosted editor control in the dialogs (focus, cursor position, Undo, Editor/Source tab switching, the dialogs' own flows). These are app checks: OK and Cancel in the memory and glossary windows, OK without changes, Add, the context field, colours and fonts, Register Glossary Entries, Source tab, saving and reopening.

## Completion
- [ ] red, green and mutation results recorded below; suite `TestCSourceAndHtmlEdit` passes; index updated; committed.

## Execution record

Evidence: `MAIN\qa-runs\3.0.3-felix-fixes\` (`red\`, `green\`, `mutation\`).

- **Seam:** the HTML part of `SetText` moved unchanged into `set_editor_html` (C1) for the red run.
- **Red** (red build of the seam, `red\tests\TestSetEditorHtml.*`): 6 new cases, **5 failed**, as the cause predicted: formatted then plain gave `<b>plain term</b>`; three formatted gave `<b><b><b>three</b></b></b>`; formatted then empty left `<i></i>`; a colour `<span>` stayed around `plain`; bold then italic gave `<b><i>italic</i></b>`. `formatted_keeps_own_tags` passed (normal behaviour). The first build failed on a missing `#include <atlsafe.h>` in the test; fixed before the red run.
- **Green:** `set_editor_html` puts `text` into the body with `put_inner_html`, for empty text too. All 6 pass (`green\tests`, full run).
- **Mutation** (`mutation\results.txt`): M1a, empty text through the old `put_text` path: killed by `formatted_then_empty_then_plain`. M1b, non-empty text through the old paste path: killed by 4 cases.
- **Not covered:** the tests use a real MSHTML document without a window, not the dialogs' hosted editor; cursor position, Undo, focus and the Editor/Source tabs aren't tested. See the feature doc's app checks.
- **App check s40 (Undo):** loading a record left an undo step, and the dialog is reused, so Ctrl+Z brought back the previous text (3.0.2 did the same). `set_editor_html` now discards the undo history (`DiscardFrom(NULL)`) and `SetText` empties the Scintilla undo buffer. Test `loading_text_leaves_nothing_to_undo`: red `2 != 0`, green passes, mutation without `DiscardFrom` killed. The Scintilla part is covered only by app check 8. Evidence: `s40-undo-fix\run2\`.
