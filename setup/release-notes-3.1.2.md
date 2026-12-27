<!-- Notes for the v3.1.2 GitHub release. release.yml uses this file
     (setup\release-notes-<version>.md) as the start of the draft release's
     notes and appends the generated "Installing and verifying" section. -->
Felix 3.1.2 is a maintenance release of [Felix 3.1](https://github.com/ginstrom/felix-cat/releases/tag/v3.1.0). It fixes exports that renamed the open memory or glossary, Edit Mode changes that weren't saved, unclear error messages, and Look up Next in Excel. It has no new features.

## Download and install

Download **Felix_Setup_3.1.2.exe** below and run it. It needs:

- 64-bit Windows 10 or 11, and administrator rights to install;
- 64-bit Microsoft Office (Microsoft 365, Office 2021 or 2024) for the Word, Excel and PowerPoint add-ins;
- [Memory Serves 3.0](https://github.com/ginstrom/memory-serves/releases/tag/v3.0.0) or later, only if you share memories over the network.

For what to do about Windows security warnings, and how to verify your download, see [Installing Felix](https://github.com/ginstrom/felix-cat#installing-felix).

**Upgrading from 3.0, 3.0.1, 3.0.2, 3.0.3, 3.1.0 or 3.1.1:** run the new installer; it updates Felix in place, keeping your settings and add-in choices.

**Upgrading from 2.0:** see the [3.0 release notes](https://github.com/ginstrom/felix-cat/releases/tag/v3.0#upgrading-from-felix-20). Uninstall 2.0 first, after backing up `%LOCALAPPDATA%\Felix` if you customized it.

**If you use Memory Serves 2.x:** Felix 3.1 and later don't work with it. Upgrade the server to Memory Serves 3.0 before, or together with, Felix.

**Going back to an older Felix:** Felix 3.1.0 and earlier don't know the TMX properties and notes that 3.1.1 and later keep, and drop them if they save the memory. They may also show emoji and rare kanji saved by 3.1.1 or later wrongly.

## What's new since 3.1.1

### Import and export

- **Exporting to TMX no longer renames the open memory** ([#203](https://github.com/ginstrom/felix-cat/issues/203)). Save As to a `.tmx` file made the open memory use the TMX file's name, so File > Save then went to the TMX file. The export is now a copy: the memory keeps its name, and File > Save still saves the Felix file.
- **Saving a glossary as Multiterm no longer renames the open glossary** ([#98](https://github.com/ginstrom/felix-cat/issues/98)). With "Load previous glossaries on startup" turned on, the next start tried to open the Multiterm file as a Felix glossary and failed. If this has already happened, **open the original glossary file again.**
- **A failed TMX or Trados import no longer leaves an empty memory open** ([#140](https://github.com/ginstrom/felix-cat/issues/140)), in the memory window or the Memory Manager. The same goes for a Trados file with no records in the languages you choose.

### Edit Mode

- **Changing only the creator or "Modified By" is saved** ([#131](https://github.com/ginstrom/felix-cat/issues/131)). Felix didn't count it as a change, so it closed the memory without asking to save. If you empty one of these fields, the old name stays. "Modified By" also no longer changes to your name when you open a file whose records have extra fields.
- **A new glossary entry stays in the glossary if its page can't be read** when you leave Edit Mode ([#135](https://github.com/ginstrom/felix-cat/issues/135)).
- **"No context" is no longer saved with a new glossary entry** ([#126](https://github.com/ginstrom/felix-cat/issues/126)). Turning Edit Mode on and off on the new entry's page could save the words "No context" as an extra field. Extra fields that are already saved stay in the glossary.

### Search

- **A bad regular expression gets a clear message** ([#209](https://github.com/ginstrom/felix-cat/issues/209)). Felix showed a C Runtime Error. Now it names the expression, for example: Invalid search term "[": not a valid regular expression. The earlier results and what you typed stay, so you can correct it.
- **"Saved search results" shows only after the results are saved** ([#158](https://github.com/ginstrom/felix-cat/issues/158)). It also showed after you cancelled Save Results.

### Word, Excel and PowerPoint add-ins

- **Excel: Look up Next goes on to the next sheet** ([#143](https://github.com/ginstrom/felix-cat/issues/143)). It stopped at the end of the sheet. It passes over hidden sheets, chart sheets and sheets with nothing to look up, and Escape stops it.
- **PowerPoint: a glossary entry number that is too high no longer inserts the first match** ([#96](https://github.com/ginstrom/felix-cat/issues/96)). The slide stays as it was. See Known issues for one exception.

### Rule Manager and Keyboard Shortcuts

- **A plain message replaces "Invalid class string"** ([#211](https://github.com/ginstrom/felix-cat/issues/211), [#212](https://github.com/ginstrom/felix-cat/issues/212)). Tools > Rule Manager, and Keyboard Shortcuts in the Word, Excel and PowerPoint preferences, need a component that isn't in the installer. They now say so. Existing rules and shortcuts still work.

### Scripting

- **`NumGlossMatches` counts the matches that the glossary window shows** ([#96](https://github.com/ginstrom/felix-cat/issues/96)), the same list `GlossMatch` reads. It counted the last lookup even while the window showed search results. **Check any script that uses it.**
- **A failed `App2.Memories.Load` no longer leaves an empty memory loaded** ([#180](https://github.com/ginstrom/felix-cat/issues/180)). The script still gets the error.

### Manual

- **Searching the English manual finds capitalized words** ([#210](https://github.com/ginstrom/felix-cat/issues/210)). "Installation" found nothing, although "installation" did.

## Known issues

- **Memory Serves uses plain HTTP, not HTTPS** ([#145](https://github.com/ginstrom/felix-cat/issues/145)). User names, passwords and translations aren't encrypted on the network, so use Memory Serves only on a network you trust.
- **A `Normal.dotm` that Felix 3.1.0 or earlier already made larger stays that size** ([#195](https://github.com/ginstrom/felix-cat/issues/195)). It stops growing, but isn't cleaned up.
- **Trados text export writes emoji and some kanji as RTF codes that other programs may read wrongly** ([#204](https://github.com/ginstrom/felix-cat/issues/204)). Felix reads its own Trados text files back correctly.
- **Names that contain `&` or `<` are saved in a form other programs may not be able to read** ([#226](https://github.com/ginstrom/felix-cat/issues/226)). This affects the creator and "Modified By" names in Felix memory files. Felix reads them back correctly.
- **Translation history, Rule Manager and the keyboard shortcuts editor don't work** ([#94](https://github.com/ginstrom/felix-cat/issues/94), [#14](https://github.com/ginstrom/felix-cat/issues/14)). The component they need isn't restored or replaced.
- **PowerPoint: Lookup and Get can do nothing, with no message, until you select the slide text again** ([#216](https://github.com/ginstrom/felix-cat/issues/216)). The cause isn't known yet. `ppt_assist.log` now says when a command stopped because PowerPoint wasn't the active program.
- **PowerPoint: a glossary entry number just outside the list can still insert the first match** ([#96](https://github.com/ginstrom/felix-cat/issues/96)). That is 0 if your matches are numbered from 1, or the number of matches if they are numbered from 0. PowerPoint shows no message when it inserts nothing.
- **A glossary imported from Multiterm fails to load at the next start** if "Load previous glossaries on startup" is turned on ([#218](https://github.com/ginstrom/felix-cat/issues/218)). Save it as a Felix glossary and open that file.
- **Quick Search ignores "Ignore width" when regular expressions are turned on** ([#208](https://github.com/ginstrom/felix-cat/issues/208)).
- **The "isn't valid UTF-8" message, and the details of a regular expression error, are in English in the Japanese interface**, and the Japanese text of the Memory Serves, Rule Manager and Keyboard Shortcuts messages hasn't been reviewed by a native speaker yet.
- **When a save in Edit Mode fails on a memory on the server, the message says the record couldn't be deleted.** The save is what didn't work.
- **The Search window finds less in memories on the server than in local ones.** It doesn't search the context field, a search with only tag or only regex terms finds nothing on the server, the server returns at most a fixed number of matches per field, and Replace changes only local memories.
- **Undoing a delete gives the restored records new IDs** ([#124](https://github.com/ginstrom/felix-cat/issues/124)), in local memories and on the server.
- **After Trim Spaces, Strip Tags or Clear, or Undo of Trim Spaces or Strip Tags, a new record can get the ID of a record deleted earlier** ([#150](https://github.com/ginstrom/felix-cat/issues/150)).
- **Scripts can still change a locked memory** through the `Record` object's setters and `ClearMemories`. `AddRecord` and `RemoveRecord` still report success on a locked memory ([#89](https://github.com/ginstrom/felix-cat/issues/89)).
- **Felix's log gets a warning line every time Felix checks whether a memory on the server is locked.** It does no harm.
- **A UTF-16 tab-delimited file with no byte order mark can't be imported** ([#142](https://github.com/ginstrom/felix-cat/issues/142)). Save it with a byte order mark, or as UTF-8.
- **Scripting: reading `App2.Memories` or `App2.Glossaries` again inside a `For Each` loop over them breaks the loop** ([#139](https://github.com/ginstrom/felix-cat/issues/139)).
- **Felix in Japanese: the memory window hides Tools and Help in the menu overflow, and Alt+L and Alt+H do nothing** ([#164](https://github.com/ginstrom/felix-cat/issues/164)).
- **In the language boxes of the import and export dialogs, a typed language name stops at about 13 characters** ([#178](https://github.com/ginstrom/felix-cat/issues/178)). Choose the language from the list, or type its short code (for example `en-us`).
- **Multiterm 5.5 import: a language name typed in lower case imports 0 records** with no message ([#165](https://github.com/ginstrom/felix-cat/issues/165)). Choose the language from the list instead.
- **Replace page: after the memory changes, the first Find can say "No more matches"** ([#166](https://github.com/ginstrom/felix-cat/issues/166)).
- **The Add Glossary Entry dialog stays in the old language after Tools > UI changes Felix to Japanese** ([#167](https://github.com/ginstrom/felix-cat/issues/167)).
- **Slow Debug builds** ([#28](https://github.com/ginstrom/felix-cat/issues/28)), and Felix still uses an older Scintilla ([#44](https://github.com/ginstrom/felix-cat/issues/44)).
- Unchanged from 3.0: the Excel and PowerPoint add-ins have had less hands-on testing than the Word add-in, and the installer includes only the 64-bit add-ins.
- Other known bugs are listed in [the issue tracker](https://github.com/ginstrom/felix-cat/issues?q=is%3Aissue+is%3Aopen+label%3Abug).

## Privacy

Felix has no telemetry. The update check is the only network request Felix makes on its own: if you turn it on, or choose Help > Check Updates, it asks `api.github.com` for the latest Felix release. GitHub sees your IP address and Felix's version number, and nothing else is sent. Help and FAQ open the online manual in your browser. Memory Serves is a server you run yourself: Felix connects only to the server named in a connection string you gave it, and sends nothing anywhere else.

## Building from source

See [BUILDING.md](https://github.com/ginstrom/felix-cat/blob/v3.1.2/BUILDING.md).
