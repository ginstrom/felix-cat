<!-- Notes for the v3.0.1 GitHub release. release.yml uses this file
     (setup\release-notes-<version>.md) as the start of the draft release's
     notes and appends the generated "Installing and verifying" section. -->
Felix 3.0.1 is a maintenance release of [Felix 3.0](https://github.com/ginstrom/felix-cat/releases/tag/v3.0).

## Download and install

Download **Felix_Setup_3.0.1.exe** below and run it. It needs:

- 64-bit Windows 10 or 11, and administrator rights to install;
- 64-bit Microsoft Office (Microsoft 365, Office 2021 or 2024) for the Word, Excel and PowerPoint add-ins.

For what to do about Windows security warnings, and how to verify your download, see [Installing Felix](https://github.com/ginstrom/felix-cat#installing-felix).

**Upgrading from 3.0:** run the new installer; it updates Felix in place, keeping your settings and add-in choices.

**Upgrading from 2.0:** see the [3.0 release notes](https://github.com/ginstrom/felix-cat/releases/tag/v3.0#upgrading-from-felix-20). Uninstall 2.0 first, after backing up `%LOCALAPPDATA%\Felix` if you customized it.

## What's new since 3.0

- **The user manual is back online**, in [English](https://ginstrom.github.io/felix-cat/manual/en/) and [Japanese](https://ginstrom.github.io/felix-cat/manual/jp/).
- **Help links work again.** Felix's Help menu, the FAQ link and the Word, Excel and PowerPoint add-ins' help open the new online manual; they used to point at felix-cat.com, which is offline. The Japanese interface now opens the Japanese manual.
- **Help > Check Updates works again.** In 3.0 it did nothing. Felix now asks GitHub for the latest release itself. The first time you start Felix it asks whether to check automatically. If you say yes, it checks about every two weeks and tells you only when a new version is out. It sends only its version number (see Privacy, below).
- **Word concordance searches work with a whole paragraph selected** ([#1](https://github.com/ginstrom/felix-cat/issues/1)). Find Concordance and Translation Concordance no longer come back empty when your selection includes the paragraph mark.
- **Felix shortcuts no longer fire inside dialogs** ([#2](https://github.com/ginstrom/felix-cat/issues/2)). In Excel, Word and PowerPoint, pressing Alt+N in the "save changes?" prompt (or any other dialog) no longer launches Felix.
- **Excel's formula bar updates right away** ([#3](https://github.com/ginstrom/felix-cat/issues/3)). After Get Translation or inserting a glossary entry, the formula bar shows the new text instead of the old. The same goes for Auto Translate.
- **Two-key shortcuts no longer type a stray letter.** If you press Alt+M, C (Find Concordance) with nothing selected, the "c" is no longer typed into your document.
- **PowerPoint concordance searches work with a whole paragraph selected**, as in Word.
- **Shortcuts no longer fail with a COM error when you type fast** ([#8](https://github.com/ginstrom/felix-cat/issues/8)). In Word, Excel and PowerPoint, Felix shortcuts (for example Look up Next and Previous Translation) are queued and run in order instead of sometimes failing with "illegal to call out while inside message filter".
- **Word's Alt+0 to Alt+9 glossary shortcuts work after switching back to Word from another window** ([#9](https://github.com/ginstrom/felix-cat/issues/9)). Alt+1 no longer opens the AutoSave prompt.
- **Excel's formula bar follows Auto Translate** ([#10](https://github.com/ginstrom/felix-cat/issues/10)). The formula bar shows the translation for the active cell as soon as it is written, instead of the source text until the command ends.
- **PowerPoint's menu shows the right shortcuts** ([#11](https://github.com/ginstrom/felix-cat/issues/11)). Translate to Fuzzy shows Alt+C, and Find Concordance no longer advertises a shortcut.
- **A two-key shortcut for Toggle Shortcuts now works.** If you bound Toggle Shortcuts to a two-key shortcut, it did nothing. It now turns Felix's single-key shortcuts off and on; two-key shortcuts stay on. Ctrl+Alt+F9, which turns all Felix shortcuts off and on, is a separate switch and was not affected.
- **Excel's Auto Translate Sheet reaches the end of your data.** When the data didn't start in row 1 or column A, Auto Translate Sheet (and Look Up Next) could stop short and leave the last rows or columns untranslated.
- **"Load previous memories on startup" is remembered** ([#22](https://github.com/ginstrom/felix-cat/issues/22)). Felix saved this preference from the glossary setting, so it was lost or flipped when you restarted Felix.

## Known issues

- **Open with Merge can save over the wrong file** ([#27](https://github.com/ginstrom/felix-cat/issues/27)). The merged memory takes the name of the file you opened, so Save writes the merged memory to that file. Use **Save As** after merging until this is fixed.
- Unchanged from 3.0: the Excel and PowerPoint add-ins have had less hands-on testing than the Word add-in, and the installer includes only the 64-bit add-ins. Rule Manager, the preference editors and translation history (the old Python tools) still don't work ([#14](https://github.com/ginstrom/felix-cat/issues/14)).
- Other known bugs are listed in [the issue tracker](https://github.com/ginstrom/felix-cat/issues?q=is%3Aissue+is%3Aopen+label%3Abug).

## Privacy

Felix has no telemetry. The update check is the only network request Felix makes on its own: if you turn it on, or choose Help > Check Updates, it asks `api.github.com` for the latest Felix release. GitHub sees your IP address and Felix's version number, and nothing else is sent. Help and FAQ open the online manual in your browser.

## Building from source

See [BUILDING.md](https://github.com/ginstrom/felix-cat/blob/v3.0.1/BUILDING.md).
