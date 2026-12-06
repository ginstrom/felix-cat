# Memory Serves 3.0 end-to-end acceptance (step 13)

Run sheet for [step 13](../../docs/implementation-plans/memory-serves-rescue/13-end-to-end-acceptance.md).
The VM procedure is [VM-TEST-SCRIPT.md](VM-TEST-SCRIPT.md). Status: **Phase 1 done (builds, manual pages, script, artifacts); the VM phase has not run.**

## Environment and artifacts

| Item | Value |
|---|---|
| felix-cat | branch `feature/memory-serves-client`, built from `00061c4` (runlog state `00061c43640b`) |
| Server repo | `memory-serves` main `897262c` is the source of the installer below. Main has since moved to `2fd0ac8` (release workflow only; no product change) |
| Felix build | `tools\build-installer.ps1 -Unsigned -NoRegister`, runlog #105, exit 0, 10m19s: `Unicode_Release\|Win32` Felix plus x64 add-ins |
| VM | VirtualBox "FelixTest", snapshot "Clean Windows 11"; maintainer signs in after each restore |

All files are copied to `C:\VMs\FelixTest\share\ms13\` (the VM sees `\\VBOXSVR\share\ms13\`); the hashes below are also in `SHA256-ms13.txt` there.

| File | Bytes | SHA-256 |
|---|---|---|
| `Felix_Setup_3.0.2-ms13build.exe` (step 12 Felix, unsigned, from `setup\Output\Felix_Setup_3.0.2.exe`) | 28,829,923 | `eb959f06f2992e799fd880e59aef3de5ce7ed6caeea44e04d0982ee8c86dc1a1` |
| `MemoryServes-Setup-3.0.0.exe` (step 09, built from server `897262c`, not rebuilt) | 17,049,088 | `2d184852679d39c5dabf35fb74cbdf9521d1b8512d42a9c5ee2a60a765bd607e`, equal to the line in `SHA256SUMS.txt` |
| `MemoryServes_Setup_2.1.3.exe` (Wayback capture 20150329212755; Authenticode valid, CN=Ryan Ginstrom) | 18,437,384 | `829f09de09d0c8125ce7683ef0c264f4982cf2b566947274074cada77c006b30`, as recorded in the feature record |
| `fixtures\v2-pickle\data.pk` (server commit `6bb882c`) | 3,462 | `74a966875d16cb3102c86272d7075440a7e15ba4b7218bf7e5117252baac26a7` |
| `fixtures\v2-pickle\prefs.pickle` | 759 | `60fb1fc3d18c586d098a887c86a3e1a379fedc48e6a393e6aaf4308f1dece2da` |
| `ms13-inventory.ps1` (also in [scripts/](scripts/)) | | `2aa90340006b1b97ba97d61cdff2655668e0fc7fd3e0bf876058bf9ad2783db4` |

Also on the share from earlier runs: `Felix_Setup_3.0.1.exe`, `Felix_Setup_3.0.2.exe` (released builds, used for the "old Felix" history in A3).
The Felix build is version 3.0.2 because `setup\FelixSetup.iss` has not been bumped; it contains the native client.

## Acceptance table

| # | Scenario | Result | Evidence |
|---|---|---|---|
| A1 | Clean install, admin, memory, connect from Felix, register, `created_by` (Word paragraph on the host) | PASS (A1c Word step deferred by the maintainer); see findings F-A, F-B | `evidence/a1-*` |
| A2 | Real 2.1.3 upgrade: counts, scrypt, `data.pk` byte-identical | PASS (counts 2/1/5/3, hashes identical); defects F-C, F-D | `evidence/part2/` (see Phase 2 results) |
| A3 | Felix reconnects at startup to a remembered `api/mems/<id>/` | PASS, needs "load previous memories on startup" on (default off) | `evidence/part2/a3-*` |
| A4 | Server restart: one transparent re-login | PASS: 401, one `POST /login` 200, concordance succeeded (restart by kill and explorer, not tray Quit) | `evidence/a4-*` |
| A5 | Server stopped: no matches, no dialog, error in log; edit says not saved | PASS; note N-3 on the wording | `evidence/a5-*` |
| A6 | Kill after add, record survives | PASS | `evidence/a6*.log` |
| A7 | XSS record shows script as text, bold as bold | PASS on the browse page (view page not captured) | `evidence/a7-browse.png` |
| A8 | `GET /api/mems/1/` returns 410 JSON | PASS (also `/jsonapi/mems/1/`) | `evidence/a8-curl.txt` |
| A9 | Felix XML and TMX export open in Felix | PASS: .ftm loaded 5 records, .tmx loaded 6 (Japanese text not yet compared with the web UI) | `evidence/a9*` |
| A10 | Golden scoring vectors pass in both suites | Evidence only, not yet linked | step 02 record (server) and step 10 record (`docs/implementation-plans/memory-serves-rescue/10-felix-contract-vendoring.md`) |
| A11 | 0 skipped remote tests without Python | Evidence only | step 12 record: full run 315 suites, 2603 cases, 0 skipped (runlog #87, #100) |
| A12 | Tag `v3.0.0` makes a draft release with the installer and `SHA256SUMS.txt` | PASS 2026-12-06: run 47588639503, draft release with installer (sha256 6a9d760a…6658, matches SHA256SUMS.txt) and attestation verified | `evidence/a12/` |

Must-checks carried from earlier steps (results in the next section; the upgrade-path ones still wait for part 2): one uninstall entry after upgrade; uninstalling 3.0 and 2.1.3's `settings.cfg` (F3); Restart Manager closing a running tray app; the old desktop shortcut's icon (F2); system proxy; glossary export root `<memory>`; a record with a real LF in Felix; DST-off times in an Eastern zone; the 32-bit installer mode matching 2.1.3's location.

## Manual pages (Phase 1, done)

- `docs/manual/en/memwindow/connect.html` and `docs/manual/en/glosswindow/connect.html`: Memory Serves 3.0 or later is a separate download (link to the releases page), the `/api/v1/memories/<id>` string form with 2.x strings still working, Felix 3.1 cannot connect to a 2.x server; Login required / Remember credentials kept.
- New `docs/manual/en/sharing-memories.html` ("15. Sharing Memories"): what Memory Serves is, install steps with the SmartScreen wording from the README, firewall and port, upgrading from 2.x, plain HTTP, releases link. Linked from both Connect pages, `index.html` (body and sidebar) and the sidebar of every other English page (66 pages).
- Not done, per the task file: Japanese manual (it has no Connect page; follow-up with 3.0.x documentation issues #85-#87), and the "What's New" page.
- Still to do in the VM phase: check the three pages in a browser (links, 200% zoom) and keep a screenshot of each.

## Phase 2 results so far (VM, Part 1: clean install)

Must-checks run on the clean-install VM:

| Check | Result | Evidence |
|---|---|---|
| Glossary export root `<memory>` | PASS: `gloss.fgloss` root `<memory>`, `<is_memory>false</is_memory>`, 3 records; opens in the Glossary window ("Loaded 3 records") | `evidence/a9/`, `evidence/a9b*` |
| Record with a real LF in Felix | Concordance finds it; Felix shows it on one line (LF becomes a space in the HTML view). Exported file has no CRLF. Product question N-4 | `evidence/lf-felix-concordance.png` |
| DST-off times in an Eastern zone | PASS. Memory "MS13 DST" created 2026-07-01T12:00:00Z. Zone Eastern, "Adjust for daylight saving time automatically" Off: Memory Manager shows 07:00:00. Toggle On: 08:00:00. | `evidence/dst-off-memmgr-0700.png`, `dst-on-memmgr-0800.png`, `dst-off-setting.png` |
| System proxy (dead proxy 127.0.0.1:9, WinHTTP and WinINET) | PASS: Felix still connected by IP ("Connected to [MS13 EN-JA]"); proxy removed afterwards | `evidence/proxy-felix-connected.png`, `px-state.txt`, `px-state-after.txt` |
| 32-bit installer mode | PASS: installs to `C:\Program Files (x86)\MemoryServes`, one uninstall entry under `WOW6432Node` | `evidence/a1-*`, `inventory.txt` |

Findings and observations (not fixed; for the maintainer to triage):

- F-A (candidate defect, step 09 installer/docs): the installer adds a private-profile-only inbound rule for TCP 8765, but a default Windows network is Public. On first run Windows Firewall prompted for `memoryserves.exe`; the maintainer clicked Allow, which created Public-profile program rules (TCP and UDP). On a Public network other machines are blocked until someone approves that prompt. By design private-only, but the manual page and installer text should say so, or the rule should include Public. Evidence: `evidence/a1-firewall-prompt.png`, `a1-firewall-rules-after-allow.txt`, `a1-netprofile.txt`. Public-vs-Private reachability not yet tested.
- F-B (candidate defect, step 12, Felix): the Felix "Search Memory" window returns "No Matches" for words that exist (for example "line", "registered") and the server receives no request. Concordance from the menu works. `memory_remote::perform_search` handles only `m_source` and `m_trans`; root cause unconfirmed. Reproduce: connect to MS13 EN-JA, open Search Memory, search a word from a record. Needs a failing regression test first.
- N-1 (product question): `created_by` of a record registered from Felix is the Felix-configured user (`felix-pc`), not the logged-in Memory Serves user (`ms13admin`).
- N-2: startup of the server opens Edge; "Log Out" and "Quit" nav links render crammed together; Felix logs "File does not exist" errors at startup on a fresh install.
- N-3: write failure with the server down says "Check your username and password" for an unreachable server (existing wording accepted by the maintainer).
- N-4: LF inside a record is collapsed to a space in Felix's HTML view and not written as CRLF on export.
- N-5: a TMX exported straight to the VirtualBox shared folder was locked (error 32) when Felix reopened it; the same file exported to a local folder opened fine. Treated as a share artifact.
- `scripts/ms13-inventory.ps1` was fixed during the run (hashes files with shared read, fixed uninstall-entry loop); the artifacts table now carries the fixed script's hash.

Not yet run: A2, A3, F2, F3, Restart Manager, silent-install defaults, rollback to 2.1.3 (part 2, needs a snapshot restore and sign-in); the manual pages in the VM browser.

Maintainer decisions after part 1:
- F-A: decided: document. The firewall rule stays private-only; the fix is a separate docs change (step 09 and the manual), not part of step 13.
- N-1: decided: keep Felix's user name as `created_by`, matching 2.x. A1 passes as recorded.
- F-B: the step 12 engineer is fixing it test-first on the host. Do not rerun the Search Memory check until a new Felix build is supplied.

## Part 2 build-up (VM, 2.1.3 state and Felix 3.0.x)

State built on a restored "Clean Windows 11" snapshot (evidence in `evidence/part2/`):

- 2.1.3 (`MemoryServes_Setup_2.1.3.exe`, sha256 `829f09de...6b30`, silent) installs to `C:\Program Files (x86)\MemoryServes\` and writes one key, `HKLM\SOFTWARE\WOW6432Node\...\Uninstall\Memory Serves_is1`, version 2.1.3. 32-bit mode confirmed: same folder and key view as 3.0.
- 2.1.3 keeps its data in `%LOCALAPPDATA%\MemoryServes` (`data\data.db`, `settings.cfg`, `modules\`, logs), not `%ProgramData%`. `C:\ProgramData\MemoryServes` does not exist before 3.0.
- 2.1.3 creates `C:\Users\felix-pc\Desktop\Memory Serves.lnk` (per user; target `MemoryServes.exe`, icon `...\media\MemoryServes.ico`) and Start menu entries (Memory Serves, Memory Importer, Clear Users, Uninstall).
- 2.1.3 binds to the machine IP (`10.0.2.15:8765`), not `localhost`.
- Windows Firewall prompted for the 2.1.3 server on first run; the maintainer clicked Cancel (`a2-firewall-prompt-2.1.3.png`).
- Fixture `v2-pickle` (`data.pk`, `prefs.pickle`) copied over 2.1.3's data folder after stopping it; sha256 identical to the share copy (`p2d.log`): data.pk `74a96687...26a7`, prefs.pickle `60fb1fc3...e2da`. 2.1.3 then showed its "Welcome, create admin" page rather than the fixture's memories. Likely cause: the fixture's `prefs.pickle` names a `data_folder` that does not exist (fixtures README), so 2.1.3 loads from there. The upgrade check is the importer reading the files, so this is recorded, not a defect.
- `settings.cfg` edited to `max_matches=25` (was 20) so F3 can tell whether it survives; copy at `evidence/part2/settings.cfg.2.1.3`, sha256 `f41cd084...4f41`. Inventory label `a2-before-upgrade` is in `evidence/inventory.txt`. 2.1.3 is left running.
- 2b: Felix 3.0.2 (released): File > Connect with `http://10.0.2.15:8765/api/mems/1/` fails with "COM Exception ... Invalid class string 0x800401F3" (expected, no Python COM); screenshot `a3-felix302-connect-com-error.png`. 3.0.2 saves neither a history entry nor a credential on a failed connect (`felix302-prefs.fprefx` has an empty `loaded_remote_mems`; the credential is written only after a successful connect). So the history entry, the saved-credential record and the vault entry were seeded by hand (`p2e.log`; vault target is the connection string, user `admin`). Seeded, not produced by Felix.
- Felix upgrade to the step 12 build (`Felix_Setup_3.0.2-ms13build.exe`): history entry, prefs credential and vault entry all survived (`after-felix-upgrade.txt`).

