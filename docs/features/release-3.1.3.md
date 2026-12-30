# Felix 3.1.3 fixes (feature record)

## State

- **Release session, 2026-12-29:** branch `release/3.1.3`, worktree `.claude/worktrees/release-3.1.3-final`, from `main` at 9bec6d5 (Build run green). It has these docs, the version bump and the release notes draft. The user approved the first push (0780298); each later push, the PR, the tag and publishing still need their go.
- **Behaviours:** the user kept all 12 that were still to be reported to them, and the Japanese Connect title "サーバに接続" (2026-12-29).
- **App checks:** private log in `qa-runs/3.1.3-release/log.md` (main checkout). Settings backup s57; s49 to s57 are pending restores, all kept.
- **2026-12-30, app checks:** done on the CI installer of 0780298, on the Office PC and in the VM, except the ones under "Not run". Results per check are in the private log.
- **Regression found and fixed:** #110's fix made a scrolled Memory window jump to the top when Edit Mode was turned on. f833b0f puts back 3.1.2's code for turning on Edit Mode, and Find now starts at the top by itself. On f833b0f: 443 Felix suites, 3,717 ran, 0 failures; add-ins 283, 185 and 94 passed. Checked in the app with a local Release build of f833b0f.
- **VM:** setup and both interactive uninstall checks pass. It is powered off, at the snapshot "State before 3.1.3 VM tests 2026-12-30".
- **Not run:** #123's remaining checks, #190, a real Memory Serves server (#93), 150% display scale in the app (#177), clearing an add-in in setup with real Office (#90), the menu band widened by hand (#164), a physical mouse for #216.
- **New CI installer, e65d425 (run 52710158348):** the user installed it on the Office PC. Files and registrations match the build. #110's checks pass in both windows; look-up and Get Translation pass in Word, Excel and PowerPoint. Typing after a click in Edit Mode works by hand (the user's test).
- **Tagged:** #240 merged as ab9ddf1; `v3.1.3` pushed. `release.yml` run 52734039884 made the draft; its installer passes every step 7 check (VM and Office PC).
- **Published 2026-12-30 12:12 UTC.** The public download and the update check from 3.1.2 pass; details in `docs/release-3.1.3-verification.md`.
- **Next action:** with the user's go, open the PR for the record (branch `docs/release-3.1.3-verification`), close the fixed issues, and post the comments and new issues (texts in the private `qa-runs/3.1.3-release/followup.md`). Then ask before removing the 3.1.3 worktrees.

### Before the release session

- **Request:** `docs/prompts/release-3.1.3-fixes.md`. **Plan:** `docs/release-3.1.3-plan.md` (scope approved, 31 issues, eight branches). Architecture, design and planning phases are skipped on the user's word.
- **Phase:** all eight PRs merged 2026-12-29 on the user's word, each with green CI. `origin/main` is 9bec6d5: the same files as the tested `integration-3.1.3` (4c8dabc) except `docs/manual/en`, which comes from ginstrom/felix-cat#230.
- **This record:** branch `docs/release-3.1.3`, worktree `.claude/worktrees/release-3.1.3`. Fix worktrees: `.claude/worktrees/fix-3.1.3-<name>`.
- **PRs on ginstrom/felix-cat, all merged with merge commits, branches kept:** files #231, records #232, managers #233, interface #234, scripting #235, edit-mode #236, word #237, setup #238. The issues stay open until checked in the app. This record and `integration-3.1.3` are local only. Issue changes and the release still need the user's go.

