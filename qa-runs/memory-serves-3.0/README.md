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

All files are copied to `C:\VMs\FelixTest\share\ms13\` (the VM sees `\VBOXSVR\share\ms13\`); the hashes below are also in `SHA256-ms13.txt` there.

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
| A1 | Clean install, admin, memory, connect from Felix, register, `created_by` (Word paragraph on the host) | NOT RUN (VM phase) | |
| A2 | Real 2.1.3 upgrade: counts, scrypt, `data.pk` byte-identical | NOT RUN (VM phase) | |
| A3 | Felix reconnects at startup to a remembered `api/mems/<id>/` | NOT RUN (VM phase) | |
| A4 | Server restart: one transparent re-login | NOT RUN (VM phase) | |
| A5 | Server stopped: no matches, no dialog, error in log; edit says not saved | NOT RUN (VM phase) | |
| A6 | Kill after add, record survives | NOT RUN (VM phase) | |
| A7 | XSS record shows script as text, bold as bold | NOT RUN (VM phase) | |
| A8 | `GET /api/mems/1/` returns 410 JSON | NOT RUN (VM phase) | |
| A9 | Felix XML and TMX export open in Felix | NOT RUN (VM phase) | |
| A10 | Golden scoring vectors pass in both suites | Evidence only, not yet linked | step 02 record (server) and step 10 record (`docs/implementation-plans/memory-serves-rescue/10-felix-contract-vendoring.md`) |
| A11 | 0 skipped remote tests without Python | Evidence only | step 12 record: full run 315 suites, 2603 cases, 0 skipped (runlog #87, #100) |
| A12 | Tag `v3.0.0` makes a draft release with the installer and `SHA256SUMS.txt` | NOT RUN: waits for the maintainer to create, push and tag `ginstrom/memory-serves` | |

Must-checks carried from earlier steps (all in the VM script, none run yet): one uninstall entry after upgrade; uninstalling 3.0 and 2.1.3's `settings.cfg` (F3); Restart Manager closing a running tray app; the old desktop shortcut's icon (F2); system proxy; glossary export root `<memory>`; a record with a real LF in Felix; DST-off times in an Eastern zone; the 32-bit installer mode matching 2.1.3's location.

## Manual pages (Phase 1, done)

- `docs/manual/en/memwindow/connect.html` and `docs/manual/en/glosswindow/connect.html`: Memory Serves 3.0 or later is a separate download (link to the releases page), the `/api/v1/memories/<id>` string form with 2.x strings still working, Felix 3.1 cannot connect to a 2.x server; Login required / Remember credentials kept.
- New `docs/manual/en/sharing-memories.html` ("15. Sharing Memories"): what Memory Serves is, install steps with the SmartScreen wording from the README, firewall and port, upgrading from 2.x, plain HTTP, releases link. Linked from both Connect pages, `index.html` (body and sidebar) and the sidebar of every other English page (66 pages).
- Not done, per the task file: Japanese manual (it has no Connect page; follow-up with 3.0.x documentation issues #85-#87), and the "What's New" page.
- Still to do in the VM phase: check the three pages in a browser (links, 200% zoom) and keep a screenshot of each.
