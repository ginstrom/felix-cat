# Step 02: TMX export keeps tabs (#84)

Index: [index.md](index.md). Design: release plan section B, #84 and decision 1.

## Objective

A TMX export keeps tab characters in segment text. It still removes LF, CR and every other character that XML 1.0 forbids.

## Context

`CTMXWriter::cleanUpForTMX` (`Felix/TMXWriter.cpp`) removes every character below 20 (decimal), which includes the tab (U+0009). That leaves U+0014 to U+001F in the output, which XML 1.0 doesn't allow. **Decision 1 (approved): keep tabs, also remove U+0014-U+001F, keep removing LF and CR.** This deliberately reverses the existing `cleanUpForTmx` test in `Felix/TMXWriter_test.cpp`, which expects `"f\too hi!"` to become `"foo hi!"`.

Net rule: remove every character below U+0020 except the tab. (U+0000-U+0013 were already removed; U+0014-U+001F are new.)

## Scope

- Change the loop condition in `cleanUpForTMX`. Don't change `strip_html_symbols` or anything else.
- Update the existing test to expect the tab kept, and add the cases below.

## Verification (write these first)

In `Felix/TMXWriter_test.cpp`:
1. `cleanUpForTmx` (updated): `"f\too hi!"` stays `"f\too hi!"`.
2. LF and CR are removed: `"a\nb\rc"` gives `"abc"`.
3. Each of U+0000 (use a wide string built with an explicit length), U+0001, U+000B, U+000C, U+0013, U+0014, U+0018, U+001F is removed.
4. U+0020 (space) and U+007F stay.
5. Round trip: write a memory with a tab in the source and the translation through `CTMXWriter` to a temp file (see existing write tests in that file for the setup), read the file text and check the tab is in the `<seg>`; import it with `CTMXReader` (existing reader tests show how) and check the record text still has the tab.

Expected before the fix: the updated test 1 and the tab round trip fail; the U+0014/U+0018/U+001F cases fail. Record the exact count. Mutations: restore the old limit (`< 20`); remove LF handling by testing `< 0x0A` only; allow all of U+0014-U+001F; drop the tab exception. Each must fail a test.

Run: `tools/run-test-suites.ps1 -Only` the suites that contain these tests (list them with `BOOST_TEST_LIST_CONTENT`; the TMX writer suites are named `CTmxWriterTestCase...`), then the full run.

## Completion criteria

- [ ] Red, green and mutation results in the execution record. Note that the old test's expectation was changed on purpose.
- [ ] Committed with the step ID; index updated.

## Execution record

