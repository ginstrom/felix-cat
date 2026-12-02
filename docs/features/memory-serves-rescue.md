# Feature: Memory Serves rescue

## State

- **Request:** port Memory Serves to Python 3 in a new repo (SQLite, JSON API v1, 2.x import, export, installer) and replace Felix's client with a native C++ one tested against shared contract fixtures. Design and plan approved (ginstrom/felix-cat PR #133); start at implementation. Brief: `docs/prompts/memory-serves-rescue.md` in the main checkout (untracked).
- **Slug:** `memory-serves-rescue`. **Size:** large. **Phase:** 4, implementation.
- **Docs:** design `docs/designs/memory-serves-rescue.md`; plan `docs/implementation-plans/memory-serves-rescue/index.md`; log `.../log.md`.
- **felix-cat:** worktree `.claude/worktrees/memory-serves-client`, branch `feature/memory-serves-client` from `origin/main` 781022c (no upstream set). Holds plan status updates and steps 10–12.
- **Server repo:** `C:\Users\softw\Downloads\ginstrom-felix-0eb229b09823\memory-serves` (local only until Q1 is answered and the user OKs creating/pushing).
- **Status thread:** Slack `recursive_slack` tools not available in this session; this State is the status.
- **Machine:** Python 3.12.10 at `C:\Users\softw\AppData\Local\Programs\Python\Python312\python.exe`; use `py -3.12` (bare `python` in agent shells resolves to the Store alias). Python 2.7 not installed (06 uses the VM). Inno Setup 6.7.3 already installed per-user via winget: `C:\Users\softw\AppData\Local\Programs\Inno Setup 6\ISCC.exe` (not on PATH).
- **Open questions:** none.
- **2.1.3 installer (for 13, A2):** `C:\Users\softw\Downloads\ginstrom-felix-0eb229b09823\memory-serves-2.1.3-installer\MemoryServes_Setup_2.1.3.exe`, from Wayback capture 20150329212755 of felix-cat.com/media/downloads (user OK 2026-12-02); 18,437,384 bytes; sha256 829f09de09d0c8125ce7683ef0c264f4982cf2b566947274074cada77c006b30; Authenticode Valid, CN=Ryan Ginstrom. Run only on the test VM.
- **Tiers (engineer/reviewer):** 01 sonnet/sonnet; 02 opus/opus; 03 opus/opus; 04 opus/opus; 05 opus/opus; 06 opus/opus; 07 opus/opus; 08 sonnet/sonnet; 09 sonnet/sonnet; 10 sonnet/sonnet; 11 opus/opus; 12 opus/opus; 13 sonnet; overall review opus (fable for the security/data parts if opus flags concerns).
- **Gates:** 01 clean (review runlog #19, c627e48; felix-cat e44d082). 02 clean (review runlog #51, bad2c85; fixes 0b597a2, runlog #56; felix-cat 8c0da72). 03 clean (runlog #71, #78 at 2e1d61a; felix-cat 1793a31). 04 round 1: one blocking token race, fixed in ea1ec34 (runlog #99); users.id change in progress; re-review next.
- **Next action:** step 04 engineer applies users.id AUTOINCREMENT, then opus re-review, then close-out and step 05 (opus). Carry to 05/07: login for unknown user runs verify_password on a dummy hash; rehash on (True, True) before issue.
- **Carry to 07:** gloss needs a prefilter (subscore 7.8 s per 100k terms); score scan p95 1.37 s at 100k needs the length-bucket prefilter; first match_entries build ~6 s at 100k holds _cache_lock and blocks writers. **Carry to 08:** export policy for lone-surrogate text (XML/TMX); SQL filters on source/trans must use `_enc`.

## Decision log

| Decision | By | Alternatives | Reason |
|---|---|---|---|
| Plan decisions Q1–Q6 in force as written in the plan index | user (brief) | – | Approved in PR #133 |
| Create `feature/memory-serves-client` worktree now (not at step 10) so plan status updates have a branch | orchestrator | wait until step 10 | Plan files live only in felix-cat |
| Q1: repo is `ginstrom/memory-serves` | user 2026-12-02 | arktos-ai-lab/memory-serves | plan default |
| Q2: plan default privileges (anon read/add/edit records) | user 2026-12-02 | read-only anon | 2.x office-LAN behavior |
| Step 06 2.x fixtures generated with Python 2.7 on the test VM, not the host | user 2026-12-02 | install Py2.7 on host | keep host clean |
| Inno Setup installed locally for 09 | user 2026-12-02 | CI only | build installer before repo exists |
| C3 refinement: below min_score, score() may return 0.0 instead of Felix's value | user 2026-12-02 | exact always (~25 s/100k slower) | only scores >= min_score are used |
| Schema v1: add `records_key` index on records(memory_id, source); drop the in-memory key index | user 2026-12-02 | keep in-memory index + single-Store guard | in-memory index can silently duplicate keys with two Stores; stalls and RAM cost |
| Schema v1: memories.id AUTOINCREMENT (ids never reused) | user 2026-12-02 | reuse ids as 2.x did | a stale Felix connection must not reach a different memory |
| Schema v1: users.id AUTOINCREMENT (never reused); drop the id+name token binding | user 2026-12-02 | keep binding as defence in depth; no schema change | same reason as memory ids; renaming a user shouldn't log them out |
