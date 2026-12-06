# Implementation plan: Rescue Memory Serves

Source design: [../../designs/memory-serves-rescue.md](../../designs/memory-serves-rescue.md) (draft of 2026-12-02, uncommitted; felix-cat base `5a46db2`). Log: [log.md](log.md).

**Purpose.** Port Memory Serves 2.1.3 to Python 3 in a new repository, give it a JSON-only API (v1), SQLite storage, a 2.x data import, export and a Windows installer. Then replace Felix's Python 2 COM client with a native C++ client tested against shared contract fixtures.

**Two repositories.**

- Steps 01–09 run in the new server repo. Its working copy is `..\memory-serves`, a sibling folder of the felix-cat checkout.
- Steps 10–12 run in felix-cat, on a branch `feature/memory-serves-client` cut from `main`.
- Step 13 spans both.
- This plan lives only in felix-cat. Server-repo commits name their step ID in the message (for example `[MS-03] SQLite store`).

## Decisions in force (assumptions from design §8 until the maintainer says otherwise)

| | Decision |
|---|---|
| Q1 | The repo is `ginstrom/memory-serves`. Creating it on GitHub and pushing is the maintainer's action. Steps work in a local repo until then. |
| Q2 | New-install default privileges per design §5.2.3 (repeated in C4). Confirmed by the maintainer 2026-12-02. |
| Q4 | No pickle API compatibility. |
| Q5 | Server version 3.0.0. |
| Q6 | The Felix client ships in the next minor release ("3.1"). |
| Schema: `records_key` | Maintainer decision 2026-12-02: `CREATE INDEX records_key ON records(memory_id, source)` is part of schema v1 (design §5.2.2); record-key lookups go through SQL. Replaces step 03's in-memory key index. |
| Schema: memory ids | Maintainer decision 2026-12-02: `memories.id INTEGER PRIMARY KEY AUTOINCREMENT`, so memory ids are never reused; `bulk_load` advances the sequence past the loaded ids. |
| Schema: user ids | Maintainer decision 2026-12-02: `users.id INTEGER PRIMARY KEY AUTOINCREMENT`, so user ids are never reused; `bulk_load` advances the sequence past the loaded ids. API tokens bind to the user id only, so a rename keeps a user's tokens (step 04). |
| C3 refinement | Accepted by the maintainer 2026-12-02: below min_score, `matching.score()` returns Felix's value or 0.0 (exact at or above min_score); `vectors.json` keeps Felix's true values. See step 02 deviation 5. |

## Shared constraints (every step)

- **No pushing, tagging, releases, repo creation, or GitHub settings changes** unless the maintainer says so in the executing brief. Never add `Co-Authored-By`, "Generated with" or any other AI attribution to commits, PRs or files.
- **Tests first.** Any defect fix gets a failing regression test before the fix, in the same step. Fakes sit behind interfaces, with **one shared fake per interface**: `FakeTransport` in C7, and the server's CherryPy test client harness in C1. Be exact about what each test covers.
- **Machine state.** Python 3.12.10 is now installed (user-approved, `py -3.12`; bare `python` may still hit the Microsoft Store alias), and Inno Setup is not. Installing Python 3.12 (python.org installer) and, for step 06 only, Python 2.7 are downloads that need the maintainer's OK. Ask, and don't work around it. Server CI runs on GitHub `windows-latest` with Python 3.12/3.13 from `actions/setup-python`, and installs Inno Setup with `choco install innosetup`, as felix-cat's `release.yml` does.
- **Felix builds and tests:** `msbuild Felix\Felix.vcxproj /p:Configuration=Testing /p:Platform=Win32 /m` (after a `Unicode_Debug` build of the resource DLLs; see BUILDING.md §5), then `powershell -ExecutionPolicy Bypass -File tools\run-test-suites.ps1 [-Only suite1,suite2]`. Test files pair with sources (`foo.cpp` + `foo_test.cpp`) inside `Felix\Felix.vcxproj`. `Testing` treats warnings as errors.
- **Server tests:** `python -m pytest` from the server repo root, with `ruff check` clean. Every test is hermetic: temporary data folders (`tmp_path`), port 0 / ephemeral ports, no network beyond loopback.
- **Legacy data is read-only.** No step modifies a 2.x `data.pk`/`data.db`/prefs file in place.
- **Long commands** (MSBuild, PyInstaller, ISCC, full test runs): run them in the background or with a generous timeout, and read only the tail.
- **Leave unrelated files alone:** in felix-cat, `docs/prompts/`, `docs/release-3.0.3-plan.md`, `qa-runs/`, and other uncommitted files that aren't yours.

