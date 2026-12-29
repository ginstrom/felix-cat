Check Felix 3.1.3 in the installed app and release it (ginstrom/felix-cat). Feature slug: `release-3.1.3`.

**Goal:** every acceptance check in the plan has a recorded result on an installed build, and Felix 3.1.3 is published, with my approval for each outside step.

## Start here

1. This prompt, the plan and the record are on the local branch `docs/release-3.1.3`, in the worktree `C:\felix-cat\.claude\worktrees\release-3.1.3`. The branch isn't pushed.
   - Record: `docs/features/release-3.1.3.md`. Read its State, "How to build and test", "Decision log" and "For the release session", which changes and adds to the acceptance checks and lists points for the release notes.
   - Plan: `docs/release-3.1.3-plan.md`, section "Acceptance checks (app)".
2. Run `git fetch` and check `git status` and `git log` in that worktree. If the record shows later work than this prompt, continue from the record.
3. Check that the Build run on `main` at 9bec6d5 passed: https://github.com/ginstrom/felix-cat/actions/runs/52434030357. It was still running when this was written. If it failed, find out why before anything else.
4. If `origin/main` has moved past 9bec6d5, check what changed and tell me if it affects the release.
5. Do the release work on a new branch from the current `origin/main`, in its own worktree. `docs/release-3.1.3` starts from an older commit, so bring the record, plan and prompts across.

The main checkout at `C:\felix-cat` is behind `origin/main` and has untracked files. Leave it and the other worktrees alone.

## Where things stand (2026-12-29)

- 30 issues are fixed in eight PRs, ginstrom/felix-cat#231 to #238, all merged with green CI. The issues are still open until checked in the app.
- #95 is left out under the patch rule, because fixing it would lower match scores. It is planned for 3.2.0. Check A95 is dropped; A101 stays.
- `main` at 9bec6d5 has the same files as the tested local build, apart from the English manual pages from ginstrom/felix-cat#230. That build passed: Felix 3,719 tests; add-ins Word 283, PowerPoint 185, Excel 94.

## Work

1. **App checks.** Follow the `felix-user-testing` skill, on an installed build that contains all the fixes. Put the most effort into what only unit tests or reading have covered:
   - everything in files, records, managers, interface and edit-mode
   - #139 and #137 with a real script
   - Word insertion through the installed add-in
   - setup with real Office and through the wizard
2. **Release.** Follow the `create-felix-release` skill: version, release notes, What's New, tests on the exact commit, tag, draft check, verification record, publish, issue follow-up.
3. **Behaviour I may still want changed.** I was given a list of behaviours to confirm and haven't answered it. The Decision log, "For the release session" and the PR descriptions have the details. Ask me about it once, before the release notes are final, including the Japanese Connect caption "サーバに接続" (#93).

A new bug gets a drafted issue, not a fix, unless one of the 3.1.3 fixes caused it.

## Rules

- **You may** create local branches and worktrees, commit on them, build, and run tests.
- **Ask me first** before pushing, opening or merging a PR, tagging, publishing, or changing issues, comments or labels. Show me the text first. An approval covers that one action.
- Merge with a merge commit, keep the branch, use `--match-head-commit`, and never use `--admin`.
- No Claude attribution in commits, PRs, issues or release notes.
- Never push `integration-3.1.3`.
- Never commit `qa-runs/`. Never use bare `git stash`, and don't discard uncommitted work you didn't make.
- Put a time limit on every build and test run, and use a silent watchdog for anything longer than about 15 minutes. Don't poll.
- Keep the State in `docs/features/release-3.1.3.md` current, so that a fresh session can continue from it.

## Working files (not committed)

`C:\felix-cat\.git\orchestrator\release-3.1.3\`:
- `pr/`, `reports/`, `results/`, `tools/`: PR texts, reviews, test results and scripts.
- `new-issues/`: ten drafted issues, none posted. `trados-delimiter-lists.md` is an eleventh file; don't post it, that bug is fixed.
- `comments/95.md`: a drafted comment for #95, not posted.

## Clean up after the release

- Delete the local branch `backup/3.1.3-edit-mode`.
- Ask me before removing the 3.1.3 worktrees.

Report to me when the app checks are done, when something needs a decision, and at the end.
