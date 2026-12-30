# Felix 3.1.3 verification record

Release step 8 for Felix 3.1.3. Written 2026-12-30, before publishing; [Step 9](#step-9-publish) was added after it.

## Summary

- **What was tested:** tag `v3.1.3` on ab9ddf1, the merge of #240. Its files are identical to 208fedc, the head of that PR.
- **One acceptance check failed and was fixed before the release.** A110: the fix for #110 made a scrolled Memory window jump to the top when Edit Mode was turned on. Found with the first CI installer (0780298), fixed in f833b0f, and passes in the second one (e65d425).
- **Step 7:** the draft's own installer passed its hash, attestation, clean-VM and Office PC checks.
- **#95 is not in 3.1.3.** It's a known issue in the notes.
- **Gaps:** nine; see [Gaps that need approval](#gaps-that-need-approval). The user accepted them when approving publication on 2026-12-30.
- **Published** 2026-12-30 12:12 UTC.

## What was tested

| Item | Value |
|---|---|
| Tag | `v3.1.3`, annotated (tag object bf75066, message "Felix 3.1.3"), on ab9ddf1 (merge of #240; parents 9bec6d5 and 208fedc) |
| Draft release | "Felix 3.1.3 (unsigned)", made by `release.yml` run 52734039884 (success) |
| Draft installer | `Felix_Setup_3.1.3.exe`, 28,894,717 bytes, SHA-256 `698EA22063B3B98C9E12887322F2D685FE85E2D33EEBA52579A4FAC1AD79FEA3`. Matches `SHA256SUMS.txt` and the asset digest GitHub shows. `gh attestation verify` OK: `release.yml@refs/tags/v3.1.3`, source ab9ddf1 |
| CI installer A (step 5) | CI run 52439569476, 0780298: 28,894,885 bytes, SHA-256 `A721A03B27F2F35558BEEC998BEC99C363A8AA67E25D6EDD610977D7115528BC` |
| CI installer B (step 5) | CI run 52710158348, e65d425: 28,892,655 bytes, SHA-256 `B1DDE32A0975990270A2D8F3E84D9E9801A7B7C235C56FCC4759B134D7C68244` |
| Between A and B | The #110 fix (`Felix/EditModeFindDlg.*`, `Felix/view_interface.cpp`) and its tests, the release notes, What's New and the records. The setup script is the same |
| Between B and the tag | Only the release notes, their three images and the feature record |
| Signing | Unsigned, as before. The winget submission stays on hold |

Evidence is under `qa-runs/3.1.3-release/` (not committed).

## Step 4: test programs

| Program | Configuration | Commit | Result |
|---|---|---|---|
| Felix | Testing\|Win32 | f833b0f | 443 suites, 3,717 ran, 0 suites with failures, crashes or timeouts. No expected failures left (#139 is fixed). 1 test passed without assertions |
| Test_WordAssist | Debug\|x64 | f833b0f | 283/283 |
| Test_PPT | Debug\|x64 | f833b0f | 185/185 |
| Test_Excel | Debug\|x64 | f833b0f | 94/94 |

They were run on f833b0f, not on the tagged commit. No source file changed after it. CI also ran its `unit-tests` job on 208fedc: pass.

## Step 5: CI installers

Office PC: Windows 11 (26300), 64-bit Office 16.0.20625. Synthetic data only.

### Installer A, 0780298: upgrade from 3.1.2

| ID | Result |
|---|---|
| Upgrade | PASS. 127 files, 123 match the CI binaries (the others are licences and uninstaller files); Felix, the add-ins and the language DLLs are 3.1.3.0; all four registrations kept; settings kept. About shows 3.1.3 |
| A228 (#228) | PASS |
| A226 (#226) | PASS in `.ftm` and TMX, with quotation marks. Files from 3.1.2 open. Not run: importing the TMX file with such a name again |
| A226, 3.1.2 opening a 3.1.3 file | As expected from the design: names with `&` and `<` are right. The memory's creator shows CDATA markers; a name with `]]>` or `</creator>` is cut |
| A218 (#218) | PASS |
| A204 (#204) | **PARTIAL.** Import passes. Felix's own export doesn't read back when an emoji comes directly after a character above U+7FFF. 3.1.2 has the same code; known issue in the notes |
| A142 (#142), A141 (#141) | PASS |
| A124 (#124), A150 (#150), A136 (#136), A166 (#166) | PASS |
| A127 (#127), A132 (#132), A134 (#134), A130 (#130) | PASS. A132's failing save wasn't provoked in the app; tests cover it. A copy pasted above the results, outside every record, can still overwrite the record it was copied from |
| A110 (#110) | **FAIL**, fixed in f833b0f. Find passed in both windows |
| A101 (#101) | PASS, also with Arabic and Thai text and in a heading |
| A95 (#95) | Not in 3.1.3 |
| A38 (#38), A39 (#39) | PASS from both windows, and in a Felix started by a script |
| A65 (#65) | PASS from Felix and from Word |
| A164 (#164), A167 (#167) | PASS. Not run: the menu band widened or moved by hand |
| A93 (#93) | PASS with an address that doesn't answer. Not run: a real server |
| A178 (#178) | PASS in the import dialog, both languages. Not run: the TMX and export dialogs |
| A177 (#177) | PASS at this display's scale, both languages. Not run: 150% in the app (checked against the dialog resources at 144 DPI) |
| A139 (#139), A137 (#137), A175 (#175) | PASS. #175 on the VM |
| A71 (#71) | PASS on the VM: silent and interactive, English and Japanese |
| A90 (#90) | PASS on the VM. Not run: on the Office PC |
| A92 (#92), A181 (#181) | PASS on the VM |

### Installer B, e65d425: installed over A

| Check | Result |
|---|---|
| Files and registrations | PASS |
| A110 (#110) | PASS. A scrolled page stays where it is; Find selects the first match, then the next, in the Memory window; the first match in the Glossary window |
| Text typed in Edit Mode | PASS by hand with installer A (the user's test): click in the translation, type, leave Edit Mode, look up again |
| Word | PASS. Look up Next; Get Translation with a font tag and Arabic text |
| Excel | PASS. Look up, Get Translation |
| PowerPoint | PASS with the sentence selected. With only a cursor in the text, Look up did nothing (add-in code unchanged since 3.1.2) |

### Other open issues

| Issue | Result |
|---|---|
| #216 | Not reproduced with all four programs open. Physical mouse: NOT RUN |
| #123 (remaining checks), #190 | NOT RUN |

## Step 7: the draft release's installer

| Check | Result |
|---|---|
| Hash, digest, attestation | PASS (see [What was tested](#what-was-tested)) |
| Notes in the draft body | PASS. The tagged `setup/release-notes-3.1.3.md` plus "Installing and verifying"; all 52 links answer 200, and the three images are `image/png` |
| Rendering | PASS with GitHub's Markdown API: 14 headings, 3 images, no comment text visible. Not viewed on the draft page (gap G7) |
| Clean VM (no Office): install, uninstall | PASS. Same hash inside the VM; exit 0; three add-ins and Felix.App registered, then removed; nothing left in Program Files |
| Clean VM: upgrade from 3.1.2, uninstall | PASS. The upgrade gives the same 127 files as a clean install (only the uninstaller's data file differs); `felix.log` isn't changed by the upgrade or the uninstall |
| Clean VM: scripted checks as a normal user | PASS for #137, #139, #150 and #226. #175 NOT RUN (gap G6): the script had to stop Felix first, so there was no preferences file to put a user name in |
| Office PC: installed over B by the user | PASS. Same files as on the clean VM; all registrations in Program Files, LoadBehavior 3; About shows 3.1.3 |
| Office PC: Word | PASS. Look up Next 100%; Get Translation with a font tag: only the tagged word is in Courier New |
| Office PC: Excel, PowerPoint | PASS. Look up 100%; Get Translation wrote the cell and replaced the text |
| Office PC: logs | No errors or warnings in `felix.log`, `felix-setup.log` or the three add-in logs |

## Found in testing

None comes from a 3.1.3 fix. Drafts are ready; none is posted yet.

| Bug | In the notes? |
|---|---|
| Edit Mode in the Memory window: after typing or using Find in Edit Mode, typed text can go outside the record and is lost (P2) | Yes |
| An emoji directly after a character above U+7FFF loses half its code in Trados export, and scores under 100% against itself (P3) | Yes |
| Find in the Glossary window's Edit Mode stops with "COM Exception 0x800A025E" at hidden details (P3) | No |
| Edit in the Memory Manager cuts a creator name at a quotation mark (P3) | No |
| An export name that contains a dot loses `.txt` (P4) | No |
| In Edit Mode, a scrolled page can jump to the top when the window gets the focus back (P4) | No |

Ten more drafts come from reviewing the fixes, by code reading. Two of them are P2 and can lose data: Edit Info in the Memory Manager doesn't mark the memory as changed, and a record whose text contains a raw `</record>` tag is lost or cut when the file is reopened. Neither is in the notes (gap G9).

## Gaps that need approval

**2026-12-30: the user chose "Publish it", which accepted the gaps.** G7: the user was asked to view the draft page before deciding; no separate confirmation was recorded.

| # | Gap | Recommendation |
|---|---|---|
| G1 | #93 with a real Memory Serves server | **Accept.** The dialog and the failed connection were checked; tests cover saving the login setting after a connection |
| G2 | #177 at 150% display scale in the app | **Accept.** The box widths were checked against the dialog resources |
| G3 | #90 on a PC with Office | **Accept.** The VM covers files and registrations |
| G4 | #164 after moving the menu band by hand; #178 in the TMX and export dialogs | **Accept.** Tests cover the band; the dialogs got the same change as the import dialog |
| G5 | #226: importing a TMX file with `&`, `<` or `"` in a name again, in the app | **Accept.** Tests cover reading such names. For Felix's own TMX files there is an older bug: import doesn't restore the creator and last editor at all (found by code reading, draft ready) |
| G6 | The fixes other than #110 weren't repeated with installer B or the draft's installer, except #101, #92 and the scripted ones; #175 wasn't repeated | **Accept.** Only the #110 fix changed |
| G7 | Draft page not viewed signed in | **View it before publishing** |
| G8 | #216 with a physical mouse, #123's remaining checks, #190 | **Accept.** They don't hold up the release; the issues stay open |
| G9 | Two old P2 bugs found by code reading aren't in the notes: Edit Info not marked as unsaved, and text that contains `</record>` | **Accept, and file the issues.** Neither is new in 3.1.3, and neither was tried in the app |

## Step 9: publish

- **Published 2026-12-30 12:12 UTC** (user's go): `gh release edit v3.1.3 --draft=false --latest`. "Felix 3.1.3 (unsigned)" is at https://github.com/ginstrom/felix-cat/releases/tag/v3.1.3, and `releases/latest` answers `v3.1.3`. The notes are the draft's, unchanged.
- The public download has the tested installer's SHA-256 (`698EA220…79FEA3`) and matches the public `SHA256SUMS.txt`.
- **Update check from 3.1.2: PASS.** Help > Check Updates: "A new version of Felix is available: v3.1.3 / You have version 3.1.2. / Open the download page?" Answered No. Run on the Office PC with the CI build of 3.1.2 (044cec0, same files as the release tag), not the released installer.
- **After the checks,** Felix's settings on the Office PC differ from the backup in recent file lists, load history, the update check and window properties. Nothing was restored.