## Phase 2 results (VM, Part 2: 2.1.3 upgrade path, finished)

Evidence is in `evidence/part2/`. Upgrade was run through the visible wizard.

**A2 PASS (with defects F-C, F-D).**
- Banner on first start of 3.0: "Imported 2 memories, 1 glossaries, 5 records and 3 users from Memory Serves 2.x on 2026-12-05. The original files were not changed." Counts match the fixture (`a2-import-banner.png`, `p2f.log`).
- Which folder the importer read: the fixture's `prefs.pickle` names a `data_folder` that does not exist, and the log does not name the source folder. 2.1.3's data folder is `%LOCALAPPDATA%\MemoryServes\data`, holding `data.pk` (the fixture, 3462 bytes), `prefs.pickle` and a schema-only `data.db` (11264 bytes, no rows). The 2/1/5/3 counts can only have come from `data.pk`, so the importer read `%LOCALAPPDATA%\MemoryServes\data` (the default folder, `data.pk` winning over `data.db`) and fell back from the missing `data_folder`. Log lines: `WARNING memoryserves.legacy_import Legacy import: user 'guest' has the unknown role 'superuser'; imported as 'user'`, then `INFO memoryserves.app Imported ...`, then `Memory Serves 3.0.0 listening on 0.0.0.0:8765 (data folder C:\ProgramData\MemoryServes\data)`.
- `data.pk` and `prefs.pickle` SHA-256 identical before and after (`74a96687...26a7`, `60fb1fc3...e2da`), and `settings.cfg` unchanged (`f41cd084...4f41`) after the upgrade.
- One uninstall entry (`WOW6432Node ... Memory Serves_is1`, version 3.0.0), same install folder.
- Logins with the fixture passwords: admin, taro and guest each 200; a wrong password 401 (`p2g-output.txt`). Hash prefix: the main database file still holds the 3 `md5$` hashes until the WAL is checkpointed, and the WAL holds `scrypt$` records after the logins (`before logins: md5=3 scrypt=0`; after: wal scrypt>0). I did not read the hashes out row by row, so "scrypt after login" is shown at file level only.
- py2exe files removed from the app folder: `library.zip`, `w9xpopen.exe`, `ClearUsers.exe`, `MemoryImporter.exe`, `media\`, `templates\`, `modules\`, `msversion.txt`.
- **F-D (candidate defect, step 09 installer):** about 30 py2exe files are left in the app folder after the upgrade: `python27.dll`, `*.pyd` (lxml, sqlalchemy, win32*, `_ssl`, ...), `MSVCP90.dll`, `MSVCR90.DLL`, `wx*30u_*.dll`, `sqlite3.dll`, `gdiplus.dll`, `pywintypes27.dll` and a `MemoryServes.exe.log`. The must-check expected `*.pyd` and `python27.dll` gone. They are removed by uninstalling 3.0 (the uninstall log is merged), but not by the upgrade (`a2-after-upgrade` in `inventory.txt`, `p2f.log`). Fix: `[InstallDelete]` entries for the 2.x files.
- The 3.0 install wizard (visible) offered two tasks, both ticked by default: start with Windows, and the Private-profile firewall rule for TCP 8765 (`a2-wizard-tasks.png`); no folder page on an upgrade; finish page offers "Launch Memory Serves" ticked. No SmartScreen or security warning appeared for an installer started from the share; no firewall prompt appeared after the upgrade (the rule is Private only, `a2-firewall-after.txt`).

**F-C (candidate defect, step 09 installer): Restart Manager cannot close the running Memory Serves server or tray app.**
- Upgrade over running 2.1.3 (GUI): the close-applications page listed "Server for networked access to Felix memories" with "Automatically close the applications" selected (`a2-restart-manager-page.png`). On Next: "Setup was unable to automatically close all applications" (Try again / Ignore / Cancel; Try again repeated it, `a2-restart-manager-cannot-close.png`). Ignore led to "DeleteFile failed; code 5. Access is denied." on `C:\Program Files (x86)\MemoryServes\memoryserves.exe` (`a2-replace-exe-access-denied.png`). I then killed 2.1.3 by hand and Try again completed the install.
- Silent installer (`/SILENT /SUPPRESSMSGBOXES`) over a running 3.0: RestartManager found "Memory Serves (tray app)" and could use it, then "Defaulting to Abort for suppressed message box", installer exit code 5, 3.0 still running (`a2-reinstall-over-running-3.0.log`, `p2j.log`).
- Silent uninstall of 3.0 while it was running: exit 0, but the server kept running and `memoryserves.exe` plus `_internal\` were left in the app folder (`p2i.log`).
- Caveat: the server was started from an elevated command prompt (2.1.3 by hand, 3.0 by the wizard's launch step). I did not repeat this with a non-elevated app started from the Start menu or by logon.

**F2 (old desktop shortcut icon):** the per-user `Memory Serves.lnk` made by 2.1.3 shows a blank white-page icon after the upgrade (its icon `...\media\MemoryServes.ico` was removed), but double-clicking it still works: it opened the browser at the running 3.0 (`a2-desktop-shortcut-blank-icon.png`, `a2-desktop-shortcut-doubleclick.png`). Candidate for a docs or installer note (recreate the shortcut with `IconFilename` of the new exe).

**F3 CONFIRMED:** uninstalling 3.0 after an upgrade over 2.1.3 removes 2.1.3's files too. `%LOCALAPPDATA%\MemoryServes\settings.cfg` is gone (edited `max_matches=25` lost), along with `media\`, `modules\`, the licence files and `msversion.txt`. Kept: `data\data.pk`, `prefs.pickle`, `data.db`, the logs and `templates-3.0.0\`. `%ProgramData%\MemoryServes` (3.0's data) is kept. The firewall rule and the shortcuts were removed (`p2i.log`).

**Rollback to 2.1.3: PASS.** Reinstalling 2.1.3 over the leftovers exits 0, one uninstall entry (2.1.3), starts and answers HTTP 200 on `10.0.2.15:8765`. `data.pk` and `prefs.pickle` hashes are still the fixture's. `settings.cfg` is back to the defaults (`max_matches=20`). Edits made under 3.0 are not in it, as documented (`p2k.log`).

**A3 PASS, with a precondition.** With the step 12 Felix and a remembered `http://10.0.2.15:8765/api/mems/1/` (history entry, saved credential and vault entry, all seeded because 3.0.2 does not write them on a failed connect) Felix reconnected at startup with no dialog and no error in the log ("Loading remote from history: ..."), the window title read "Memory [日本語 TM]" and Memory Manager listed "日本語 TM" with size 3 (`a3-felix-reconnected-title.png`, `a3b-felix.log`).
- Precondition: it only reconnects when the preference "load previous memories on startup" is on. It defaults to off in a fresh install (`load_prev_mem_on_startup=false`); the first start with it off did not reconnect. I turned it on by editing the prefs file (`p2h.log`). Segment lookup was not repeated here (F-B recheck is waiting for the final Felix build).
- A "Felix Updates" consent dialog ("Should Felix check online for new versions automatically?") appears on the first launch after the Felix upgrade; it is unrelated to the connect, answered No (`a3-felix-updates-dialog.png`).