## Steps

| ID | Task file | Outcome | Depends on | Status |
|---|---|---|---|---|
| 01 | [01-server-repo-bootstrap.md](01-server-repo-bootstrap.md) | Local `memory-serves` repo with provenance copy, Python 3 package skeleton, pytest-ported 2.x tests (allowed to fail, marked), CI workflow | none | done (memory-serves `26d16f8`, `4afa0d6`, `5cf7065`, `c627e48`) |
| 02 | [02-matching.md](02-matching.md) | `matching.py` (normalize/score/subscore) equal to Felix's `CmpMaker` + `Distance::edist_score`; `fixtures/scoring/vectors.json` | 01 | done (memory-serves `bad2c85`, `0b597a2`) |
| 03 | [03-sqlite-store.md](03-sqlite-store.md) | `model.py` dataclasses + `store.py` SQLite store with write-through, key rules and match cache; core modules ported to Python 3 on top of it | 01, 02 | done (memory-serves `5e8e785`, `4795960`, `1699320`, `922b150`, `2e1d61a`) |
| 04 | [04-auth.md](04-auth.md) | `auth.py`: scrypt + MD5 upgrade, token store, privileges and defaults, edit attribution | 03 | done (memory-serves `7b43814`, `4622a34`, `ea1ec34`, `f7800f0`; Q2 defaults confirmed by the maintainer 2026-12-02) |
| 05 | [05-web-ui-port.md](05-web-ui-port.md) | CherryPy app + Mako web UI on Python 3: autoescape + `rich` filter, CSRF, sessions, no backdoor, jQuery 3.7.1/UI 1.13.3, tray icon, CLI `serve`/`reset-admin` | 03, 04 | done (memory-serves `f4b008c`, `dc64df0`, `830ea53`) |
| 06 | [06-legacy-import.md](06-legacy-import.md) | `legacy_import.py` (restricted unpickler, old SQLite), first-start import + banner + "Import 2.x data…", CLI `import-legacy`, import-failed mode, committed 2.x fixtures | 03, 04, 05 | done (memory-serves `75eb46d`..`86206be` after rebase; main fast-forwarded) |
| 07 | [07-api-v1.md](07-api-v1.md) | `api_v1.py` per C5, 410 for old paths, `docs/api/v1.md`, `fixtures/contract/*.json` + replay test | 02, 04, 05 | done (memory-serves `71b7d94`..`76d02de` after rebase, integration `5ab9607`; local tag `v3.0.0-api.1` → `5ab9607`) |
| 08 | [08-export.md](08-export.md) | `export.py`: Felix XML, TMX, ZIP; API + web download; Exporter retired | 05, 07 | done (memory-serves `97f76e4`..`61d89b1`, `52d32db`, `52f6df0`; main fast-forwarded to `52f6df0`) |
| 09 | [09-packaging-release.md](09-packaging-release.md) | PyInstaller spec, Inno Setup script (upgrade over 2.1.3, tasks, firewall), `release.yml`, Sphinx manual build | 06, 07, 08 | done (memory-serves `a3a49a0`..`bbe94bd`, `f23b712`, `897262c`; main fast-forwarded to `897262c`; VM fixes `4a56664`..`27a97da` on `ms-09-vm-fixes`, not merged) |
| 10 | [10-felix-contract-vendoring.md](10-felix-contract-vendoring.md) | felix-cat: vendored fixtures in `TestData/memory_serves/v1/`, drift-check script + CI job, C++ scoring-vector test | 02, 07 | done (felix-cat `da33c23`, `09c0c0d`, `b715606`; pinned `v3.0.0-api.1`) |
| 11 | [11-felix-http-client.md](11-felix-http-client.md) | felix-cat: `http_transport`, `winhttp_transport` (shared WinHTTP helpers with `update_check.cpp`), `memory_serves_client`, `FakeTransport` | 10 | done (felix-cat `fb06fc2`..`5f7e5e6`, `da5504c`, `b30df4f`, `d956c9c`, `50003df`, `342ca34`) |
| 12 | [12-felix-memory-remote.md](12-felix-memory-remote.md) | felix-cat: `connection_string`, `memory_remote` rewritten on the client, `record_remote` and Python COM servers deleted, remote tests unskipped, BUILDING.md updated | 11 | done (felix-cat `ed1843b`..`db0fa78`, `ce24c20`..`be4ff9d`, policy `24832eb`/`a027f38`) |
| 13 | [13-end-to-end-acceptance.md](13-end-to-end-acceptance.md) | A1–A5 and A9 run for real (VM, plus host Word for A1), A6–A8 spot-checked, A10–A12 evidence collected; results under `qa-runs/memory-serves-3.0/`, Felix manual Connect page + "Sharing memories" page | 09, 12 | done (felix-cat `2d05dfb`..`fd98961`; recheck `d1a696e`) |

