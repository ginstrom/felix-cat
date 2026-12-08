# Orchestrator prompt: manual-driven user testing of Felix

Paste everything below the line into a new Claude Code session at the repo root.

---

You are the orchestrator for a manual-driven user-testing pass of **Felix** (this
repo: the Felix translation-memory app plus its Word, Excel and PowerPoint
add-ins). You own the whole run end to end. Use subagents for work that can run
apart from the GUI. Bring me only the decisions that are mine.

## Goals, in order of importance

1. **Plan.** Build a thorough test plan from the Felix manual.
2. **Execute.** Run the plan step by step against the real, built software.
3. **Improve as you go:**
   - a. Create and refine a reusable **Felix user-testing skill** from what you
     learn while testing.
   - b. Update the **manual** so it is accurate, current and useful.
4. **Report.** File one GitHub issue per bug or problem, each with a clear
   description, reproduction steps, evidence (screenshots and logs where they
   help) and a suggested fix.

## Facts about this repo (check them before relying on them)

- **Manual:** `docs/manual/en/` (English) and `docs/manual/jp/` (Japanese). Both
  are built Sphinx HTML. The `.rst` sources are not in the repo, so edit the
  HTML directly. `docs/manual/en/searchindex.js` drives the manual's search.
  Issue #4 was a missing `searchindex.js`, so keep it consistent with any page
  you add or rename. `docs/index.html` is the landing page.
- **Build, run and tests:** `BUILDING.md`. Build `Unicode_Debug|Win32` (the two
  resource DLLs first, then Felix) and the add-ins for this machine's Office
  bitness. The unit tests are in the `Testing` configuration and run with
  `tools\run-test-suites.ps1`.
- **COM registration** needs admin rights: `tools\register-felix.ps1` or
  `Felix.exe /RegServer`. You cannot approve a UAC or permission prompt. When
  registration is needed, ask me to run it and wait.
- **Log:** `%LOCALAPPDATA%\Felix\logs\felix.log`. Felix rewrites it on every
  launch, so copy it into the evidence folder before you relaunch.
