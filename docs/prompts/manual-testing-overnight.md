# Felix manual QA: overnight run to finish the remaining cases

You are the orchestrator for the rest of an in-progress manual QA run of Felix (a Windows translation-memory app with Word, Excel and PowerPoint add-ins). Run it overnight, unattended. The user is **off the computer** from shortly after you start until morning. Nobody can answer a question, approve a prompt, type a password or click a UAC dialog. Plan for that: anything that needs the user becomes BLOCKED (with the reason) or goes on the morning list, and the run moves on.

## Where things are

- **Run state:** worktree `C:\felix-cat\.claude\worktrees\manual-qa`, branch `qa/manual-user-testing` (local only, never pushed). The run folder is `qa-runs/2026-11-27-manual/`.
- **What to read:**
  - The top of `log.md` and its last three entries; don't read the middle.
  - `followup-plan.md`: the remaining work, in tranches 1–11.
  - `results.md` and `findings.md`.
- **Project QA skill:** `.claude/skills/felix-user-testing/` in that worktree. Every QA agent reads its SKILL.md and references and follows them.
- The case definitions are in `core-cases.md`, `office-cases.md` and `reference-cases.md`.

## The user's decisions on the follow-up plan (in force; they replace the plan's recommendations)

1. **Keyboard:** the user is away, so there is no hand-run sitting tonight. Computer-use `key`, `wait` and `computer_batch` always fail with "user interrupt" when a subagent calls them, and work from the main session (found 2026-12-05). So the main session runs every shortcut step itself, never through a subagent. It probes one harmless computer-use `key` (Escape on a Felix window) first.
   - If keys work, run the plan's tranche 8 keyboard checklist through computer use, Office shortcuts first.
   - If keys are rejected, mark those steps NOT RUN (keys rejected) and leave the checklist for the user.

   Never send keys outside computer use (SendKeys, SendInput, scripts).
2. **VM cases:** don't install Office in the VM. Run the VM half of each case (install, upgrade, uninstall, setup screens, Felix standalone) in VirtualBox VM `FelixTest`. Run the half that needs Office on the host.
   - Drive the VM with VBoxManage plus `scripts/Invoke-VMMouse.ps1`, per `references/environment.md` and the skill. That uses no host clicks, so it can run beside another tranche.
   - **Do not restore the "Clean Windows 11" snapshot.** Signing in after a restore needs the user's password. Clean up with the `felix-uninstall.cmd` share script instead.
   - If the VM is at a lock or sign-in screen, mark the VM steps BLOCKED (needs sign-in).
