# Step 07: JSON API v1, 410 for old paths, spec and contract fixtures

Plan: [index.md](index.md) · Design: [../../designs/memory-serves-rescue.md](../../designs/memory-serves-rescue.md) (§5.3, §5.4, §4.3, §4.4) · Repo: server (`..\memory-serves`)

## 1. Objective

Serve the JSON API v1 at `/api/v1/` from `src/memoryserves/api_v1.py`, exactly as contract C5 says, except for the two export endpoints, which step 08 adds. Old API paths return 410. Write the spec as `docs/api/v1.md`, plus contract fixtures (`fixtures/contract/*.json`) and a replay test that proves the server produces them. When this step is done, tag the server repo locally as `v3.0.0-api.1`. That's the fixture set felix-cat pins in step 10.

## 2. Requirements and context

- **R2.** The server serves API v1 at `/api/v1/`. Bodies are UTF-8 JSON, and nothing is pickled.
- **R3.** The old `/api/...` (pickle) and `/jsonapi/...` endpoints are removed. Requests to them return HTTP 410 with a JSON error naming the v1 base URL.
- **Acceptance A8.** `GET /api/mems/1/` returns 410 with a JSON body pointing to `/api/v1/`.
- **Contract first (design quality constraint).** `docs/api/v1.md` is the source of truth. felix-cat holds a pinned copy of the spec and fixtures, so any later API change starts with the spec.
- **Lookup speed target (design).** Server-side p95 for one `search` over a 100,000-record memory on an ordinary office PC is under 300 ms. Measure it here and record the result in [log.md](log.md).
- **Behavior carried from 2.1.3 `api.py`:**
  - `add` is an upsert on the record key.
  - Results are capped at `max_results` = 20.
  - Gloss with `min_score` 1.0 means the normalized source is a substring of the normalized query.
  - When a record's ID isn't found, `update` returns 404. The client then adds the record (design §4.4); the server no longer adds it itself.
- **Edge cases (design §4.4):**
  - Queries travel only in JSON bodies, never in the URL.
  - `POST` to an existing key returns 200 with the existing ID; a new record returns 201.
  - Tokens live in memory only, so after a restart a stale token returns 401.

### Contract C5. JSON API v1 (copied from the index, unchanged; produced here except the export rows, which step 08 produces)

Base `http://<host>:<port>/api/v1`; the default port is 8765. Requests and responses use `application/json; charset=utf-8`. The optional header is `Authorization: Bearer <token>`; without it the caller is `anon`. Times are ISO 8601 UTC with `Z` (`2026-11-30T08:00:00Z`). Clients ignore unknown response fields; the server ignores unknown request fields.
Errors: `{"error":{"code":"<code>","message":"<text>"}}`, with 400 `bad_request`, 401 `unauthenticated`, 403 `forbidden`, 404 `not_found`, 409 `conflict` or `languages_required`, 410 `gone`, 500 `internal`. Never HTML.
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
| `GET /memories/{id}/export?format=felix\|tmx` | tm_read | – | attachment · 409 `languages_required` (TMX without language codes) |
| `GET /export/all.zip` | site_admin | – | attachment, ZIP of Felix XML files |

`/api/<anything else>` and `/jsonapi/<anything>` return 410 `gone` with the message `Memory Serves 3 uses /api/v1/. Update Felix to 3.1 or later.` An unknown path under `/api/v1/` returns 404 `not_found` (JSON), which is what the export rows return until step 08 adds them.

**401 semantics:** any authenticated request whose token is unknown or expired gets 401 `unauthenticated` (fixture `unauthenticated-bad-token`), and so does `POST /login` with bad credentials (`login-bad`). A client that holds credentials logs in again once and retries after a 401 from any path except `/login`.

**Import-failed mode** (C8): while the store is unavailable because a legacy import failed, every `/api/v1/` path except `GET /info` returns 500 `internal` with the message `Memory Serves could not import Memory Serves 2.x data. See the server log.`