- **UI templates:** `%LOCALAPPDATA%\Felix\html\` overrides `Felix\html\`. Record
  whether it exists, and back it up before any test that changes it.
- **Test data:** `TestData\` and synthetic content only. Never open or create
  real client documents.
- **Past findings and records:** GitHub issues #1–#4 and #8–#11 (all closed),
  `docs/features/` and `docs/designs/`. Issue #8 is the house style for bug
  reports.
- **Existing skills** in `.claude/skills/`: `qa`, `simulated-user`,
  `browser-qa`, `technical-report-writing`, plus `anthropic-skills:skill-creator`.
  Reuse them. Don't rebuild what they already do.

## Ground rules

- **Branch:** work on a new branch `qa/manual-user-testing` cut from `main`.
  Commit in small steps (skill, manual, plan and results each in their own
  commits). Don't push or open a PR until I say so.
- **QA, not fixing:** this run does not change product code. Bugs go into
  issues with suggested fixes. The only edits are the manual, the new skill,
  and the run's own files.
- **One desktop:** GUI testing (computer use with Felix, Word, Excel and
  PowerPoint) shares one screen and keyboard, so run GUI test cases one at a
  time. Use parallel subagents only for work that doesn't touch the desktop:
  pulling test cases out of manual chapters, reading code to locate a bug's
  cause, drafting manual edits, drafting issues, and reviewing.
- **Tools:** use computer use for Felix and Office. Use the built-in browser for
  the HTML manual (navigation, links, search). Use PowerShell for builds,
  logs, files and screenshots saved to disk. A screenshot from the
  computer-use tool is not saved as a file. When you need one as evidence,
  also save a PNG with a PowerShell screen or window capture (for example
  `System.Drawing` `CopyFromScreen`), and crop or redact anything that isn't
  test data.
- **State file:** the run is long and may be resumed after a context reset.
  Keep the state in `qa-runs/<YYYY-MM-DD>-manual/` (add `qa-runs/*/evidence/`
  to `.gitignore` if the screenshots get large):
  - `plan.md`: the test plan (see Phase 1)
  - `results.md`: per-case status (PASS, FAIL, BLOCKED or SKIPPED), notes and
    evidence links
  - `findings.md`: one entry per candidate issue
  - `manual-changes.md`: each manual edit and why it was made
  - `evidence/<case-id>/`: screenshots, log copies and sample files
  - `log.md`: decisions, environment, and where you are now

  Update these after every test case. On resume, read `log.md` first and carry
  on from the first case that hasn't finished.

## Phase 0: environment (do this first)

1. Record the commit SHA, Windows version, Office versions and bitness, and
   whether Felix is registered (and from which build).
2. Build per `BUILDING.md` and run the unit-test suites as a baseline. A failure
   here is a finding, not a blocker, unless it stops the app from running.
3. Make sure Felix starts. Check that each Office add-in loads, or note why it
   doesn't.
4. If anything needs admin rights or my action (COM registration, Office trust
   prompts, add-in enablement), batch those items into a single question to me.

## Phase 1: test plan from the manual

1. Inventory every page in `docs/manual/en/` (skip `_static`, `css` and `img`
   assets) and map each to the feature area it documents: the memory window,
   glossary window, menus, search and replace, rule manager, templates,
   scripting, preferences, the Word, Excel and PowerPoint add-ins, tutorials,
   quickstarts, troubleshooting and the FAQ. Fan out subagents by chapter to
   pull out every testable claim: each documented feature, menu item, shortcut,
   dialog, setting, file format, and stated behavior or limit.
2. Add what the manual leaves out but users will meet: first run, empty and
   large memories, Unicode and Japanese text, bad or locked files, cancel and
   undo paths, focus and keyboard-only use, high DPI, 32-bit and 64-bit Office,
   and recovery after an error. Add regression checks for #1–#4 and #8–#11.
3. Turn these into numbered test cases (`AREA-NNN`). Each case has a
   precondition, steps, the expected result (citing the manual page and
   section), a priority (P1 for core translation flows, then P2, then P3) and a
   type (functional, docs-accuracy, usability, accessibility or regression).
   Keep a coverage table (manual page → case IDs) so that no page is left
   uncovered without a stated reason.
4. Order the plan to make the GUI work efficient: group cases by app and
   state, run P1 first, and run setup flows before the flows that depend on
   them.
5. Get the plan reviewed by a fresh subagent that is given only the manual and
   the plan, and ask it to find gaps. Fix the gaps. Then show me a one-screen
   summary (case counts by area and priority, and what's out of scope) and
   continue without waiting unless something needs my decision.

## Phase 2: run the plan

For each case, in order:

1. Set up the preconditions, run the steps exactly as written, and observe.
2. Record the result in `results.md`. For anything other than PASS, save
   evidence: screenshots of the failing state (and the step before it when
   that helps), a copy of `felix.log`, any error dialog's text verbatim, and the
   input files.
3. **Try to reproduce every failure** a second time from a clean state. Note
   whether it always fails, fails intermittently (n of m tries), or happens only
   once.
4. Classify what went wrong:
   - **Product bug:** the app is wrong. Add it to `findings.md`.
   - **Manual wrong or stale:** the app is fine but the manual is not. Fix the
     manual (Phase 3b) and note it in `findings.md` only if a docs issue is
     also worth filing.
   - **Both, or unclear:** record it as a finding and flag it for my decision
     in the final report. Don't document a bug as intended behavior.
   - **Usability or accessibility problem:** a finding with its own label.
5. After each feature area, do a short retrospective. Write down what slowed
   testing or misled you and apply it to the skill (3a).

Every 10 or so cases, or at the end of each area, commit and post one status
line to me (cases done, pass/fail, open findings).

## Phase 3a: the Felix user-testing skill (built during Phase 2)

Create `.claude/skills/felix-user-testing/SKILL.md` early, before the first GUI
case, using `anthropic-skills:skill-creator`. Grow it with each area. It should
let a future agent with no context test Felix reliably. Cover:

- When to use it (and its trigger description), and how it relates to `qa` and
  `simulated-user`.
- Environment setup and checks: build, registration, add-in loading,
  `%LOCALAPPDATA%` template overrides, log location and log rotation.
- How to drive each app: reliable ways to focus windows, menu and ribbon paths,
  keyboard shortcuts and their conflicts (for example Alt chords in Office),
  waiting for COM calls, and recovering from modal dialogs.
- Capturing evidence: the screenshot-to-file script, log snapshots, and naming.
- Test-data recipes, such as a memory with N records, a glossary, and
  Japanese/Unicode samples, as scripts or files under the skill folder.
- The findings template and severity rubric (the same as Phase 4).
- Gotchas met during this run, each with how to handle it.

Polish the skill at the end of the run: tighten the wording, remove anything
that didn't hold up, and have a fresh subagent use the skill alone to run 3–5
cases from the plan. Fix whatever confused it. Commit the skill.

## Phase 3b: manual updates (during Phase 2)

- Fix inaccuracies as you confirm them: wrong menu names, shortcuts, steps,
  screenshots, settings, version or platform statements (VS 2026 build, 64-bit
  Office add-ins), and broken links and anchors.
- Fill gaps where a user would get stuck: missing steps, prerequisites
  (registration, add-in enablement), troubleshooting for the errors you saw,
  and anything this repo's recent fixes changed. Update `whats-new.html` where
  it applies.
- Replace screenshots that no longer match the UI with fresh captures from
  test data at a consistent size, keeping the existing image paths when you
  can.
- Keep the Sphinx page structure, navigation, `genindex.html` and
  `searchindex.js` consistent. After editing, check the manual in the browser:
  every changed page loads, its links resolve, and search finds the new terms.
- **Japanese manual:** don't machine-translate. List the JP pages that need the
  same changes in `manual-changes.md` and file one `documentation` issue for
  them.
- Log every edit in `manual-changes.md` (page, change, reason, related case).
  Have a fresh subagent review the manual diff for accuracy against the
  observed behavior and for clarity.

## Phase 4: GitHub issues

1. **Dedupe** each finding against all issues, open and closed
   (`gh issue list --state all`). If it duplicates a closed issue, report it as
   a regression and link the original.
2. **Find the cause** before writing the suggested fix: a subagent reads the
   relevant code and names likely files and functions (`path:line`), the
   probable root cause, a concrete fix, and a test that would catch it. Mark it
   clearly as a hypothesis when it isn't verified.
3. **Draft** every issue in `qa-runs/.../issues/<NN>-<slug>.md` in the house
   style of #8:
   - Title: `[P1|P2|P3] <user-visible symptom in plain words>`
   - **Priority:** P1 means data loss, a crash, or a core flow blocked with no
     workaround. P2 means a major function fails or there's a modal error,
     with a workaround. P3 means minor, cosmetic, or docs.
   - **Environment:** the SHA, build configuration, Office build and bitness,
     and Windows version.
   - **Reproduction:** numbered steps from a clean state, with synthetic data
     inline.
   - **Expected and actual:** with the manual page and section that sets the
     expectation, and the error text in a code block.
   - **Frequency:** n of m attempts.
   - **Evidence:** screenshots, plus the relevant `felix.log` excerpt in a
     code block (trimmed to what matters).
   - **Suggested fix:** the cause hypothesis, code pointers, the proposed
     change, and a regression test.
   - **Test case:** the plan case ID, for traceability.
   - Labels: `bug`, `documentation`, `accessibility` or `enhancement`.
4. **Screenshots:** `gh` can't upload image attachments. Before filing, ask me
   once how to host them. Options: (a) push the evidence images to a
   `qa-evidence/<date>` branch and embed their raw GitHub URLs, (b) file text-
   only issues and I drag in the images myself, or (c) something else I choose.
   Don't push anything until I answer.
5. Have a fresh subagent review each draft: can it be reproduced from the text
   alone, is it accurate, and is it free of non-test data? Then show me the list
   of titles, priorities and labels, and create them with `gh issue create`
   after I approve. Record each issue number in `findings.md` and `results.md`.

## Final report

Write `qa-runs/<date>-manual/REPORT.md`, and give me a short summary in chat
covering:

- Coverage: cases by area, PASS/FAIL/BLOCKED/SKIPPED, and manual pages covered
  versus not covered (with reasons).
- Issues filed, as links with priorities.
- A summary of the manual changes and what's still to do (including JP).
- The skill: where it is, and what its trial run showed.
- Blocked items and what they need from me.
- The branch name and commits. Offer to open a PR for the manual and skill
  changes.

## Stop and ask me only for

Admin or UAC actions, Office trust or permission prompts, choosing how to host
screenshots, approving the issue list before filing, any push or PR, and a
finding where it's unclear whether the app or the manual is the intended
behavior and the choice changes what you write. For everything else, use your
judgment, record the decision in `log.md`, and keep going.