**Execution order.**

- 01 → 02 → 03 → 04 → 05.
- After 05: **06 and 07 in parallel.**
  - 06 touches `legacy_import.py`, `fixtures/legacy/`, the C8 hook body in `app.py`, the `import-legacy` subcommand in `cli.py`, and one admin route and template.
  - 07 touches `api_v1.py`, `fixtures/contract/` and `docs/api/`.
  - Both register a route in `app.py`, so whichever lands second rebases.
- After 07: **08, and 10 → 11 → 12 (felix-cat), in parallel.** They're different repos.
- 09 after 06, 07 and 08.
- 13 last.

**Checkpoints.**

- After 07, tag the server repo locally as `v3.0.0-api.1`. That's the fixture set step 10 pins.
- 13 needs a server installer from 09 and a Felix build from 12.

## Cross-step contracts (task files copy these unchanged)

**C1. Server repo layout and tooling** (produced by 01; used by all server steps)
Package `memoryserves` under `src/`, Python ≥ 3.12, `pyproject.toml` (setuptools), `requirements.txt` (runtime, hash-pinned: `CherryPy`, `Mako`, `rapidfuzz`, `nh3`, `pywin32`) and `requirements-dev.txt` (`pytest`, `hypothesis`, `ruff`, `pyinstaller`). Paths:
`src/memoryserves/{__init__.py (__version__ = "3.0.0"), app.py, api_v1.py, web/, templates/, static/, store.py, model.py, matching.py, auth.py, legacy_import.py, export.py, tmx/, tray.py, cli.py, settings.py}`, `tests/conftest.py` gets its shared fixtures from the step that makes them possible:
- `store` (an empty Store in `tmp_path`): added by 03.
- `app_client` (a CherryPy app mounted in-process against that store, through `cherrypy.test.helper` or `webtest`, with a `.login(username, password)` helper): added by 05.

Step 01 creates `conftest.py` without either fixture. Other paths: `fixtures/contract/` (07, 08), `fixtures/scoring/` (02), `fixtures/legacy/` (06), `docs/api/v1.md`, `docs/manual/`, `packaging/`, `.github/workflows/ci.yml` (01), `.github/workflows/release.yml` (09), `PROVENANCE.md`, `LICENSE` (MIT, from `MITLicense.txt`).

CLI entry point: `memoryserves.cli.main(argv: list[str] | None = None) -> int` with subcommands `serve`, `import-legacy`, `reset-admin`, `export`. Tests call `main([...])` directly. 05 creates it with `serve` and `reset-admin`, 06 adds `import-legacy`, and 08 adds `export`.
The original 2.1.3 sources are kept, untouched, under `legacy/MemoryServes/` and `legacy/memoryservesexporter/` until step 09 deletes the folder. Ported code moves into `src/`.

**C2. Data model and Store** (produced by 03; consumed by 04–08)
`memoryserves.model` (dataclasses; times are timezone-aware UTC `datetime` or `None`):
- `Memory(id: int, name: str, memtype: Literal["m","g"], creator: str, created_on, client: str, source_language: str, target_language: str, notes: str, modified_by: str, modified_on)`
- `Record(id: int, memory_id: int, source: str, trans: str, context: str, created_by: str, modified_by: str, date_created, last_modified, reliability: int, validated: bool, ref_count: int)`
- `User(id: int, name: str, role: Literal["admin","user","guest","anon"], password_hash: str, ip: str)`
- `LogEntry(id: int, severity: str, at, message: str, user: str)`

`memoryserves.store.Store`:
- `Store.open(path: Path) -> Store` creates the C2 schema (design §5.2.2) if absent, WAL, `synchronous=FULL`, `schema_version` = 1. Also `close()`. Schema notes (maintainer, 2026-12-02): `CREATE INDEX records_key ON records(memory_id, source)` is part of schema v1 and record-key lookups go through it; `memories.id` and `users.id` are `INTEGER PRIMARY KEY AUTOINCREMENT` (users: maintainer decision 2026-12-02, step 04).
- Memories: `list_memories() -> list[Memory]`, `get_memory(id) -> Memory | None`, `create_memory(fields: dict) -> Memory`, `update_memory(id, fields: dict) -> Memory` (raises `NotFound`), `delete_memory(id) -> bool`, `memory_size(id) -> int`.
- Records:
  - `get_record(memory_id, record_id) -> Record | None`
  - `list_records(memory_id, offset: int, limit: int) -> list[Record]` (ordered by id)
  - `upsert_record(memory_id, fields: dict) -> tuple[Record, bool]`: `bool` is True if created. Matches on the record key: `(source, trans)`, or `source` alone when setting `one_trans_per_source` is true. Raises `NotFound` for an unknown memory.
  - `update_record(memory_id, record_id, fields: dict) -> Record`: raises `NotFound`, or `KeyConflict` when the new key belongs to another record.
  - `delete_record(memory_id, record_id) -> bool`
  - `find_records(memory_id, predicate, limit) -> list[Record]` for the web UI's search/replace.
