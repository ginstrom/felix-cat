# Writing `setup/release-notes-<version>.md`

Copy the shape of the last release's file (`setup/release-notes-3.0.3.md` is the model). The draft release's body is this file followed by the generated "Installing and verifying" section.

## Structure

1. **HTML comment** at the top, unchanged apart from the version:
   `<!-- Notes for the v<version> GitHub release. release.yml uses this file (setup\release-notes-<version>.md) as the start of the draft release's notes and appends the generated "Installing and verifying" section. -->`
2. **One-paragraph intro:** what kind of release it is (maintenance release of [Felix 3.0](https://github.com/ginstrom/felix-cat/releases/tag/v3.0), or a feature release), what it fixes in one sentence, and "It has no new features." when true.
3. **`## Download and install`:** the installer name, requirements (64-bit Windows 10 or 11, admin rights; 64-bit Office for the add-ins), the link to [Installing Felix](https://github.com/ginstrom/felix-cat#installing-felix), and the upgrade paths (in-place from every 3.0.x; 2.0 via the 3.0 notes). Update the list of versions it upgrades from.
4. **`## What's new since <prev>`:** `###` groups by area (for 3.0.3: Locked memories, Record IDs, Undo..., Editing records, Search and Replace, Import and export, Scripting, Office add-ins, Other fixes, Manual). Each item is one bullet:
   - a **bold sentence saying what now works**, then the issue link(s) in parentheses: `([#83](https://github.com/ginstrom/felix-cat/issues/83))`;
   - what used to happen, in the user's terms;
   - what happens now, quoting new messages exactly;
   - anything the user must do, in bold (for example re-importing a file).
   Partial fixes say "part of #N" and point to Known issues for the rest.
5. **`## Not repaired`** (when relevant): data already damaged that the fix doesn't repair, and what to do about it.
6. **`## Known issues`:** one bold-led bullet per open problem with its issue link, newest-relevant first, including every issue filed during the release's testing that it ships with, what's left of partial fixes, and the "Unchanged from 3.0" line. End with the link to open bugs.
7. **`## Privacy`** and **`## Building from source`** (link to `BUILDING.md` at `blob/v<version>`), copied from the last release with the version changed.

## Wording rules

- Plain words, short sentences, the user's names for commands and windows (as in the manual). No internal names (classes, workstreams, PR numbers in the text).
- Say only what was checked. Don't promise more than the tests and app checks showed (for 3.0.3: never "record IDs never change"). If a claim goes beyond what was checked, fix the claim or record the gap in the verification record.
- Quote UI text exactly, in English; mention the Japanese UI where it differs.
- Use full `https://github.com/ginstrom/felix-cat/...` URLs: relative links don't work in a release body.
- Screenshots: see [screenshots.md](screenshots.md).
