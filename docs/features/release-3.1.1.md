# Felix 3.1.1 release (feature record)

## State

- **Request:** take Felix 3.1.1 end to end, baseline v3.1.0, with the release skill's approval gates. Scope questions delegated to the orchestrator on 2026-12-21.
- **Phase:** published 2026-12-22 as [v3.1.1](https://github.com/ginstrom/felix-cat/releases/tag/v3.1.1), tag on 38b8546 (merge of #206). The six fix PRs (#197 to #202) are all in it. Results: `docs/release-3.1.1-verification.md`.
- **Branch:** `release/3.1.1-final` from `main` f10c796 (worktree `release-3.1.1-final`).
- **Evidence:** `qa-runs/3.1.1-release/` (not committed); app-check log `phase2-log.md`.
- **Open questions:** the unreproduced Word crash on closing a document (gap G4), and PowerPoint's first Lookup and Get doing nothing right after a background start (gap G10).
- **Next action:** issue follow-ups on the user's go (#94, #14, #189). #123 stays open for its app checks.

## Decision log

| Decision | By | Alternatives | Reason |
|---|---|---|---|
| Fixes are developed in separate worktrees and merged into `release/3.1.1` | orchestrator | one branch, serial | Four independent fixes in different files; parallel work |
| Engineers don't commit; commits wait for the user's approval | orchestrator, per release skill | commit per step | Release skill: ask before every commit |
| Load Preferences may show the existing save prompt | user (scope text) | load without closing | User asked that Cancel keep collections and changes |
| Scope widened to everything on `main` plus PRs #197-#202 | orchestrator (delegated by the user) | 3.1.1 as first planned | Those fixes were ready and tested together; a second patch release would repeat the release checks |
| PRs merged into `main` one at a time, not via `release/3.1.1` | user | merge the local release branch | Each PR was reviewed and tested on its own |