- Match cache: `match_entries(memory_id) -> Sequence[tuple[int, str, str]]`, which is `(record_id, source_cmp, trans_cmp)` with cmp from `matching.normalize` under the current settings. It's kept current on writes and rebuilt by `rebuild_match_cache()` when normalization settings change.
- Users: `list_users()`, `get_user(id)`, `get_user_by_name(name)`, `create_user(name, role, password_hash, ip="")`, `create_first_user(name, role, password_hash, ip="")` (creates the user only while there are no users, check and insert in one write transaction; `KeyConflict` otherwise; the welcome page uses it; review fix 2026-12-06), `update_user(id, fields)`, `delete_user(id)`.
- Settings: `get_setting(key, default=None)`, `set_setting(key, value)` (JSON-serialisable values). Setting `normalize_*` calls `rebuild_match_cache()`. Setting `one_trans_per_source` to true collapses each memory to the most recently modified record per source, then rebuilds the cache, in the same transaction. Keys: `normalize_case`, `normalize_width`, `normalize_hira` (bool, default true), `one_trans_per_source` (bool, default false), `privileges` (C4 shape), `legacy_import_report` (C8 shape or absent), `data_folder` (str).
- Log: `add_log(severity, message, user="")`, `list_log(limit=200) -> list[LogEntry]`.
- `bulk_load(memories, records, users, settings: dict, log)` works only on an empty store. It keeps the given ids and advances the records, memories and users AUTOINCREMENT sequences past them, all in one transaction. Clarification (maintainer decision 2026-12-04, step 06): `bulk_load(..., *, last_record_id=0)` advances the records sequence to at least `last_record_id`; the 2.x import passes `next_id - 1`, so record ids deleted in 2.x are never reissued. Memories and users have no 2.x counter and continue from their highest imported id.
- Exceptions: `memoryserves.store.NotFound`, `memoryserves.store.KeyConflict`.
- Invariants: every mutating method commits before returning. Writes are serialised by one process-wide lock. Record, memory and user ids are never reused.

