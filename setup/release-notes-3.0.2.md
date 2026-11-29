<!-- Notes for the v3.0.2 GitHub release. release.yml uses this file
     (setup\release-notes-<version>.md) as the start of the draft release's
     notes and appends the generated "Installing and verifying" section. -->
Felix 3.0.2 is a maintenance release of [Felix 3.0](https://github.com/ginstrom/felix-cat/releases/tag/v3.0). It fixes bugs that lost or corrupted data or gave silently wrong results, and a batch of smaller annoyances.

## Download and install

Download **Felix_Setup_3.0.2.exe** below and run it. It needs:

- 64-bit Windows 10 or 11, and administrator rights to install;
- 64-bit Microsoft Office (Microsoft 365, Office 2021 or 2024) for the Word, Excel and PowerPoint add-ins.

For what to do about Windows security warnings, and how to verify your download, see [Installing Felix](https://github.com/ginstrom/felix-cat#installing-felix).

**Upgrading from 3.0 or 3.0.1:** run the new installer; it updates Felix in place, keeping your settings and add-in choices.

**Upgrading from 2.0:** see the [3.0 release notes](https://github.com/ginstrom/felix-cat/releases/tag/v3.0#upgrading-from-felix-20). Uninstall 2.0 first, after backing up `%LOCALAPPDATA%\Felix` if you customized it.

## What's new since 3.0.1

### Data safety

- **Open with Merge no longer saves over the wrong file** ([#19](https://github.com/ginstrom/felix-cat/issues/19)). The merged memory used to take the name of the file you opened, so Save wrote your open memory's records into that file. Now the memory you already had open keeps its name, path and header, the other file's records are added to it, and the other file is not touched. Glossaries work the same way.
- **Replace rejects invalid values** ([#25](https://github.com/ginstrom/felix-cat/issues/25)). Setting reliability, ref count, validated, created or modified to something that isn't valid (for example reliability `abc`, validated `maybe`, or the date 2026-02-30) used to be accepted, and could leave a memory that Search couldn't display. Felix now skips those records, leaves them unchanged, and tells you how many it skipped and why. A memory that already contains a bad date now displays it as typed instead of failing.
- **Multiterm 5.5 import keeps each record's Notes on that record** ([#27](https://github.com/ginstrom/felix-cat/issues/27)). Notes were attached to the next record, so every context was shifted down by one. A Notes value of `-` (what Felix writes for an empty context) is imported as an empty context.

### Search and Replace

- **Regex Quick Search applies Minimum Reliability correctly** ([#23](https://github.com/ginstrom/felix-cat/issues/23)). It treated the minimum as a maximum.
- **Replace with `tag:*` works** ([#24](https://github.com/ginstrom/felix-cat/issues/24)). `source:*`, `trans:*`, `context:*`, `created-by:*` and `modified-by:*` now match every record instead of none. A plain `*` with no tag still means a literal asterisk.
- **Search tells you what went wrong instead of showing a blank page** ([#26](https://github.com/ginstrom/felix-cat/issues/26)). No results shows "No Matches". An invalid regex, number, date or true/false value in a search term, or in Replace's From box, is reported instead of searched. A term that looks tagged but isn't (such as `bogus:car`) is searched as text, with a note.
- **The Replace preview no longer shows "Created by" changing** ([#40](https://github.com/ginstrom/felix-cat/issues/40)). The preview now matches what Replace All does.
- **Untagged Replace is now documented** ([#20](https://github.com/ginstrom/felix-cat/issues/20)). A Replace with no tag changes source, translation and context, just as an untagged Search matches all three. The manual and the in-app help now say so.

### Office add-ins

- **Lookup and Get work when the selection includes the paragraph mark** ([#51](https://github.com/ginstrom/felix-cat/issues/51)). In Word and PowerPoint, selecting a whole paragraph including its paragraph mark (or a table cell's end mark) used to score 96% instead of 100%, and Get merged that paragraph with the next. Lookup now ignores the mark, and Get keeps it. This covers Get, Restore, Get and Next, and glossary entries.
- **Set and Correct ignore a selection that is only a paragraph mark.** They no longer store the mark in the memory or clear a translation. In PowerPoint, a non-empty selection no longer falls back to the text since the last lookup.
- **Menu typo fixed.** "Swith" is now "Switch" in the PowerPoint and Word add-ins, and the shortcut labels are written consistently (Alt + X). Only the labels changed, not the shortcuts.

### Import and Save

- **Tab-delimited import tells you about skipped lines** ([#36](https://github.com/ginstrom/felix-cat/issues/36)). Lines without a tab used to be dropped silently. The status bar now says how many records were loaded and how many lines were skipped.
- **Importing an empty file says so** ([#35](https://github.com/ginstrom/felix-cat/issues/35)). It shows "The file is empty or corrupt" instead of "The operation completed successfully".
- **A failed Save As keeps the memory's name** ([#31](https://github.com/ginstrom/felix-cat/issues/31)). If the file can't be written (for example it is locked), the memory keeps its old name, path and creator. The same goes for Remove in the manager.
- **A failed or cancelled save when closing no longer closes the window.** If you answer Yes to "save changes?" and the save fails, the memory stays open instead of being closed. The same goes for a memory loaded from a TMX, Trados, Excel or text file (or a glossary from a text or Excel file): cancelling the "save in Felix format?" prompt or the export dialog cancels the close instead of closing without saving.
- **Save All no longer pre-fills another memory's file name** ([#32](https://github.com/ginstrom/felix-cat/issues/32)). A never-saved memory's Save dialog starts with an empty name, and memory and glossary saves each start in their own last-used folder (they were swapped).
- **Fewer debug-build assertion errors** ([#43](https://github.com/ginstrom/felix-cat/issues/43)). Saving a new memory, Save Preferences, the Open dialog, empty-file import and the Preferences spin box no longer raise an assertion in debug builds. The issue stays open for the rest.

### UI and Help

- **Felix and the Office add-ins no longer beep.** The events are written to the log instead. Where the beep was the only feedback, Felix now shows a message in the status bar: "No more matches" and "Nothing to replace" in Edit Mode Find and Replace, "Select a memory in the list first" in the Memory Manager, and an empty glossary on Save As.
- **Help > About works** ([#29](https://github.com/ginstrom/felix-cat/issues/29)). It showed "Can't reach this page"; it now shows the version and logo.
- **Help > FAQ and the add-ins' Help open the current manual pages** ([#50](https://github.com/ginstrom/felix-cat/issues/50)), in Japanese when the interface is Japanese.
- **Out-of-range Preferences values are clamped** ([#34](https://github.com/ginstrom/felix-cat/issues/34)). Typing 99150 for "Maximum length for auto glossary add" used to save 0; it now saves the maximum, 50. Text that isn't a number keeps the old value.
- **Add Entry with a blank source or translation shows a plain message** ([#33](https://github.com/ginstrom/felix-cat/issues/33)) and keeps the dialog open, instead of an Exception dialog.
- **Remove, then Cancel keeps the manager list** ([#30](https://github.com/ginstrom/felix-cat/issues/30)). It used to leave "Can't reach this page" in the Memory and Glossary Managers.
- **The Glossary Manager's "Load File" works** ([#37](https://github.com/ginstrom/felix-cat/issues/37)). It did nothing before.
- **Text fixes** ([#41](https://github.com/ginstrom/felix-cat/issues/41)). The Glossary window's Edit menu says Search Glossary and Add Glossary Entry. The Remove prompt says "Glossary" for a glossary. Editing an entry says "Updated entry." instead of "Added new entry." Unsaved memories and glossaries are listed as New 1, New 2 and so on. Save All on a new glossary no longer asks about the Felix format.

### Manual

- **Japanese manual search works** ([#18](https://github.com/ginstrom/felix-cat/issues/18)). It returned nothing before.
- **Manual text matches the app** ([#42](https://github.com/ginstrom/felix-cat/issues/42)), in English and Japanese: review mode, the Help menu, save formats, the Multiterm 5.5/6.0 labels, the Quick Search path (Edit > Find > Quick Search, Ctrl+Q), what an untagged search matches, and how `created-before` and `created-after` treat a date without a time.

## Known issues

- **TMX import drops properties and notes Felix doesn't recognize** ([#21](https://github.com/ginstrom/felix-cat/issues/21)). They are not kept as extra strings, so a TMX round trip loses them.
- **Felix still uses an older version of its text-editing component, Scintilla** ([#44](https://github.com/ginstrom/felix-cat/issues/44)). Moving to Scintilla 5 is planned as a separate project.
- Unchanged from 3.0: the Excel and PowerPoint add-ins have had less hands-on testing than the Word add-in, and the installer includes only the 64-bit add-ins. Rule Manager, the preference editors and translation history (the old Python tools) still don't work ([#14](https://github.com/ginstrom/felix-cat/issues/14)).
- Other known bugs are listed in [the issue tracker](https://github.com/ginstrom/felix-cat/issues?q=is%3Aissue+is%3Aopen+label%3Abug).

## Privacy

Felix has no telemetry. The update check is the only network request Felix makes on its own: if you turn it on, or choose Help > Check Updates, it asks `api.github.com` for the latest Felix release. GitHub sees your IP address and Felix's version number, and nothing else is sent. Help and FAQ open the online manual in your browser.

## Building from source

See [BUILDING.md](https://github.com/ginstrom/felix-cat/blob/v3.0.2/BUILDING.md).
