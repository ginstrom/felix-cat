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

- [ ] `matching.py` implements C3 exactly as named, with `subscore` per §4.3.
- [ ] `fixtures/scoring/vectors.json` (≥ 60 cases) and its README are committed. At least five values are hand-checked and listed below.
- [ ] Every check in §5 passes. Output tails are pasted below.
- [ ] One commit in the server repo, message prefixed `[MS-02]`, **with no AI attribution lines**. No push or tag.
- [ ] index.md: step 02's status set to `done` with the commit hash.
- [ ] Handoff to step 10: the vectors file's path and commit hash, and the C++ facts still to confirm (the `boost::to_lower` locale and `edist`'s early cut-off), are noted in the execution record.

## Execution record