**This step leaves out the last two rows** (`/export`); per C5 they return 404 until step 08 adds them. Document them in `docs/api/v1.md` now, marked "added in step 08", so the spec is complete.

**Import-failed mode** is implemented by step 06 as an app-level check, and 06 runs in parallel with this step. Route every `/api/v1/` handler except `GET /info` through one entry point (a CherryPy tool or a dispatcher wrapper), so 06's check plugs in at one place. Whichever of 06 and 07 lands second wires it in and adds the HTTP test.

### Contract C6. Contract fixtures and vendoring (copied unchanged; the server half is produced here, scoring vectors by step 02)

- Server: `fixtures/contract/seed.json` (memories, records and users loaded with `Store.bulk_load`; users' passwords given in plain text under `"password"` and hashed at load).
- One file per exchange, `fixtures/contract/<NN>-<name>.json`: `{"name": str, "request": {"method", "path", "headers": {}, "body": object|null}, "response": {"status": int, "body": object|null}}`. The value `"<any>"` in a response matches anything, and is used for tokens and times that change.
  - Required names: `info`, `login-ok`, `login-bad`, `memory-get`, `memory-get-404`, `memories-list`, `records-page`, `record-get`, `record-add-new`, `record-add-existing`, `record-update`, `record-update-404`, `record-update-conflict`, `record-delete`, `record-delete-404`, `search-source`, `search-trans`, `gloss-exact`, `gloss-fuzzy`, `concordance-source`, `concordance-trans`, `forbidden-delete-anon`, `unauthenticated-bad-token`, `old-api-gone`.
  - Exchanges are replayed in file-name order against one fresh server seeded from `seed.json`.
  - The list above is the minimum. Steps may add exchanges (08 adds `export-unknown-format` and `export-tmx-languages-required`), and re-pinning in felix-cat picks them up.
- When serving a fixture, a fake substitutes `"<any>"` with fixed values: tokens `"fake-token"`, times `"2026-01-01T00:00:00Z"`, any other value `""`.
- felix-cat copy: `TestData/memory_serves/v1/contract/*.json`, `TestData/memory_serves/v1/scoring/vectors.json`, and `TestData/memory_serves/v1/PINNED_VERSION.txt`, whose content is the server git tag (first pin: `v3.0.0-api.1`).
- Drift check: `tools/check-memory-serves-fixtures.ps1 [-Repo ginstrom/memory-serves] [-LocalRepo <path>]` compares the copy with the files at that tag and exits 1 if they differ.

This step produces only the server-side files and the tag. The felix-cat copy and the drift check belong to step 10.

## 3. Dependencies and prerequisites

These must already exist. Check that they do before starting, and if one is missing, record it as a blocker instead of building it here.

- **Steps 01/03/05 (C1 layout and tooling).** Package `memoryserves` under `src/`; `tests/conftest.py` has the `store` fixture (an empty Store in `tmp_path`, added by 03) and the `app_client` fixture (the CherryPy app mounted in-process against that store, with a `.login(username, password)` helper, added by 05); `fixtures/contract/` and `docs/api/` exist; `requirements*.txt`; `ci.yml` runs pytest and ruff.
- **Step 02 (C3 matching).** `memoryserves.matching`, from the index:
  - `normalize(text: str, *, case: bool, width: bool, hira: bool) -> str`: strips tags first (as Felix's `strip_tags`), then the same transforms in the same order as `CmpMaker::normalize` (`Felix/segment.h`). Note that `hira` folds **hiragana to katakana** (`str::normalize_hiragana_to_katakana`), and `width` follows `str::normalize_width` exactly, quirks included. The code is the spec, not the design's prose.
  - `score(a: str, b: str, min_score: float = 0.0) -> float`: exactly `Distance::edist_score` (`common/distance.cpp:254`) on already-normalized strings, with lengths in UTF-16 code units.
  - `subscore(entry: str, query: str, min_score: float) -> float`: exactly `Distance::subdist_score(entry, query)` (`common/distance.cpp:316`), the approximate-substring (Sellers) score Felix uses for glossary lookups. It's 1.0 when `entry` is a substring of `query`.
- **Step 03 (C2 Store).** The `memoryserves.model` dataclasses `Memory`, `Record`, `User`, `LogEntry` (aware UTC datetimes), and `memoryserves.store.Store` with:
  - `get_memory`, `list_memories`, `create_memory`, `update_memory` (raises `NotFound`), `delete_memory`, `memory_size`
  - `get_record`, `list_records(memory_id, offset, limit)` (ordered by id), `upsert_record(memory_id, fields) -> (Record, created: bool)`, `update_record` (raises `NotFound` / `KeyConflict`), `delete_record -> bool`
  - `match_entries(memory_id) -> Sequence[(record_id, source_cmp, trans_cmp)]`
  - `get_setting(key, default)`, with keys `normalize_case`, `normalize_width`, `normalize_hira`, `one_trans_per_source`, `privileges`
  - `bulk_load(memories, records, users, settings, log)` (empty store only; keeps ids)
  - Exceptions `NotFound` and `KeyConflict`. Every mutating method commits before returning.
- **Step 04 (C4 auth).** `memoryserves.auth`:
  - `PRIVILEGES`, `ROLES`, `default_privileges()`
  - `hash_password`, `verify_password(pw, stored) -> (ok, needs_rehash)`
  - `TokenStore(store, ttl: timedelta = timedelta(hours=12), clock=time.monotonic)` (in memory, thread-safe, sliding expiry; `lookup` re-reads the user from `store`, so a deleted or demoted user takes effect at once): `issue(user) -> str` (`secrets.token_urlsafe(32)`), `lookup(token) -> User | None`, `revoke(token)`
  - `role_for(user | None) -> str`, `has_priv(role, priv, privileges)`
  - `attribute_user(request_user, remote_ip, store) -> str`
  - Errors `Unauthenticated` and `Forbidden(priv)`
- **Step 05 (web app).** `src/memoryserves/app.py` builds the CherryPy app and mounts the web UI at `/`. This step mounts `api_v1` and the 410 handlers in that same app. Web-UI CSRF and session cookies must **not** apply under `/api/`: API auth is bearer tokens only.

**Environment.** Python 3.12 with `requirements-dev.txt` installed. Python isn't installed on this machine; if it's still missing, stop and ask the maintainer (see shared constraints).

**Inputs from 2.1.3 for reference only:** `legacy/MemoryServes/api.py`, `jsonapi.py`, `permissions.py`, `test/test_api.py`, `test/test_jsonapi.py`. Port the behaviors those tests check, but not the pickle encoding or the command-dict handshake (`mems/<id>`).

## 4. Scope and implementation guidance

**Files (proposed paths per C1):**

- `src/memoryserves/api_v1.py` (new)
- `src/memoryserves/app.py` (mount only)
- `docs/api/v1.md` (new)
- `fixtures/contract/seed.json` and `fixtures/contract/NN-*.json` (new)
- `tests/test_api_v1.py`, `tests/test_contract_replay.py`, `tests/bench_search.py` (new; the benchmark is excluded from the default run, e.g. a `bench` marker deselected in `pyproject.toml`)

Delete what remains of the 2.1.3 `api.py`/`jsonapi.py` port from `src/`, if steps 03/05 brought any over. Leave the originals under `legacy/` alone.

**Routing and dispatch:**

- Use a CherryPy `MethodDispatcher` or `RoutesDispatcher` for `/api/v1` (implementer's choice), so the paths and methods are exactly as in C5. Return 405 as a JSON `bad_request` error for a wrong method on a known path.
- Install a JSON error handler for everything under `/api/` (`error_page.default` plus `request.error_response`), so uncaught exceptions return 500 `internal` JSON and never CherryPy's HTML page. Log the traceback server-side and keep it out of the response.
- Map exceptions to statuses:
  - `auth.Unauthenticated` → 401
  - `auth.Forbidden(priv)` → 403, with a message naming the privilege
  - `store.NotFound` → 404
  - `store.KeyConflict` → 409 `conflict`
  - a JSON parse failure or wrong field type → 400 `bad_request`
- `/api/<anything not v1>` and `/jsonapi/<anything>` (every method) return 410 `gone` with exactly the C5 message.

**Auth:**

- Read `Authorization: Bearer <token>` and look it up with `TokenStore.lookup`. An unknown or expired token is **401** (`unauthenticated-bad-token`); it is not silently downgraded to anon. No header means `anon`.
- Check privileges with `has_priv(role_for(user), priv, store.get_setting("privileges", default_privileges()))`.
- `POST /login` uses `verify_password`. On `needs_rehash`, store `hash_password(pw)` (MD5 upgrade, R8). A bad user and a bad password give the same 401 message, so the response doesn't reveal which usernames exist.
- `POST /logout` revokes the token and returns 204.

**Bodies and the Record shape:**

- Accept only JSON. Read UTF-8 strictly and reject invalid UTF-8 with 400.
- Convert Store dataclasses to the C5 field order and names. Datetimes are formatted as `YYYY-MM-DDTHH:MM:SSZ` (UTC, no fractional seconds). `None` becomes `null`.
- `reliability` is clamped or validated to 0–9; out of range is 400.
- `created_by` and `modified_by`: when the request omits them, fill them in with `attribute_user(user, request.remote.ip, store)`.

**Records:**

- `POST …/records` checks `rec_create`. If `upsert_record` reports that an existing key was updated, it also needs `rec_update`; return 403 if the caller lacks it, and leave the record unchanged. Status 201 for a new record, 200 for an existing one.
- `PUT …/records/{rid}` returns 404 when the record is missing. Never fall back to an add.
- `DELETE …/records/{rid}` returns 404 when missing.

**Search, gloss and concordance:**

- Use `store.match_entries(id)` with the query normalized by `matching.normalize`, using the current settings flags.
- `search`:
  - `field: "source"` compares `source_cmp`; `"trans"` compares `trans_cmp`.
  - Keep entries with `score(query_cmp, cmp, min_score) >= min_score`. Sort by score descending, then id ascending, and take the first 20.
  - Load those rows from the store and attach `"score"` rounded to 6 decimals.
  - `min_score` must be between 0 and 1; otherwise 400.
- `gloss`:
  - With `min_score == 1.0`, a record matches when its `source_cmp` is a substring of the query's normalized form, and its score is 1.0.
  - Otherwise use `subscore(source_cmp, query_cmp, min_score) >= min_score`.
  - Sort by normalized source length descending (ties by id ascending) and take the first 20.
- `concordance`: a substring test of `query_cmp` in `source_cmp` or `trans_cmp`, ordered by id ascending, first 20, with no `score` field.
- An empty `query` returns an empty list with status 200.

**Pages:** `page` defaults to 1, and `page_size` defaults to 100 with a maximum of 500. Out-of-range values are 400. `total` is `memory_size(id)`. A page past the end returns 200 with an empty list.

**Fixtures:**

- `seed.json` holds:
  - one memory (`memtype` `m`) with about 10 records, including Japanese full-width/katakana text and a record with `<b>` markup
  - one glossary (`g`) with about 5 entries
  - users `admin` (admin) and `translator` (user) with plain-text passwords
  - the `privileges` setting at `default_privileges()`
- Number the exchange files `01-info.json` … `24-old-api-gone.json`, in an order whose sequential replay is consistent. Writes come before the reads that depend on them, and `login-ok` comes before any authenticated call. Authenticated exchanges use `"Authorization": "Bearer <token>"`; the replay test substitutes the token captured from `login-ok`.
- Use `"<any>"` only for tokens and server-generated times.
- `forbidden-delete-anon` is anonymous `DELETE` of a record → 403.
- `old-api-gone` is `GET /api/mems/1/` → 410 (A8).

**Replay test.** `tests/test_contract_replay.py` starts one fresh in-process server seeded from `seed.json` and replays each file in name order. It asserts status equality and deep JSON equality, with `"<any>"` as a wildcard at any depth. It also asserts that every `Content-Type` under `/api/` starts with `application/json`, and that the 24 required names are all present.

**`docs/api/v1.md`:**

- C5 in full, as the canonical prose spec: transport, auth, error codes, objects, each endpoint with an example request and response taken from the fixtures, the 410 rule, the compatibility rules (ignore unknown fields), and the note that tokens don't survive a restart (the client re-logs in once on 401).
- The export rows, marked "added in step 08".

**Exclusions:**

- The export endpoints (step 08).
- Web UI pages.
- The felix-cat copy and drift check (step 10).
- Any change to C5's shapes. If the design or the index looks wrong, record it in the execution record and in [log.md](log.md) instead of changing the contract here.

**Shared constraints that apply:**

- **No pushing, remote tags, releases or repo creation.** The `v3.0.0-api.1` tag is **local only**. Commits carry no AI attribution lines, and the commit message starts `[MS-07]`.
- **Tests first.** Write the failing test before each behavior, including the 410 handler and the JSON-only error pages. The only test harness is the shared `app_client` fixture (C1); don't add a second one.
- **Hermetic tests:** `tmp_path` data folders, ephemeral ports, and nothing beyond loopback.
- Long runs go in the background or under a generous timeout.

## 5. Verification

- `python -m pytest` (from the server repo root) is all green, including:
  - `tests/test_api_v1.py`, one test per row of C5 (except export) and per error code. It covers:
    - the bad-token 401
    - the anon 403 naming the privilege
    - upsert 201/200, plus a 403 when the caller has `rec_create` but not `rec_update` on an existing key
    - PUT 404 and 409
    - page bounds
    - search ordering and ties
    - gloss exact and fuzzy
    - Japanese normalization with the flags on and off
    - the 20-result cap
    - the MD5 → scrypt rehash on login
    - 500 returning JSON for an injected exception
  - `tests/test_contract_replay.py` passing over all 24 exchanges
- The ported 2.x behaviors from `legacy/MemoryServes/test/test_api.py` and `test_jsonapi.py` are each mapped either to a v1 test or to "dropped (pickle/command-dict)". The mapping goes in the execution record.
- `ruff check` is clean.
- Manual check: run the server locally (`memoryserves-cli serve`), then confirm both of these:
  - `Invoke-WebRequest http://127.0.0.1:8765/api/mems/1/ -SkipHttpErrorCheck` returns status 410 with a JSON body containing `/api/v1/` (A8).
  - `Invoke-RestMethod http://127.0.0.1:8765/api/v1/info` returns `api_version` 1.

  (Use `-SkipHttpErrorCheck` only under `pwsh`; under Windows PowerShell 5.1, catch the WebException and read its response.)
- Benchmark: `python -m pytest -m bench tests/bench_search.py` builds a 100,000-record memory of realistic sentence lengths in `tmp_path` and times 50 searches at `min_score` 0.7. Record p50/p95 and the machine in [log.md](log.md). If p95 ≥ 300 ms, add the length-bucket prefilter (design §8 risks) and re-measure. If it still misses, record it as a deviation rather than blocking.

## 6. Completion criteria

- [ ] `api_v1.py` serves every non-export C5 row with exactly the C5 shapes. Old paths return 410 with the exact message. No HTML under `/api/`.
- [ ] `docs/api/v1.md` written, with the export rows marked "added in step 08".
- [ ] `fixtures/contract/seed.json` and all 24 named exchanges committed. The replay test is green.
- [ ] The full pytest run is green, ruff is clean, and the manual 410 and info checks are recorded.
- [ ] The benchmark result is in [log.md](log.md).
- [ ] The commit is made and the local tag `v3.0.0-api.1` is on it (not pushed). The hash and tag are recorded in the index's step table, with status `done`.
- [ ] Handoff: the execution record names the tag and the fixture file list, for step 10 to vendor.

## Execution record
