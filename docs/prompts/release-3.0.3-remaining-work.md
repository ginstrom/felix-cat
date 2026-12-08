# Orchestrator prompt: finish the Felix 3.0.3 release

Paste everything below the line into a new Claude Code session at the repo root.

---

You are the orchestrator for the rest of the **Felix 3.0.3** bug-fix release. Felix is a C++ ATL/WTL translation-memory app for Windows, with Word, Excel and PowerPoint add-ins (`ginstrom/felix-cat`). Use the `orchestrator` skill and its role subagents. Run independent workstreams in parallel where the plan allows, each in its own worktree. Bring me only the decisions that are mine.

## Read first (verify facts against the repo before relying on them)

1. **The release plan:** `docs/release-3.0.3-plan.md` in the main checkout. It's untracked there. It has the scope, the approved decisions, the workstreams A to H, the merge order, the release steps and the exit criteria. It's the source of truth. **Don't change its scope or decisions without my approval.**
2. **Workstream A's feature note:** `docs/features/3.0.3-locked-memories.md` on branch `fix/3.0.3-locked-memories`. Read its State section, then "Not included", "Eighth round of review, and the G1 fix" and "Ninth round of review, and the H1 fix".
3. **Your memory files** for this project, especially:
   - TDD
   - the silent watchdog for long runs
   - Felix QA computer-use limits
   - the test VM
   - signing status
   - no Claude attribution

## Where things stand (2026-12-02)

- **Workstream A (#83, #75, #108; it also covers #123):**
  - **Location:** branch `fix/3.0.3-locked-memories` in worktree `.claude/worktrees/3.0.3-locked-memories`. It has 9 commits on top of `d6bb737`, the last 5 being `2b8b945`..`e0162c8`. It isn't pushed, and has no PR.
  - **Tests:** 2,881 unit tests pass in 363 suites.
  - **Reviews:** nine rounds of independent review so far. The last one found G1 clean. Its one blocking finding, H1, is fixed, but **the H1 fix (`e0162c8`) hasn't been independently reviewed**.
  - **Not fixed:** the older findings **G5–G10** and **H2–H7** (see the note).
  - **Evidence:** in `qa-runs/3.0.3-locked-memories/` in the main checkout. It's local only, and must never be committed, because it contains desktop screenshots.
- **#73 (Word selection across two table cells), which must ship:**
  - **Location:** the fix is on branch `fix/3.0.3-word-table-cells` in worktree `.claude/worktrees/3.0.3-word-cells`, at `b4288a7`. It isn't merged.
  - **Remaining checks:** the Word checks still need repeating on its current build, then on the release build.
  - **Word's registered add-in** is currently that worktree's Debug DLL. Keep the worktree until that's sorted out.
- **Not started:**
  - workstreams B, C, D, E, F and H
  - the #79 investigation
  - the release steps

## Decisions I need to make before the related work starts

Ask me these together, at the start, each with your recommendation:

1. **For each of G5–G10 and H2–H7, fix in 3.0.3 or defer.** The plan's exit criteria require a recorded decision for every older P1 or P2 bug found during testing. G5 is the most serious: editing search results or a glossary page after the memory is closed can read freed memory. For each deferred item, say whether to file a GitHub issue, and draft it for my approval. Don't file anything without that approval.
2. Whether the H1 fix needs its own independent review, or the next review of A can cover it.
3. Whether #123 still needs the plan's test on the released 3.0.2, or workstream A's work and tests are enough. Either way, the result goes in the verification record.

## Work, in order

1. **Finish A:**
   - Apply the decisions above, test-first.
   - Update the branch from `main` and rerun every test.
   - Repeat the 15 manual checks in the note's "Manual check steps", which haven't been run since `0e1f630`.
   - Get any review I approved.
   - Then open the PR with the `pr-creator` skill. Ask me before pushing.
2. **#73:** repeat its outstanding Word checks, then prepare its PR. D builds on it.
3. **Workstreams B, C, D, E and F**, in parallel as the plan allows. Each gets one PR, a feature doc, a plan folder and unit tests.
   - **Merge order:** A, C, H, E. Rebase each onto those before it.
   - **Build D on top of #73,** and any #79 fix on top of D.
   - Give each workstream that edits `.rc` files its own range of string IDs, and keep each file's existing encoding.
4. **H** (#122, #120, #121) starts after A and C are merged.
5. **#79:** investigate for up to one day, then report.
6. **Release steps 2–9 in the plan:**
   - the version change in 8 files
   - the release notes, with their required wording
   - all four test programs on the exact commit to tag
   - the installer tests on the Office PC and the clean VM, plus Debug assertion checks
   - tagging, after my approval
   - testing the draft installer
   - `docs/release-3.0.3-verification.md`
   - publishing, after my approval

## Standing rules (from me; they apply to every agent)

- **Every bug fix starts with a failing regression test.** Fake Office/COM behind an interface, with one shared fake per interface. Run the new tests on the unfixed code and record how many fail. Then break the fix's checks one at a time (mutation testing) to show the tests catch them. Be exact about what the tests do and don't cover.
- **Never add Claude attribution** (Co-Authored-By, "Generated with" and the like) to commits, PRs, issues or comments.
- **Commit, push, open PRs, tag, publish, or change GitHub (issues, comments, labels) only when I ask.** Draft and show me first.
- **Never use Git to restore or reset files.** It could lose uncommitted work. Back up files before changing them, and restore from the backup. Never use bare `git stash`.
- **Guard every long run without polling.**
  - Use `timeout` on each build and test step.
  - Have mutation scripts stop after 3 invalid results in a row, and end `mspdbsrv` between builds, ignoring `vctip.exe`.
  - Set `MSBUILDDISABLENODEREUSE=1`.
  - For anything over about 15 minutes, start the user's watchdog script (`watchdog.sh <pid file> <results file>`) as its own background command, and wait for it to exit. Don't use full-context check-ins.
- **A fresh clone or review copy needs `Felix\Testing\lang\EngResource.dll` and `JpnResource.dll`** before its Testing `Felix.exe` runs. Without them, it stops on a modal assertion box.
- **Builds:**
  - Unit tests run in `Testing|Win32` through `tools/run-test-suites.ps1`, one process per suite. After a crash, check for failed or aborted tests and the `.debug.txt` files.
  - Use `Unicode_Release|Win32` for checks in Felix.
  - Don't build `Unicode_Debug` or run `/RegServer` unless I ask. COM registration needs admin rights, which I have to grant.
- **My settings and data:**
  - Use only new test memories and glossaries, and never open my files.
  - Before starting Felix or Office, back up `%LOCALAPPDATA%\Felix` and the `HKCU\Software\AssistantSuite` key, plus any Office keys the checks touch. Restore and compare afterwards.
  - The user's two Felix backup folders in their profile folder are **private** (they include my unsaved work). Never share, upload or commit them.
- **Starting and stopping Felix:**
  - Wait for a built Felix's main window before connecting over COM. If you connect sooner, Windows starts the installed 3.0.2 instead.
  - Never stop Felix by name; use its exact process ID and path.
  - Don't use COM `Quit` on Office.
  - Don't change my clipboard.
- **Suspected-malware comments** on #63, #64, #65 and #71: don't open their links. Ask me how to handle them.

## How to report

Keep a short status list for me, by workstream: done, in progress, blocked (and why) and waiting on me. After each milestone, give me what changed, the evidence and any decision I need to make. **Report test results exactly**, including counts, failures, skipped checks and anything not verified. Treat what subagents report as claims, and check them against the code or results before passing them on.
