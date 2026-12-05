# Step 10: Vendor the Memory Serves contract into felix-cat

Index: [index.md](index.md) · Design: [../../designs/memory-serves-rescue.md](../../designs/memory-serves-rescue.md) (§5.4, §5.5, §7) · Repo: **felix-cat**, branch `feature/memory-serves-client` cut from `main`.

## Objective

Bring a pinned copy of the server's API contract fixtures and scoring vectors into felix-cat. Add a script and a CI job that fail when the copy drifts from the pinned server tag. Add a C++ test proving that Felix's own normalization (`CmpMaker`) and score (`Distance::edist_score`) agree with the shared scoring vectors.

When this step is done, steps 11–12 have fixtures to build `FakeTransport` on, and acceptance criterion A10 is covered on the Felix side.

## Requirements and context

- **R7.** Server candidate selection uses the same normalization and score as Felix, so the server never drops a record Felix would score at or above `min_score`. The vectors pin this. **A10:** the golden scoring vectors pass in both the server's pytest suite and Felix's C++ suite.
- **R18 (part).** The client is tested against one shared fake transport that serves the contract fixtures. This step supplies the fixtures; step 11 builds the fake.
- **Contract first.** The server repo's `docs/api/v1.md` and `fixtures/` are the source of truth. felix-cat holds a pinned copy. Updating it is a deliberate PR that changes `PINNED_VERSION.txt`, and the copy must never be edited by hand.

### Contracts (copied unchanged from the index)

**C3 (scoring vectors; produced by step 02 in the server repo).** `fixtures/scoring/vectors.json` is a JSON array of `{"name": str, "a": str, "b": str, "flags": {"case": bool, "width": bool, "hira": bool}, "normalized_a": str, "normalized_b": str, "min_score": float, "score": float, "subscore": float}`. Scores are rounded to 6 decimals, and comparisons use an absolute tolerance of 1e-6.

Semantics (server side, for reference):

