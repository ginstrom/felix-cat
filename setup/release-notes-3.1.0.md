<!-- Notes for the v3.1.0 GitHub release. release.yml uses this file
     (setup\release-notes-<version>.md) as the start of the draft release's
     notes and appends the generated "Installing and verifying" section. -->
Felix 3.1 is a feature release of [Felix 3.0](https://github.com/ginstrom/felix-cat/releases/tag/v3.0). File > Connect works again: Felix connects to [Memory Serves 3.0](https://github.com/ginstrom/memory-serves/releases/tag/v3.0.0), so a team can share memories and glossaries on one computer again. It has no other changes since 3.0.3.

## Download and install

Download **Felix_Setup_3.1.0.exe** below and run it. It needs:

- 64-bit Windows 10 or 11, and administrator rights to install;
- 64-bit Microsoft Office (Microsoft 365, Office 2021 or 2024) for the Word, Excel and PowerPoint add-ins;
- [Memory Serves 3.0](https://github.com/ginstrom/memory-serves/releases/tag/v3.0.0) or later, only if you share memories over the network.

For what to do about Windows security warnings, and how to verify your download, see [Installing Felix](https://github.com/ginstrom/felix-cat#installing-felix).

**Upgrading from 3.0, 3.0.1, 3.0.2 or 3.0.3:** run the new installer; it updates Felix in place, keeping your settings and add-in choices.

**Upgrading from 2.0:** see the [3.0 release notes](https://github.com/ginstrom/felix-cat/releases/tag/v3.0#upgrading-from-felix-20). Uninstall 2.0 first, after backing up `%LOCALAPPDATA%\Felix` if you customized it.

**If you use Memory Serves 2.x:** Felix 3.1 doesn't work with it. **Upgrade the server to Memory Serves 3.0 before, or together with, Felix.** The Memory Serves 3.0 installer upgrades 2.x in place and imports its memories, glossaries, records and users; see [Sharing Memories](https://ginstrom.github.io/felix-cat/manual/en/sharing-memories.html).

## What's new since 3.0.3

### Shared memories (Memory Serves)

- **File > Connect works again.** In Felix 3.0 to 3.0.3, Connect did nothing useful, because the part of Felix that talked to Memory Serves wasn't installed. Now Felix connects to Memory Serves 3.0 itself. A memory or glossary on the server works like a local one: lookups, glossary lookups, concordance, and adding, editing and deleting records. You don't save it; the server saves each change.

  <img src="https://raw.githubusercontent.com/ginstrom/felix-cat/v3.1.0/docs/images/releases/3.1.0/connect-dialog.png" alt="The Connect to Memory Server dialog with the connection string http://10.0.2.15:8765/api/v1/memories/1, Login required ticked, a user name and a masked password" width="376">

  <img src="https://raw.githubusercontent.com/ginstrom/felix-cat/v3.1.0/docs/images/releases/3.1.0/remote-match.png" alt="The Felix memory window connected to the server memory R310 EN-JA, showing a 100% match: Open the shared memory file, translated into Japanese" width="640">

- **The Search window searches memories on the server too**, with the limits listed under Known issues.

  <img src="https://raw.githubusercontent.com/ginstrom/felix-cat/v3.1.0/docs/images/releases/3.1.0/search-window.png" alt="The Search Translation Memories window with the filter server, finding one record in the server memory R310 EN-JA" width="560">

- **Saved connections keep working.** Felix accepts the connection strings Memory Serves 2.x showed (`http://<host>:8765/api/mems/<id>/`) as well as the new ones (`http://<host>:8765/api/v1/memories/<id>`), so memories in Felix's history reconnect once the server is upgraded. Felix still remembers your user name and password in Windows Credential Manager. If the server restarts, Felix logs in again with them.
- **Clear messages when Connect fails.** Connecting to an older server shows "This server is Memory Serves 2.x or older. Felix 3 needs Memory Serves 3.0 or later." A wrong password shows "The user name or password is wrong.", and a user without access to that memory sees "This user can't read that memory."
- **A failed lookup doesn't stop your work.** If the server can't be reached during a lookup, Felix writes the error to its log and shows no results from that memory. If saving a change fails, Felix tells you the change wasn't saved.
- **Correct Translation and other updates keep the record's ID on the server**, as they do for local memories since 3.0.3. An update with empty text is refused before anything is sent.
- **Safer connection.** Felix 2.x and Memory Serves 2.x exchanged data in a format that let the server, or anyone who could change traffic on the network, run code on the translator's PC. Felix 3.1 and Memory Serves 3.0 exchange plain JSON. The connection still isn't encrypted; see Known issues.

### Manual

- **New page: [Sharing Memories](https://ginstrom.github.io/felix-cat/manual/en/sharing-memories.html)** explains how to install Memory Serves, open its firewall port, upgrade from 2.x, and why it should be used only on a trusted network.

## Known issues

- **Memory Serves uses plain HTTP, not HTTPS** ([#145](https://github.com/ginstrom/felix-cat/issues/145)). User names, passwords and translations aren't encrypted on the network, so use Memory Serves only on a network you trust. Connecting with an `https://` connection string shows "Memory Serves 3.0 doesn't support HTTPS yet."
- **The Search window finds less in memories on the server than in local ones.** It doesn't search the context field, a search with only tag or only regex terms finds nothing on the server, the server returns at most a fixed number of matches per field, and Replace changes only local memories.
- **Undoing a delete in a memory on the server adds the record back with a new ID.**
- **A memory, glossary or TMX file that contains characters outside the Basic Multilingual Plane, such as emoji and some rare kanji, can fail to load or be saved as invalid UTF-8** ([#160](https://github.com/ginstrom/felix-cat/issues/160)). Memories on Memory Serves aren't affected.
- **When saving a change to a memory on the server fails, the message is unclear** ([#170](https://github.com/ginstrom/felix-cat/issues/170)). It says "Failed to edit record" even for a new record, suggests checking your user name and password even when the server can't be reached, and shows a technical WinHTTP error. The change isn't lost: the dialog stays open, so you can press OK again once the server is back.
- **Felix's log gets a warning line every time Felix checks whether a memory on the server is locked**, which happens often. It does no harm.
- **Undoing a delete gives the restored records new IDs** ([#124](https://github.com/ginstrom/felix-cat/issues/124)). A script that still uses the old ID won't find the record.
- **After Trim Spaces, Strip Tags or Clear, or Undo of Trim Spaces or Strip Tags, a new record can get the ID of a record deleted earlier** ([#150](https://github.com/ginstrom/felix-cat/issues/150)). A script that still holds the deleted record's ID could then update the new record instead.
- **Other cases where record IDs can change:** Edit Mode in the concordance and glossary views.
- **Scripts can still change a locked memory** through the `Record` object's setters and `ClearMemories`. `AddRecord` and `RemoveRecord` still report success on a locked memory ([#89](https://github.com/ginstrom/felix-cat/issues/89)).
- **Trados export, still open** ([#77](https://github.com/ginstrom/felix-cat/issues/77)): some valid Trados exports import back with 0 records, the font names in the file are garbled, and the memory is renamed after the export.
- **PowerPoint Review Mode names** ([#80](https://github.com/ginstrom/felix-cat/issues/80)). In Review Mode the Felix menu still uses the Translation Mode names (Get, Set and so on). The Restore command does nothing ([#81](https://github.com/ginstrom/felix-cat/issues/81)). Toolbar captions and tooltips can also show the other mode's text after a mode or language change ([#155](https://github.com/ginstrom/felix-cat/issues/155)).
- **PowerPoint: with more than one presentation window, the Felix menu and toolbar can show the wrong mode, and after the first window is closed, switching modes fails with error 0x800A01A8** ([#79](https://github.com/ginstrom/felix-cat/issues/79)). After that error, Felix may already be in the other mode even though the menu hasn't changed. Restarting PowerPoint clears the error.
- **Word: after the first document window is closed, switching modes fails with error 0x800A01A8** ([#162](https://github.com/ginstrom/felix-cat/issues/162)). The Felix menu and toolbar stay in the old mode, but Felix may already be in the other mode. To avoid it, keep the first document window open while you use Felix.
- **Word: translation history doesn't work** ([#94](https://github.com/ginstrom/felix-cat/issues/94), [#14](https://github.com/ginstrom/felix-cat/issues/14)). With Use translation history turned on, Get and Next and Reflect Trans Edits show a COM error.
- **Word: a whole table cell that contains another table** counts as one cell, so Get can still overwrite the inner table ([#73](https://github.com/ginstrom/felix-cat/issues/73)).
- **Abbreviations... in the Word and PowerPoint preferences, and Keyboard Shortcuts... in the PowerPoint preferences, show "Invalid class string"** ([#144](https://github.com/ginstrom/felix-cat/issues/144)). The abbreviations and shortcuts editors aren't available.
- **Excel: Look up Next doesn't move on to the next sheet** ([#143](https://github.com/ginstrom/felix-cat/issues/143)).
- **Tools > Load Preferences closes open memories and glossaries without asking to save them** ([#156](https://github.com/ginstrom/felix-cat/issues/156)). Save your work first.
- **Save Preferences stores an unsaved memory as "New"**, and loading those preferences then reports that the file [New] does not exist ([#157](https://github.com/ginstrom/felix-cat/issues/157)).
- **After you close a memory, its "Added New Entry" page stays on screen, and edits made there in Edit Mode are dropped without a warning** ([#163](https://github.com/ginstrom/felix-cat/issues/163)). Look up the record again before editing it.
- **The Japanese Register to Glossary dialog shows "??"** on a PC whose system locale isn't Japanese ([#154](https://github.com/ginstrom/felix-cat/issues/154)).
- **The Search window says "Saved search results" after Save Results is cancelled** ([#158](https://github.com/ginstrom/felix-cat/issues/158)). Nothing was saved.
- **A failed TMX import leaves an empty memory open** ([#140](https://github.com/ginstrom/felix-cat/issues/140)).
- **A UTF-16 tab-delimited file with no byte order mark can't be imported** ([#142](https://github.com/ginstrom/felix-cat/issues/142)). Save it with a byte order mark, or as UTF-8.
- **Scripting: reading `App2.Memories` or `App2.Glossaries` again inside a `For Each` loop over them breaks the loop** ([#139](https://github.com/ginstrom/felix-cat/issues/139)).
- **Slow Debug builds** ([#28](https://github.com/ginstrom/felix-cat/issues/28)) stays open until the Debug lookup that hung has been checked again.
- **TMX import drops properties and notes Felix doesn't recognize** ([#21](https://github.com/ginstrom/felix-cat/issues/21)). They are not kept as extra strings, so a TMX round trip loses them.
- **Felix still uses an older version of its text-editing component, Scintilla** ([#44](https://github.com/ginstrom/felix-cat/issues/44)). Moving to Scintilla 5 is planned as a separate project.
- **Felix in Japanese: the memory window hides Tools and Help in the menu overflow, and Alt+L and Alt+H do nothing** ([#164](https://github.com/ginstrom/felix-cat/issues/164)).
- **Multiterm 5.5 import: a language name typed in lower case imports 0 records** with no message ([#165](https://github.com/ginstrom/felix-cat/issues/165)). Choose the language from the list instead.
- **Replace page: after the memory changes, the first Find can say "No more matches"** instead of showing the first match ([#166](https://github.com/ginstrom/felix-cat/issues/166)).
- **The Add Glossary Entry dialog stays in the old language after Tools > UI changes Felix to Japanese** ([#167](https://github.com/ginstrom/felix-cat/issues/167)).
- Unchanged from 3.0: the Excel and PowerPoint add-ins have had less hands-on testing than the Word add-in, and the installer includes only the 64-bit add-ins. Rule Manager, the preference editors and translation history (the old Python tools) still don't work ([#14](https://github.com/ginstrom/felix-cat/issues/14)).
- Other known bugs are listed in [the issue tracker](https://github.com/ginstrom/felix-cat/issues?q=is%3Aissue+is%3Aopen+label%3Abug).

## Privacy

Felix has no telemetry. The update check is the only network request Felix makes on its own: if you turn it on, or choose Help > Check Updates, it asks `api.github.com` for the latest Felix release. GitHub sees your IP address and Felix's version number, and nothing else is sent. Help and FAQ open the online manual in your browser. Memory Serves is a server you run yourself: Felix connects only to the server named in a connection string you gave it, and sends nothing anywhere else.

## Building from source

See [BUILDING.md](https://github.com/ginstrom/felix-cat/blob/v3.1.0/BUILDING.md).