Other facts: silent install defaults (both tasks on) were seen in part 1 (`a1-*`: startup shortcut and Private rule for TCP 8765 created). The three manual pages were not opened in the VM browser (the Start menu has `Memory Serves Manual.lnk` after the 3.0 install, `p2f.log`).

## Recheck session (VM, 2026-12-06): 09fix installer and fb2 Felix

Installers: `MemoryServes-Setup-3.0.0-09fix.exe` (branch `ms-09-vm-fixes`, 31a868a) and `Felix_Setup_3.0.2-ms13build-fb2.exe`. Driver: `scripts/ms13-recheck-driver-r3.ps1` (phases `inst`, `unin`, `startns` = start non-elevated through Explorer, `startel`, `inv`, `hashes`, `wmclose`, `enabletray` and so on). Evidence: `evidence/recheck/` (phase logs, installer logs, `inventory-recheck.txt`, screenshots). All installs and uninstalls ran from an elevated Command Prompt; the "non-elevated" copies were started through `explorer.exe` and `ps` showed them as non-elevated.

| # | Case | Result |
|---|---|---|
| 1 | F-D and F3 path: 2.1.3 (elevated, max_matches=25) running, GUI upgrade with the 09fix installer | **PASS.** No "unable to close" page, no DeleteFile error (`r1-wizard-finish.png`, `r1-gui-upgrade.log`). Program folder afterwards: `memoryserves.exe`, `memoryserves-cli.exe`, `_internal\` and `unins000.dat/.exe` only (the 2.1.3 files are gone; 850 3.0 files, 2 kept from before: `unins000.*`). `%LOCALAPPDATA%\MemoryServes` data and `settings.cfg` hashes identical before and after (`settings.cfg` f41cd084..., `data.pk` 74a96687..., `prefs.pickle` 60fb1fc3..., `data.db` 1a5c43f0...; `inventory-recheck.txt` r1-before and r1-after). Import banner text in the log: 2 memories, 1 glossary, 5 records, 3 users. |
| 2 | F-C: upgrade over a running 3.0 | **PASS for the installer, with one condition on the clean shutdown.** `/SILENT /SUPPRESSMSGBOXES` and `/VERYSILENT /SUPPRESSMSGBOXES`, started non-elevated, and `/SILENT` with 3.0 started elevated: all exit 0, the program is gone from the process list, the uninstall key shows 3.0.0, and the files are replaced (`c3-*`, `c4-*`, `c5-*`). With the tray icon on, `memoryserves.log` ends with `Bus STOPPED`, `Bus EXITING`, `Bus EXITED` a few seconds into setup (a clean quit: the same lines as a direct `WM_CLOSE`, `wmclose` phase). Setup does not relaunch the program in silent mode. |
| 2a | F-C when 3.0 has no tray icon | **Force kill, no clean shutdown (observation).** The 2.x `prefs.pickle` in the fixture has `show_systray_icon` off, the import carries it over, and a 3.0 started with it off has no tray window (`wins` phase: no windows at all for the process; `taskkill` without /F says it "can only be terminated forcefully"). Setup finds no tray window, so it ends the process with `taskkill /F`: `c1-silent.log`, `c2-verysilent.log` exit 0, files replaced, but `memoryserves.log` has no shutdown lines. The design comment in the `.iss` says this is intended ("no such window ... the process is ended"). It means a server started with `memoryserves-cli serve`, or with the tray icon turned off, is always killed on upgrade, not asked to quit. SQLite WAL makes that survivable, but nothing in the log says so. I enabled the icon through the Preferences page (login, CSRF token, `enabletray` phase) to test the clean path. |
| 3 | F-C silent uninstall while 3.0 runs (`/VERYSILENT /SUPPRESSMSGBOXES`, started non-elevated, tray on) | **PASS.** Exit 0, `Bus EXITED` in the log, no process, app folder gone, firewall rule removed (`rc` outputs in `unin.log`, `r4-before-uninstall` and `r4-after-uninstall` in `inventory-recheck.txt`). |
| 4 | F3 after the upgrade: uninstall 3.0, then reinstall 2.1.3 | **PASS for 3.0, finding for 2.1.3.** After the uninstall `settings.cfg` has the same hash and `max_matches=25`; `settings.cfg.2x-backup` is gone; `data\` (`data.pk`, `data.db`, `prefs.pickle`) and `%ProgramData%\MemoryServes` (database, log) are kept. `media\` and the 2.1.3 `templates\` folder are gone, `modules\` still holds two `.pyo` files that 2.1.3 generated at run time (not in its uninstall log). Reinstall of 2.1.3 (`/SILENT`, exit 0): `media\`, `modules\`, `templates\` return and the data hashes are unchanged, **but `settings.cfg` is replaced by the 2.1.3 default (hash 58bac3ed..., `max_matches=20`)**, so the setting survives the uninstall and is lost on the reinstall. The manual says "2.1.3's settings.cfg is kept" for the uninstall; it does not say the 2.1.3 installer then resets it. |
| 4a | 3.0 template cache left in the 2.1.3 folder | `%LOCALAPPDATA%\MemoryServes\templates-3.0.0\*.py` (compiled Mako templates) is written by 3.0 at run time and is still there after the uninstall. `installing.html` says so ("compiled copies ... can be deleted at any time"). |
| 5 | F3, no `settings.cfg` (2.1.3 uninstalled, `%LOCALAPPDATA%\MemoryServes` and `%ProgramData%\MemoryServes` removed, then a 3.0-only `/VERYSILENT` install and uninstall, never started) | **PASS.** `%LOCALAPPDATA%\MemoryServes` stays absent through install and uninstall (3.0 only creates it when it runs); no `settings.cfg.2x-backup`; `%ProgramData%\MemoryServes` kept. Note: the 2.1.3 uninstaller (silent, exit 0) leaves `MPR.dll` in the program folder; it is still there afterwards. |
| 6 | F-D custom folder (`/DIR=C:\CustomMS`, no 2.x, own `media\mine.css`, `templates\mine.html`, `notes.txt`) | **PASS.** Install exit 0 (848 files under `_internal\`), the three own files untouched; uninstall exit 0 removes `_internal\`, the program and `unins000.*`, and the own files and both folders are still there (`lscustom.log`). |
| 7 | F-B: fb2 Felix, remote memory | **PASS.** New 3.0 install, admin and memory "MS13 EN-ES" (id 1) with three English/Spanish records made through the API (`seedms`). Felix 3.0.2 (fb2) connected from File > Connect with `http://10.0.2.15:8765/api/v1/memories/1` and a login (`r7-fb2-connected.png`). Search Memory for "line" returns 2 of 2 and for "registered" 2 of 2 (`r7-fb2-search-line.png`, `r7-fb2-search-registered.png`). Server log: `GET /api/v1/info`, `POST /api/v1/login`, `GET /api/v1/memories/1`, then `POST /api/v1/memories/1/concordance` (twice per search) from 10.0.2.15, all 200 (`r7-server-access-concordance.txt`). A3-style reconnect: with `load_prev_mem_on_startup` on and a graceful Felix exit (File > Exit), Felix wrote `loaded_remote_mems` and reconnected on the next start (title "Memory [MS13 EN-ES]", saved credentials filled in), and Search Memory "registered" again returned 2 of 2 and the server saw the concordance POSTs (`r7-fb2-reconnected-title.png`, `r7-fb2-after-reconnect-search.png`). Note: if Felix is killed instead of closed, `loaded_history` stays empty and nothing reconnects; this is where the earlier "Felix 3.0.2 saves no history" observation came from only for the failed connect. |
| 8 | F-A | **PASS.** Install wizard task text (`r1-wizard-tasks-faw.png`): "Allow Felix on other computers to connect (add a Windows Firewall rule for TCP port 8765, private networks)". `netsh advfirewall firewall show rule name="Memory Serves"`: In, Allow, TCP 8765, Private only (`fw.log`). The VM browser (Edge) opened `installing.html` from the installed manual (`r8-vm-browser-installing.png`): it says the rule is "Private networks only", does not cover Public networks, and gives the two fixes (set the network to Private, or allow it at the Windows Firewall prompt), and the 2.1.3 closing behaviour. `sharing-memories.html` from the Felix manual (served from the share) shows 15.2 "Firewall and port" with the same fix and 15.3 "Installing or uninstalling Memory Serves closes every running copy of it, for all users on the computer" plus the rollback paragraph (`r8-vm-browser-sharing-memories*.png`). This also closes the earlier "manual pages not opened" gap (the Felix manual page is not installed with Felix in this VM; it was opened from the share copy of `docs/manual/en`). |

