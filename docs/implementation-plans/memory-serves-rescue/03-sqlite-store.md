# Step 03: SQLite store and Python 3 core

- **Plan:** [index.md](index.md)
- **Design:** [../../designs/memory-serves-rescue.md](../../designs/memory-serves-rescue.md), §5.2.1–5.2.2 and §6.4
- **Repository:** the server repo, `..\memory-serves` (a sibling of the felix-cat checkout)
- **Commit prefix:** `[MS-03]`

## Objective

Replace 2.1.3's in-RAM globals (`model.Data`) and its 10-minute pickle snapshots (`dataloader.py`) with:

- `memoryserves.model` dataclasses;
- a `memoryserves.store.Store` backed by SQLite that commits every write before returning;
- a per-memory match cache.

Port the non-web core logic (record keys, search filters and replace helpers) to Python 3 on top of the store, so steps 04–08 build on it.

When this step is done:

- an acknowledged write survives the process being killed (acceptance A6);
- the record-key rules match 2.1.3;
- the match cache feeds `matching.normalize` output to later search code.

## Requirements and context

**Requirements covered:**

- **R5:** data is stored in SQLite, and each write is committed before the response is sent. A crash or power cut loses no acknowledged write.
- **R1, partly:** the core modules run on CPython 3.12+, with no Python 2 code.

**Acceptance criterion owned here:**

- **A6:** kill the server process right after an add. On restart, the record is there. Here this is proven at the store level with a subprocess test. Step 13 repeats it on the VM.

**Design decisions to preserve (§5.2.2):**

- The stdlib `sqlite3` only; SQLAlchemy is dropped. The file is `<data_folder>\memoryserves.db`, with `PRAGMA journal_mode=WAL` and `PRAGMA synchronous=FULL`.
- Schema, exactly:

```sql
CREATE TABLE schema_version (version INTEGER NOT NULL);           -- 1
CREATE TABLE memories (
  id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL, memtype TEXT NOT NULL CHECK (memtype IN ('m','g')),
  creator TEXT, created_on TEXT, client TEXT, source_language TEXT, target_language TEXT,
  notes TEXT, modified_by TEXT, modified_on TEXT);
CREATE TABLE records (
  id INTEGER PRIMARY KEY AUTOINCREMENT, memory_id INTEGER NOT NULL REFERENCES memories(id) ON DELETE CASCADE,
  source TEXT NOT NULL, trans TEXT NOT NULL, context TEXT NOT NULL DEFAULT '',
  created_by TEXT, modified_by TEXT, date_created TEXT, last_modified TEXT,
  reliability INTEGER NOT NULL DEFAULT 0, validated INTEGER NOT NULL DEFAULT 0,
  ref_count INTEGER NOT NULL DEFAULT 0);
CREATE INDEX records_memory ON records(memory_id);
CREATE INDEX records_key ON records(memory_id, source);
CREATE TABLE users (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT UNIQUE NOT NULL, role TEXT NOT NULL,
  password_hash TEXT NOT NULL, ip TEXT NOT NULL DEFAULT '');
CREATE TABLE settings (key TEXT PRIMARY KEY, value TEXT NOT NULL);  -- prefs + privileges as JSON
CREATE TABLE log (id INTEGER PRIMARY KEY, severity TEXT, at TEXT, message TEXT, user TEXT);
```

- **Record-key uniqueness** is enforced in `store.py` under the write lock, not with a SQL constraint, because the mode can change at runtime.
  - The key is `(source, trans)`. It's `source` alone when the `one_trans_per_source` setting is true.
  - Switching that setting to true keeps the **most recently modified** record per source and deletes the others. This matches 2.1.3's `repository.reflect_one_trans`; read that function in `legacy/MemoryServes/repository.py` for the exact tie-break, and keep it.
- **Record ids are never reused** after a delete (`AUTOINCREMENT`). Imported ids are inserted explicitly and advance the sequence. Felix 3.0.3 relies on deleted ids not being freed.
- **Concurrency:** CherryPy's thread pool, one SQLite connection per thread (thread-local), and one process-wide `threading.Lock` around writes. Reads don't take the lock.
- **Match cache:**
  - Per memory, an in-memory sequence of `(id, source_cmp, trans_cmp)`, built lazily on first use.
  - It's updated on every record write: add, update, delete, memory delete, and the one-trans collapse.
  - It's rebuilt when a normalization setting changes. This replaces 2.1.3's `synch_prefs`/`ensure_synched`.
  - Cmp strings come from `matching.normalize` (step 02) with the current `normalize_case/width/hira` settings.
- **Times** are stored as ISO 8601 UTC text (`2026-11-30T08:00:00Z`), and the dataclasses expose timezone-aware UTC `datetime` (or `None`).
- **Performance (§6.4):** a write adds roughly 1–5 ms. The quality target for a remote search is a server-side p95 under 300 ms over a 100,000-record memory. This step measures the cache-scan part of that (see Verification). The endpoint comes in step 07.