- `normalize(text: str, *, case: bool, width: bool, hira: bool) -> str`: strips tags first (as Felix's `strip_tags`), then the same transforms in the same order as `CmpMaker::normalize` (`Felix/segment.h`). Note that `hira` folds **hiragana to katakana** (`str::normalize_hiragana_to_katakana`), and `width` follows `str::normalize_width` exactly, quirks included. The code is the spec, not the design's prose.
- `score(a: str, b: str, min_score: float = 0.0) -> float`: exactly `Distance::edist_score` (`common/distance.cpp:254`) on already-normalized strings, with lengths in UTF-16 code units.
- `subscore(entry: str, query: str, min_score: float) -> float`: exactly `Distance::subdist_score(entry, query)` (`common/distance.cpp:316`), the approximate-substring (Sellers) score Felix uses for glossary lookups. It's 1.0 when `entry` is a substring of `query`.
- Superset invariant: `score(a, b, m) >= m` whenever Felix's `edist_score >= m` for the same normalized inputs.

**C6 (contract fixtures and vendoring; server side produced by steps 07 and 02).**

- Server: `fixtures/contract/seed.json` (memories, records and users loaded with `Store.bulk_load`; users' passwords given in plain text under `"password"` and hashed at load).
- One file per exchange, `fixtures/contract/<NN>-<name>.json`: `{"name": str, "request": {"method", "path", "headers": {}, "body": object|null}, "response": {"status": int, "body": object|null}}`. The value `"<any>"` in a response matches anything (tokens, times).
  - Required names: `info`, `login-ok`, `login-bad`, `memory-get`, `memory-get-404`, `memories-list`, `records-page`, `record-get`, `record-add-new`, `record-add-existing`, `record-update`, `record-update-404`, `record-update-conflict`, `record-delete`, `record-delete-404`, `search-source`, `search-trans`, `gloss-exact`, `gloss-fuzzy`, `concordance-source`, `concordance-trans`, `forbidden-delete-anon`, `unauthenticated-bad-token`, `old-api-gone`.
  - Exchanges are replayed in file-name order against one fresh server seeded from `seed.json`.
  - The list above is the minimum. Steps may add exchanges (08 adds `export-unknown-format` and `export-tmx-languages-required`), and re-pinning in felix-cat picks them up.
- When serving a fixture, a fake substitutes `"<any>"` with fixed values: tokens `"fake-token"`, times `"2026-01-01T00:00:00Z"`, any other value `""`.
- felix-cat copy: `TestData/memory_serves/v1/contract/*.json`, `TestData/memory_serves/v1/scoring/vectors.json`, and `TestData/memory_serves/v1/PINNED_VERSION.txt`, whose content is the server git tag (first pin: `v3.0.0-api.1`).
- Drift check: `tools/check-memory-serves-fixtures.ps1 [-Repo ginstrom/memory-serves] [-LocalRepo <path>]` compares the copy with the files at that tag and exits 1 if they differ.

### Shared constraints that apply here

- **No pushing, tagging, releases, repo creation, or GitHub settings changes** unless the maintainer says so in the executing brief. Never add `Co-Authored-By`, "Generated with" or any other AI attribution to commits, PRs or files.
- **Tests first.** One shared fake per interface. Be exact about what each test covers.
- **Felix builds and tests:** `msbuild Felix\Felix.vcxproj /p:Configuration=Testing /p:Platform=Win32 /m` (after a `Unicode_Debug` build of the resource DLLs; see BUILDING.md §5), then `powershell -ExecutionPolicy Bypass -File tools\run-test-suites.ps1 [-Only suite1,suite2]`. Test files pair with sources (`foo.cpp` + `foo_test.cpp`) inside `Felix\Felix.vcxproj`. `Testing` treats warnings as errors.
- **Long commands:** run MSBuild and full test runs in the background or with a generous timeout, and read only the tail.
- **Scripts** must run under Windows PowerShell 5.1 (local) and `pwsh` (CI runner). Test with both if `pwsh` is present.
- **Leave unrelated files alone:** `docs/prompts/`, `docs/release-3.0.3-plan.md`, `qa-runs/`, and other uncommitted files that aren't yours.

## Dependencies and prerequisites

- **Step 02 (server repo):** produces `fixtures/scoring/vectors.json` in the C3 shape.
- **Step 07 (server repo):** produces `fixtures/contract/*.json` and `seed.json` in the C6 shape, and the local tag `v3.0.0-api.1` (the index's checkpoint after 07).
- **Environment:** the server repo working copy at `..\memory-serves` (a sibling of the felix-cat checkout), tagged `v3.0.0-api.1`. Until the maintainer has created and pushed `ginstrom/memory-serves` on GitHub, use `-LocalRepo ..\memory-serves`. The GitHub (`-Repo`) path can't be verified end to end before then; record that.
- **Existing code this step uses (inspected):**
  - `Felix/segment.h`: `class CmpMaker(bool ignore_width=false, bool ignore_hira_kara=false, bool ignore_case=false)` with `wstring make_cmp(const wstring rich) const` (`strip_tags`, then `normalize`). Note the constructor's argument order: width, hira/kata, case.
  - `common/distance.h`: `class Distance(double min_score=0.5f)`, `set_minscore(double)`, `double edist_score(const std::wstring&, const std::wstring&)`. The length prefilter uses the member `minscore`, so set it to the vector's `min_score` before scoring.
  - `common/distance_test.cpp`: the existing Distance tests, for style.
  - `common/test_paths.h`: `repo_path(LPCTSTR relative)`, which resolves paths in the source tree from the test exe's location. Use it to locate `TestData\memory_serves\v1\...`.
  - `.github/workflows/build.yml`: one `build` job on `windows-latest` that builds and packages and runs no tests. Action majors in use: `actions/checkout@v7`, `actions/upload-artifact@v7`, `microsoft/setup-msbuild@v3`.
- **Boost.JSON (from C7, this step produces the file):** JSON goes through Boost.JSON. `boost/json/src.hpp` is compiled in exactly one translation unit, `Felix/boost_json_impl.cpp` (created by step 10, whose C++ scoring-vector test is the first user). Every other file includes only `boost/json.hpp`. Create `Felix/boost_json_impl.cpp` (just `#include "stdafx.h"` if the project requires it, then `#include <boost/json/src.hpp>`, wrapped in `#pragma warning(push/pop)` if `Testing`'s warnings-as-errors trips on Boost headers), add it to `Felix\Felix.vcxproj` for every configuration, and have the test include only `boost/json.hpp`. Don't hand-roll a JSON parser.

## Scope and implementation guidance

Paths below marked *(new)* are proposed by the plan. Everything else exists today.

1. **Vendored copy** *(new)*: `TestData/memory_serves/v1/contract/*.json` (including `seed.json`), `TestData/memory_serves/v1/scoring/vectors.json`, and `TestData/memory_serves/v1/PINNED_VERSION.txt` containing `v3.0.0-api.1` and a trailing newline.
   - Copy the files byte-for-byte from the server repo at that tag (`git -C ..\memory-serves show v3.0.0-api.1:<path>` or `git archive`), not from its working tree.
   - Add a short `TestData/memory_serves/v1/README.md`: where the files come from, "do not edit; update by changing `PINNED_VERSION.txt` and re-copying", and the drift-check command.
   - Make sure `.gitattributes`/`autocrlf` doesn't rewrite line endings in these files (add `TestData/memory_serves/** -text` if needed), so byte comparison stays stable.
2. **Drift check** *(new)*: `tools/check-memory-serves-fixtures.ps1 [-Repo ginstrom/memory-serves] [-LocalRepo <path>]`.
   - Reads the tag from `PINNED_VERSION.txt`.
   - Lists the files under `fixtures/contract/` and `fixtures/scoring/vectors.json` at that tag:
     - with `-LocalRepo`: `git -C <path> ls-tree`/`show`;
     - otherwise: `gh api repos/<Repo>/contents/...?ref=<tag>` (raw), or `git ls-remote` plus a shallow fetch into a temp folder. Pick one and document it in the script header.
   - Compares bytes (SHA-256) with the vendored copy, in both directions: missing, extra and changed files all count.
   - Prints each difference and exits 1 if any; otherwise prints `fixtures match <tag>` and exits 0.
   - Has no side effects on the repo, and cleans up its temp folder.
3. **CI job** *(new)*: in `.github/workflows/build.yml`, add a separate lightweight job `memory-serves-fixtures` on `windows-latest`, with `actions/checkout@v7` then `pwsh` running the script with `-Repo ginstrom/memory-serves`, and `GH_TOKEN: ${{ github.token }}` if using `gh`.
   - The public repo doesn't exist yet, so guard the job so it doesn't fail the build before then. Make it `continue-on-error: true`, with a comment naming the condition for removing that line: "remove once ginstrom/memory-serves is public and tagged".
   - Don't touch the existing `build` job.
4. **C++ scoring-vector test** *(new)*: `common/scoring_vectors_test.cpp`, added to `Felix\Felix.vcxproj`'s test sources in the same way as `common/distance_test.cpp` is (check how that file is listed and mirror it). Top-level Boost.Test suite `test_scoring_vectors`. It loads `vectors.json` via `repo_path(_T("TestData\\memory_serves\\v1\\scoring\\vectors.json"))` (UTF-8 file, converted to `std::wstring`), and for each vector:
   - `CmpMaker(flags.width, flags.hira, flags.case).make_cmp(a) == normalized_a`, and the same for `b`;
   - `Distance d(min_score); d.edist_score(normalized_a, normalized_b)` equals `score` within 1e-6;
   - `d.subdist_score(normalized_a, normalized_b)` equals `subscore` within 1e-6 (C3: `subscore(entry, query)` is exactly `subdist_score(entry, query)`, with `a` as the entry and `b` as the query);
   - failure messages name the vector's `name`.

   Also test that the vectors file is non-empty and that every C3 field is present, so a truncated copy fails loudly.
5. **Docs:** add a few lines to `BUILDING.md` under the tests section: what `TestData/memory_serves/v1` is, how to update the pin, and how to run the drift check.

**Out of scope:** `FakeTransport`, the HTTP client (step 11), and any change to `memory_remote` or the remote tests (step 12).

**If the vectors disagree with Felix:** the vectors are wrong or the server's `matching.py` is. Felix's behavior is the reference (design §5.5). Don't change `CmpMaker` or `Distance`. Record the failing vector names, and send the fix back to server step 02 (new vectors, new tag, re-pin).

## Verification

- **Drift check, positive:** `powershell -ExecutionPolicy Bypass -File tools\check-memory-serves-fixtures.ps1 -LocalRepo ..\memory-serves` → exit 0, `fixtures match v3.0.0-api.1`. Run it with `pwsh` too, if present.
- **Drift check, negative:** temporarily change one byte in a vendored contract file, delete one file, and add one stray file. The script exits 1 and lists all three. Restore the files (`git checkout -- TestData/memory_serves`) and confirm exit 0 again.
- **C++ test:** build `Testing|Win32`, then `powershell -ExecutionPolicy Bypass -File tools\run-test-suites.ps1 -Only test_scoring_vectors` → passes, with the assertion count equal to 4 × the number of vectors plus the file-shape checks. Prove it can fail: temporarily edit one `score` in a *copy* of the file pointed to by a local, uncommitted change. The suite fails and names the vector. Revert.
- **No regressions:** `tools\run-test-suites.ps1 -Only TestDistance,test_scoring_vectors` (or the full run if time allows). Record the counts.
- **CI:** `build.yml` still parses. Check with `gh workflow view` after a push if the maintainer pushes; otherwise review the YAML by eye and record that it was unverified.

## Completion criteria

- [ ] `TestData/memory_serves/v1/` holds byte-identical copies from tag `v3.0.0-api.1`, plus `PINNED_VERSION.txt` and `README.md`.
- [ ] `tools/check-memory-serves-fixtures.ps1` passes on the copy, fails on the three kinds of drift, and works with `-LocalRepo`. The `-Repo` path is implemented and its unverified status is recorded until the GitHub repo exists.
- [ ] The `memory-serves-fixtures` CI job has been added with the documented `continue-on-error` guard.
- [ ] `test_scoring_vectors` passes in `Testing|Win32`, and a deliberate bad vector makes it fail.
- [ ] `Felix/boost_json_impl.cpp` exists, is in `Felix.vcxproj`, and is the only file that includes `boost/json/src.hpp`.
- [ ] BUILDING.md has been updated.
- [ ] The index's step 10 row shows status and commit(s). There's one commit for the step, with no AI attribution lines.

## Execution record

### Engineer record (2026-12-05)

Commits (felix-cat, `feature/memory-serves-client`): `da33c23` vendored copy, drift-check script, CI job, BUILDING.md, `.gitattributes`; `09c0c0d` `Felix/boost_json_impl.cpp`, `common/scoring_vectors_test.cpp` and the `Felix.vcxproj` entries; this record is a third, docs-only commit.

**What was built**

- `TestData/memory_serves/v1/`: 25 files from `contract/` (24 exchanges + `seed.json`), `scoring/vectors.json` (87 vectors), `PINNED_VERSION.txt` (`v3.0.0-api.1\n`), `README.md`. Copied with `git show v3.0.0-api.1:<path>` (blob bytes). `.gitattributes` has `TestData/memory_serves/** -text`; `git ls-files --eol` shows all 28 files `i/lf w/lf attr/-text`.
- `tools/check-memory-serves-fixtures.ps1 [-Repo] [-LocalRepo] [-Vendored]`. Server files are read from git objects (`ls-tree`, `show`) as raw bytes, so autocrlf and `.gitattributes` can't change what is compared. `-LocalRepo` reads that repo in place. `-Repo` makes a shallow bare clone of `https://github.com/<Repo>.git` at the tag into a temp folder (removed in `finally`), so it needs no `gh` or token for a public repo. SHA-256 comparison in both directions: missing, extra, changed. Non-`.json` files under `contract/` (`.gitkeep`) are ignored on both sides.
- `build.yml`: new job `memory-serves-fixtures` (`windows-latest`, `actions/checkout@v7`, `pwsh`, `-Repo ginstrom/memory-serves`) with `continue-on-error: true` and the comment "Remove this line once ginstrom/memory-serves is public and tagged." The `build` job is untouched.
- `Felix/boost_json_impl.cpp` (only includer of `boost/json/src.hpp`, inside a `#pragma warning` push/pop for 4244/4267/4702; the Testing build with warnings-as-errors was clean) is in `Felix.vcxproj` for all configurations. `common/scoring_vectors_test.cpp` (suite `test_scoring_vectors`) is in `Felix.vcxproj` and `.filters`.
- BUILDING.md: a paragraph in section 5 on the copy, the pin update and the drift check.

**Verification** (runlog store; "state" is the runlog state string)

| Check | Result | Run |
|---|---|---|
| Drift check, `-LocalRepo`, positive (before commit) | exit 0, `fixtures match v3.0.0-api.1` | direct run |
| Drift check, negative: flipped one byte of `01-info.json`, deleted `05-memory-get.json`, added `99-stray.json` | exit 1, listed `changed`, `missing from the copy`, `extra in the copy`; files then restored, exit 0 | direct run |
| Drift check at final code HEAD `09c0c0d`, clean | exit 0 | #13 |
| Unicode_Debug resource DLLs + Felix | exit 0 | #7 |
| `Testing|Win32` build | #8 failed: `common/scoring_vectors_test.cpp` had `#include "segment.h"`, which `common\` can't see (C4430 on `CmpMaker`); fixed to `"../Felix/segment.h"` | #8 red, #9 green (exit 0, no warnings from the new files) |
| `-Only test_scoring_vectors` | pass: 2 test cases, 2087 assertions (shape case 1135, agreement case 952) | #10 |
| Same, with `identical-ascii`'s `score` changed to 0.9 in the vendored file (reverted with `git checkout`) | exit 1, `vector identical-ascii: Felix's edist_score is 1, the vector says 0.90000000000000002` | #11 |
| Full `tools\run-test-suites.ps1` at clean `09c0c0d` | exit 0, 313 suites, 2461 ran, 0 failed/crashed/timed out | #12 |

**Deviations and notes**

1. **No red before green for the C++ test.** The vectors agree with Felix on the first run (all 87 pass), so the suite was never red for a code reason. Its ability to fail is shown by run #11 (bad vector). The only red before that was the compile error in #8.
2. **Assertion count differs from the task's "4 x vectors + shape checks".** There are 4 content checks per vector (`normalized_a`, `normalized_b`, `score`, `subscore`: 348 for 87 vectors), but Boost counts the `BOOST_REQUIRE` guards and per-field shape checks too, hence 952 and 1135.
3. **Two commits for code, plus this record**, not one: the vendoring/script/CI/doc commit, then the C++ commit. Squash if you want exactly one.
4. **The 24 exchanges and 87 vectors all agree with Felix**, so nothing goes back to server step 02. The negative-score rounding quirk (C3 refinement) is not exercised here beyond what the vectors hold.
5. **The `-Repo` (GitHub) path is unverified end to end**: the repo doesn't exist. I checked only its mechanics: `git clone --quiet --bare --depth 1 --branch v3.0.0-api.1 file:///<server repo>` works and `ls-tree`/`show` read it. The CI job is unverified: YAML reviewed by eye only (no PyYAML here, nothing pushed), and it runs with `continue-on-error`.
6. `pwsh` isn't installed here, so the script was run under Windows PowerShell 5.1 only. It avoids 5.1-only and 7-only constructs (found and fixed one: `[string]::Split([char]0, ...)` misbehaves in 5.1, so it uses `-split "`0"`).
7. For the worktree build I added a git-ignored `Dependencies.local.props` (BoostDir `C:\local\boost_1_91_0`, WtlDir pointing at the main checkout's `third_party\wtl\Include`); the worktree has no `third_party\wtl`. Nothing tracked.
8. A `Unicode_Debug` build refreshes `%LOCALAPPDATA%\Felix\html` (BUILDING.md says so); side effect on this machine only.

**For later steps.** Step 11's `FakeTransport` can load `TestData/memory_serves/v1/contract/*.json` in file-name order, with the matching rule from step 07's hand-off. Boost.JSON is available: include `boost/json.hpp` only, and `boost_json_impl.cpp` supplies the library. `Felix/Felix.vcxproj` compiles it in every configuration, so Release builds now also compile Boost.JSON (about a minute extra). Test code outside `Felix\` includes Felix headers with a relative path (`../Felix/segment.h`).

**Left open.** Index row for step 10 is not edited (brief says leave index.md and log.md to the orchestrator). Remove `continue-on-error` and run the `-Repo` path once the GitHub repo is public and tagged.

### Review round 1: clean; drift-check fixes

Reviewer verdict clean; two non-blocking findings fixed in one commit (`tools/check-memory-serves-fixtures.ps1` only).

1. **Stray non-JSON files under `contract/` were ignored.** Red: with `contract/foo.txt` added, `-LocalRepo ..\memory-serves` exited 0 (`fixtures match`). Fix: only `contract/.gitkeep` is skipped (both sides); every other file under `contract/` is compared. `fixtures/scoring/` is compared as `vectors.json` only (its `README.md` isn't vendored), as the script header now says. Green: same stray file, exit 1, `extra in the copy (not in v3.0.0-api.1): contract/foo.txt`; file removed afterwards.
2. **Ambiguous tag name.** The script now reads `refs/tags/<tag>` for `ls-tree` and `show`, and the `-Repo` path does `git init --bare` plus `git fetch --depth 1 <url> refs/tags/<tag>:refs/tags/<tag>` instead of `clone --branch <tag>`. Check: a temporary bare clone of the server repo got a branch named `v3.0.0-api.1` on the root commit, and `GIT_CONFIG_COUNT/KEY/VALUE` set `url.file:///<clone>.insteadOf=https://github.com/ginstrom/memory-serves.git`, so `-Repo ginstrom/memory-serves` read the local clone. Red (old script): `-Repo` exit 1, `no fixtures found at tag v3.0.0-api.1` (the clone took the branch). The old `-LocalRepo` path was not red there: git prefers the tag, with an "ambiguous" warning, so that half is a defensive change. Green (new script): `-Repo` exit 0, `fixtures match v3.0.0-api.1`, and `-LocalRepo` on the same clone exit 0. This exercises the `-Repo` mechanics against a local stand-in, not GitHub; the real GitHub path remains unverified.