**C3. Matching** (produced by 02; consumed by 03, 07, 10)
`memoryserves.matching`:
- `normalize(text: str, *, case: bool, width: bool, hira: bool) -> str`: strips tags first (as Felix's `strip_tags`), then the same transforms in the same order as `CmpMaker::normalize` (`Felix/segment.h`). Note that `hira` folds **hiragana to katakana** (`str::normalize_hiragana_to_katakana`), and `width` follows `str::normalize_width` exactly, quirks included. The code is the spec, not the design's prose.
- `score(a: str, b: str, min_score: float = 0.0) -> float`: exactly `Distance::edist_score` (`common/distance.cpp:254`) on already-normalized strings, with lengths in UTF-16 code units.
- `subscore(entry: str, query: str, min_score: float) -> float`: exactly `Distance::subdist_score(entry, query)` (`common/distance.cpp:316`), the approximate-substring (Sellers) score Felix uses for glossary lookups. It's 1.0 when `entry` is a substring of `query`.

Superset invariant: `score(a, b, m) >= m` whenever Felix's `edist_score >= m` for the same normalized inputs.

Refinement (accepted): below min_score, score() returns Felix's value or 0.0 (maintainer decision 2026-12-02); vectors.json keeps Felix's true values.

`fixtures/scoring/vectors.json`: a JSON array of `{"name": str, "a": str, "b": str, "flags": {"case": bool, "width": bool, "hira": bool}, "normalized_a": str, "normalized_b": str, "min_score": float, "score": float, "subscore": float}`. Scores are rounded to 6 decimals, and comparisons use an absolute tolerance of 1e-6.

**C4. Auth** (produced by 04; consumed by 05–08)
`memoryserves.auth`:
- `PRIVILEGES = ("site_admin","tm_create","tm_read","tm_update","tm_delete","rec_create","rec_read","rec_update","rec_delete")` and `ROLES = ("admin","user","guest","anon")`.
- `default_privileges() -> dict[str, dict[str, bool]]`:
  - admin: all
  - user: all except `site_admin` and `tm_delete`
  - guest: `tm_read`, `rec_read`
  - anon: `tm_read`, `rec_read`, `rec_create`, `rec_update`
- `hash_password(pw) -> str`. The format is `scrypt$32768$8$1$<salt b64>$<hash b64>`, with a 16-byte salt and 32-byte key. Imported hashes use the form `md5$<hex>`.
- `verify_password(pw, stored) -> tuple[bool, bool]` returns `(ok, needs_rehash)`.
- `TokenStore(store, ttl: timedelta = timedelta(hours=12), clock=time.monotonic)` (in memory, thread-safe, sliding expiry; `lookup` re-reads the user from `store`, so a deleted user's tokens end at once; a token, and a web session, ends when its user's password or role changes (`auth.credential_stamp(user)`, SHA-256 of role and password hash, stored with each token and session; a rename keeps them; privileges are per role and re-read on every request; review fix 2026-12-06)): `issue(user) -> str` (`secrets.token_urlsafe(32)`), `lookup(token) -> User | None`, `revoke(token)`.
- `role_for(user: User | None) -> str`; `has_priv(role, priv, privileges) -> bool`.
- `attribute_user(request_user: User | None, remote_ip: str, store) -> str`: the user's name, else the name of a user whose `ip` matches, else `"anonymous"`.
- Errors `Unauthenticated` and `Forbidden(priv)`.

**C5. JSON API v1** (produced by 07, with the export endpoints by 08; consumed by 10–12)
Base `http://<host>:<port>/api/v1`; the default port is 8765. Requests and responses use `application/json; charset=utf-8`. The optional header is `Authorization: Bearer <token>`; without it the caller is `anon`. Times are ISO 8601 UTC with `Z` (`2026-11-30T08:00:00Z`). Clients ignore unknown response fields; the server ignores unknown request fields.
Errors: `{"error":{"code":"<code>","message":"<text>"}}`, with 400 `bad_request`, 401 `unauthenticated`, 403 `forbidden`, 404 `not_found`, 409 `conflict` or `languages_required`, 410 `gone`, 500 `internal`. Never HTML. 400 `bad_request` also when the `Host` header names a host the server doesn't answer to (allowed: IP literals, `localhost`, the computer's short or full name or its mDNS name `<short name>.local`, the configured host, the `allowed_hosts` setting; a request without `Host` is served; a malformed Host, such as text after `]` other than `:port` or a name with characters DNS names don't have, is refused). Changing a user's password or role (web or `reset-admin`) ends all that user's tokens (401). (Review fixes 2026-12-06.)
Objects:
- Memory: `{"id","name","memtype":"m"|"g","size","creator","created_on","client","notes","source_language","target_language","modified_by","modified_on"}`
- Record: `{"id","memory_id","source","trans","context","created_by","modified_by","date_created","last_modified","reliability":0-9,"validated":bool,"ref_count"}`
- Match: Record + `"score"`.

| Method & path | Privilege | Body | Response |
|---|---|---|---|
| `GET /info` | none | – | `{"product":"Memory Serves","version":"3.0.0","api_version":1,"normalize":{"case","width","hira"},"one_trans_per_source","max_results":20}` |
| `POST /login` | none | `{"username","password"}` | `{"token","user":{"name","role"}}` · 401 |
| `POST /logout` | token | – | 204 |
| `GET /memories` | tm_read | – | `{"memories":[Memory]}` |
| `POST /memories` | tm_create | Memory fields | 201 Memory |
| `GET /memories/{id}` | tm_read | – | Memory |
| `PATCH /memories/{id}` | tm_update | fields | Memory |
| `DELETE /memories/{id}` | tm_delete | – | 204 |
| `GET /memories/{id}/records?page=N&page_size=S` | rec_read | – | `{"page","page_size","total","records":[Record]}`, S ≤ 500 (default 100), N ≥ 1, ordered by id |
| `GET /memories/{id}/records/{rid}` | rec_read | – | Record |
| `POST /memories/{id}/records` | rec_create (+rec_update when it upserts an existing key) | Record fields | 201 new · 200 existing key updated |
| `PUT /memories/{id}/records/{rid}` | rec_update | Record fields | Record · 404 · 409 `conflict` |
| `DELETE /memories/{id}/records/{rid}` | rec_delete | – | 204 · 404 |
| `POST /memories/{id}/search` | rec_read | `{"query","min_score","field":"source"\|"trans"}` | `{"matches":[Match]}`: top `max_results`, score desc, ties by id asc |
| `POST /memories/{id}/gloss` | rec_read | `{"query","min_score"}` | `{"matches":[Match]}`: min_score 1.0 → normalized source is a substring of the normalized query; else `subscore ≥ min_score`. Longest source first, top `max_results` |
| `POST /memories/{id}/concordance` | rec_read | `{"query","field"}` | `{"records":[Record]}`: normalized substring, first `max_results` by id |
| `GET /memories/{id}/export?format=felix\|tmx` | tm_read, rec_read | – | attachment · 409 `languages_required` (TMX without language codes) |
| `GET /export/all.zip` | site_admin | – | attachment, ZIP of Felix XML files |

`/api/<anything else>` and `/jsonapi/<anything>` return 410 `gone` with the message `Memory Serves 3 uses /api/v1/. Update Felix to 3.1 or later.` An unknown path under `/api/v1/` returns 404 `not_found` (JSON), which is what the export rows return until step 08 adds them.

**401 semantics:** any authenticated request whose token is unknown or expired gets 401 `unauthenticated` (fixture `unauthenticated-bad-token`), and so does `POST /login` with bad credentials (`login-bad`). A client that holds credentials logs in again once and retries after a 401 from any path except `/login`.

**Import-failed mode** (C8): while the store is unavailable because a legacy import failed, every `/api/v1/` path except `GET /info` returns 500 `internal` with the message `Memory Serves could not import Memory Serves 2.x data. See the server log.`

**C6. Contract fixtures and vendoring** (produced by 07 and 02; consumed by 10, 11, 12)
- Server: `fixtures/contract/seed.json` (memories, records and users loaded with `Store.bulk_load`; users' passwords given in plain text under `"password"` and hashed at load).
- One file per exchange, `fixtures/contract/<NN>-<name>.json`: `{"name": str, "request": {"method", "path", "headers": {}, "body": object|null}, "response": {"status": int, "body": object|null}}`. The value `"<any>"` in a response matches anything, and is used for tokens and times that change.
  - Required names: `info`, `login-ok`, `login-bad`, `memory-get`, `memory-get-404`, `memories-list`, `records-page`, `record-get`, `record-add-new`, `record-add-existing`, `record-update`, `record-update-404`, `record-update-conflict`, `record-delete`, `record-delete-404`, `search-source`, `search-trans`, `gloss-exact`, `gloss-fuzzy`, `concordance-source`, `concordance-trans`, `forbidden-delete-anon`, `unauthenticated-bad-token`, `old-api-gone`.
  - Exchanges are replayed in file-name order against one fresh server seeded from `seed.json`.
  - The list above is the minimum. Steps may add exchanges (08 adds `export-unknown-format` and `export-tmx-languages-required`), and re-pinning in felix-cat picks them up.
- When serving a fixture, a fake substitutes `"<any>"` with fixed values: tokens `"fake-token"`, times `"2026-01-01T00:00:00Z"`, any other value `""`.
- felix-cat copy: `TestData/memory_serves/v1/contract/*.json`, `TestData/memory_serves/v1/scoring/vectors.json`, and `TestData/memory_serves/v1/PINNED_VERSION.txt`, whose content is the server git tag (first pin: `v3.0.0-api.1`).
- Drift check: `tools/check-memory-serves-fixtures.ps1 [-Repo ginstrom/memory-serves] [-LocalRepo <path>]` compares the copy with the files at that tag and exits 1 if they differ.

**C7. Felix C++ client interfaces** (produced by 11; consumed by 12)
- `common/http_transport.h`:
  - `struct http_request { std::wstring method; std::wstring url; std::vector<std::pair<std::wstring, std::wstring>> headers; std::string body; };` (body is UTF-8)
  - `struct http_response { int status = 0; std::string body; };`
  - `class http_transport { public: virtual ~http_transport() {} virtual http_response send(const http_request &req) = 0; };` It throws `except::CException` on transport failure (unreachable host, timeout). The WinHTTP implementation opens its session with `WINHTTP_ACCESS_TYPE_NO_PROXY` (Memory Serves is a LAN service; passwords and tokens must not pass through a proxy). `update_check.cpp` keeps the automatic proxy.
  - `typedef std::shared_ptr<http_transport> transport_ptr;`
- `common/winhttp_transport.h/.cpp`: `class winhttp_transport : public http_transport`. Timeouts are resolve 5000, connect 5000, send 15000 and receive 15000 ms. HTTP only, no redirects. The WinHTTP RAII handle and `last_error` helpers move to `common/winhttp_handle.h`, shared with `Felix/update_check.cpp`.
- `Felix/memory_serves_client.h/.cpp`, namespace `mem_engine`:
  - `class memory_serves_error : public except::CException` with `int status() const; std::string code() const;`
  - `struct remote_memory_info { long id; wstring name; wstring memtype; long size; wstring creator, created_on, client, notes, source_language, target_language, modified_by, modified_on; };`
  - `struct remote_match { record_pointer record; double score; };`
  - `class memory_serves_client` with:
    - `memory_serves_client(transport_ptr transport, wstring base_url);` (base ends in `/api/v1`)
    - `void check_server();` (`GET /info`; throws `memory_serves_error` code `not_v1` if `api_version != 1` or the response isn't v1 JSON)
    - `void login(wstring user, wstring pass);` (remembers the credentials for one re-login on 401)
    - `size_t max_results() const;` (the server's `max_results` from the last `check_server`; 0 until known. Added 2026-12-05 for F-B: the Search window logs a note when a remote concordance field reaches it)
    - `remote_memory_info get_memory(long id);`
    - `std::vector<remote_match> search(long id, wstring query, double min_score, bool on_trans);`
    - `std::vector<remote_match> gloss(long id, wstring query, double min_score);`
    - `std::vector<record_pointer> concordance(long id, wstring query, bool on_trans);`
    - `record_pointer record_by_id(long id, size_t rid);` (nullptr on 404)
    - `record_pointer add_record(long id, record_pointer rec);` (returns the record with the server id set)
    - `record_pointer update_record(long id, record_pointer rec);` (throws status 404/409)
    - `void delete_record(long id, size_t rid);` (404 is not an error)
  - Records are `record_local` with `set_id(server id)`. JSON goes through Boost.JSON. `boost/json/src.hpp` is compiled in exactly one translation unit, `Felix/boost_json_impl.cpp` (created by step 10, whose C++ scoring-vector test is the first user). Every other file includes only `boost/json.hpp`.
  - `add_by_id(recid, source, trans)` on a remote memory: if `record_by_id` finds it, update source and trans; otherwise add it with a **server-assigned** id. 2.x behaved the same way, because its client dropped `id` before adding.
- `Felix/fake_transport.h` (test only): `class FakeTransport : public http_transport` with:
  - `static std::shared_ptr<FakeTransport> from_fixtures();` loads C6 exchanges from `TestData/memory_serves/v1/contract` via `repo_path` in `common/test_paths.h`. A request matches an exchange when the method and full path match exactly, every key of the fixture's request body is present in the request with a matching value (`"<any>"` matches any value; extra request keys are allowed, as the server ignores unknown fields), and the `Authorization` header agrees: a fixture `Bearer <token>` matches any Bearer header, a literal token matches exactly, and a fixture without `Authorization` matches only a request without one. The first matching exchange in file-name order wins. (Clarified 2026-12-05 in step 11 review: exact body equality can't serve both whole-record sends and the fixtures' partial bodies.)
  - `void script(http_response r);` queues a response. Queued responses are returned first, in order, **before** fixture matching.
  - `void fail_next(wstring message);` (the next send throws `CException`)
  - `std::vector<http_request> requests;`
- `Felix/connection_string.h/.cpp`: `struct connection_target { wstring base_url; long memory_id; };` and `connection_target parse_connection_string(const wstring &conn);`, which throws `except::CException` with the design §5.6.3 message. Accepted forms: `http://h:p/api/v1/memories/<id>[/]`, `http://h:p/api/mems/<id>[/]`, `http://h:p/jsonapi/mems/<id>[/]`, and the same without a scheme. `https://` is rejected.

**C8. Legacy import** (produced by 06; consumed by 05's home banner, 09 and 13)
`memoryserves.legacy_import.run(data_folder: Path, store_path: Path) -> ImportReport | None`:
- Returns None if there's no legacy data.
- Otherwise it writes `store_path.with_suffix(".db.importing")` and renames it on success. On failure it raises `LegacyImportError` and leaves `store_path` absent.
- `ImportReport(source: Literal["data.pk","data.db"], memories: int, glossaries: int, records: int, users: int, imported_at: datetime, anon_site_admin: bool = False)` is stored as the setting `legacy_import_report` = `{"source","memories","glossaries","records","users","imported_at","anon_site_admin"}`.

Search order (maintainer decision 2026-12-04, step 06): on first start, Retry and "Import 2.x data…", the importer looks in the data folder, then `%ProgramData%\MemoryServes\data`, then `%LOCALAPPDATA%\MemoryServes\data` (2.x's fallback); the first folder with 2.x data wins. `import-legacy <folder>` uses only the folder given. Repairs are logged per item plus one summary entry with counts. In import-failed mode, Retry and "Import 2.x data…" are allowed from the server computer itself (loopback address with a local Host header) or a logged-in `site_admin`.

Hook: `memoryserves.app.run_legacy_import_if_needed(data_folder: Path, store_path: Path) -> ImportReport | None`. 05 creates it as a stub that returns None, marked `# STEP 06`, and 06 fills it in.

Import-failed mode: if the hook raises `LegacyImportError`, the app starts without a store. Every web page shows the error with a **Retry import** button (admin), the API behaves as in C5, and `GET /info` still works.

First start = `store_path` absent. The banner text is `Imported {memories} memories, {glossaries} glossaries, {records} records and {users} users from Memory Serves 2.x on {date}. The original files were not changed.` When the kept 2.x permissions give the anon role `site_admin`, the banner adds a warning linking to Users > Permissions, and every page shows a warning to users with `site_admin` until it is fixed; the log and CLI summary use the import-time flag, the home page uses the current privileges (review fix 2026-12-06). The CLI is `memoryserves-cli import-legacy <data_folder> [--db <path>]`.

**C9. Server data folder and release outputs** (produced by 05/09; consumed by 06, 13)
- Data folder: `%ProgramData%\Memory Serves 3\data`; the store is `memoryserves.db` there. 3.x never creates 2.x's `MemoryServes` folders, because 2.1.3 uses `%ProgramData%\MemoryServes` whenever it exists (maintainer decision 2026-12-06; supersedes the `%ProgramData%\MemoryServes` text quoted in step files 05, 06, 09 and 13).
- Logs: `%ProgramData%\Memory Serves 3\logs\memoryserves.log`. Compiled templates: `%LOCALAPPDATA%\Memory Serves 3\templates-<version>`.
- Executables: `memoryserves.exe` (windowed tray app) and `memoryserves-cli.exe` (console: `serve`, `import-legacy`, `reset-admin`, `export`).
- Installer: `packaging\Output\MemoryServes-Setup-<version>.exe` plus `SHA256SUMS.txt` (`<lowercase sha256><two spaces><name>`, LF line endings).

## Requirement coverage

| Req | Steps | Req | Steps |
|---|---|---|---|
| R1 | 01, 03, 05 | R10 | 08 |
| R2 | 07 | R11 | 09, 13 |
| R3 | 07 | R12 | 01 (CI), 09 (release) |
| R4 | 05 | R13 | 12 |
| R5 | 03 | R14 | 11, 12 |
| R6 | 06 | R15 | 12 |
| R7 | 02, 10 | R16 | 11, 12 |
| R8 | 04 | R17 | 12 |
| R9 | 05 | R18 | 10, 11, 12 |

Acceptance criteria:

- A6 (durability): 03.
- A7: 05.
- A8: 07.
- A10: 02 and 10.
- A11: 12.
- A12: 09.
- A1–A5 and A9 (and A2/A3 on real installs): 13. Their automated counterparts are in 06 (import), 08 (export) and 12 (client behavior).

## Completion criteria (whole plan)

- [ ] Every step is `done`, with evidence in its execution record.
- [ ] Server: `python -m pytest` and `ruff check` are green locally and in CI. A local `release.yml` dry run (`workflow_dispatch`) builds the installer.
- [ ] felix-cat: the full `run-test-suites.ps1` run shows 0 failed and **0 skipped remote suites**, and the fixture drift check passes.
- [x] A1–A12 are recorded under `qa-runs/memory-serves-3.0/` (A1c Word deferred; A12 2026-12-06).

## Open questions and blockers

- **Maintainer actions:** OK to install Python 3.12 (step 01) and Python 2.7 or use the VM (step 06); creating `ginstrom/memory-serves` on GitHub and pushing (needed by 10's drift check against GitHub, and by 09/13's CI release; until then 10 uses `-LocalRepo`).
- **A 2.1.3 installer** for the real upgrade test (A2). None is in the archive, and building one needs py2exe on Python 2.7. If the maintainer has `MemoryServes_Setup_2.1.3.exe`, step 13 uses it; otherwise it simulates the install and says so.
- **Q3** (manual links) is assumed yes. Step 13 writes the pages.
- Step 05 decides whether `MemoryImporter.py` is dropped or ported (design §5.1).

## For implementers

When you start or finish a step, update its **Status** and commits in the table above. Put evidence, deviations and blockers in your task file's **Execution record**. Put anything that grows across steps (benchmarks, test counts, review notes) in [log.md](log.md). Keep this index short.
