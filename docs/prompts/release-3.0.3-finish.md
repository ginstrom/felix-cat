Finish the Felix 3.0.3 release (ginstrom/felix-cat).

## Read first
- `docs/release-3.0.3-plan.md`: scope, decisions, workstream G's #79 section, the release steps and the exit criteria. Scope and decisions change only with my approval.
- `docs/features/3.0.3-release.md`: the release State. Keep it current as you work. It is untracked, so back it up before each edit and edit it with a script that checks the text it replaces is unique.
- `docs/prompts/release-3.0.3-remaining-work.md`: older open questions, such as whether #123 needs a test on the released 3.0.2.
- The feature docs on main (`docs/features/3.0.3-*.md`): test counts, app checks and known issues for each workstream. Use them for the release notes and the verification record.

## Where things stand (2026-12-06)
- **All eight workstreams are merged.** `origin/main` is f3ce9bd. The PRs are:
  - A #138
  - #73 #146
  - F #147
  - B #148
  - C #149
  - H #151
  - E #152
  - D #153
- **The main checkout is still on the old branch `fix/3.0.2-search-replace`.** Its untracked files are `docs/features/3.0.3-release.md`, `docs/release-3.0.3-plan.md`, `docs/prompts/` and `qa-runs/`. Do the release work in a new worktree or branch from `origin/main`, and don't touch those untracked files except the State.
- **Issues filed for problems left out of 3.0.3:** #139–#144, #150, and #154–#158. The release notes must list #124 and #150 as known issues, and #123 too if it isn't fixed. #77, #80, #94 and #28 are partial fixes; the notes describe what's left of each.
- **Office add-ins:** they are registered to D's Release DLLs, under `.claude/worktrees/3.0.3-addin-text`. The registrations from before are exported in `qa-runs/3.0.3-addin-text/app-checks-s44/office-reg-before/`. Changing them needs an elevated `regsvr32`, which only I can run. Ask me when it's needed, and give me a `Start-Process regsvr32 -Verb RunAs -Wait -ArgumentList '"<dll>"'` command.
- **A docs correction for D:** `docs/features/3.0.3-addin-text.md` says Word's Reflect Trans Edits failed in s44 "whatever the history setting" because "Felix.WordInterface isn't registered". That's wrong:
  - "Felix.WordInterface" is only text in Word's error messages.
  - The missing class is `FelixTransHistory.Word` (#14).
  - The history-off step changed the registry while Word was running, so the add-in probably still had history on.
  - Correct the doc in a docs commit with the release work, and treat Reflect with history off as unchecked.

## What's left, in order
1. **#79 investigation** (PowerPoint Review Mode fails with 0x800A01A8 after the first window is closed). Up to one day, as in plan section G.
   - Include a fix only if it's small, stays within the add-in's menu and toolbar code, and works in both languages. Otherwise record the findings and move #79 to a later release. It doesn't hold up 3.0.3.
   - Any fix goes in its own branch from main, test-first, with mutation testing, an app check, and a PR on my go.
2. **#123 decision:** record whether workstream A's work and tests are enough, or whether the plan's test on the released 3.0.2 is still needed. If #123 isn't fixed, shipping without it needs my approval before publishing.
3. **Release steps 2–9** from the plan:
   - 2: the version bump in the eight files.
   - 3: the release notes in `setup/release-notes-3.0.3.md`. Follow the plan's rules: don't say record IDs never change.
   - 4: all four test programs on the exact commit to be tagged. CI builds only Felix.
   - 5: test a CI installer from that commit:
     - On the Office PC, upgrade from 3.0.2 and run the Office checks.
     - On the clean VM, install, run Felix and uninstall.
     - Repeat each fixed issue's steps, the Debug checks and the 3.0.2 regression checks.
   - 6: tag `v3.0.3` only after my approval.
   - 7: test the draft release's exact installer (SHA-256 and attestation) before publishing.
   - 8: record every result, including failed, partial and skipped checks, in `docs/release-3.0.3-verification.md`.
   - 9: publish, check that 3.0.2's update checker offers 3.0.3, and close only the issues that are completely fixed. Comment on the partly fixed ones.
   - Releases are unsigned (SignPath declined). The winget submission stays on hold.

## My standing rules
- **GitHub:** commit, push, open PRs, tag, publish, or change GitHub (issues, comments, labels) only when I ask. Draft and show me first.
- **Attribution:** never add Claude attribution to commits, PRs, issues or posts.
- **Git:** never use Git to restore or reset files. Never use bare `git stash`.
- **Bug fixes:** test-first, with a failing regression test, then mutation testing. Fake Office and COM behind an interface, with one shared fake per interface. Be exact about what the tests cover.
- **qa-runs:** never commit `qa-runs/`.
- **App checks:**
  - Use only new test memories and glossaries, and never open my files.
  - Before starting Felix or Office, back up `%LOCALAPPDATA%\Felix`, the `HKCU\Software\AssistantSuite` key, and any Office keys the checks touch. Restore and compare afterwards.
  - Never stop Felix by name: use its exact process ID and path.
  - Don't use COM `Quit` on Office. Don't change my clipboard.
  - Run keyboard shortcuts from the main session, never from a subagent.
  - The NVIDIA overlay owns Alt+Z on this PC.
  - Take screenshots on the "LG HDR 4K" display.
- **Builds:** don't build `Unicode_Debug` or run `/RegServer` unless I ask. COM registration needs admin rights, which I have to grant.
- **Private folders:** The user's two Felix backup folders in their profile folder are private. Never share, upload or commit them.
- **Malware comments:** on #63, #64, #65 and #71, don't open the links in the suspected-malware comments.
- **Waiting on CI:** use one background `gh pr checks <n> --watch`, and merge with `--match-head-commit` on the commit that was checked.

Start by reading the State and the plan. Then tell me your plan for #79 and the next release step before you begin.
