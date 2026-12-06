# Step 02: Matching (normalize, score, subscore) and scoring vectors

Index: [index.md](index.md) · Design: [../../designs/memory-serves-rescue.md](../../designs/memory-serves-rescue.md) §5.5 · Repo: **server** (`..\memory-serves`)

## 1. Objective

Write `src/memoryserves/matching.py` so the server picks fuzzy and glossary candidates by exactly the rules Felix uses to score them. Commit `fixtures/scoring/vectors.json`: golden cases that this step's pytest suite checks now, and that felix-cat checks against the C++ code in step 10.

This replaces the `edist` and `normalizer` modules that 2.1.3 imports but that are missing from the archive.

## 2. Requirements and context

- **R7.** Fuzzy and glossary candidate selection uses the same normalization and score formula as Felix, so the server never drops a record that Felix would score at or above `min_score`.
- **A10.** The golden scoring vectors pass in both the server's pytest suite and Felix's C++ suite. The C++ half is step 10.
- **Why it matters.** Felix rescores the server's candidates locally (`Felix/memory_remote.cpp: get_best_match_score` uses `Distance::edist_score`). So the server's filter must be a superset of what Felix would accept. Being stricter loses matches; being looser only costs bandwidth.
- **What 2.x did.** `api.search` used `edist.get_score(query_cmp, r.source_cmp) >= minscore`. `api.gloss` used substring containment at `minscore == 1.0`, and `edist.get_subscore(r.source_cmp, query_cmp)` otherwise (see `legacy/MemoryServes/test/test_edist.py`, for example `test_mixed_70`).

### Contract C3 (copied from the index, unchanged)

`memoryserves.matching`:

