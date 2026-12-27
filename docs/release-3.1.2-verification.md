# Felix 3.1.2 verification record

Release step 8 for Felix 3.1.2. Written 2026-12-27, before publishing; [Step 9](#step-9-publish) was added after it.

## Summary

- **What was tested:** tag `v3.1.2` on d37272d, the merge of #225. Its files are identical to 044cec0, the commit that the test programs (step 4) and the second CI installer (step 5) were built from.
- **One acceptance check failed and was fixed before the release.** A131 ("Modified By" was lost when the file was reopened) failed in the first CI installer, from d46ecb8. It passes in the installer from 044cec0.
- **Step 7:** the draft's own installer passed its hash, attestation, clean-VM and Office PC checks.
- **No check is failing.**
- **Gaps:** seven; see [Gaps that need approval](#gaps-that-need-approval). The user accepted them when approving publication on 2026-12-27. For G4, an issue and a known issue were added first.
- **Published** 2026-12-26 23:34 UTC.

## What was tested

| Item | Value |
|---|---|
| Tag | `v3.1.2`, annotated (tag object bb19df83, message "Felix 3.1.2"), on d37272d (merge of #225; parents 3f85ef0 and 044cec0) |
| Tested commit | 044cec0 (step 4 and the second part of step 5). `git diff --stat 044cec0 v3.1.2` is empty |
| Draft release | "Felix 3.1.2 (unsigned)", made by `release.yml` run 51962455313 (success) |
| Draft installer | `Felix_Setup_3.1.2.exe`, 28,864,195 bytes, SHA-256 `9C04237DE42D5CEC4DF24817C4873A44F03F2AACFBC82D9BE090A7D84245E24C`. Matches `SHA256SUMS.txt` and the asset digest GitHub shows. `gh attestation verify` OK: `release.yml@refs/tags/v3.1.2`, source d37272d |
| CI installer A (step 5) | CI run 51889478087, d46ecb8: 28,865,623 bytes, SHA-256 `5B7FAC00268D8B54488610FAFC0E097805285603B116F0056CFE27D31ED8B2EE` |
| CI installer B (step 5) | CI run 51952610791, 044cec0: 28,869,914 bytes, SHA-256 `95C04A62C22083AAC292C5598BFC1529BACC88BF29D37608570F7517E01E690E` |
| Between A and B | The A131 fix in `Felix/ViewCollectionWalker.cpp` and `Felix/data_converter.cpp`, its three tests, and one sentence in the release notes |
| Signing | Unsigned, as before. The winget submission stays on hold |

Evidence is under `qa-runs/3.1.2-release/` (not committed).

## Step 4: test programs on 044cec0 (PASS)

| Program | Configuration | Result |
|---|---|---|
| Felix | Testing\|Win32 | 411 suites, 3,467 ran, 0 suites with failures, crashes or timeouts. 2 expected failures (known #139). 1 test passed without assertions (`test_winhttp_transport`). The same counts locally and in CI |
| Test_WordAssist | Debug\|x64 | 262/262 (867 assertions), exit 0 |
| Test_PPT | Debug\|x64 | 185/185 (725 assertions), exit 0 |
| Test_Excel | Debug\|x64 | 94/94 (274 assertions), exit 0 |
| `tools/test-manual-search.cjs` | Node | PASS |

The local Felix run was made just before the commit, on the same files.

## Step 5: CI installers

Office PC: Windows 11 (22621), 64-bit Office. Synthetic data only.

### Installer A, d46ecb8: upgrade from 3.1.1

| ID | Result |
|---|---|
| U1 | PASS. Elevated `/SILENT` install succeeded, `/RegServer` exit 0; Felix, the three add-ins and both resource DLLs 3.1.1.0 → 3.1.2.0; settings match the backup after the install; registrations in Program Files |
| A203 (#203) | PASS |
| A98 (#98) | PASS, Multiterm 5.5 and 6.0, including a restart |
| A140 (#140) | PASS |
| A180 (#180) | PASS for a locked and a missing file. The error's wording wasn't compared with 3.1.1 |
| A211 (#211) | PASS for the message, English and Japanese. Existing rules: see the clean VM |
| A212 (#212) | PASS in Word, Excel and PowerPoint, both languages; preferences save and shortcuts work |
| A209 (#209), A158 (#158) | PASS |
| A135 (#135), A126 (#126) | PASS |
| A131 (#131) | **FAIL** for "Modified By": saved, but replaced by the current user on reopening. Creator was kept, and no prompt appeared without a change |
| A143 (#143) | PASS, including an empty sheet in between |
| A96 (#96) | PASS, also with a glossary search showing |
| A216 (#216) | PASS. The log line is written. The bug itself isn't fixed |

### Installer B, 044cec0: installed over A

| Check | Result |
|---|---|
| Files | PASS. Felix, the add-ins and the resource DLLs match the CI binaries by hash |
| A131 (#131) | PASS. A typed "Modified By" is kept after saving and reopening; a file saved by installer A opens with the right name; no extra fields are written; a record with a real extra field keeps both names |
| About | PASS. "Felix version 3.1.2" |
| Clean VM (no Office) | PASS. Install, start, look-up, uninstall. The installed files and registrations are the same set as for 3.1.1 |
| A211, existing rules, on the clean VM | PASS. The look-up gives the replaced word with the rule and the plain match without it; the rule file isn't changed |

### Online manual

A210 (#210): PASS on the published manual. `Installation` and `installation` both find 21 pages, `Ignore Width` and `ignore width` both find 2. What's New lists 3.1.2 in English and Japanese.

## Step 7: the draft release's installer

| Check | Result |
|---|---|
| Hash, digest, attestation | PASS (see [What was tested](#what-was-tested)) |
| Notes in the draft body | PASS. The text is the tagged `setup/release-notes-3.1.2.md` plus "Installing and verifying"; every link answers 200. The notes have no images |
| Rendering of the draft body | PASS with GitHub's Markdown API: 13 headings, no comment text visible. Not viewed on the draft page (gap G5) |
| Clean VM: install, run, uninstall | PASS. Same hash inside the VM; install and uninstall exit 0; Felix started non-elevated and found a record added over COM with score 1; the rule check passed again. Left after uninstalling, as in 3.1.1: `%LOCALAPPDATA%\Felix`, `HKCU\Software\AssistantSuite`, VC++ runtimes |
| Office PC: install over B | PASS. Every EXE and DLL has the same hash as on the clean VM; registrations in Program Files, LoadBehavior 3 |
| Office PC: Word | PASS. Add-in connected, one Felix toolbar; Look up Next 100%; Get replaced the text; Review Mode and back; closed normally |
| Office PC: Excel | PASS. Add-in connected; Lookup 100%; Get wrote the cell; closed normally |
| Office PC: PowerPoint | PASS. Add-in connected; Lookup 100%; Get replaced the text, on the first try; closed normally |
| Office PC: afterwards | No errors in the add-in logs. `felix.log` has only the known "File does not exist." line. Settings: gap G6 |

## Release-notes claims

| # | Notes say | What was checked | Recommendation |
|---|---|---|---|
| 1 | "Modified By" no longer changes to your name when you open a file whose records have extra fields | Felix memory files, in the app and by tests. TMX import sets the names last (code reading). **Trados text import** can set extra fields after the name, which would still replace it (code reading only, not tried, not new) | Keep. The sentence is about opening a file. The Trados case has no issue yet |

## Found in testing, not in the notes

| Bug | Status |
|---|---|
| Names that contain `&` or `<` are written to `.ftm` files without escaping, so the file isn't valid XML. Felix reads them back. By code reading only, TMX export does the same. The writer isn't new, but 3.1.2 is the first version where Edit Mode saves such a name reliably | [#226](https://github.com/ginstrom/felix-cat/issues/226), P3. Added to the published notes (gap G4) |

## Gaps that need approval

**2026-12-27: the user chose "Add note and publish", which accepted the gaps.** G4: done as recommended. G5: the user was asked to view the draft page before deciding; no separate confirmation was recorded.

| # | Gap | Recommendation |
|---|---|---|
| G1 | The upgrade from 3.1.1 was tested with installer A, not with the draft's installer, which was installed over 3.1.2 | **Accept.** The setup script is the same, and the draft's installer also passed a clean install |
| G2 | In step 7, the Word, Excel and PowerPoint commands were run through Felix's own toolbar buttons by script, not with the mouse or shortcuts: nobody was there to approve taking over the screen | **Accept.** Clicks and shortcuts passed with installer A, and the add-in source hasn't changed since |
| G3 | The fixes other than #131 weren't repeated with installer B or the draft's installer | **Accept.** Only the #131 fix changed |
| G4 | Names with `&` or `<` make the memory file invalid XML for other programs; not in the notes | **File a P3 issue and add a known issue to the draft's notes** |
| G5 | Draft page not viewed signed in | **View it before publishing** |
| G6 | On the Office PC, Felix's settings differ from the backup after the checks: recent file lists, load history, window positions, and one registry value for loading glossaries that Felix's settings file overrides. Word re-saved `Normal.dotm` once: only its save count, date and editing IDs changed | **Accept.** The backups are kept. Nothing was restored |
| G7 | For the rule check, the rule file and the "place rules" setting were written by script on the VM, not set in Felix | **Accept.** Felix can't create rules without the Rule Manager, which isn't in the installer |

## Step 9: publish

- **Published 2026-12-26 23:34 UTC** (user's go): `gh release edit v3.1.2 --draft=false --latest`. "Felix 3.1.2 (unsigned)" is at https://github.com/ginstrom/felix-cat/releases/tag/v3.1.2, and `releases/latest` answers `v3.1.2`.
- **The notes changed after tagging:** one known issue (#226) was added. The published notes otherwise match the draft. The tagged `setup/release-notes-3.1.2.md` doesn't have this line; it was added on `main` together with this record.
- The public download has the tested installer's SHA-256 (`9C04237D…45E24C`) and matches the public `SHA256SUMS.txt`.
- **Update check from 3.1.1: PASS.** On the clean VM, the published `Felix_Setup_3.1.1.exe` (same hash as its release asset) was installed, exit 0, version 3.1.1.0. Help > Check Updates: "A new version of Felix is available: v3.1.2 / You have version 3.1.1. / Open the download page?" Not answered; the VM was then put back as it was. Evidence: `qa-runs/3.1.2-release/step9/vm-check-updates.png`.
- **Issues, 2026-12-27** (user's go): commented on and closed #98, #126, #131, #135, #140, #143, #158, #180, #203, #209, #210, #211 and #212. #211 and #212 are closed for the plain message only; the missing tools stay under #14. Commented on #96 (partly fixed) and #216 (log line only), which stay open.
