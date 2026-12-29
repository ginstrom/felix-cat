Build the bug fixes for Felix 3.1.3 (ginstrom/felix-cat). Feature slug: `release-3.1.3`.

**Goal:** all eight fix branches in the approved plan are built test-first, reviewed, and tested together on a local integration branch, with a PR ready for each. Merging and releasing come later, in another session.

## Start here

1. The plan is `C:\felix-cat\.claude\worktrees\release-3.1.2\docs\release-3.1.3-plan.md`. It is **uncommitted**, and so is this prompt (`docs\prompts\release-3.1.3-fixes.md` in the same worktree). That worktree is on an old, merged branch, so don't build there.
2. Run `git fetch`. Create a worktree `.claude/worktrees/release-3.1.3` on a new branch `docs/release-3.1.3` from `origin/main`. Copy both files into it, check that the copies match, and commit them. From then on, use those copies.
3. The plan was written against d14d7da. If `origin/main` has moved, check what changed and tell me if it affects the plan.
4. Keep the State in `docs/features/release-3.1.3.md` on that branch: status of each branch and issue, decisions, test results, and the exact next action. A fresh session must be able to continue from it.

The main checkout at `C:\felix-cat` is behind `origin/main` and has untracked files. Leave it and the other worktrees alone.

## What is already decided

- **The scope is approved:** the 31 issues in the plan. Don't write an architecture brief or a feature design, and don't ask me to approve the scope again. Read each issue on GitHub, comments included, before briefing its fix.
- **#65 is included.**
- **#218:** leave imported glossaries out of the load history.
- **#204:** fix import only. Export doesn't change.
- **The patch rule applies** (`docs/release-3.0.3-plan.md`, "What counts as a patch change"). If a fix turns out to need changed scores, defaults, file formats or COM error codes, stop that fix and ask me.

The causes in the plan come from reading the code and the issues. Nothing was reproduced for it, so treat them as leads.

## Work

Give each branch in the plan's Work table its own worktree from `origin/main`, using the branch name in the table.

1. **First:** `fix/3.1.3-files` and `fix/3.1.3-records`.
2. **Next:** `fix/3.1.3-managers`, then `fix/3.1.3-interface`, then `fix/3.1.3-scripting`. They change the same files as each other and as the first two. Compare them with the finished branches as you go, so conflicts show up early.
3. **Any time:** `fix/3.1.3-edit-mode`, `fix/3.1.3-word`, `fix/3.1.3-setup`.

Work on at most two branches at once, and run only one full build at a time.

**Settle these before writing the fix:**

- **#95:** trace where the hyphen is lost, and what sentences already saved from Word contain. If fixing it would lower their score, leave it out and tell me.
- **#142 and #164:** find the cause.
- **#175:** try to reproduce it. If you can't, leave it out and draft a closing comment.

**For every fix:**

- Write the regression test first and see it fail because of the bug. A compile error, or a test that isn't in the project, doesn't count.
- Test the code that makes the decision, not only a helper. Reuse the existing interfaces and shared fakes.
- If no failing test can be written for a fix marked **Code**, leave it out and tell me. Dialog layout, setup and similar parts need a recorded failing check on 3.1.2 instead.
- `FelixJPN.rc` is in code page 932 and some other source files are UTF-16. Keep each file's encoding and line endings. Never write the `.rc` files with a tool that saves as UTF-8.
- One commit per issue where practical, with the issue number in the message.

**When a branch is done:** run the test programs it affects (all Felix suites with `tools/run-test-suites.ps1`; `Test_WordAssist`, `Test_PPT` and `Test_Excel` in `Debug|x64` if it changes `common/` or an add-in). Then have a separate reviewer run `code-quality-review` on it, and fix what it finds. The baseline at 3.1.2 plus #228 is 411 Felix suites, 3,476 tests and 2 expected failures. The #139 fix should remove both expected failures.

**When all eight are done:** merge them into a local branch `integration-3.1.3`, in the plan's merge order, do a clean build and run all four test programs. Never push that branch.

## Rules

- **You may** create local branches and worktrees, commit on them, build, and run tests.
- **Ask me first** before pushing, opening or merging a PR, or changing issues, comments or labels. Show me the text first. An approval covers that one action.
- No Claude attribution in commits, PRs or issues.
- No outside status thread. The State file and your messages to me are enough.
- Never commit `qa-runs/`. Never use bare `git stash`, and don't discard uncommitted work you didn't make.
- Put a time limit on every build and test run, and use a silent watchdog for anything longer than about 15 minutes. Don't poll.
- Follow the `felix-user-testing` skill for any check in the running app. The plan's full acceptance checks need the installed build, so they belong to the release session. For this session, limit app checks to what a fix needs, such as reproducing a bug.
- A new bug gets a drafted issue, not a fix, unless one of these fixes caused it.

## Done when

- Each of the 31 issues is fixed with evidence, or left out with a reason I have agreed to.
- The integration branch builds cleanly and all four test programs pass, with counts recorded.
- Every branch has been reviewed, and a PR description is drafted for each.
- The State lists what still has only manual checks, any changes to the plan's acceptance checks, and the next action: push and open the PRs on my go, then the app checks and the release with `create-felix-release`.

Report to me when the first two branches are done, when something needs a decision, and at the end.