Optional and skipped cases:
- `memoryserves-cli.exe serve` running while setup runs: **not completed.** Starting it from the elevated prompt raised a Windows Firewall prompt for "Memory Serves (command line)" (Public networks ticked, Private not; `r9-cli-serve-firewall-prompt.png`), which only the maintainer can answer, so I stopped there. The prompt itself is the F-A condition again: the installer's rule covers only Private networks, so any program that listens on a Public network prompts. The installer's code path ends `memoryserves-cli.exe` with `taskkill /F` (`ForceKill(CliExe)`), but I did not see it run.
- Not run, as agreed: the unresponsive tray (needs pssuspend), a forced-kill failure, an uninstall by another admin (documented limit).

Other VM facts: 2.1.3 always runs elevated (admin manifest), so "start 2.1.3 non-elevated" cannot be done; the server opens a new Edge tab on every start of `memoryserves.exe` without `--no-browser` (N-2); the Edge first-run pages and the OneDrive toast are VM noise (answered "Continue without signing in" and turned the data toggles off).

## Review recheck session (VM, 2026-12-06): server installer rebuilt after the overall review

Installers: `MemoryServes-Setup-3.0.0-review.exe` (SHA-256 15744a47...a7bd, branch `ms-09-vm-fixes` 8cff882) and `Felix_Setup_3.0.2-ms13build-fb2.exe`; 2.1.3 as before. Hashes checked on the host and in the VM (`hashes.log`, `hashvm`). Driver: `scripts/ms13-review-recheck-driver-r4.ps1` (phases added here: `tokrev`, `tokrev2`, `rb21`; `tokrev` has a variable clobber that garbles its log lines after the password change, so its result is superseded by `tokrev2`). Evidence: `evidence/review-recheck/`.