| Branch | Issues | Status |
|---|---|---|
| `fix/3.1.3-files` | 226, 218, 204 (import), 142, 141 | **done**, 634c337 (adds the Trados delimiter-list fix). Official suites runlog #600: 414 suites, 3,528 ran, 2 expected failures; add-ins #601: 262, 185, 94; reds for the added fix #595 to #597. Reviewed four times (`reports/files-review.md`, `files-review-4.md`), last one clean |
| `fix/3.1.3-records` | 124, 150, 136, 166 | **done**, 25584d5. Official suites runlog #308: 415 suites, 3,495 ran, 2 expected failures. Reviewed (`reports/records-review.md`), findings fixed; the late change 25584d5 was read by the orchestrator |
| `fix/3.1.3-managers` | 38, 39, 65 | **done**, 568ad70. Official suites runlog #411: 418 suites, 3,525 ran, 2 expected failures. Reviewed twice (`reports/managers-review.md`), last one clean. Optional, not done: no test checks that a kept memory goes to the end of the list |
| `fix/3.1.3-interface` | 164, 167, 93, 178, 177 | **done**, 41ad76f. Official runlog #570: 416 suites, 3,517 ran, 2 expected failures, 0 bad; reds #442, #499, #507, #429, #529, #540, #548, #558, #560, #566. Reviewed twice, last change read by the coordinator |
| `fix/3.1.3-scripting` | 139, 137, 175 | **done**, c6f8479. Official runlog #609: 414 suites, 3,496 ran, **0 expected failures**, 0 bad; reds #576, #583, #606. #175 reproduced on 3.1.2 in the VM (3 of 4 cases) and fixed there (4 of 4, two runs, `results/scripting-vm-run/`). Reviewed, last one clean (`reports/scripting-review-2.md`) |
| `fix/3.1.3-edit-mode` | 127, 132, 134, 130, 110 | **done**, 512d968, one commit per issue. Official suites runlog #401: 419 suites, 3,530 ran, 2 expected failures. Reviewed twice (`reports/edit-mode-review.md`), findings fixed; the last change (`save_match_rows`) was read by the orchestrator. Local branch `backup/3.1.3-edit-mode` has the same tree with the old history; delete it when the release is out |
| `fix/3.1.3-word` | 101 (95 left out) | **done**, 324a72f. Add-in tests runlog #500: Word 283, PowerPoint 185, Excel 94, all passed; Release x64 add-in compiled #502; reds #412, #421, #428, #437, #491; real Word checks #441, #474, #498. Reviewed twice, last change read by the coordinator |
| `fix/3.1.3-setup` | 71, 90, 92, 181 | **done**, 0e0fa31 (only `FelixSetup.iss` differs from a3be5e2, which the suites tested). Official runlog #516: 413 suites, 3,484 ran, 2 expected, 0 bad; add-ins #517 262/185/94; red #512. VM before/after record against 3.1.2 passes for all four (`reports/setup.md` rounds 3 and 4, `results/setup-vm-run*/`). Reviewed three times, last one clean |

