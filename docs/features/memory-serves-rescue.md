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
- **Carry to 07:** gloss needs a prefilter (subscore 7.8 s per 100k terms); score scan p95 1.37 s at 100k needs the length-bucket prefilter; first match_entries build ~6 s at 100k holds _cache_lock and blocks writers. **Carry to 08:** export policy for lone-surrogate text (XML/TMX); SQL filters on source/trans must use `_enc`.
- **Gates (05+):** 04 clean (runlog #93, #106 at f7800f0; felix-cat 5d9855a). 05 done: clean r2 (runlog #137 at dc64df0); jQuery close-out 830ea53 (#142, #144; felix-cat c7d9a56), smoke check passed. **Carry to 09:** build a wheel to confirm package-data; `memoryserves.js` clipboard `.catch`.
- **Server worktrees (created, unused yet):** `..\memory-serves-06` branch `ms-06-legacy-import`, `..\memory-serves-07` branch `ms-07-api-v1`, both at dc64df0. Each needs its own `.venv`. After clean review: rebase onto main, fast-forward main; second to land rebases (both touch app.py route registration).
- **In flight (2026-12-04):** three engineers started together: 05 jQuery close-out (finished, see Gates) (sonnet; mechanical download + smoke, so one tier below 05's opus) on memory-serves main; 06 non-VM work (opus) in memory-serves-06, told to stop before the VM; 07 full step (opus) in memory-serves-07. During this parallel run the orchestrator alone edits plan `index.md` and `log.md`; engineers commit only their own task file in felix-cat, by name. If a resumed session finds no live agents, check each worktree's commits and task-file execution record, then brief reviewers (06/07 opus) on the committed ranges.
- **06 status (2026-12-04):** non-VM work `908882f`..`495b4f3` (#156, #159; felix-cat 51b41e1). Review r1 (opus, #160/#162/#163): changes needed — B1 remote-retry guard untested, B2 7 files LF→CRLF; plus N1 non-LegacyImportError escapes, N2 swap not failure-safe, N3 Host-header check for loopback trust, N4 summary log, N6 mbcs data_folder. Same engineer fixing (round 1 fixes in progress). VM run after review is clean (user 2026-12-04). VM to-do is in the 06 execution record.
- **Maintainer decisions 2026-12-04:** retry/import from loopback or logged-in site_admin; Py2 str read as bytes then decoded; data_folder = new store folder; add a summary repair-count log entry; seed id sequence past 2.x next_id; first start also checks %LOCALAPPDATA%\MemoryServes\data; add memory-serves `.gitattributes` (eol=lf, legacy/** -text).
- **07 status (2026-12-04):** `a722efa`..`b4065ca` on ms-07-api-v1 (#161 1346 passed, #164 ruff; felix-cat bb3b101); all five carried items done; search p95 63 ms at 100k. Opus review r1 running. Tag `v3.0.0-api.1` goes on the landed commit after the 06/07 rebase. 07 left a `STEP 06 HOOK` in api_v1.dispatch (API keeps JSON 500, not 503).
- **Next action (resume here, superseded by In flight above):** (1) resume a step 05 engineer to download jQuery 3.7.1, jQuery UI 1.13.3 + base theme CSS/images from code.jquery.com (user OK 2026-12-02) into static/ at the paths the templates expect, record SHA-256s, smoke-check widgets in the browser pane, then close 05 (log line, done). (2) In parallel start 06 (opus) in memory-serves-06: all non-VM work first, then report back before touching the VM. (3) Start 07 (opus) in memory-serves-07; carry: gloss/search prefilter, cache-lock stall, login-timing, rehash. Engineers sharing the felix-cat worktree must stage files by name.
- **VM for 06 (user OK 2026-12-02):** download python-2.7.18.amd64.msi from python.org into C:\VMs\FelixTest\share, install inside the VM only; VM is powered off at snapshot "Clean Windows 11" and the user must sign in once after start. Restore the snapshot afterwards. **Carry to 09:** Mako compiled-module dir must not be in a shared temp folder; document edit-onto-existing-key behaviour.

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
| Vendor jQuery 3.7.1 / UI 1.13.3 downloaded from code.jquery.com | user 2026-12-02 | leave widgets broken | plan requires vendored jQuery |
| Install Python 2.7.18 on the FelixTest VM only, for 06 pickle fixtures | user 2026-12-02 | hand-built Py3 imitation pickles | faithful 2.x fixtures |
