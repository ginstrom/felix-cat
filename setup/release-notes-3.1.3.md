<!-- Notes for the v3.1.3 GitHub release. release.yml uses this file
     (setup\release-notes-<version>.md) as the start of the draft release's
     notes and appends the generated "Installing and verifying" section. -->
Felix 3.1.3 is a maintenance release of [Felix 3.1](https://github.com/ginstrom/felix-cat/releases/tag/v3.1.0). It fixes problems with file import and export, record IDs and Undo, Edit Mode, the old Memory Manager, the Japanese interface, scripting, and setup. It has no new features.

## Download and install

Download **Felix_Setup_3.1.3.exe** below and run it. It needs:

- 64-bit Windows 10 or 11, and administrator rights to install;
- 64-bit Microsoft Office (Microsoft 365, Office 2021 or 2024) for the Word, Excel and PowerPoint add-ins;
- [Memory Serves 3.0](https://github.com/ginstrom/memory-serves/releases/tag/v3.0.0) or later, only if you share memories over the network.

For what to do about Windows security warnings, and how to verify your download, see [Installing Felix](https://github.com/ginstrom/felix-cat#installing-felix).

**Upgrading from 3.0, 3.0.1, 3.0.2, 3.0.3, 3.1.0, 3.1.1 or 3.1.2:** run the new installer; it updates Felix in place, keeping your settings and add-in choices. An add-in that you cleared in an earlier setup, but that kept working, is now removed (see Setup below).

**Upgrading from 2.0:** see the [3.0 release notes](https://github.com/ginstrom/felix-cat/releases/tag/v3.0#upgrading-from-felix-20). Uninstall 2.0 first, after backing up `%LOCALAPPDATA%\Felix` if you customized it.

**If you use Memory Serves 2.x:** Felix 3.1 and later don't work with it. Upgrade the server to Memory Serves 3.0 before, or together with, Felix.

**Going back to an older Felix:** Felix 3.1.0 and earlier don't know the TMX properties and notes that 3.1.1 and later keep, and drop them if they save the memory. They may also show emoji and rare kanji saved by 3.1.1 or later wrongly.

## What's new since 3.1.2

### Import and export

- **Trados text import keeps "Modified By" and the modified date** ([#228](https://github.com/ginstrom/felix-cat/issues/228)). Felix replaced them with your name and the current time.
- **Names that contain `&` or `<` are saved as valid XML** ([#226](https://github.com/ginstrom/felix-cat/issues/226)), in Felix memories and glossaries and in TMX. Other programs could reject the file. Files saved by earlier versions still open.
- **A glossary imported from Multiterm no longer causes an error at the next start** ([#218](https://github.com/ginstrom/felix-cat/issues/218)) when "Load previous glossaries on startup" is turned on. The imported glossary isn't opened again by itself: **save it as a Felix glossary to keep it.** One glossary that can't be loaded no longer stops the others, and the status bar names it.
- **Trados text import reads emoji and rare kanji written the standard way** ([#204](https://github.com/ginstrom/felix-cat/issues/204)), as signed codes. They were lost. Export is unchanged; see Known issues.
- **A short UTF-16 tab-delimited file with no byte order mark can be imported** ([#142](https://github.com/ginstrom/felix-cat/issues/142)).
- **TMX export no longer cuts text at a null character** ([#141](https://github.com/ginstrom/felix-cat/issues/141)).

### Record IDs and Undo

- **Undoing a delete gives the records their old IDs back** ([#124](https://github.com/ginstrom/felix-cat/issues/124)), in local memories and glossaries. If you added the same text again before the Undo, both records are kept until you save and reopen the file; then only the one changed last remains.
- **A new record no longer gets the ID of a deleted one** after Trim Spaces, Strip Tags or Clear ([#150](https://github.com/ginstrom/felix-cat/issues/150)). After `App.ClearMemories` or `App.ClearGlossaries`, new entries continue the numbering instead of starting at 1. A file merged into the cleared memory gets new IDs where its own were already used.
- **Undo after Delete Search Results works when one of the memories has been closed** ([#136](https://github.com/ginstrom/felix-cat/issues/136)). The records came back, but the page wasn't refreshed.
- **The first Find on the Replace page starts from the first match after the memory changes** ([#166](https://github.com/ginstrom/felix-cat/issues/166)). It could say "No more matches".

### Edit Mode

- **Glossary matches made by a rule are no longer added to the first glossary** when you leave Edit Mode ([#127](https://github.com/ginstrom/felix-cat/issues/127)). They aren't glossary entries, so text you type into one isn't saved, and Felix doesn't say so.
- **A failed save no longer leaves the list of search results out of date** ([#132](https://github.com/ginstrom/felix-cat/issues/132)).
- **A QC warning on the new-entry page can no longer change the record** ([#134](https://github.com/ginstrom/felix-cat/issues/134)).
- **A record pasted into another record's row is no longer saved over a different record** ([#130](https://github.com/ginstrom/felix-cat/issues/130)). If you use your own templates with an unusual table layout, check that edits are saved.
- **Find works right after you turn on Edit Mode** ([#110](https://github.com/ginstrom/felix-cat/issues/110)). It said "No more matches".

### Memories and glossaries

- **The old Memory Manager applies Move, Remove and Add when you click OK, and Cancel discards Edit Info changes** ([#38](https://github.com/ginstrom/felix-cat/issues/38)).
- **After you close the MAIN glossary window, another one becomes MAIN** ([#39](https://github.com/ginstrom/felix-cat/issues/39)) and gets new entries. The next start still loads the glossaries of the window you closed, as before.
- **Find Concordance also searches inactive memories and glossaries** ([#65](https://github.com/ginstrom/felix-cat/issues/65)), as the manual says. Look-ups still leave them out. The Search window now also lists the records of an inactive memory on the server.

### Dialogs and the Japanese interface

- **In Japanese, the Memory window shows all six menus** ([#164](https://github.com/ginstrom/felix-cat/issues/164)). Tools and Help were hidden, and Alt+L and Alt+H did nothing.

  <img src="https://raw.githubusercontent.com/ginstrom/felix-cat/v3.1.3/docs/images/releases/3.1.3/164-memory-menus-ja.png" alt="The Memory window in Japanese, with the File, Edit, View, Format, Tools and Help menus all visible" width="560">

- **Register Glossary Entry follows the interface language** ([#167](https://github.com/ginstrom/felix-cat/issues/167)) the next time you open it after Tools > UI.
- **The Connect dialog is titled "Connect to Server"**, also in the Glossary window, **and "Login required" is saved only after you connect** ([#93](https://github.com/ginstrom/felix-cat/issues/93)). Cancel saved it too.

  <img src="https://raw.githubusercontent.com/ginstrom/felix-cat/v3.1.3/docs/images/releases/3.1.3/93-connect-to-server.png" alt="The dialog titled 'Connect to Server', with the Connection string box and the 'Login required' check box" width="400">

- **The language boxes for import and export accept long names** ([#178](https://github.com/ginstrom/felix-cat/issues/178)), and their messages no longer have the title "Exception".
- **The score boxes in Preferences show all of `100` at 150% display scale** ([#177](https://github.com/ginstrom/felix-cat/issues/177)).

### Word add-in

- **Text after a word in another font keeps its own font** ([#101](https://github.com/ginstrom/felix-cat/issues/101)). When a translation had one word in a different font, Get Translation put the rest of the sentence in that font too. Undoing such an insertion can take a few more steps than before.

### Scripting

- **Reading `App2.Memories`, `App2.Glossaries` or the current matches again no longer breaks a `For Each` loop** ([#139](https://github.com/ginstrom/felix-cat/issues/139)). Each read returns a new list. **If a script keeps a list, read the property again to see a memory loaded later.**
- **`ReviewTranslation` works without calling `ReflectChanges` first** ([#137](https://github.com/ginstrom/felix-cat/issues/137)). The first call of a session uses the first memory. It writes to that memory, and adds a record if the record number doesn't exist.
- **Records that a script adds first get the user name from Preferences** ([#175](https://github.com/ginstrom/felix-cat/issues/175)), not the Windows user name. If the name in Preferences is empty, the creator is empty.

### Setup

- **Uninstalling asks you to close Felix and Office first** ([#71](https://github.com/ginstrom/felix-cat/issues/71)). With Felix open, it left files behind. A silent uninstall waits about 30 seconds, then stops with exit code 1 and removes nothing.

  <img src="https://raw.githubusercontent.com/ginstrom/felix-cat/v3.1.3/docs/images/releases/3.1.3/71-uninstall-close-programs.png" alt="The uninstaller's message: 'Close these programs before uninstalling Felix: Felix. Then click Retry, or click Cancel to keep Felix installed.'" width="400">

- **Clearing an add-in in setup removes it** ([#90](https://github.com/ginstrom/felix-cat/issues/90)). It stayed installed and registered.
- **Installing and uninstalling no longer replace `felix.log`** ([#92](https://github.com/ginstrom/felix-cat/issues/92)). Setup writes to `felix-setup.log`.
- **`felix.log` no longer says "File does not exist." at the first start** ([#181](https://github.com/ginstrom/felix-cat/issues/181)).

## Known issues

- **Memory Serves uses plain HTTP, not HTTPS** ([#145](https://github.com/ginstrom/felix-cat/issues/145)). User names, passwords and translations aren't encrypted on the network, so use Memory Serves only on a network you trust.
- **A `Normal.dotm` that Felix 3.1.0 or earlier already made larger stays that size** ([#195](https://github.com/ginstrom/felix-cat/issues/195)). It stops growing, but isn't cleaned up.
- **Trados text export writes emoji and some kanji as RTF codes that other programs may read wrongly** ([#204](https://github.com/ginstrom/felix-cat/issues/204)). An emoji directly after such a kanji loses half of its code in the export, and doesn't match its own text at 100%. Felix 3.1.2 has the same code.
- **Edit Mode in the Memory window: if you have already typed or used Find in Edit Mode, the text cursor can leave the record the next time you turn it on, and what you type is lost.** Felix 3.1.2 does the same. After turning on Edit Mode, click in the translation again before you type, or use the record's Edit link.
- **Word: a non-breaking hyphen is left out of the look-up** ([#95](https://github.com/ginstrom/felix-cat/issues/95)), so `e‑mail` doesn't fully match `e-mail`.
- **Translation history, Rule Manager and the keyboard shortcuts editor don't work** ([#94](https://github.com/ginstrom/felix-cat/issues/94), [#14](https://github.com/ginstrom/felix-cat/issues/14)). The component they need isn't restored or replaced.
- **PowerPoint: Lookup and Get can do nothing, with no message, until you select the slide text again** ([#216](https://github.com/ginstrom/felix-cat/issues/216)). The cause isn't known yet. `ppt_assist.log` now says when a command stopped because PowerPoint wasn't the active program.
- **PowerPoint: a glossary entry number just outside the list can still insert the first match** ([#96](https://github.com/ginstrom/felix-cat/issues/96)). That is 0 if your matches are numbered from 1, or the number of matches if they are numbered from 0. PowerPoint shows no message when it inserts nothing.
- **Quick Search ignores "Ignore width" when regular expressions are turned on** ([#208](https://github.com/ginstrom/felix-cat/issues/208)).
- **The "isn't valid UTF-8" message, and the details of a regular expression error, are in English in the Japanese interface**, and the Japanese text of the Memory Serves, Rule Manager and Keyboard Shortcuts messages hasn't been reviewed by a native speaker yet.
- **When a save in Edit Mode fails on a memory on the server, the message says the record couldn't be deleted.** The save is what didn't work.
- **The Search window finds less in memories on the server than in local ones.** It doesn't search the context field, a search with only tag or only regex terms finds nothing on the server, the server returns at most a fixed number of matches per field, and Replace changes only local memories.
- **On Memory Serves, undoing a delete gives the restored records new IDs** ([#124](https://github.com/ginstrom/felix-cat/issues/124)). The server assigns them.
- **Scripts can still change a locked memory** through the `Record` object's setters and `ClearMemories`. `AddRecord` and `RemoveRecord` still report success on a locked memory ([#89](https://github.com/ginstrom/felix-cat/issues/89)).
- **Felix's log gets a warning line every time Felix checks whether a memory on the server is locked.** It does no harm.
- **Slow Debug builds** ([#28](https://github.com/ginstrom/felix-cat/issues/28)), and Felix still uses an older Scintilla ([#44](https://github.com/ginstrom/felix-cat/issues/44)).
- Unchanged from 3.0: the Excel and PowerPoint add-ins have had less hands-on testing than the Word add-in, and the installer includes only the 64-bit add-ins.
- Other known bugs are listed in [the issue tracker](https://github.com/ginstrom/felix-cat/issues?q=is%3Aissue+is%3Aopen+label%3Abug).

## Privacy

Felix has no telemetry. The update check is the only network request Felix makes on its own: if you turn it on, or choose Help > Check Updates, it asks `api.github.com` for the latest Felix release. GitHub sees your IP address and Felix's version number, and nothing else is sent. Help and FAQ open the online manual in your browser. Memory Serves is a server you run yourself: Felix connects only to the server named in a connection string you gave it, and sends nothing anywhere else.

## Building from source

See [BUILDING.md](https://github.com/ginstrom/felix-cat/blob/v3.1.3/BUILDING.md).
