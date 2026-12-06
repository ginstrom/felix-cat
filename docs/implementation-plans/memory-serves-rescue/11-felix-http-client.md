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

### Engineer record (2026-12-05)

Commits (felix-cat, `feature/memory-serves-client`): `fb06fc2` WinHTTP helpers, `http_transport`, `winhttp_transport` and its tests; `c597435` `memory_serves_client`, `FakeTransport` and the client tests; `98284c1` refactor (one JSON parse helper, one `not_v1` error); this record is a fourth, docs-only commit.

**What was built**

- `common/winhttp_handle.h`: `winhttp::internet_handle` and `winhttp::last_error`, moved unchanged from `update_check.cpp`'s anonymous namespace (the `#pragma comment(lib, "winhttp.lib")` moved with them). `update_check.cpp` pulls them in with `using` declarations; `update_check_test.cpp` is untouched.
- `common/http_transport.h`: the C7 declarations exactly.
- `common/winhttp_transport.{h,cpp}`: `WinHttpCrackUrl`; any scheme but `http` throws `CException` ("Memory Serves addresses must start with http:// (HTTPS isn't supported)."); timeouts 5000/5000/15000/15000; `WINHTTP_OPTION_REDIRECT_POLICY_NEVER`; headers and body sent as given, with the total length so WinHTTP sends `Content-Length` (never chunked); user agent `Felix/<VERSION>`; every WinHTTP failure throws `CException` with `last_error`'s text. A response over 64 MiB throws too. One session per request (no connection reuse).
- `Felix/memory_serves_client.{h,cpp}`: the C7 class, `memory_serves_error`, `remote_memory_info`, `remote_match`. Also four public helpers step 12 may use: `parse_wire_time`, `format_wire_time`, `utc_to_local`, `local_to_utc`.
- `Felix/fake_transport.h`: the C7 `FakeTransport`, plus `exchanges`, `fixture(name)` (a test can script a fixture's response) and `path_of(url)`.
- All files are in `Felix\Felix.vcxproj` and `.filters` (common files as `..\common\…`, Felix files under `mem_engine`).

**Date/time choice.** Records hold Felix's usual **local** time (`record_local::create` uses `GetLocalTime`), so the client converts:

- in: `"2026-11-02T11:00:00Z"` → `misc_wrappers::date` (UTC) → `SystemTimeToTzSpecificLocalTimeEx` with this computer's zone (`GetDynamicTimeZoneInformation`) → `set_created`/`set_modified`. Felix shows local time, using the zone's rules for the date's own year (since review round 1, N5b; before that, `SystemTimeToTzSpecificLocalTime(NULL, …)` applied the current rules to every year). Since review round 2, the Ex APIs are used only when the zone has a key name and automatic DST is on. With automatic DST off, or if the Ex call fails, the classic `SystemTimeToTzSpecificLocalTime` runs with the zone's own fields.
- out: `TzSpecificLocalTimeToSystemTimeEx`, same zone → `"YYYY-MM-DDTHH:MM:SSZ"`. A time that isn't valid (all zero, `SystemTimeToFileTime` fails) is left out of the body, so the server keeps or fills its own.
- `parse_wire_time` accepts exactly the server's form (`dddd-dd-ddTdd:dd:ddZ`, a real date). A missing, null or other-form time leaves the record's construction time (now) in place; the record is still returned.
- **`remote_memory_info` keeps the server's UTC text unchanged** (`created_on == L"2026-11-01T08:00:00Z"`). Step 12 formats it if Felix shows it.

**Other behaviour step 12 should know**

- Every request sends `Content-Type: application/json; charset=utf-8` and `Accept: application/json`; after `login`, `Authorization: Bearer <token>`, **except `/login` itself**, which never sends a token: the server answers 401 to any unknown token before routing (`api_v1.dispatch`), so a re-login carrying the expired token would always fail. Test `a_401_logs_in_again_once_and_retries` checks this.
- 401 re-login: on a 401 from any path but `/login`, when `login` has succeeded before, the client logs in again once (its own 401 throws) and resends once; a second 401 throws. `check_server` uses the same send path but never sees a 401 from `/info`. The password is held in memory (`m_pass`) for this.
- Bodies sent for add/update: `source`, `trans`, `context` (the rich text), `reliability`, `validated`, `ref_count`, `created_by` and `modified_by` (left out when empty, so the server attributes the caller), `date_created` (add only: since review round 1, N5a, `update_record` leaves it out), `last_modified`. `add_record` sends no `id`; `update_record` sends `id` too (the server ignores it). `add_record` returns a new record from the response and doesn't change its argument: step 12 copies the id.
- `record_by_id` returns nullptr and `delete_record` returns quietly on **any** 404, including an unknown memory.
- Errors: non-2xx with `{"error":{"code","message"}}` → `memory_serves_error(status, code, message)`; non-JSON → `bad_response`; a 2xx that isn't JSON or lacks the expected shape (`matches`/`records` not a list, a record without `id`) → `bad_response`. Transport failures propagate as the transport's `CException` (C7), not as `memory_serves_error` (design §7 says the latter; the plan's C7 wins).
- `check_server` → `not_v1` for 404, 410, a 2xx that isn't JSON, or `api_version` missing or not 1. Other errors map as above (a 5xx HTML page is `bad_response`).
- UTF-8: converted with `WideCharToMultiByte`/`MultiByteToWideChar` and explicit lengths, not the repo's `string2wstring`/`string2string`: those use `std::codecvt_utf8<wchar_t>`, which is UCS-2 on Windows (it breaks surrogate pairs such as emoji and throws on bad bytes). Lone surrogates become U+FFFD both ways (`allow_invalid_utf16` on parse).
- Proxy: none. Since review round 1 (N2), `winhttp_transport` opens its session with `WINHTTP_ACCESS_TYPE_NO_PROXY`. The update check keeps `WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY`.
- Failed login (since review round 1, B1): the old token stays, and a 401 from `/login` drops the held credentials. Later calls then carry the old token, get a 401 from the server and throw it, so step 12 can ask for credentials again. They never go out anonymously.

**Tests**

`test_memory_serves_client` (51 cases, 212 assertions) against `FakeTransport::from_fixtures()`:

| Area | Cases | Fixtures used |
|---|---|---|
| Fake itself | loads 24 exchanges in file-name order with `<any>` → `fake-token`; unmatched → 599 `fake_unmatched` naming method and path; scripted response and `fail_next` come first, in order, then fixtures | all |
| `check_server` | accepts `info` (GET, URL, empty body); `not_v1` for scripted 404 HTML, 410, HTML 200, `api_version: 2`, no `api_version` | `info` |
| Requests | JSON headers on every request; base URL; trailing `/` on the base dropped | `info`, `memory-get` |
| `login` | body bytes, no `Authorization` on `/login`, `Bearer fake-token` afterwards, none before login; `login-bad` → 401 `unauthenticated`, not retried; nothing with the password or token reaches the log (`StringLoggerTester`) | `login-ok`, `login-bad`, `memory-get` |
| 401 re-login | scripted 401 → login (no stale token, same password) → retry succeeds, 4 requests; second consecutive 401 throws (login, get, login, get); no credentials → no retry; failed re-login throws its 401 | `unauthenticated-bad-token`, `login-ok`, `memory-get` |
| Errors | `fail_next` propagates as `CException`, not `memory_serves_error`; JSON 500 → status, `internal`, message; HTML 502 → `bad_response`; 200 non-JSON → `bad_response`; wrong shape → `bad_response` | scripted |
| `get_memory` | every field of `memory-get`; `memory-get-404` → 404 `not_found` | both |
| `search` | `field` source/trans, `min_score`, 3 keys only; ids, scores, every record field incl. local times; Japanese query bytes asserted exactly | `search-source`, `search-trans` |
| `gloss` | order kept (11, 13 / 14, 15), scores, no `field` | `gloss-exact`, `gloss-fuzzy` |
| `concordance` | `field`, no `min_score`, ids in order | `concordance-source`, `concordance-trans` |
| `record_by_id` | full mapping incl. times; scripted 404 → nullptr; 403 throws | `record-get` |
| `add_record` | POST, no `id`, server id 16 / 2, server times; argument unchanged; every field sent incl. UTC times worked out in the test with the Windows API; empty names and zero times left out; U+1F600 sent as `F0 9F 98 80` | `record-add-new`, `record-add-existing` |
| `update_record` | PUT to `/records/16`; 404 `not_found`; 409 `conflict` | `record-update`, `record-update-404`, `record-update-conflict` |
| `delete_record` | DELETE, empty body; 404 quiet; anonymous 403 `forbidden` | `record-delete`, `record-delete-404`, `forbidden-delete-anon` |
| Times | parse/format; malformed forms rejected (space, offset, month 13, 30 February, trailing text); local↔UTC round trip; zero date rejected; an unparseable record time keeps the record | – |

Exchanges the client never sends (`memories-list`, `records-page`, `old-api-gone`) are loaded but not exercised; a 410 is covered by a scripted response.

`test_winhttp_transport` (4 cases, 16 assertions): a one-shot Winsock listener thread on `127.0.0.1:<ephemeral>` (winsock.h from `Windows.h`, `ws2_32.lib`). POST with headers and a UTF-8 body → status 200 and body back; the listener saw the request line with the query, both headers, `Content-Length: 15`, no `Transfer-Encoding`, `User-Agent: Felix/`, and the exact body bytes. A 302 is returned, not followed. A closed loopback port throws `CException`. `https://` throws naming `http://`. Green in all 4 runs after the stub (#27, #36, #38, #39), so it stays enabled.

**Runs** (runlog store; state = commit[+dirty hash])

| What | Result | Run |
|---|---|---|
| Baseline at `08f0b0d`: Testing build; `TestUpdateCheck` | build ok; 19 cases pass | #22, #23 |
| winhttp red (stub `send` throws) | 3 of 4 fail (POST and redirect aborted, https failed). `a_closed_port_throws` passed against the stub, so it was never red | #24, #25 |
| winhttp green + `TestUpdateCheck` after the helper move | 4 + 19 pass | #26, #27 |
| client red (stub methods throw, helpers return false) | 47 of 51 fail. Passing: the 3 `fake_` cases (the fake was written with them, so never red) and `malformed_wire_times_are_rejected` (a stub returning false passes it) | #28, #29 |
| client, first real build | 48 pass, 3 aborted: a test defect (bodies no fixture matches got the fake's 599). Those 3 tests now script `record-add-new`'s response first | #30, #31 |
| client green | 51 pass | #32, #33 |
| Live check (temporary test case, reverted, not committed) | 25 assertions pass: real `winhttp_transport` + client against Memory Serves `main` `5ab9607` on `127.0.0.1:18765` (temp data folder, user `translator`, memory 1): `check_server`; `/api` base → `not_v1` (410); bad login 401; login; `get_memory`; `add_record` with every field, U+1F600 and local times → same creator, modifier, local times, reliability, ref_count, validated come back; `record_by_id` hit and 404; search source/trans, concordance source/trans, gloss at 1.0; `update_record` and its 404; `get_memory(42)` `not_found`; delete twice (second is 404, quiet). Server stopped and the data folder removed | #34 (build) |
| Refactor: build; client, winhttp, update_check suites | ok; 74 cases pass | #35, #36 |
| **At clean `98284c1`**: Testing build | exit 0, no warnings | #37 |
| `-Only test_memory_serves_client,test_winhttp_transport,TestUpdateCheck` | 74 cases (51 + 4 + 19), 0 failed, none skipped within the suites | #38 |
| Full `tools\run-test-suites.ps1` | 315 suites, 2516 ran, 0 failed/crashed/timed out (step 10's #12: 313 suites, 2461). `test_memory_remote` and `test_record_remote` still ran 0 cases (skipped by their precondition) | #39 |

Diff review (verification 4): no `TRACE`, `logging::` or other output in `common/winhttp_*`, `common/http_transport.h`, `Felix/memory_serves_client.*` or `Felix/fake_transport.h`; request bodies and headers are never written anywhere. The log test above passes because the client logs nothing, so it could not be red.

**Deviations**

1. **`FakeTransport` body matching is "every fixture field matches", not exact equality.** `09-record-add-new` sends `{source, trans, context, reliability, validated:false}` and `10-record-add-existing` sends `{source, trans, reliability}` (no `context`, no `validated`), so no single serialisation of a record can equal both, and this step's guidance says to send the whole record. A fixture object now matches a request object that has each fixture key with a matching value; extra request keys are allowed. Arrays still match element by element, numbers by value, `null` only an empty body, `"<any>"` anything. Exchanges stay distinct under this rule (each differs from the others with the same method and path in a fixture value). The header comment of `fake_transport.h` states the rule. C7's wording ("method, path and body match") should say this; I haven't edited index.md.
2. UTF-8 helpers: Win32 calls instead of `string2wstring`/`string2string` (reason above).
3. Extra public names beyond C7 (time helpers; `FakeTransport::exchanges`, `fixture`, `path_of`). `remote_memory_info` and `remote_match` use default member initialisers (`id = 0`, `size = 0`, `score = 0.0`); they're still aggregates.
4. `winhttp_transport` caps responses at 64 MiB (not in the plan).
5. Totals are recorded here, not in log.md (the brief leaves index.md and log.md to the orchestrator).

### Review round 1 (2026-12-05)

Reviewer (opus) at `7c9b2c4`: changes needed, with 1 blocking and 6 non-blocking findings. I fixed all of them and disputed none. Commits: `da5504c` (N2) and `b30df4f` (B1, N3, N4, N5a, N5b, N7). The coordinator paused Felix runs between #53 and #55, and nothing ran in that gap.

| Finding | Fix | Tests | Red | Green |
|---|---|---|---|---|
| **B1** A failed login (a re-login after a 401, or an explicit bad login after a good one) cleared the token but kept the credentials. Later calls then went out as anonymous and never saw another 401. | `login()` replaces `m_token` only when it succeeds. Keeping the old token is safe because `/login` never sends it. A 401 from `/login` clears `m_user`, `m_pass` and `m_has_credentials`. | `after_a_failed_re_login_calls_keep_the_token_and_dont_log_in_again`, `a_bad_login_after_a_good_one_keeps_the_token_and_drops_the_credentials` | #58, with the fix temporarily reverted. In the first test, the next call had no `Authorization`. In the second, the client logged in again with the old credentials (5 requests, not 3), so the call succeeded instead of throwing 401. In #51 the first test failed for a different reason (the test expected 5 requests; the right count is 4), so #58 is its valid red. | #56, #60 |
| **N2** The transport used the automatic proxy, so a manual system proxy would see the password and tokens. | `winhttp_transport::open_session()` opens with `WINHTTP_ACCESS_TYPE_NO_PROXY`. The update check is unchanged. I didn't add this to BUILDING.md, because step 12 owns that file; it's recorded here instead. | `sessions_never_use_a_proxy`: `WINHTTP_OPTION_PROXY` on the session reports `NO_PROXY`. | **Never red.** This machine has no system proxy, so the automatic setting also reports `NO_PROXY` (#51 passed). Only the code change shows the fix. | #56, #60 |
| **N3** The fake ignored headers. `unauthenticated-bad-token` answered 401 even after a good login, and `forbidden-delete-anon` answered 403 even with a token. | The fake now matches `Authorization`. A fixture `Bearer <token>` matches any Bearer token, a literal value matches only itself, and a fixture without the header matches only a request without one. The rule is in the header comment of `fake_transport.h`. | `fake_matches_the_authorization_header` (fixtures 23, 05, 22). Adjusted tests: `a_second_401_throws` and `a_401_without_credentials_throws_at_once` script their 401s. `requests_before_login_carry_no_token` scripts the `memory-get` response. `a_japanese_query_is_sent_as_utf8` logs in first. `every_request_sends_json_headers_and_the_base_url` calls `check_server` before logging in: the `info` fixture has no header, and the client sends its token to `/info` too (the server ignores it). | #51 | #56 |
| **N4** Subset body matching stays. | – | `fake_body_needs_every_fixture_field`: a missing field doesn't match, nor does a different value; an extra field does. | Never red: subset matching was already in place. | #56 |
| **N5a** `update_record` re-sent `date_created`, so a time in a repeated DST hour could move on every update. | `date_created` is left out of the PUT body; the server keeps its own. | `update_record_leaves_out_date_created` | #51 | #56 |
| **N5b** Times were converted with the current zone rules for every year. | `utc_to_local` and `local_to_utc` take an optional `const DYNAMIC_TIME_ZONE_INFORMATION *zone`; NULL means this computer's zone, from `GetDynamicTimeZoneInformation`. They use the `...Ex` APIs, which apply the rules for the date's own year. The Ex APIs look the zone up by `TimeZoneKeyName` and fail with error 2 when it's empty (checked from PowerShell). A zone without a key name therefore falls back to the classic APIs with its fixed rules. | `times_convert_with_a_registry_zone` ("Eastern Standard Time") and `times_convert_with_a_zone_that_has_no_key_name` (the same rules filled in by hand): summer 2026 is UTC-4 and winter UTC-5, with the expected values written out. `times_use_the_rules_of_their_own_year`: 20 March 2006 is UTC-5, because US DST began in April before 2007; today's rules would give UTC-4. This machine is in Tokyo Standard Time, so code that ignores the zone fails these tests. | #51 (the original zone test, with the zone parameter ignored). The year-rule test was added after #51, and nothing showed it red before the Ex change. | #56 |
| **N7** No test read non-BMP text from a response. | – | `text_outside_the_bmp_is_read_from_utf8_and_escapes`: raw UTF-8 bytes and a JSON surrogate-pair escape both read as U+1F600. | Never red: the Win32 conversion was already correct. | #56 |

Runs:

- #50/#51: red build and run. 5 tests failed.
- #52/#53: first green attempt, with 3 failures, each now fixed:
  - the `/info` token ordering;
  - the B1 request count (4, not 5);
  - the Ex APIs need a key name.
- #54: build only, during the pause.
- #55/#56: green. 84 cases: 60 client, 5 winhttp, 19 update_check.
- #57/#58: B1 red, with the `login()` fix temporarily reverted.
- #59/#60: fix restored; green again, 84 cases.
- The final runs at the clean HEAD come after this record and are in the report to the coordinator.
- Final round 1 runs, at the clean `d956c9c`: Testing build #61; relevant suites #62 (84 cases, 0 failed); full suites #63 (315 suites, 2526 ran, 0 failed).

### Review round 2 (2026-12-05)

Reviewer verdict: changes needed, with 1 blocking and 1 non-blocking finding. Both are fixed in `50003df`; `/info` and the token are left alone, as the coordinator asked.

| Finding | Fix | Test | Red | Green |
|---|---|---|---|---|
| **Blocking:** with "Adjust for daylight saving time automatically" off, `GetDynamicTimeZoneInformation` still returns the key name, but sets `DynamicDaylightTimeDisabled`. The Ex APIs then still applied the registry's DST rules (the reviewer turned 2026-07-01 12:00Z into 08:00 Eastern, not 07:00). | A new `use_year_rules(zone)` is true only when the zone has a key name **and** `! DynamicDaylightTimeDisabled`. Only then are the Ex APIs used, in both directions. Otherwise the classic call runs with `fixed_rules(zone)`. | `times_keep_standard_time_when_automatic_dst_is_off`: "Eastern Standard Time", Disabled set, both transition dates zeroed. 2026-07-01 12:00Z is 07:00, and 07:00 goes back to 12:00Z. | #68: both checks failed (the Ex APIs applied DST) | #70 |
| **Non-blocking:** an Ex failure (for example error 2, a key name Windows doesn't know) returned false. | If the Ex call fails, the classic call runs with `fixed_rules(zone)`. | `a_key_name_windows_doesnt_know_falls_back_to_the_zone_rules`: the fixed Eastern rules under the key name "No Such Zone For Felix Tests" give summer UTC-4 and winter UTC-5 in both directions. | #68: `utc_to_local` returned false | #70 |

Runs:

- #67/#68: red build and run.
- #69/#70: fix build and green run. 86 cases: 62 client, 5 winhttp, 19 update_check.
- The final runs at the clean HEAD are in the report to the coordinator.
