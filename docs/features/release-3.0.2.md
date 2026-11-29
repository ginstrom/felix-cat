# Felix 3.0.2 release (orchestrated)

## State

- **Request (user, 2026-11-29):** "Please complete all the remaining work: C (the add-in ¶ bug, #51), D (import, merge and save, including #19 and #27), E (manager windows and UI text), F (docs, including #20), G (the #28 performance investigation), and the release steps. The release steps are the version bump, release notes, QA on the clean VM, and the tag."
- **Slug:** release-3.0.2
- **Approved design:** [docs/release-3.0.2-plan.md](../release-3.0.2-plan.md) (scope and decisions approved 2026-11-29). It stands in for a design per workstream; no separate design gate.
- **Done before this run:** A (PR #53) and B (PR #58), both merged into `main` (8b33385).
- **Phase:** implementation. F merged (PR #59); C in PR #60; D at step 03 (#19); E at step 02; G investigating. **Next:** finish D/E, PRs, then one host live-QA pass (Office #51 + manager/save items) on merged main, then version bump, notes, VM QA, tag.
- **Status thread:** Slack `recursive_slack` tools are not available in this session; this State is the status. Push notifications are used.

### Workstreams

| WS | Branch / worktree (`.claude/worktrees/…`) | Plan | Planner | Engineer / reviewer | State |
|---|---|---|---|---|---|
| C #51 | `fix/3.0.2-addin-paragraph` / `3.0.2-addin-para` | `docs/implementation-plans/3.0.2-addin-paragraph/` | opus | sonnet 01, opus 02-03 / sonnet 01, opus 02-03 + overall | PR #60 open (ce7eaf1); live Office QA pending (release QA) |
| D #27 #19 #36 #31 #32 | `fix/3.0.2-import-save` / `3.0.2-import-save` | `docs/implementation-plans/3.0.2-import-save/` | opus | opus (#19), sonnet others / opus | planning |
| E #30 #37 #41 | `fix/3.0.2-managers-ui` / `3.0.2-managers-ui` | `docs/implementation-plans/3.0.2-managers-ui/` | sonnet | sonnet / sonnet | planning |
| F #42 #20 #18 | `docs/3.0.2-manual` / `3.0.2-docs` | `docs/implementation-plans/3.0.2-manual/` | sonnet | sonnet 01-02, opus 03 / sonnet, opus overall | PR #59 open (becd59f), overall review clean; merged 2026-11-29 |
| G #28 | `investigate/3.0.2-perf` / `3.0.2-perf` | — (investigation) | — | opus investigator | running |
| Release | `release/3.0.2` / `3.0.2-release` | release steps in the plan | — | — | not started |

### Coordination rules

- New string IDs: D uses 504–519, E uses 520–539 (free on `main` 8b33385). B already used 497–503.
- Engineers never push. The orchestrator pushes, opens PRs and merges (authorized; see decision log).

### Open questions

- none

### Gates

| Gate | Verdict | Head | Run ID |
|---|---|---|---|

## Decision log

| Decision | By | Alternatives | Reason |
|---|---|---|---|
| Use the approved release plan as each workstream's design; skip architecture and design phases | orchestrator | separate design per workstream | Plan already names files, fixes and tests per issue, and was approved |
| One worktree and branch per workstream, from `main` 8b33385 | orchestrator | stacked branches | Workstreams are independent; one PR each, as in the plan |
| G runs after C/D/E builds finish | orchestrator | in parallel | Parallel MSBuild runs would distort the timings |
| Push each clean workstream branch and open a ready-for-review PR with Auto-fix | user, 2026-11-29 | ask per PR | Same as PR #53/#58 |
| Orchestrator merges each PR once CI passes and internal review is clean | user, 2026-11-29 | user merges | User's choice |
| Tag v3.0.2 and publish the GitHub Release if clean-VM QA finds no new P1/P2, then close fixed issues | user, 2026-11-29 | ask with QA results first | User's choice |
| Computer use allowed for live Word/PowerPoint (#51) and VirtualBox VM QA | user, 2026-11-29 | skip / user does it | User's choice |
| Live checks for C/D/E run in one host pass on merged `main` before the release build, not per PR | orchestrator | per-PR live QA | One desktop, computer use can't run in parallel; defects get follow-up PRs before the tag |
| Attribution trailers dropped from commits/PRs from 2026-11-29 mid-run | system instruction | — | Harness instruction change |
| Replace all ~40 MessageBeep calls with log output (branch `fix/3.0.2-no-beeps`); they made unit-test runs ding the user's PC | user, 2026-11-29 | test-only no-op macro | User's choice; beeps carried little information |
| Leave WTL's own MessageBeep calls | user, 2026-11-29 | stdafx shim | Third-party; rare paths |
| Add status-bar text where a removed beep was the only feedback (Edit Mode Find/Replace, Memory Manager dialog, empty glossary Save As, insert symbol); add-in toggles stay log-only | user, 2026-11-29 | log only, follow-up issue | User's choice |
| #66 (second Felix instance) filed, not in 3.0.2 | user, 2026-11-29 | — | — |
| D adds: Open dialog #43 assertion, Manager Remove #31 path, close-time save stops on failed write or foreign-format cancel | orchestrator | 3.0.3 | Same data-loss class as D's issues, found in review |
