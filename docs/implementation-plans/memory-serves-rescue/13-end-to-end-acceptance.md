# Step 13: End-to-end acceptance and Felix manual pages

Plan: [index.md](index.md) · Design: [../../designs/memory-serves-rescue.md](../../designs/memory-serves-rescue.md) (§2 acceptance criteria, §4 behavior, §6.2 phase P6, §8 Q3)

## Objective

Prove the rescued system works on real installs. Install Memory Serves 3.0 from the step 09 installer and connect a Felix built from step 12. Run the end-to-end acceptance criteria and record the evidence under `qa-runs/memory-serves-3.0/`. Update Felix's manual so the Connect page describes Memory Serves 3.0, and add a "Sharing memories" page that links to the server's releases.

This step adds no product code. If a scenario fails, record it as a defect with a reproduction and stop. The fix belongs in the step that owns the code (03–09 server, 11–12 Felix), with a failing regression test first, and this step is re-run afterwards.

## Requirements and context (restated)

**Acceptance criteria this step runs by hand on real installs** (design §2). The others are covered by automated tests in earlier steps; here only their evidence is collected:

| # | Scenario | Run here? |
|---|---|---|
| A1 | On a clean Windows 11 VM: install Memory Serves 3.0, create an admin, create a memory, copy its connection string, connect from Felix 3.x, translate a Word paragraph, register the translation, then see the record in the web UI with the correct `created_by`. | **Yes** |
| A2 | On a VM with 2.1.3 and a populated `data.pk`, install 3.0 over it. Every memory, record and user is present with matching counts. Old users can log in, and their hash is now scrypt. `data.pk` is byte-identical to before. | **Yes** (real upgrade; step 06 covers it in automation) |
| A3 | A Felix that remembered `http://host:8765/api/mems/3/` before the upgrade reconnects at startup without user action. | **Yes** |
| A4 | Restart the server while Felix is connected with remembered credentials. The next lookup succeeds after one transparent re-login. | **Yes** |
| A5 | Stop the server and look up a segment. There are no remote matches and no dialog, and the error is in Felix's log. Edit a remote record: Felix says the change wasn't saved. | **Yes** |
| A6 | Kill the server right after an add; the record is there after restart. | Spot check on the VM (automated in 03) |
| A7 | `<script>alert(1)</script><b>bold</b>` shows the script as text and the bold as bold. | Spot check in the VM browser (automated in 05) |
| A8 | `GET /api/mems/1/` returns 410 with a JSON body pointing to `/api/v1/`. | Spot check with `curl` (automated in 07) |
| A9 | Download a memory as Felix XML and open it in Felix: same record count and text. The same with TMX. | **Yes** |
| A10 | Golden scoring vectors pass in both suites. | Evidence only: link the step 02 and step 10 runs |
| A11 | Felix's test run reports 0 skipped remote tests on a machine without Python. | Evidence only: link step 12's run (the VM has no Python, so it can also be re-run there if a Testing build is copied in) |
| A12 | Tag `v3.0.0` produces a draft release with the installer and `SHA256SUMS.txt`. | Evidence only, after the maintainer pushes and tags (a maintainer action) |

**Requirements touched:** R11 (installer: start-at-login and firewall options; upgrades 2.1.3 in place without touching its data), plus the end-to-end side of R1–R18. Q3 (assumed yes): Felix's manual links to the Memory Serves releases page.

**Behavior to check against** (design §4):

- A new install starts in the tray and opens `http://localhost:8765/`. With no users it shows the welcome page, which creates the first admin. The memories page shows `http://<host-ip>:8765/api/v1/memories/<id>` with a copy button.
- The upgrade banner text is copied from C8: `Imported {memories} memories, {glossaries} glossaries, {records} records and {users} users from Memory Serves 2.x on {date}. The original files were not changed.`
- Connect dialog error messages (design §4.3):
  - Unreachable host: "Could not reach Memory Serves at <host:port>."
  - 2.x server: "This server is Memory Serves 2.x or older. Felix 3 needs Memory Serves 3.0 or later."
  - 401: "The user name or password is wrong."
  - 403: "This user can't read that memory."
  - 404: "There is no memory with ID <id> on this server."

### Contracts used (copied from the index, unchanged)

