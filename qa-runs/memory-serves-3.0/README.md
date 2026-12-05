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
| `ms13-inventory.ps1` (also in [scripts/](scripts/)) | | `9db1fc9f7c2101c1548968f6df1c8c5669a3ce8477829f22d114f9e4fbbb8d22` |

Also on the share from earlier runs: `Felix_Setup_3.0.1.exe`, `Felix_Setup_3.0.2.exe` (released builds, used for the "old Felix" history in A3).
The Felix build is version 3.0.2 because `setup\FelixSetup.iss` has not been bumped; it contains the native client.

## Acceptance table

| # | Scenario | Result | Evidence |
|---|---|---|---|
| A1 | Clean install, admin, memory, connect from Felix, register, `created_by` (Word paragraph on the host) | PASS (A1c Word step deferred by the maintainer); see findings F-A, F-B | `evidence/a1-*` |
| A2 | Real 2.1.3 upgrade: counts, scrypt, `data.pk` byte-identical | NOT RUN (VM phase) | |
| A3 | Felix reconnects at startup to a remembered `api/mems/<id>/` | NOT RUN (VM phase) | |
| A4 | Server restart: one transparent re-login | PASS: 401, one `POST /login` 200, concordance succeeded (restart by kill and explorer, not tray Quit) | `evidence/a4-*` |
| A5 | Server stopped: no matches, no dialog, error in log; edit says not saved | PASS; note N-3 on the wording | `evidence/a5-*` |
| A6 | Kill after add, record survives | PASS | `evidence/a6*.log` |
| A7 | XSS record shows script as text, bold as bold | PASS on the browse page (view page not captured) | `evidence/a7-browse.png` |
| A8 | `GET /api/mems/1/` returns 410 JSON | PASS (also `/jsonapi/mems/1/`) | `evidence/a8-curl.txt` |
| A9 | Felix XML and TMX export open in Felix | PASS: .ftm loaded 5 records, .tmx loaded 6 (Japanese text not yet compared with the web UI) | `evidence/a9*` |
| A10 | Golden scoring vectors pass in both suites | Evidence only, not yet linked | step 02 record (server) and step 10 record (`docs/implementation-plans/memory-serves-rescue/10-felix-contract-vendoring.md`) |
| A11 | 0 skipped remote tests without Python | Evidence only | step 12 record: full run 315 suites, 2603 cases, 0 skipped (runlog #87, #100) |
| A12 | Tag `v3.0.0` makes a draft release with the installer and `SHA256SUMS.txt` | NOT RUN: waits for the maintainer to create, push and tag `ginstrom/memory-serves` | |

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
- `scripts/ms13-inventory.ps1` was fixed during the run (hashes files with shared read, fixed uninstall-entry loop); the hash in the artifacts table above is stale for that file.

Not yet run: A2, A3, F2, F3, Restart Manager, silent-install defaults, rollback to 2.1.3 (part 2, needs a snapshot restore and sign-in); the manual pages in the VM browser.

Maintainer decisions after part 1:
- F-A: decided: document. The firewall rule stays private-only; the fix is a separate docs change (step 09 and the manual), not part of step 13.
- N-1: decided: keep Felix's user name as `created_by`, matching 2.x. A1 passes as recorded.
- F-B: the step 12 engineer is fixing it test-first on the host. Do not rerun the Search Memory check until a new Felix build is supplied.

## Phase 2 results so far (VM, Part 2: 2.1.3 upgrade path, in progress)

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
