# Step 11: Felix HTTP transport and Memory Serves client

Index: [index.md](index.md) · Design: [../../designs/memory-serves-rescue.md](../../designs/memory-serves-rescue.md) §5.6 · Repo: **felix-cat**, branch `feature/memory-serves-client` (cut from `main`; step 10 starts it).

## 1. Objective

Add a native C++ client for the Memory Serves JSON API v1 to Felix. It has three layers:

- a transport interface (`http_transport`);
- its real WinHTTP implementation (`winhttp_transport`), sharing WinHTTP helpers with the update check;
- a typed client (`memory_serves_client`) that turns API calls into `record_local` records and `memory_serves_error` exceptions.

The step also adds the one shared test fake, `FakeTransport`, which replays the vendored contract fixtures.

This step does **not** change `memory_remote`, the Connect dialog, or any call site. Step 12 does that.

## 2. Requirements and context

- **R14** (partly): the client must cover everything `memory_remote` does today: TM search and reverse search, glossary lookup, concordance and reverse concordance, add, update, delete, record by ID, and memory info.
- **R16** (partly): when a call returns 401 and the client holds credentials from `login`, it logs in again **once** and retries the call once. A second 401 is raised. Remembering credentials in Credential Manager stays in step 12's call sites, which don't change.
- **R18** (partly): client tests run in the normal C++ suites against **one** shared fake HTTP transport that serves the contract fixtures, on any machine, with no Python and no COM.
- **Design §5.6.4 mapping** (what step 12 will call; this step provides it):

| `memory_remote` today | v1 call (client method) |
|---|---|
| `Connect(conn)` | `GET /info` (`check_server`), then `GET /memories/{id}` (`get_memory`) |
| `Login(u, p)` | `POST /login` |
| `Search` / `ReverseSearch` | `POST …/search` with `field` source / trans |
| `Gloss` | `POST …/gloss` |
| `Concordance` / `ReverseConcordance` | `POST …/concordance` with `field` |
| `AddRecord` | `POST …/records`; returned `id` set on the record |
| `UpdateRecord` | `PUT …/records/{rid}` (step 12 turns a 404 into an add) |
| `DeleteRecord` | `DELETE …/records/{rid}`; 404 treated as success |
| `RecordById` | `GET …/records/{rid}` |
| `GetInfo(key)`, `Count` | `GET /memories/{id}` |

- Calls are synchronous on the calling thread, as the COM calls were. The transport timeouts bound the wait.
- The client never logs passwords or tokens. Don't add `TRACE` or logging of request bodies for `/login`, or of the `Authorization` header.

### Shared constraints (from the index)

- **No pushing, tagging, releases, repo creation, or GitHub settings changes** unless the executing brief says so. No `Co-Authored-By`, "Generated with" or other AI attribution in commits, PRs or files.
- **Tests first; one shared fake per interface.** `FakeTransport` is the only fake for `http_transport`. Don't create per-test fakes. Be exact in the execution record about what each test covers.
- **Felix builds and tests:** build the resource DLLs and Felix in `Unicode_Debug` once (BUILDING.md §5). Then run `msbuild Felix\Felix.vcxproj /p:Configuration=Testing /p:Platform=Win32 /m` and `powershell -ExecutionPolicy Bypass -File tools\run-test-suites.ps1 [-Only suite1,suite2]`. Test files pair with sources (`foo.cpp` + `foo_test.cpp`) inside `Felix\Felix.vcxproj`. `Testing` treats warnings as errors.
- **Long commands** (MSBuild, full test runs): run them in the background or with a generous timeout, and read only the tail.
- **Leave unrelated files alone:** `docs/prompts/`, `docs/release-3.0.3-plan.md`, `qa-runs/`, and other uncommitted files that aren't yours.

## 3. Dependencies and prerequisites