**C5 (excerpt).** Base `http://<host>:<port>/api/v1`; default port 8765. `/api/<anything else>` and `/jsonapi/<anything>` return 410 `gone` with the message `Memory Serves 3 uses /api/v1/. Update Felix to 3.1 or later.` Errors are `{"error":{"code":"<code>","message":"<text>"}}`, never HTML. **401 semantics:** any authenticated request whose token is unknown or expired gets 401 `unauthenticated` (fixture `unauthenticated-bad-token`), and so does `POST /login` with bad credentials (`login-bad`). A client that holds credentials logs in again once and retries after a 401 from any path except `/login`.

**C7 (excerpt).** `parse_connection_string` accepts `http://h:p/api/v1/memories/<id>[/]`, `http://h:p/api/mems/<id>[/]`, `http://h:p/jsonapi/mems/<id>[/]`, and the same without a scheme; `https://` is rejected.

**C8.** `memoryserves.legacy_import.run(data_folder: Path, store_path: Path) -> ImportReport | None`:
- Returns None if there's no legacy data.
- Otherwise it writes `store_path.with_suffix(".db.importing")` and renames it on success. On failure it raises `LegacyImportError` and leaves `store_path` absent.
- `ImportReport(source: Literal["data.pk","data.db"], memories: int, glossaries: int, records: int, users: int, imported_at: datetime)` is stored as the setting `legacy_import_report` = `{"source","memories","glossaries","records","users","imported_at"}`.

Hook: `memoryserves.app.run_legacy_import_if_needed(data_folder: Path, store_path: Path) -> ImportReport | None`. 05 creates it as a stub that returns None, marked `# STEP 06`, and 06 fills it in.

Import-failed mode: if the hook raises `LegacyImportError`, the app starts without a store. Every web page shows the error with a **Retry import** button (admin), the API behaves as in C5, and `GET /info` still works.

First start = `store_path` absent. The banner text is `Imported {memories} memories, {glossaries} glossaries, {records} records and {users} users from Memory Serves 2.x on {date}. The original files were not changed.` The CLI is `memoryserves-cli import-legacy <data_folder> [--db <path>]`.

