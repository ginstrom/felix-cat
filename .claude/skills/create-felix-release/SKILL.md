---
name: create-felix-release
description: Prepare, tag and publish a Felix release on GitHub (ginstrom/felix-cat), the way v3.0.3 was done - version bump, release notes with screenshots of user-visible changes, tests on the exact commit, tag, draft check, verification record, publish and issue follow-up. Use when the user asks to make, cut, tag, prepare or publish a Felix release, or to write or update a Felix release's notes or screenshots.
---

# Create a Felix release

The model is [v3.0.3](https://github.com/ginstrom/felix-cat/releases/tag/v3.0.3): `setup/release-notes-<version>.md` on the tagged commit, a tag push that makes `release.yml` build the installer and a **draft** release, a check of that draft's own installer, then publishing. This skill adds one thing 3.0.3 didn't have: **screenshots of user-visible changes**, committed with the notes and pinned to the tag.

`<version>` below is `X.Y.Z`, the tag is `vX.Y.Z`, and `<prev>` is the release before it.

## Standing rules

- **Ask before anything on GitHub:** commit, push, open or merge a PR, tag, push a tag, publish, edit a release, or touch issues, comments or labels only when the user says so. Draft the text and show it first. Each approval covers that one action.
- **No attribution:** no Co-Authored-By or "Generated with" lines in commits, PRs, release notes, issues or comments.
- **Git:** never restore or reset files with Git, never use bare `git stash`, never move or delete a pushed tag.
- **`qa-runs/` is never committed.** A screenshot can leave it only as a reviewed copy under `docs/images/releases/<version>/`, after the user approves those exact files.
- **Work from `origin/main`** in a new worktree or branch (`release/<version>`). The main checkout may sit on an old branch with untracked plan and State files; leave them alone except the State the user names.
- **App checks follow the `felix-user-testing` skill**: back up and restore prefs and registry, synthetic test data only, stop Felix only by exact PID and path, no COM `Quit` on Office, keyboard shortcuts only from the main session, screenshots on the display the user names. Elevated steps (`regsvr32`, `/RegServer`) are the user's: give them the exact `Start-Process ... -Verb RunAs -Wait` command.
- **Signing:** releases are unsigned until a signer replaces the placeholders in `release.yml`, so the title gets " (unsigned)" and the winget submission stays on hold. Check memory or ask if this may have changed.
- **Report exactly.** Failed, partial and skipped checks are recorded as such. "No bugs found" never stands in for a check that wasn't run.

## Steps

Keep the release's plan (`docs/release-<version>-plan.md`) and State current if they exist; their scope and decisions change only with the user's approval. Tell the user the plan for each step before starting it.

### 1. Version bump

Set `<version>` in the eight version files (BUILDING.md, "Version number"), one commit titled `<version>: version <version> in the eight version files`:

- `Felix/stdafx.h` (`VERSION`)
- `VERSIONINFO` in `Felix/Felix.rc`, `Felix/FelixENG.rc`, `Felix/FelixJPN.rc`, and `AddIn.rc` of `WordAssist/WordAssist`, `ExcelAssist/ExcelAssist`, `PowerPointAssist/PowerPointAssist` (both `FILEVERSION`/`PRODUCTVERSION` and the string values)
- `AppVersion` in `setup/FelixSetup.iss`

`release.yml` fails a tag whose number differs from `AppVersion`. The tag must be numbers and dots only, or Felix's update check never offers it. Check with `git grep -n "<prev>"` in those files that nothing was missed.

### 2. Release notes and What's New

Write `setup/release-notes-<version>.md` following [references/release-notes.md](references/release-notes.md), which describes the 3.0.3 structure and wording rules. `tools/make-release-files.ps1` appends "Installing and verifying" from `.github/release-notes-install.md`, so don't write that section. Preview the result locally:

```powershell
New-Item -ItemType Directory -Force "$env:TEMP\felix-notes" | Out-Null
Copy-Item README.rst "$env:TEMP\felix-notes\Felix_Setup_<version>.exe"   # any file: the script only hashes it
powershell -NoProfile -ExecutionPolicy Bypass -File tools\make-release-files.ps1 -Version <version> -OutDir "$env:TEMP\felix-notes"
```

Update the manual's What's New (`docs/manual/en/whats-new.html`; the Japanese page links to the release notes until a translator updates it). Commit notes and manual as `<version>: release notes, and What's New ...`.

### 3. Screenshots

Follow [references/screenshots.md](references/screenshots.md): pick the changes a picture explains, capture them from a Release build in a synthetic setup, review every image for private content, show the set to the user, then copy the approved files to `docs/images/releases/<version>/` and link them from the notes with URLs pinned to the tag. They must be committed **before** the tag: a pushed tag is never moved to add one.

### 4. Test programs on the exact commit to be tagged

CI builds Felix but runs none of these, so run all four on the commit that will be tagged and save the logs under `qa-runs/<version>-release/step4-tests/`:

- Felix, `Testing|Win32` (`tools/run-test-suites.ps1`; read the per-suite summary for aborted suites)
- `Test_WordAssist`, `Test_PPT`, `Test_Excel` in `Debug|x64`, with `--report_level=short`, using the real exit code

Don't build `Unicode_Debug` without asking. Record counts, expected failures and their issues.

### 5. Test a CI installer from that commit

Get the installer from the `build.yml` or dry-run `release.yml` artifact for that commit (check its SHA-256 and the commit it was built from). Then, with the `felix-user-testing` skill:

- **Office PC:** upgrade from `<prev>`; check files are `<version>`, settings and add-in registrations were kept, About shows `<version>`; run the Office checks and each fixed issue's steps.
- **Clean VM** (snapshot "Clean Windows 11"): install, start Felix, uninstall; check files, COM class, add-in keys, file types, runtimes, and what uninstall leaves.

Capturing the release screenshots here, from the installed Release build, is the usual place (step 3). If the screenshot commit comes after this, it must touch only `docs/images/releases/<version>/` and `setup/release-notes-<version>.md`; record `git diff --stat <tested>..<to-tag>` to show it.

### 6. PR, merge, tag (each on the user's go)

1. Push the branch and open a PR (use `pr-creator` if the user wants). Wait with one background `gh pr checks <n> --watch`; merge with `gh pr merge <n> --merge --match-head-commit <sha>` on the checked commit.
2. Tag the commit that was tested, annotated, and push only the tag:

   ```powershell
   git tag -a v<version> -m "Felix <version>" <commit>
   git push origin v<version>
   ```

3. Watch `release.yml` with one background `gh run watch <run-id> --exit-status`. It builds, hashes, attests and creates the **draft** "Felix <version> (unsigned)" with `Felix_Setup_<version>.exe` and `SHA256SUMS.txt`.

### 7. Check the draft before publishing

- Download the draft's assets into a new empty folder; the installer's SHA-256 must match `SHA256SUMS.txt` and the asset digest (`gh release view v<version> --json assets`).
- `gh attestation verify .\Felix_Setup_<version>.exe --repo ginstrom/felix-cat`: source commit = the tagged commit, workflow `release.yml@refs/tags/v<version>`.
- Every image URL in the draft's body answers 200 with `image/png` (snippet in [references/screenshots.md](references/screenshots.md#check-the-links)). Open the draft in the browser pane and look at it: headings, links and images render, nothing from the HTML comment shows.
- Install **that exact file** on the clean VM and the Office PC and run a short check of Felix and all three add-ins.

### 8. Verification record

Write `docs/release-<version>-verification.md` like `docs/release-3.0.3-verification.md`: summary, what was tested (tag, commit, draft run, installer size and hash, attestation, CI installer used in step 5), then one table per step with PASS, FAIL, PARTIAL or NOT RUN per check, notes claims that go beyond what was checked, new bugs found, and a **Gaps that need approval** section with a recommendation for each. Evidence stays in `qa-runs/<version>-release/`. Get the user's approval for every gap before publishing.

### 9. Publish and follow up (each on the user's go)

1. Publish: `gh release edit v<version> --draft=false --latest`. If the notes changed after tagging, update them with `--notes-file` (regenerated by `make-release-files.ps1`) in the same approved step.
2. Check on the Office PC that `<prev>`'s Help > Check Updates offers `v<version>`; save the screenshot as evidence.
3. Draft, show, then post: close only issues that are completely fixed, each with a link to its PR; comment on partly fixed ones saying what's left and where it's tracked.
4. Update the verification record and State with the publish result. Winget stays on hold while releases are unsigned.
