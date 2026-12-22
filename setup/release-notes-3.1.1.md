<!-- Notes for the v3.1.1 GitHub release. release.yml uses this file
     (setup\release-notes-<version>.md) as the start of the draft release's
     notes and appends the generated "Installing and verifying" section. -->
Felix 3.1.1 is a maintenance release of [Felix 3.1](https://github.com/ginstrom/felix-cat/releases/tag/v3.1.0). It fixes bugs that lost unsaved changes and edits, saved emoji and rare kanji incorrectly, broke Trados text round trips, and made the Word, Excel and PowerPoint add-ins fail after the first document window was closed. It has no new features.

## Download and install

Download **Felix_Setup_3.1.1.exe** below and run it. It needs:

- 64-bit Windows 10 or 11, and administrator rights to install;
- 64-bit Microsoft Office (Microsoft 365, Office 2021 or 2024) for the Word, Excel and PowerPoint add-ins;
- [Memory Serves 3.0](https://github.com/ginstrom/memory-serves/releases/tag/v3.0.0) or later, only if you share memories over the network.

For what to do about Windows security warnings, and how to verify your download, see [Installing Felix](https://github.com/ginstrom/felix-cat#installing-felix).

**Upgrading from 3.0, 3.0.1, 3.0.2, 3.0.3 or 3.1.0:** run the new installer; it updates Felix in place, keeping your settings and add-in choices.

**Upgrading from 2.0:** see the [3.0 release notes](https://github.com/ginstrom/felix-cat/releases/tag/v3.0#upgrading-from-felix-20). Uninstall 2.0 first, after backing up `%LOCALAPPDATA%\Felix` if you customized it.

**If you use Memory Serves 2.x:** Felix 3.1 and later don't work with it. Upgrade the server to Memory Serves 3.0 before, or together with, Felix.

**Going back to an older Felix:** Felix 3.1.0 and earlier don't know the TMX properties and notes that 3.1.1 now keeps, and drop them if they save the memory. They may also show emoji and rare kanji saved by 3.1.1 wrongly.

## What's new since 3.1.0

### Keeping your work

- **Load Preferences asks before it closes memories and glossaries with unsaved changes** ([#156](https://github.com/ginstrom/felix-cat/issues/156)). Tools > Load Preferences, and opening an old-format `.fprefs` file, closed them without asking. Now Felix asks about each one, as when you close it. **Cancel stops the load:** everything stays open with its changes, and no preference changes.
- **Save Preferences no longer lists a memory or glossary you never saved** ([#157](https://github.com/ginstrom/felix-cat/issues/157)). It was listed as "New", and loading those preferences said the file [New] doesn't exist. Preferences that 3.1.0 already saved with "New" now load: the entry is skipped and noted in `felix.log`.
- **Edits on an "Added New Entry" page of a closed memory are refused instead of lost** ([#163](https://github.com/ginstrom/felix-cat/issues/163)). Edit Mode on that page now shows "No Matches".
- **An edit is kept when you open or create a memory or glossary while still in Edit Mode** ([#129](https://github.com/ginstrom/felix-cat/issues/129)).
- **TMX import keeps properties and notes Felix doesn't use** ([#21](https://github.com/ginstrom/felix-cat/issues/21)). They are saved with the record and written back on TMX export.

### Emoji and rare kanji

- **Characters outside the Basic Multilingual Plane are saved as valid UTF-8** ([#160](https://github.com/ginstrom/felix-cat/issues/160)). Emoji such as 😀 and rare kanji such as 𠮟 were saved in a form other programs could reject. Memories, glossaries and TMX files now save them correctly.
- **Memories, glossaries, TMX and tab-delimited files saved by Felix 3.1.0 or earlier open with the right characters.**
- **TMX, Multiterm 5.5 and Trados files that aren't UTF-8 (Shift_JIS, for example) are still refused**, and the message now says to save the file as UTF-8 and import it again. Other damaged UTF-8 is read with replacement characters (�) and noted in `felix.log`, instead of stopping the import.

### Japanese text

- **Register to Glossary shows Japanese instead of "??"** on a PC whose system locale isn't Japanese ([#154](https://github.com/ginstrom/felix-cat/issues/154)).

### Trados text

- **Felix's own Trados text exports import again with all their records** ([#77](https://github.com/ginstrom/felix-cat/issues/77)). A language typed into the import dialog, rather than picked from the list, gave "Loaded 0 records". Typed languages now match the file's languages in any case; a language that isn't in the file shows a message and the dialog stays open. The TMX import dialogs get the same fix.
- **Japanese, Korean and Chinese font names are written correctly** in Trados text exports.
- **Exporting to Trados text no longer renames the open memory.**

### Shared memories (Memory Serves)

- **When saving a record to a Memory Serves memory fails, the message says why** ([#170](https://github.com/ginstrom/felix-cat/issues/170)). Felix used to blame the user name and password and show a WinHTTP error, whatever the cause. Now it says that the server can't be reached, that the login was refused (connect again with File > Connect), or that you have no permission to change the memory (log in, or ask its owner). The technical details go to `felix.log`.
- **The Add Entry dialog stays open with your text**, so you can choose OK again once the server is back.
- **File > Connect mentions the user name and password only when the login was refused.**

### Word, Excel and PowerPoint add-ins

- **Switching modes works after the first document window is closed** ([#162](https://github.com/ginstrom/felix-cat/issues/162), [#79](https://github.com/ginstrom/felix-cat/issues/79), [#103](https://github.com/ginstrom/felix-cat/issues/103)). The add-ins used the first window's toolbar and menu, so after it closed a mode switch failed with `0x800A01A8`, and other windows showed the wrong mode or ignored clicks. Each window now shows the current mode.
- **Word: the Felix menu no longer builds up in your `Normal.dotm`** ([#195](https://github.com/ginstrom/felix-cat/issues/195)). Felix now updates its menu in place instead of deleting and rebuilding it. A template that has already grown keeps its size; see Known issues.
- **Abbreviations... in the Word and PowerPoint preferences works again** ([#144](https://github.com/ginstrom/felix-cat/issues/144)). It opens the abbreviations list in Notepad and reloads it when Notepad closes.
- **Keyboard shortcuts on or off is one saved setting.** Ctrl+Alt+F9 turns the shortcuts on and off, the Felix menu shows "[-]" when they are off, and the setting is kept after a restart.
- **Word and Excel: "Use translation history" is hidden**, because the component it needs isn't installed ([#94](https://github.com/ginstrom/felix-cat/issues/94), [#14](https://github.com/ginstrom/felix-cat/issues/14)). Turning it on only gave a COM error.
- **PowerPoint: the Felix menu and toolbar name the right commands** ([#80](https://github.com/ginstrom/felix-cat/issues/80), [#155](https://github.com/ginstrom/felix-cat/issues/155), [#173](https://github.com/ginstrom/felix-cat/issues/173), [#196](https://github.com/ginstrom/felix-cat/issues/196)). Review Mode shows Restore and Correct instead of Get and Set, the mode button says "To Review Mode" or "To Translation Mode", and Extend Lookup has its own caption.
- **PowerPoint: Restore and Restore And Next work in Review Mode** ([#81](https://github.com/ginstrom/felix-cat/issues/81)).
- **PowerPoint keeps its own preferences** ([#82](https://github.com/ginstrom/felix-cat/issues/82)). It used the Word add-in's settings. The first time 3.1.1 runs, PowerPoint copies Word's settings, then keeps its own.
- **PowerPoint disconnects cleanly when it closes** ([#174](https://github.com/ginstrom/felix-cat/issues/174)).
- **Excel: a failure to update the Felix menu no longer shows a message box every time you switch windows.** It is written to the log instead.

## Known issues

- **Memory Serves uses plain HTTP, not HTTPS** ([#145](https://github.com/ginstrom/felix-cat/issues/145)). User names, passwords and translations aren't encrypted on the network, so use Memory Serves only on a network you trust.
- **A `Normal.dotm` that Felix 3.1.0 or earlier already made larger stays that size** ([#195](https://github.com/ginstrom/felix-cat/issues/195)). It stops growing, but isn't cleaned up.
- **Exporting a memory to TMX renames the open memory to the TMX file** ([#203](https://github.com/ginstrom/felix-cat/issues/203)). Save the memory under its own name again if you want to keep working in the `.ftm` file.
- **Trados text export writes emoji and some kanji as RTF codes that other programs may read wrongly** ([#204](https://github.com/ginstrom/felix-cat/issues/204)). Felix reads its own Trados text files back correctly.
- **Translation history still doesn't work** ([#94](https://github.com/ginstrom/felix-cat/issues/94), [#14](https://github.com/ginstrom/felix-cat/issues/14)): the option is hidden, but the component isn't restored or replaced. Rule Manager, Edit Shortcuts and the other preference editors still show "Invalid class string".
- **The new "isn't valid UTF-8" message is in English in the Japanese interface**, and the Japanese text of the new Memory Serves messages hasn't been reviewed by a native speaker yet.
- **When a save in Edit Mode fails on a memory on the server, the message says the record couldn't be deleted.** The save is what didn't work.
- **The Search window finds less in memories on the server than in local ones.** It doesn't search the context field, a search with only tag or only regex terms finds nothing on the server, the server returns at most a fixed number of matches per field, and Replace changes only local memories.
- **Undoing a delete gives the restored records new IDs** ([#124](https://github.com/ginstrom/felix-cat/issues/124)), in local memories and on the server.
- **After Trim Spaces, Strip Tags or Clear, or Undo of Trim Spaces or Strip Tags, a new record can get the ID of a record deleted earlier** ([#150](https://github.com/ginstrom/felix-cat/issues/150)).
- **Scripts can still change a locked memory** through the `Record` object's setters and `ClearMemories`. `AddRecord` and `RemoveRecord` still report success on a locked memory ([#89](https://github.com/ginstrom/felix-cat/issues/89)).
- **Felix's log gets a warning line every time Felix checks whether a memory on the server is locked.** It does no harm.
- **Excel: Look up Next doesn't move on to the next sheet** ([#143](https://github.com/ginstrom/felix-cat/issues/143)).
- **The Search window says "Saved search results" after Save Results is cancelled** ([#158](https://github.com/ginstrom/felix-cat/issues/158)).
- **A failed TMX import leaves an empty memory open** ([#140](https://github.com/ginstrom/felix-cat/issues/140)).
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

See [BUILDING.md](https://github.com/ginstrom/felix-cat/blob/v3.1.1/BUILDING.md).
