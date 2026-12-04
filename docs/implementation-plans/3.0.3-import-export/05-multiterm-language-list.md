# Step 05: `***` listed as a language (#112)

Index: [index.md](index.md). Design: release plan section B, #112.

## Objective

When importing a Multiterm 5.5 file, the language dialog lists only real languages. The `***` record separator is never offered. The code that builds the list is a function the tests can call without the dialog.

## Context

`CImportMultitermFile::import_multiterm55` (`Felix/ImportMultitermFile.cpp`) first scans the file to build the language set:
```cpp
boost::tie(col1, col2) = get_multiterm55_line(reader) ;
if ( col1 != "Notes" && col2.find("***") == string::npos) languages.insert( string2wstring( col1 ) ) ;
```
The import itself uses `next_is_record_separator(reader)` to find `***` before the next `<` tag. The scan doesn't, so when a `***` follows a field line on its own line the next `get_multiterm55_line` call can read `***` as part of the next field (or as a tag name), and a language called `***` appears in the list. Reproduce this in a test first and see what `col1`/`col2` are for the input in the issue.

## Contract produced

In `CImportMultitermFile` (public):
```cpp
// The language names in a Multiterm 5.5 text, without "Notes" and without "***".
std::set<tstring> get_multiterm55_languages(textstream_reader< char > &reader) const;
```
`import_multiterm55` calls it (and keeps the line count it needs; compute that in the same pass or separately, without changing the count's value for existing files). The scan must use `next_is_record_separator` the same way `import_multiterm_55_text` does.

## Verification (write these first)

In `ImportMultitermFile_test.cpp`:
1. Text with a final `***` (`rec55(...)` helper writes one after each record): languages are exactly `{English, Japanese}`.
2. Text without a final `***`: the same.
3. Text with `***` between records only: the same.
4. Notes are never listed; a third real language is listed.
5. Empty text gives an empty set.
6. The line count used for progress is unchanged for the existing files (compare against the old loop's count in a test).

Expected before the fix: the function doesn't exist, so add an empty one first (returning an empty set) and record failures; also run the old scan loop inline in a scratch test to show `***` appears in the unfixed code, and record that result. Mutations: drop the `next_is_record_separator` check; drop the "Notes" exclusion; stop skipping `col2` containing `***`. Each must fail a test.

## Completion criteria

- [ ] Red, green and mutation results in the execution record.
- [ ] Committed with the step ID; index updated.

## Execution record

