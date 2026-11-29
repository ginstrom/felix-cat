# Felix 3.0.2 release (orchestrated)

## State

- **Request (user, 2026-11-29):** "Please complete all the remaining work: C (the add-in ¶ bug, #51), D (import, merge and save, including #19 and #27), E (manager windows and UI text), F (docs, including #20), G (the #28 performance investigation), and the release steps. The release steps are the version bump, release notes, QA on the clean VM, and the tag."
- **Slug:** release-3.0.2
- **Approved design:** [docs/release-3.0.2-plan.md](../release-3.0.2-plan.md) (scope and decisions approved 2026-11-29). It stands in for a design per workstream; no separate design gate.
- **Done before this run:** A (PR #53) and B (PR #58), both merged into `main` (8b33385).
- **Phase:** planning C, D, E, F in parallel. **Next:** step loops per workstream; G after the builds settle (timings).
- **Status thread:** Slack `recursive_slack` tools are not available in this session; this State is the status. Push notifications are used.

### Workstreams

| WS | Branch / worktree (`.claude/worktrees/…`) | Plan | Planner | Engineer / reviewer | State |
|---|---|---|---|---|---|
| C #51 | `fix/3.0.2-addin-paragraph` / `3.0.2-addin-para` | `docs/implementation-plans/3.0.2-addin-paragraph/` | opus | opus / opus | planning |
| D #27 #19 #36 #31 #32 | `fix/3.0.2-import-save` / `3.0.2-import-save` | `docs/implementation-plans/3.0.2-import-save/` | opus | opus (#19), sonnet others / opus | planning |
| E #30 #37 #41 | `fix/3.0.2-managers-ui` / `3.0.2-managers-ui` | `docs/implementation-plans/3.0.2-managers-ui/` | sonnet | sonnet / sonnet | planning |
| F #42 #20 (#18 stretch) | `docs/3.0.2-manual` / `3.0.2-docs` | `docs/implementation-plans/3.0.2-manual/` | sonnet | sonnet / sonnet | planning |
| G #28 | `investigate/3.0.2-perf` / `3.0.2-perf` | — (investigation) | — | opus investigator | not started |
| Release | `release/3.0.2` / `3.0.2-release` | release steps in the plan | — | — | not started |

### Coordination rules

- New string IDs: D uses 504–519, E uses 520–539 (free on `main` 8b33385). B already used 497–503.
- Engineers never push. Pushing, PRs, merging, tagging and publishing wait for the user's go-ahead.

### Open questions

- Outward-facing actions (push / PR / merge / tag / publish): asked 2026-11-29, see decision log.

### Gates

| Gate | Verdict | Head | Run ID |
|---|---|---|---|

## Decision log

| Decision | By | Alternatives | Reason |
|---|---|---|---|
| Use the approved release plan as each workstream's design; skip architecture and design phases | orchestrator | separate design per workstream | Plan already names files, fixes and tests per issue, and was approved |
| One worktree and branch per workstream, from `main` 8b33385 | orchestrator | stacked branches | Workstreams are independent; one PR each, as in the plan |
| G runs after C/D/E builds finish | orchestrator | in parallel | Parallel MSBuild runs would distort the timings |
