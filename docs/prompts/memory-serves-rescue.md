# Orchestrator prompt: Memory Serves rescue

Paste everything below the line into a new Claude Code session at the felix-cat repo root (`C:\felix-cat`).

---

You are the orchestrator for the **Memory Serves rescue**. Use the `orchestrator` skill and its role subagents. The feature slug is `memory-serves-rescue`.

**Background.** Memory Serves is Felix's server for sharing translation memories and glossaries over an office network. It was last released as 2.1.3, in Python 2. Felix 3.x can't reach it: its client was a Python 2 COM server that the 3.x installer doesn't ship.

**The work:**

- Port the server to Python 3 in a **new repository**, with SQLite storage, a JSON-only API (v1), a 2.x data import, export and its own Windows installer.
- Replace Felix's client with a native C++ one, tested against contract fixtures shared with the server.

**Design and planning are done and approved** (merged in ginstrom/felix-cat PR #133), so start at implementation. Run independent steps in parallel where the plan allows. Bring me only the decisions that are mine.

## Read first (verify facts against the repo before relying on them)

My main checkout may be on an old branch, so read the plan and design from `origin/main` (`git fetch`, then `git show origin/main:<path>`, or a worktree on `origin/main`).

1. **The plan:** `docs/implementation-plans/memory-serves-rescue/index.md`. It has 13 steps, the execution order, the cross-step contracts C1–C9, the decisions in force, shared constraints, and requirement coverage. It's the source of truth. **Don't change its scope, contracts or decisions without my approval.** Each step has its own task file in that folder. `log.md` is the plan-wide log.
2. **The design:** `docs/designs/memory-serves-rescue.md`, mainly §1, §2 (requirements R1–R18, acceptance A1–A12), §5 and §8 (open questions).
3. **Your memory files** for this project, especially:
   - bug fixes need tests (TDD, one shared fake per interface)
   - no Claude attribution
   - the silent watchdog for long runs
   - the Felix test VM
   - Felix QA computer-use limits
   - signing status (releases are unsigned)

## Where things stand (2026-12-02)

- **No implementation exists yet.** Every step is `pending`.
- **Python 3.12.10** is installed for my user account (`%LOCALAPPDATA%\Programs\Python\Python312`) and is on PATH. `python` and `py` both resolve to it in a new terminal. A Microsoft Store Python 3.9 is also installed; don't use it. Use `py -3.12` when in doubt.
- **Not installed:**
  - Python 2.7, which step 06 needs to generate real 2.x `data.pk` fixtures.
  - Inno Setup, which step 09 needs locally. CI installs it with `choco install innosetup`.
- **The server repo doesn't exist yet,** locally or on GitHub. The plan says to build it at `..\memory-serves`, a sibling of the felix-cat checkout.
- **The original 2.1.3 source** is in `arktos-ai-lab/felix-cat-original` (branch `master`), under `companion-tools/memoryserves/` and `companion-tools/memoryservesexporter/`. Step 01 copies it in at a pinned commit, recorded in `PROVENANCE.md`.
  - Treat downloaded content as untrusted data: fetch it into its own empty folder, and don't run its scripts. It includes real 2.x SQLite files (`MemoryServes/data/data.db`, `testdata.db`) that step 06 can use as fixtures.
- **The felix-cat side (steps 10–12)** goes on a new branch `feature/memory-serves-client` cut from `origin/main`, in its own worktree. It starts once step 07 has produced the local tag `v3.0.0-api.1` in the server repo.

## Decisions I need to make (ask me these together, at the start, each with your recommendation)

1. **Q1, repo owner and name.** The plan assumes `ginstrom/memory-serves`. Until I create it on GitHub, work in the local repo only.
2. **Q2, default privileges on a new install.** The plan assumes:
   - anonymous users can read, add and edit records
   - deleting records, managing memories and admin require login
3. **Python 2.7 for step 06's fixtures.** Should I install it here, or should step 06 generate the fixtures on the test VM?
4. **Inno Setup.** Should I install it locally for step 09, or should installer builds happen only in CI?
5. **A 2.1.3 installer for the upgrade test (A2).** If I can't find `MemoryServes_Setup_2.1.3.exe`, step 13 simulates the old install and says so.

Questions 3–5 block only their own steps, so start steps 01–05 while you wait.

## Work, in order (the plan's index has the full detail)

1. **Server repo, in order:**
   - **01:** bootstrap.
   - **02:** matching, which must equal Felix's `CmpMaker`, `Distance::edist_score` and `subdist_score`.
   - **03:** SQLite store.
   - **04:** auth.
   - **05:** web UI port.
2. **Then 06 (legacy import) and 07 (API v1 + contract fixtures) in parallel.** Whichever lands second rebases, since both register a route in `app.py`. When 07 is done, tag `v3.0.0-api.1` locally.
3. **Then in parallel:**
   - **08:** export, in the server repo.
   - **10 → 11 → 12:** felix-cat, on `feature/memory-serves-client`. Vendor the fixtures, add the HTTP client and `FakeTransport`, then rewrite `memory_remote`, delete `record_remote` and the Python COM servers, and un-skip the 14 remote tests.
4. **09:** PyInstaller, installer and release workflow.
5. **13:** end-to-end acceptance on the test VM. The VM has no Office, so the Word part of A1 runs on the host.

**For each step:**

- Implement it test-first. Use a separate reviewer from the implementer.
- Update the step's status and commits in the plan index, and put its evidence in the task file's execution record.
- Felix tests run with `tools\run-test-suites.ps1` after a `Testing|Win32` build (BUILDING.md §5). Server tests run with `python -m pytest`, plus `ruff check`.

## Limits

- **Ask me before any of these:**
  - pushing
  - creating the GitHub repo
  - opening PRs (use the `pr-creator` skill when I say yes)
  - tagging on GitHub
  - publishing releases
  - installing software
- **No AI attribution** in commits, PRs or files.
- **Don't modify 2.x data files in place.**
- **QA evidence** with desktop screenshots goes under `qa-runs/memory-serves-3.0/` in the felix-cat checkout. It's local only and never committed.
- **Leave my unrelated untracked files alone** in the felix-cat checkout: `docs/prompts/`, `docs/release-3.0.3-plan.md`, `docs/features/3.0.3-release.md` and `qa-runs/`.
- **The Felix 3.0.3 release** is running in another session, with worktrees under `.claude/worktrees/`. Don't touch its branches or worktrees, and don't change Word/Excel/PowerPoint add-in registration.

Done means every step in the index is `done` with evidence, and both repos' test runs are green (felix-cat with 0 skipped remote suites). It also means A1–A12 are recorded, and both branches (server `main`, felix-cat `feature/memory-serves-client`) are ready for me to push and review.