- **Final integration:** `integration-3.1.3` at 4c8dabc has all eight heads in the table, merged without conflicts. Clean build runlog #613. Felix #614: 443 suites, 3,719 ran, 0 expected failures, 0 bad: exactly the baseline's 3,476 plus every branch's new tests. Add-ins #615: Word 283, PowerPoint 185, Excel 94, all passed. Never push this branch.
- **Next action:** confirm the Build run on `main` at 9bec6d5 is green. Then the app checks and the release with `create-felix-release`, in another session. Drafts to post only on the user's go: ten new issues in `new-issues/` (not `trados-delimiter-lists.md`, fixed) and `comments/95.md`.
- **Checked only by unit tests or by reading, so the app checks matter most here:** files, records, edit-mode, managers and interface as a whole; #139 and #137 with a real script; Word insertion through the installed add-in (the code was run against real Word); setup with real Office and through the wizard.
- **Working files** (not committed): `C:\felix-cat\.git\orchestrator\release-3.1.3\`: `issues/` (saved issue text), `briefs/`, `reports/`, `pr/` (drafts), `tools/`, `results/`.
- **Baseline on d14d7da:** official script, runlog #265: 411 suites, exit 0. The quick runner takes 33 s with 6 processes against 5 min 30 s, but 2 or 3 suites per run abort under load and pass alone, so it now uses 3 processes and only decides iterations, never final results.
- **Limits:** about 20 GB free on C: at the start; a Testing build takes about 1.8 GB. Delete a finished branch's own `Felix/Testing` and `Felix/Unicode_Debug` output before building the last branches.

## How to build and test

`<tools>` is `C:\felix-cat\.git\orchestrator\release-3.1.3\tools`. Copy `<tools>\Dependencies.local.props` into each new worktree.

- Build: `<tools>\build-felix.ps1 -Tree <worktree>` (one build at a time, by mutex)
- Felix suites, quick: `<tools>\suites-parallel.ps1 -Tree <worktree> -OutDir <dir> [-Only A,B]`
- Felix suites, official: `<tools>\suites-official.ps1 -Tree <worktree> -OutDir <dir>`, which runs `tools\run-test-suites.ps1` so that no quick run can overlap it. Used for each branch's final result and for the integration branch.
- Add-in tests: `<tools>\addin-tests.ps1 -Tree <worktree> -Out <dir>`

## Decision log

| Decision | By | Reason |
|---|---|---|
| #218: leave imported glossaries out of the load history | user | Importing again would show the language dialog at each start |
| #204: import only | user | 3.1.2 can't read signed codes |
| #65 included | user | The manual says inactive memories stay searchable |
| Engineers and reviewers on sonnet; opus only to escalate | orchestrator | The user's global instructions |
| A parallel suite runner outside the repo, for quick runs | orchestrator | The official script takes 4 to 5 minutes and two copies can't share the debug-output channel |
| #124: if the same text was added between a delete and its Undo, keep both records | engineer, to be reported to the user | Neither is lost at Undo; after a reload only the later one stays |
| #150: entries added after `App.ClearMemories` or `ClearGlossaries` continue the numbering instead of starting at 1 | engineer, to be reported to the user | The issue asks that Clear keeps used IDs |
| Trados delimiter lists (`handle_c_tag`, `handle_s_tag`) fixed in files, although found during this work | user | Two lines, in code that branch already changes |
| **#95 left out** | the user's rule in the prompt | Sentences saved from Word hold character 30 and match at 100%; sending "-" would drop them to 96%. Trace in `reports/word.md`, draft comment in `comments/95.md`. Plan for 3.2.0: treat character 30 as "-" when comparing |
| #39: the window that takes over MAIN gets the label and functions, but the next start still loads what 3.1.2 would | orchestrator | The patch rule: loading other glossaries, or none, would be a changed default |
| #130 stays in; three unusual customized templates can lose edits | orchestrator, on the reviewer's advice | Shipped templates and ordinary layout tables are safe |
| #137: use the first memory only when nothing has been reviewed yet. With the reviewed memory closed, or none open, keep the 3.1.2 error | orchestrator, on the reviewer's advice | Record IDs are per memory, so falling back could overwrite an unrelated record without a message |
| #175: an empty user name in Preferences is used as it is, also for a script's first records (they had the Windows name) | engineer and reviewer, to be reported to the user | Later records already had the empty name in 3.1.2 |
| #139: a held `Memories`, `Glossaries` or match object no longer follows later reads | engineer and reviewer, to be reported to the user | Inherent in the fix; `Records` has worked this way since 3.0.3 |

## For the release session

- **A226, TMX part:** Felix's own TMX never restores record names: it writes them on the target `<tuv>` but reads them only from `<tu>`. Not new, not fixed; an issue is drafted. The 3.1.3 check is only that the file is well formed and imports.
- **A226, 3.1.2 reading a 3.1.3 file (predicted from the code):** the memory's creator shows the CDATA markers when it contains `&` or `<`; a record name with `]]>` is cut.
- **A110 (found broken, fixed in f833b0f):** also check that a scrolled page does not jump, and that a caret placed before turning on Edit Mode stays put. No unit test covers the real browser view.
- **#127:** text typed in a rule match in Edit Mode is dropped without a message. Worth a line in the notes.
- **A65:** use source concordance for glossaries; translation concordance in the Glossary window finds nothing, also in 3.1.2 (issue drafted).
- **A38:** also check that the list repaints right after Move (a one-line change no test covers), and Esc and the close box.
- **#65:** the Search window now also lists records of an inactive server memory, as it already did for local ones. Worth a line in the notes.
- **A39:** also restart after closing MAIN: the closed window's glossaries load, as in 3.1.2. A window can now be labelled MAIN although its glossaries do not load at the next start; worth a line in the notes.
- **A95:** drop it from the acceptance checks; #95 is left out. A101 stays.
- **A101:** also Arabic, Hebrew or Thai text after a font tag, and a `<P>` after a tag in a heading. Undoing one tagged insertion takes about four more steps than in 3.1.2 (27, was 23); all steps restore the original.
- **A164:** also start and exit three times in each language without switching and also switch Japanese to English after widening the menu band by hand; the toolbar and all menus stay visible. Look at the screen: Felix never saves the band widths (`ReBar0_CX` stays 0, an older bug).
- **A164:** also with the toolbar hidden at start, then turned on (View > Toolbar).
- **A93:** also a wrong server address with "Login required" changed, then Cancel: unchanged on reopening.
- **A167:** also type in both tabs, Register, switch back, and exit with the window hidden and with it open. No test covers re-creating it with its HTML editors.
- **A39 with #175:** in a normally started Felix and in one started by a script, close the MAIN glossary with a second one open: the second becomes MAIN. The VM check of #175 used the scripting branch alone, without #39's fix.
- **Setup:** still to check with real Office and by clicking through the wizard. In the notes: a silent uninstall with Felix or Office open exits with code 1 after about 30 seconds and removes nothing.
- **Release notes, scripting:** read `App2.Memories` again to see a memory loaded later (#139). The first `ReviewTranslation` uses the first memory when several are open (#137).
- **A137:** also after closing the reviewed memory: the call fails and changes nothing.
- **A175:** use `results/scripting-vm/`; after the fix also check a keyboard shortcut and closing the MAIN glossary window.
- **Release notes, setup:** an add-in cleared in an earlier version, which #90 left working, is removed by the upgrade to 3.1.3. Setup logs go to `felix-setup.log`.
- **Release notes:** after `App.ClearMemories` or `ClearGlossaries`, new entries continue the ID numbering, and a file merged into the cleared memory gets new IDs where its own were already used (#150). #124 stays a known issue for Memory Serves only.

Drafts of new issues, not posted: `C:\felix-cat\.git\orchestrator\release-3.1.3\new-issues\`.
