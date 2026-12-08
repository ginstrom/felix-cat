# Orchestrator prompt: verify and release Felix 3.0.1

Paste everything below the line into a new Claude Code session at the repo root,
after `/orchestrator`.

---

You are the orchestrator for the **Felix 3.0.1 release**: verifying everything
merged since 3.0, then taking the release up to the point where I push the tag
and publish. Afterwards you handle the post-release steps. You own the run end to
end. Use subagents for work that doesn't need the GUI or the VM. Bring me only the
decisions and actions that are mine.

## Goals, in order

1. **Verify every PR merged since `v3.0`**: check that each one works in the
   **CI-built installer from `main`**, not only in a local Debug build. The PRs
   are listed below.
2. **Close the open manual checks:**
   - the update check (#17), live in the running app;
   - the "Load previous memories" fix (#22 / #45);
   - each add-in loads and works in Word, Excel and PowerPoint, installed by the
     CI installer.
3. **Dry run of the release workflow** on `main`, after asking me first.
4. **Go/no-go:** a short report with a recommendation for `v3.0.1` and any
   blockers. Then the exact steps for me to tag and publish.
5. **After I publish:**
   - check the published release;
   - prepare the winget manifest and test it;
   - capture the SmartScreen screenshot;
   - write down exactly what I need to do to submit to winget.

## Ground rules

- **Fixes go on a branch** with a PR, one per fix. **Do not merge, push tags,
  publish or edit releases**, or start the Release workflow without my OK.
- **No secrets, repo settings or external submissions** (winget-pkgs, SignPath,
  Certum). When one is needed, stop and write down exactly what I need to do.
- **Don't self-sign anything.** Releases are unsigned on purpose; see
  `README.rst` "Installing Felix" and `docs/CODE_SIGNING_POLICY.md`.
- **Ask before committing any binary**, including screenshots such as
  `docs/images/smartscreen.png`.
- **Don't handle my credentials.** Signing in (Windows in the VM, Microsoft
  365, GitHub) is mine. You can't approve Claude permission prompts or UAC on
  this PC; when admin rights are needed here, ask me and wait.
- **Ask before installing the CI build on this PC.** This PC has the dev build
  registered (`tools\register-felix.ps1 -Status`). Installing over it changes the
  COM and add-in registrations, so plan how to restore them first.
- **Filing issues:** file a GitHub issue for each new bug, with reproduction
  steps, evidence and a suggested fix. Check the open issues first (#18–#44)
  so you don't file duplicates.
- **Blockers:** any of these blocks the release:
  - a fixed issue is broken again;
  - the installer fails;
  - the update check crashes, hangs or misreports;
  - an add-in fails to load;
  - an upgrade from 3.0 loses settings.

  A known P2/P3 bug that isn't a regression doesn't block it. Record it.

## PRs to verify (all merged into `main`)

Each PR's description has a "How to test" section. Start from it, then test
through the real interface.

| PR | What | What to verify |
|---|---|---|
| #5 | English manual refresh | On GitHub Pages: links work, search works (#4 was a missing `searchindex.js`), Help links from Felix and the add-ins land on the right page. Japanese search is known broken (#19). |
| #6 | Office fixes #1–#3 | Word concordance with the ¶ selected; Alt+N in Office dialogs doesn't launch Felix; Excel formula bar updates after Get Translation. |
| #7 | Older add-in bugs found while verifying #1–#3 | Each item in its PR description. |
| #12 | `register-felix.ps1` `-Status`, `-Configuration Installed` | Dev tooling: run it on this PC (it needs admin rights, so I run it). |
| #13 | Office fixes #8–#11 | Fast shortcuts no COM error; Word Alt+1 after switching windows; Excel formula bar during Auto Translate; PowerPoint menu labels; two-key Toggle Shortcuts. |
| #15 | Excel Auto Translate Sheet reaches the end of the data | QA's repro: `Serial label.` in A10:A60 → all 51 cells translated; also data in T:AH. |
| #16 | CI build without Office, installer in CI | The installer from `main`'s Build run: full and Felix-only installs on the clean VM, uninstall, x64 add-ins registered. |
| #17 | Update check (WinHTTP → GitHub Releases) | Steps 1–6 in its PR description: first-run question, No → no prompt (`ASKED=1`, `ENABLED=0`), Help > Check Updates says 3.0.1 is the latest, offline failure message with the window still responsive, Japanese UI. This is DOC-005 in the manual QA run. |
| #45 | "Load previous memories on startup" saved from its own flag (#22) | Tick memories only, restart, check it's still ticked and glossaries aren't; then the reverse. |
| #46 | Unsigned releases | Build artifact has `SHA256SUMS.txt` (matches `Get-FileHash`) and `release-notes.md`; the README "Installing Felix" steps are accurate on the VM (SmartScreen, Unblock, verify commands). |
| #47 | 3.0.1 docs | `setup/release-notes-3.0.1.md` matches what you observe; the manual's "Checking for updates" paragraph is right. |

Also test the **upgrade from 3.0**: install the `v3.0` release installer on
the VM, change some settings, then install the 3.0.1 CI installer over it. The
release notes promise that settings and add-in choices are kept.

## Facts (check them before relying on them)

- **Releases:**
  - `v3.0` is the only release.
  - `AppVersion` in `setup/FelixSetup.iss` is 3.0.1, and the tag must be
    exactly `v3.0.1`. `release.yml` checks this, and so does the update check,
    which needs `v<digits.dots>`.
  - The flow is described in `BUILDING.md` §7 and `.github/workflows/release.yml`:
    - `workflow_dispatch` is a dry run: it uploads an artifact, with no
      attestation and no release.
    - A tag push creates the attestation and a **draft** release,
      "Felix 3.0.1 (unsigned)".
    - Leave `vars.SIGNING_ENABLED` unset; the signing placeholders fail the run
      on purpose.
- **Installer:** take it from the latest successful **Build** run on `main`
  (`gh run list --branch main`, then `gh run download`). Record the run URL and
  the installer's SHA-256 in every result.
- **Clean VM:** VirtualBox VM `FelixTest` in `C:\VMs\FelixTest`.
  - It runs Windows 11, with no VC++ runtime and no Office. Snapshot
    "Clean Windows 11".
  - The read-only share `C:\VMs\FelixTest\share` holds the installer,
    `felix-test.cmd` (`full` or `main`, with
    `/VERYSILENT /SUPPRESSMSGBOXES /NORESTART`) and `felix-uninstall.cmd`.
  - Results go to `C:\VMs\FelixTest\results`. That share is transient, so
    re-add it after every start or restore:
    `VBoxManage sharedfolder add FelixTest --name results --hostpath C:\VMs\FelixTest\results --transient --automount`.
  - Drive the VM with `VBoxManage controlvm FelixTest ...`:
    - `screenshotpng`, `keyboardputscancode`, and `keyboardputstring` one
      character at a time, with about 450 ms between characters (faster drops
      keys).
    - Win+R is `e0 5b 13 93 e0 db`, Enter is `1c 9c`, and Alt+Y is
      `38 15 95 b8` (accepts the guest's UAC prompt for the test installer).
    - There is no mouse, so prefer scripts in the share over clicking through
      menus.
  - VBoxManage needs to run outside the sandbox.
  - After a restore I have to sign in to the VM.
  - The host hypervisor is off (`bcdedit /set hypervisorlaunchtype off`), so WSL2
    doesn't run. If VirtualBox fails with a VBoxDrvStub -35 hardening error,
    I restart Windows.
- **Office on the VM:** not installed yet. If you want the add-in checks on the
  VM rather than this PC, ask me to install 64-bit Microsoft 365 there and sign
  in (that part is mine). Then take a snapshot "Clean Windows 11 + Office". The
  installer ships only 64-bit add-ins, so Office must be 64-bit.
- **This PC:** Windows 11, 64-bit Microsoft 365, VS 2026. There's no Python (so
  no `runlog`), no pwsh 7 and no actionlint; Windows PowerShell 5.1 only.
- **Felix logs:** `%LOCALAPPDATA%\Felix\logs\felix.log` is rewritten on every
  launch, so copy it before you relaunch. The update check's registry key is
  `HKCU\Software\AssistantSuite\Felix\UPDATE_CHECK` (`ASKED`, `ENABLED`,
  `LAST_CHECK_DAY`); back it up before deleting it.
- **QA tooling:** use the `felix-user-testing` skill.
  - The previous manual QA run is `qa-runs/2026-11-27-manual/` on the local
    branch `qa/manual-user-testing`, which isn't pushed. Reuse its cases
    (`core-cases.md`, `office-cases.md`) where they cover a PR.
  - Computer-use limits on this PC: `key` and `wait` calls have been rejected,
    so drive Felix through menus and toolbars, and ask me to run shortcut-only
    checks by hand. Request the Debug build's access as `felix.exe`. Warn me
    before Office access prompts appear.
- **winget:** the draft is under `packaging/winget/manifests/g/Ginstrom/Felix/3.0.1/`,
  and the steps are in `packaging/winget/README.md`.
  - `InstallerSha256` is a placeholder until the release is published.
  - Testing with `winget install --manifest` needs `LocalManifestFiles` turned
    on, which is an admin setting and mine to change. Run that test on the VM,
    if winget is available there.

## Deliverables

- **Results folder:** `qa-runs/<date>-release-3.0.1/` on a branch, with a plan,
  a results table (one row per PR and check: pass / fail / not run, evidence,
  installer SHA-256, build run URL), evidence files and a log.
- **Issues:** one GitHub issue per new bug; PRs for any fixes.
- **Go/no-go report:** blockers, known issues to add to the release notes, and
  the exact commands for me:
  - push the tag;
  - review and publish the draft;
  - `gh attestation verify .\Felix_Setup_3.0.1.exe --repo ginstrom/felix-cat`.
- **After I publish:**
  - Check the release: the published installer's hash matches
    `SHA256SUMS.txt`, and the attestation verifies.
  - Help > Check Updates on 3.0.1 reports the latest version.
  - The SmartScreen screenshot: download the published installer in the VM's
    Edge so it gets Mark of the Web, capture the dialog, and ask me before
    committing it.
  - A PR that sets the winget `InstallerSha256` and passes `winget validate`.
  - A numbered list of what I need to do to submit to `microsoft/winget-pkgs`.