- `normalize(text: str, *, case: bool, width: bool, hira: bool) -> str`: strips tags first (as Felix's `strip_tags`), then the same transforms in the same order as `CmpMaker::normalize` (`Felix/segment.h`). Note that `hira` folds **hiragana to katakana** (`str::normalize_hiragana_to_katakana`), and `width` follows `str::normalize_width` exactly, quirks included. The code is the spec, not the design's prose.
- `score(a: str, b: str, min_score: float = 0.0) -> float`: exactly `Distance::edist_score` (`common/distance.cpp:254`) on already-normalized strings, with lengths in UTF-16 code units.
- `subscore(entry: str, query: str, min_score: float) -> float`: exactly `Distance::subdist_score(entry, query)` (`common/distance.cpp:316`), the approximate-substring (Sellers) score Felix uses for glossary lookups. It's 1.0 when `entry` is a substring of `query`.

Superset invariant: `score(a, b, m) >= m` whenever Felix's `edist_score >= m` for the same normalized inputs.

Refinement (accepted): below min_score, score() returns Felix's value or 0.0 (maintainer decision 2026-12-02); vectors.json keeps Felix's true values.

`fixtures/scoring/vectors.json`: a JSON array of `{"name": str, "a": str, "b": str, "flags": {"case": bool, "width": bool, "hira": bool}, "normalized_a": str, "normalized_b": str, "min_score": float, "score": float, "subscore": float}`. Scores are rounded to 6 decimals, and comparisons use an absolute tolerance of 1e-6.

### The Felix rules to reproduce (inspected in felix-cat at `5a46db2`)

**`CmpMaker::make_cmp(rich)`** (`Felix/segment.h`) runs `strip_tags(rich)` and then `normalize()`. `normalize()` applies these in order, each only when its flag is set:

1. **width** → `str::normalize_width` (`common/stringex.h:558`). It folds:
   - full-width `A`–`Y` (U+FF21–U+FF39) and `a`–`y` (U+FF41–U+FF59) to ASCII. **The range ends are exclusive of Ｚ/ｚ (U+FF3A/U+FF5A)**, so those stay unfolded. Copy this quirk; don't fix it.
   - full-width digits U+FF10–U+FF19 to ASCII.
   - the punctuation listed in the function's `switch`: U+FF0C `,`, U+FF0E `.`, U+FF1A `:`, U+FF1B `;`, U+FF1F `?`, U+FF01 `!`, and any further cases in that switch. Read the whole switch and copy every case.

   It does **not** fold half-width katakana.
2. **case** → `boost::to_lower` with Felix's global locale. Determine what that is: grep for `setlocale`/`std::locale::global` found nothing in `Felix/` or `common/`, so it's probably the classic "C" locale, which lower-cases ASCII only. Confirm it with a vector that includes `Ä`, Greek and full-width letters, checked in step 10. Until then, `normalize` lower-cases **ASCII A–Z only**.
3. **hira** → `str::normalize_hiragana_to_katakana` (`common/stringex.h:484`). It adds `HIRAGANA_OFFSET` to every char where `is_hiragana(c)` (`HIRAGANA_START`..`HIRAGANA_END`). **Felix folds hiragana to katakana** (as C3 and design §5.5 say). Copy the exact range constants from `stringex.h`.

**`strip_tags(raw)`** (`common/tag_stripper.h:542`):

1. `strip_tags_only`: replace `<BR>` and `<br />` with `\n`, then remove regex `<[!\w/][\s\S]*?>`.
2. Then `convert_entities`: `&#NNN;` / `&#xHH;` numeric entities, plus the named entities in its `symbol_map`. Copy that map's table. An unknown `&name` stays as `&name`.

**`Distance::edist_score(a, b)`** (`common/distance.cpp:254`), with `minscore` set by `set_minscore` (and `Distance(min_score)`):

```
a_len, b_len = sorted lengths (b_len = max)
if b_len == 0: return 0.0
maxdiff = b_len - int(float32(b_len) * minscore)        # (size_t)((float)b_len * minscore): float32 multiply, truncate
if b_len - a_len > maxdiff: return 0.0
maxalike = multiset intersection size of chars(a), chars(b)
if b_len - maxalike > maxdiff: return 0.0
return compute_score(b_len, edist(a, b))                 # (max(b_len, cost) - cost) / b_len
```

`edist` (`common/distance.cpp`, around line 52) also cuts off early using `minscore`. Check that a cut-off only ever produces scores below `minscore`. Your `score` may return any value below `min_score` in that case, but must not return a value ≥ `min_score` that Felix wouldn't. The float32 truncation matters at boundaries: mimic it with `struct.unpack('f', struct.pack('f', x))`, or `numpy.float32` if numpy is already a dependency (it is not, so use `struct`).

**Felix's glossary scoring** is `Distance::subdist_score(needle, haystack)` (`common/distance.cpp:316`), used by `memory_local.cpp:492`, `memory_fake.cpp:451` and `match_maker.cpp:840`. It equals `compute_score(len(needle), subdist(needle, haystack))`, where `subdist` is the approximate-substring Levenshtein distance (Sellers): row 0 is all zeros, and the result is the min over the last row. C3's `subscore` is defined as exactly this. See §4.3.

## 3. Dependencies and prerequisites

- **Step 01** (C1) gives you the `memory-serves` repo with `src/memoryserves/`, `fixtures/scoring/`, `tests/`, `pyproject.toml`, and `requirements.txt` including `rapidfuzz` and `requirements-dev.txt` including `pytest`, `hypothesis` and `ruff`.
- **Python 3.12 installed.** Step 01 needed the maintainer's OK to install it. If it's still missing, stop and ask.
- **Read-only access to felix-cat** (the sibling checkout) for the C++ sources cited above.
- Nothing else. This step consumes no other step's output.

## 4. Scope and implementation guidance

### 4.1 Files (proposed, per C1)

- `src/memoryserves/matching.py`
- `tests/test_matching.py`
- `tests/felix_reference.py`: a deliberately slow, line-for-line Python transcription of `Distance::edist_score`, `edist`, `subdist`, `subdist_score`, `normalize_width`, `normalize_hiragana_to_katakana` and `strip_tags`. It's the oracle for property tests and for generating vector expectations. It is test code, not shipped.
- `fixtures/scoring/vectors.json`
- `fixtures/scoring/README.md`: how the vectors were produced, and that felix-cat vendors them (C6: `TestData/memory_serves/v1/scoring/vectors.json`, pinned by `PINNED_VERSION.txt`).

### 4.2 `normalize`, `score`

- Implement per §2. `normalize` must work on Python `str`, while Felix works on UTF-16 `wchar_t`. For BMP text they agree. For supplementary-plane characters, each one is two UTF-16 units in Felix. Write helpers `_utf16_len(s)` and, where character identity matters (`maxalike`, `edist`), operate on the UTF-16 code-unit sequence (`s.encode('utf-16-le')` split into 2-byte units) so lengths and distances match Felix exactly.
- **Speed.** Use `rapidfuzz.distance.Levenshtein.distance(a_units, b_units, score_cutoff=maxdiff)` on tuples of code units (or on `str` when the text has no surrogates). Return 0.0 when it exceeds the cutoff. Keep the length and `maxalike` prefilters: they are part of Felix's semantics, not only an optimisation.
- **Signature defaults.** `score(a, b, min_score=0.0)`: with `min_score=0.0`, `maxdiff = b_len`, so the prefilters never trigger.

### 4.3 `subscore`

Implement `subscore` so that its value **equals `subdist_score(entry, query)`**: `compute_score(len16(entry), sellers_distance(entry, query))`, and 1.0 when `entry` is a substring (which `subdist` gives anyway). The invariant that matters is the superset one: the server must not drop a glossary entry that Felix's `subdist_score(entry_cmp, query_cmp) >= min_score` would keep. Check any `min_score` cut-off inside `subdist` the same way as for `edist` (§2).

### 4.4 Vectors

Aim for 60 or more cases with readable `name`s. Cover at least:

- empty strings (either or both)
- identical strings
- one-char edits at the start, middle and end
- the length-difference prefilter just inside and just outside `maxdiff` at `min_score` 0.5, 0.7, 0.8 and 1.0 (including float32-truncation boundaries, such as `b_len` 10 at 0.7)
- the `maxalike` prefilter rejecting
- Japanese with hiragana/katakana variants under `hira` on and off
- full-width `ＡＢＣ１２３` under `width`, including the Ｚ/ｚ quirk
- mixed case, plus a non-ASCII upper-case letter (expected unchanged under `case`; step 10 confirms)
- tags (`<b>x</b>`, `<BR>`, `<br />`, `<font color="red">`) and entities (`&amp;`, `&#x3042;`, `&#12354;`, unknown `&foo`)
- a supplementary-plane character such as `𠮷`
- glossary-style cases where `a` is a term and `b` a sentence containing it exactly, or nearly (2.x's `test_mixed_70`: `cmyk分解` in `this has cmyk分解 inside`)

Generate `score`, `subscore`, `normalized_a` and `normalized_b` with `tests/felix_reference.py`, then round to 6 decimals. **Hand-check at least five** against the C++ formulas, and note which ones in the execution record. Step 10 runs them through the real C++.

### 4.5 Exclusions

- Don't wire `matching` into a store or the API (steps 03 and 07).
- Don't port the old `edist`/`normalizer` call sites.
- Don't change felix-cat.

## 5. Verification

Run from the server repo root:

- `python -m pytest tests/test_matching.py -q`
  - Every vector passes for `normalize` (exact string), `score` and `subscore` (abs tol 1e-6).
  - A hypothesis property test (≥ 2,000 examples, strings drawn from ASCII, full-width, hiragana, katakana, kanji and one surrogate pair; `min_score` from {0.5, 0.6, 0.7, 0.75, 0.8, 0.9, 1.0}) checks: if `felix_reference.edist_score(a, b, m) >= m` then `matching.score(a, b, m) >= m`; and the same for `subscore` against `felix_reference.subdist_score`.
  - A test that `vectors.json` validates against the C3 shape (keys, types, scores in [0, 1]).
  - The 2.x expectations in `legacy/MemoryServes/test/test_edist.py` (`test_simple`, `test_mixed`, `test_mixed_70`), ported as cases.
- `ruff check src/memoryserves/matching.py tests/test_matching.py tests/felix_reference.py`: clean.
- Speed smoke test, informational only: scoring one query against 100,000 synthetic 40-character entries at `min_score=0.7` takes ≤ 1 s on this machine. Record the time in [log.md](log.md). This isn't a gate; the 300 ms p95 target is measured in step 07.

Tests are hermetic: no network and no files outside the repo.

## 6. Completion criteria

- [x] `matching.py` implements C3 exactly as named, with `subscore` per §4.3. (`score` below `min_score`: deviation 5.)
- [x] `fixtures/scoring/vectors.json` (≥ 60 cases) and its README are committed. At least five values are hand-checked and listed below.
- [x] Every check in §5 passes. Output tails are pasted below.
- [x] One commit in the server repo, message prefixed `[MS-02]`, **with no AI attribution lines**. No push or tag.
- [x] index.md: step 02's status set to `done` with the commit hash.
- [x] Handoff to step 10: the vectors file's path and commit hash, and the C++ facts still to confirm (the `boost::to_lower` locale and `edist`'s early cut-off), are noted in the execution record.

## Execution record

Engineer run, 2026-12-02. Server repo `C:\Users\softw\Downloads\ginstrom-felix-0eb229b09823\memory-serves` (local, not pushed). Runlog IDs #3-#6 are in the felix-cat store (harness build trials); #24 and later are in the server repo's store.

**Commit (memory-serves, branch `main`):** `bad2c85` `[MS-02] Matching: normalize, score and subscore equal to Felix's, with scoring vectors`.

Files: `src/memoryserves/matching.py`, `src/memoryserves/_felix_tables.py` (generated), `tests/test_matching.py`, `tests/felix_reference.py`, `fixtures/scoring/vectors.json` (87 cases), `fixtures/scoring/README.md`, `tools/felix_reference/{harness.cpp,StdAfx.h,build.bat,felixref.py,vector_cases.py}`, `tests/legacy/conftest.py`, `tests/legacy/server/test_edist.py`.

**How the expected values were produced: Felix-executed, not hand-derived.** `tools/felix_reference/build.bat <felix-cat>` compiles Felix's unmodified `Felix/segment.h` (`CmpMaker`), `common/tag_stripper.h`, `common/stringex.h` and `common/distance.cpp` with MSVC 14.52 (VS 18, x86, `/O2 /MD /DNDEBUG /DUNICODE`, the release flags) and Boost 1.91 into `felixref.exe`, a JSON-driven harness (inputs as UTF-16 code units). Nothing in felix-cat was modified; `segment.h` is copied into the ignored build folder and a 20-line `StdAfx.h` shim stands in for Felix's precompiled header. Sources: felix-cat `feature/memory-serves-client` at `e44d082`.

- `felixref.py tables` probed every BMP code unit through Felix (case, width, hira, tag start, `CharNextW` skipping, voicing pairs, every `symbol_map` name) and wrote `_felix_tables.py`.
- `felixref.py vectors` ran `vector_cases.py` through Felix and wrote `vectors.json`. Every `normalized_*`, `score` and `subscore` in it is Felix's output, rounded to 6 decimals.
- `felixref.py crosscheck` compares Felix with `tests/felix_reference.py` and `memoryserves.matching` on random input (tags, entities, half-width kana, astral and lone surrogates, NULs): seed 2026 × 20,000 (runlog #50) and seed 7 × 100,000 (#42): **0 mismatches**, 0 cases where Felix threw. The reference matched Felix exactly everywhere, below `min_score` too.

**Hand-checked against the C++ formulas** (all agree with Felix's output):

1. `edit-substitute-middle`: lengths 10/10, m 0.7, maxdiff 10 − 7 = 3, maxalike 9, distance 1, score 0.9.
2. `length-filter-0.7-outside`: b_len 10, a_len 6, lendiff 4 > maxdiff 3, score 0.0; `aaaaaa` is a substring, subscore 1.0.
3. `length-filter-0.57-double-truncation`: 100.0 × 0.57 = 56.99999999999999, truncated to 56, maxdiff 44 = lendiff, so the filter passes; distance 44, score 0.56 (below 0.57).
4. `gloss-near`: subscore of `cmyk分界` (6 units) in the query is (6 − 1)/6 = 0.833333; score: b_len 22, maxdiff 22 − 15 = 7 < lendiff 16, 0.0.
5. `astral-vs-bmp`: `𠮷野家` is 4 code units; m 0.5, maxdiff 2, maxalike 2; after trimming `野家`, `len_1_edist('吉', 2 units)` = 2, score (4 − 2)/4 = 0.5; subscore 0.5.
6. `edit-transpose`: distance 2, score 0.5; subdist(`abcd`, `abdc`) = 1 (`abd`), subscore 0.75.

**Verification (server repo)**

- Red: `tests/test_matching.py` against the step 01 stub failed with `AttributeError: module 'memoryserves.matching' has no attribute 'normalize'` (#27). The oracle passed every vector before `matching.py` existed (#28: 87 passed).
- Red/green per behavior: over-budget score is 0.0 (#30 red: got 0.5; green #31); `CharNextW` skipping in entities (#33 red: 3 failed, `'&\u0301amp;x' != '&x'`; green #34); split surrogate pair joined (#37 red; green #40); legacy `test_edist.py` without the `edist` placeholder (#43 red: `ModuleNotFoundError: No module named 'edist'`; green #48).
- `python -m pytest tests/test_matching.py -q`: 192 passed (#40). Hypothesis statistics (#47): score and subscore superset properties 2,000 passing examples each, normalize-vs-reference 1,000, reference-edist-is-Levenshtein 500.
- Full suite `python -m pytest -q`: **196 passed, 847 skipped** (#48; was 1 passed, 850 skipped).
- `ruff check` (whole repo, covers the three files §5 names): All checks passed (#49).
- Speed smoke (informational): one query against 100,000 synthetic 40-character entries at 0.7: 0.15-0.55 s (#46, #47, and three ad-hoc runs at 0.149/0.170/0.160 s). Recorded in log.md.

**Legacy tests.** `tests/legacy/server/test_edist.py` (`test_simple`, `test_mixed`, `test_mixed_70`) now imports `memoryserves.matching`, has no `legacy_port` marker and passes (3 tests, #48). It uses a three-line `MemoryRecord` stand-in for `source_cmp` because the 2.x model is ported in step 03. Placeholders `edist` and `normalizer` were removed from `tests/legacy/conftest.py`; `normalizer` was only imported by 2.x modules, which are themselves placeholders. `test_settings.py` and `test_search.py` stay marked: they test the 2.x `settings`/`search` modules, not `matching`.

**Deviations (the C++ disagreed with the plan's prose; the code won)**

1. `normalize_width` **does** fold half-width katakana, including 25 base + voicing-mark pairs into one unit (`ｶﾞ` → `ガ`; `ｳﾞ` is not combined). §2 said it does not.
2. `boost::to_lower` under Felix's C locale is not ASCII-only: MSVC's C-locale `towlower` lowercases 943 BMP units (Latin Extended, Greek, Cyrillic, full-width `Ａ`–`Ｚ` including `Ｚ`, …) but **not Latin-1** (`Ä` stays `Ä`). So with width+case, `Ｚ` ends up `ｚ`.
3. `maxdiff` uses a double multiply: `(float)b_len * minscore` promotes to double because `minscore` is `double`. No float32 rounding. With the plan's min_scores no length below 60 is affected; `0.57 × 100` shows the truncation.
4. Further quirks reproduced: `convert_entities` stops at the first NUL; `wc_reader::advance()` is `CharNextW`, which also steps over 1,791 "combining" units (Mn/Me marks and all high surrogates) after `&` and after an entity's `;`, so they are dropped; entities are converted after tag stripping (`&lt;b&gt;` survives as `<b>`); `&cent;` is U+00A2 (a later assignment overrides 0xF8F8); `[!\w/]` uses MSVC's wide classes (48,033 units, differing from Python's `\w` on 1,706); hiragana folding covers U+3041-U+309F, so `゛゜ゝゞゟ` become `・ーヽヾヿ`; `&#x0x41;` is `A` (strtoul accepts `0x`).
5. **`score` below `min_score`.** Felix's banded `edist` gives up early on some rows, so below `min_score` it answers 0.0 or the true score. Following it exactly needed a pure-Python banded fallback that cost 24 s per 100k entries (94% of time; profiled). `matching.score` instead answers 0.0 whenever the distance is over budget (rapidfuzz's cutoff; Felix's `maxalike` filter is implied by that cutoff, so it needs no code). It is exact wherever Felix's score ≥ `min_score`, which is the superset invariant, and §2 allows any value below `min_score`. Consequence for §5's "every vector passes for score": 2 of 87 vectors differ, both below their `min_score` (`early-exit-not-taken-below-min` Felix 0.5 vs 0.0 at 0.6; `below-min-single-unit-after-trim` 0.333333 vs 0.0 at 0.8). The test asserts this contract precisely, and `felix_reference` is checked exactly on all 87. `subscore` is exact (Myers bit-parallel Sellers distance; `subdist` has no early exit).
6. `&#N;` with N > 0xFFFFFFFF makes Felix's `string2ulong` throw (`ERANGE`), so Felix can't build a cmp for such text at all. The server keeps the entity text as written rather than failing a record write.
7. Files beyond §4.1: `src/memoryserves/_felix_tables.py` (generated data) and `tools/felix_reference/` (the harness and generator, kept so the tables and vectors can be regenerated). Not in CI: it needs MSVC, Boost and a felix-cat checkout.

**Handoff to step 10**

- Vectors: `fixtures/scoring/vectors.json` at memory-serves `bad2c85` (87 cases; no lone surrogates, no NUL, no `&#;`, so `ATLASSERT` in the Testing build isn't hit).
- Already confirmed by compiled Felix code: the `to_lower` locale behaviour and `edist`'s early cut-off (it only ever turns a below-`min_score` score into 0.0). What step 10 still adds: the same values from Felix's own Testing build (Debug CRT, `UNIT_TEST`) rather than this release-flag harness, and confirmation that nothing in Felix.exe sets a global locale at run time (a grep finds no `setlocale`/`locale::global` outside `common/pugxml/docs`). `CharNextW`'s table comes from Windows, measured on 10.0.22621; vectors `entity-drops-combining-mark-*` would show a difference on another Windows version.

**Notes for later steps**

- `subscore` speed: 100,000 two-word terms against a 108-character query took 7.8 s (Python Myers per non-substring term). Step 07's gloss endpoint will want a prefilter (e.g. a multiset bound, allowed below `min_score`) or caching.
- `normalize` returns lone surrogates when Felix would (for example `&amp;` followed by an astral character drops its high surrogate). Step 03's SQLite store must accept such strings (bind as `str` with `surrogatepass` or store UTF-16), or normalize them for storage only.

**Review round 1 (2026-12-02): clean.** Reviewer opus, runlog #51-#53 at `bad2c85` (rebuilt the harness and reproduced `vectors.json` and `_felix_tables.py` byte for byte; crosscheck seed 31337, 0 mismatches). The maintainer accepted deviation 5 (below `min_score`, `score()` returns Felix's value or 0.0); recorded as a C3 refinement in index.md and above, and in Decisions in force.

Two non-blocking findings, fixed in memory-serves `0b597a2` `[MS-02] Review fixes: BOOST_LIBDIR in build.bat and its README, subscore 1.0 in the 2.x gloss tests`:

1. `tools/felix_reference/build.bat` hard-coded `lib32-msvc-14.5`. It now takes `BOOST_LIBDIR` (default `%BOOST_DIR%\lib32-msvc-14.5`), and `fixtures/scoring/README.md` documents `BOOST_DIR`, `BOOST_LIBDIR` and `VSINSTALL`. Check (no unit test for a batch file): with `BOOST_LIBDIR=C:\nonexistent` the build fails at link, `LNK1104 libboost_container` (#54); with the default it builds (#55), and `felixref.py vectors` then reproduces `vectors.json` unchanged.
2. `test_2x_gloss_simple` / `test_2x_gloss_mixed` now also assert `subscore(..., 1.0) == 1.0` for the substring hit. This is added coverage of correct behaviour, so there was no red run; it passed on first run.

Verification on committed HEAD `0b597a2`: `python -m pytest -q` 196 passed, 847 skipped (#56); `ruff check` all checks passed (#57).
