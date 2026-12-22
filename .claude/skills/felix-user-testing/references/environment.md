# Felix QA environment procedures

## Preference backup and restore

Run every `powershell` command block here in Windows PowerShell 5.1, not Git Bash. Bash changes `$` and `\` before PowerShell sees them.

Felix keeps settings in `HKCU\Software\AssistantSuite\Felix` and `%LOCALAPPDATA%\Felix\prefs` (five files) and `\html` (templates). Cases that change preferences (load-previous flags, UI language, Memory Manager choice, glossary options, zoom) must not leak into the next session or the user's profile.

Every Felix on the machine shares this profile, including another session's build and `Felix\Testing\Felix.exe` unit-test runs. Such a Felix rewrites `felix_prefs.fprefx` at exit, can add templates to `html` and overwrites `felix.log` at start, so copy `felix.log` into the case's evidence when a case ends.

1. **Back up before any Debug build or first launch.** First check the [First use gate](#first-use-gate) and the [pending restores](#pending-restores), which can stop the run before this step. The Debug build copies its own templates into `%LOCALAPPDATA%\Felix\html`, so a backup made after it can't bring the user's templates back. Close Felix, Word, Excel and PowerPoint; the script refuses to run while any of them is open. If one isn't yours, ask the user to close it. Back up to a new folder for the session (`<NN>` is the session number):

   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File .claude/skills/felix-user-testing/scripts/Backup-FelixPrefs.ps1 -BackupDir $env:LOCALAPPDATA\FelixQA\s<NN>\prefs-backup
   ```

   This folder is private to the Windows account and isn't a temporary folder. Don't put the backup in `%TEMP%` (cleanup tools empty it), in the repository, or in `%LOCALAPPDATA%\Felix` (the Felix 2.0 uninstaller deletes it). **Keep the backup until a restore from it has been verified.** Until the [First use gate](#first-use-gate) has passed, only a supervised restore can do that. Never make a new backup to replace it during the run: it would hold the run's changes.

   The backup holds the `Felix` key (`felix.reg`), the whole `HKCU\Software\AssistantSuite` key (`assistantsuite.reg`, which includes the add-in keys `FelixWordInterface`, `FelixExcelInterface`, …), `prefs`, `html` and `hashes.txt`. `hashes.txt` records whether each part existed and lists a hash for every file. The script changes nothing in the live profile. It gives the folder its final name only after checking it, so a failed backup never looks complete.

   **Check the present/absent line it prints after every backup.** If a part that should exist is absent, stop and ask the user before doing anything else. If Felix has been used on this Windows account, expect all four parts (`felix.reg`, `assistantsuite.reg`, `prefs` and `html`). A backup treats an absent part as correct, so restoring it would remove that part if the run creates it. Restoring a backup with all four parts absent can leave an empty `AssistantSuite` key and an empty `%LOCALAPPDATA%\Felix` folder. They hold no settings, and `-Verify` accepts them.

   **The backup is private.** `felix_prefs.fprefx` can hold saved credentials and the user's name. So can session backups, unfinished backups (`<BackupDir>.partial-*`), a restore's safety folder, the copies that `Set-FelixPref.ps1` leaves in `%LOCALAPPDATA%\FelixQA\prefs-before\`, the first-use record, and any leftover `felix_prefs.fprefx.new-*` next to the preferences file. A leftover `%TEMP%\felix-verify-*` folder can hold a registry export. Never share or commit any of them, or copy them into evidence. They're needed until a restore has been verified. After that, ask the user before deleting them; nothing deletes backups or `prefs-before` copies automatically.
2. Run the cases. Revert preference changes you can undo as you go, but don't rely on that.
3. At the end, close your test Office hosts as in [Opening and closing Office safely](#opening-and-closing-office-safely) and your Felix as in [Closing Felix at the end](#closing-felix-at-the-end). Check that no other Felix or Office app is running. **Check the [First use gate](#first-use-gate). If it hasn't passed, don't run the command below:** run only `-Verify` (step 4), report the differences, keep the backup, and record it as a [pending restore](#pending-restores). If the gate has passed, and no older restore is pending, restore **the same backup from step 1**. If an older one is pending, the user chooses what to restore, if anything, even if they let the run continue. Anything not restored stays pending. Run the restore in the foreground, with a timeout of at least 10 minutes. If PowerShell is killed, for example by an agent tool's timeout, nothing is put back. The restore compares its result with the backup:

   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File .claude/skills/felix-user-testing/scripts/Restore-FelixPrefs.ps1 -BackupDir $env:LOCALAPPDATA\FelixQA\s<NN>\prefs-backup
   ```

   Exit code 0 means everything matches. Exit code 1 means it failed or something differs: report all of its output, and don't delete any folder it names.
4. `-Verify` compares the live profile with the backup and changes nothing in it. If it can't remove its temporary folder, it still gives the result, plus a NOTE naming the folder. That folder can hold a private registry export, so don't share it, and tell the user. Use it mid-run to see what a case changed. At the end, use it after a restore, or instead of one if the [First use gate](#first-use-gate) hasn't passed.

The scripts don't touch COM registration, Office settings or the installed Felix. In the run log, record the backup folder and either the verified result or, for a pending restore, the differences that `-Verify` found.

### First use gate

**Until the First use gate has passed, don't run a full restore** (`Restore-FelixPrefs.ps1` without `-Verify`) **or `Set-FelixPref.ps1 -Set` on the live preferences file**, even if another step says to. **The scripts don't enforce this gate:** if you start a full restore or `-Set`, it runs. There are only two exceptions, and the user must supervise every step of both:

- The [First use](#first-use) steps. They include the first full restore on the user's own profile (Part 2), which needs a confirmed Part 1.
- Recovery after a restore was interrupted ([how](#how-the-restore-works)).

**Allowed before it passes,** unless a [pending restore](#pending-restores) stops the run: `Backup-FelixPrefs.ps1`, `-Verify` and `-List`. With Felix closed, you can also use `-Set -PrefsFile <copy>` on a copy, but never on the live file under another path.

**Until the gate has passed:**

- **At the end of a run,** close Office and Felix as in step 3 above, and run only `-Verify`. Report the differences, keep the backup, and record it as a [pending restore](#pending-restores). Its full restore must wait for Part 2, after Part 1.
- **To change a setting,** use Felix. Don't edit `felix_prefs.fprefx` or Felix's registry values another way. Before editing any other file in `prefs` or `html`, follow [Hand edits](#hand-edits).
- **Before a Debug build,** tell the user that it changes their Felix templates, and that those changes stay until a supervised restore. Ask before building.

**These change live `prefs` or `html` directly:** any Felix, including one started by COM or an add-in; `Felix\Testing\Felix.exe` and its unit tests (both folders); a Debug build (`html`); installing or uninstalling Felix; hand edits; `Set-FelixPref.ps1` (with `-Set`); and a full restore, its rollback and its recovery.

#### Pending restores

These rules apply even after the gate has passed, and always in full on the user's own profile. The only exception, in a VM or spare account, is in [Part 1](#part-1-vm-or-spare-account).

- **What counts:** a backup is pending until its run log records one of these:
  - After the gate passed: a restore from it, with both commands reporting OK.
  - The user's confirmation of Part 2, or of another supervised restore from it.
  - The user's statement that it no longer needs restoring.
- **Where it's recorded:** for each pending backup, put its full path, date and any differences found in the run log and on the morning list. Carry these entries forward to each new log and list. Record each outcome above in both places too.
- **At the start of a run,** check every earlier run log and morning list you can find, and list the `prefs-backup` folders in `%LOCALAPPDATA%\FelixQA`. Each worktree has its own logs, so a log may be missing. **If a backup has no recorded outcome, treat it as pending.**
- **If there's a `%LOCALAPPDATA%\Felix-qa-restore-*` folder,** a restore failed, was interrupted or wasn't cleaned up. Even with the user's OK, stop before any change, don't start Felix, and tell the user. Deal with it only with the user supervising every step, as in "If it was interrupted" [below](#how-the-restore-works). Then check the profile. Remove that exact folder only after the user has checked it and agreed. Only then can the run continue, or Part 2 start again from the beginning, and only if the other rules here allow it.
- **If any is pending,** tell the user which ones. Continue only after they know about every one and say to. They can give their OK in advance for this run (for example, in the run prompt) if it names each one. Otherwise, do only read-only work, and stop before any change. Don't even make a backup.
- **If the run continues,** keep every older backup, make this session's own backup as usual, and record them all. The new backup includes changes made by earlier runs, so **it can't replace an older one**. The oldest usually holds the settings from before those runs. Restoring an old backup also undoes any changes the user has made since, so the user chooses which one to restore, if any.
- **After each supervised restore,** the backup used stays pending until the user confirms the result. Ask whether each other one still needs restoring, and record each answer. Until they answer, it stays pending. After any other restore, every older one also stays pending.
- **Never delete a backup, or mark it as replaced, automatically.**

#### Hand edits

Until the gate has passed, ask the user before editing any file in live `prefs` or `html` by hand. Never edit `felix_prefs.fprefx` by hand. For each file:

1. **Before the edit:** close Felix. Run `-Verify` with this session's backup (also in step 4), and note whether this file is already in its differences. Save an exact private copy in a new folder, `%LOCALAPPDATA%\FelixQA\s<NN>\hand-edits\<edit number>`, under its path relative to the live Felix folder (for example, `html\en\start.txt`). Check that its SHA-256 matches. If the file doesn't exist, record that instead. Never overwrite a saved copy.
2. **Edit the file with Felix closed.** The only exception is a template `.txt` file that Felix rereads each time: you can edit it while Felix is open.
3. **After the test:** close Felix. Unless the user says otherwise, put back that exact file. If it didn't exist before, remove only the file that the test created.
4. **Check it:** if it existed before, its SHA-256 must match the saved copy. Otherwise, it must not exist. Run `-Verify`. This file must not be in its differences unless it was in step 1, and then it must be listed the same way. If you can't confirm all of this, report it and leave the rest to a supervised restore.

#### Passing the gate

**Passed** means that all of these are true:

1. Every step of [Part 1](#part-1-vm-or-spare-account) passed in a disposable VM or a spare Windows account.
2. [Part 2](#part-2-first-restore-on-this-profile), the supervised first full restore on **this** Windows profile, also passed. If any restore was pending, it restored a backup that the user chose from those. A new backup doesn't count unless the user first said that each pending backup no longer needs restoring.
3. The user has confirmed both results. Only the user can.
4. The record is complete, and both checks below pass.

**The record** is `%LOCALAPPDATA%\FelixQA\first-use.md`, in the Windows profile where the agent runs. It's private and must be kept. It's outside the repository and outside `%LOCALAPPDATA%\Felix`, so a later session can find it. Never commit or share it. Its format, with one value after each colon:

```text
Part 1: VM or spare account
Date:
Where (VM or spare account):
Windows DisplayVersion, CurrentBuild and UBR:
Skill commit (full hash):
Results of steps 1 to 7 (passed or failed, one by one):
Confirmed by the user (date):

Part 2: first restore on this profile
Windows differs from Part 1's (not compared yet, no, or yes and the user agreed on <date>):
Date:
Windows DisplayVersion, CurrentBuild and UBR:
Skill commit (full hash):
Pending restores at the start (full paths and the user's decision on each, or none):
Backup used (full path):
Results of steps 1 to 5 (passed or failed, one by one):
Confirmed by the user (date):
```

- **Skill commit:** for Part 1, record the full hash that passed the script check just before it. For Part 2, run `git rev-parse HEAD` in the root of the worktree whose scripts you used, and record the full hash.
- **Agents must not create or change the record until the user has confirmed exactly what it will say.** Show the user the text first. Never infer a result, and never fill in the user's confirmation for them.
- **The VM or spare account has a different profile,** so files saved there aren't in this one, and a record there doesn't pass the gate here. After Part 1, the user gives the Part 1 results to the agent on this profile, or copies the Part 1 text over. Copy only that text: never registry exports, backups or other private output. Once the user confirms it, add it to this profile's record. In Part 2, put `not compared yet` on the "Windows differs" line and `not done` on every other line. Compare the versions at the start of Part 2, and fill in that line then, once the user has confirmed the text. If Part 1 is ever repeated, reset Part 2 in the same way.
- **If the record is missing, unclear, incomplete, unconfirmed or shows a failure, the gate hasn't passed.** Don't guess, and don't use a run log, a chat message or another profile's record instead.

**Check it** at the start of each run, and again before any full restore or `-Set` on the live file. Read the whole record. Open Windows PowerShell 5.1 **in the root of the worktree whose scripts you will run**, and run those scripts only from that window and folder. Both checks only read.

1. **Script check.** Change only the `$commits` line, and paste the whole block. For the gate, copy each hash from its own part of the record. They can be the same only if both parts recorded the same commit. Before Part 1 or Part 2, use only `@('<Part 1 commit>')`: before Part 1, the hash that will be recorded for it; before Part 2, the one recorded.

```powershell
& {
    $commits = @('<Part 1 commit>', '<Part 2 commit>')
    $ErrorActionPreference = 'Stop'
    function Invoke-Git([string[]]$GitArgs) {
        $out = @(& git --no-optional-locks --no-replace-objects -c core.fsmonitor=false @GitArgs)
        if ($LASTEXITCODE -ne 0) { throw "git $($GitArgs -join ' ') returned exit code $LASTEXITCODE" }
        $out
    }
    try {
        foreach ($name in 'GIT_DIR', 'GIT_WORK_TREE', 'GIT_INDEX_FILE') {
            if (Test-Path -LiteralPath "Env:$name") { throw "$name is set" }
        }
        # At the root, the second answer (the folder's path in the worktree) is empty.
        if (-not (Test-Path -LiteralPath '.git') -or (@(Invoke-Git @('rev-parse', '--is-inside-work-tree', '--show-prefix')) -join '') -cne 'true') {
            throw 'this folder is not the root of a worktree'
        }
        $paths = @('Backup-FelixPrefs.ps1', 'Restore-FelixPrefs.ps1', 'Set-FelixPref.ps1', 'lib' | ForEach-Object { ".claude/skills/felix-user-testing/scripts/$_" })
        foreach ($path in $paths) {
            if (-not (Test-Path -LiteralPath $path)) { throw "missing: $path" }
            # H is a normal tracked file. Other letters can hide changes.
            $tracked = @(Invoke-Git @('ls-files', '-v', '--', $path))
            if ($tracked.Count -eq 0 -or @($tracked -cnotmatch '\AH ').Count -ne 0) { throw "not tracked normally: $path" }
        }
        if (@(Invoke-Git (@('status', '--porcelain', '--untracked-files=all', '--') + $paths)).Count -ne 0) { throw 'the scripts have changes that are not committed' }
        if ($commits.Count -eq 0) { throw 'no commits were given' }
        foreach ($commit in $commits) {
            if ($commit -cnotmatch '\A[0-9a-fA-F]{40}\z') { throw "not a full commit hash: '$commit'" }
            if ((@(Invoke-Git @('cat-file', '-t', $commit)) -join '') -cne 'commit') { throw "not a commit: $commit" }
            # Exit code 1 means that the scripts differ from this commit.
            $null = Invoke-Git (@('diff', '--quiet', '--no-ext-diff', '--no-textconv', $commit, '--') + $paths)
        }
        "SCRIPT CHECK PASSED, commits checked: $($commits.Count)"
    } catch { "SCRIPT CHECK FAILED: $_" }
}
```

   It must print only this line: `SCRIPT CHECK PASSED, commits checked: 2` for the gate, or `SCRIPT CHECK PASSED, commits checked: 1` before Part 1 or Part 2. **Anything else means this check hasn't passed.** That includes an error, extra text, a different number or no result. `commits checked: 2` doesn't prove where the hashes came from. This check guards against mistakes, not against deliberate Git settings such as filters.

   **False failures:** a change only to line endings can fail it. Look at `git diff`, and ask the user before you change or restore anything. A Git warning can also make it fail. It counts as failed until the cause is fixed and a new run passes.

2. **Windows check.** Run this separately:

```powershell
Get-ItemProperty -LiteralPath 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion' -ErrorAction Stop | Select-Object -Property DisplayVersion, CurrentBuild, UBR
```

   It must print `DisplayVersion` and `CurrentBuild`, and neither can be blank. For the gate, each must exactly match Part 2 of the record. Compare them one at a time. `UBR` is recorded too, but a change only in `UBR` (a monthly update) is allowed. **An error, a missing value or a difference means this check hasn't passed.**

The gate needs both checks to pass. If either doesn't, or the scripts or the Windows version have changed, the gate hasn't passed. Ask the user:

- **If the three scripts or `lib` changed,** repeat both parts, because both recorded commits must match the scripts in use.
- **If only `DisplayVersion` or `CurrentBuild` changed,** ask which parts to repeat. Part 2 must at least be repeated and recorded on this Windows version. If Part 1 isn't repeated, record any difference and the user's agreement in Part 2's "Windows differs" line.

The gate stays closed until the user has confirmed the new results, they're in the record, and both checks pass.

### First use

The steps here are the supervised exception to the [First use gate](#first-use-gate). The user must be present for every step. Part 1 always comes first.

**These scripts haven't been run against a real profile.** The tests use a fake registry, so they can't check real reg.exe exports and imports, registry access, process lists, Office or windows. If anything fails or the output isn't as expected, **stop**. Keep every backup and safety folder, report all of the output, and don't retry. Start a part again only with the user's agreement, and follow its rules below. It can be private, so check it before sharing.

#### Part 1: VM or spare account

Run Part 1 **only in a disposable VM or a spare Windows account** where Felix has been used. **Never run steps 5 to 7 on a real profile.**

**Check the scripts first.** In the root of the worktree whose scripts you'll use, run `git rev-parse HEAD`. Then run the gate's script check there, with only that hash in `$commits`. It must print only `SCRIPT CHECK PASSED, commits checked: 1`. **Otherwise, don't start Part 1 or copy anything.** This is the commit to record for Part 1. For a VM or account without Git, copy the skill from that worktree right after the check, to the same relative folder (`.claude\skills\felix-user-testing`), and don't change the copy. In a spare account with Git, run the check again in the worktree used there, with the same hash. If the scripts change before Part 1 ends, start Part 1 again.

**Before step 1,** list the `prefs-backup` folders in `%LOCALAPPDATA%\FelixQA` and any `%LOCALAPPDATA%\Felix-qa-restore-*` folders. Record them in this account's run log or, if it has none, in a private file in its `FelixQA` folder. If there are any, stop and ask the user, even if an earlier Part 1 run made them. Then follow [Pending restores](#pending-restores).

**During Part 1,** in this VM or spare account only, these steps replace the [Pending restores](#pending-restores) rules, but only for what **this** run creates: its backups from steps 1 and 7.1, and the safety folder from step 7.5. Anything that was there before still follows those rules. If anything else appears, including a safety folder from any other step, stop and ask the user. The rest of the gate still applies.

**If a step fails,** finish only step 5.2 or 7.6, if it applies, and then stop. This exception ends there, so [Pending restores](#pending-restores) applies to everything, including the safety folder. If the user agrees to repeat Part 1, start again from "Check the scripts first" with a new session number. What the failed run left was there before the new run.

Run all the commands in one Windows PowerShell 5.1 window, in the repository folder. Use another window only where step 7 says to. Set these first, and use a new session number:

```powershell
$scripts = (Resolve-Path -LiteralPath '.claude\skills\felix-user-testing\scripts' -ErrorAction Stop).Path
$qa = Join-Path $env:LOCALAPPDATA 'FelixQA\s<NN>'
$key = 'HKCU:\Software\AssistantSuite\Felix'
```

1. Close Felix and Office. Make a backup, check that all four parts are present, and verify it. `-Verify` must report OK:

   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File "$scripts\Backup-FelixPrefs.ps1" -BackupDir "$qa\prefs-backup"
   powershell -NoProfile -ExecutionPolicy Bypass -File "$scripts\Restore-FelixPrefs.ps1" -BackupDir "$qa\prefs-backup" -Verify
   ```
2. Start Felix, change a setting in Preferences, and close Felix. Run the `-Verify` command again. It must report a mismatch.
3. Run the full restore, and then `-Verify`. Both must report OK. This checks that a real export matches the backup after a real import:

   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File "$scripts\Restore-FelixPrefs.ps1" -BackupDir "$qa\prefs-backup"
   powershell -NoProfile -ExecutionPolicy Bypass -File "$scripts\Restore-FelixPrefs.ps1" -BackupDir "$qa\prefs-backup" -Verify
   ```
4. Start Felix, check that its settings are back, and close it.
5. **Check that a line break in a registry value is refused** (VM or spare account only). Felix and Office must be closed.
   1. Add a value with a line break, and try to back up to a new folder:

      ```powershell
      New-ItemProperty -LiteralPath $key -Name QALineBreakTest -PropertyType String -Value "one`r`ntwo" -ErrorAction Stop | Out-Null
      powershell -NoProfile -ExecutionPolicy Bypass -File "$scripts\Backup-FelixPrefs.ps1" -BackupDir "$qa-lines\prefs-backup"
      "exit code $LASTEXITCODE"
      Test-Path -LiteralPath "$qa-lines\prefs-backup"
      Get-ChildItem -LiteralPath "$qa-lines" -Force
      ```

      The backup must fail with an exit code other than 0. Its error must name a `.reg` file, a line and the `Felix` key, but not `QALineBreakTest`, `one` or `two`. `Test-Path` must print `False`, and the folder must be empty, with no `.partial-*` folder. If it isn't empty, don't share what's there. Whatever happens, go on to step 2 to remove the test value. If anything above wasn't as expected, stop after that. Any backup or `.partial-*` folder from this step is unexpected, so the Part 1 exception doesn't cover it.
   2. Remove the value, and check that it's gone. This must print `True`:

      ```powershell
      Remove-ItemProperty -LiteralPath $key -Name QALineBreakTest -ErrorAction Stop
      (Get-Item -LiteralPath $key -ErrorAction Stop).GetValueNames() -notcontains 'QALineBreakTest'
      ```
6. **Check that Felix accepts a file saved by `Set-FelixPref.ps1`** (VM or spare account only).
   1. With Felix closed, list the values. Note `properties_memory/min_score` and another setting that you can see in Preferences. Choose a valid score that isn't the current one (71 below):

      ```powershell
      powershell -NoProfile -ExecutionPolicy Bypass -File "$scripts\Set-FelixPref.ps1" -List
      powershell -NoProfile -ExecutionPolicy Bypass -File "$scripts\Set-FelixPref.ps1" -Set 'properties_memory/min_score=71'
      powershell -NoProfile -ExecutionPolicy Bypass -File "$scripts\Set-FelixPref.ps1" -List
      ```

      `-Set` must report the change and print no NOTE. The last list must show 71 and the same other value as before. The copy that `-Set` names must be in `FelixQA\prefs-before`. Don't share it.
   2. Start Felix. In Preferences, check that Minimum Match Score is 71 and the other setting hasn't changed. Choose Cancel, then close Felix normally. Run `-List` again: both values must still be right. Felix has now read the new file and written it out again.
   3. Run the restore command from step 3, and then `-Verify`. Both must report OK.
7. **Check a real rollback** (VM or spare account only). Do this last: it leaves a safety folder, and Backup refuses to run while one exists. Felix and Office must be closed except where the steps say to start Felix.
   1. Make a backup in a new folder. All four parts must be present, and `-Verify` must report OK:

      ```powershell
      powershell -NoProfile -ExecutionPolicy Bypass -File "$scripts\Backup-FelixPrefs.ps1" -BackupDir "$qa-rollback\prefs-backup"
      powershell -NoProfile -ExecutionPolicy Bypass -File "$scripts\Restore-FelixPrefs.ps1" -BackupDir "$qa-rollback\prefs-backup" -Verify
      ```
   2. Start Felix, change a setting in Preferences and move its window, then close Felix. Moving the window changes its saved position in the registry. Run the `-Verify` command again. It must report a mismatch for both a registry key and a `prefs` file. Otherwise this can't test both kinds of rollback, so stop.
   3. Record the state before the restore, without using these scripts. The record is private:

      ```powershell
      $record = "$qa-rollback\record"
      New-Item -ItemType Directory -Path $record -ErrorAction Stop | Out-Null
      function Save-QAState([string]$Name) {
          $live = Join-Path $env:LOCALAPPDATA 'Felix'
          Get-ChildItem -LiteralPath "$live\prefs", "$live\html" -Recurse -File -Force -ErrorAction Stop |
              Get-FileHash -Algorithm SHA256 -ErrorAction Stop | Sort-Object -Property Path |
              ForEach-Object { "$($_.Hash)  $($_.Path)" } | Set-Content -LiteralPath "$record\$Name.txt" -Encoding UTF8 -ErrorAction Stop
          & "$env:SystemRoot\System32\reg.exe" export 'HKCU\Software\AssistantSuite' "$record\$Name.reg"
          if ($LASTEXITCODE -ne 0) { throw "reg export failed ($LASTEXITCODE)" }
      }
      Save-QAState 'before'
      ```
   4. In a **second** PowerShell window, open one `html` file. Other programs can still read it, but can't rename its folder. It must print `True`. Leave that window open:

      ```powershell
      $file = Get-ChildItem -LiteralPath "$env:LOCALAPPDATA\Felix\html" -Recurse -File -ErrorAction Stop | Select-Object -First 1
      $handle = New-Object IO.FileStream($file.FullName, 'Open', 'Read', 'Read') -ErrorAction Stop
      $handle.CanRead
      ```
   5. In the **first** window, run the full restore in the foreground, and print its exit code:

      ```powershell
      powershell -NoProfile -ExecutionPolicy Bypass -File "$scripts\Restore-FelixPrefs.ps1" -BackupDir "$qa-rollback\prefs-backup"
      "exit code $LASTEXITCODE"
      ```

      It must print `FAILED`, exit with 1, and print three lines that start with `prefs: put back`, `html: put back` and `registry: put back`. The registry line must say that `before.reg` **matched** the recorded keys. It must also name the safety folder, which must be the only `%LOCALAPPDATA%\Felix-qa-restore-*` folder. Whatever happens, go on to step 6 to close the handle.
   6. In the second window, close the handle, then close that window:

      ```powershell
      $handle.Dispose()
      ```

      If step 5's output wasn't as expected, stop now.
   7. In the first window, check the state against the record. This doesn't rely on the scripts' report. Both lines must print `True`:

      ```powershell
      Save-QAState 'after'
      foreach ($type in 'txt', 'reg') {
          $before = Get-FileHash -LiteralPath "$record\before.$type" -Algorithm SHA256 -ErrorAction Stop
          $after = Get-FileHash -LiteralPath "$record\after.$type" -Algorithm SHA256 -ErrorAction Stop
          $before.Hash -eq $after.Hash
      }
      ```
   8. Only if steps 5 to 7 went as expected, restore the same backup with nothing open, and then run `-Verify`. The Part 1 exception allows this. Both must report OK, and the folder from step 5 must still be the only safety folder. A restore can run while a safety folder exists; both commands also print a NOTE naming the folder from step 5:

      ```powershell
      powershell -NoProfile -ExecutionPolicy Bypass -File "$scripts\Restore-FelixPrefs.ps1" -BackupDir "$qa-rollback\prefs-backup"
      powershell -NoProfile -ExecutionPolicy Bypass -File "$scripts\Restore-FelixPrefs.ps1" -BackupDir "$qa-rollback\prefs-backup" -Verify
      ```
   9. Only if step 8 went as expected, start Felix (the Part 1 exception allows this), check its settings, and close it. **Keep the safety folder from step 5, the record and the backups.** Show the user the safety folder's full path and the results, and ask before removing anything. Never remove it automatically or with a wildcard. After the user has checked it and agreed, remove only that exact folder. Backup will then run again.

When every step has passed, ask the user to confirm the results. This exception then ends. In this account, record the user's confirmation as the outcome of each Part 1 backup. Then record Part 1 as in the [First use gate](#first-use-gate). **This alone doesn't pass the gate.** Part 2 is next.

#### Part 2: first restore on this profile

This is the only full restore allowed on the user's own profile before the gate passes. Before you start:

- Part 1 must be recorded in **this** profile's record, with every step passed and confirmed by the user. Part 2 must still be needed. The gate doesn't have to have passed yet.
- Run the gate's script check with only Part 1's commit. It must print only `SCRIPT CHECK PASSED, commits checked: 1`. Run Part 2 in that same window and folder.
- Run the gate's Windows check, but compare `DisplayVersion` and `CurrentBuild` with Part 1's. Neither can be blank. If either is different, go on only if the user agrees. Then fill in the "Windows differs" line, once the user has confirmed the text.
- Follow [Pending restores](#pending-restores): a safety folder stops Part 2. Tell the user about every pending restore.
- Close Felix and Office. The user must be present until Part 2 ends.

1. **Choose the backup with the user.** Follow only one of these:

   a. **If any restore is pending,** the user chooses which of those backups to use. Don't make a new backup to use instead, and don't change a setting. Earlier changes are still live, so don't expect `-Verify` to report OK. Read that backup's `hashes.txt`. If its first line is `# felix-prefs-backup 2`, the next four lines must say that `felix.reg`, `assistantsuite.reg`, `prefs` and `html` are `present`. If any part is absent, stop and ask the user. An older-format backup has no such lines. The script accepts one only if it lists both `.reg` files and at least one file each in `prefs` and `html`. `-Verify` checks this in step 2; if it stops with an error, don't use that backup. Set the path below, and go to step 2, which also says what to do if the backup already matches the live profile.

      **If the user doesn't choose one, stop Part 2.** A new backup can't make the gate pass while any restore is pending. Use (b) only if the user explicitly says, for each pending backup, that it no longer needs restoring, and each answer is recorded (see [Pending restores](#pending-restores)). Don't delete any of them.

   b. **If none is pending,** make a new backup as in step 1 of the procedure above, and check that all four parts are present. Set the path below, and run step 2's command. Here it must report OK. Then start Felix, change one setting, close Felix, and go to step 2.

   For either case, set the path:

   ```powershell
   $scripts = (Resolve-Path -LiteralPath '.claude\skills\felix-user-testing\scripts' -ErrorAction Stop).Path
   $backup = '<full path of the chosen prefs-backup folder>'
   ```
2. **Compare.** It must report `MISMATCH` lines and no `FAILED` line or other error. Show all the differences to the user, and go on only if they agree that the restore can undo every one. If there are no differences, nothing can be tested with this backup: stop. If it's a pending one, use (b) only if the user says that it no longer needs restoring, that is recorded, and no other restore is pending.

   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File "$scripts\Restore-FelixPrefs.ps1" -BackupDir $backup -Verify
   ```
3. **Restore** in the foreground, with a timeout of at least 10 minutes. It must report OK, with exit code 0:

   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File "$scripts\Restore-FelixPrefs.ps1" -BackupDir $backup
   "exit code $LASTEXITCODE"
   ```
4. **Verify.** Run the command from step 2 again. It must report OK.
5. **Check Felix.** Start it. The user checks that their settings and templates are right. Then close it.

Show the user the results, and ask them to confirm Part 2. Until they confirm, the backup you used stays pending, and so does every other pending one. Once they confirm, record its outcome and complete the first-use record. Ask whether each other pending backup still needs restoring, and record each answer as in [Pending restores](#pending-restores). Never remove a backup without the user's say-so. The gate passes only when all four of its conditions are met. If a step failed or was interrupted, the gate hasn't passed. Follow the safety folder rule in [Pending restores](#pending-restores), then repeat Part 2 from the beginning. The recovery doesn't count as a pass.

### How the restore works

- **Scope.** It replaces `prefs` and `html`. In the registry it deletes only the `Felix` key and the `*Interface` keys directly under `HKCU\Software\AssistantSuite`, and then imports `assistantsuite.reg`. An import only adds and overwrites values, so deleting the keys first is what removes values added during the run. If any other AssistantSuite data differs from the backup, the restore stops before changing anything. Empty subfolders aren't recorded.
- **Checks first.** It stops before changing anything if:
  - `hashes.txt` is missing, empty, cut short or malformed, or has an unsafe or repeated path.
  - A listed file is missing or changed, or there is a file that isn't listed.
  - A `.reg` file is empty or cut short, deletes something, has an unexpected key or a format the scripts don't know, or the two files don't agree. Line breaks inside a quoted value or its name are refused. Comparisons are exact, including zero-width characters; only the letter case of names is ignored.
  - A live `*Interface` key has a name that can't be deleted safely.
  - Felix, Word, Excel or PowerPoint is running. It checks again just before the changes.
- **Missing parts.** It removes a live folder or key that the backup doesn't have only if `hashes.txt` records it as absent. Backups in the older format don't record that, so a lost folder can't be told from one that never existed. They are accepted only with all four parts: both `.reg` files, `prefs` and `html`.
- **Swap and rollback.** It copies the backup to `%LOCALAPPDATA%\Felix-qa-restore-<time>-<id>`, next to the live folder, and checks the copy. It also exports the current keys there (`before.reg`) and checks that export. Then it changes the registry and swaps each folder by renaming it. The previous folders stay in `old` until the result has been checked against the backup. If anything fails, it puts the previous keys and folders back, checks them, and prints `put back` or `NOT put back` for each part. If a delete fails during the restore itself, it stops before the import. Just before its first delete, the restore checks that the backup's registry file still holds exactly the keys it read earlier. If it doesn't, the restore changes no keys. Before each rollback attempt, it checks `before.reg` against the recorded keys in the same way. If the file is missing, damaged or different, that attempt deletes and imports nothing. The report says whether `before.reg` matched when last checked; don't use one that didn't. If it matches, the rollback continues after any error: it tries every delete it can find, then always tries the import, which brings back the previous keys and values if it works. A key that couldn't be deleted can keep extra values. It prints `registry: put back` only if a final comparison finds no difference; otherwise it lists the problems. It also saves that report as `result.txt` in the safety folder. If nothing live was changed, or the restore succeeded, it deletes the safety folder; otherwise it keeps it.
- **Ctrl+C.** This has been tested only with the fake, in a separate runspace. Before the changes start, it only cleans up. During the changes, it puts the previous state back, checks it, writes `result.txt`, and prints the report if PowerShell still can. After a successful check, Ctrl+C while it removes the safety folder leaves the restored state, but may leave the folder. A second Ctrl+C during a rollback can leave it unfinished, and nothing finishes it later. In the tests, every previous file was still in the live or safety folder, and the previous keys were live or in an intact `before.reg`. In each case, don't press Ctrl+C again. Wait for it to finish, then look for a `Felix-qa-restore-*` folder, read `result.txt` if there is one, run `-Verify`, and tell the user. A mismatch is expected if the previous state was put back.
- **If it was interrupted** (a power loss, or PowerShell was closed or killed, including by an agent tool's timeout), nothing is put back automatically. Look for a `Felix-qa-restore-*` folder. The steps aren't a single transaction, so keys or a folder can be missing from the live profile at that point. Don't start Felix or make a backup, and don't delete anything; tell the user. The backup being restored is still complete and still pending, but don't run the restore again unless the user is supervising, **even if the [First use gate](#first-use-gate) has passed**. Run `-Verify` after it. The safety folder has what was live before: `before.reg`, plus any folders already moved to `old`. While a safety folder exists, `Backup-FelixPrefs.ps1` refuses to run. Remove one only as in [Pending restores](#pending-restores).
- **What the checks limit.** Some of these checks use a folder's **name pattern**: `Felix-qa-restore-*`, `felix-verify-*` and `*.partial-*`, each with an exact date or ID format. A matching name doesn't show who created the folder, or which run it belongs to. Exports: only the AssistantSuite or `Felix` key, to a `.reg` file directly inside a folder with a matching name that doesn't overlap the live folder. Deletes: only `Felix` and direct `*Interface` keys. Imports: any existing `.reg` file with keys only at or under AssistantSuite. The checks don't limit its folder, and it can write keys there that are outside the restore's scope, so the restore compares those keys first. Copies: the destination must not exist, but there are no other path limits. Renames: no path limits, but they can't move a folder to another volume or over an existing one. Replacing a file: no path limits. Folder removal: only a folder with a matching name that doesn't overlap the live folder. The checks don't look for links in parent folders or inside a folder, or for hard links, and they can't catch a change made just after they run. A backup also stops if its new folder turns out to be inside the live folder under another path. A restore stops if there is a `hashes.txt` anywhere in the live folder, because a backup may be there.
- **Line breaks in registry values are refused.** The scripts refuse any registry export with a line break inside a quoted value or its name. It isn't known how `reg import` reads one, and a line inside it could be taken for a key. This stops a backup, `-Verify` and a restore, whether the line break is in the backup or the live registry; an import checks its file for one too. The error names the file, line and registry key, but never the value or its name. Only hex data can continue on another line. Some line breaks might be stored as hex data instead; those are allowed. If one appears during a rollback, the keys can't be compared, so it prints `NOT put back or not checked`. Ask the user before changing such a value.
- **Remaining risks.** A Felix or Office app can still start after the last check and before the changes finish. If one is running when the restore finishes, it reports a failure and keeps the safety folder, but it can't detect one that has already closed. Run `-Verify` again to catch that.

## Closing Felix at the end

Close only a Felix that this session started. When you start one, save its process ID, start time and path:

```powershell
$p = Start-Process -FilePath <full path to Felix.exe> -PassThru
$p | Select-Object Id, Path, @{ n = 'Start'; e = { $_.StartTime.ToString('o') } } | ConvertTo-Json | Set-Content <scratch folder>\felix-process.json
```

If COM or an add-in started it, save the same three values straight away, and only if no Felix was running just before.

At the end, check all three values. A process ID alone isn't enough, because Windows reuses them:

```powershell
$mine = Get-Content -Raw <scratch folder>\felix-process.json | ConvertFrom-Json
$p = Get-Process -Id $mine.Id -ErrorAction SilentlyContinue
$p -and $p.Path -eq $mine.Path -and $p.StartTime.ToString('o') -eq "$($mine.Start)"
```

Only if this prints `True`, close that window with **File > Exit**. Choose No only for unsaved scratch data. A hidden Felix that COM started exits by itself after you release your COM objects. If any check fails, or Felix stays open, leave it running and report it. Never create or attach to `Felix.App` just to call `Quit()`. Before restoring the preferences (only if the [First use gate](#first-use-gate) has passed, or in a supervised First use step), check that no Felix is running; if another session's Felix is, don't restore, and report it.

## Opening and closing Office safely

These rules apply to every Office step here. If the run brief has newer rules, follow those.

- **Never call COM `Quit()`.** Start each app once per session, save its process ID, path and start time, and check that only that process is running before every COM attach. If it crashes, stop and report.
- <a id="ending-an-office-app-you-started"></a>**Ending an Office app you started.** Close it normally first: close your documents without saving (scratch only), then `CloseMainWindow()` and wait up to 30 s. If it is still running (hung, or left with no window), you may end it with `Stop-Process -Id <pid> -Force`, but only after checking that its ID, path and start time match the record you saved when you started it. Never end it while it shows a document that isn't your scratch file, or by name (`Stop-Process -Name`, `taskkill /IM`). Write the ending in the log and put it on the run's morning list. Afterwards check `Normal.dotm`'s hash, and expect Word's Normal-template or Document Recovery prompt at its next start (see [Word start-up](#word-start-up-and-stray-documents)); force-closing may be what brings back recovered documents (not proven).
- **Don't touch an Office app you didn't start.** Don't close it, attach to it or edit in it: stop and report.
- **Start Word before Felix** and list its windows before any input. If the Normal-template prompt is up, see [Word start-up](#word-start-up-and-stray-documents).
- **Normal.dotm:** record its SHA-256 before starting Word, and `NormalTemplate.Saved` right after start, before any test step. It can be False from the start, and with `Options.SaveNormalPrompt` False, closing Word then can overwrite Normal.dotm without asking. Never save the template or change the flag. `Get-FileHash` fails while Word has the file open, so open it read-only with `[IO.FileShare]'ReadWrite, Delete'` and hash the stream.
- **Recovered documents:** don't use anything in the Document Recovery pane, including its Close button; it can list the user's files. Close a recovered document that opened by itself, unsaved (`$d.Close(0)`), only if its full path is in a `%TEMP%\felix-qa-*` folder, its text matches the fixture and it has no unsaved edits. Check the path before reading any text. Otherwise leave it, stop work in that app and report.
- **Closing Word:** close your documents unsaved and check that no other documents or Protected View windows are open. If `NormalTemplate.Saved` is False, leave Word open with none of your documents in it, and report. If it's True, release every COM object, close Word with its X button (`CloseMainWindow`), and check the Normal.dotm hash after it exits. If the hash differs, report it and don't restore anything.
- **"Document Recovery task pane contains some recovered files" prompt:** the default, `No, remove the files`, can delete the user's work. Select `Yes, I want to view these files later`, zoom in to check, then click OK. If you can't confirm the choice, leave the prompt open and report. Do the same for similar Excel and PowerPoint prompts: keep the files.
- **Closing Excel or PowerPoint:** close your files unsaved, release every COM object, then use the X button. If the app stays open, stop and report.
- **If an Office app is still open at the end,** don't restore the Felix preferences: the restore re-imports the add-in keys. Run only `-Verify` and report what differs. Record a [pending restore](#pending-restores). Once the app has closed, follow step 3 of [Preference backup and restore](#preference-backup-and-restore), which checks the [First use gate](#first-use-gate).

## Large inputs

The Debug build is far slower than Release. Observed: a 100-record memory took about 25 s to open, 1,000 records over 3.5 min, 10,000 over 10 min; a 500-row tab-delimited glossary import took 2.5 min and 10,000 rows hung. Start at 100-500 records, give up after 3 minutes, and treat timings as Debug-only; re-time in a Release or Testing build when the case is about performance. An unattended Release timing: with no Felix running, start `C:\Program Files\Felix\Felix.exe` by path with the file as its argument (TMX, `.ftm`, `.fgloss`, Multiterm and Trados text load from the command line; tab-delimited text does not), then read the window title (`Set-QAWindow.ps1 -List`) or status bar (`Get-FelixView.ps1`) and the log timestamps, and stop it. A command-line `.ftm` load leaves the title at `Memory [New]`, so read the status bar. No COM: it would attach to that Felix or start the registered Debug build. For comparison, a 3.0.2 Release build imported 10,000 TMX units in about 10 s and loaded 10,000-record `.ftm`/`.fgloss` files within 1 s (`scripts/Measure-ReleaseLoad.ps1 -File <path> -Expect <title text> -Out <new result file>` polls the title, matches `-Expect` as plain text and stops only its own process. It uses the installed Felix unless `-Exe <full path to Felix.exe>` gives another. A title match doesn't prove that the load finished, so check the copied log or the status bar too. For `.ftm`, use the status bar). Before killing a hung Felix, copy `%LOCALAPPDATA%\Felix\logs\felix.log` into the case's evidence, since the next launch overwrites it.

## Keyboard and input checklist

- Probe `key` once at the start of a session. If it fails, don't retry it or `wait`.
- Keep a "needs a hand run" list in the run log: Ctrl shortcuts in Felix windows, Tab and Shift+Tab traversal, Ctrl+Return in editors, Ctrl+wheel zoom, F1, drag and drop onto the Memory window, and the Alt shortcuts, Ctrl+Enter (Excel) and Ctrl+Alt+E (PowerPoint) in the Office hosts. Use the Add-ins > Felix menu and the toolbar as stand-ins and say so in the result.
- File dialogs accept typing only in the File name box. Type the full path there, then click Open or Save. A combo list needs a few seconds to settle before an item click registers.

## Elevated (admin) steps

- **On the host, agents never elevate.** Anything that needs admin there (`register-felix.ps1 -Configuration ...`, installers, HKLM changes) is done by the user. In a guest test VM, get the user's approval for each elevation before you accept its UAC prompt (see [Driving the VM](#driving-the-vm)). Check whether the run needs any admin steps on the host at the **start**, while the user is still at the desk: run `register-felix.ps1 -Status` from the registered build's worktree (another worktree's copy shows `[other]` for the same paths, because the label compares them with its own repo), before anything else, and ask for any elevated step right away, not after a long build.
- Installing Felix on the host (any installer, including a release check) re-registers Felix.App and all three add-ins to `C:\Program Files\Felix`, silently replacing a `[repo Debug]` registration. Never assume the registration from an earlier session still holds.
- If an elevated PowerShell won't run scripts, give the user a command that applies to that one run and changes no policy. Match `-Platform` to Office (`x64` or `Win32`):
  `powershell -NoProfile -ExecutionPolicy Bypass -File "<build worktree>\tools\register-felix.ps1" -Configuration Debug -Platform <x64 or Win32>`
  Afterwards verify `-Status` shows `[repo Debug]` for all four entries yourself.
- With the user away, an unregistered or mis-registered target is BLOCKED (needs admin) and goes on the morning list; the restore at the end of a run (`-Configuration Installed`) always goes on the morning list.

## Placement, rules and template cases (Word)

- Request `felix.exe` access only after the Debug Felix is running (start it with `Start-Process` first); before that the request fails with "doesn't match any installed application".
- <a id="word-start-up-and-stray-documents"></a>**Word start-up and stray documents.** List the Word process's windows right after launching it (`Set-QAWindow.ps1 -ProcessId <winword> -List`); a dialog can sit off to the side under an overlay and blocks the document.
  - *`Word automatically saved changes to the Normal document template. Do you want to load it?`* Either answer changes user state (Yes loads the template, No discards its changes). Ask the user, or follow the run brief. If the brief says not to answer, leave the prompt and that Word alone (no click, no COM, no kill), stop Word work and report; to read the text without input, use UI Automation on the window handle. The prompt can come back in a later session even after a Yes, so in a Word session start Word before seeding Felix. Only if the user or the brief says which answer to give, give that one; neither answer is known to be safe. In that case pull the box into view with `Set-QAWindow.ps1 -ProcessId <winword> -Title 'Microsoft Word' -Left <x> -Top <y>`, write the answer given in the log entry and put it on the run's morning list.
  - *AutoRecovered documents* from earlier sessions reopen. Follow the recovered-document checks in [Opening and closing Office safely](#opening-and-closing-office-safely). Never save them, and don't touch a document outside a scratch folder.
  - *Save dialogs* (Word, Excel and Felix) open in the user's last folder and show their Recent Files. Always type the full scratch path in the File name box, and redact any crop showing Recent Files.
- Word, Felix menu route: Add-ins tab, click the first text of the paragraph (caret at the start), Felix menu, Look up Next. A triple-click selects the paragraph mark and reproduces GitHub #51 (score penalty, Get Translation merges paragraphs); use Look up Next from a caret instead.
- Make synthetic `.docx` files with `System.IO.Compression` (three parts: content types, rels, `word/document.xml`) and open them with `WINWORD.EXE "<path>"`. `Start-Process <file>.docx` opens an "Open with" window (`openwith.exe`) instead. Or use `New-QAOfficeFile.ps1`: pass `-Lines @('a','b')` when calling it from PowerShell with `&`, or `-LinesFile <file>` from bash or `powershell -File`, which can't pass a list. Close Word at the end as in [Opening and closing Office safely](#opening-and-closing-office-safely).
- The add-ins attach to a Felix that is already running, whichever Felix `register-felix.ps1 -Status` shows. Check that only one `felix` process exists after each lookup.
- `Capture-QAWindow.ps1` focuses the Felix window, so the next click in Word is dropped: click the Felix menu again and zoom to check it is open before choosing an item.
- A spin box in Preferences (Minimum Match Score, Max auto glossary add, Minimum fuzzy score) takes a typed value when its text is selected first (double-click it, or type straight away when the page opens with it selected), then OK. If a typed value doesn't stick, try again in Felix. Don't edit `felix_prefs.fprefx` yourself. After the [First use gate](#first-use-gate) has passed, you can use `Set-FelixPref.ps1` with Felix closed.
- Word lookups by toolbar: Look up Next from a caret at the start of a paragraph looks up that sentence, and each further click moves to the next sentence. To register a translation, type over the selected query and click Set As Translation; Get Glossary Entry is under Felix > Get Glossary Entry > Entry N. Clicking a misspelled word opens Word's spelling popup; the toolbar button still works with it open. Opening a second memory or glossary asks Merge or Separate: choose Separate to keep files apart (the newest is the top row and receives new records).
- Excel: Add-ins > Felix > Add Glossary registers the two-column table starting at the active cell into the MAIN glossary's top row.
- A Felix modal (Edit Record) does not block Word: lookups run behind it, so close dialogs before comparing views.
- File > Exit moves down as Recent Files grows (11 entries): zoom the menu before clicking. An unsaved scratch memory asks `Save File?`; choose No.
- Felix re-reads template `.txt` files on every render and the `jp` or `en` folder follows the UI language, but it reads `style.css` and `felix_rules.frules` only at startup. Follow [Hand edits](#hand-edits) for any of these files. Close Felix before editing `style.css` or `felix_rules.frules`, and restart it afterwards.
- The Rule Manager is blocked by GitHub #14 (`0x800401F3`). A hand-written `prefs\felix_rules.frules` (`<rules><rule><name/><source/><target/><sample/><enabled>1</enabled></rule></rules>`) exercises rule placement without it. Follow [Hand edits](#hand-edits).
- **Word by COM for setup and reading.** `$w = [Runtime.InteropServices.Marshal]::GetActiveObject('Word.Application')` attaches to the running Word without starting one. Read `$w.Selection.Text`/`Start`/`End` and `$w.ActiveDocument.Paragraphs(n).Range.Text` after each add-in command instead of zooming; set the caret or a selection with `$d.Range(a,b).Select()` and enter a translation with `Range.Text` (non-ASCII included) instead of dragging or typing. `$w.Documents.Item('<name>').Activate()` switches documents. Save with `$d.Save()`. Never `Quit()`. `Application.Activate()` from a script does not bring Word to the front (foreground lock): click a blank part of the page, then set the selection by COM again. Don't click the document name in the title bar: it opens a panel with an **Upload** button (if it opens, click a blank part of the page to close it).
- **Word menu clicks.** After a Felix dialog closes or Felix took focus, the first click on the Felix menu button is often dropped and a tiny empty popup appears under it: click a blank part of the page (not the document name), then the menu, and zoom before choosing an item. The Custom Toolbar buttons are more reliable; left to right they are Look up Current Selection, Look up Next, Get Translation, Get And Next, Set As Translation, Set And Next, then the mode button (Review Mode uses the same order for its commands). In the Translation Mode menu, the items from top to bottom are Auto Translate Selection, Translate to Fuzzy, Get, Get And Next, Set As, Set And Next, Look up Current, Look up Next, Extend, Find Concordance, Add to Glossary, Delete, Next, Previous, Get Glossary Entry, Save Memory, Switch mode and Preferences. The Review menu has two more rows at the top. Zoom in to read the item positions in each session and mode.
- **Dialogs that open out of reach.** Add-in and Felix dialogs (`Delete Record`, `ERROR`, Debug assertions, Felix Preferences, Save Memory) open centred on Word and can land under another app's always-on-top window or behind Word. `Set-QAWindow.ps1 -Left/-Top` uses `SetWindowPos` if the window isn't already there. It uses `MoveWindow` first only if `-Width` and `-Height` are also given (`MoveWindow` didn't move a `Delete Record` box). It prints whether the move worked; `Move-QADialog.ps1 -H <handle> -X -Y` does the same and prints the box text. The recipe: with a DPI-aware process, `SetWindowPos(h, HWND_TOPMOST, x, y, 0, 0, SWP_NOSIZE|SWP_NOACTIVATE)` then `SetWindowPos(h, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE)` moves it into view and above Word. List the Word process's windows too (`Set-QAWindow.ps1 -ProcessId <winword> -List`): the add-in's dialogs belong to Word, not Felix.
- **Word add-in preferences** live in `HKCU\Software\AssistantSuite\FelixWordInterface\PROPERTIES` (`PREFERRED_GUI_LANG`, `RAISE_FELIX`, `USE_TRANS_HISTORY`, `FORMAT_*`, `SEGMENT_END_CHARACTERS`, …) and Excel's in `FelixExcelInterface\PROPERTIES` (`PREFERRED_GUI_LANG`, `SEG_SKIP_NUMBERS`, `SEG_SKIP_DBYTE` 0xCA/0xCB/0xCC, `USE_TRANS_HISTORY`, …). `Backup-FelixPrefs.ps1` includes them in `assistantsuite.reg`. `Restore-FelixPrefs.ps1` refuses an older backup that doesn't have that file.
- **One document for many Word steps.** Replace a scratch document's `Content.Text` by COM, reset its direct formatting (`Font.Reset()`, `ParagraphFormat.Reset()`, `HighlightColorIndex=0`) and set the selection. This keeps one window, one ribbon and the same click positions. Don't change styles.
- **Reading the query.** After a lookup, `Felix.App` `Query` returns the rich text that Word sent, tags included. The Memory view's difference markup drops some tags: turn it off with Toggle Markup, then turn it back on.
- **Add-in preferences in Word.** After OK, check each changed value in `FelixWordInterface\PROPERTIES`. Selecting a Segmentation radio button can briefly show two buttons on, so zoom again. The End of Segment Characters box opens with its text selected; after restoring it, compare the code points with the backup, because several characters look alike.
- **Word layout.** Put Word at the top, with Memory and MAIN Glossary below it, clear of always-on-top windows. In Review Mode the toolbar buttons move slightly to the right. The menu ends with Look Up Current, Look Up Next, Extend, Concordance, Add to Glossary, Delete, Next, Previous, Get Glossary Entry, Save Memory, Switch mode and Preferences. Read the positions from a fresh zoom.
- **Save Memory** saves the top memory and the glossaries, not the other memories. After `Memories.Add()`, `Item(n)` may list the new memory last until a save, but it is already the top memory.
- **Glossary window Find.** Edit › Find › Concordance asks for text in its own dialog, then raises `atlwin.h` 3238 when it closes. A click on another window while the dialog is open returns `Input aborted (user interrupt)`. Word's Find Concordance searches memories only. Glossary Manager and Search Glossaries open wide: move them before clicking.
- **Typing 100 in Minimum fuzzy score** can leave 10. To set 100, type 99, click the up arrow and zoom before clicking OK.
- **Window order.** To check raising behaviour, walk `GetTopWindow(0)`/`GetWindow(h, GW_HWNDNEXT)` over visible windows and print the Felix and Word titles in order.
- **Office VBA** needs the Developer tab (it can be hidden, and showing it is an application-wide Word option: ask first) or Alt+F11, so the VBA cases are BLOCKED unless keys work.
- Dump instrumentation is quicker than reading the shipped markup: prepend one line of `{$var}` values (and `{% for record in records %}...{% endfor %}` for collections) to the template under test. Follow [Hand edits](#hand-edits), and afterwards put back only that one file. This isn't a full restore.

## Excel cases

- **Excel by COM for setup and reading.** `$x = [Runtime.InteropServices.Marshal]::GetActiveObject('Excel.Application')` attaches without starting Excel. Read `$x.ActiveCell.Address(0,0)`, `.Text`, `.Formula` and `$x.Selection.Address(0,0)` after each add-in command; select with `Range('A4:A5').Select()`; enter a committed edit with `Range.Value2` (non-ASCII included); make rich text with `Range.Characters(start,len).Font.Bold`, fills with `Interior.Color`, text boxes with `Shapes.AddTextbox` (select one by clicking its border). `Workbooks.Open(path)` opens more fixtures in the same instance. At the end `Workbook.Close($false)` each test workbook, check every `FullName` is under the scratch folder, then close Excel as in [Opening and closing Office safely](#opening-and-closing-office-safely). Never `Quit()`. A small scratch script that prints the `Get-FelixView.ps1` output and the active cell saves a zoom per step.
- **Each workbook has its own window and ribbon.** Place each new one with `Set-QAWindow.ps1 -ProcessId <excel> -Title '<name>*' -Left <x> -Top <y> -Width <w> -Height <h>`, then click its title bar (COM `Activate` does not bring it to the front) and its Add-ins tab; the tab's x position differs between windows (some lack Draw), so zoom the tab row first.
- **Felix menu clicks.** After a Felix command, the first click on the `Felix` menu button is often dropped, and an item clicked before the menu has faded in is lost: click the button, zoom to see the open menu, then click the item. From top to bottom the items are Add Glossary, Add Memory, Lookup, Look up Next, Set, Set And Next, Get, Get And Next, Next, Previous, Glossary, Auto Translate (Review: Auto Reflect Edits), Switch Menu and User Preferences. The custom toolbar, left to right: Lookup, Look up Next, Get, Get And Next, Set, Set And Next, mode (half green), help. In Review Mode the buttons move slightly to the right. Read the positions from a zoom.
- **Boxes the add-in raises belong to Excel**, not Felix (`ExcelAssist` `Auto Trans Workbook Done.`, `COM Error`, `ERROR`, Excel's save prompt, Debug assertions from `ExcelAssist.dll`) and open centred on the host, which can put them under another app's always-on-top window. While one is open the ribbon ignores clicks. List `Set-QAWindow.ps1 -ProcessId <excel> -List` and pull the box out with the `SetWindowPos` recipe above.
- **Shift+click** (computer-use click with the `shift` modifier) reached the add-in's `shift_key_is_pressed()` with `key` rejected, so the Auto Translate Shift (colour unmatched cells) variants can run.
- **Auto Translate** Sheet took about 5 s and All Workbooks about 20 s on three small workbooks; read the cells only after the done box appears. Exact-match oracles drift as cases register pairs (a Set in one case turns the next case's "fuzzy" cell into an exact match): check each fixture source with COM `Lookup` before relying on it.
- **Translation history and Keyboard Shortcuts** (#14) fail with `0x800401F3 Invalid class string`; the history object is only touched by Set in Translation Mode, Lookup in Review Mode, Auto Reflect Edits and workbook close, so turn `Use translation history` off again before other cases.
- **Felix's memory Save As `Excel files (*.xls)`** in the Debug build loops on `atluser.h` 610/611 and starts a hidden Excel (`Book1`); skip it in Debug. If a hidden Excel is left running, record its process ID and parent: end it only if its parent is the Felix this session started, following [Ending an Office app you started](#ending-an-office-app-you-started); otherwise report it.
- **Switch modes in the first workbook window.** After a switch made in a later window, that window kept the old label and icons, and its toolbar Lookup did nothing. Its Felix menu worked, so use that there. To check the mode, run Felix › Lookup on a known target: only Review Mode finds it at 100%.
- **Don't run Look up Next from the last used column when it is column 30 or later:** the Debug build would assert in Excel (`UsedColumns > activeCell->Column()`, from the code).
- **Memory export to Excel on Release 3.0.2** worked in about 1 s. It started a hidden Excel (`/automation -Embedding`) that closed by itself within about 15 s, while the session's own Excel stayed open. Before clicking Save, start a background loop that records Excel process IDs, start times and command lines. Type the path in two parts of 16 characters or fewer, and check the whole path before saving.
- After Felix is stopped or exits, the add-in reconnects to the next Felix on its next command (it starts the registered one if none runs), so relaunch Felix by path first and re-seed by COM.

## PowerPoint cases

- **Decks by COM.** Build decks **before** PowerPoint starts. `scripts/New-QAPptDeck.ps1 -Out <full path of a new .pptx> -Deck '<slide>||<slide>'` builds a deck with `PowerPoint.Application` (`Presentations.Add(0)`, blank layout `CustomLayouts.Item(7)`, `Slides.AddSlide`, `Shapes.AddTextbox`, `Shapes.Range(names).Group()`, `SaveAs`, `Close`). Boxes are separated by `|`; `@x,y:` places a box (points), `G:` puts it in the slide's group. It refuses to run while any PowerPoint is open, yours included. It starts a hidden PowerPoint, closes only its own presentation, releases every COM object, and never calls `Quit()` or stops a process. The hidden PowerPoint normally exits by itself; if one is still running, the script reports it: leave it alone. PowerPoint runs as one process, so if the user opens it just before the COM object is created, the script can attach to it. It then adds nothing unless there is exactly one process, it is hidden and it has no open presentations, but an app that is still starting could pass those checks. If a deck is needed while PowerPoint is open, build it without PowerPoint (below). Pass the slides as one string: `powershell -File` joins a `string[]` argument into one string. Non-ASCII text must come from a UTF-8-with-BOM script that calls it in-process (`& New-QAPptDeck.ps1 ...`), not from the command line.
- **Reading and selecting by COM.** Attach only to a PowerPoint this session started, after the process ID check below. `$app = [Runtime.InteropServices.Marshal]::GetActiveObject('PowerPoint.Application')`; `$app.ActiveWindow.Selection.Type` (3 = text), `.TextRange.Text/Start/Length`, `.ShapeRange.Item(1).Name`; select with `$w.View.GotoSlide(n)` then `Shapes.Item(k).TextFrame.TextRange.Characters(start, len).Select()` (len 0 = caret), or `GroupItems.Item(i)` inside a group; set a target with `Selection.TextRange.Text = '...'` (it stays selected). Open more decks with `POWERPNT.EXE "<path>"` (goes to the running instance) and close with `$p.Saved = -1; $p.Close()`. Never `Quit()`.
- **Check the PowerPoint process ID.** `Application.HWND` and `DocumentWindow.HWND` can't be read from PowerShell. Dot-source `scripts/Get-ComServerPid.ps1` and, before any other COM call, check `Test-ComServerPid (Get-ComServerPid $app) <your process ID>` and that only one PowerPoint process is running. The test is false for process IDs of 65535 and above, because the reference has room for only 16 bits. Microsoft's MS-DCOM specification describes the marshalled reference but doesn't say that it holds a process ID, so this limit is unverified. If the test is false, don't use that reference: release it and treat the case as BLOCKED. Never compare only the low 16 bits. Make a failed check `throw`: `exit` in a dot-sourced script doesn't stop the caller.
- **Clipboard.** From the source, the add-in copies the clipboard and puts it back when it loads and on each mode switch, which can lose some formats. If the clipboard must not change, plan for this before starting PowerPoint, and avoid mode switches. Compare `GetClipboardSequenceNumber` before and after: a change means something wrote to the clipboard, but not what or whether the contents changed.
- **Build a deck without PowerPoint.** Do this if PowerPoint is already open, or if only one start is allowed: `New-QAPptDeck.ps1` won't run in the first case and uses a start in the second. Edit the package of a saved deck instead (slides, slide relationships, content types and `presentation.xml`), and check that every XML part parses. Give script functions Verb-Noun names: `Rd` runs `Remove-Item`.
- **Preferences checks.** Read the dialog's buttons with `BM_GETCHECK` (0xF0): 202 English, 206 Japanese, 209 next slide, 208 top of slide, 207 Ask me, 211 Raise. After OK, the registry holds the language and end-of-slide IDs. Move the dialog clear of PowerPoint. The Japanese dialog is smaller, so find its buttons again. After choosing Japanese, the mode item stays in English.
- **Restart PowerPoint per deck.** After the first deck window of a PowerPoint process is closed, every mode switch fails with `0x800A01A8` (#79), so run one Review Mode deck per session, or reuse that deck by changing its content by COM. Starting PowerPoint again needs the run brief's permission. Close it as in [Opening and closing Office safely](#opening-and-closing-office-safely).
- **Ribbon.** Add-ins tab, `Felix` menu and the custom toolbar (left to right: Lookup, Look up Next, Get, Get And Next, Set, Set And Next, mode, help). From top to bottom the menu items are Translate to Fuzzy, four Get and Set items (the labels of the second and third swap after a mode switch, #80), Lookup, Look up Next, Extend, Find Concordance, Add Glossary Entry, Delete, Next, Previous, Glossary... (submenu Entry 0-9, then Get Glossary Entry...), Save Memory, Help, Switch Menu to Japanese, mode and User Preferences. Zoom in to check each label. The first click after a dialog or focus change is often dropped: zoom before choosing an item. PowerPoint switches the ribbon back to Home after some clicks (a Ctrl+click on a thumbnail, a new deck): zoom the tab row first, because the Felix menu position is Home's Paste button, and the add-in leaves its toolbar icon bitmap on the clipboard, so a stray click pastes that icon onto the slide.
- **Dialogs belong to POWERPNT.EXE** (`Enter Glossary Entry`, `End of Slide Reached`, `ERROR`, Felix User Preferences, Debug assertions from `PowerPointAssist.dll`) and open centred on PowerPoint, often under an always-on-top window; list them with `Set-QAWindow.ps1 -ProcessId <powerpnt> -List` and pull them out with the `SetWindowPos` recipe. Felix's own `ERROR` (for example `No query`) belongs to Felix.
- **Preferences** of the PowerPoint add-in are stored in `HKCU\Software\AssistantSuite\FelixWordInterface\PROPERTIES`, shared with Word (#82); the restore covers it (see the [First use gate](#first-use-gate)). `End of Slide Reached` › Don't ask me again stores `NAVIGATION_RULE` there too.
- **Mode menu label.** After Felix > To Review Mode the toolbar icons change and Translate to Fuzzy greys out, but the mode menu item still reads `To Review Mode` (it should read the way back). Judge the current mode from the toolbar icons and the greyed item, not from the menu text.
- **Raise Felix** can be checked without screenshots: walk the z-order (`GetTopWindow`/`GetWindow`) after a toolbar Lookup.

## Fewer clicks

Keep the GUI for the behavior under test. Do setup and most verification by script:

- **Memories and glossaries.** `New-QAMemory.ps1` writes TMX for import. For native `.ftm`/`.fgloss`, copy files Felix saved earlier in the run (shape rules are in [evidence](evidence.md)).
- **Preferences.** Until the [First use gate](#first-use-gate) has passed, change settings in Felix, not by script or with `reg.exe`. `-List` is always allowed; it hides private values. Once the gate has passed and Felix is closed, `Set-FelixPref.ps1 -Set 'section/name=value',...` edits `%LOCALAPPDATA%\Felix\prefs\felix_prefs.fprefx`. Felix reads the file at startup and rewrites it at exit. Window placement, recent files, `PREFERRED_GUILANG` and `UPDATE_CHECK` are in the registry key, which `reg.exe` can set while Felix is closed (only after the gate has passed). Confirm one changed value in the Preferences dialog after launch.
- **Office documents.** `New-QAOfficeFile.ps1` writes `.docx` (paragraphs with `[b]`, `[i]`, `[u]`, `[br]` and tabs) and `.xlsx` (tab-separated rows, `#sheet <name>` for more sheets) without starting Office. Open with `WINWORD.EXE "<path>"` or `EXCEL.EXE "<path>"`. For PowerPoint, build decks with `New-QAPptDeck.ps1` before PowerPoint starts (see [PowerPoint cases](#powerpoint-cases)).
- **Verification by file.** After a save, parse the `.ftm`, `.fgloss` or TMX with `[xml]` and compare counts and fields. Read `felix.log` (copy it first) for `Wrote N records`, `Loaded N records` and error text. Unzip a saved Office document to read the inserted text.
- **Felix.App COM.** Read and change Felix's state from PowerShell; see [Scripting Felix over COM](#scripting-felix-over-com).
- **Imports through File › Open.** The Memory window imports a TMX when you type the `.tmx` path with the default file type. The Glossary window picks the importer from the **file type list, not the extension**: choose `Tab-separated text files (*.txt)` (open the list, wait about 3 s, then click the item; zoom to confirm) before typing the path, or a `.txt` gives `Exception` / `The file is empty or corrupt`. In Debug, 600 TMX records took 3 to 6 min and 600 tab-delimited glossary rows about 2 min; the window title changes to the file name when the import ends. Poll the title with `Set-QAWindow.ps1 -List` rather than `Get-FelixView.ps1` or COM, which wait on the busy UI thread.
- **Restart after a UI language switch.** After Tools › UI to Japanese / UI to English, imports in the same Felix raise Debug `atluser.h` 610/611 repeatedly (after every record of a glossary import). Do language cases last, or exit and relaunch before the next import.
- **Update prompt and first launch.** The automatic update prompt is skipped while `properties_general/first_launch` is `true`, and Felix clears it when its main window is destroyed at exit (File › Exit; a killed Felix never clears it). If the backup has it `true`, the first launch after a restore (see the [First use gate](#first-use-gate)) shows no prompt: exit once and relaunch.
- **Search and Replace by GUI.** The binoculars button opens `Search Translation Memories` (`Search Glossaries` from the Glossary window) far to the right on a large display: move it with `Set-QAWindow.ps1 -ProcessId <felix> -Title 'Search*' -Left <x> -Top <y>`. Per command: New Search (clears the filters), click the box, `type` the command, click Search, then read the result with `Get-FelixView.ps1 -Title 'Search*'` (`n to m of N`, `No Matches`) instead of a screenshot. Replace has From/To fields (triple-click selects their text) and Replace All reports `Made N replacements.`; verify by Felix.App `Records`. Both search windows can be open at once and look alike: check the title before typing.
- **Short `type` strings.** Up to 16 characters went as keystrokes; 17 or more went through the clipboard. Split a long command into two `type` calls (`reliability` then `-gte:5`). In file dialogs, `%TEMP%\...` is expanded in the File name box. The dialog reopens in the last folder, which can be the user's own, so type the full path.
- **Win32 text boxes.** To replace a File name, click at its end, wait 1 s, Shift+click at its start, zoom to confirm the selection, then `type`; after changing the type list the first attempt is often lost. Language combo boxes: open, wait 2 s, scroll, wait 2 s, zoom, then click the item (the list repaints late).
- **Save As names.** A triple-click may not select the suggested name, so typing can add your path to the end of it. Use click at the end and Shift+click at the start, check that the whole name is selected, and check the full path before Save.
- **Set-FelixPref.ps1.** Don't use `-Set` on the live file until the [First use gate](#first-use-gate) has passed: change settings in Felix instead. It's allowed on a copy (`-PrefsFile`) with Felix closed, and in the supervised First use steps. `-Set` always needs Felix closed, even for a dry run on a copy (`-PrefsFile`), because a path can't show whether a file is the live one. `-List` doesn't. `-Set` writes all the changes to one new file. Just before that replaces the old file, it checks the new file, the kept copy and the old file. It then reads the result back, and prints the changes only if every check passes, so shortening its output can't lose a change. After a failure, it puts nothing back. It says whether the file **was not changed** (only if its bytes match what was first read), **has changed**, **is MISSING**, **couldn't be read**, or **was replaced, but it now differs**. It names the kept copy in `%LOCALAPPDATA%\FelixQA\prefs-before\`, and any `felix_prefs.fprefx.new-*` still there. Both are private (see [Preference backup and restore](#preference-backup-and-restore)). If the file is missing or couldn't be read, don't start Felix or delete anything, and tell the user: the new file may be needed. If it has changed, check it, the copy, and whether Felix is running, before doing anything else. If `-Set` was interrupted, look for a `.new-*` file and check that the preferences file is still there. Saving can change the XML declaration and how some characters are written, but not the values. That Felix reads the result is checked only in [First use](#first-use). Neither `-List` nor `-Set` prints the value of `user_name` or anything under `credentials`, but other values, such as file paths, can also be private: check the output before sharing it. Change lists (such as `qc_glosses`) in Felix. If it can't read the file as UTF-8 (a non-ASCII `user_name` can cause this), change the settings in Felix. After using `-Set` on the live file, check every changed value with `-List` before launching Felix.
- **Desktop shell in front.** If clicks are refused because the desktop shell is in front, stop and check the front window and for new input (`GetLastInputInfo`). Your own clicks and screenshots can count as input, so the idle time alone doesn't show whether the user is there. If nothing suggests the user is there, bring your own window forward with `Set-QAWindow.ps1`. Don't ask for File Explorer access or use `open_application` (it can start a second Felix). If Windows' "not responding" window covers Felix, File > Exit can't be reached: follow the run brief.
- **Tab-separated import timing.** These imports leave the title as `MAIN Glossary [New]`. Use the status bar text `Loaded N records` as the end point, and test the watcher first (one Release 3.0.2 run took 8.61 s for 10,000 ASCII rows).
- **Clipboard tests.** Read `GetClipboardSequenceNumber` just before and after each Cut or Paste, and compare the result with a script that prints only yes or no. Don't take a screenshot after Paste until that check passes, in case the user copied something in the meantime.
- **Prefs race at exit.** Felix rewrites `felix_prefs.fprefx` as it exits. Use `-Set` on the live file only if the [First use gate](#first-use-gate) has passed. After File › Exit wait until `Get-Process felix` is empty plus a few seconds, run `Set-FelixPref.ps1 -Set`, and confirm with `-List`; one change made right after Exit was overwritten.
- **Exports re-point the item.** Save As in a non-native format (TMX, Trados text, Multiterm, Excel) makes the open memory or glossary point at the export. With load-previous on, the next start loads that file as native and shows `Exception ... The file is empty or corrupt` (#98). Turn load-previous off in Felix's Preferences before you close it after an export. You can use `Set-FelixPref.ps1` with Felix closed only if the [First use gate](#first-use-gate) has passed.
- **Second glossary window.** In the Memory window choose File > New > New Glossary; it opens a new glossary window that becomes the top glossary (`Glossaries.Item(1)`). `Glossaries.Load` always goes to MAIN, so load a file into the second window with File > Open in that window and the full path typed in the File name box. A memory-level `Save Memory` prompts for an empty secondary glossary every time.
- **Copy and paste without keys.** In the Felix HTML view, double-click the word (or select by drag), right-click > Copy (the first right-click can come back `user interrupt`; repeat once), then set the Word caret by COM (`$d.Range(a,a).Select()`) and use Home > Paste. Check the pasted text by COM. Selecting in the view and Edit-menu Copy work the same way.
- **Algorithm codes.** `Set-FelixPref.ps1 -List` shows `properties_algorithm/match_algo`: 261 = Character based, 262 = Word based, 263 = Auto detect (`IDC_ALGO_CHAR`, `IDC_ALGO_WORD`, `IDC_ALGO_AUTO` in `Felix/resource.h`). Change it in Felix. You can use `-Set` with Felix closed only if the [First use gate](#first-use-gate) has passed.
- **Get Glossary Entry numbering.** The submenu lists `Entry 0 (Alt + 0)` to `Entry 9`, but the glossary view numbers matches from `1.`. Entry 1 to 9 insert the match shown as `1.` to `9.`; Entry 0 is the tenth. COM `GlossMatch(i)` is 1-based as well.
- **Release build by GUI.** COM can't drive the installed Release Felix (it would start the registered Debug one). Grant `Felix` (it resolves to `C:\Program Files\Felix\Felix.exe`), start it by path, and use the same window layout and dialog positions as the Debug build.
- **What the windows show.** `scripts/Get-FelixView.ps1` prints each Felix process's ID and path, then each window's title, status bar and view text (or `-Html` markup). Use `-ProcessId` to read one process. It works without a screenshot or any input.
- **Accessible names.** Use `scripts/Get-QAUia.ps1 -Handle <h>` (native UI Automation, read-only). Don't use the .NET `System.Windows.Automation` client for this: it returned `Pane` for every Felix dialog control. If a tool reports every control as the same type, don't draw conclusions from it.
- **Three-state checkboxes.** In the old Memory Manager's Advanced dialog, Batch Validate and Locked go from checked to a third state, then to unchecked. The third state changes nothing. Check the state with `BM_GETCHECK` (0 unchecked, 1 checked, 2 third state) before OK, and leave at least 1 s between clicks.

## Scripting Felix over COM

Checked against the 3.0.2 Debug Win32 build.

- **Bitness doesn't matter.** Felix.App is a Win32 local server (CLSID only under `WOW6432Node`). Both 64-bit and 32-bit Windows PowerShell 5.1 create it, and the C++ sample worked as x64 and x86. Both attach to the same running Felix.
- **Which Felix.** `New-Object -ComObject Felix.App` attaches to a running Felix whatever its path, or starts the registered one (`register-felix.ps1 -Status`) with `-Embedding`. Check `Get-Process felix | select Id,Path` before and after. Every COM start logs `Failed to register COM server` `0x80070005`; ignore it.
- **Lifetime.** A COM-started Felix is hidden. If it is never made visible, it exits by itself a few seconds after the last client releases. After `Visible = $true` it stays running until `Quit()`. `Quit()` closes it in 1-3 s without save prompts (unsaved scratch data is lost). Don't end a run with `New-Object Felix.App` and `Quit()`: it can close another session's Felix and lose its unsaved data, or start a new Felix. See [Closing Felix at the end](#closing-felix-at-the-end).
- **One call per PowerShell process.** Each PowerShell tool call is a new process, so the COM objects go away when it ends; Felix keeps its state between calls. Release explicitly in long scripts: `[Runtime.InteropServices.Marshal]::FinalReleaseComObject($o)`.
- **Translating VBA.** Methods need parentheses and commas (`$f.AddMemoryEntry("s","t","c")`, `$f.Lookup("q")`); properties assign directly (`$f.Trans = "x"`); `For Each r In mem.Records` becomes `foreach ($r in $mem.Records)`; parameterized properties are called like methods (`$f.GlossMatch(1)`, `$app2.Memories.Item(1)`). Collections are 1-based; `Item(0)` gives `0x80070057` and `Item(Count+1)` `0x80004005`.
- **Calls that block on a dialog.** `DeleteMemEntry` (Delete Record Yes/No), `LoadMemory`/`LoadGlossary` while something is loaded (Merge dialog), `App.Save` when a memory has no file (Save As dialog, after the call returns) and `Memory.Save` on a never-saved memory (Debug assertions). The script waits until the dialog is answered. Prefer `App2.Memories.Load(path)` / `App2.Glossaries.Load(path)` (no prompt) and `Memory.SaveAs(path)`. Run a call that may prompt in a separate process (`Start-Process powershell -File ... -RedirectStandardOutput ...`) and check `Set-QAWindow.ps1 -List` for a new dialog; move it clear of other windows with `Set-QAWindow.ps1 -ProcessId <felix> -Title '<dialog>' -Left <x> -Top <y>` and answer it with a computer-use click.
- **Don't trust these for state.** `App2.ActiveMemory` and `ActiveGlossary` return empty objects (#76); use `App2.Memories.Item(1)` (the top memory, the newest loaded) and `App2.Glossaries.Item(1)`. Setting `App2.CurrentMatch` or `SearchResult.Record` does nothing. `GlossMatch(i)` returns the first entry for any out-of-range `i`. `ReflectChanges` renumbers the record (#75).
- **Reading state.** `Lookup` then `NumMatches`, `Score` (0 to 1), `Trans`, `App2.CurrentMatches` (each has `Score`, `MemoryName`, `Record`); `Memories.Item(n).Records` for the records (`Id`, `Source`, `Trans`, `Context`, `CreatedBy`, `Validated`, `Reliability`, `PlainSource`). A `Record` from a `Records` collection is live: setting its properties changes the loaded memory. Compare with the saved file by `[xml]` (elements `record/source`, `trans`, `context`, `creator`, `validated`).
- **Script files with non-ASCII text** must be saved as UTF-8 with BOM, or Windows PowerShell 5.1 misreads them. Output redirected from a child `powershell` process loses non-ASCII characters; write results with `Out-File -Encoding utf8` inside the script.
- **Window bounds.** `App2.MemoryWindow` / `GlossaryWindow` `Left/Top/Width/Height` are in Felix's DPI-unaware units (physical pixels / the display scale); `Set-QAWindow.ps1 -List` gives physical pixels. `Raise()` brings the window up without focusing it. The Glossary window is owned by the Memory window and always sits above it.
- **Load takes native files only.** `App2.Memories.Load` and `Glossaries.Load` accept `.ftm`/`.fgloss`; a TMX or tab-delimited `.txt` fails with `The file is empty or corrupt`. Import those through the GUI (below), then `SaveAs` by COM to get a native copy for later cases.
- **Seeding metadata.** `AddMemoryEntry` then setting `CreatedBy`, `DateCreated`, `Reliability`, `RefCount`, `Validated`, `LastModified` and last `ModifiedBy` on the live `Records` gives controlled search fixtures, and `SaveAs` keeps them. Assign COM collections directly (`$c = $a2.Memories`), not from an `if` expression, which enumerates them. `Memory.SaveAs("x.tmx")` writes native `.ftm` XML whatever the extension.
- **Reads that may hang.** A `foreach` over `Records` hung once after Glossary Edit Mode while a Debug `vector iterators incompatible` assertion waited (Ignore then crashed Felix). Run COM reads that follow GUI edits in `Start-Job` with `Wait-Job -Timeout 30`.
- **Don't read `.Records` again inside a loop over the same object's `.Records`.** In Debug, a second read of a glossary's `.Records` gave `vector` 203, and Ignore crashed Felix (2 of 2 tries). Read the count and other values before or after the loop, and don't read `.Records` again on that object inside it. A second client's `SaveAs` during a loop didn't cause it (1 of 1).
- **Clear methods.** `ClearMemories` empties the top memory and every glossary, a secondary glossary window included; `ClearGlossaries` empties the top glossary. Neither unloads; the emptied item loses its file name. `App2.Memories.Clear()` unloads all memories.

## Driving the VM

Use the VirtualBox VM that the user names. `<vm>` is its name and `<share>` is the host folder it shares with the guest, preferably read-only in the guest. VBoxManage covers screenshots (`controlvm <vm> screenshotpng <file>`) and keys (`keyboardputscancode`, `keyboardputstring`). It has no mouse command, so use `scripts/Invoke-VMMouse.ps1` (VirtualBox COM, absolute pointer): `-VM` is required, `-X/-Y` are pixels in the screenshot image, `-Action` is `Move`, `Click`, `DoubleClick`, `RightClick`, `Drag` (with `-ToX/-ToY`) or `Scroll` (with `-Delta`), and `-Screenshot <path>` saves a PNG afterwards. Positive `-Delta` is meant to scroll up, but that hasn't been confirmed: check which way the page moves and change the sign if needed. Example: `Invoke-VMMouse.ps1 -VM <vm> -X 640 -Y 400 -Action Click -Screenshot <scratch folder>\after.png`. Take a screenshot first and read the coordinates from it. It stops with an error if the VM isn't running, the point is off-screen, or absolute mouse isn't supported.

- **Run guest work as one script, not GUI steps.** Put a PowerShell helper and a one-line `.cmd` wrapper in `<share>`. Start the wrapper from Win+R in the guest (scancodes `e0 5b 13 93 e0 db`), typing one character about every 420 ms. Write the output to a separate writable share, and use UNC paths (`\\VBOXSVR\<share name>\...`) inside the script: an elevated process doesn't see mapped drives. Useful steps are an inventory (files with hashes, Felix.App, add-in keys in both registry views, file types, Start menu, `%LOCALAPPDATA%\Felix`, HKCU), a silent install or uninstall with `/LOG`, and adding test data through Felix.App.
- **UAC in the guest.** Before you start anything that elevates, tell the user what it will run and get their approval for that elevation. This applies only to the test VM; on the host, agents never elevate. If the prompt asks for a password, stop: the user must enter it. Otherwise wait for the prompt, which can take several seconds, take a screenshot, check that it names the approved program, and find Yes in that screenshot. Don't reuse coordinates.
- **Old Inno Setup 5 installers (Felix 2.0)** fail from the mapped share (`ShellExecuteEx failed; code 3`) because they relaunch themselves elevated. Copy them to a local folder first.
- **Blank display:** `screenshotpng` fails with `E_FAIL` after the guest turns its display off; send a Shift scancode (`2a aa`) and retry.
- **Shut down** with `shutdown /s /t 0` from Win+R; `controlvm acpipowerbutton` can be ignored by a guest. Windows may install a pending update first (5+ minutes, "keep your computer on"); poll `showvminfo --machinereadable` for `VMState="poweroff"` and don't power off hard.
- **Felix.App inside the VM:** save memories with `App2.Memories.Item(1).SaveAs(path)` (1-based), not `App2.ActiveMemory` (#76: an empty object).
