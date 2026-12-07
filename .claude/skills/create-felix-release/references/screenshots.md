# Release screenshots

Screenshots go in the release notes where a picture tells the user something the sentence can't: what a new or changed message, dialog, menu or label looks like, and where to find it. They are committed to the repository and shown in the release body from URLs pinned to the tag.

## 1. Choose what to show

List the notes' items and mark each one. Show a change when it is **visible in the UI and the user will meet it**:

- a new or reworded message or dialog (3.0.3 examples: Find's "No more matches. Click Find to start again from the first match." (#111); Word's status bar message when a selection crosses a table cell (#73); the locked-memory message after Edit or Delete (#83));
- a menu, toolbar or label that now reads correctly, in each language it changed in (PowerPoint's "To Review Mode"/"To Translation Mode" item in English and Japanese, #105);
- a field or setting the user has to find (the minimum score box accepting 100, #102);
- a new feature's main window or dialog.

Don't show: record IDs, scripting, import/export internals, Debug builds, crashes that no longer happen, or anything that only looks like the old version. Usually 3 to 8 images per release; fewer is fine. When in doubt, leave it out. Show the user the list with a one-line reason for each before capturing.

## 2. Capture

- **Build:** the Release build that ships: the CI installer from the commit to be tagged (step 5), installed on the Office PC or the clean VM. Never a Debug build (it shows Debug-only dialogs and the "Debug" title). If an existing image in `qa-runs/` shows the final behaviour in a Release build of the same code, it may be reused after the review below.
- **Data:** a new synthetic memory and glossary with short, readable example text (for example "Hello world" / "こんにちは世界"). Never the user's files, and no file names, paths or user names that identify anyone. Set Preferences' user name to a neutral name such as `Translator` for the capture, then restore the backup.
- **Setup:** follow the `felix-user-testing` skill's environment rules (prefs backup and restore, one Felix, Office safety, display choice).
- **Tool:** capture one window with the shared script, which handles display scaling:

  ```powershell
  powershell -NoProfile -ExecutionPolicy Bypass -File .claude/skills/felix-user-testing/scripts/Capture-QAWindow.ps1 -Title '<exact window title>' -OutputPath qa-runs/<version>-release/screenshots/<name>.png -Pad 0
  ```

  For a part of a window (a status bar, a menu), use `Capture-QACrop.ps1` with physical-pixel coordinates from `Set-QAWindow.ps1 -List`. Open menus by click, then capture the region.
- **Names:** `<issue>-<what>[-ja].png`, lowercase, for example `111-find-no-more-matches.png`, `105-ppt-mode-item-ja.png`.
- **Size:** crop to the window or the part that matters. Aim for under 300 KB and under about 1600 px wide; crop tighter rather than shrinking text.

## 3. Review every image

Zoom in on each image and check, before showing it to anyone:

- nothing private: no real user name, account, e-mail, Windows user folder in a path, recent-files list, other apps' content, taskbar or notifications;
- only synthetic data, readable and correct;
- the window is the Release build of `<version>` (title, no Debug artefacts), in the language the caption says;
- nothing overlaps it, and the thing the caption talks about is visible.

Retake rather than edit. Then show the user the set (file, caption, where it goes in the notes) and wait for approval of those exact files. Only approved files are copied, never the `qa-runs/` folder:

```powershell
New-Item -ItemType Directory -Force docs/images/releases/<version> | Out-Null
Copy-Item qa-runs/<version>-release/screenshots/<name>.png docs/images/releases/<version>/
```

## 4. Put them in the notes

Release bodies need absolute URLs. Pin each one to the tag, so the image matches the release forever, and size it with an `<img>` tag (captures from a high-DPI display are large). Put it under its bullet, indented two spaces and after a blank line, so it stays inside the list item:

```markdown
- **Find on the Replace page no longer skips matches** ([#111](https://github.com/ginstrom/felix-cat/issues/111)). ... Now it says "No more matches. Click Find to start again from the first match." ...

  <img src="https://raw.githubusercontent.com/ginstrom/felix-cat/v<version>/docs/images/releases/<version>/111-find-no-more-matches.png" alt="The Replace page after the last match, showing 'No more matches. Click Find to start again from the first match.'" width="560">
```

- `alt` says what the image shows, including the quoted text, for readers who can't see it.
- `width` 400 to 700, so text in the image is about the size of the page's text.
- Don't upload images as release assets (the assets are the installer and `SHA256SUMS.txt`), and don't use web-UI attachment links (not reproducible from the repo).

The URLs answer 404 until the tag is pushed. Before tagging, check that every referenced file is in the commit to be tagged:

```powershell
$notes = Get-Content setup\release-notes-<version>.md -Raw -Encoding UTF8
[regex]::Matches($notes, 'docs/images/releases/[^\s"\)]+\.png') | ForEach-Object Value | Sort-Object -Unique |
  ForEach-Object { git cat-file -e "<commit>:$_" 2>$null; if ($LASTEXITCODE) { "MISSING $_" } else { "ok      $_" } }
```

To preview before tagging, push the branch, then view the notes with `/v<version>/` replaced by `/<branch>/` in the URLs (for example in the PR description).

If a screenshot turns out to be needed after the tag is pushed, don't move the tag: commit the image to `main` and pin its URL to that commit's full SHA instead.

## Check the links

On the draft (step 7), every image must load:

```powershell
$body = gh release view v<version> --repo ginstrom/felix-cat --json body -q .body
$urls = [regex]::Matches($body, 'https://raw\.githubusercontent\.com/[^\s"\)]+\.png') | ForEach-Object Value | Sort-Object -Unique
foreach ($u in $urls) {
  try { $r = Invoke-WebRequest $u -Method Head -UseBasicParsing; "{0} {1} {2}" -f $r.StatusCode, $r.Headers['Content-Type'], $u }
  catch { "FAIL $u : $($_.Exception.Message)" }
}
```

Then open the draft in the browser pane and look at the images in place.
