# Felix 3.1.0 verification record

Release step 8 for Felix 3.1.0. Written 2026-12-08, before publishing. The release is still a **draft**.

## Summary

- **What was tested:** tag `v3.1.0` on a8937c2, the merge of #171. Its tree is identical to c9ebdc2, which differs from the tested commit 8376656 only by three screenshots and 9 lines in the release notes. Step 4 ran the four test programs on 8376656. Step 5 tested a CI installer built from 8376656 on a clean VM against Memory Serves 3.0.0, and as an upgrade from 3.0.3 on the Office PC. Step 7 tested the draft release's own installer on both.
- **No check failed.** Every check that was run passed. The exact installer being published passed step 7 on the VM and the Office PC.
- **Not done or partial:** W1 wasn't run; the three add-in test programs' exit codes weren't recorded in a log; the draft page wasn't viewed signed in; Office isn't on the VM. Some release-notes lines go further than the app checks (see [Release-notes claims](#release-notes-claims)).
- **New issue:** #170 (P3, wording of the failed-write message), already a known issue in the notes.
- **Decisions needed before publishing:** see [Gaps that need approval](#gaps-that-need-approval). Each one has a recommendation.

## What was tested

| Item | Value |
|---|---|
| Tag | `v3.1.0`, annotated (tag object e0ee2ae0, message "Felix 3.1.0"), on a8937c2 (merge of #171; parents 7f2e734 and c9ebdc2). Tree 018421e8 = c9ebdc2's tree |
| Tested commit | 8376656 (steps 4 and 5). `git diff --stat 8376656..c9ebdc2`: 3 new PNGs under `docs/images/releases/3.1.0/`, `setup/release-notes-3.1.0.md` +9 lines; nothing else |
| Draft release | "Felix 3.1.0 (unsigned)", made by `release.yml` run 47955069495 (success) |
| Draft installer | `Felix_Setup_3.1.0.exe`, 28,846,228 bytes, SHA-256 `66F2CAB926731C766057B3B4AEA2C41B83408921F84B607853309B9BAEA452DF`. Matches `SHA256SUMS.txt` and the asset digest GitHub shows. `gh attestation verify` OK: `release.yml@refs/tags/v3.1.0`, source a8937c2 |
| CI installer for step 5 | Artifact from CI run 47787650086, built from 8376656: 28,846,744 bytes, SHA-256 `5C3C9861…206C`. Not the published file; step 7 covers that |
| Server | Published `MemoryServes-Setup-3.0.0.exe`, 17,152,058 bytes, SHA-256 `6A9D760A…6658` (matches that release's `SHA256SUMS.txt`) |
| Signing | Unsigned, as before. The winget submission stays on hold |

Evidence is under `qa-runs/3.1.0-release/` (not committed) and, for the VM, `C:\VMs\FelixTest\results\r310\`.

## Step 4: test programs on 8376656 (PASS)

| Program | Configuration | Result |
|---|---|---|
| Felix | Testing\|Win32 | 401 suites, 3,265 ran, 0 suites with failures, crashes or timeouts. 2 expected failures, both in `TestApp2MemoriesReread` (known #139), as in 3.0.3 |
| Test_WordAssist | Debug\|x64 | 221/221 (672 assertions) |
| Test_PPT | Debug\|x64 | 127/127 (446 assertions) |
| Test_Excel | Debug\|x64 | 84/84 (223 assertions) |

Logs and test-program hashes are in `step4-tests/`. `step4.ps1` checks each program's exit code, but its console output, with those exit codes, wasn't saved; the Boost.Test summaries above are the record (gap G1).

## Step 5: CI installer from 8376656

### Clean VM with Memory Serves 3.0.0 (PASS)

VM "FelixTest", snapshot "Clean Windows 11, signed in", no Office.

| ID | Result |
|---|---|
| S1, S2 | PASS. Both installer hashes match on the host and inside the VM |
| V1 | PASS. Memory Serves 3.0.0 installed (exit 0); `/api/v1/info` answers 3.0.0, API 1; firewall rule TCP 8765 Private; startup shortcut |
| V2 | PASS. Synthetic data: admin user, memory "R310 EN-JA" with 3 EN→JA records, a `reader` user without read access |
| V3 | PASS. Felix full install (exit 0); all files 3.1.0.0; COM classes and add-in keys (LoadBehavior 3) |
| R1 | PASS. File > Connect with `http://10.0.2.15:8765/api/v1/memories/1`, login, remember: "Memory [R310 EN-JA]", "Connected to [R310 EN-JA]" |
| R2 | PASS. Lookup score 1 with the Japanese translation; concordance 1 hit; Search window 1 hit |
| R3 | PASS. Add Entry created record 4; Edit kept ID 4 and changed `last_modified`; Delete removed it. `created_by`/`modified_by` = Felix's User Name |
| R4 | PASS. Wrong password, no read permission and `https://` each show the message the notes quote |
| R5 | PASS. The 2.x-style string `http://10.0.2.15:8765/api/mems/1/` connects |
| R6 | PASS. Server stopped: lookup shows no matches, no dialog, and logs the error. Add Entry shows an error and the dialog stays open. After restarting the server, OK on the same dialog saved record 5 |
| R7 | PASS. With "Load previous memories on startup", Felix restarts connected to the server memory with no dialog |
| V4 | PASS. Uninstall (exit 0) removes the program, COM classes, add-in keys and file types. Left: `%LOCALAPPDATA%\Felix`, the HKCU window state, and the Credential Manager entry for the server (gap G4) |

### Office PC: upgrade from 3.0.3 (PASS)

| ID | Result |
|---|---|
| O0 | PASS. Nothing running; settings backed up through WMI |
| U1 | PASS. Elevated `/SILENT` install succeeded; `/RegServer` exit 0; all files 3.1.0.0; DisplayVersion 3.0.3 → 3.1.0 |
| U2 | PASS. Registry exports and Felix prefs identical apart from the uninstall key's version values |
| U3 | PASS. Add-in classes, type libraries and Felix's COM servers point to Program Files; no HKCU overrides; no disabled items |
| U4 | PASS. About shows "Felix version 3.1.0" |
| W0, P0, X0 | PASS. Word, PowerPoint and Excel show the Felix menu and toolbar |
| A1c | PASS. Felix on this PC connected to the VM's server. In Word: Look up Next found the server record at 100%; Set Translation created server record 6 with this PC's User Name; Get inserted it in another paragraph. The stored text has a `<FONT FACE="Aptos">` tag (Word's formatted mode) |
| W1 | **NOT RUN** (gap G2). Local-memory lookup and Get in Word |
| U7 | PASS. Only the known "File does not exist." lines at startup |
| O9 | PASS, with Office noise. Felix settings restored and identical. **Normal.dotm changed** when Word closed (gap G3) |

## Step 7: the draft release's installer (PASS)

| Check | Result |
|---|---|
| Hash, digest, attestation | PASS (see [What was tested](#what-was-tested)) |
| Image URLs in the draft body | PASS: 3/3 answer 200 `image/png` |
| Rendering of the draft body | **PARTIAL** (gap G5). The browser pane isn't signed in to GitHub, so the draft page itself wasn't viewed. The body was rendered with GitHub's Markdown API: 8 headings as expected, 3 images, no comment text visible, no broken lists |
| Office PC: install over the 3.1.0 CI build | PASS. The install log names the draft file; install succeeded; `/RegServer` exit 0; all files 3.1.0.0. Registry and prefs identical apart from the install date. About shows 3.1.0. Word, Excel and PowerPoint show the Felix menu and toolbar, and each add-in log shows a clean connect and shutdown. Afterwards Felix's settings were unchanged, so no restore was needed. Normal.dotm changed again |
| VM: install after the step 5 uninstall | PASS. Share copy hash = draft; silent install exit 0, `/RegServer` exit 0; files 3.1.0.0; COM classes and add-in keys. Felix started non-elevated as "Felix v. 3.1.0" and reconnected the server memory from history with the saved login. COM lookup returned the server record (score 1); the server log shows the search. Server records unchanged |

Evidence: `draft/step7-draft-check.md`, `step7-office/`, and the VM files copied into `draft/`.

## Release-notes claims

The notes in the tag can't change without moving the tag; any fix goes into the draft body only, with the user's go.

| # | Notes say | What was checked | Recommendation |
|---|---|---|---|
| 1 | "A memory or glossary on the server works like a local one: lookups, **glossary lookups**, concordance, ..." | Only a server **memory** was used in the app. Unit tests in `Felix/memory_remote_test.cpp` cover a server glossary (`test_get_glossary_matches_50`, `a_glossary_is_not_a_memory`) | Keep (same client code path; tests cover it) |
| 2 | "Connecting to an older server shows "This server is Memory Serves 2.x or older..."" | Not run against a 2.x server in release testing. A unit test in `memory_remote_test.cpp` checks this exact message | Keep |
| 3 | "If the server restarts, Felix logs in again with them." | R6: after the server restarted, saving worked without a new login dialog. The re-login request itself wasn't picked out of the server log. Unit test `a_401_on_search_logs_in_again_once_and_retries` covers it | Keep |
| 4 | "Correct Translation and other updates keep the record's ID ... An update with empty text is refused before anything is sent." | R3: Edit kept the ID. Correct Translation and the empty-text refusal weren't run in the app; unit tests `update_record_keeps_the_id` and `update_record_with_empty_text_changes_nothing` cover them | Keep |
| 5 | "If saving a change fails, Felix tells you the change wasn't saved." | R6: an error dialog appears and the dialog stays open, but the text is unclear (#170, already a known issue) | Keep; #170 line covers it |
| 6 | The manual's new Sharing Memories page | Not checked on the published site | Check after publishing (step 9) |

## New issues found during testing

| Issue | Pri | In the notes? |
|---|---|---|
| [#170](https://github.com/ginstrom/felix-cat/issues/170) The message when saving to a server memory fails says "Failed to edit record" for adds, blames the password, and shows a raw WinHTTP error. Every Connect error also adds "Check your username and password." | P3 | Yes, known issue |

Filed after publishing: [#172](https://github.com/ginstrom/felix-cat/issues/172) (P3), uninstall leaves the remembered Memory Serves login in Credential Manager (gap G4).

## Observations

- Word sends and stores text with a `<FONT FACE="Aptos">` tag in its formatted mode (A1c), as seen in 3.0.3.
- The draft installer's hash differs from the step 5 CI installer's. That's expected: `release.yml` builds again from the tag.
- Host port 8765 on the Office PC was taken by another program, so A1c used a VM port forward on 18765.
- Test harness: COM from a lower-integrity process started a second Felix; launching the helper through `explorer.exe` fixed it. In step 7 two lookup commands were typed into the VM's Felix window by mistake; nothing changed in Felix or on the server.

## Exit criteria

| Criterion | Status |
|---|---|
| File > Connect works with Memory Serves 3.0: connect, lookup, concordance, search, add, edit, delete, errors, old connection strings, reconnect | **Met** (R1 to R7, A1c) |
| All four test programs pass on the tested commit, with saved results | **Met** (exit codes of the add-in programs not logged: G1) |
| Upgrade from 3.0.3 keeps settings and add-ins | **Met** (U1 to U4, O9) |
| The exact installer passed step 7 | **Met** |
| No P1 or P2 bug new since 3.0.3 | **Met** (#170 is P3) |
| Skipped or partial checks approved before publishing | **Pending:** the list below |

## Gaps that need approval

**Approved by the user on 2026-12-08: G1 to G6 as recommended.** G5 done 2026-12-08: the draft page, viewed signed in in the browser pane, shows the 8 expected headings, all 3 screenshots loaded (376, 1023 and 749 px wide), 47 links, and no HTML comment text. Its Assets heading says 4 (the two uploaded files plus GitHub's source archives); the list itself showed "Please reload this page" in the pane, so the two files were confirmed with `gh release view` instead; G4's follow-up issue is drafted and shown after the release.

| # | Gap | Recommendation |
|---|---|---|
| G1 | Step 4: the add-in test programs' exit codes weren't logged | **Accept.** The saved Boost.Test summaries show every case and assertion passed |
| G2 | W1 (Word lookup and Get with a local memory) not run | **Accept.** Only the remote client changed since 3.0.3, where W1 to W7 passed; A1c ran the same Word commands against a server memory |
| G3 | Normal.dotm on the Office PC changed (F78C93DD… → 3C46D4C8… → A727F7D8…) when Word closed | **Accept.** Word re-saves it on close, as in 3.0.3; the backup keeps only its hash, so it can't be put back byte for byte |
| G4 | Uninstall leaves the Memory Serves login in Credential Manager | **Accept for 3.1.0** and file a follow-up issue (draft and show first): remove it on uninstall, or say in the manual how to remove it |
| G5 | Draft page not viewed signed in | **View it before publishing**: open the draft while signed in (you, or sign in in the browser pane) and look at headings, images and links |
| G6 | Release-notes claims 1 to 4 checked by unit tests rather than in the app | **Keep the notes as they are** |

## Step 9: publish

- **Published 2026-12-08 02:11 UTC** (user's go): `gh release edit v3.1.0 --draft=false --latest`. "Felix 3.1.0 (unsigned)" at https://github.com/ginstrom/felix-cat/releases/tag/v3.1.0; `releases/latest` answers `v3.1.0`. The notes weren't changed after tagging.
- Manual pages live: `sharing-memories.html` and `whats-new.html` (with "Version 3.1") answer 200 on ginstrom.github.io.
- G4 follow-up filed (user's go): [#172](https://github.com/ginstrom/felix-cat/issues/172), uninstall leaves the Memory Serves login in Credential Manager.
- **Update check from 3.0.3: PASS** (user's go). On the VM, 3.1.0 was uninstalled and the published `Felix_Setup_3.0.3.exe` (sha256 `8FA0E43A…A84F`, matches its `SHA256SUMS.txt`; attestation OK) installed, exit 0, files 3.0.3.0. Help > Check Updates: "A new version of Felix is available: v3.1.0 / You have version 3.0.3. / Open the download page?" (answered No). At startup 3.0.3 showed "Invalid class string" (0x800401F3) while reloading the server memory from its history: the 3.0.x Connect bug that 3.1.0 fixes. The VM was then put back on 3.1.0 (draft = published installer, exit 0, files 3.1.0.0). Evidence: `qa-runs/3.1.0-release/step9/u6-check-updates.png`, `u6-start.png`, `fx303.log`.