**Contracts this step produces** (copied unchanged from index C2):

> **C2. Data model and Store** (produced by 03; consumed by 04–08)
> `memoryserves.model` (dataclasses; times are timezone-aware UTC `datetime` or `None`):
> - `Memory(id: int, name: str, memtype: Literal["m","g"], creator: str, created_on, client: str, source_language: str, target_language: str, notes: str, modified_by: str, modified_on)`
> - `Record(id: int, memory_id: int, source: str, trans: str, context: str, created_by: str, modified_by: str, date_created, last_modified, reliability: int, validated: bool, ref_count: int)`
> - `User(id: int, name: str, role: Literal["admin","user","guest","anon"], password_hash: str, ip: str)`
> - `LogEntry(id: int, severity: str, at, message: str, user: str)`
>
> `memoryserves.store.Store`:
> - `Store.open(path: Path) -> Store` creates the C2 schema (design §5.2.2) if absent, WAL, `synchronous=FULL`, `schema_version` = 1. Also `close()`. Schema notes (maintainer, 2026-12-02): `CREATE INDEX records_key ON records(memory_id, source)` is part of schema v1 and record-key lookups go through it; `memories.id` and `users.id` are `INTEGER PRIMARY KEY AUTOINCREMENT` (users: maintainer decision 2026-12-02, step 04).
> - Memories: `list_memories() -> list[Memory]`, `get_memory(id) -> Memory | None`, `create_memory(fields: dict) -> Memory`, `update_memory(id, fields: dict) -> Memory` (raises `NotFound`), `delete_memory(id) -> bool`, `memory_size(id) -> int`.
> - Records:
>   - `get_record(memory_id, record_id) -> Record | None`
>   - `list_records(memory_id, offset: int, limit: int) -> list[Record]` (ordered by id)
>   - `upsert_record(memory_id, fields: dict) -> tuple[Record, bool]`: `bool` is True if created. Matches on the record key: `(source, trans)`, or `source` alone when setting `one_trans_per_source` is true. Raises `NotFound` for an unknown memory.
>   - `update_record(memory_id, record_id, fields: dict) -> Record`: raises `NotFound`, or `KeyConflict` when the new key belongs to another record.
>   - `delete_record(memory_id, record_id) -> bool`
>   - `find_records(memory_id, predicate, limit) -> list[Record]` for the web UI's search/replace.
> - Match cache: `match_entries(memory_id) -> Sequence[tuple[int, str, str]]`, which is `(record_id, source_cmp, trans_cmp)` with cmp from `matching.normalize` under the current settings. It's kept current on writes and rebuilt by `rebuild_match_cache()` when normalization settings change.
> - Users: `list_users()`, `get_user(id)`, `get_user_by_name(name)`, `create_user(name, role, password_hash, ip="")`, `update_user(id, fields)`, `delete_user(id)`.
> - Settings: `get_setting(key, default=None)`, `set_setting(key, value)` (JSON-serialisable values). Setting `normalize_*` calls `rebuild_match_cache()`. Setting `one_trans_per_source` to true collapses each memory to the most recently modified record per source, then rebuilds the cache, in the same transaction. Keys: `normalize_case`, `normalize_width`, `normalize_hira` (bool, default true), `one_trans_per_source` (bool, default false), `privileges` (C4 shape), `legacy_import_report` (C8 shape or absent), `data_folder` (str).
> - Log: `add_log(severity, message, user="")`, `list_log(limit=200) -> list[LogEntry]`.
> - `bulk_load(memories, records, users, settings: dict, log)` works only on an empty store. It keeps the given ids and advances the records, memories and users AUTOINCREMENT sequences past them, all in one transaction.
> - Exceptions: `memoryserves.store.NotFound`, `memoryserves.store.KeyConflict`.
> - Invariants: every mutating method commits before returning. Writes are serialised by one process-wide lock. Record, memory and user ids are never reused.

**Note:** `memory_size` and the Memory `size` field used by later steps both mean the record count.

## Dependencies and prerequisites

**Step 01 (must be done)** provides the C1 layout. Copied unchanged from index C1:

