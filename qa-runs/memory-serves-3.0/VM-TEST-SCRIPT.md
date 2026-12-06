# Step 13 VM test script: Memory Serves 3.0 end to end

One checklist for the Felix test VM ("FelixTest", Windows 11, no Office). Fill in
`results/` evidence as you go; the run sheet is [README.md](README.md). Mark each box
PASS / FAIL / N/A and write what you saw next to it. A FAIL names the owning step
(03-09 server, 11-12 Felix) and the regression test that step must add; do not fix
anything in step 13.

Files on the VM share (`\\VBOXSVR\share\ms13\`, read-only): see README "Artifacts".
Evidence goes to `\\VBOXSVR\results\ms13\` (re-add the transient `results` share after
every start or restore).

Run these in an **elevated** Command Prompt or PowerShell. Take a screenshot
(`VBoxManage controlvm FelixTest screenshotpng`) at every item marked (shot).

## 0. Setup (every restore)

- [ ] Restore snapshot "Clean Windows 11", start, the maintainer signs in.
- [ ] Add the `results` share: `VBoxManage sharedfolder add FelixTest --name results --hostpath C:\VMs\FelixTest\results --transient`.
- [ ] NAT port forward for the host's Word step (A1c): `VBoxManage controlvm FelixTest natpf1 "ms,tcp,,8765,,8765"`.
- [ ] Record the VM's IP address (`ipconfig`; NAT is normally `10.0.2.15`). Use this IP, not `localhost`, in every Felix connection string below: the proxy check (section 11) depends on it.
- [ ] Verify hashes of the share files against README: `Get-FileHash \\VBOXSVR\share\ms13\*.exe -Algorithm SHA256` (all four installers; compare with README and `SHA256SUMS.txt`).
- [ ] Do NOT run Felix or installers from the host. The VM is the only place they run.

## Part 1. Clean install (A1, R11)

Start from a fresh restore (section 0).

### 1a. Install Memory Serves 3.0

- [ ] Run `MemoryServes-Setup-3.0.0.exe` from the share. Record the SmartScreen prompt (shot): "More info" then "Run anyway", publisher "Unknown publisher".
- [ ] Install dir is `C:\Program Files (x86)\MemoryServes` (32-bit installer mode). Tick both tasks: start at login, firewall.
- [ ] Tray icon present (shot). The browser opens `http://localhost:8765/` on the welcome page (shot).
- [ ] `netsh advfirewall firewall show rule name="Memory Serves"`: Direction In, Action Allow, Protocol TCP, LocalPort 8765, Profiles Private only (save output).
- [ ] Startup shortcut in `C:\ProgramData\Microsoft\Windows\Start Menu\Programs\StartUp` (common startup) with `--no-browser`.
- [ ] Start menu has the Memory Serves entries and **Memory Serves Manual**; the manual opens (`{app}\_internal\manual\index.html`).
- [ ] `%ProgramData%\MemoryServes\data` and `\logs` exist and a **standard user** can write to them (`icacls`).
- [ ] Run `ms13-inventory.ps1 -Label a1-after-install`.

### 1b. Admin, memory, connection string

- [ ] Welcome page creates the first admin (record the user name; password is a test value, do not paste it into evidence).
- [ ] Create a memory with a source and target language (for example en / ja). The memories page shows `http://<ip>:8765/api/v1/memories/<id>` with a copy button; click it (shot). The string is the `/api/v1/memories/<id>` form, no trailing path.
- [ ] Add a Japanese record in the web UI (for example `日本語のテスト` / `Japanese test`).

### 1c. Felix on the VM, then Word on the host

- [ ] Install the step 12 Felix installer (`Felix_Setup_3.0.2-ms13build.exe`, in `share\ms13\`). Note the SmartScreen prompt. The installer offers Office add-ins; the VM has no Office, so they cannot be used here.
- [ ] Start Felix. File > Connect. Paste the string, tick Login required, enter the admin, tick Remember credentials, OK. Memory appears with the record count from the web UI (shot).
- [ ] Look up `日本語のテスト` (Felix's lookup/search window): the remote match is shown.
- [ ] Register a new translation in Felix on the VM (use the Add dialog or Felix's Add to memory). Record the text.
- [ ] Web UI: the new record is there and `created_by` is the admin user (shot of the record view).
- [ ] **Host part (Word):** on the host only, with the step 12 Felix build already running (another session does desktop QA; ask the maintainer first): connect it to `http://127.0.0.1:8765/api/v1/memories/<id>` via the NAT forward, translate one Word paragraph, register it. Back in the web UI the record appears with the right `created_by`. Record who ran this and when. (Not part of the VM run; mark N/A here if deferred.)

## Part 2. Upgrade from 2.1.3 (A2, A3)

Restore the snapshot again (section 0).

### 2a. Build the 2.1.3 state

- [ ] Run `MemoryServes_Setup_2.1.3.exe` (sha256 `829f09de...6b30`). Record where it installs (expect `C:\Program Files (x86)\MemoryServes`) and which uninstall key it writes (`reg query` both `HKLM\SOFTWARE\...\Uninstall` and `WOW6432Node`). Confirms or refutes "32-bit Inno installer".
- [ ] **32-bit mode check:** the 2.1.3 install folder and uninstall key view equal what 3.0 will use (`Program Files (x86)`, `Wow6432Node`). Record both.
- [ ] Start 2.1.3 once, then quit it, so it creates its data folder. Record where (`%ProgramData%\MemoryServes\data` or `%LOCALAPPDATA%\MemoryServes\data`).
- [ ] Copy the fixture over 2.1.3's data folder: `\\VBOXSVR\share\ms13\fixtures\v2-pickle\data.pk` and `prefs.pickle`. (Fixture: 2 memories, 1 glossary, 5 records, 3 users; admin / taro / guest, passwords in the server repo's `fixtures/legacy/README.md`.)
- [ ] Start 2.1.3, log in as `admin` in the browser, confirm the memories show (shot). Note the port from 2.1.3's `settings.cfg`. Quit 2.1.3.
- [ ] Edit 2.1.3's `settings.cfg` (for example set `port=` to 8766, or note its contents) so F3 below can tell whether it survives. Save a copy at `results\ms13\settings.cfg.2.1.3`.
- [ ] Create the 2.1.3 desktop shortcut state: check `%PUBLIC%\Desktop` and the user's Desktop for `Memory Serves`. (shot of the icon)
- [ ] `ms13-inventory.ps1 -Label a2-before-upgrade`. Record SHA-256 of `data.pk`, `prefs.pickle`, `settings.cfg`.
- [ ] Start 2.1.3 again and **leave it running** (needed for 2d).

### 2b. Felix with an old connection

- [ ] Install a Felix 3.0.x installer first (`share\Felix_Setup_3.0.2.exe`, the released 3.0.2, is in the share root). In Felix, File > Connect with `http://<ip>:8765/api/mems/1/`, login `admin`, Remember credentials. 3.0.x connects to 2.1.3 through Python COM, which the VM lacks, so the connect will probably fail. After the attempt, check that the string is in Felix's connection history and the Credential Manager entry exists (`cmdkey /list`). If 3.0.x does not save the history entry on a failed connect, write it with the prefs editor and say so in the evidence.
- [ ] Install the step 12 Felix (`share\ms13\Felix_Setup_3.0.2-ms13build.exe`) over 3.0.x (upgrade). The history entry and credentials are still there.

### 2c. Upgrade the server

- [ ] 2.1.3 is still running (tray or `MemoryServes.exe` in Task Manager). Run `MemoryServes-Setup-3.0.0.exe`.
- [ ] **Restart Manager:** the installer offers to close the running app (Inno close-applications page), or closes it. Record the prompt (shot). Does it close 2.1.3's `MemoryServes.exe`? If it doesn't and the files are replaced anyway, say so. Then repeat the idea for a running 3.0: start 3.0 (tray), run the installer again over it (or in Part 5) and record whether the tray app closes.
- [ ] **One uninstall entry:** `ms13-inventory.ps1 -Label a2-after-upgrade`; the "uninstall entries" section lists exactly one `Memory Serves` entry, version 3.0.0 (also check Settings > Apps shows one).
- [ ] Same install folder; py2exe files gone from `{app}`: `library.zip`, `*.pyd`, `python27.dll`, `w9xpopen.exe`, `ClearUsers.exe`, `MemoryImporter.exe`, `media\`, `templates\`.
- [ ] The data folder is intact; `data.pk`, `prefs.pickle` SHA-256 **identical** to before (A2). Record both lists.
- [ ] **Old desktop shortcut icon (F2):** look at the desktop shortcut `Memory Serves` (shot). Blank icon or fine? Does double-click start 3.0 or error (target was `MemoryServes.exe`)? Record.
- [ ] First start of 3.0: the banner reads `Imported 2 memories, 1 glossaries, 5 records and 3 users from Memory Serves 2.x on <date>. The original files were not changed.` (shot; counts match the fixture).
- [ ] Log in as `admin` (password `admin-pass`, a fixture test value), `taro` and `guest` with their fixture passwords. In the Memory Serves data `memoryserves.db`, `users.password_hash` starts with `scrypt$` after the logins (open read-only with `memoryserves-cli`, or sqlite3 `file:...?mode=ro`). Record the prefix only, not the hashes.
- [ ] **Second location:** `%LOCALAPPDATA%\MemoryServes\data` of the user (if 2.1.3 used it) was also read; counts as above.

### 2d. A3: reconnect at startup

- [ ] Start the step 12 Felix (nothing else touched). The remembered remote memory `http://<ip>:8765/api/mems/1/` reconnects with **no dialog**, and the memory is listed with the right record count (shot). Look up a segment: matches come back. Felix's log (`%LOCALAPPDATA%\Felix\logs\`) shows no error for the connect.

## Part 3. Restart and outage (A4, A5)

(From the state at the end of Part 2, or Part 1 with Felix connected.)

- [ ] **A4:** Felix connected with remembered credentials. Quit Memory Serves from the tray (Quit), start it again from the Start menu. In Felix, look up a segment: matches return. In Felix's log exactly **one** re-login (`POST /login`) appears for it; no dialog.
- [ ] **A5:** Quit Memory Serves again; do not restart. Look up a segment in Felix: no remote matches, **no modal dialog**, Felix still responds, and the failure is in Felix's log (record the log path and line, shot of Felix).
- [ ] With the server still down, edit a remote record (change its translation, register): Felix says the change was not saved (dialog text recorded).
- [ ] Start the server. A subsequent lookup works again.

## Part 4. Spot checks (A6, A7, A8)

- [ ] **A6:** in the web UI, add a record `a6-kill-test`. Immediately kill `memoryserves.exe` (Task Manager > End task, or `taskkill /f /im memoryserves.exe`). Start Memory Serves again: the record is there.
- [ ] **A7:** add a record whose source is `<script>alert(1)</script><b>bold</b>` in the web UI. The browse page and the view page show the script as visible text, no alert dialog, and `bold` in bold (shot of both).
- [ ] **A8:** `curl.exe -i http://127.0.0.1:8765/api/mems/1/`: status 410, `Content-Type: application/json`, body `{"error":{"code":"gone","message":"Memory Serves 3 uses /api/v1/. Update Felix to 3.1 or later."}}` (the exact message from C5). Also `curl.exe -i http://127.0.0.1:8765/jsonapi/mems/1/` the same. Save output.

## Part 5. Export and Felix (A9) with the must-checks that depend on it

- [ ] Download a memory as **Felix XML** from the web UI (use the Japanese memory). Open the file in Felix (File > Open or import). Same record count and spot-checked text, including Japanese (shot).
- [ ] The same as **TMX**; open it in Felix (import). Same count and text.
- [ ] Also `curl.exe -o export.xml -H "Authorization: Bearer <token>" "http://127.0.0.1:8765/api/v1/memories/<id>/export?format=felix"` (use the format names from `docs/api/v1.md`). Same file.
- [ ] **Glossary root:** download the glossary as Felix XML. Open it in a text editor: the root element is `<memory>` (not `<glossary>`). Felix opens it as a glossary and shows the same entries (shot). If Felix cannot, record the exact error.
- [ ] **Real LF:** create a record whose source contains a real line feed, via the API: `curl.exe -X POST ... -d "{\"source\":\"line one\nline two\",\"trans\":\"x\"}"` (use PowerShell with `ConvertTo-Json` for correct escaping). Look it up in Felix and in the browse list: how does Felix display it (one line, two lines, box character, or `<br />`)? Export it as Felix XML and re-open in Felix. Record what you see; this is an open product question, not a PASS/FAIL, unless Felix errors.

## Part 6. Time and proxy must-checks (Felix, step 11 carry-overs)

### 6a. DST off (Eastern)

- [ ] Add a record in the web UI at a known wall-clock time; note the clock time in the VM and the UTC time (the web UI and the server store UTC).
- [ ] In the VM: `tzutil /s "Eastern Standard Time"`. In Settings > Time & language > Date & time, turn **off** "Adjust for daylight saving time automatically" (or registry `HKLM\SYSTEM\CurrentControlSet\Control\TimeZoneInformation\DynamicDaylightTimeDisabled=1`). Set the date to a summer date if the VM clock is in winter (`date`), or note that today's date is in standard time and use a date in July for the record time below.
- [ ] Felix: the memory info shows **created/modified times** for remote records. With the setting off, the shown local time equals the VM clock (standard time, UTC-5), not one hour ahead. Test with a record created at a July 2026 time (add via the API with `date_created` in July, or after changing the VM date). Record both.
- [ ] Turn the setting back on, restart Felix, check again; times follow DST. Restore the time zone afterwards.

### 6b. Proxy machine

- [ ] In the VM set a system proxy that goes nowhere: Settings > Network & internet > Proxy > Manual: `127.0.0.1` port `9`, or `netsh winhttp set proxy 127.0.0.1:9`. Also set it for the user (`reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\Internet Settings" /v ProxyEnable /t REG_DWORD /d 1 /f` and `ProxyServer`).
- [ ] Felix: connect to `http://<vm-ip>:8765/api/v1/memories/<id>` (an IP, not localhost, and not in the proxy bypass list). Connect succeeds; lookups work. The proxy is not used for Memory Serves (Felix's transport is `NO_PROXY`). Prove it: with a proxy listening instead (for example `python -m http.server 9` is not available here; use the dead proxy: if Felix used it, everything would fail), nothing in Felix's log is a proxy error.
- [ ] Felix's **update check** keeps the automatic proxy: with the dead proxy set, the update check (Help > Check for updates) fails or reports it cannot reach the server, that is expected; record.
- [ ] Remove the proxy (`netsh winhttp reset proxy`, `ProxyEnable=0`).

## Part 7. Uninstall, F3 and rollback

Do this on the upgraded machine (end of Part 2), after the rest.

- [ ] `ms13-inventory.ps1 -Label a2-before-uninstall`.
- [ ] Uninstall Memory Serves 3.0 (Settings > Apps, or its uninstaller). Record any prompt (shot).
- [ ] `ms13-inventory.ps1 -Label a2-after-uninstall`. Compare with `a2-before-upgrade` and `a2-after-upgrade`:
  - [ ] `data.pk`, `prefs.pickle`, `memoryserves.db` all still present and unchanged.
  - [ ] **Is 2.1.3's `%ProgramData%\MemoryServes\settings.cfg` still there?** (F3: same AppId merges 2.1.3's uninstall log into 3.0's.) Also `msversion.txt`, `MITLicense*.txt`, `media\`, `templates\`, `modules\`. List every other file that disappeared. Record `settings.cfg` contents if it survived (port still the edited one).
  - [ ] The firewall rule is gone (`netsh ... show rule name="Memory Serves"` says no rules match); the Startup shortcut is gone.
- [ ] Rollback: reinstall 2.1.3 from the share. It starts and shows its original data (a 2.1.3 data.pk with the original counts). Edits made under 3.0 are not in it, as documented.

## Part 8. Extra installer checks

- [ ] **Silent install:** on a fresh restore, `MemoryServes-Setup-3.0.0.exe /VERYSILENT /SUPPRESSMSGBOXES`. Default tasks (both on): firewall rule and Startup shortcut exist.
- [ ] **Running 3.0 during an upgrade:** with 3.0 (tray) running, run the installer again. Record whether it offers to close the app, closes it, or fails with "file in use". The app is restarted afterwards or not.
- [ ] **No-task install:** untick both tasks on a fresh install: no firewall rule, no Startup shortcut.
- [ ] Felix installer with Memory Serves manual: Felix's manual (Help) shows the Connect page text for 3.0 and the new Sharing Memories page (browser in the VM, offline file or the online manual).

## VM to-do carried from earlier steps

- Step 06 record (VM run): nothing is carried except A2 itself (real upgrade, counts, hashes). The step 06 VM was left restored at "Clean Windows 11" with `C:\Python27` gone; the Python 2.7 MSI is in `C:\VMs\FelixTest\downloads\py27\` and is not needed here.
- Step 09 record: "Step 13 additions (must-check)" F2 (desktop icon), F3 (uninstall removes 2.1.3 files), the 32-bit mode confirmation, one uninstall entry, Restart Manager, rollback, silent install, both data locations, manual shortcut.
- Step 11 record: DST-off conversion (6a) and the NO_PROXY session (6b); the 3-run flaky-listener note, if relevant.
- Step 12 record: the live connect checks (A3, A4, A5), a failed write is shown with the old error, no credentials prompt for writes (maintainer decision, not a defect).
- Step 08 record: A9, plus raw control characters 0x0B/0x0C/0x0E-0x1F in text make strict XML parsers refuse the file (noted, unchanged): optionally try a record containing U+000B and see what Felix does.

## Evidence rules

- Save screenshots as `results\ms13\<id>-<what>.png` (for example `a1-welcome.png`), command output as `.txt` next to them. After the run the host copies `results\ms13` into `qa-runs/memory-serves-3.0/a1 ... a12/`.
- Do not copy passwords, tokens, or password hashes into evidence. Record the hash prefix only.
- If a step blocks (the VM, a missing file), write NOT RUN with the reason in README rather than skipping silently.
