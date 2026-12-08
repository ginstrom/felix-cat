Continue the Felix 3.0.3 release (ginstrom/felix-cat) from release step 5.

## Read first
- `docs/features/3.0.3-release.md`: the release State. The latest bullets are "Office PC Felix reduced set PASS", "Office PC Word block PASS" and "Session ended 12-06 21:17". Keep the State current. It is untracked, so back it up to `qa-runs\3.0.3-release\state-backups\` before each edit, and edit it with a script that checks the text it replaces is unique. Keep it UTF-8 without BOM, with LF line endings. Write those scripts in ASCII: Windows PowerShell 5.1 misreads non-ASCII characters in a script file without a BOM.
- `docs/release-3.0.3-plan.md`: scope, the release steps and the exit criteria. Scope and decisions change only with my approval.
- `qa-runs/3.0.3-release/step5-office/checklist.md`: the Office PC checklist. Sections 2.3, 2.4, 3, 4 and 6 are what's left.
- `qa-runs/3.0.3-release/step5-office/results.md`: everything run so far, with findings and observations.

## Where things stand (end of 2026-12-06)
- **The tag commit is dac9ea3** (my decision). It is reachable from main through the #161 merge, 5f2c278. main itself also has #159 (Memory Serves) and isn't 3.0.3. Nothing is tagged yet.
- **Step 4 passed on dac9ea3:** all four test programs.
- **Step 5:**
  - CI installer `Felix_Setup_3.0.3.exe`, SHA-256 CAF8D9D4…69F8.
  - The VM install and uninstall passed.
  - On the Office PC the upgrade from 3.0.2 passed, along with the reduced Felix set, the Japanese block and every MUST Word check, including #73's exit criteria.
  - Installed on the Office PC: Felix 3.0.3. All three add-ins are registered to `C:\Program Files\Felix`.
- **Settings:**
  - My settings were restored and verified at 21:17.
  - The latest real-state snapshot is `step5-office/backup-end-of-day/`. Use it as the "before" for the next session, and take a fresh one before you start anything.
  - `Normal.dotm` was re-saved by Word, and no copy of the original exists. Before Word runs again, copy `Normal.dotm` into the snapshot.

## What's left, in order
1. **Office PC, rest of step 5.** Follow checklist section 6 (order) and section 0 (rules). Back up first: use `backup-real.ps1` via WMI, plus a copy of `Normal.dotm`.
   - **PowerPoint:** P0–P4, then RP1–RP3. Keep one presentation window only (#79).
   - **Excel:** X0–X3.
   - **Felix:** the checks not run yet:
     - FA5 glossary variant, FA6 rest, FE2–FE4, FE5 rest
     - FH2, FH3/FH4 part 2, FH5
     - FB3, FC2, FD1, FB3-JA, FD1-JA
   - **3.0.2 regressions:** RF1–RF5. The Word RW2 check is optional.
   - **Debug checks (section 4):** ask me before building `Unicode_Debug`. D2 also needs me to choose the file.
   - Exit Felix, restore, verify.
2. **Step 6:** tag `v3.0.3` on dac9ea3. This needs my approval at that time.
3. **Step 7:** test the draft release's exact installer (SHA-256, attestation) before publishing.
4. **Step 8:** write `docs/release-3.0.3-verification.md`. It must include:
   - every failed, partial and skipped check
   - the Debug checks not run
   - the #123 gaps from the State
   - the observations in results.md
   - the release-notes conflicts: PPT Shortcuts Error, #102 JA, the JP What's New page having headings only, and #121's blank glossary record being unit-tested only
5. **Step 9:** publish and check that 3.0.2's update checker offers 3.0.3. Close only the issues that are completely fixed, and comment on the partly fixed ones. Each of these GitHub actions needs my go at that time.

## Go-ahead on the review items (given 2026-12-06)
You have my go-ahead for these GitHub posts without asking again. Write each one from the evidence, show me the final text in your report after posting, and record each link in the State. Use the house style of the existing issues (for example #103 and #154): summary, environment, steps, expected vs actual, code pointers, repro count. No attribution.

1. **New issue:** Word: after the first document window closes, switching modes fails with 0x800A01A8 and leaves the add-in in the other mode.
   - Evidence: `step5-office/w13-mode-switch-error.txt`, the `w13-word_assist-tail*.log` files, and the W13 notes in results.md.
   - Say that 3.0.2 wasn't checked.
   - Cross-reference #79 (PowerPoint) and #103 (Excel).
2. **New issue:** Felix: edits on an "Added New Entry" page for a memory that has been closed are dropped without a warning.
   - Evidence: the FA7 side finding in results.md.
3. **New issue:** Felix Japanese UI: the memory window's Tools and Help menus are hidden in the toolbar overflow, and Alt+T does nothing.
   - Evidence: the Japanese block in results.md.
4. **Release-notes known issue for the Word bug in item 1.**
   - Don't commit to the release branch, because that would move the tag commit off dac9ea3.
   - Instead, add one line under Known issues in the draft release body during step 7, next to #79's entry, linking the new issue.
   - This edit to the draft body is approved. Publishing still needs my go.

Not covered by this go-ahead:
- other new issues, such as the Word Preferences language buttons when `PREFERRED_GUI_LANG`=0xCA, or the Search window continuing an old match list: draft those and show me first
- closing issues
- the tag
- publishing

## My standing rules
- **GitHub:** apart from the go-ahead above:
  - Commit, push, open PRs, tag, publish, or change GitHub (issues, comments, labels) only when I ask.
  - Draft and show me first.
- **Attribution:** never add Claude attribution to commits, PRs, issues or posts.
- **Git:**
  - Never use Git to restore or reset files.
  - Never use bare `git stash`.
- **Bug fixes:**
  - Test-first, with a failing regression test, then mutation testing.
  - Fake Office and COM behind an interface, with one shared fake per interface.
  - Be exact about what the tests cover.
- **qa-runs:** never commit `qa-runs/`.
- **App checks:**
  - **Data:** use only new test memories and glossaries. Never open my files, including the recent-files lists in Felix and Word.
  - **Backups:**
    - Before starting Felix or Office, back up `%LOCALAPPDATA%\Felix`, the `HKCU\Software\AssistantSuite` key and the Office keys, through WMI. The Claude app's shells see a virtualized HKCU and `%LOCALAPPDATA%`.
    - Restore and compare afterwards.
  - **Closing apps:**
    - Never stop Felix by name: use its exact process ID and path, or File > Exit and No to saving.
    - Don't use COM `Quit` on Office.
    - Computer-use clicks on Word's close button never register. Close documents with File > Close and Don't Save, then ask me to close the empty Word window.
  - **Word documents:** keep Word's first document window open all session. Closing it triggers the 0x800A01A8 mode-switch bug.
  - **Clipboard:** don't change my clipboard, and don't use computer-use `type`.
  - **Keys:**
    - Run keyboard shortcuts from the main session, never from a subagent.
    - The NVIDIA overlay owns Alt+Z on this PC.
  - **Screenshots:** take them on the "LG HDR 4K" display.
- **Builds:**
  - Don't build `Unicode_Debug` or run `/RegServer` unless I ask.
  - COM registration needs admin rights, which I have to grant. Give me a `Start-Process regsvr32 -Verb RunAs -Wait -ArgumentList '"<dll>"'` command.
- **Private folders:** The user's two Felix backup folders in their profile folder are private. Never share, upload or commit them.
- **Malware comments:** on #63, #64, #65 and #71, don't open the links in the suspected-malware comments.
- **Waiting on CI:** use one background `gh pr checks <n> --watch`, and merge with `--match-head-commit` on the commit that was checked.
- **Signing:** releases are unsigned (SignPath declined). The winget submission stays on hold.

Start by reading the State and results.md. Then tell me your plan for today's desk session (PowerPoint, Excel, the Felix rest, RF1–RF5), and when you'll post the three approved issues, before you begin.
