# Felix 3.1.1 release plan

Status: scope set by the user on 2026-12-08 and widened on 2026-12-21 (see "Scope added"); all fixes merged into `main` on 2026-12-22. Base: `origin/main` at 0a2a27c, which is v3.1.0 (a8937c2) plus documentation commits. Upgrade and regression baseline: the published v3.1.0.

## Goal

3.1.1 is a patch release that stops four ways of losing or misreporting data. It has no new features. The patch rule from the [3.0.3 plan](release-3.0.3-plan.md#what-counts-as-a-patch-change) applies, with one exception the user asked for: Load Preferences may ask the existing "save changes?" question before it closes something with unsaved changes.

## Scope, in priority order

| # | Pri | Issue | Baseline on 3.1.0 (2026-12-08) | Branch |
|---|---|---|---|---|
| 156 | P2 | Tools > Load Preferences closes memories (and glossaries) with unsaved changes without asking. Cover `.fprefx` and legacy `.reg`; Cancel keeps everything | **Reproduced** (`.fprefx`): no prompt; memory A's unsaved record and an unsaved New memory were lost. The open glossary kept its unsaved record in this case | `fix/3.1.1-prefs` |
| 157 | P3 | Save Preferences stores an unsaved memory as `New`; loading says `[New]` does not exist. Only if it fits the #156 change | **Reproduced**: `<filename>New</filename>` in the file; "The file [New] does not exist." on load | `fix/3.1.1-prefs` |
| 163 | P2 | After Close Memory, edits on the stale "Added New Entry" page are dropped but reported as kept | **Reproduced**: "Finished editing records. Any changes have been reflected."; no memory or file has the edit; log has "The record's memory has been closed" | `fix/3.1.1-stale-new-page` |
| 160 | – | UTF-8 conversions break characters outside the BMP (emoji, rare kanji) | **Reproduced** (COM save and reopen): each U+1F600 / U+20B9F was written as two 3-byte surrogate halves (invalid UTF-8) and read back as four U+FFFD | `fix/3.1.1-utf8` |
| 170 | P3 | Memory Serves write errors blame the password and show a raw WinHTTP error | Seen in the 3.1.0 release check (R6); not repeated | `fix/3.1.1-remote-messages` |

**If #160 needs broader compatibility work** or can't be verified in time, it is proposed to the user for deferral and the other fixes go ahead.

**Scope added on 2026-12-21** (the user delegated the scope questions): everything on `main` since 3.1.0 plus PRs #197 (Word `Normal.dotm` growth, #195), #198 (edits lost on open, #129; TMX properties, #21; Register to Glossary Japanese, #154; translation history hidden, #94/#14), #199 (PowerPoint labels and Restore, #80/#81/#155/#173/#196), #200 (Trados text round trip, #77), #201 (#170) and #202 (#160). Office multi-window (#162, #79, #103, via #193) came in with `main`.

**Out of scope:** HTTPS (#145); after 3.1.1: #83, #107, #89, PRs #183, #186, #187 and the other open issues.

## Work

1. Each fix was made test-first on its own PR branch, tested together on a local integration branch (never pushed), then merged into `main` one PR at a time with the user's approval. The local `release/3.1.1` branch was not merged; only #170, this plan and the feature record were taken from it.
2. Version 3.1.1 in the eight version files; `setup/release-notes-3.1.1.md`; What's New. Screenshots only where they explain a visible change, with approval of the exact images.
3. The four test programs on the exact commit to be tagged (again on the merge commit if merging changes the SHA).
4. CI installer: clean VM, and the Office PC upgrading from 3.1.0; fixed-issue acceptance checks; all three add-ins.
5. PR, merge, tag, draft check, verification record (`docs/release-3.1.1-verification.md`), publish, issue follow-up — each on the user's go.

## Acceptance checks (app)

| ID | Check |
|---|---|
| A156 | Unsaved memory and glossary, then Load Preferences (`.fprefx`, and `.reg` if reachable): the save prompt appears; Cancel keeps every collection and its unsaved records and applies no preference; Yes and No proceed |
| A157 | (if included) Save Preferences with an unsaved New memory, then Load: no `[New]` error |
| A163 | Add Entry, close that memory, Edit Mode on the stale page: refused, other memories unchanged; normal Add Entry + Edit Mode still saves |
| A160 | Emoji and rare kanji survive memory and glossary save and reopen, and TMX export and import; a file saved by 3.1.0 is handled as decided in the fix |
| A170 | Server stopped: Add Entry shows the "can't reach the server" message, the entry stays in the dialog, and OK after restarting the server saves it. Wrong password or no write permission shows its own message. Technical detail only in `felix.log` |

Evidence stays in `qa-runs/3.1.1-release/` (not committed).
