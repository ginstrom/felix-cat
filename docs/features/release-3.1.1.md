# Felix 3.1.1 release (feature record)

## State

- **Request:** take Felix 3.1.1 end to end, baseline v3.1.0, with the release skill's approval gates. Scope questions delegated to the orchestrator on 2026-12-21.
- **Phase:** release (version, notes, tests on the commit to tag). All six PRs (#199, #200, #197, #198, #201, #202) merged into `main` on 2026-12-22, ending at f10c796; `main`'s files match the integration branch that passed the app checks.
- **Branch:** `release/3.1.1-final` from `main` f10c796 (worktree `release-3.1.1-final`).
- **Evidence:** `qa-runs/3.1.1-release/` (not committed); app-check log `phase2-log.md`.
- **Open questions:** issues to file for bugs found in testing (TMX export renames the memory; import language box; Trados RTF emoji); the unreproduced Word crash on closing a document.
- **Next action:** commit version and notes; run the four test programs on that commit; CI installer checks; tag on the user's go.

## Decision log

| Decision | By | Alternatives | Reason |
|---|---|---|---|
| Fixes are developed in separate worktrees and merged into `release/3.1.1` | orchestrator | one branch, serial | Four independent fixes in different files; parallel work |
| Engineers don't commit; commits wait for the user's approval | orchestrator, per release skill | commit per step | Release skill: ask before every commit |
| Load Preferences may show the existing save prompt | user (scope text) | load without closing | User asked that Cancel keep collections and changes |
| Scope widened to everything on `main` plus PRs #197-#202 | orchestrator (delegated by the user) | 3.1.1 as first planned | Those fixes were ready and tested together; a second patch release would repeat the release checks |
| PRs merged into `main` one at a time, not via `release/3.1.1` | user | merge the local release branch | Each PR was reviewed and tested on its own |