**C9.**
- Data folder: `%ProgramData%\MemoryServes\data` (2.x's default); the store is `memoryserves.db` there.
- Logs: `%ProgramData%\MemoryServes\logs\memoryserves.log`.
- Executables: `memoryserves.exe` (windowed tray app) and `memoryserves-cli.exe` (console: `serve`, `import-legacy`, `reset-admin`, `export`).
- Installer: `packaging\Output\MemoryServes-Setup-<version>.exe` plus `SHA256SUMS.txt` (`<lowercase sha256><two spaces><name>`, LF line endings).

### Shared constraints that apply here

- **No pushing, tagging, releases, repo creation, or GitHub settings changes** unless the maintainer says so in the executing brief. A12 evidence waits for the maintainer's tag. No AI attribution in commits or files.
- **Tests first.** A defect found here is reported, not fixed in this step. Its fix (in the owning step) starts with a failing regression test.
- **Machine state.** Python and Inno Setup aren't installed on the host. This step needs neither: it consumes built artifacts (step 09's installer, step 12's Felix build).
- **Long commands** (MSBuild, VM boots, installer runs): run them in the background or with a generous timeout, and read only the tail.
- **Leave unrelated files alone** (`docs/prompts/`, `docs/release-3.0.3-plan.md`, other `qa-runs/` folders, uncommitted files that aren't yours).

## Dependencies and prerequisites

- **Step 09 (done):** `packaging\Output\MemoryServes-Setup-3.0.0.exe` and `SHA256SUMS.txt` in the server repo (`..\memory-serves`). Verify the hash before copying it to the VM.
- **Step 12 (done):** the felix-cat branch `feature/memory-serves-client` builds a `Unicode_Release|Win32` Felix and a Felix installer (`tools/build-installer.ps1`, see BUILDING.md) containing the native client.
- **Step 06 (done):** the committed 2.x fixtures under the server repo's `fixtures/legacy/` (a `data.pk` with Japanese text, both memtypes, MD5 users and naive datetimes). They seed A2 if no real 2.1.3 data is at hand.
- **Test VM** (from the user's memory note *felix-test-vm*):
  - VirtualBox VM "FelixTest", Windows 11, no Office. Snapshot "Clean Windows 11"; restoring it needs the maintainer to sign in.
  - Read-only share `share` (`C:\VMs\FelixTest\share`). Writable share `results` (`C:\VMs\FelixTest\results`) is added with `--transient`, so re-add it after every restore or start.
  - Drive it from the host with `VBoxManage controlvm FelixTest screenshotpng|keyboardputscancode|keyboardputstring`. Type one character at a time with 400–500 ms gaps.
  - Mouse: `.claude/skills/felix-user-testing/scripts/Invoke-VMMouse.ps1 -X -Y -Action Click|...`
  - The host hypervisor must stay off (`hypervisorlaunchtype off`) for VirtualBox to run.
- **Host-side computer use** (user memory note *felix-qa-computer-use-limits*):
  - Probe one harmless `key` (Escape) before deciding shortcut cases need a hand run.
  - Start Felix with `Start-Process`, not `open_application`, which spawns a second Felix. Check for a leftover Felix first.
  - Open a menu and click its item in the same `computer_batch`.
  - Wait for Felix's main window before any COM connection.
  - Kill (don't COM-`Quit()`) test Office instances.
- **Networking.** The VM uses NAT by default, so the host can't reach its port 8765. Either:
  - add a NAT port forward (`VBoxManage controlvm FelixTest natpf1 "ms,tcp,,8765,,8765"`), which is reachable from the host as `http://127.0.0.1:8765/...`, or
  - run both Memory Serves and Felix inside the VM, which is preferred for A1–A5.

  Use the host only for the Word part of A1 (next item).
- **Blockers / open points:**
  1. **Word.** A1 says "translate a Word paragraph", but the VM has no Office. Do A1's Felix steps on the VM (lookup and register in Felix's own windows), and do the Word step on the host. The host has Word; use the step 12 Felix build, connected through the NAT port forward to the VM's server. Record which part ran where.
  2. **A 2.1.3 install for A2.** The archive has `MemoryServes.iss` but no built 2.1.3 installer, and building one needs py2exe and Python 2. Ask the maintainer whether they have `MemoryServes_Setup_2.1.3.exe`. Otherwise simulate the upgrade state and say so in the evidence:
     - copy the step 06 `data.pk` fixture to `%ProgramData%\MemoryServes\data\`
     - create `C:\Program Files\MemoryServes\` with placeholder files named after 2.1.3's py2exe outputs (`library.zip`, `python27.dll`, `w9xpopen.exe`, one `.pyd`)
     - register an uninstall key with the AppId "Memory Serves"

     A simulated run proves the import and the `[InstallDelete]` cleanup, but not coexistence with a real 2.1.3 uninstaller.
  3. **A12** needs `ginstrom/memory-serves` to exist and be tagged by the maintainer.

## Scope and implementation guidance

### Paths

- **New:** `qa-runs/memory-serves-3.0/` (felix-cat). It holds `README.md` (the run sheet: environment, builds and their hashes, the A1–A12 table with PASS/FAIL/NOT RUN and links), and per-scenario folders `a1/` … `a12/` with screenshots, log excerpts and command outputs.
- **Inspected, to be edited:** `docs/manual/en/memwindow/connect.html` and `docs/manual/en/glosswindow/connect.html` (hand-maintained HTML; there is no Sphinx source in the tree).
- **New:** `docs/manual/en/sharing-memories.html`, linked from both Connect pages and from the manual's table of contents (follow how other pages appear in `docs/manual/en/index.html` and the sidebar).
- The Japanese manual has no Connect page (`docs/manual/jp/memwindow/` lacks `connect.html`). Don't add one here; note it in the run sheet as a follow-up, consistent with the 3.0.x documentation issues #85–#87.

### Scenario procedure (each result goes into the run sheet)

1. **Fresh install (A1, part of R11).**
   - Restore "Clean Windows 11" and re-add `results`. Copy both installers to `share`.
   - Install Memory Serves with both tasks ticked. Record:
     - the Startup shortcut
     - `netsh advfirewall firewall show rule name="Memory Serves"`: private profile only, TCP 8765
     - that the tray icon is running
     - that the browser opens the welcome page
   - Create the admin and a memory, and copy its connection string (check the `/api/v1/memories/<id>` form).
   - Install Felix, then File › Connect, paste, OK. Register a translation (VM, in Felix), then do the Word paragraph on the host (blocker 1).
   - In the web UI, check the record and its `created_by`.
2. **Upgrade (A2, A3).**
   - Restore the snapshot and set up 2.1.3 (real or simulated, per blocker 2). Record SHA-256 of `data.pk` before.
   - Set up a Felix whose history and Credential Manager entry hold `http://<vm>:8765/api/mems/<id>/`. Use a Felix 3.0.x install with the old connection saved through the Connect dialog, then upgrade Felix to the step 12 build. Felix 3.0.x can't connect, but it still saves the history entry; confirm this or write the history entry with the prefs editor and say which.
   - Install Memory Serves 3.0 over 2.1.3. Record:
     - the banner text
     - counts matching the fixture
     - an old user logging in, and the users table's `password_hash` starting with `scrypt$` afterwards (`memoryserves-cli`, or SQLite opened read-only)
     - SHA-256 of `data.pk` after (must be identical)
     - the py2exe files gone from `{app}`
     - the data folder intact
   - Start Felix and confirm the remote memory reconnects with no dialog (A3).
3. **Restart and outage (A4, A5).**
   - Restart A4: with Felix connected using remembered credentials, quit Memory Serves from the tray and start it again. The next lookup returns matches, and Felix's log shows one re-login.
   - Outage A5: stop the server and look up a segment. Expect no remote matches, no modal dialog, and an error in Felix's log (record the log path and line). Edit a remote record: Felix says the change wasn't saved.
4. **Spot checks (A6, A7, A8).**
   - A6: kill `memoryserves.exe` in Task Manager right after an add, restart, and the record is present.
   - A7: add the XSS record via the web UI and screenshot the browse and view pages.
   - A8: `curl -i http://127.0.0.1:8765/api/mems/1/` gives 410, a JSON body, and the C5 message.
5. **Export (A9).** Download a memory as Felix XML and as TMX from the web UI, and also via `GET /memories/{id}/export`. Open both in Felix; the record count and spot-checked text (including Japanese) match the web UI.
6. **Evidence-only rows (A10–A12).** Link the commits and runs from steps 02, 10, 12 and 09/the maintainer's release.

### Manual pages

- **Connect pages.**
  - Replace "The current Felix installer does not include it" with: Memory Serves 3.0 or later is a separate download (link to `https://github.com/ginstrom/memory-serves/releases`).
  - Show the connection string form `http://<server>:8765/api/v1/memories/<id>`, and say that 2.x strings (`.../api/mems/<id>/`) still work.
  - Note that Felix 3.1 can't connect to Memory Serves 2.x.
  - Keep the Login required / Remember credentials text.
- **`sharing-memories.html`.** What Memory Serves is, and that one machine runs it for the office. Install steps, including the SmartScreen note in the same words the README uses for unsigned Felix releases. Firewall and port. Upgrading from 2.x (automatic import, originals untouched, rollback via export). That it uses plain HTTP, so run it on trusted networks only (design §6.3). The link to releases.
- Don't touch the "What's New" page; release notes are outside this plan.

### Exclusions

No product code changes. No Japanese manual pages. No pushing, tagging or publishing; the run sheet records what waits on the maintainer.

## Verification

- Run sheet `qa-runs/memory-serves-3.0/README.md` lists every A1–A12 row with PASS / FAIL / NOT RUN (with reason) and links to evidence that exists in the folder.
- Installer integrity: the SHA-256 of the installer copied to the VM matches `SHA256SUMS.txt` (record both).
- Manual: open the three pages in a browser (the built-in browser on `file:///` paths is fine). Check that every link resolves (relative links, plus the releases URL) and that the pages reflow at 200% zoom, as issue #87 asks of the refreshed manual. Record a screenshot of each.
- Any FAIL row names the owning step and the regression test that step must add.

## Completion criteria

- [ ] A1–A5 and A9 run on real installs and are PASS, or FAIL with a filed defect against the owning step.
- [ ] A6–A8 spot checks are recorded, and A10–A12 evidence is linked or marked waiting on the maintainer.
- [ ] Blockers 1–2 are resolved or the workaround used is stated in the run sheet.
- [ ] Both Connect pages are updated and `sharing-memories.html` is added and linked. The link check passes.
- [ ] Results are committed in felix-cat on `feature/memory-serves-client` (or the branch the brief names), with no attribution lines.
- [ ] index.md status for 13 is updated with commits, and a summary line (pass counts, open defects) is added to [log.md](log.md).

## Execution record

### Phase 1 (no VM), engineer, 2026-12-05

Status: **Phase 1 done; the VM phase (A1-A9, spot checks, must-checks) has not run.**

- **Felix build:** `tools\build-installer.ps1 -Unsigned -NoRegister` at `00061c4`, runlog #105 (exit 0, 10m19s). `setup\Output\Felix_Setup_3.0.2.exe`, 28,829,923 bytes, SHA-256 `eb959f06f2992e799fd880e59aef3de5ce7ed6caeea44e04d0982ee8c86dc1a1`. Version 3.0.2 because `FelixSetup.iss` is not bumped.
- **Memory Serves installer:** step 09 did not ask for a rebuild. `MemoryServes-Setup-3.0.0.exe` from `memory-serves-09\packaging\Output` hashes to `2d184852...607e`, equal to its `SHA256SUMS.txt`.
- **Manual:** both Connect pages updated; new `docs/manual/en/sharing-memories.html`, linked from both, `index.html` and the sidebar of 66 other English pages. Commit `2d05dfb`. Not yet opened in a browser (VM phase).
- **Run sheet and VM script:** `qa-runs/memory-serves-3.0/` (git-ignored folder, added with `git add -f`), commit `a43d9f0`.
- **Artifacts** in `C:\VMs\FelixTest\share\ms13\` with hashes in `SHA256-ms13.txt`.
- No pushes, tags or releases; `index.md` and `log.md` untouched (orchestrator).

### Phase 2 (VM), engineer, 2026-12-05

Status: **Part 1 (clean install) and Part 2 (2.1.3 upgrade) run on the VM; the F-B recheck waits for the final Felix build. Full results, evidence and reproductions: `qa-runs/memory-serves-3.0/README.md` (git-ignored; `git add -f`).**

- **Passed:** A1 (A1c Word step deferred), A2, A3, A4, A5, A6, A7 (browse page), A8, A9; must-checks glossary root `<memory>`, DST-off times, system proxy, 32-bit installer mode, F3 (confirmed), F2, one uninstall entry, rollback to 2.1.3. A10 and A11 are evidence-only, A12 waits for the maintainer.
- **A2 detail:** the importer read the 2.1.3 default data folder `%LOCALAPPDATA%\MemoryServes\data` (the fixture's `prefs.pickle` names a missing `data_folder`); banner and counts 2 memories, 1 glossary, 5 records, 3 users match the fixture; `data.pk` and `prefs.pickle` SHA-256 identical after the upgrade.
- **Candidate defects, not fixed:** F-C (step 09: Restart Manager cannot close the running server or tray app; GUI upgrade errors with "DeleteFile failed; code 5", silent upgrade exits 5, silent uninstall leaves the running app's files); F-D (step 09: about 30 py2exe files such as `python27.dll` and `*.pyd` stay in the app folder after the upgrade); F-B (step 12: Search Memory window; being fixed on the host, recheck pending a new build). F2: the old desktop shortcut shows a blank icon but still works.
- **Decisions recorded:** F-A firewall rule stays private-only and gets documented (separate docs change, step 09 and the manual); N-1 `created_by` stays Felix's user name.
- **Observations:** Felix 3.0.2 saves no history entry or credential on a failed connect (seeded by hand for A3); A3 reconnect needs the "load previous memories on startup" preference, off by default; 2.1.3 binds to the machine IP, not localhost, and keeps its data in `%LOCALAPPDATA%`.
- **Commits:** `5367693`, `4ff782e`, `c9026ed`, `a5ea178` and the Part 2 results commit that follows this entry. No pushes, tags or releases.

### Recheck session (VM), engineer, 2026-12-06

Run with the 09fix installer (`ms-09-vm-fixes` 31a868a) and the fb2 Felix. Full table, evidence and driver: `qa-runs/memory-serves-3.0/README.md` ("Recheck session"; git-ignored, `git add -f`), `evidence/recheck/`.

- **Passed:** F-D and F3 path (GUI upgrade over a running 2.1.3: no close error, program folder holds only 3.0 files and `unins000.*`, both 2.1.3 data folders byte-identical); F-C upgrades over a running 3.0 (`/SILENT`, `/VERYSILENT`, elevated start: exit 0, files replaced, `Bus EXITED` in the log); F-C silent uninstall while running; F3 after the upgrade (`settings.cfg` same hash with `max_matches=25`, no `.2x-backup`, data kept); F3 with no `settings.cfg` (`%LOCALAPPDATA%\MemoryServes` never created, no backup); F-D custom folder (own `media\`, `templates\`, `notes.txt` survive install and uninstall); F-B (Search Memory "line" and "registered" 2 of 2, concordance POSTs in the server log, again after a graceful-exit reconnect); F-A (wizard text, private-only rule, `installing.html` in the VM browser, `sharing-memories.html` from the share).
- **New observations, nothing fixed:**
  - A 3.0 whose tray icon is off (the imported 2.x preference `show_systray_icon` was off in the fixture) or one started with `memoryserves-cli serve` has no tray window, so setup ends it with `taskkill /F`; the log has no shutdown lines. With the icon on the shutdown is clean. Intended in the `.iss`, but worth a line in the manual.
  - Reinstalling 2.1.3 after uninstalling 3.0 replaces the kept `settings.cfg` with the 2.1.3 default (`max_matches` 25 back to 20). The manual and `sharing-memories.html` say only that `settings.cfg` is kept by the uninstaller.
  - 3.0's compiled templates stay in `%LOCALAPPDATA%\MemoryServes\templates-3.0.0` after an uninstall (the manual says they can be deleted); the 2.1.3 uninstaller leaves `MPR.dll`; `modules\*.pyo` made by 2.1.3 at run time stay.
  - Felix writes `loaded_history` only on a graceful exit; a killed Felix does not reconnect at the next start.
  - The Windows Firewall prompts for `memoryserves-cli.exe serve` on a Public network (F-A again).
- **Not completed:** `memoryserves-cli serve` running during setup (stopped at the firewall prompt, maintainer-only). **Not run:** unresponsive tray, forced-kill failure, uninstall by another admin.
- Driver and evidence only; no product code changed. The VM was powered off and restored to "Clean Windows 11".


### Review recheck (VM), engineer, 2026-12-06

Run with `MemoryServes-Setup-3.0.0-review.exe` (`ms-09-vm-fixes` 8cff882) and the fb2 Felix. Full table, evidence and driver: `qa-runs/memory-serves-3.0/README.md` ("Review recheck session"; git-ignored, `git add -f`), `evidence/review-recheck/`.

- **Passed:** upgrade (2.x folders byte-identical, import 2/1/5/3, data in `%ProgramData%\Memory Serves 3`, `%ProgramData%\MemoryServes` never created, templates in `%LOCALAPPDATA%\Memory Serves 3`); anon site_admin banner (shown on home and admin when granted, gone with the home-page note when removed; the fixture's anon has no site_admin, so it was granted first); Host check (localhost, 127.0.0.1, 10.0.2.15, FELIX load; a foreign Host gets 400; from the host the Host is 127.0.0.1:8765 and accepted, but only with the VM profile set to Private, F-A); fb2 Felix connects and searches by IP and by computer name; token revocation (old token 401 on `/api/v1/memories` after the password change); uninstall and rollback (`%ProgramData%\MemoryServes` absent, `settings.cfg` kept with `max_matches=25`, reinstalled 2.1.3 resets it to 20 and the copy-back restores 25, 2.1.3 web UI lists the fixture memories and glossary).
- **Rollback check used a variant `prefs.pickle`, and why.** The fixture's own `prefs.pickle` names a `data_folder` that does not exist in the VM, so 2.1.3 started with it shows the Welcome page and no data regardless of the data files. The recheck therefore used `fixtures/v2-realfolder/prefs.pickle`, the same file with `data_folder` pointing at the real `%LOCALAPPDATA%\MemoryServes\data`. It was in place for the whole run (unchanged hash). The check proves the 2.x data survived untouched and 2.1.3 reads it once pointed at it; it does not exercise the fixture's original prefs, which cannot show data in 2.1.3 on this VM either way.
- **Observations, nothing fixed:** `/api/v1/info` is public and ignores a bad token (not a revocation probe); with anon site_admin the home page shows the red banner plus an extra sentence on the import banner; the manual's rollback text says the `modules` folder is removed, but run-time `.pyo` files made by 2.1.3 stay; 2.1.3 raises a firewall prompt again after a reinstall (cancelled).
- **Not done:** the installed manual was not opened in the VM browser (3.0 was already uninstalled when item 7 came; the source `installing.rst` of the build was compared instead).
- Driver and evidence only; no product code changed.
