<!-- Notes for the v3.0.3 GitHub release. release.yml uses this file
     (setup\release-notes-<version>.md) as the start of the draft release's
     notes and appends the generated "Installing and verifying" section. -->
Felix 3.0.3 is a maintenance release of [Felix 3.0](https://github.com/ginstrom/felix-cat/releases/tag/v3.0). It fixes bugs that changed locked memories, changed record IDs, lost records or formatting, or lost data in imports and exports. It has no new features.

## Download and install

Download **Felix_Setup_3.0.3.exe** below and run it. It needs:

- 64-bit Windows 10 or 11, and administrator rights to install;
- 64-bit Microsoft Office (Microsoft 365, Office 2021 or 2024) for the Word, Excel and PowerPoint add-ins.

For what to do about Windows security warnings, and how to verify your download, see [Installing Felix](https://github.com/ginstrom/felix-cat#installing-felix).

**Upgrading from 3.0, 3.0.1 or 3.0.2:** run the new installer; it updates Felix in place, keeping your settings and add-in choices.

**Upgrading from 2.0:** see the [3.0 release notes](https://github.com/ginstrom/felix-cat/releases/tag/v3.0#upgrading-from-felix-20). Uninstall 2.0 first, after backing up `%LOCALAPPDATA%\Felix` if you customized it.

## What's new since 3.0.2

### Locked memories

- **Edit and Delete no longer change a locked memory** ([#83](https://github.com/ginstrom/felix-cat/issues/83)). Edit used to add a duplicate record, and Delete said the record was deleted when it wasn't. Now Felix says the memory or glossary is locked, and leaves the record and the page as they were. This covers the Memory and Glossary windows, the Search window (Edit, Delete, Delete Results, Replace and Replace All) and the Memory Manager (Edit, Delete, Trim Spaces, Strip Tags, and Undo).
- **The Edit and Add dialogs don't open for a locked memory.** If the memory is locked while a dialog is open, OK saves nothing and the dialog stays open with your text.
- **Edit Mode is refused if any record it could change is locked.** If a memory is locked while you are in Edit Mode, leaving Edit Mode drops the edits and shows the locked message.
- **Save As on a locked memory makes you its creator and writes the right record count** ([#108](https://github.com/ginstrom/felix-cat/issues/108)). It used to keep the old creator, so the manual's steps for taking over a locked memory didn't work, and the file gave the record count as 4294967295. The memory stays locked.

### Record IDs

- **Updating a record keeps its ID** ([#75](https://github.com/ginstrom/felix-cat/issues/75)). A script's `ReflectChanges`, Correct Translation, and corrections sent from an Office add-in in Review Mode (for example from Excel) used to give the record a new ID, so the next update with the old ID added a duplicate record. A deleted record's ID is not given to a new record, except in the cases under Known issues.
- **Search window Replace and Replace All keep record IDs** ([#121](https://github.com/ginstrom/felix-cat/issues/121)). Before, the replaced record got ID 0, so a script that later used its old ID (for example `ReflectChanges`) added a second record. Editing the blank new-record entry in the glossary window no longer stores a record with ID 0.
- **Save Results no longer changes record IDs** ([#120](https://github.com/ginstrom/felix-cat/issues/120)). Saving search results could change the IDs of the records in your memories, even locked ones, and even when you cancelled the save. Felix now saves copies. The saved file keeps the records' IDs, except where two results have the same ID (records from different memories can): then one of them gets a new ID in the saved file only.
- **Record IDs can still change in some cases.** See Known issues.

### Undo, Trim Spaces and Edit Mode

- **Trim Spaces and Undo no longer lose records** ([#122](https://github.com/ginstrom/felix-cat/issues/122)). A record whose source or translation was empty, or only spaces, could stop Trim Spaces partway, losing that record and the ones after it, sometimes the whole memory. Now Trim Spaces leaves such a record as it was and trims the rest. The message after the action says how many records were left as they were. Strip Tags still removes a record whose source or translation becomes empty, as before. **Undo now puts back every record the action changed or removed**, including records that were already empty. If either action fails, the memory is left as it was and no Undo link is offered.
- **Edit Mode in Review Mode edits the record in review** ([#123](https://github.com/ginstrom/felix-cat/issues/123)). It used to show the last lookup instead. When one match is shown at a time, leaving Edit Mode could save the page to the first match instead of the one shown, even if the first match was in a locked memory and nothing was typed. With no match, it could cause a memory error. Now Edit Mode saves to the match on screen, or to the record in review, and keeps its ID.
- **If you use your own glossary templates:** anything inside a glossary match's hidden details is no longer treated as an editable field when you leave Edit Mode. Felix's own templates have no fields there. Before, text in a record could be read as a field there, and leaving Edit Mode with nothing typed could change Validated, Reliability or the translation. Fields outside the hidden details still work.

### Editing records

- **Edit Record no longer carries formatting over to the next record** ([#125](https://github.com/ginstrom/felix-cat/issues/125)). After you opened a formatted record (even if you clicked Cancel), the next plain record opened with that formatting, and OK saved it, even in fields you didn't change. Editing formatted records in a row added another set of tags each time. Each record now opens with only its own formatting. This also covers Add, the context field and Register Glossary Entries. Ctrl+Z right after the dialog opens no longer brings back text from an earlier use of the dialog.

### Search and Replace

- **Find on the Replace page no longer skips matches** ([#111](https://github.com/ginstrom/felix-cat/issues/111)). After the last match, Find said "No records match your criteria." and the next Find skipped the first match. Now it says "No more matches. Click Find to start again from the first match.", and the next Find shows the first match. If you change the From text or a filter, Find starts again from the first match.
- **Replace changes exactly the record on screen.** Before, Replace did nothing on the last or only match, could skip a match, and after the end could change a record that wasn't shown. If you change the From text or a filter without clicking Find, Replace changes nothing and shows the first match of the new search.

### Import and export

- **Tab-delimited import: the first term now matches** ([#78](https://github.com/ginstrom/felix-cat/issues/78)). A byte order mark at the start of a UTF-8 or UTF-16 file was kept as part of the first term, so lookups never found it. **Glossaries imported with an earlier version aren't repaired:** import the file again, or retype the first term.
- **TMX export keeps tabs** ([#84](https://github.com/ginstrom/felix-cat/issues/84)). Tabs in a source or translation were removed. Line breaks are still removed, as before. Control characters U+0014 to U+001F, which XML doesn't allow, are now removed too.
- **Typed language names work in the export dialog** ([#70](https://github.com/ginstrom/felix-cat/issues/70), part of [#77](https://github.com/ginstrom/felix-cat/issues/77)). Typing a language instead of choosing it from the list gave blank language tags or codes in TMX, Trados text, Multiterm 5.5 and Multiterm 6.0 exports. Now a name that matches the list is accepted, in any case. Any other text, or an empty box, shows a message and keeps the dialog open. The rest of #77 is still open; see Known issues.
- **Importing an empty file shows a plain message** ([#72](https://github.com/ginstrom/felix-cat/issues/72)). A zero-byte Multiterm 5.5 or 6.0, Trados text or TMX file shows "The file is empty or corrupt" instead of a raw exception.
- **Multiterm 5.5 import no longer lists `***` as a language** ([#112](https://github.com/ginstrom/felix-cat/issues/112)).

### Scripting

- **`App2.ActiveMemory` and `App2.ActiveGlossary` return the loaded memory and glossary** ([#76](https://github.com/ginstrom/felix-cat/issues/76)), as the manual says: the one at the top of the list, the same as `Memories.Item(1)` and `Glossaries.Item(1)`. Before, they returned an empty object that wasn't connected to anything. **Note: scripts that write through `ActiveMemory` or `ActiveGlossary` now change the loaded memory or glossary.** This includes `AddRecord`, `RemoveRecord`, the property setters (such as `IsLocked`), `Save` and `SaveAs`. Each read gives a new object, so an object read earlier keeps pointing to the memory that was at the top then, and `Is` comparisons between two reads are False. With nothing loaded, or no glossary window open, they return the same empty object as before, and reading them doesn't create a memory or open a window.
- **Reading `Records` again inside a `For Each` loop no longer breaks the loop** ([#114](https://github.com/ginstrom/felix-cat/issues/114)). It could stop the loop or Felix. Each read of `Records` now gives its own list, so read it again to see new records.

### Office add-ins

- **Word: Get no longer damages table cells** ([#73](https://github.com/ginstrom/felix-cat/issues/73)). With a selection across two or more table cells, Get emptied the first cell and put the translation in front of the second cell's text. Now Felix inserts nothing and shows a message in Word's status bar: "The selection crosses a cell boundary, so nothing was inserted. Select text within one cell." This covers Get, Get and Next, Restore, Restore and Next, glossary entries, automatic translation and memory-to-document translation. Get and Next then stops: it doesn't save the selected text as a translation or move on. Lookup and match scores haven't changed.
- **PowerPoint: the Felix menu labels match their commands** (part of [#80](https://github.com/ginstrom/felix-cat/issues/80)). After a mode switch or User Preferences > OK, the Get and Next and Set items swapped labels, so the item labelled Set ran Get and Next, and in Review Mode the item labelled Set ran Correct and Next. The Review Mode names are still open; see Known issues.
- **PowerPoint: the mode item follows the mode and language** ([#105](https://github.com/ginstrom/felix-cat/issues/105)). It always read "To Review Mode" in English. Now it reads "To Review Mode" or "To Translation Mode", in English or Japanese. Switching modes in Japanese no longer puts the menu back into English.
- **Word: the Reflect Trans Edits error names the right command** (part of [#94](https://github.com/ginstrom/felix-cat/issues/94)). It said "Auto translating until next fuzzy segment". It now says "Reflecting translation edits in the memory (Reflect Trans Edits)".

### Other fixes

- **100 can be typed in the minimum score boxes** ([#102](https://github.com/ginstrom/felix-cat/issues/102)). In Preferences, the glossary's Minimum fuzzy score and the memory's Minimum Match Score stopped at two typed digits, so typing 100 gave 10.
- **"No glossary is open"** ([#74](https://github.com/ginstrom/felix-cat/issues/74)). File > Save As in the glossary window with no glossary open said "The glossary is empty". The message now says what it means. An empty glossary can still be saved.
- **Text fixes** ([#41](https://github.com/ginstrom/felix-cat/issues/41)). The Register to Glossary dialog says GLOSSARY TRANSLATION (it said GLOSARY). In PowerPoint, an error from Keyboard Shortcuts is titled "Shortcuts Error", not "Abbreviations Error".
- **Less work in Debug builds, and no registry read for the user name** (part of [#28](https://github.com/ginstrom/felix-cat/issues/28)). Debug builds, which only people who build Felix use, check the heap less often. Felix no longer reads the user name from the registry: new and changed records use the user name from Preferences, including one loaded with Tools > Load Preferences.

### Manual

- **Corrections** ([#104](https://github.com/ginstrom/felix-cat/issues/104), [#113](https://github.com/ginstrom/felix-cat/issues/113), [#115](https://github.com/ginstrom/felix-cat/issues/115), [#116](https://github.com/ginstrom/felix-cat/issues/116)): Excel's Look up Next searches the sheet's whole used area, with no cell limit; the import and export formats for memories and glossaries are listed separately; the Segmentation settings are described in full; and the Word Review Mode, FAQ and Preferences pages use the current command names. #104 is corrected in English and Japanese. The other Japanese pages still need a translator ([#86](https://github.com/ginstrom/felix-cat/issues/86)).
- **What's New** now lists 3.0.1, 3.0.2 and 3.0.3 ([#87](https://github.com/ginstrom/felix-cat/issues/87)).

## Not repaired

These fixes stop the problems from happening again. They don't repair data that is already affected, and opening and saving a memory doesn't fix it:

- records already saved with extra formatting by Edit Record (#125);
- records already lost by Trim Spaces or Undo (#122), unless they were saved somewhere else;
- record IDs already changed by Save Results (#120) or set to 0 by Replace (#121);
- glossaries imported with a byte order mark in the first term (#78): import the file again, or fix the first term.

## Known issues

- **Undoing a delete gives the restored records new IDs** ([#124](https://github.com/ginstrom/felix-cat/issues/124)). A script that still uses the old ID won't find the record.
- **After Trim Spaces, Strip Tags or Clear, or Undo of Trim Spaces or Strip Tags, a new record can get the ID of a record deleted earlier** ([#150](https://github.com/ginstrom/felix-cat/issues/150)). A script that still holds the deleted record's ID could then update the new record instead.
- **Other cases where record IDs can change:** Edit Mode in the concordance and glossary views, and updates to remote memories.
- **Scripts can still change a locked memory** through the `Record` object's setters and `ClearMemories`. `AddRecord` and `RemoveRecord` still report success on a locked memory ([#89](https://github.com/ginstrom/felix-cat/issues/89)).
- **Trados export, still open** ([#77](https://github.com/ginstrom/felix-cat/issues/77)): some valid Trados exports import back with 0 records, the font names in the file are garbled, and the memory is renamed after the export.
- **PowerPoint Review Mode names** ([#80](https://github.com/ginstrom/felix-cat/issues/80)). In Review Mode the Felix menu still uses the Translation Mode names (Get, Set and so on). The Restore command does nothing ([#81](https://github.com/ginstrom/felix-cat/issues/81)). Toolbar captions and tooltips can also show the other mode's text after a mode or language change ([#155](https://github.com/ginstrom/felix-cat/issues/155)).
- **PowerPoint: with more than one presentation window, the Felix menu and toolbar can show the wrong mode, and after the first window is closed, switching modes fails with error 0x800A01A8** ([#79](https://github.com/ginstrom/felix-cat/issues/79)). After that error, Felix may already be in the other mode even though the menu hasn't changed. Restarting PowerPoint clears the error.
- **Word: translation history doesn't work** ([#94](https://github.com/ginstrom/felix-cat/issues/94), [#14](https://github.com/ginstrom/felix-cat/issues/14)). With Use translation history turned on, Get and Next and Reflect Trans Edits show a COM error.
- **Word: a whole table cell that contains another table** counts as one cell, so Get can still overwrite the inner table ([#73](https://github.com/ginstrom/felix-cat/issues/73)).
- **Abbreviations... in the Word and PowerPoint preferences shows "Invalid class string"** ([#144](https://github.com/ginstrom/felix-cat/issues/144)). The abbreviations editor isn't available.
- **Excel: Look up Next doesn't move on to the next sheet** ([#143](https://github.com/ginstrom/felix-cat/issues/143)).
- **Tools > Load Preferences closes open memories and glossaries without asking to save them** ([#156](https://github.com/ginstrom/felix-cat/issues/156)). Save your work first.
- **Save Preferences stores an unsaved memory as "New"**, and loading those preferences then reports that the file [New] does not exist ([#157](https://github.com/ginstrom/felix-cat/issues/157)).
- **The Japanese Register to Glossary dialog shows "??"** on a PC whose system locale isn't Japanese ([#154](https://github.com/ginstrom/felix-cat/issues/154)).
- **The Search window says "Saved search results" after Save Results is cancelled** ([#158](https://github.com/ginstrom/felix-cat/issues/158)). Nothing was saved.
- **A failed TMX import leaves an empty memory open** ([#140](https://github.com/ginstrom/felix-cat/issues/140)).
- **A UTF-16 tab-delimited file with no byte order mark can't be imported** ([#142](https://github.com/ginstrom/felix-cat/issues/142)). Save it with a byte order mark, or as UTF-8.
- **Scripting: reading `App2.Memories` or `App2.Glossaries` again inside a `For Each` loop over them breaks the loop** ([#139](https://github.com/ginstrom/felix-cat/issues/139)).
- **Slow Debug builds** ([#28](https://github.com/ginstrom/felix-cat/issues/28)) stays open until the Debug lookup that hung has been checked again.
- **TMX import drops properties and notes Felix doesn't recognize** ([#21](https://github.com/ginstrom/felix-cat/issues/21)). They are not kept as extra strings, so a TMX round trip loses them.
- **Felix still uses an older version of its text-editing component, Scintilla** ([#44](https://github.com/ginstrom/felix-cat/issues/44)). Moving to Scintilla 5 is planned as a separate project.
- Unchanged from 3.0: the Excel and PowerPoint add-ins have had less hands-on testing than the Word add-in, and the installer includes only the 64-bit add-ins. Rule Manager, the preference editors and translation history (the old Python tools) still don't work ([#14](https://github.com/ginstrom/felix-cat/issues/14)).
- Other known bugs are listed in [the issue tracker](https://github.com/ginstrom/felix-cat/issues?q=is%3Aissue+is%3Aopen+label%3Abug).

## Privacy

Felix has no telemetry. The update check is the only network request Felix makes on its own: if you turn it on, or choose Help > Check Updates, it asks `api.github.com` for the latest Felix release. GitHub sees your IP address and Felix's version number, and nothing else is sent. Help and FAQ open the online manual in your browser.

## Building from source

See [BUILDING.md](https://github.com/ginstrom/felix-cat/blob/v3.0.3/BUILDING.md).
