# Log

Plan: [index.md](index.md). Accumulates across steps: environment notes, step outcomes, the #18 time-box record.

## Environment notes
- Node v24.11.1 is installed (runs `docs/manual/en/_static/build-search-index.cjs`). Python is not installed: no Sphinx, no `runlog`. The Sphinx sources of the manual are not in the repository; the checked-in HTML is the source.
- Working-tree files are CRLF (git autocrlf); the repository blobs are LF. Edit byte-safely and check `git diff --stat`.

## Step outcomes
- 01: done, commit 1be0c26. Engineer: sonnet. Reviewer verdict: clean. Review rounds: 1.
- 02: done, commit 3ae549b. Engineer: sonnet. Reviewer sonnet, clean, 1 round. Item 4 per Q1 option (a). Deferred (out of scope for #42): jp getting-started.html 2.2.2 obsolete registration section.
- 03: done, commit 3916b19 (hash recorded in c4379a4). Engineer: opus. Reviewer verdict: clean. Review rounds: 1.
- Overall review (workstream F): opus, round 1: changes needed (en/3_4.html Find Text, jp untagged Replace example, en legacy Save/Open formats, jp どのフィールド, jp 2.2.2 licensing, feature record) -> fixed in 208422a; jp index regenerated, English index unchanged.

## #18 time-box record
Started: 2026-11-29 14:23 (local). Deadline: 2026-11-30 14:23. Ended: 2026-11-29 14:27 (local). Outcome: done within the time box; not deferred. Checks 1-4 pass over HTTP (see 03 execution record). 33 Japanese pages indexed (every page with the current layout reachable from index.html; legacy flat pages such as 3_2_11.html are not linked and not indexed, as in English).
