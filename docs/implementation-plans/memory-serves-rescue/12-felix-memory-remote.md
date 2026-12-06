# Step 12: Felix `memory_remote` on the native client

Index: [index.md](index.md) · Design: [../../designs/memory-serves-rescue.md](../../designs/memory-serves-rescue.md) (§5.6, §4.3, §4.4) · Log: [log.md](log.md)

## 1. Objective

Felix talks to Memory Serves 3.x without Python or COM:

- `memory_remote` is rebuilt on `memory_serves_client` (step 11).
- A new `connection_string` parser accepts 2.x and v1 strings.
- `record_remote` and the Python 2 COM servers are deleted.
- The 14 remote tests that are skipped today are rewritten against the shared `FakeTransport` and run on every machine.

Repo: **felix-cat**, branch `feature/memory-serves-client` (cut from `main`; steps 10 and 11 are already on it).

## 2. Requirements and context (restated from the design)

| ID | Requirement |
|---|---|
| R13 | Felix connects to Memory Serves 3.x through a native C++ client. No use of `Felix.RemoteMemory`, `Felix.RemoteRecord` or anything in `python_tools`. |
| R14 | Remote memories and glossaries keep their 3.0.x behavior: TM search, reverse search, glossary lookup, concordance and reverse concordance, add, update, delete, and the memory info shown in Felix. |
| R15 | Old connection strings (`http://host:port/api/mems/<id>/`, `.../jsonapi/mems/<id>/`) and the new form (`http://host:port/api/v1/memories/<id>`) are accepted. Remote memories saved in Felix's history reconnect after the upgrade. |
| R16 | Credentials stay in Windows Credential Manager, keyed by the **original** connection string. On 401 (server restarted, tokens lost), Felix logs in again once with the remembered credentials and retries. (The retry itself is implemented in step 11's client; this step makes `memory_remote` hand it the credentials.) |
| R17 | A lookup (search, gloss, concordance) that fails: log the error and return no remote results for that lookup, with no modal dialog. A write (add, update, delete) that fails: tell the user the change wasn't saved, by throwing an `except::CException` that the existing UI error handling shows. |
| R18 | Tested in the normal C++ suites against the one shared fake HTTP transport serving the contract fixtures. 0 skipped remote tests on a machine with no Python. |

Acceptance criterion **A11**: Felix's test run reports 0 skipped remote tests on a machine with no Python installed. A3/A4/A5 are checked on the VM in step 13; this step provides their automated counterparts.

**Connect-dialog error messages** (design §4.3). Show them via the exception text that `ConnectionDlg::OnOK` already displays:

- Unreachable host: `Could not reach Memory Serves at <host:port>.`
- Not v1 (`memory_serves_error::code() == "not_v1"`): `This server is Memory Serves 2.x or older. Felix 3 needs Memory Serves 3.0 or later.`
- 401: `The user name or password is wrong.`
- 403: `This user can't read that memory.`
- 404: `There is no memory with ID <id> on this server.`

**Edge cases** (design §4.4):

- `UpdateRecord` returning 404 (deleted on the server) → add the record instead (POST).
- Delete returning 404 → success.
- An add that hits an existing key returns 200 with the existing ID; treat it like 201 and take the returned ID.
- Calls stay synchronous on the calling thread, as the COM calls were. The client's timeouts bound the wait.

## 3. Dependencies

- **Step 11 (must be done).** It provides the C7 interfaces below in `common/http_transport.h`, `common/winhttp_transport.h/.cpp`, `common/winhttp_handle.h`, `Felix/memory_serves_client.h/.cpp` and `Felix/fake_transport.h`.
- **Step 10 (done before 11).** The vendored fixtures are at `TestData/memory_serves/v1/` (C6).
- **Environment.** VS 2026 toolset, Boost 1.91 under `third_party\boost`, and the Testing build per BUILDING.md §5. No Python needed, and none may be required by the result.

### Contract C7 (copied from the index, unchanged)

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
- `Felix/connection_string.h/.cpp`: `struct connection_target { wstring base_url; long memory_id; };` and `connection_target parse_connection_string(const wstring &conn);`, which throws `except::CException` with the design §5.6.3 message. Accepted forms: `http://h:p/api/v1/memories/<id>[/]`, `http://h:p/api/mems/<id>[/]`, `http://h:p/jsonapi/mems/<id>[/]`, and the same without a scheme. `https://` is rejected.

**This step produces `connection_string.h/.cpp`.** Every other C7 item already exists from step 11 and must not change signature here. If a change is unavoidable, record it as a deviation in the execution record and in `log.md`, and update the index contract.

### Connection-string table (design §5.6.3)

| Input | Parsed |
|---|---|
| `http://h:8765/api/v1/memories/3` (optional trailing `/`) | base `http://h:8765/api/v1`, id 3 |
| `http://h:8765/api/mems/3/` (2.x, shown by 2.1.3's UI) | same |
| `http://h:8765/jsonapi/mems/3/` | same |
| `h:8765/api/mems/3` (no scheme) | `http://` is assumed |
| `https://…` | error: `Memory Serves 3.0 doesn't support HTTPS yet.` |
| anything else | error: `That isn't a Memory Serves connection string.` |

## 4. Scope and implementation guidance

### 4.1 Existing code (inspected at felix-cat `5a46db2`)

- `Felix/memory_remote.h/.cpp` (675 lines): `mem_engine::memory_remote : CTranslationMemory, MemoryInfo`.
  - It holds `CDispatchWrapper m_engine` built from a ProgID argument (default `L"Felix.RemoteMemory"`) and `CString m_conn_str`.
  - COM methods called: `Connect, Login, Search, ReverseSearch, Gloss, Concordance, ReverseConcordance, AddRecord, UpdateRecord, DeleteRecord, RecordById, GetInfo(key)`, and `Count`/`Item` on result collections.
  - Candidates are converted to `record_remote` and rescored locally (`get_best_match_score` uses `Distance::edist_score`; `find_matches` goes through `CTranslationMemory`).
  - `add_by_id(recid, source, trans)` (lines ~254–290) does `RecordById`; if missing, it adds a new record, otherwise it sets source and trans on the fetched one.
  - `get_records()` and `load()` throw `CProgramException` ("not implemented for remote memories"). `batch_set_reliability` and the `set_*` info setters only log warnings.
  - `is_local()` is false. `get_count()` returns `size()`. `is_memory()` is `GetInfo("memtype") == "m"`. The location string comes from `GetInfo("name")`.
- `Felix/record_remote.h/.cpp`: a `translation_record` forwarding to a COM object. It's used only by `memory_remote.cpp`, `record_remote_test.cpp` and `Felix.vcxproj` (lines 928–929 and 1223).
- **Call sites, unchanged in shape.** They keep using `new memory_remote(m_props)` + `connect(conn, user, pass)`:
  - `Felix/ConnectionDlg.cpp:67` (File › Connect)
  - `Felix/MemoryWindowFrame.cpp:4328` and `Felix/GlossaryWindowFrame.cpp:1845` (reload `m_loaded_remote_mems` from history with `CredentialReader`)
- `add_by_id` callers: `Felix/App2.cpp:177` (scripting API) and `Felix/MemoryWindowFrame.cpp:4216, 4247` (review match).
- `ConnectionDlg.cpp` `TRACE(password)` (around line 80, inside `OnOK`): **remove** it.
- **Tests.** `Felix/memory_remote_test.cpp` (suite `test_memory_remote`, precondition `requires_prog_id(L"Felix.RemoteMemoryFake")`) and `Felix/record_remote_test.cpp` (suite `test_record_remote`, precondition `requires_prog_id(L"Felix.RemoteRecordFake")`, with one live case and the rest commented out).
- **Python.** `python_tools/MemoryEngine.py`, `python_tools/MemoryEngineFake.py`, `python_tools/test/test_remote_memory.py` and `python_tools/test/test_remote_record.py` (the fake also registers `Felix.RemoteRecordFake`). Also referenced from `python_tools/setup.py`, `setup_fakes.py`, `FakeFelix.py`, `ProfileMemoryEngine.py`, `profile_memengine.py`, `test/profile_*` and `integ/integ_records.py`. Check each with `git grep -n "MemoryEngine"`.

### 4.2 The 14 existing tests and what their replacements must cover

All of these move to the `FakeTransport`. Remove the `requires_prog_id` precondition. Keep each test name, so the suite reports stay comparable, unless the name refers to COM.

| # | Existing test | Behavior to keep |
|---|---|---|
| 1 | `update` | `replace(old, modified)` on a remote memory sends `PUT …/records/{rid}`. `size()` is still 1. |
| 2 | `AddRecord` | `add_record` sends `POST …/records`. `size()` is 1 and `empty()` is false after the info refresh. |
| 3 | `add_by_id_exists` | `add_by_id(1, "source", "trans")` on an existing id returns a record with id 1, source "source", trans "trans", and `size()` is unchanged. |
| 4 | `GetMatchesSize1` | `find_matches` with query "I luv spam" against a single exact hit → 1 match. |
| 5 | `increment_refcount` | A record from a match has refcount 0, and `increment_refcount()` makes it 1. This is local record state, as before. |
| 6 | `GetMatchesMarkup` | Hit "baab", query "aa" → source markup `<span class="nomatch">b</span>aa<span class="nomatch">b</span>`. |
| 7 | `GetTransMatchesMarkupWordAlgoIgnoreCaseQuery` | `find_trans_matches` with the word algorithm and ignore-case, query "NAILED TO THE PERCH." against trans "Nailed to the perch." → 1 match, and query markup equal to the query. Must send `field: "trans"`. |
| 8 | `test_get_best_match_score_0_5` | Hits aaaa/bbbb/cccc, query "aadd" → best score 0.5 (local rescoring). |
| 9 | `test_get_glossary_matches_50` | Gloss min score 50, hit "eggs"/"trans", query "spam, egg, sausage and spam", ignore case → 1 match, source markup `<span class="partial_match1">eggs</span>`, and trans "trans". Must call `/gloss` with `min_score` 0.5. |
| 10 | `is_local` | `is_local()` is false. |
| 11 | `make_match` | `make_match()` carries the memory's id, and its location is the server memory's `name`. |
| 12 | `get_perfect_matches_empty_mem` | No hits → 0 perfect matches. |
| 13 | `get_perfect_matches_two_matches` | Two hits "aaa"/"111" and "aaa"/"222" → 2 perfect matches. |
| 14 | `test_record_remote/set_trans` | `record_remote` is deleted, so replace this with a `memory_remote` test: a record obtained from a match, after `set_trans` and `replace`, sends the new trans in the `PUT` body. |

Tests that need hits not in the fixtures (#4–#9, #13) use `FakeTransport::script(...)` to queue a search/gloss response built in the test. Keep a small helper in `memory_remote_test.cpp` that builds a C5 `{"matches":[…]}` body from (source, trans) pairs. Don't add a second fake.

### 4.3 New tests to write first (red before the implementation)

Write them in `Felix/connection_string_test.cpp` and `Felix/memory_remote_test.cpp`.

- **`connection_string`:** one case per row of the table in §3, including a trailing slash and no trailing slash, the scheme-less form, `https` rejection, garbage, and a non-numeric id.
- **`memory_remote` on `FakeTransport::from_fixtures()`:**
  - `connect` with a 2.x string sends `GET /api/v1/info` and then `GET /api/v1/memories/<id>`, with the parsed id from `connect`.
  - `connect` with credentials sends `POST /login`, and later requests carry `Authorization: Bearer <token>`.
  - **401 relogin (R16):** script a 401 on a search, then a login response, then a search response (scripted responses come before fixture matching, per C7). One relogin happens and the search returns results.
  - **Lookup failure (R17):** `fail_next` on a search makes `find_matches` return 0 matches, throw nothing, and log an error. The same holds for gloss and concordance.
  - **Write failure (R17):** `fail_next` on `add_record`, `replace` and `erase` throws `except::CException`.
  - **`UpdateRecord` 404 → add:** script a 404 on PUT, then expect a `POST …/records`.
  - **Delete 404** is not an error.
  - **Info cache:** two `get_memory_info` reads within 10 s send one `GET /memories/{id}`. A write clears the cache, so the next read sends again.
  - **Connect errors:** each of the five messages in §2, with `not_v1` from a scripted 2.x-style response.

### 4.4 Changes

1. **Add `Felix/connection_string.h/.cpp`** (C7) and its test, both in `Felix.vcxproj` (the `ClCompile`/`ClInclude` pattern used by `update_check.cpp` + `update_check_test.cpp`).
2. **Rewrite `memory_remote`:**
   - **Members.** Replace `CDispatchWrapper m_engine` with `std::shared_ptr<memory_serves_client> m_client`, `long m_remote_id`, and an info cache (`remote_memory_info` + `DWORD` tick of last pull, 10 s lifetime, cleared on every write). Keep `m_conn_str` as the **original** string; it's the history and Credential Manager key (R15/R16).
   - **Constructor.** Replace the ProgID parameter with a client factory: `memory_remote(app_props::props_ptr props, double min_score = 0.5f, transport_ptr transport = transport_ptr())`. A null transport means `std::make_shared<winhttp_transport>()`. The three call sites compile unchanged.
   - **`connect`:** `parse_connection_string`, build the client on `base_url`, `check_server()`, `login` if a user name is non-empty, then `get_memory(id)`. Map failures to the §2 messages and throw `except::CException`, as `connect` does today.
   - **Mapping (design §5.6.4):**
     - `Search`/`ReverseSearch` → `search(on_trans)`
     - `Gloss` → `gloss`
     - `Concordance`/`ReverseConcordance` → `concordance(on_trans)`
     - `AddRecord` → `add_record`, then set the returned id on the caller's record
     - `UpdateRecord` → `update_record`, and on 404 `add_record`
     - `DeleteRecord` → `delete_record`
     - `RecordById` → `record_by_id`
     - `GetInfo`/`Count` → the cached `get_memory`, with `size` as the count and `memtype == L"m"` meaning `is_memory`
   - Results are `record_local`; keep calling `set_cmp_maker(&m_cmp_maker)` on each candidate and keep local rescoring.
   - **Failures:** lookups catch `except::CException` (including `memory_serves_error`), log with `logging::log_error`/`log_exception`, and return empty. Writes let it propagate, with `add_to_message("Error … remote memory")` as now.
   - **`add_by_id(recid, source, trans)`** (per C7): if `record_by_id` finds the record, set source and trans and `update_record`. If not, `add_record` and return the record **with the server-assigned id**. This isn't a behavior change: 2.x's Python client also dropped `id` before adding, so the server always assigned it. Add a test for the not-found path asserting a `POST` with no `id` in the body.
   - Leave `get_records`, `load`, `batch_set_reliability` and the info setters as they are (throw or warn).
3. **Delete** `Felix/record_remote.h/.cpp/_test.cpp` and their `Felix.vcxproj` entries (`.vcxproj.filters` too, if listed). Remove `#include "record_remote.h"` from `memory_remote.h`. `git grep -n record_remote` must return only docs.
4. **`ConnectionDlg.cpp`:** delete `TRACE(password)`. Don't change the dialog otherwise; #93 is out of scope.
5. **Delete** `python_tools/MemoryEngine.py`, `MemoryEngineFake.py`, `test/test_remote_memory.py` and `test/test_remote_record.py`. Remove or adjust references in `python_tools/setup.py`, `setup_fakes.py` and the profiling/integration scripts found by `git grep -n "MemoryEngine"`. If a script exists only for these servers, delete it. Otherwise cut the reference and note it. Add a comment on [#14](https://github.com/ginstrom/felix-cat/issues/14) **only if the maintainer approves posting** (it's an outward action); otherwise put the suggested comment text in the execution record.
6. **BUILDING.md:**
   - Replace the "14 skipped … need the fake COM servers" text (around lines 140–145 and 422) with: remote-memory tests run against `FakeTransport` and the vendored fixtures in `TestData/memory_serves/v1/`, with no Python needed.
   - Update the "Last run" counts from your full run.
   - Remove `Felix.RemoteMemoryFake` from the `requires_prog_id` description if it's the only example.

**Exclusions:** no change to the Connect dialog's UI or resources (#93), no memory picker, no HTTPS, no async calls. No change to C7 signatures (see §3). Don't edit the server repo.

### 4.5 Invariants

- `m_conn_str` is the user's original string, so `m_loaded_remote_mems` history and `CredentialReader(filename)` keys keep matching.
- No code path loads a COM class for remote memories. `git grep -n "Felix.Remote"` returns only docs and the release notes.
- `memory_serves_client` is the only code that builds URLs or JSON. `memory_remote` never touches `http_request`.

## 5. Verification

Build and run:

```powershell
msbuild Felix\Felix.vcxproj /p:Configuration=Testing /p:Platform=Win32 /m
powershell -ExecutionPolicy Bypass -File tools\run-test-suites.ps1 -Only test_memory_remote,test_connection_string,test_memory_serves_client
powershell -ExecutionPolicy Bypass -File tools\run-test-suites.ps1
```

Build the resource DLLs and `Unicode_Debug` first if `Felix\Unicode_Debug\lang\` is missing (BUILDING.md §5). The suite name for the new parser tests is whatever `BOOST_AUTO_TEST_SUITE` you give it; use `test_connection_string`. The full run is long: run it in the background and read the summary tail of `Felix\Testing\test-results\summary.csv`.

Expected results:

- The new tests in §4.3 fail before the implementation (record which ones and how) and pass after.
- All 14 behaviors in §4.2 pass.
- Full run: 0 failed and **0 skipped** (A11); the previous total was 2282 passed, 14 skipped.
- `Unicode_Release|Win32` builds (`msbuild Felix\Felix.vcxproj /p:Configuration=Unicode_Release /p:Platform=Win32 /m`).
- `git grep -n "record_remote\|Felix.RemoteMemory\|Felix.RemoteRecord\|MemoryEngine"` shows only docs, release notes and design/plan files.
- **Manual, if a step 07 server is runnable locally:** connect a `Unicode_Debug` Felix to `http://127.0.0.1:8765/api/mems/1/`, look up a segment, and register a translation. Otherwise this is left to step 13; say so.

Isolation: tests use only `FakeTransport`, with no sockets. The single WinHTTP integration test belongs to step 11.

## 6. Completion criteria

- [ ] `connection_string` added with tests covering every table row.
- [ ] `memory_remote` uses `memory_serves_client`. The three call sites compile unchanged and the `TRACE(password)` line is gone.
- [ ] `record_remote` files and the Python COM servers/tests are deleted, with references cleaned up.
- [ ] The 14 behaviors plus the new R16/R17/404/cache/error-message tests pass. Full suite run: 0 failed, 0 skipped. Counts recorded in `log.md`.
- [ ] BUILDING.md updated.
- [ ] The `add_by_id` not-found path is tested (POST, server-assigned id).
- [ ] One commit on `feature/memory-serves-client` with message prefix `[12]`. Its message carries no AI attribution lines. Nothing pushed.
- [ ] The index row for 12 is set to `done` with the commit hash.

## 7. Execution record

### Engineer record (2026-12-05)

Commits (felix-cat, `feature/memory-serves-client`, prefix `[MS-12]` as the orchestrator asked, not `[12]`): see "Commits" at the end of this record.

**What was built**

- `Felix/connection_string.{h,cpp}`: `connection_target` / `parse_connection_string` (C7). Accepts the three path forms with or without `http://` and with one optional trailing `/`. Scheme and path are matched case-insensitively and surrounding spaces are trimmed; the host is kept as typed. `https://` → "Memory Serves 3.0 doesn't support HTTPS yet."; anything else (other scheme, no host, non-numeric port, unknown path, extra path segments, id that isn't 1–9 digits or is 0) → "That isn't a Memory Serves connection string."
- `Felix/memory_remote.{h,cpp}` rewritten on `memory_serves_client`:
  - Constructor `memory_remote(props, min_score = 0.5f, transport_ptr transport = transport_ptr())`; null means `std::make_shared<winhttp_transport>()`. The three call sites compile unchanged.
  - Members: `m_transport`, `std::shared_ptr<memory_serves_client> m_client`, `m_base_url`, `m_remote_id`, and the info cache (`remote_memory_info m_info`, `DWORD m_info_tick`, `bool m_info_read`, all `mutable` because the `MemoryInfo` getters are const). `m_conn_str` stays the original string (history and Credential Manager key).
  - `connect`: parse → **new client** → `check_server` → `login` if a user name is given → `get_memory(id)` (this read fills the info cache). Errors map to the design §4.3 messages: transport failure at any stage → "Could not reach Memory Serves at <host:port>."; `not_v1` → the 2.x message; 401 (bad login, or an anonymous read of a memory that needs a login) → "The user name or password is wrong."; 403 → "This user can't read that memory."; 404 → "There is no memory with ID <id> on this server."; any other server error keeps the server's message. `ConnectionDlg::OnOK` still appends its own hint (`IDS_CHECK_USER_AND_PASS` / `IDS_CHECK_LOGIN`), unchanged.
  - `login` (public, no other callers): also builds a new client before logging in.
  - Lookups (`get_match_candidates`, `get_rmatch_candidates`, `get_glossary_matches`, `perform_search`, `get_perfect_matches`, `record_exists`, and so `get_best_match_score`, `find_matches`, `find_trans_matches`) catch `except::CException` (including `memory_serves_error` and "not connected"), log with `log_error` + `log_exception`, and give no remote results. Results are `record_local` with `set_cmp_maker(&m_cmp_maker)`, rescored locally as before.
  - Writes clear the info cache first, then let the exception propagate with the existing `add_to_message` texts (unchanged wording, including the old "Error adding record to remote memory" on a failed update).
    - `add_record`: default context as before; `client->add_record`; the returned id is set on Felix's record. 201 and 200 (existing key) are handled the same way: the client's `check_status` accepts any 2xx and returns the server's record.
    - `replace(old, new)`: `new->set_id(old->get_id())`, `update_record`; on 404, `add_record` and set the new id.
    - `erase`: `delete_record` (404 is success in the client).
    - `add_by_id`: `record_by_id`; found → set source/trans, `replace(rec, rec)` (PUT), return it; not found → new `record_local`, `add_record` (POST without `id`), return it with the server's id.
  - Info: `size`/`get_count` = `size`, `is_memory` = `memtype == L"m"`, `get_location` = `name` (falls back to `m_conn_str` if the name is empty), the other getters read the cached fields. Cache lifetime 10 s (`INFO_LIFETIME_MS`, `GetTickCount` difference, wrap-safe). A failed read is logged, keeps the last info, and also waits out the lifetime, so a server that is down isn't asked again (and waited for, up to the timeouts) on every getter. Not connected → empty info, no request, no log.
  - `get_record_at` returns an empty `record_local`. `get_records`, `load`, `batch_set_*`, the info setters etc. unchanged (throw or warn).
- `Felix/memory_serves_client.cpp`: `send_once` no longer sends the token to `/info` either (carry-over 1).
- `Felix/ConnectionDlg.cpp`: `TRACE(password)` removed; nothing else changed.
- Deleted: `Felix/record_remote.{h,cpp}`, `Felix/record_remote_test.cpp`, and their entries in `Felix.vcxproj`, `.filters`, and the legacy `Felix/Felix.vcproj` and `Test_Felix/Test_Felix.vcproj`.

**Carry-overs from step 11**

1. `/info` token: test `test_memory_serves_client/check_server_after_login_sends_no_token` (red in #77/#79 with the fake's 599, green in #81). Fixed in `send_once`. `memory_remote` itself never calls `check_server` after a login (it makes a new client per connect), but the client is now safe either way.
2. Stale identity: a new `memory_serves_client` per `connect` and per `memory_remote::login`, assigned before the login is tried. Tests `a_failed_reconnect_as_another_user_drops_the_old_token` and `a_failed_login_as_another_user_drops_the_old_token`: after the failed attempt, the next request carries no `Authorization`.
3. Fixtures 22 (`forbidden-delete-anon`) and 23 (`unauthenticated-bad-token`) are used only as **scripted responses** (`fake->script(fake->fixture(...).response)`), so their Authorization headers never decide a match. Memory 2 has no fixture for `GET /memories/2` with a token, so the glossary tests script the second entry of `memories-list`. All connected tests log in as `translator`, because `memory-get` and the record fixtures need a Bearer token; anonymous connect tests script `info` + `memory-get`.
4. Server id: `add_record` copies `added->get_id()`; test `add_record_existing_key_takes_the_existing_id` scripts `record-add-existing` (200, id 2); `add_record_sets_the_server_id` checks a 201 and that no `id` is sent.
5. Dates: `get_created_on`/`get_modified_on` convert the server's UTC text with `parse_wire_time` + `utc_to_local` and format it with `misc_wrappers::date::get_date_time_string()` (`yyyy/MM/dd HH:mm:ss`, local time). That is how local memories store `created_on` (`memory_header::set_created_on_to_local_time`), what the memory manager templates show as text, and what `CComMemory::get_CreatedOn` parses back with `misc_wrappers::date(wstring)`. Text that isn't the wire form is shown unchanged. Tests `info_dates_are_shown_as_local_time`, `an_info_date_that_isnt_a_wire_time_is_shown_unchanged`.
6. `/login` still never sends a token: `connect_with_credentials_logs_in_and_later_requests_carry_the_token` and `login_again_sends_the_new_token` check `Authorization` is absent on `/login`.
7. BUILDING.md: last-run paragraph replaced (no skipped tests, FakeTransport + `TestData\memory_serves\v1\`, no Python), counts updated, the "14 skipped" bullet under "Not done yet" removed, and a **Proxies** paragraph after "Update check": the Memory Serves transport uses `WINHTTP_ACCESS_TYPE_NO_PROXY`, the update check keeps `WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY`.

**Tests**

`test_connection_string` (11 cases): every row of design §5.6.3 (v1 with/without trailing slash, `api/mems` with/without, `jsonapi/mems` with/without, no scheme, case and spaces), `https` rejection, 11 garbage strings, 5 bad ids.

`test_memory_remote` (62 cases, 195 assertions), all on `FakeTransport::from_fixtures()`; scripted hits via a `matches_response` helper in the test file (no second fake):

| Area | Cases |
|---|---|
| The 14 kept behaviours (§4.2) | `update`, `AddRecord`, `add_by_id_exists`, `GetMatchesSize1`, `increment_refcount`, `GetMatchesMarkup`, `GetTransMatchesMarkupWordAlgoIgnoreCaseQuery` (checks `field: "trans"`), `test_get_best_match_score_0_5`, `test_get_glossary_matches_50` (checks `/gloss`, `min_score` 0.5), `is_local`, `make_match` (location "Printer manual"), `get_perfect_matches_empty_mem`, `get_perfect_matches_two_matches`, `set_trans` (replaces `test_record_remote/set_trans`: new trans in the PUT body) |
| Connect | 2.x string → `GET /api/v1/info` then `GET /api/v1/memories/1`; original string kept as `m_conn_str`/`get_fullpath`; parsed id used; credentials → `POST /login` without token, later requests `Bearer fake-token`; info fields; glossary `is_memory()` false |
| Connect errors | unreachable (at `/info` and during login), 2.x HTML → not v1, wrong password, anonymous 401, 403, 404 (id 99 fixture), https and garbage rejected before any request |
| R16 | scripted 401 → login → search: one re-login with the remembered password, results returned |
| R17 lookups | `fail_next` on search, reverse search, gloss, concordance, best score, perfect matches, record_exists, plus a 500 on search: no throw, no results, `ERROR` logged |
| R17 writes | `fail_next` on add (message keeps the transport text and "Error adding record to remote memory"), replace, erase; 409 on update and 403 on delete throw |
| Edge cases | PUT 404 → POST, new id set; delete 404 is success; DELETE to the record id; default context sent; `add_by_id` not found → POST without `id`, server id 23 returned |
| Info cache | reads within the lifetime send nothing after connect; a write makes the next read send again; a failed read keeps the last info, logs, and isn't retried at once; not connected → no requests |

`test_memory_serves_client`: one new case (above), 63 in all.

Not tested automatically: the 10-second expiry itself (no injectable clock; it is a `GetTickCount` comparison). No live server run in this step: the manual check against a step 07 server is left to step 13.

**Python cleanup** (`git grep -n "MemoryEngine"` / `Felix.Remote`)

- Deleted (they exist only for the remote COM servers): `python_tools/MemoryEngine.py`, `MemoryEngineFake.py`, `setup_fakes.py` (built the fake COM exe), `ProfileMemoryEngine.py`, `profile_memengine.py` and its `profile_memengine.stats`, `integ/__init__.py` + `integ/integ_records.py` (the package was "Integration tests for Memory Serves"), `test/test_remote_memory.py`, `test/test_remote_record.py`, `test/test_memory_engine.py`, `test/test_mem_engine_record.py`, `test/profile_memory_engine.py`, `test/profile_mem_engine_record.py`.
- Cut, not deleted: `setup.py` (also builds the other Python tools) no longer imports or packages `MemoryEngine`; `felix_prefs` takes its version from `FelixUtilities` instead of `MemoryEngine`, and the py2exe name/dist folder `MemoryEngine` became `PythonTools`. `FakeFelix.py`: `FelixMatchFake` starts with `Record = None` instead of a `Felix.RemoteRecordFake`. `ProfileExcel.py`: `test_felix` uses `FakeFelix.App` as its arbitrary COM object, and the two lines that set `CurrentMatch.Record` to `Felix.RemoteRecordFake` are gone. These are Python 2 + pywin32 scripts that nothing builds or runs (BUILDING.md, issue #14); I couldn't run them.
- `.hgignore`: the two `python_tools/MemoryEngine*` lines removed. `common/test_paths.h`: `requires_prog_id` and its helper `prog_id_registered` deleted in review round 1 (maintainer decision; nothing else used them), and the BUILDING.md mention with them.
- `git grep -n "record_remote\|Felix.RemoteMemory\|Felix.RemoteRecord\|MemoryEngine"` now matches only `docs/`.
- Suggested comment for [#14](https://github.com/ginstrom/felix-cat/issues/14) (not posted; posting needs the maintainer's approval):

  > Felix no longer needs Python for Memory Serves. The remote-memory COM servers (`python_tools/MemoryEngine.py`, `MemoryEngineFake.py`) and their Python tests and profiling scripts are deleted; Felix talks to Memory Serves 3 through a native HTTP client (`Felix/memory_serves_client`, `Felix/memory_remote`), and the remote tests run against a C++ fake transport with no Python installed. The other Python 2 tools listed here (Rule Manager, shortcut/abbreviation editors, Word/Excel translation history) are unchanged and still unbuilt.

**Deviations and notes**

1. Commit prefix `[MS-12]` and several commits, per the orchestrator's brief, instead of "one commit with prefix `[12]`".
2. No C7 signature changed. `memory_remote`'s private members and `INFO_LIFETIME_MS` are additions; `convert_candidates(CComVariant)` and the public `m_engine` are gone.
3. Info getters no longer throw on a failed read (the COM version did): they log and keep the last info, so a server outage doesn't put dialogs in the memory list. Design §4.4's "for writes, Felix also prompts once for credentials in the Connect dialog" is **not** done: this step's task file forbids dialog changes (#93); a failed write shows the error as before. Maintainer decision (review round 1): for 3.0, a failed write showing the existing error is acceptable, and the §4.4 credentials prompt is not required.
4. `fileTestCase_bom_size` is a top-level test case, which `run-test-suites.ps1` lists with Ran 0; it passes (4 assertions). Totals below count it.

**Runs** (runlog store; state = commit[+dirty hash])

| What | Result | Run |
|---|---|---|
| Red build: new tests, `connection_string` stub (returns an empty target), `memory_remote` stub (every method a no-op), the client unchanged | build ok | #76 |
| Red tests, first try | `test_connection_string` 11/11 failed; `test_memory_serves_client` 1 failed (`check_server_after_login_sends_no_token`, the fake's 599); `test_memory_remote` aborted in its first case (a test helper read `requests.back()` of an empty list), so the rest were bare passes. `last()` now `BOOST_REQUIRE`s a request | #77 |
| Red tests, after that fix | `test_connection_string` 11/11 failed; client 1 failed (as above); `test_memory_remote` 56 of 62 failed. The 6 that passed against the stubs: `is_local`, `connect_keeps_the_original_string_as_the_key`, `a_failed_best_score_lookup_is_zero`, `a_failed_perfect_match_lookup_is_empty`, `a_failed_record_exists_lookup_is_false`, `a_memory_that_isnt_connected_has_no_info_and_no_matches` (a do-nothing stub satisfies them; they guard against throwing) | #78 (build), #79 |
| Green: build; the three suites | ok; 136 cases (62 + 11 + 63), 0 failed | #80, #81 |
| Build after the Python cleanup | ok | #82 |
| Full suites (uncommitted tree) | 315 suites, 2603 cases passed, 0 failed, **0 skipped**, 8119 assertions | #83 |
| `Unicode_Release\|Win32` (uncommitted tree, same code) | exit 0; no warnings in the new or rewritten files | #84 |
| **At clean `31ea345`**: Testing build | exit 0 (up to date: the binaries were built from this source in #82) | #85 |
| `-Only test_memory_remote,test_connection_string,test_memory_serves_client` | 136 cases (62 + 11 + 63), 0 failed, 0 skipped | #86 |
| Full `tools\run-test-suites.ps1` | 315 suites, 2603 cases passed (the runner prints 2602: it lists the top-level case `fileTestCase_bom_size` with Ran 0), 8119 assertions, 0 failed/crashed/timed out, **0 skipped** (A11; was 14) | #87 |

A11 evidence: nothing in the C++ tree or project files names `python_tools`, and `git grep -n "record_remote\|Felix.RemoteMemory\|Felix.RemoteRecord\|MemoryEngine"` matches only files under `docs/`. `docs/CODE_SIGNING_POLICY.md` named `Felix.RemoteMemory` too; the orchestrator reworded it with the maintainer's approval (`24832eb`, corrected after review round 2).

**Commits:** `ed1843b` client `/info` without token; `6a22b33` `connection_string`, `memory_remote` rewrite, tests, `record_remote` deleted; `c5b625a` Python COM servers removed, BUILDING.md; `31ea345` this record; and the docs-only commit adding these final runs.

### Review round 1 fixes (2026-12-05)

| Finding | Fix | Red / green |
|---|---|---|
| `Felix.vcxproj.filters:262` had a literal TAB in `Source Files<TAB>ests` (my edit script turned `\t` into a tab) | Restored `Source Files\tests`. No `<Filter>` in the file contains a tab now, and no added line in the branch diff contains a control character | – |
| `add_by_id_exists` didn't check the PUT body | Asserts the PUT to `/records/1` carries `source: "source"` and `trans: "trans"` | Red under the reviewer's mutation (`set_source`/`set_trans` moved after `replace`): #95. Green: #97 |
| `update_conflict_throws` passed even if a 409 fell through to add | Asserts no `POST …/records` after the 409 and that the message keeps the server's "Another record in this memory has that key" text | Red under the reviewer's mutation (`!= 404 && != 409`): #95. Green: #97 |
| Maintainer: delete `requires_prog_id` | Deleted it and `prog_id_registered`, which only it used, from `common/test_paths.h`, and the BUILDING.md mention. No other code referred to either | Build #96 |

Both mutations were applied together for one red build (#94) and run (#95): exactly `add_by_id_exists` and `update_conflict_throws` failed, 60 cases ran. Then `memory_remote.cpp` was restored byte for byte from a copy.

Maintainer decision recorded above (deviation 3): for 3.0 a failed write showing the existing error is acceptable; the §4.4 credentials prompt is not required. `docs/CODE_SIGNING_POLICY.md` was reworded by the orchestrator (`24832eb`), not in this step's commits; review round 2 found it overstated credential storage and omitted startup reconnects, corrected with the maintainer's approval. Review round 2 (#101-#104): code clean.

Commits: `ce24c20` tests and filters tab; `382acb3` `requires_prog_id` deleted; plus this record.

Final runs at clean `68fbd6b`: Testing build #98 (up to date, built from this source in #96); `test_memory_remote`, `test_connection_string`, `test_memory_serves_client` #99 (136 cases, 0 failed); full `tools\run-test-suites.ps1` #100 (315 suites, 2603 cases passed, 8124 assertions, 0 failed, **0 skipped**). BUILDING.md's assertion count is updated to 8124 in the docs-only commit that adds this paragraph.

### F-B: Search Memory window found nothing in remote memories (2026-12-05)

Found by step 13 in the VM: with a Memory Serves 3.0 memory connected, File › Search Memory said "No Matches" for words in the memory, and the server got no request. Concordance from the menu worked.

**Root cause.** The suspicion that `memory_remote::perform_search` was at fault was wrong: the Search window never calls it. `CSearchWindow::get_search_matches` calls `search_runner::get_matches` only `if (mem->is_local())`, because `get_matches` walks `mem->get_records()`, which remote memories don't have (`get_records` throws). That check is in the imported 3.0.x source (`f5fa89e`), so the COM version never searched remote memories in this window either. It is not a step 12 regression. The window uses search terms (`m_search_runner`), not `search_query_params`; the terms are untagged text, `source:`, `trans:`, `context:`, `created-by:`, `modified-by:`, dates, numbers, `validated:`, `regex:` and `mem:`/`gloss:`. Local memories are filtered with `get_matcher` over every record.

**Fix: best effort over v1.** The C7 client has no method that lists a memory's records. The server has one: a paged `GET /api/v1/memories/{id}/records` (contract fixture `07-records-page`). It is not used here, because every search refresh would download the whole memory. v1 also has no regex search. So `search_runner::get_remote_matches` works like this:
- It takes the **longest plain-text term** (round 2; it was the first): untagged, `source:` or `trans:`, not `regex:`, not empty or `*`. On a tie, the first one wins. A longer term narrows the server's answer most, so the `max_results` cap cuts less.
- It asks the memory's `perform_search` with it. That means concordance on source, on trans, or both for an untagged term.
- It drops duplicates by record id, then filters the candidates with **every** term, exactly as for local memories, and builds matches as `get_matches` does: memory id, location and trans markup.
- `CSearchWindow::get_search_matches` calls it for non-local memories.

Failures are logged by `perform_search` and give no results (R17).

**Limits (documented in `match_filters.h`):**
- Concordance returns at most the server's `max_results` records per field (20 in the fixtures), first by id, so a remote search can miss records. Since round 2, `memory_remote` logs a warning, "remote search results may be incomplete (server result limit reached)", when a field's answer has `max_results` records or more.
- An untagged term matches context locally, but the server searches only source and trans.
- A memory with `normalize_case` off matches case-sensitively on the server, while the local filter ignores case. A term in the wrong case can find nothing remotely.
- The server matches tag-stripped text, so a term containing markup (for example `<b>`) finds nothing remotely.
- A search made only of tag terms or regex terms asks the server nothing and shows nothing from remote memories. That is the old behaviour.
- Replace (`get_replace_matches`) is unchanged and still local only.
- Inactive remote memories are not searched: `memory_remote::perform_search` returns at once when the memory is not active. That matches concordance. The maintainer chose to leave it as documented.
- The window waits for the server. In the worst case it freezes until the transport timeouts end the request. The maintainer chose to leave it as documented.

**Tests:** new suite `test_search_window_remote` in `Felix/SearchWindow_test.cpp`, 8 cases. It drives `CSearchWindow::get_search_matches` with a `memory_remote` on `FakeTransport::from_fixtures()` in a `FelixModelInterfaceFake`.
- "please" → concordance source (scripted empty) and trans (the `concordance-trans` fixture) → 3 matches with the memory's id and name.
- `source:用紙トレイ` → one source request (the `concordance-source` fixture) → 2 matches.
- `trans:please` → one trans request → 3 matches.
- "please" + "printer" + `reliability-gt:1` → record 3 only.
- A record found in both fields is shown once.
- Tag-only, regex-only and `source:*` terms ask nothing.
- A `mem:` filter for another memory asks nothing.
- Transport failures give 0 matches and don't throw.

No new contract exchange was needed. The empty source answers and the duplicate record are scripted responses.

| What | Result | Run |
|---|---|---|
| Red: build with the new tests, no fix | ok | #107 |
| Red: `test_search_window_remote` | 5 of 8 failed (no concordance request, 0 matches). The 3 "asks nothing"/"fails quietly" cases passed: the unfixed window asks nothing for any term | #108 |
| Green: build; `test_search_window_remote`, `TestCSearchWindow`, `test_memory_remote`, `test_connection_string`, `test_memory_serves_client` | ok; 169 cases, 0 failed | #109, #110 |

Commit: `9c800b3`. The final runs at a clean HEAD and the installer are recorded below.

F-B final runs at clean `7fa79d7`:
- Testing build #111. It was up to date: #109 built this source.
- `test_memory_remote`, `test_connection_string`, `test_memory_serves_client`, `test_search_window_remote` and `TestCSearchWindow` #112: 169 cases, 0 failed.
- Full `tools\run-test-suites.ps1` #113: 316 suites, 2611 cases passed, 8155 assertions, 0 failed, **0 skipped**.

Installer for the step 13 recheck: `tools\build-installer.ps1 -Unsigned -NoRegister` at `7fa79d7`, runlog #114 (exit 0, 3m53s). The result is `setup\Output\Felix_Setup_3.0.2.exe`, 28,831,705 bytes, SHA-256 `fdca5e4ebd011568692008a03d957c7dd959d22781a49f8cedd9103e88cdbf74`. It is unsigned. The version is 3.0.2 because `FelixSetup.iss` is not bumped.

### F-B round 2 (2026-12-05)

Maintainer decision: keep the best-effort remote search, with these changes, test-first.

1. **Longest term.** `get_remote_matches` sends the longest plain, `source:` or `trans:` term, not the first. Tests: `the_longest_text_term_goes_to_the_server` ("tray", "please" sends "please") and `a_longer_tagged_term_beats_a_shorter_plain_one` ("tray", `trans:please` sends one trans request). `every_term_filters_the_server_candidates` now uses "turn", "please", `reliability-gt:1`, so the longer "please" is sent.
2. **Result-limit note.** The client learns `max_results` from `GET /info`. Concordance requests send no limit: the server applies its own. `memory_serves_client` gains `size_t max_results() const` (0 until `check_server` has read a positive number). This is an addition to C7. `memory_remote::perform_search` logs the warning above when a concordance answer has at least `max_results` records. Tests:
   - `test_memory_serves_client`: `check_server_learns_max_results` (0 before, 20 from the fixture), `max_results_stays_unknown_without_a_number`;
   - `test_memory_remote`: `a_concordance_at_the_server_limit_logs_a_note` (source), `a_trans_concordance_at_the_server_limit_logs_a_note`, `a_concordance_under_the_server_limit_logs_no_note` (19 records).
3. **Limits.** The `normalize_case` and markup limits are added to `match_filters.h` and to the list above.
4. **Test gaps.** `a_term_the_server_cant_search_is_skipped_for_a_later_one` (`trans:regex:^Please`, then "please"), `a_mem_filter_naming_this_memory_still_asks_the_server` (`mem:printer`), and `a_failed_server_search_gives_no_matches` now checks that an error is logged. These three passed before the fix: they cover existing behaviour.
5. **Record wording.** The "records list" sentence above is corrected.
6. **No change.** The timeout-bounded freeze and the inactive-memory skip are recorded above.

| What | Result | Run |
|---|---|---|
| Red: build with the new tests and a `max_results()` stub returning 0 | ok | #119 |
| Red: the five suites | 6 failed: the 3 longest-term cases in `test_search_window_remote` (first term sent), the 2 at-limit note cases in `test_memory_remote`, `check_server_learns_max_results` | #120 |
| Green: build; the five suites | ok; 178 cases, 0 failed | #121, #122 |

Commit: `da3326d`.

F-B round 2 final runs at clean `32e869f`:
- Testing build #123. It was up to date: #121 built this source.
- `test_memory_remote`, `test_connection_string`, `test_memory_serves_client`, `test_search_window_remote` and `TestCSearchWindow` #124: 178 cases, 0 failed.
- Full `tools\run-test-suites.ps1` #125: 316 suites, 2620 cases passed, 8180 assertions, 0 failed, **0 skipped** (from the suite blocks; the runner's own summary counts 2619 cases with assertions).

Installer for the step 13 recheck: `tools\build-installer.ps1 -Unsigned -NoRegister` at `32e869f`, runlog #126 (exit 0, 2m18s). The result is `setup\Output\Felix_Setup_3.0.2.exe`, 28,833,554 bytes, SHA-256 `12ba7d5f4ac657f82c632c527bff644672c32c228b3af96f89665d2eea98469c`. It is unsigned, still version 3.0.2.

### F-B round 3 (2026-12-05)

The round 2 review was clean. Two small fixes, non-blocking, test-first:

1. **`login` reads the server info.** `memory_remote::login` made a new client but never called `check_server`, so `max_results` stayed 0 after a login and the limit note never appeared. Nothing in the product calls `login` today. `login` now calls `check_server` before logging in. Its errors map as in `connect` (the shared helper in `memory_remote.cpp`): a 2.x server and an unreachable server give the same messages. Test: `after_login_a_concordance_at_the_server_limit_logs_a_note` in `test_memory_remote`.
2. **Tie-breaking.** The longest-term choice compares trimmed lengths (`boost::trim_copy`), so spaces at the ends can't make a term win. Tests in `test_search_window_remote`:
   - `of_two_terms_the_same_length_the_first_goes_to_the_server` ("tray", "turn" sends "tray");
   - `trailing_spaces_dont_make_a_term_longer` ("turn", "tray" with three trailing spaces sends "turn").

| What | Result | Run |
|---|---|---|
| Red: build with the new tests | ok | #131 |
| Red: the five suites | 2 failed: `after_login_a_concordance_at_the_server_limit_logs_a_note` and `trailing_spaces_dont_make_a_term_longer`. The same-length test passed, because it covers existing behaviour | #132 |
| Green: build; the five suites | ok; 181 cases, 0 failed | #133, #134 |
| Mutation probe: `>` changed to `>=` in the length check (reverted) | both tie-break tests failed | #135, #136 |

Commit: `82933c1`.

F-B round 3 final runs at clean `68747cd`:
- Testing build #137. It was up to date: #133 built this source.
- `test_memory_remote`, `test_connection_string`, `test_memory_serves_client`, `test_search_window_remote` and `TestCSearchWindow` #138: 181 cases, 0 failed.
- Full `tools\run-test-suites.ps1` #139: 316 suites, 2623 cases passed, 8189 assertions, 0 failed, **0 skipped** (from the suite blocks; the runner's own summary counts 2622 cases with assertions).

No new installer: these changes don't touch what the VM tests.
