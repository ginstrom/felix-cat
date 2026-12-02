# Feature: Memory Serves rescue

## State

- **Request:** port Memory Serves to Python 3 in a new repo (SQLite, JSON API v1, 2.x import, export, installer) and replace Felix's client with a native C++ one tested against shared contract fixtures. Design and plan approved (ginstrom/felix-cat PR #133); start at implementation. Brief: `docs/prompts/memory-serves-rescue.md` in the main checkout (untracked).
- **Slug:** `memory-serves-rescue`. **Size:** large. **Phase:** 4, implementation.
- **Docs:** design `docs/designs/memory-serves-rescue.md`; plan `docs/implementation-plans/memory-serves-rescue/index.md`; log `.../log.md`.
- **felix-cat:** worktree `.claude/worktrees/memory-serves-client`, branch `feature/memory-serves-client` from `origin/main` 781022c (no upstream set). Holds plan status updates and steps 10–12.
- **Server repo:** `C:\Users\softw\Downloads\ginstrom-felix-0eb229b09823\memory-serves` (local only until Q1 is answered and the user OKs creating/pushing).
- **Status thread:** Slack `recursive_slack` tools not available in this session; this State is the status.
- **Machine:** Python 3.12.10 at `C:\Users\softw\AppData\Local\Programs\Python\Python312\python.exe`; use `py -3.12` (bare `python` in agent shells resolves to the Store alias). Python 2.7 and Inno Setup not installed.
- **Open questions:** does the user have `MemoryServes_Setup_2.1.3.exe` (blocks 13's real A2; else simulate); who installs Inno Setup locally (user, or OK for orchestrator via winget/choco) — blocks 09 local build.
- **Tiers (engineer/reviewer):** 01 sonnet/sonnet; 02 opus/opus; 03 opus/opus; 04 opus/opus; 05 opus/opus; 06 opus/opus; 07 opus/opus; 08 sonnet/sonnet; 09 sonnet/sonnet; 10 sonnet/sonnet; 11 opus/opus; 12 opus/opus; 13 sonnet; overall review opus (fable for the security/data parts if opus flags concerns).
- **Gates:** step 01 engineer done (server 26d16f8..c627e48, felix-cat 2b84a3f, 8512646); review running.
- **Next action:** step 01 review; then step 02 (opus).

## Decision log

| Decision | By | Alternatives | Reason |
|---|---|---|---|
| Plan decisions Q1–Q6 in force as written in the plan index | user (brief) | – | Approved in PR #133 |
| Create `feature/memory-serves-client` worktree now (not at step 10) so plan status updates have a branch | orchestrator | wait until step 10 | Plan files live only in felix-cat |
| Q1: repo is `ginstrom/memory-serves` | user 2026-12-02 | arktos-ai-lab/memory-serves | plan default |
| Q2: plan default privileges (anon read/add/edit records) | user 2026-12-02 | read-only anon | 2.x office-LAN behavior |
| Step 06 2.x fixtures generated with Python 2.7 on the test VM, not the host | user 2026-12-02 | install Py2.7 on host | keep host clean |
| Inno Setup installed locally for 09 | user 2026-12-02 | CI only | build installer before repo exists |