**Prefs variant used for every 2.1.3 data check.** The fixture's `prefs.pickle` names a `data_folder` that does not exist in the VM, so 2.1.3 started with it shows the Welcome page and no memories, whatever is in `%LOCALAPPDATA%\MemoryServes\data`. To be able to see the fixture's memories in 2.1.3 at all, the `prefsfix` phase replaced it with `fixtures/v2-realfolder/prefs.pickle` (sha256 ba260191...8f41), identical to the fixture except that `data_folder` is `C:\Users\felix-pc\AppData\Local\MemoryServes\data`, the real data folder. That variant was in place before the upgrade, through the 3.0 import, the uninstall and the 2.1.3 reinstall (its hash is unchanged in `inventory.txt` v1-before, v1-after, v6-after-uninstall). The rollback check in item 6 therefore shows that the 2.x data is intact and readable by 2.1.3 once its prefs point at it; it does not test the fixture's original prefs, which cannot show data in 2.1.3 even without 3.0.

| # | Case | Result |
|---|---|---|
| 1 | Upgrade 2.1.3 (fixture, `max_matches=25`, started once) to the review installer through the GUI | **PASS.** 2.x folder hashes identical before and after (`inventory.txt` v1-before, v1-after); import counts 2/1/5/3 as briefed; data in `%ProgramData%\Memory Serves 3\data`; `%ProgramData%\MemoryServes` absent; `%LOCALAPPDATA%\Memory Serves 3\templates-3.0.0` holds the compiled templates. `v1-gui-upgrade.log`, `v1-wizard-*.png`, `v1-213-memories-before-upgrade.png`. |
| 2 | anon site_admin banner | **PASS, by granting it first.** The fixture's anon has no site_admin, so there is no banner as imported. anon.site_admin granted with the permissions form (`permset on`): red banner on home and admin pages (`v2-anon-banner-home.png`, `v2-anon-banner-admin.png`); removed with `permset off`: banner and home-page note gone (`v2-anon-banner-removed-home.png`, `home-after-perm-*.html`). Observation: with anon site_admin the home page shows the red banner and an extra warning sentence appended to the green import banner; both disappear on removal. |
| 3 | Host check | **PASS.** localhost, 127.0.0.1, 10.0.2.15 and FELIX load in the VM browser (`v3-browser-*.png`); `curl -H "Host: rebind.example"` gets 400 (`hostchk.log`). From the host through the NAT forward the Host seen is `127.0.0.1:8765`, which is accepted, but only with the VM network profile set to Private; on the default Public profile the Private-only firewall rule blocks it (F-A again; `v3-hostside-public-blocked.txt`, `v3-hostside-private.txt`). |
| 4 | fb2 Felix | **PASS.** File > Connect `http://10.0.2.15:8765/api/v1/memories/1` (admin): Search Memory "a" finds 3 of 3 (`v4-felix-ip-search.png`). File > Connect `http://FELIX:8765/api/v1/memories/1`: works (`v4-felix-name-search.png`, 6 of 6 because both connections were open in the same Felix, so the three records appear twice). Install log `v4-felix-fb2.log`. |
| 5 | Token revocation | **PASS.** taro logs in with curl (`POST /api/v1/login`), token works (`/api/v1/memories` 403 = authenticated, no privilege); admin changes taro's password in the web edit form; the old token gets 401, the old password gets 401, the new login works (`tokrev2` output, `rv-*-tokrev2.txt`). `/api/v1/info` is public and ignores the Authorization header (a garbage token also gets 200), so it is not a usable probe; the first run (`tokrev`) used it and looked like a failure. |
| 6 | Uninstall 3.0 (`/VERYSILENT /SUPPRESSMSGBOXES`), reinstall 2.1.3, copy `settings.cfg` back, start 2.1.3 | **PASS.** Uninstall exit 0, program folder gone; `%ProgramData%\MemoryServes` still absent; `settings.cfg` untouched (same hash, `max_matches=25`); `Memory Serves 3` data and templates left. 2.1.3 reinstall resets `settings.cfg` to `max_matches=20`; copying the aside copy back restores 25 with the same hash (`rb21` output). 2.1.3 started once (elevated, from the elevated prompt); its firewall prompt was cancelled by the maintainer. Its web UI lists "日本語 TM" (3 records) and "Byte name" (1) and the glossary "Glossary" (1) (`v6-213-memories.png`, `v6-213-glossaries.png`); see the prefs variant note above. After the uninstall, from what 2.1.3 installed, `media`, `MITLicense*.txt` and `msversion.txt` are gone and the installed template files in `modules` are gone, but four `modules\*.pyo` made by 2.1.3 at run time remain (`inventory.txt` v6-after-uninstall). |
| 7 | Manual, rollback paragraph | **PASS with one loose phrase.** 3.0 had been uninstalled, so the installed copy was not available in the VM browser; compared the source `docs/manual/source/installing.rst` of the build (8cff882) with what was seen. "Program files" (media, modules, licences, msversion removed), "settings.cfg" (kept for the uninstalling account, reset by the 2.1.3 reinstall, copy aside and back), "2.x data" (no 2.x folders created) and "3.0's data" (ProgramData and LOCALAPPDATA `Memory Serves 3` left) all match. Loose: it says the whole `modules` folder is removed, but run-time `.pyo` files compiled by 2.1.3 stay (the folder is not removed). |

Not done: the installed manual opened in the VM browser (item 7; see above).