> **C1. Server repo layout and tooling** (produced by 01; used by all server steps)
> Package `memoryserves` under `src/`, Python ≥ 3.12, `pyproject.toml` (setuptools), `requirements.txt` (runtime, hash-pinned: `CherryPy`, `Mako`, `rapidfuzz`, `nh3`, `pywin32`) and `requirements-dev.txt` (`pytest`, `hypothesis`, `ruff`, `pyinstaller`). Paths:
> `src/memoryserves/{__init__.py (__version__ = "3.0.0"), app.py, api_v1.py, web/, templates/, static/, store.py, model.py, matching.py, auth.py, legacy_import.py, export.py, tmx/, tray.py, cli.py, settings.py}`, `tests/conftest.py` gets its shared fixtures from the step that makes them possible:
> - `store` (an empty Store in `tmp_path`): added by 03.
> - `app_client` (a CherryPy app mounted in-process against that store, through `cherrypy.test.helper` or `webtest`, with a `.login(username, password)` helper): added by 05.
>
> Step 01 creates `conftest.py` without either fixture. Other paths: `fixtures/contract/` (07, 08), `fixtures/scoring/` (02), `fixtures/legacy/` (06), `docs/api/v1.md`, `docs/manual/`, `packaging/`, `.github/workflows/ci.yml` (01), `.github/workflows/release.yml` (09), `PROVENANCE.md`, `LICENSE` (MIT, from `MITLicense.txt`).
>
> CLI entry point: `memoryserves.cli.main(argv: list[str] | None = None) -> int` with subcommands `serve`, `import-legacy`, `reset-admin`, `export`. Tests call `main([...])` directly. 05 creates it with `serve` and `reset-admin`, 06 adds `import-legacy`, and 08 adds `export`.
> The original 2.1.3 sources are kept, untouched, under `legacy/MemoryServes/` and `legacy/memoryservesexporter/` until step 09 deletes the folder. Ported code moves into `src/`.

Step 01 also leaves the 2.x tests ported to pytest under `tests/legacy/`, marked `legacy_port` (skipped until ported). This step removes the marker from the modules it makes pass.

**This step adds the `store` fixture** to `tests/conftest.py`: `Store.open(tmp_path / "memoryserves.db")`, closed at teardown. The `app_client` fixture belongs to step 05.

**Step 02 (must be done)** provides `memoryserves.matching`. Copied unchanged from index C3:

