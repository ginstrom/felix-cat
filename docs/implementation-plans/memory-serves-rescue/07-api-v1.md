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

### Engineer run 1 (2026-12-04)

Worktree `memory-serves-07`, branch `ms-07-api-v1` from `dc64df0`, own `.venv` (Python 3.12.10, `requirements-dev.txt` + editable install). Step 06 ran in parallel; nothing of 06 is in this branch. Per the brief, `index.md` and `log.md` are not edited (the orchestrator owns them during the parallel run): the benchmark figures that the task file sends to `log.md` are here instead, and the index status/tag line is the orchestrator's.

**Commits (memory-serves, on `dc64df0`):**

| Commit | Subject |
|---|---|
| `a722efa` | Build a memory's match cache outside the cache lock, so writers don't wait for it |
| `1f15982` | lookup.py: search, gloss and concordance with exact prefilters |
| `e45c33e` | auth.authenticate for web and API logins; upsert_record allow_update and new_defaults |
| `be6d81e` | JSON API v1 at /api/v1 per C5; 410 for /api/* and /jsonapi/* |
| `8d8d454` | Contract fixtures (seed + 24 exchanges) and the replay test (C6) |
| `8085f34` | Search benchmark; gloss q-gram filter; tighter Sellers loop |
| `b4065ca` | docs/api/v1.md: the API v1 spec, with examples from the contract fixtures |

**Not done here: the local tag `v3.0.0-api.1`.** The brief says the orchestrator lands the branch (06 and 07 each register a mount in `app.py`, and the second to land rebases), so a tag made now would sit on a commit that won't be on `main`. Tag the landed commit; the fixture set is unaffected by the rebase.

**What now works.**

- `src/memoryserves/api_v1.py`: every non-export C5 row, mounted at `/api` (and `GoneRoot` at `/jsonapi`) by `app.mount_routes`. One entry point, `dispatch`, for every v1 route (routing table `ROUTES`, bearer auth, import-failed check, exception mapping). Unknown v1 path → JSON 404; wrong method → 405 with code `bad_request` and an `Allow` header; `/api/<not v1>` and `/jsonapi/<anything>`, any method → 410 with the exact C5 message. `error_page.default` and `request.error_response` are JSON under both mounts, so errors CherryPy raises itself are JSON too; tracebacks go to the log only. The API app has no sessions, cookies, CSRF or trailing-slash redirects.
- `src/memoryserves/lookup.py`: search, gloss and concordance over the match cache (see carried items 1-2).
- `docs/api/v1.md`: C5 in full, with examples taken from the fixtures, the 410 and import-failed rules, compatibility rules, token lifetime and the re-login-once rule; the export rows marked "added in step 08".
- `fixtures/contract/seed.json` and the 24 exchanges; `tests/test_contract_replay.py`.

**Carried items.**

1. *Gloss prefilter (step 02: subscore 7.8 s per 100k terms).* `lookup.gloss` walks the length groups longest first and stops once 20 are found; within a group it skips entries longer than the query by more than the edit budget `k`, entries none of whose `k+1` pieces occur in the query (pigeonhole), and entries with fewer than `L-1-2k` bigrams in the query (q-gram lemma), before running `subscore`. All three filters are exact. `_sellers` lost a `min()` and a bound-method lookup per character (same algorithm). Measured below.
2. *Search length-bucket prefilter (step 03: p95 1.37 s).* The match cache keeps each field's cmp strings grouped by UTF-16 length (`Store.match_buckets`, updated incrementally with the cache, with per-bucket cached snapshots). `lookup.search` skips groups that `edist_score`'s own length bound rules out and scores each remaining group in one `rapidfuzz.process.extract` batch with that group's `maxdiff` cutoff; the score of a distance within the cutoff is `matching`'s formula. Text with supplementary-plane characters goes through `matching.score`/`subscore` directly (Python counts them as one character, Felix as two).
3. *First `match_entries` build held `_cache_lock`.* Builds now read and normalize without the lock. A build registers before its SELECT; writers committed during it queue their cache update on the build (in commit order), and the builder applies the queue when it installs the cache. Concurrent readers of the same memory wait for the one build; readers of other memories and all writers don't wait. A build is discarded when its memory is deleted or the normalization changes (`rebuild_match_cache`), and the caller rebuilds.
4. *Login timing.* `auth.authenticate(store, name, password)` (new, extra to C4) holds the rule for both front ends: one scrypt check on every path (`auth.dummy_hash()` for unknown names and `md5$` hashes). The web login (`web/admin.py`) now calls it instead of its own copy; `POST /login` uses it. Wrong password and unknown name give the same 401 body.
5. *Rehash on API login.* Same function: a match with an `md5$` (or old-parameter scrypt) hash is rehashed and stored before the token is issued.

Also: no SQL filter on `source`/`trans` was added (lookups use the match cache; key checks go through `_find_key`, which already uses `_enc`). Tokens stay bound to the user id (unchanged `TokenStore`).

**Extras to C2/C4 (additive, no contract change).** `Store.upsert_record(..., allow_update=True, new_defaults=None)`: `allow_update=False` raises `KeyConflict` for an existing key inside the write transaction (used for "rec_create without rec_update → 403, record unchanged", race-free); `new_defaults` fills `created_by` only for a new record, so an upsert over an existing key keeps its creator. `Store.match_buckets(memory_id, field)`, `Store.normalize(text)`, `store.utf16_len`. `auth.authenticate`, `auth.dummy_hash`. `app_client.request(..., json_body=bytes)` in `tests/conftest.py` (the shared harness; no second one).

**Tests (red → green).**

- Cache build: `tests/test_match_cache.py` (5). Red #146 at `dc64df0`+changes: 4 failed (a write to the memory being built didn't finish in 5 s; writes during a build blocked the main thread until the build gave up; delete/settings-change cases), 1 passed (concurrent readers share one build: normal behavior). Green #147 (with test_store, test_store_2x_api, test_search: 118 passed).
- Lookups: `tests/test_lookup.py` (28): each lookup equals a brute-force scan from C5 + `matching` over random English/Japanese/full-width/markup/surrogate-pair/lone-surrogate data at several `min_score`s and both fields, also after a batch of writes; plus ordering, the cap, empty queries, UTF-16 lengths. Red: collection ImportError (module absent). Green #148. Mutation checks: weakening the pieces count, the search length bound and the early exit each made a test fail; the gloss length bound `>` → `>=` survived, so `test_gloss_keeps_an_entry_longer_than_the_query_by_exactly_the_edit_budget` was added (fails on the mutant, passes on the code); dropping the `+1` in `_max_edits`' starting point survives because it only guards float rounding (equivalent mutant). Q-gram bound `2k` → `k` fails a gloss test.
- `auth.authenticate` and the upsert options: 2 tests in `test_auth.py`, 2 in `test_store.py`; red with the source changes stashed (AttributeError / TypeError), green after.
- API: `tests/test_api_v1.py` (127). Red: collection ImportError (#149). First green run #150: 5 failed — `/api` with no slash got CherryPy's trailing-slash redirect (fixed: `tools.trailing_slash.on: False`), and my test expected 2.x's 0.75 for "ham" vs "spam" where Felix's score is 0.5 (2 edits of 4; test corrected, as `matching` is the spec). The JSON error-page tests and the `/api` 410 tests were each seen failing with their config line removed.
- Replay: `tests/test_contract_replay.py` (27: required names, file shape, matcher, replay). Red: fixtures absent (FileNotFoundError, missing names). Green after the fixtures; changing one fixture score by 1e-6 makes it fail.

**Verification.**

- Full suite #161 at `b4065ca`: **1346 passed, 156 skipped** (baseline #139 at `dc64df0`: 1155 passed, 268 skipped; the skipped count fell by the 2.x API tests removed, below). `ruff check` #164: clean.
- Manual (Windows PowerShell 5.1, `memoryserves-cli serve --host 127.0.0.1 --port 8765` on a temp data folder): `Invoke-WebRequest http://127.0.0.1:8765/api/mems/1/` → WebException with status **410**, `Content-Type: application/json; charset=utf-8`; the body (read with curl) is `{"error": {"code": "gone", "message": "Memory Serves 3 uses /api/v1/. Update Felix to 3.1 or later."}}` (A8). `Invoke-RestMethod http://127.0.0.1:8765/api/v1/info` → `api_version` **1**. Also `POST /jsonapi/mems/1/` → 410, `GET /api/v1/memories/1/export?format=tmx` → 404 (until step 08), no `Set-Cookie` on `/api/v1/info`. Server stopped afterwards.

**Measurements** (Windows 11, Intel64 Family 6 Model 158, Python 3.12.10; step 06's engineer was running tests on the same machine, so expect noise; data: step 03's 100,000 generated records, seed 3).

| What | Before | After | Run |
|---|---|---|---|
| search at 0.7, 50 queries (half existing sources, half with 1-4 edits) | full `matching.score` scan: p50 692 ms, **p95 1,351 ms** | `lookup.search`: p50 36 ms, **p95 63 ms**; whole `POST …/search` in-process: p50 38 ms, **p95 72 ms** | #153 |
| same, second run | p50 795 ms, p95 1,464 ms | p50 41 ms, p95 67 ms; API p95 72 ms | #157 |
| gloss, 100,000 two-word terms, 108-char query | full `subscore` scan (3 queries): p50 10.5 s (#153), 11.1 s (#157) | at 0.7: p50 297 ms, **p95 835 ms** (#157; 445/1,023 ms before the q-gram filter, #153); at 1.0: p50 15 ms, p95 23 ms | #153, #157 |
| an `upsert_record` started 0.2 s into the first 100,000-record build | `dc64df0`: 5,452 / 6,153 / 5,981 ms (it waited for the whole 5.7-6.4 s build) | 35 / 7.8 / 7.8 ms (build 6.2-6.5 s) | script below |

All *after* search results equalled the *before* scan for the same 50 queries, and the 3 gloss queries likewise (asserted in the benchmark). The search target (p95 < 300 ms) is met, both for the lookup and through the API. Gloss has no target; its synthetic terms (400 word pairs × 1000 numbers) are near-duplicates of each other, so about 2,500 entries per query reach `subscore` and about 150 of them match: real glossaries should do better. The writer measurement ran `writer_during_build.py` (scratch script: 3 trials of "rebuild cache, start `match_entries` on a thread, sleep 0.2 s, time one upsert") once against `git archive dc64df0 src` and once against this branch; the benchmark's own line for it is "13.1 ms" (#157). Repeat with `python -m pytest -m bench tests/bench_search.py -s`.

**2.x API tests mapped** (`tests/legacy/server/test_api.py`, `test_jsonapi.py`, `test_permissions.TestRequiresPriv`, and step 03's deferred `test_glossary.py`; the legacy files, with their helpers `apitest_base.py` and `usertests.py`, were deleted, as step 05 did for the tests it replaced):

| 2.x | v1 |
|---|---|
| `TestRec2D`, `TestEncodeDict` (datetime encoding) | `test_list_memories` / `test_records_page` (C5 field order, `Z` times) |
| `TestGetInfo`, `TestApi.test_info` | `test_get_memory_and_404`, `test_info` |
| `TestAddMem`, `TestDelMem` | `test_create_memory`, `test_delete_memory` |
| `TestAdd` (one, two, dup, simple twice, added records, mem doesn't exist) | `test_add_record_new_then_existing_key`, `test_add_record_to_a_missing_memory_is_404` |
| `TestRecordById` (simple, wrong memory, wrong recid, add with no source/trans) | `test_get_record`, `test_add_record_bad_fields_are_400` |
| `TestUpdate` (simple, j, j_unicode, other values, bad memid, no mem) | `test_update_record`, `test_update_missing_record_is_404_and_adds_nothing` |
| `TestUpdate.test_nonexistent` (2.x added the record) | changed by C5: 404, never an add — `test_update_missing_record_is_404_and_adds_nothing` |
| `TestUpdate.test_to_dup` (2.x merged) | changed by C5: 409 — `test_update_record_to_an_existing_key_is_409` |
| `TestUpdate.test_reliability_then_find` | `test_search_sees_new_records_and_updated_values` |
| `TestDelete` | `test_delete_record` |
| `TestSearch` (13) | `test_search_source_and_trans`, `…_min_score` (75 → 0, 50 → 2 hits), `…_japanese_…`, `…_orders_by_score_then_id_…`, `…_of_a_missing_memory_is_404`, `…_empty_query_…`; dashes/twice covered by the brute-force equivalence tests. `test_search_ham`: Felix's score is 0.5, not 2.x's |
| `TestRSearch` (7) | `field: "trans"` in `test_search_source_and_trans`, `test_search_equals_a_full_scan[trans]` |
| `TestConcordance` (6), `TestRConcordance` (3) | `test_concordance`, `test_concordance_first_20_by_id`, `…_of_a_missing_memory_is_404` |
| `test_glossary.py` (11) | `test_gloss_exact`, `test_gloss_fuzzy`, `test_gloss_caps_at_20_longest_first`; `TestGlossStuff` sort key (tags stripped, longest first): `test_gloss_orders_longest_source_first_then_id` |
| `TestGetUser` (ip attribution) | `test_add_record_attributes_anon_by_ip` |
| `TestLogin.test_user_does_not_exist` | `test_bad_login_is_401_with_one_message` |
| `TestRequiresPriv` (16) | `test_each_route_checks_its_privilege` (13 routes), `test_admin_has_what_anon_lacks` |
| `TestMemSearch` (`source:`/`trans:` filter terms) | dropped: no C5 endpoint (the web UI's search covers it) |
| `TestApi.test_mems*`, `test_commands` (command dict), `test_synch_prefs_and_mem_*` | dropped (pickle/command-dict; the cache already replaced the sync in step 03) |

**Deviations.**

1. Routing is a regex table inside one `default` handler, not `MethodDispatcher`/`RoutesDispatcher`. Same paths and methods; it gives the single entry point the import-failed check needs.
2. Benchmark figures are here, not in `log.md` (brief: don't edit `index.md`/`log.md` during the parallel run). The orchestrator may copy them.
3. No `v3.0.0-api.1` tag yet (see above).
4. `/api/v1/` paths may end in one `/` (Felix 2.x's habit); documented.

**Assumptions** (recorded in `docs/api/v1.md`).

- Exchange `request.path` is the full path from the server root (`/api/v1/...`), with the query string.
- `search` and `gloss` need `min_score`; `field` defaults to `"source"`. `POST /memories` defaults `creator` and `modified_by` to the caller; `PATCH` defaults `modified_by`.
- An `Authorization` header that isn't `Bearer <token>` is 401 (not anon). `POST /logout` without a valid token is 401.
- Bodies over 16 MiB are 400 (C5 has no 413). Responses with lone surrogates fall back to `\u` escapes (still valid JSON).
- Errors in import-failed mode come from `state.store is None` here.

**Step 06 coordination (orchestrator note).** (1) The import-failed check sits at one marked point, `api_v1.dispatch` (`STEP 06 HOOK` comment), already returning C5's 500 `internal` with the C8 message for every v1 path but `GET /info` (`test_import_failed_mode`). Whichever lands second makes that line call 06's `app.import_failed_api_error()` (or enables `tools.ms_import_failed` in `api_v1.api_config`), keeping the API's 500 JSON body rather than the web pages' 503, and unskips 06's waiting HTTP test. (2) `ApiRoot` keeps only the `AppState`; `state.store` and `state.tokens` are read per request (`test_the_api_reads_the_store_and_tokens_per_request` swaps both at runtime). (3) `/api` and `/jsonapi` are mounted in `app.mount_routes`; 06's skipped test can target them once rebased.

**Hand-off.**

- Step 10 vendors `fixtures/contract/seed.json` and `01-info.json`, `02-login-bad.json`, `03-login-ok.json`, `04-memories-list.json`, `05-memory-get.json`, `06-memory-get-404.json`, `07-records-page.json`, `08-record-get.json`, `09-record-add-new.json`, `10-record-add-existing.json`, `11-record-update.json`, `12-record-update-404.json`, `13-record-update-conflict.json`, `14-record-delete.json`, `15-record-delete-404.json`, `16-search-source.json`, `17-search-trans.json`, `18-gloss-exact.json`, `19-gloss-fuzzy.json`, `20-concordance-source.json`, `21-concordance-trans.json`, `22-forbidden-delete-anon.json`, `23-unauthenticated-bad-token.json`, `24-old-api-gone.json`, at tag `v3.0.0-api.1` once the orchestrator makes it. Exchanges with `"Authorization": "Bearer <token>"` expect the token from `login-ok`; `"<any>"` appears only in `token` and in record time fields. The fake matches requests on method + full path (with query string) + body, as steps 11/12 say; headers are not compared, so every exchange has a distinct (method, path, body), which `test_no_two_exchanges_share_a_request` enforces (`15-record-delete-404` deletes record 999, which never existed; `23-unauthenticated-bad-token` reads `/api/v1/memories/2`, a path no other exchange uses). Within that rule, the token in the header can't select an exchange, so the fake's 401 for `unauthenticated-bad-token` comes from the path alone.
- Step 08: the export rows return 404 now; add them to `ROUTES` in `api_v1.py` and their exchanges as `25-…`. `fixtures/contract` numbering leaves room.
- Step 11/12 (client): 405 comes back as `bad_request`; record text can hold lone surrogates, sent as `\ud800` escapes.

**Outside scope, noticed.** `ruff format --check` would reformat 36 files repo-wide (CI runs only `ruff check`). The benchmark synthetic glossary is adversarial for fuzzy gloss; a sample of a real glossary would give a more useful figure.

### Review round 1 (2026-12-04)

Reviewer (opus) at `b4065ca`: changes needed; 1 blocking, 6 non-blocking findings. All fixed except N5, which the orchestrator asked to document only.

| Finding | Commit | Red | Green |
|---|---|---|---|
| **B1** `14-record-delete`/`15-record-delete-404` had the same request, and `05-memory-get`/`23-unauthenticated-bad-token` differed only by header; FakeTransport matches method + path + body. 15 now deletes record 999 (never existed); 23 reads `/api/v1/memories/2` (no other exchange uses it). New `test_no_two_exchanges_share_a_request`. Hand-off sentence above corrected; the matching rule and steps 11/12 unchanged. | `78bd6a2` | #190 (15 same as 14) | #191 (28 passed) |
| **N1** deeply nested JSON (RecursionError) and `ref_count` ≥ 2^63 (OverflowError in SQLite) were 500 → 400. `ref_count` is bounded 0..2^63−1. | `d756c4b` | #193 (both 500) | #194 |
| **N2** a non-empty body must be `Content-Type: application/json` (charset parameters allowed, media type case-insensitive); text/plain, forms, multipart, `application/jsonx` and no Content-Type are 400, and nothing is written. | `d756c4b` | #193 (201) | #194 |
| **N3** the blanket `ValueError` → 400 is gone. Times are parsed in the API (`model.parse_time`, 400 naming the field; offsets are stored as UTC); memtype, reliability, ref_count, text types and non-empty keys were already checked there. Any other exception, a `ValueError` included, is 500 `internal`, logged, message not echoed. | `d756c4b` | #193 (400 with the text echoed; time messages didn't name the field) | #194 |
| **N4** a body sent with `Transfer-Encoding` is 400 ("Send the request body with a Content-Length…") instead of being read as `{}`. Checked on a real cheroot server with curl: chunked → that 400; text/plain → 400; a 101 MB body → the API's JSON 400 (16 MiB limit). cheroot's own plain-text 413 for very large bodies is documented as a known edge. | `d756c4b` | #193 (200, body ignored) | #194 |
| **N5** gloss never matches an entry whose normalized source is empty, even at `min_score` 0: documented in `docs/api/v1.md` (gloss section) and noted in `brute_gloss`. Behaviour unchanged. | `2316615` | – | – |
| **N6** `test_any_stands_only_for_tokens_and_server_set_times`: `"<any>"` may appear only under `token`, `date_created`, `last_modified`, `created_on`, `modified_on`. It passes on the fixtures as they are, so the red run used a temporary edit (16-search-source's score set to `"<any>"`; restored). It checks the key, not that the time is server-set. | `2316615` | #196 (temporary edit) | #197 (29 passed) |

`docs/api/v1.md` now states the content-type, Content-Length, nesting, integer-range and time rules, and the 400 row of the error table lists them. `app_client.request` takes `content_type` (`""` sends none).

**Final runs at HEAD `2316615`, clean tree:** pytest #198 **1364 passed, 156 skipped**; `ruff check` #202 clean.

**Benchmark table** (unchanged from run 1, copied here for log.md; Windows 11, Intel64 Family 6 Model 158, Python 3.12.10, 100,000 records of step 03's data, seed 3; step 06's tests were running on the same machine):

| What | Before | After | Run |
|---|---|---|---|
| search at 0.7, 50 queries | full `matching.score` scan: p50 692 ms, p95 1,351 ms | `lookup.search` p50 36 ms, p95 63 ms; through the API p50 38 ms, p95 72 ms | #153 |
| search, second run | p50 795 ms, p95 1,464 ms | p50 41 ms, p95 67 ms; API p95 72 ms | #157 |
| gloss, 100,000 two-word terms, 108-char query | full `subscore` scan, 3 queries: p50 10.5 s (#153), 11.1 s (#157) | at 0.7: p50 297 ms, p95 835 ms (#157; 445/1,023 ms before the q-gram filter, #153); at 1.0: p50 15 ms, p95 23 ms | #153, #157 |
| an upsert started 0.2 s into the first 100,000-record cache build | `dc64df0`: 5,452 / 6,153 / 5,981 ms | 35 / 7.8 / 7.8 ms (benchmark's own line: 13.1 ms, #157) | scratch script, 3 trials each |

### Review round 2

Review round 2: clean, R2-1 fixed.

**R2-1** (commit `f8af570`): times whose UTC conversion falls outside years 1-9999 gave 500, not 400.
- `model.parse_time` and `model.to_utc` now raise ValueError instead of OverflowError (helper `_in_utc`). So `POST`/`PUT` records with `date_created` or `last_modified`, and `POST`/`PATCH` memories with `created_on` or `modified_on`, answer 400 for `0001-01-01T00:00:00+01:00` and `9999-12-31T23:59:59-01:00`.
- New tests: `test_record_times_outside_years_1_to_9999_in_utc_are_400`, `test_memory_times_outside_years_1_to_9999_in_utc_are_400`, and model tests for `parse_time` and `to_utc`.
- The web callers had the same flaw. On Windows they also fail for any time before 1970: local-time conversion raises OSError (Errno 22), for example 1969-07-20. `web/mem_parser.parse_felix_time` now keeps the time as UTC instead of raising, and `web/downloads.to_date` keeps the stored zone (UTC). Tests cover year 1, year 9999 and 1969.
- `legacy_import.py` is still a one-line stub on this branch. Step 06 should check its own time conversion for the same OverflowError and OSError cases.
- Runs:
  - Red: #207 (16 failed: API 500s and model/web errors). #210 (7 failed: web helpers at HEAD, including the 1969 cases; a temporary revert, restored).
  - Green: #211 (18 passed).

**Final runs at HEAD `f8af570`, clean tree:** pytest #212 **1382 passed, 156 skipped**; `ruff check` #215 clean.
