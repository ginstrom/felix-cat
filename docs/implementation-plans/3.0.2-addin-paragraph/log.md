# Log

Plan: [index.md](index.md). Accumulates across steps: baseline test totals, environment notes, step outcomes, review and QA records.

## Baseline test totals (Debug|x64)
To be measured by step 01 before any change. Last recorded at the end of 3.0.1: Test_WordAssist 175, Test_PPT 111.

| Program | Baseline | After 01 | After 02 | After 03 |
|---|---|---|---|---|
| Test_WordAssist | 177 cases / 528 assertions | 184 / 549 | | |
| Test_PPT | 111 cases / 366 assertions | 114 / 373 | | 114 / 373 |

After 02 (kept out of the table to avoid a merge conflict with step 03): Test_WordAssist 184 / 549, unchanged (step 02 adds no unit tests; its call sites are COM-only). WordAssist Debug|x64 builds; Office registration of the Debug DLL needs an Administrator prompt.

## Environment notes
- Fresh worktrees need git-ignored `Dependencies.local.props` (BoostDir C:\local\boost_1_91_0; WtlDir and FelixTlbDir pointing at the main checkout's `third_party\wtl\Include` and `Felix\Testing`). Test_WordAssist also needs `WordAssist.vcxproj` built once first (generates `AddIn.h`). Python is missing, so `runlog` was not used; commands were run directly.

## Step outcomes

- 01: engineer sonnet, reviewer sonnet, verdict clean, 1 review round (commits 3de99f0, 80dd940; blank-line fixes in the follow-up commit).

- 02: engineer opus, reviewer opus, clean, 1 round (7912f85).

- 03: engineer opus, reviewer opus, clean after 2 rounds (66fe115, 29888e3; round 1 blocking: mark-only Set fell through to the shape-range fallback).

- Overall review: opus, clean (2748485).

## QA
- 2026-11-30, P1 (Set and Correct): PASS in PowerPoint, after the release, in a Debug build of the v3.0.2 commit (4723453). Not run on the released program files. Method and controls: `docs/release-3.0.2-verification.md`, section 3. The release QA results (2026-11-29) are in sections 1 and 2 of that document.