> **C3. Matching** (produced by 02; consumed by 03, 07, 10)
> `memoryserves.matching`:
> - `normalize(text: str, *, case: bool, width: bool, hira: bool) -> str`: strips tags first (as Felix's `strip_tags`), then the same transforms in the same order as `CmpMaker::normalize` (`Felix/segment.h`). Note that `hira` folds **hiragana to katakana** (`str::normalize_hiragana_to_katakana`), and `width` follows `str::normalize_width` exactly, quirks included. The code is the spec, not the design's prose.
> - `score(a: str, b: str, min_score: float = 0.0) -> float`: exactly `Distance::edist_score` (`common/distance.cpp:254`) on already-normalized strings, with lengths in UTF-16 code units.
> - `subscore(entry: str, query: str, min_score: float) -> float`: exactly `Distance::subdist_score(entry, query)` (`common/distance.cpp:316`), the approximate-substring (Sellers) score Felix uses for glossary lookups. It's 1.0 when `entry` is a substring of `query`.
>
> Superset invariant: `score(a, b, m) >= m` whenever Felix's `edist_score >= m` for the same normalized inputs.
>
> `fixtures/scoring/vectors.json`: a JSON array of `{"name": str, "a": str, "b": str, "flags": {"case": bool, "width": bool, "hira": bool}, "normalized_a": str, "normalized_b": str, "min_score": float, "score": float, "subscore": float}`. Scores are rounded to 6 decimals, and comparisons use an absolute tolerance of 1e-6.

This step uses only `normalize`.

**Environment:** Python 3.12 installed with `requirements-dev.txt` (the step-01 prerequisite). If Python isn't installed, stop and ask the maintainer; don't work around it.

**Existing code to read** (2.1.3, under `legacy/MemoryServes/`):

- `model.py`: `MemoryRecord`, `make_key_both`/`make_key_source`/`MAKE_KEY`, `is_key_valid`, `rec_by_id`, `get_next_*id`, `parse_validated`, `percent_validated`, `reliability_stats`.
- `dataloader.py`: the 2.x schema and save loop being replaced.
- `repository.py`: `reflect_one_trans`, and the record add/edit/delete paths of `Memories`/`Glossaries`.
- `search.py`: `refine_query`, `refine_replacefrom`, `do_replacement`, `PAGE_SIZE`.
- `globalsearch.py`.
- `settings.py`: preference defaults and keys.

## Scope and implementation guidance

**In scope** (proposed paths in the server repo):

1. `src/memoryserves/model.py`: the C2 dataclasses, plus pure helpers ported from 2.x `model.py` that later steps need: key validity (`is_key_valid`), `parse_validated`, `percent_validated`, `reliability_stats`, and the ISO-8601 UTC parse/format helpers. Drop `Data`, `get_next_*id`, `mem2d`/`rec2d` (step 07 serialises to JSON), the pickling hooks (`__getstate__`/`__setstate__`), and `SHOULD_QUIT`.
2. `src/memoryserves/store.py`: `Store`, `NotFound` and `KeyConflict` as in C2.
   - **Schema creation:** idempotent. On an existing database it checks that `schema_version` is 1 and fails clearly otherwise.
   - **Connections:** `sqlite3.connect(path, check_same_thread=False)` is acceptable only with the per-thread pattern. Prefer a `threading.local` connection per thread, each with `foreign_keys=ON`.
   - **Writes:** each mutating method takes the lock, runs in one transaction, and commits before returning.
   - **`created_on`/`date_created`/`last_modified`/`modified_on`:** fill them with the current UTC time when the caller omits them. For `modified_by`/`created_by`, leave whatever the caller passes; attribution belongs to step 04.
   - **Defaults and validation:** missing `context`, `reliability`, `validated` and `ref_count` take the schema defaults. Clamp nothing. `reliability` outside 0–9 raises `ValueError`, so the API can map it to 400.
   - **Invalid keys:** an empty source or trans (per 2.x `is_key_valid`) raises `ValueError`.
   - **`bulk_load`:** raises if any table already has rows. It inserts with explicit ids and sets `sqlite_sequence` for `records` to the max id.
   - **`find_records`:** applies a Python predicate over rows streamed by id, stopping at `limit`.
3. `src/memoryserves/settings.py`: Python 3 port of the parts of 2.x `settings.py` that describe defaults and normalization. Preferences now live in the store's `settings` table rather than a pickled prefs file. Host and port configuration stay as 2.x had them (default port 8765), for step 05 to use.
4. Port `search.py` and `globalsearch.py` filter and replace helpers to Python 3, operating on `Record` objects from the store (`refine_query`, `refine_replacefrom`, `do_replacement`). Keep their observable behavior; their ported 2.x tests are the check. The web handlers that call them are step 05.
5. `tests/conftest.py`: the `store` fixture.
6. Tests listed under Verification.

**Out of scope:**

- Auth and password hashing (04).
- CherryPy handlers, templates and `app.py` (05).
- Legacy import (06), except that `bulk_load` must be usable by it.
- The JSON API (07).
- Export (08).
- Fuzzy search ranking (07). This step only provides `match_entries`.

**Invariants to keep:**

- Nothing pickles.
- No module-level mutable data store. Everything goes through a `Store` instance passed in, which later steps inject.
- Record, memory and user ids are never reused (users: step 04, maintainer decision 2026-12-02).
- Keys are case- and whitespace-sensitive on the raw `source`/`trans`, as in 2.x. The `_cmp` forms are only for matching.

## Verification

Run `python -m pytest` and `ruff check` from the server repo root. All tests are hermetic: databases under `tmp_path`, no network.

**New tests in `tests/test_store.py`:**

- **Schema:** a new file gets every table, `schema_version` = 1, `journal_mode` = `wal`, and `synchronous` = 2 (FULL), checked per connection. Reopening keeps the data.
- **Memories:** create/get/list/update/delete. `update_memory` on a missing id raises `NotFound`. Deleting a memory cascades to its records and drops its match cache.
- **Upsert:**
  - A new `(source, trans)` returns `created=True` and a new id.
  - The same key again returns `created=False`, the same id, and updated fields.
  - With `one_trans_per_source=True`, the same source with a different trans updates the existing record.
  - An unknown memory raises `NotFound`. An empty source raises `ValueError`.
- **Update:** changing trans to collide with another record's key raises `KeyConflict` and changes nothing. A missing record raises `NotFound`.
- **Ids never reused:** add, delete the highest-id record, then add again; the new id is greater. After `bulk_load` with ids up to 500, the next add gets id > 500.
- **`bulk_load`:** fails on a non-empty store, and keeps ids exactly.
- **One-trans collapse:** flipping `one_trans_per_source` to true keeps the most recently modified record per source (with the 2.x tie-break) and updates the match cache.
- **Match cache:**
  - Entries equal `matching.normalize` of each record under the current flags.
  - They're current after add, update and delete without a rebuild.
  - Flipping `normalize_case` changes the cmp strings.
- **Concurrency:** 8 threads × 200 upserts into one memory end with the exact expected count, distinct ids, and no `database is locked` errors.
- **Durability (A6):**
  - A subprocess opens a store, upserts one record, prints the returned id and flushes, then blocks.
  - The parent reads the id and kills the child hard (`subprocess.Popen.kill()`, which is `TerminateProcess` on Windows).
  - The parent reopens the store and finds the record.
  - Repeat this 20 times in one test.
- **Times:** round-trip as aware UTC. Naive datetimes passed in raise `ValueError`.

**Ported 2.x tests:** the 2.x tests for `model.py`, `search.py`, `globalsearch.py` and the parts of `test_repository.py` that cover key and record behavior pass against the new store. Un-mark them. Tests that only exercised removed behavior (the `Data` globals, the pickle save loop, `mem2d`/`rec2d` pickling) are deleted. Each deletion is listed with its reason in this file's execution record.

**Benchmark (recorded, not a CI gate):**

- `tests/bench_match_cache.py` (not collected by default; run with `python -m pytest tests/bench_match_cache.py -s`).
- It loads 100,000 generated records (mixed Japanese/English, 20–120 characters) via `bulk_load`.
- It times the first `match_entries` build, and then a full scan computing `matching.score(query, source_cmp, 0.7)` for 50 queries. Report the p50/p95 per scan.
- Record the numbers and machine description in [log.md](log.md). If the p95 scan is over 300 ms, note it there for step 07, which owns the length-bucket prefilter mitigation from design §8.

## Completion criteria

- [ ] `model.py`, `store.py`, `settings.py` and the ported search/replace helpers are in `src/memoryserves/`, matching C2 exactly (names, signatures, exceptions, setting keys).
- [ ] The `store` fixture is in `tests/conftest.py`.
- [ ] Every test listed above passes, including the 20-iteration durability test. `ruff check` is clean.
- [ ] The ported 2.x tests for model/search/globalsearch/repository keys pass, and deleted ones are listed with reasons in the execution record.
- [ ] The benchmark numbers are in [log.md](log.md).
- [ ] One commit in the server repo, with a message starting `[MS-03]` and no AI attribution lines, and nothing pushed.
- [ ] The index row for 03 is updated to `done` with the commit hash.

## Shared constraints that apply

- **No pushing, tagging, releases, repo creation or GitHub settings changes** unless the executing brief says so. No `Co-Authored-By`, "Generated with" or other AI attribution in commits or files.
- **Tests first** for any defect fix: write the failing regression test before the fix, in this step. Fakes sit behind interfaces, one shared fake per interface. Be exact about what each test covers.
- **Python is not installed** on this machine. Installing Python 3.12 needs the maintainer's OK. Ask, and don't work around it.
- **Server tests:** `python -m pytest` from the server repo root, with `ruff check` clean. Hermetic: `tmp_path` data folders, no network beyond loopback.
- **Legacy data is read-only.** Nothing here touches 2.x data files.
- **Long runs** (full test suite, benchmark): run them in the background or with a generous timeout, and read only the tail.

## Execution record

Engineer run, 2026-12-02. Server repo `C:\Users\softw\Downloads\ginstrom-felix-0eb229b09823\memory-serves` (local, not pushed), from `0b597a2`. Runlog IDs are in the server repo's store.

**Commits (memory-serves, branch `main`):**

- `5e8e785` `[MS-03] Model dataclasses, SQLite store with key rules and match cache, store fixture`
- `4795960` `[MS-03] Port the search filters and search-and-replace onto the store`
- `1699320` `[MS-03] In-memory key index for record-key lookups; match-cache benchmark`
- `922b150` `[MS-03] Store docstring: the key index; close() forgets it`

Files: `src/memoryserves/{model.py, store.py, settings.py, search.py}`, `tests/conftest.py` (`store` fixture), `tests/{test_model.py, test_store.py, test_store_2x_api.py, test_search.py, bench_match_cache.py}`, and the ported `tests/legacy/server/{test_model, test_search, test_globalsearch, test_repository, test_settings, test_dataloader, test_api}.py`.

**What now works.** `Store.open` creates the §5.2.2 schema exactly (WAL, `synchronous=FULL`, `foreign_keys=ON` on every thread's connection, `schema_version` 1; a different version raises `RuntimeError`). Every C2 method exists with the C2 names, signatures and exceptions. Each write takes the process-wide lock, runs one `BEGIN IMMEDIATE` transaction and commits before returning; caches change only after the commit. Record ids are never reused, and `bulk_load` keeps ids (the AUTOINCREMENT sequence follows the highest loaded id). The match cache returns immutable snapshots of `(id, source_cmp, trans_cmp)`, follows every record write, and is rebuilt when a `normalize_*` setting changes. `memoryserves.search` holds the ported 2.x filters and replace helpers plus store-backed `search_records`, `replace_find`, `replace_record` and `replace_all` (`memory_id=None` is the 2.x global search).

**Verification (server repo)**

- Red: `tests/test_model.py`, `tests/test_store.py` and the ported `test_model.py` against the step 01 stubs failed to import `Store` (#59). First green #60 (121 passed). Mutation check: with the write lock replaced by `nullcontext` and `BEGIN`, the 8-thread test failed with 7 `database is locked` errors (not logged in runlog; run directly and reverted).
- Ported search tests: 188 passed (#62). `search.py` was written before its ported 2.x tests ran, so there was no failing run for it; as a check, two mutations (`-gt` as `>=`, `created-by`/`modified-by` filters returning everything) made 8 ported tests fail, then were reverted. Global search port: 1 failure in the port itself (a test mutated a returned record; fixed by passing `last_modified` to the add), 64 passed (#63).
- Key index (a defect found by the benchmark): with SQL key lookups a new-key upsert into a 100,000-record memory took **61.8 ms** (#65, red). After the in-memory key index: **1.6 ms** p50 (#67). The new hash-collision test failed before the index existed (#66, `no attribute '_key_hash'`) and passes now.
- Final, on committed HEAD `922b150` with a clean tree: `python -m pytest -q` **643 passed, 499 skipped** (#68; baseline at `0b597a2` was 196 passed, 847 skipped, #58). `ruff check`: All checks passed (#69). Benchmark #70 (numbers in [log.md](log.md)).

**Concurrency and durability (A6)**

- `test_concurrent_upserts_from_8_threads`: 8 threads × 200 upserts, half shared keys and half per-thread, released together by a barrier. Ends with exactly 900 records, distinct ids, distinct keys, a 900-entry match cache and no errors.
- `test_every_connection_is_wal_full_with_foreign_keys`: `journal_mode=wal`, `synchronous=2`, `foreign_keys=1` on the main thread and on 3 other threads.
- `test_an_acknowledged_write_survives_a_hard_kill`: 20 iterations; each child process opens the store, upserts, prints the id and blocks; the parent kills it with `Popen.kill()` (`TerminateProcess`) and reopens the store. All 20 records are found. This proves commit-before-return against a process kill. Power loss is covered by `synchronous=FULL` (checked per connection), not by a test.

**Carried-forward items**

- *Lone surrogates.* SQLite's driver can't bind a `str` that UTF-8 can't encode, so such text is stored as a BLOB of its `surrogatepass` UTF-8 bytes and decoded on read; all other text stays TEXT. A string always gets the same form, so equality lookups work. Tests: `test_lone_surrogates_round_trip_and_keep_their_key` (source/trans/context/created_by/memory name with lone surrogates; upsert finds the key again; a different valid string is a different key; `find_records` and the match cache work; values survive reopen), `test_entities_that_normalize_to_lone_surrogates_stay_in_the_cache` (`&#xD800;` gives a `\ud800` cmp), and `test_one_trans_collapse_with_surrogate_sources`.
- *The 82 pickle-API tests step 01 deleted from `test_api.py`* (plus the 11 in `test_glossary.py`):
  - **42 are covered by the store** in `tests/test_store_2x_api.py`, one test per 2.x test or group, each naming the 2.x tests in its docstring: TestAddMem 1, TestDelMem 2, TestDelete 3, TestRecordById 5, TestUpdate 10, TestAdd 14 (`getrange`/`get_page` as `list_records`, ordered by id), TestAddOneSource 4, TestApi 3 (`test_info`, `test_mems` memory info, `test_mems_none`).
  - Two behaviours change on purpose: `TestUpdate.test_nonexistent` (2.x added the record) is now `NotFound`, and `TestUpdate.test_to_dup` (2.x merged the records) is now `KeyConflict`, as C2 and C5 (404, 409) require.
  - **8 (TestMemSearch)** are query-filter searches, now `search.search_records`; the ported `test_search.py` (TestSearchTags, TestSearchMemories, TestRefineQuery) covers the same filters. C5 has no memsearch endpoint.
  - **Deferred to step 07 (29 + the search half of 1):** TestSearch 13, TestRSearch 7, TestConcordance 6, TestRConcordance 3, the search step of `TestUpdate.test_reliability_then_find`, and the 11 `test_glossary.py` tests (gloss endpoint). Step 07's search endpoints consume `match_entries`.
  - **Deferred to step 04 (1):** TestLogin.test_success.
  - **Removed (2):** TestApi.test_commands_rec_by_id and test_commands_get_page (pickle-API command URLs, Q4).
- *Legacy placeholders and markers.*
  - Un-marked at module level (tests that still wait for a later step are marked per class or test, with the step named): `test_model.py` (38 pass; 33 marked for steps 04 and 06), `test_search.py` (188 pass; 4 marked for step 05), `test_globalsearch.py` (64 pass; 7 marked for steps 05 and 08), `test_repository.py` (24 pass; 46 marked for steps 05 and 08), `test_settings.py` (14 pass; 8 marked for step 05).
  - Still marked: `test_dataloader.py` (pickle repair, step 06) and `test_api.py` (step 07).
  - **No placeholder is obsolete.** `memoryserves_2x` is still imported by the marked tests in every ported module, `lxml` by `test_globalsearch`, `test_repository` and the TMX tests, `sqlalchemy` by `test_legacy` and `test_site_records`, and `wx` by `test_memory_importer`. `tests/legacy/conftest.py` is unchanged.

**Deleted tests (removed behaviour)**

- `test_model.py` (13):
  - TestEnsureU ×3 and TestModelFuncs.test_make_unicode_u/_a: Python 2 `unicode`/byte-string coercion.
  - TestMem2D.test_memtype and `test_get_data`: `mem2d` and the `Data` globals.
  - TestModelFuncs.test_user_name: the default attribution to the server's Windows user. Attribution is C4's `attribute_user` (step 04).
  - TestMemoryRecord.test_id/test_id_none/test_memory_id/test_memory_id_none: `MemoryRecord`'s string-to-int coercion and 0 defaults. `Record` is a typed dataclass and the store assigns ids.
  - TestMemoryRecord.test_created: the 2.x date-string parse in the `MemoryRecord` constructor. The same parse is still covered by the marked TestRecord.test_created and TestModelParsing.test_parse_time_str (step 06).
- `test_search.py` (2): TestEnsureU.test_unicode/test_utf8 (Python 2).
- `test_globalsearch.py` (3): test_mem_missing, test_replace_all_no_mem, test_replace_all_delete_no_mem. Records whose memory doesn't exist can't occur: the foreign key cascades.
- `test_repository.py` (6): TestCreateMemoryConfig1/2.test_normalize_case/_hira/_width. 2.x copied the preferences into each memory; normalization is now one store setting, tested by `test_changing_a_normalize_setting_rebuilds_the_cache`.
- `test_dataloader.py` (3): TestSave ×3, the pickle save loop.
- `test_api.py` (2): TestApi.test_synch_prefs_and_mem_true/false. The match-cache rebuild replaces `synch_prefs`.

Ported with changed inputs or assertions:

- TestUpdateRecValues date tests use ISO 8601 text instead of `2008/01/01 10:10:10`.
- Record cmp assertions read `match_entries` or `norm(text)`.
- TestCreateMemoryConfig2.test_created_on checks that the time is within a minute of now. The 2.x check, that it starts with "201", has failed since 2020.
- TestIsKeyValid.test_tuple_false_two gained its missing `assert`.
- The duplicate 2.x `test_validated_true` (the second one shadowed the first) is now `test_validated_false`.
- Python-shadowed duplicates in `test_search.py` (`test_ftm`, `test_xml`, `test_trans`) stay as they were.

**Deviations and decisions (none changes a contract a later step relies on)**

1. **One-trans collapse tie-break.** 2.x `reflect_one_trans` only swapped `model.MAKE_KEY`. It deleted nothing; the surviving record per source was decided at the next restart by pickle dict order. So 2.x has no tie-break to keep. Following C2: the most recently modified record wins, a record with no `last_modified` loses, and equal times keep the highest id. Times are whole seconds, so same-second edits fall to the id.
2. *(Superseded in review round 1: the maintainer added the `records_key` index; see below.)* **Key lookups use an in-memory key index, not a SQL index.** The §5.2.2 schema has no index on `source` and is kept exactly. Each Store keeps, per memory, record ids by key hash. The index is built on the first write to a memory (0.7 s at 100,000 records), used and updated only under the write lock after commit, and every candidate is confirmed against its row. The write lock is module-level (C2's "process-wide"). One Store per data file per process is assumed (the app opens one); a second Store on the same file wouldn't see the first's cache or key index.
3. `search.py` is a new module, not in C1's path list. The task names the work but not the path.
4. **Store choices C2 leaves open:**
   - `find_records(None, …)` searches every memory, and `limit=None` means no limit.
   - `match_entries` raises `NotFound` for an unknown memory.
   - Missing settings return the caller's `default`, else `settings.DEFAULTS`; no settings rows are written at creation, so `bulk_load` sees an empty store.
   - A duplicate user name raises `KeyConflict`; an unknown role or an empty name raises `ValueError`.
   - `list_log` is newest first.
   - New memories default to empty language codes (2.x used "Default"; step 08 decides how TMX treats them).
   - Updates set `last_modified`/`modified_on` to now when the caller omits them (2.x didn't); `date_created` changes only when given.
   - `reliability`/`ref_count` accept integer strings and `validated` accepts "true"/"false", as 2.x form values did; other text is a `ValueError`.
   - `bulk_load` raises `KeyConflict` on duplicate record keys under the loaded `one_trans_per_source`.
   - `connection_pragmas()` is a small public diagnostic used by the schema test.
5. Times are stored to the whole second (`2026-11-30T08:00:00Z`, as in the design).

**For later steps**

- **07:**
  - Reviewer: the first `match_entries` build (about 6 s at 100,000 records; 4.6 s in #75) holds `_cache_lock`, so writers' after-commit cache updates wait behind it. The length-bucket prefilter is needed.
  - Scanning 100,000 records with `matching.score` takes **p95 1.37 s**, over the 300 ms target, so the length-bucket prefilter (design §8) is needed.
  - The first `match_entries` build for a 100,000-record memory takes 6.2 s (normalization). It holds the cache lock, which delays other memories' `match_entries` and every writer's post-commit cache update. Consider warming caches at startup or per-memory locks.
- **05:**
  - `search_records` returns every record when there are no filters, as 2.x `get_search_results` did. The search pages must show none until there is a filter (the marked `test_empty_string` tests).
  - The replace pages use `replace_find`/`replace_record`/`replace_all`. `replace_record` reports when it replaced a duplicate, for the 2.x message.
- **08 (reviewer):** lone-surrogate text needs an XML/TMX export policy (XML can't carry it). Any SQL `WHERE`/`LIKE`/`lower()`/`length()` on `source` or `trans` must pass its operand through `store._enc`, because such text is stored as a BLOB.
- **06:** `bulk_load` takes dataclasses or dicts. Times must be aware or ISO text with a zone; naive 2.x datetimes need a zone first. Record keys must be unique.
- **04:** `create_user`/`update_user` validate the role against `ROLES` and raise `KeyConflict` for a taken name.

### Review round 1 (2026-12-02)

Reviewer (opus, runlog #71/#72 at `922b150`): no blocking defects. The maintainer approved two schema changes the same day, and the reviewer's finding 3 was fixed with them.

**Commit:** `2e1d61a` `[MS-03] records_key index replaces the in-memory key index; memories AUTOINCREMENT; replace over a duplicate in one transaction`.

- **`records_key` index.** `CREATE INDEX records_key ON records(memory_id, source)` is in schema v1. The in-memory key index (`_KeyIndex`, `_key_hash`) is gone, and key lookups are SQL queries inside the writer's `BEGIN IMMEDIATE` transaction, so they also see writes made through another Store or process. The reviewer had shown that two Stores on one file could create a duplicate key at `922b150` (`created=True`, size 3). New tests: `test_two_stores_on_one_file_never_duplicate_a_key` and `test_key_lookup_uses_the_records_key_index` (`EXPLAIN QUERY PLAN`). The hash-collision test went with the index. The module-level write lock stays: it is still what serialises this process's writers (without it the 8-thread test fails with `database is locked`, see above), and it is C2's process-wide lock.
- **Memory ids never reused.** `memories.id` is `INTEGER PRIMARY KEY AUTOINCREMENT`; explicit ids in `bulk_load` advance its sequence as they do for records. `test_a_reused_memory_id_starts_with_no_keys` (which asserted reuse) became `test_memory_ids_are_never_reused`, plus `test_bulk_load_advances_the_memory_ids_past_the_loaded_ones`.
- **Finding 3: replace over a duplicate in one transaction.** `search._write_replacement` deleted the duplicate and updated the record in two transactions, so a crash between them lost a record. New `Store.update_record_replacing(memory_id, record_id, fields) -> (Record, bool)` (extra to C2, like `connection_pragmas`) deletes the records that already have the new key and updates the record in one transaction. Tests: `test_replace_over_a_duplicate_is_one_transaction` (the update fails after the delete; both records are still there) and `test_replace_over_a_duplicate_replaces_it`.
- **Contracts and design:** C2 in [index.md](index.md) and its copy above gained the schema notes, the memories sequence in `bulk_load` and "memory ids are never reused". Both changes are in the "Decisions in force" table. Design §5.2.2 and the schema copy in this file have the two lines.

**Verification (server repo):**

- Red: #73, 6 failures. The schema test failed on the missing `records_key`, `test_two_stores_on_one_file_never_duplicate_a_key` failed (duplicate created), and so did the query-plan test, both memory-id tests, and `test_replace_over_a_duplicate_is_one_transaction` (the duplicate was gone after the failed update).
- Green: #74 (store, search and 2.x-API tests, 109 passed). On committed HEAD `2e1d61a` with a clean tree: `python -m pytest -q` **647 passed, 499 skipped** (#76); `ruff check .` clean (#77).
- Benchmark #75 (same machine and data as #70): `bulk_load` 3.79 s (1.72 s in #70; it now also builds `records_key`); first `match_entries` build 4.59 s; scan p50 525 ms, p95 1,038 ms (still over 300 ms); first upsert 11.6 ms (700 ms with the key index); upsert new key p50 1.7 ms / p95 2.0 ms; existing key p50 1.7 ms / p95 2.0 ms.

### Review round 2 (2026-12-02)

Reviewer (opus, runlog #78 pytest 647 passed / 499 skipped, #79 ruff clean, at `2e1d61a`): **clean**. The reviewer confirmed that 5 of the 6 new round-1 tests fail on `922b150`. The maintainer accepted `Store.update_record_replacing` outside C2: it is a public Store helper, used by `search._write_replacement` and available to steps 05 and 07. Closing edits: the C2 excerpts in 05 and 06 were re-copied from [index.md](index.md) (`bulk_load` sequences, memory ids never reused), and this file's scope invariant now says record and memory ids are never reused.