- **Step 10 (required).** It provides the vendored fixtures at `TestData/memory_serves/v1/contract/*.json` (C6), `Felix/boost_json_impl.cpp` (the one translation unit that compiles Boost.JSON, already in `Felix.vcxproj`), and the branch. If step 10 isn't done, stop and record the blocker. Don't hand-write fixtures in their place.
- **Existing code (inspected):**
  - [Felix/update_check.cpp](../../../Felix/update_check.cpp): WinHTTP use. The anonymous-namespace `internet_handle` (RAII, non-copyable, closes with `WinHttpCloseHandle`) and `last_error(const char *step)` (`"<step> failed (error <code>)"`) are the helpers to move. `fetch_latest_release` uses `WinHttpOpen` → `WinHttpSetTimeouts` → `WinHttpConnect` → `WinHttpOpenRequest` → `WinHttpSendRequest` → `WinHttpReceiveResponse` → `WinHttpQueryHeaders` (status) → `WinHttpQueryDataAvailable`/`WinHttpReadData`. `#pragma comment(lib, "winhttp.lib")` is there.
  - [Felix/record_local.h](../../../Felix/record_local.h): `set_source`, `set_trans`, `set_context`, `set_reliability(size_t)`, `set_validated(bool)`, `set_refcount(size_t)`, `set_created(const wstring)`/`set_modified(const wstring)` (also `misc_wrappers::date` overloads), `set_creator`, `set_modified_by`, `set_id(size_t)`/`get_id()`.
  - `common/test_paths.h` provides `repo_path`. `common/*.cpp` files are compiled through `Felix\Felix.vcxproj` with `..\common\` paths (for example, `..\common\distance.cpp` and `..\common\distance_test.cpp`).
  - Boost 1.91 is in `third_party\boost` (`Dependencies.props`). Boost.JSON is used header-only, so no new library has to link.
- **Outputs of later steps:** none consumed here.

### Contracts this step produces (C7, copied from the index unchanged)

- `common/http_transport.h`:
  - `struct http_request { std::wstring method; std::wstring url; std::vector<std::pair<std::wstring, std::wstring>> headers; std::string body; };` (body is UTF-8)
  - `struct http_response { int status = 0; std::string body; };`
  - `class http_transport { public: virtual ~http_transport() {} virtual http_response send(const http_request &req) = 0; };` It throws `except::CException` on transport failure (unreachable host, timeout).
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
  - `static std::shared_ptr<FakeTransport> from_fixtures();` loads C6 exchanges from `TestData/memory_serves/v1/contract` via `repo_path` in `common/test_paths.h`. A request matches an exchange when method, path and body match, with `"<any>"` acting as a wildcard.
  - `void script(http_response r);` queues a response. Queued responses are returned first, in order, **before** fixture matching.
  - `void fail_next(wstring message);` (the next send throws `CException`)
  - `std::vector<http_request> requests;`

### Contracts this step consumes

**C5. JSON API v1** (copied from the index unchanged)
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

**C6. Contract fixtures** (the parts this step reads; copied from the index)
- One file per exchange, `fixtures/contract/<NN>-<name>.json`: `{"name": str, "request": {"method", "path", "headers": {}, "body": object|null}, "response": {"status": int, "body": object|null}}`. The value `"<any>"` in a response matches anything, and is used for tokens and times that change.
  - Required names: `info`, `login-ok`, `login-bad`, `memory-get`, `memory-get-404`, `memories-list`, `records-page`, `record-get`, `record-add-new`, `record-add-existing`, `record-update`, `record-update-404`, `record-update-conflict`, `record-delete`, `record-delete-404`, `search-source`, `search-trans`, `gloss-exact`, `gloss-fuzzy`, `concordance-source`, `concordance-trans`, `forbidden-delete-anon`, `unauthenticated-bad-token`, `old-api-gone`.
  - Exchanges are replayed in file-name order against one fresh server seeded from `seed.json`.
  - The list above is the minimum. Steps may add exchanges (08 adds `export-unknown-format` and `export-tmx-languages-required`), and re-pinning in felix-cat picks them up.
- When serving a fixture, a fake substitutes `"<any>"` with fixed values: tokens `"fake-token"`, times `"2026-01-01T00:00:00Z"`, any other value `""`.
- The felix-cat copy is at `TestData/memory_serves/v1/contract/*.json`.

## 4. Scope and implementation guidance

New files are proposed. The paths match C7.

1. **`common/winhttp_handle.h`** (new). Move `internet_handle` and `last_error` out of `update_check.cpp`'s anonymous namespace into a small header, in a named namespace such as `winhttp`. Change `update_check.cpp` to use it without any change in behavior. `update_check_test.cpp` must stay green unchanged.
2. **`common/http_transport.h`** (new). Exactly the C7 declarations.
3. **`common/winhttp_transport.h/.cpp`** (new).
   - Crack the URL with `WinHttpCrackUrl`. Reject any scheme other than `http` by throwing `except::CException`.
   - Use `WinHttpSetTimeouts(session, 5000, 5000, 15000, 15000)` and disable redirects (`WINHTTP_OPTION_REDIRECT_POLICY` = `WINHTTP_OPTION_REDIRECT_POLICY_NEVER`).
   - Send `headers` and `body` as given. Return the status and the raw body.
   - Every WinHTTP failure throws `except::CException` carrying `last_error`'s text.
   - The user agent is `Felix/<VERSION>`.
   - Add both files to `Felix\Felix.vcxproj` as `..\common\…`, the way `..\common\distance.cpp` is added.
4. **`Felix/memory_serves_client.h/.cpp`** (new).
   - **Request building.** Every request carries `Content-Type: application/json; charset=utf-8` and `Accept: application/json`. After `login`, it also carries `Authorization: Bearer <token>`. JSON bodies are built with `boost::json`, with UTF-16 ↔ UTF-8 conversion via the repo's existing helpers (`string2wstring`/`wstring2string` or `CW2A(…, CP_UTF8)`; use what `update_check.cpp` and `common` already use).
   - **Error mapping.** If the status isn't 2xx, parse `{"error":{"code","message"}}` and throw `memory_serves_error(status, code, message)`. A non-JSON or HTML body maps to code `bad_response`. Transport exceptions propagate unchanged.
   - **401 retry.** On 401, if credentials are held and this call isn't itself `/login`, call `login` once and resend once. A second 401 throws.
   - **Record JSON → `record_local`.** Map `source, trans, context, created_by → set_creator, modified_by → set_modified_by, date_created → set_created, last_modified → set_modified, reliability, validated, ref_count → set_refcount, id → set_id`.
     - Times arrive as ISO 8601 UTC. Convert them to the string form `record_local::set_created(const wstring)` accepts, or parse them into `misc_wrappers::date`. Pick one, and document it in the execution record, including whether Felix shows local or UTC time (design §4.4: wire times are UTC).
     - `memory_id` and `score` aren't stored on the record. `score` goes in `remote_match`.
   - **`record_local` → JSON** for add/update: the same fields in reverse. For `add_record`, `id` is omitted.
   - **Paths:**
     - `/memories/{id}/search` with `field` = `"trans"` when `on_trans`, else `"source"`.
     - `/memories/{id}/gloss`.
     - `/memories/{id}/concordance` with the same `field` rule.
     - `/memories/{id}/records[/{rid}]`.
   - **Status handling.**
     - `record_by_id` returns nullptr on 404.
     - `delete_record` swallows 404.
     - `update_record` lets 404 and 409 throw. Step 12 handles 404 by adding.
     - `check_server` throws code `not_v1` when `api_version` is missing or isn't 1, when the body isn't JSON, or when the status is 404 or 410. That last case covers a 2.1.3 server, which returns HTML or 404 for `/api/v1/info`.
   - **Boost.JSON.** Include only `boost/json.hpp`. The implementation is compiled once in step 10's `Felix/boost_json_impl.cpp`; don't include `boost/json/src.hpp` anywhere else. Don't relax project-wide warning settings.
5. **`Felix/fake_transport.h`** (new, test-only; include it only from `_test.cpp` files). Exactly the C7 API.
   - `from_fixtures()` reads every `*.json` under `repo_path(…)/TestData/memory_serves/v1/contract`.
   - A request matches an exchange when the method, the path (the URL with scheme, host and port stripped, query included) and the body all match. The body is compared as parsed JSON, so key order doesn't matter, and `"<any>"` in the fixture request is a wildcard.
   - Scripted responses (`script`) and failures (`fail_next`) take precedence over fixtures, in FIFO order.
   - Every request is appended to `requests`.
   - An unmatched request returns 599 with body `{"error":{"code":"fake_unmatched","message":"<method> <path>"}}`, so tests fail loudly rather than hang.
   - Fixture responses carrying `"<any>"`: the fake substitutes the C6 fixed values (tokens `"fake-token"`, times `"2026-01-01T00:00:00Z"`, anything else `""`), so the following `Authorization` header is predictable.
6. **Tests** (new, paired with sources and added to `Felix\Felix.vcxproj`):
   - `Felix/memory_serves_client_test.cpp`, suite `test_memory_serves_client`. Cases (write each failing first):
     - **`check_server`:** accepts the `info` fixture. Throws `not_v1` for a scripted 404, an HTML 200, and `api_version: 2`.
     - **`login`:** `login-ok` stores the token, and the next request has `Authorization: Bearer …`. `login-bad` throws status 401.
     - **`get_memory`:** maps every field of `memory-get`. `memory-get-404` throws 404.
     - **`search`:** `search-source` / `search-trans` produce the right `field` in the request body, records with ids and scores, and preserved order.
     - **`gloss`:** `gloss-exact` and `gloss-fuzzy`.
     - **`concordance`:** source and trans.
     - **`record_by_id`:** `record-get` returns a record, and a 404 returns nullptr.
     - **`add_record`:** `record-add-new` and `record-add-existing` both return a record with the server id.
     - **`update_record`:** `record-update` succeeds. `record-update-404` throws 404. `record-update-conflict` throws 409.
     - **`delete_record`:** `record-delete` succeeds, and `record-delete-404` doesn't throw.
     - **`forbidden-delete-anon`:** throws 403 with code `forbidden`.
     - **401 re-login:** after `login`, script 401, then the `login-ok` response, then a success. The call succeeds, and `requests` shows the original, the login and the retry. A second consecutive 401 throws.
     - **Transport failure:** `fail_next` propagates `CException`.
     - **Non-ASCII:** a Japanese query round-trips as UTF-8 in the body (assert the bytes).
     - **No secrets in logs:** a `login` doesn't write the password to Felix's log, if there's a way to check this in the repo's logging test helpers; otherwise note it as a manual review item.
   - `common/winhttp_transport_test.cpp`, suite `test_winhttp_transport`:
     - One integration case per design §7. Start a minimal Winsock listener thread on `127.0.0.1` with an ephemeral port that reads one request and answers `HTTP/1.1 200 OK` with a JSON body. Assert the status, the body, and that the request carried the given headers and body.
     - A second case: a connection to a closed loopback port throws `CException`.
     - If the listener proves flaky across three full runs, mark the integration case disabled with a comment, record that in the execution record, and leave the check for step 13's VM checklist.
   - `update_check` tests stay unchanged and green, as a regression check for the helper move.

**Exclusions.** Don't change any of these: `memory_remote.*`, `record_remote.*`, `ConnectionDlg.cpp`, `MemoryWindowFrame.cpp`, `GlossaryWindowFrame.cpp`, `python_tools/`, or BUILDING.md (step 12 does all of these). No HTTPS support, no connection-string parsing (step 12), and no info caching (step 12 does that in `memory_remote`).

## 5. Verification

1. Build `Testing|Win32` (`msbuild Felix\Felix.vcxproj /p:Configuration=Testing /p:Platform=Win32 /m`). It must compile with zero warnings-as-errors.
2. Run `powershell -ExecutionPolicy Bypass -File tools\run-test-suites.ps1 -Only test_memory_serves_client,test_winhttp_transport,<update_check suite name>`. Find the update_check suite's name with `grep BOOST_AUTO_TEST_SUITE Felix/update_check_test.cpp`. All pass, none skipped.
3. Run the full `run-test-suites.ps1`. Failures must be no more than the `main` baseline recorded in BUILDING.md (0 failed); the 14 remote tests stay skipped until step 12. Record the totals in the execution record and in [log.md](log.md).
4. Review the diff: no password, token or `Authorization` value is written to any log or `TRACE`.

## 6. Completion criteria

- [ ] `common/winhttp_handle.h`, `common/http_transport.h`, `common/winhttp_transport.{h,cpp}`, `Felix/memory_serves_client.{h,cpp}` and `Felix/fake_transport.h` exist with the C7 signatures exactly, and all are wired into `Felix\Felix.vcxproj`.
- [ ] `update_check.cpp` uses the shared helpers, and its tests pass unchanged.
- [ ] The `test_memory_serves_client` and `test_winhttp_transport` suites are green. Each C6 exchange the client uses is exercised at least once.
- [ ] The full suite run shows no new failures; the totals are in log.md.
- [ ] One commit (or a small series) on `feature/memory-serves-client` with no AI attribution. The index row for 11 is updated with status and commit hashes.
- [ ] The execution record notes the date/time conversion choice, and anything step 12 must know (for example, how `remote_memory_info` dates are formatted).

## Execution record