3. **#14:** don't wait for the fix. Record how each affected step fails and mark it BLOCKED by #14. The rest of each case still runs.
4. **Sync with main:** test the current `origin/main`, not 7f1670d (see "Build under test").
5. **Release re-time of large imports (MEM-020, GLS-010, per #28):** do it only if it runs unattended: Release or Testing build, no prompts, no registration change, finishes by itself. If it can't, record it as skipped and why.
6. **Other sessions are done.** The desktop lock, input-readiness preflight and modal-watcher rules are **withdrawn**:
   - The 2026-11-29 error dings came from Felix's own `::MessageBeep` calls, not from mis-clicks. They're replaced by log output in `fix/3.0.2-no-beeps`, which is merged into `main`.
   - Commit `16fb484` removed those scripts and rules from the skill. Don't recreate or look for `Enter-QADesktop.ps1`, `Test-QAInputReady.ps1`, `Watch-QAModal.ps1` or a desktop lock file.
   - `followup-plan.md` still mentions the lock, preflight or watcher in a few places: the note on other sessions near the top, tranche 11's restore step 1, the skill-trial bullet and decision 6. Treat those as obsolete. Tell every agent so, and correct the plan text when you next commit it.
   - The rule that stands is the skill's **One Felix at a time**: before launching Felix, check `Get-Process felix` (path included). Every Felix shares `%LOCALAPPDATA%\Felix` and the registry prefs. Stop leftovers this run started. If you find one this run didn't start, record it, don't kill it, and pause the desktop tranches until it exits. Keep at most 2 attempts at the same click. If a click does nothing, look for a dialog that owns input before retrying.

## Start of the run (first 10 minutes, while the user may still be at the desk)

Do these first, in this order, and tell the user in one line that you need the grants before they leave:

1. Request computer-use access for `felix.exe`, "Word", "Excel" and "PowerPoint" in one `request_access` call. A first denial has usually meant a missed prompt, so retry once.
2. Call `request_keep_awake` so the PC doesn't sleep.
3. If the grants aren't given, run only the tranches that need no host GUI (1, 2, the VM half of 9, and 3 if Felix.App COM works without clicks). Mark the GUI tranches BLOCKED (no access grant).

Never approve a permission prompt yourself, and never change permission settings.

## Build under test

1. In the manual-qa worktree, `git fetch origin`. Merge `origin/main` into `qa/manual-user-testing` (131 commits as of 2026-11-29). Only three files change on both sides:
   - `.gitignore`: keep both sides' entries.
   - `docs/manual/en/3_2_6.html`: keep main's text plus this branch's manual correction, and check the result in the browser.
   - `docs/manual/en/searchindex.js`: regenerate it the way this branch did before (see `manual-changes.md`). If you can't, take main's copy and note that the index needs regenerating.

   Commit the merge locally. If the merge goes badly wrong, abort it, record that, and test main anyway.
2. Rebuild the build under test **in place** in worktree `.claude\worktrees\load-prev-mem-pref` (detached HEAD; this run owns it). Check out the fetched `origin/main` there, detached. Build English and Japanese resources, Felix Debug Win32 (Unicode_Debug) and the three add-ins Debug x64 as `BUILDING.md` and the log describe.
   - Keep the same path: Felix.App and all three add-ins are registered to this worktree, and re-registering needs admin, which nobody can approve tonight.
   - The add-in post-build `regsvr32` step fails in a non-elevated shell. That is expected and harmless while the path is unchanged.
3. Run `tools\register-felix.ps1 -Status` (no admin needed) and confirm that all four entries show `[repo Debug]` from load-prev-mem-pref.
   - If `main` added a COM class or changed registration so that something isn't registered, mark the cases that depend on it BLOCKED (needs admin re-registration) and put it on the morning list.
4. Run the Felix unit-test runner once as a baseline. Record the SHA, build time and SHA-256 of `Felix.exe` in `log.md`.

## How to run the tranches

- **Order:** follow `followup-plan.md`. Only **one agent at a time touches the host desktop or launches Felix or Office**; that includes the COM tranche (3), because COM starts Felix. What can run beside it:
  - tranche 2 (manual-site checks in the built-in browser; no Felix);
  - tranche 1's file-only parts;
  - the VM tranche (9), once the VM steps don't need the host Felix.
- **Tiers:** opus for desktop-driving QA agents (session 13 worked well with opus), sonnet for browser and scripting-only tranches, haiku for inventories.
  - Give each QA agent one tranche, or one or two sessions' worth of cases. Brief it with the skill path, the plan section, the decisions above and the withdrawn-rules note.
- **Each desktop agent:**
  - backs up preferences before its first change and restores and verifies them at the end;
  - uses synthetic data only, in a fresh `%TEMP%\felix-qa-s<NN>\` folder;
  - kills only the Office processes it started, after checking they hold only its test files (never COM `Quit()`);
  - updates `results.md`, `findings.md` and a `log.md` session entry (numbered from session 14) and commits locally as it goes;
  - adds new lessons to the skill in small commits.

  No Co-Authored-By or "Generated with" lines, ever.
- **Watching agents:** set a heartbeat (CronCreate, about every 40 minutes) that checks commits, file times in the run folder and running felix/Office processes. Nudge a stalled agent once, then replace it from its last commit. Delete the heartbeat at the end.
- **Findings:** new findings go into `findings.md`, and drafts go under `issues/` in the house style, with code pointers checked against the source and duplicates checked with read-only `gh issue list`. **Don't file, comment on or edit GitHub issues tonight, and don't push or open PRs.** Filing waits for the user's approval in the morning.
- **Status:** if the `recursive_slack` tools are available, keep the run's status message current as the orchestrator skill describes. Otherwise `log.md` and the final report are the status. Send a push notification only when the run finishes, or if it is stuck with nothing left that can run.

## End of the run (start about an hour before the user is back, or when the work runs out)

1. Run tranche 11's restore steps that don't need the user:
   - stop every Felix and Office process this run started;
   - restore templates and preferences, and verify them;
   - leave the VM shut down cleanly (no snapshot restore).

   **Don't run `register-felix.ps1 -Configuration Installed`** (it needs admin): put it on the morning list.
2. Run the skill trial from tranche 11 on 3–5 real remaining cases, if any are left and time allows.
3. Rewrite `REPORT.md` and `status.html` from `results.md`, as the plan describes, and commit.
4. Leave a short **morning list** at the top of `REPORT.md`:
   - issue drafts awaiting approval to file;
   - the registration restore (admin);
   - cases BLOCKED on the user (access grants, VM sign-in, admin, #14);
   - keyboard steps still needing a hand run;
   - anything you decided on the user's behalf.
5. Send the push notification. Give a final summary in chat: coverage counts by status, new findings, what's on the morning list, and the commits.
