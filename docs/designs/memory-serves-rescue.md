# Design: Rescue Memory Serves (Python 3 server, JSON API, native Felix client)

## 1. Purpose and status

**Feature.** Bring Memory Serves, Felix's server for sharing memories and glossaries over an office network, back into use with Felix 3.x.

**Problem.** Memory Serves 2.1.3 (2015) is Python 2. Felix reaches it through a Python 2 + pywin32 COM server (`Felix.RemoteMemory`) that the 3.x installer doesn't ship, so **File › Connect does nothing useful in Felix 3.x**. The old client and server also exchange `cPickle` data over HTTP, which lets anyone who controls the server, or the network path to it, run code on every translator's PC.

**Outcome.**

1. Memory Serves 3.0 runs on Python 3 in its own repository and has its own installer.
2. It speaks only a documented JSON API (v1). The pickle API is gone.
3. Felix connects through a native C++ client (WinHTTP + Boost.JSON) with no Python and no COM.
4. Existing Memory Serves 2.x data is imported automatically.
5. The separate Memory Serves Exporter is retired, because the server's own export covers it.

**Status: ready for planning,** with decisions recorded as assumptions in §8. None of the open questions blocks Phase 1. Q1 (repo owner) and Q2 (default anonymous privileges) must be settled before the first public release.

Decided before this design (by the maintainer): Memory Serves goes in its own repository with its own installer, not a checkbox in the Felix installer. The Felix-side client ships in Felix with no option.

## 2. Requirements and scope

### Requirements

**Server (new repo)**

| ID | Requirement |
|---|---|
| R1 | The server runs on CPython 3.12+ on Windows 10/11 x64. No Python 2 code or dependency remains. |
| R2 | It serves the JSON API v1 defined in §5.3 at `/api/v1/`. Request and response bodies are UTF-8 JSON. Nothing on the wire is pickled. |
| R3 | The old `/api/...` (pickle) and `/jsonapi/...` endpoints are removed. A request to them returns HTTP 410 with a JSON error naming the v1 base URL. |
| R4 | The web UI keeps the 2.1.3 features: browse, view, add, edit and delete records; create, edit and delete memories and glossaries; search and global search/replace; upload; download as Felix XML and TMX; users, roles and privileges; preferences; log. |
| R5 | Data is stored in SQLite, and each write is committed before the response is sent. A crash or power cut loses no acknowledged write. (2.1.3 kept everything in RAM and saved every 10 minutes.) |
| R6 | On first start, the server imports 2.x data (`data.pk` pickle snapshot, or the older SQLAlchemy `data.db`) from the data folder without changing the originals. It reports counts of imported memories, records and users. |
| R7 | Fuzzy and glossary candidate selection uses the same normalization and score formula as Felix (§5.5), so the server never drops a record that Felix would score at or above `min_score`. |
| R8 | Passwords are stored with a salted, slow hash (`hashlib.scrypt`). Imported MD5 hashes keep working and are rehashed at the next successful login. |
| R9 | Web pages escape record text by default and allow only a fixed set of formatting tags. State-changing web forms are protected against CSRF. The `backdoor` quit endpoint is removed. |
| R10 | Export (folds in Memory Serves Exporter): any memory or glossary can be downloaded as Felix XML or TMX through the web UI and through the API (`tm_read`). An admin can download every memory and glossary in one ZIP. |
| R11 | A Windows installer `MemoryServes-Setup-<version>.exe` installs the server. It offers start-at-login and an inbound firewall rule for the port as options, and upgrades a 2.1.3 install in place without touching its data. |
| R12 | CI on every push runs the tests. A version tag builds the installer and attaches it with `SHA256SUMS.txt` to a draft GitHub release, unsigned, following [unsigned-releases.md](unsigned-releases.md). |

**Felix client (this repo)**

| ID | Requirement |
|---|---|
| R13 | Felix connects to Memory Serves 3.x through a native C++ client. It no longer uses `Felix.RemoteMemory`, `Felix.RemoteRecord`, or anything in `python_tools`. |
| R14 | Remote memories and glossaries keep their 3.0.x behavior in Felix: TM search, reverse search, glossary lookup, concordance and reverse concordance, add, update, delete, and the memory info shown in Felix. |
| R15 | Felix accepts the old connection strings (`http://host:port/api/mems/<id>/`, `.../jsonapi/mems/<id>/`) and the new form (`http://host:port/api/v1/memories/<id>`). Remote memories saved in Felix's history reconnect after upgrading. |
| R16 | The username and password are still remembered in Windows Credential Manager, keyed by connection string, as they are now. When the server returns 401 because its session tokens were lost (for example after a restart), Felix logs in again once with the remembered credentials and retries. |
| R17 | Failure behavior: if a lookup (search, gloss, concordance) fails, Felix logs the error and returns no remote results for that lookup, without a modal dialog. If a write (add, update, delete) fails, Felix tells the user the change wasn't saved. |
| R18 | The client is tested in the normal C++ suites against one shared fake HTTP transport that serves the contract fixtures (§5.4). The 14 remote tests that are skipped today now run on every machine, including CI. |

### Quality constraints

- **Contract first.** `docs/api/v1.md` in the server repo is the source of truth. felix-cat holds a pinned copy of the spec and fixtures (§5.4). A change to the API is a change to that spec first.
- **Lookup speed.** A remote TM search must not make the Word add-in feel slower than 2.x did. Target: server-side p95 under 300 ms for one search over a 100,000-record memory on an ordinary office PC. Felix's HTTP timeouts are 5 s to connect and 15 s to receive (§5.6).
- **Small dependency set.** CherryPy, Mako, rapidfuzz, nh3 and pywin32 at runtime; pytest at test time; PyInstaller to package. Each is pinned in `requirements*.txt` with hashes.
- **Data safety.** The import never modifies or deletes 2.x files. Upgrading never deletes the data folder.

### Non-goals

- HTTPS on the server. Memory Serves stays a LAN service over plain HTTP, as before; the security consequences are spelled out in §6.3. TLS can be added later behind a reverse proxy or natively.
- Running as a Windows service. It stays a tray application, with an option to start at login, as in 2.1.3. A service mode is a candidate for later.
- Picking a memory from a list in Felix's Connect dialog. The user still pastes a connection string. The API supports listing (`GET /memories`) so this can come later.
- Compatibility with Felix 1.x/2.x clients. Those clients speak only pickle; they keep using a 2.1.3 server (§6.1).
- AnalyzeAssist, segmenter and Terminology Aligner.
- Fixing the Connect dialog's caption and Cancel bugs ([#93](https://github.com/ginstrom/felix-cat/issues/93)). They're independent and can land before or after.
- Offline caching of remote memories in Felix.

### Acceptance criteria

| # | Scenario | Requirements |
|---|---|---|
| A1 | On a clean Windows 11 VM: install Memory Serves 3.0, create an admin, create a memory, copy its connection string, connect from Felix 3.x, translate a Word paragraph, register the translation, then see the record in the web UI with the correct `created_by`. | R1, R2, R4, R11, R13, R14 |
| A2 | On a VM with 2.1.3 and a populated `data.pk`, install 3.0 over it. Every memory, record and user is present with matching counts. Old users can log in, and their hash is now scrypt. `data.pk` is byte-identical to before. | R6, R8, R11 |
| A3 | A Felix that remembered `http://host:8765/api/mems/3/` before the upgrade reconnects at startup without user action. | R15, R16 |
| A4 | Restart the server while Felix is connected with remembered credentials. The next lookup succeeds after one transparent re-login. | R16 |
| A5 | Stop the server and look up a segment in Word. There are no remote matches and no dialog, and the error is in Felix's log. Edit a remote record: Felix says the change wasn't saved. | R17 |
| A6 | Kill the server process with Task Manager right after an add. On restart, the record is there. | R5 |
| A7 | Add a record whose source is `<script>alert(1)</script><b>bold</b>`. The browse and view pages show the script as text and the bold as bold. | R9 |
| A8 | `GET /api/mems/1/` returns 410 with a JSON body pointing to `/api/v1/`. | R3 |
| A9 | Download a memory as Felix XML and open it in Felix: same record count and text. Do the same with TMX. | R10 |
| A10 | The golden scoring vectors (§5.5) pass in both the server's pytest suite and Felix's C++ suite. | R7 |
| A11 | Felix's test run reports 0 skipped remote tests on a machine with no Python installed. | R18 |
| A12 | Pushing tag `v3.0.0` to the server repo produces a draft release with the installer and `SHA256SUMS.txt`. | R12 |

## 3. Current system

### 3.1 Memory Serves 2.1.3 (inspected in `arktos-ai-lab/felix-cat-original@master`, `companion-tools/memoryserves/MemoryServes/`)

The archive is a single commit ("Add companion tools archive…", 2026-03-24), so there is no history worth preserving. The code is MIT-licensed, copyright Ryan Ginstrom (`MITLicense.txt`).

- **Shape.** A CherryPy app (`main.py: MemoryServesApp`) mounts `Memories`, `Glossaries` (`repository.py`), `Users`/`Admin`/`Log` (`admin.py`), `Records` (`site_records.py`), `GlobalSearch`, `Api` (`api.py`) and `JsonApi` (`jsonapi.py`). Templates are Mako (`presentation.py`). There's a pywin32 tray icon (`SysTrayIcon.py`). Version 2.1.3 (`model.VERSION`, `msversion.txt`).
- **Data model.** Everything lives in RAM in globals (`model.Data.memories/users/logins/log`). A memory is a dict with `name, memtype ('m'|'g'), creator, created_on, client, source_language, target_language, notes, modified_by, modified_on, normalize_case/width/hira, id` and `records`, a dict keyed by `(source, trans)`, or by `source` alone when the `one_trans_per_source` preference is set. A record (`model.MemoryRecord`) has `id, memory_id, source, trans, source_cmp, trans_cmp, context, created_by, modified_by, date_created, last_modified, reliability, validated, ref_count`.
- **Persistence.** `dataloader.background_save` pickles the whole dataset to `data.pk` every 10 minutes (`CHECK_INTERVAL = 600`), via a temp file and rename, and on quit. At startup it loads `data.pk`, or falls back to the older SQLAlchemy SQLite schema (`memories`, `records`, `users`, `log` tables in `dataloader.get_engine`). The data folder defaults to `%ProgramData%\MemoryServes\data` and can be changed in preferences.
- **API.** `Api.dumps` = `cPickle.dumps`. `JsonApi` subclasses it and swaps `dumps` for `simplejson.dumps`, mounted at `/jsonapi/`, so the same endpoints exist in both encodings. Endpoints: `mems/<id>` (returns a dict of command URLs plus memory info), `info`, `addmem`, `delmem`, `login` (returns a token), `getrange`, `get_page`, `num_pages`, `rec_by_id`, `search`, `rsearch`, `gloss`, `concordance`, `rconcordance`, `memsearch`, `add` (an upsert on the record key), `update` (adds if the ID is missing), `delete`. Errors are raised as exceptions, so the client gets CherryPy's HTML 500 page.
- **Auth.** `permissions.requires_priv(priv)` looks up the role for the `token` argument (unknown → `anon`) and checks `settings.get_privs()[role][priv]`. The privileges are `site_admin tm_create tm_read tm_update tm_delete rec_create rec_read rec_update rec_delete`, and the roles are `admin`, `user`, `guest` and `anon` (`settings.get_default_prefs`). **The defaults grant every role every privilege, so an anonymous caller is effectively `site_admin`.** Passwords are unsalted MD5 (`legacy.make_hash`). `Api.getuser` attributes edits by matching the request IP against users' stored `ip` field, then the session.
- **Matching.** `edist` (fuzzy score, C extension) and `normalizer` (width, case and kana folding) are imported but **not in the archive**. `test/test_edist.py` documents `get_subscore` (substring-tolerant score for glossary lookups). Results are capped at `MAX_NUM_RESULTS = 20`.
- **Web UI.** About 40 Mako templates using `${...}` **with no escaping** (`TemplateLookup` sets no `default_filters`), so record text renders as raw HTML. jQuery 1.4.2 and jQuery UI 1.8. The connection string shown to users is `http://${host}:${port}/api/mems/${id}/` (`templates/memories/index.html:24`). The default port is 8765.
- **Tests.** About 300 KB of nose/unittest tests in `test/`, with a `fake_cherrypy.py`. They are the best record of intended behavior.
- **Not worth porting:** `build.py`/`main.spec`/`setup.py` (py2exe), `sftp.py` (uploading builds), `profile*.py`, `profile.stats`, `media/manual/.doctrees`, `log.txt`, `testdata.db`, and the 70-line `requirements.txt`, which is a dump of a whole development machine.
- **Installer.** `MemoryServes.iss`: Inno Setup, `AppName=Memory Serves`, no explicit `AppId` (so the AppId is "Memory Serves"), `{pf}\MemoryServes`, admin privileges.

### 3.2 Memory Serves Exporter (`companion-tools/memoryservesexporter/`)

A wxPython GUI (`main.py`) that scrapes the server's HTML browse pages and `rec_by_id` (`exportdata.py: find_record_links`, `download_pages`) and writes a Felix XML `<memory>` file. Everything it does is covered by the server's existing `download` handler (`repository.py:714`, Felix XML) and `download_tmx`, as long as the user has `tm_read`.

### 3.3 Felix 3.x client side (this repo)

- [Felix/memory_remote.h](../../Felix/memory_remote.h) / [.cpp](../../Felix/memory_remote.cpp): `mem_engine::memory_remote : CTranslationMemory, MemoryInfo` wraps `CDispatchWrapper m_engine` created from the ProgID `Felix.RemoteMemory` (the constructor takes the ProgID, so tests can pass the fake one). COM methods called: `Connect, Login, Search, ReverseSearch, Gloss, Concordance, ReverseConcordance, AddRecord, UpdateRecord, DeleteRecord, RecordById, GetInfo(key)`. Results are wrapped in `record_remote`, and Felix rescores candidates locally with `Distance::edist_score` (`get_best_match_score`). `get_records()` and `load()` throw "not implemented for remote memories".
- [Felix/record_remote.h](../../Felix/record_remote.h): a `translation_record` whose getters and setters forward to a `Felix.RemoteRecord` COM object (`Source, Trans, Context, Validated, Reliability, Created, Modified, RefCount, CreatedBy, ModifiedBy, Id`).
- Created in three places: [ConnectionDlg.cpp:67](../../Felix/ConnectionDlg.cpp) (File › Connect), [MemoryWindowFrame.cpp:4328](../../Felix/MemoryWindowFrame.cpp) and [GlossaryWindowFrame.cpp:1845](../../Felix/GlossaryWindowFrame.cpp) (reloading `m_loaded_remote_mems` from history, with `CredentialReader` for remembered passwords).
- Credentials: `ConnectionDlg.cpp:110-138` writes a `CRED_TYPE_GENERIC` credential whose target name is the connection string. The dialog also `TRACE`s the password (debug builds only).
- [python_tools/MemoryEngine.py](../../python_tools/MemoryEngine.py): the Python 2 COM server. `Connect(url)` fetches the command dict from the connection string. `GetInfo` caches for 10 s (`INFO_REFRESH_INTERVAL`). `Login` posts to `/api/login/`.
- Neither `setup/FelixSetup.iss` nor CI registers `MemoryEngine.py`. [BUILDING.md](../../BUILDING.md) §5: the 14 `test_memory_remote`/`test_record_remote` tests are skipped unless `python_tools\MemoryEngineFake.py` is registered.
- Building blocks already in the repo: WinHTTP use with RAII handles and timeouts in [Felix/update_check.cpp](../../Felix/update_check.cpp); Boost 1.91 (which includes Boost.JSON, usable header-only via `boost/json/src.hpp`); `Distance::edist_score` in [common/distance.cpp:254](../../common/distance.cpp) (score = 1 − edit distance ÷ longer length, returning 0 early when the length difference already rules out `minscore`).
- Related issues: [#93](https://github.com/ginstrom/felix-cat/issues/93) (Connect dialog), [#117](https://github.com/ginstrom/felix-cat/issues/117) (shared fakes and fake servers), [#14](https://github.com/ginstrom/felix-cat/issues/14) (fate of `python_tools`).

## 4. Proposed behavior

### 4.1 Administrator: new install

1. Download `MemoryServes-Setup-3.0.0.exe` from the server repo's releases (SmartScreen warns, as for unsigned Felix releases). The installer offers: *Start Memory Serves when I sign in* (on) and *Allow other computers on my private network to connect (firewall rule for port 8765)* (on).
2. Memory Serves starts in the tray and opens `http://localhost:8765/` in the browser. There are no users yet, so it shows the welcome page (as in 2.1.3), which creates the first admin.
3. The admin creates a memory. The memories page shows its connection string, `http://<host-ip>:8765/api/v1/memories/<id>`, with a copy button.

### 4.2 Administrator: upgrade from 2.1.3

1. Run the 3.0 installer over 2.1.3. It replaces the program files (the old py2exe files are removed) and leaves `%ProgramData%\MemoryServes\data` alone.
2. On first start, the server finds no `memoryserves.db` but does find `data.pk` (or the older `data.db`). It imports it (§5.2.4) and shows a banner on the home page: "Imported N memories, M glossaries, R records and U users from Memory Serves 2.x on <date>. The original files were not changed." The same text goes to the log.
3. If the import fails, the server starts in **import-failed mode**. It has no store, and `memoryserves.db` isn't created. Every web page shows the error with a *Retry import* button. The API answers `GET /info`, and every other v1 call gets 500 `internal` with "Memory Serves could not import Memory Serves 2.x data. See the server log." Fixing the problem and then clicking Retry, or restarting, runs the import again.

### 4.3 Translator: connect from Felix

1. File › Connect…, paste the connection string, tick *Login required* if the server needs it, and click OK. This is the same dialog as today.
2. Felix parses the string (§5.6.3), calls `GET /api/v1/info` to check it's a v1 server, logs in if credentials were given, and calls `GET /api/v1/memories/<id>`. On success the memory appears in Felix's memory list under its server name.
3. Lookups, registration and edits work as they do for a local memory. There is nothing to save.
4. Failure messages in the dialog:
   - Unreachable host: "Could not reach Memory Serves at <host:port>."
   - Not a v1 server (for example 2.1.3): "This server is Memory Serves 2.x or older. Felix 3 needs Memory Serves 3.0 or later."
   - 401: "The user name or password is wrong."
   - 403: "This user can't read that memory."
   - 404: "There is no memory with ID <id> on this server."

### 4.4 Edge cases

- **Server restarted mid-session.** Tokens live only in memory, so the next call returns 401. If credentials are remembered, Felix logs in again once and retries. If they aren't, the call fails as in R17. For writes, Felix also prompts once for credentials in the Connect dialog (pre-filled).
- **Record deleted on the server while Felix holds it.** `PUT` returns 404, and Felix adds it again (this matches 3.0.x's `memory_remote.cpp:259-269`, which calls `RecordById` and then `AddRecord`).
- **Add a duplicate.** `POST` upserts on the record key, as `api.add` does today, and returns 200 with the existing ID. A new record returns 201.
- **Preferences change on the server** (normalization, one-translation-per-source). The server rebuilds its match caches. Felix keeps using its own normalization for scoring, and the server's candidate filter stays a superset (§5.5).
- **Very long queries / markup.** Queries go in a JSON body, never the URL, so there's no length limit and nothing ends up in proxy logs.
- **Clock and time zones.** All times on the wire are UTC, ISO 8601 with `Z`. 2.x naive datetimes are treated as server-local time when imported.

## 5. Technical design

### 5.1 Repository and layout (proposed)

Repository: `memory-serves` under the same owner as felix-cat (Q1). It starts from a copy of the archive's `memoryserves/` and `memoryservesexporter/` source at a commit noted in `PROVENANCE.md`, then gets ported in place, so `git log` shows each file's changes.

```
memory-serves/
  src/memoryserves/
    app.py            # CherryPy wiring, tray, single-instance check (from main.py)
    api_v1.py         # JSON API (new; replaces api.py/jsonapi.py)
    web/              # repository.py, site_records.py, admin.py, globalsearch.py, search.py (ported)
    templates/        # Mako templates (ported, autoescaped)
    static/           # jQuery 3.7.1, jQuery UI 1.13.3 (replacing 1.4.2 / 1.8)
    store.py          # SQLite storage (new; replaces model.Data globals + dataloader)
    matching.py       # normalize() + score() + subscore() (new; replaces missing edist/normalizer)
    auth.py           # users, tokens, privileges, password hashing (from permissions.py/admin.py)
    legacy_import.py  # 2.x import (new)
    export.py         # Felix XML, TMX, ZIP export (from repository.py + TMX/)
    tmx/              # ported TMX reader/writer/validator
    tray.py           # ported SysTrayIcon.py
    cli.py            # memoryserves [serve|import-legacy|reset-admin|export]
  tests/              # ported tests (pytest), contract tests, migration fixtures
  fixtures/contract/  # golden API exchanges + scoring vectors (see 5.4, 5.5)
  docs/api/v1.md      # the API spec (source of truth)
  docs/manual/        # Sphinx manual (ported)
  packaging/          # memoryserves.spec (PyInstaller), MemoryServes.iss (Inno Setup)
  .github/workflows/  # ci.yml, release.yml
```

`ClearUsers.py` becomes `memoryserves reset-admin`. `MemoryImporter.py` (a GUI that uploads Felix files to a server) is dropped if the web upload accepts the same formats, and ported to the CLI otherwise. Phase 1 decides this by comparing the two.

### 5.2 Server internals

#### 5.2.1 Porting approach

**Port, don't rewrite.** Keep CherryPy (18.x supports Python 3) and Mako, so the web UI handlers and templates carry over with mechanical changes: `unicode`→`str`, `iteritems`, `print`, `urllib2`, `cPickle`, `except X, e`. Port the nose tests to pytest first, then make them pass. That's the safety net. Two pieces are rewritten: persistence (§5.2.2) and the API (§5.3), because their designs are the problem being fixed.

#### 5.2.2 Storage

SQLite via the stdlib `sqlite3` (SQLAlchemy is dropped), at `<data_folder>\memoryserves.db`, with `journal_mode=WAL` and `synchronous=FULL`.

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

- **Record key uniqueness** (`(source, trans)`, or `source` alone with one-translation-per-source) is enforced in `store.py` under the write lock, not with a SQL constraint, because the mode can be switched at runtime. Switching to one-translation-per-source keeps the most recently modified record per source, as `repository.reflect_one_trans` does today.
- **Record IDs** are never reused after a delete (`AUTOINCREMENT`; imported IDs are inserted explicitly and advance the sequence). This matches Felix 3.0.3's rule that deleted IDs aren't freed.
- **Concurrency.** CherryPy's thread pool, one SQLite connection per thread, and a process-wide `threading.Lock` around writes. Reads don't take the lock.
- **Match cache.** Per memory, an in-memory list of `(id, source_cmp, trans_cmp)` is built lazily and updated on each write. Search scans it, then loads the matching rows from SQLite. It's rebuilt when a normalization preference changes. This replaces `synch_prefs`.

#### 5.2.3 Auth

- **Tokens.** `POST /api/v1/login` returns a random 256-bit token (`secrets.token_urlsafe(32)`). Tokens are kept in memory with a 12 h sliding expiry and lost on restart. Clients send `Authorization: Bearer <token>`. Web UI sessions use CherryPy sessions with `HttpOnly; SameSite=Strict` cookies and a per-session CSRF token on every POST form.
- **Privileges.** The model is unchanged (roles: `admin`, `user`, `guest`, `anon`; the nine privileges above), stored in `settings`. A migrated install keeps its stored privileges. A new install uses these defaults (Q2):
  - `admin`: everything.
  - `user`: everything except `site_admin` and `tm_delete`.
  - `guest`: `tm_read` and `rec_read`.
  - `anon`: `tm_read, rec_read, rec_create, rec_update`.
- **Passwords.** `scrypt$n=2^15,r=8,p=1$<salt b64>$<hash b64>`. Imported hashes are stored as `md5$<hex>`. At login, if the stored scheme is `md5` and the password matches, rehash immediately.
- **Edit attribution** (`created_by`/`modified_by` when the client sends none): the logged-in user, then the IP-matched user (kept from 2.1.3), then `"anonymous"`.

#### 5.2.4 Legacy import (`legacy_import.py`)

- **Source selection.** `data.pk` if present, else `data.db`. The data folder comes from the 2.x `prefs` file if present; otherwise it's the default.
- **`data.pk`.** It was written by Python 2 `cPickle` protocol 2, and contains `model.MemoryRecord` objects plus dicts, `datetime` values and `unicode`/`str`. Read it with a **restricted `pickle.Unpickler`** whose `find_class` allows only `model.MemoryRecord` (mapped to a shim class that accepts `__setstate__`), `datetime.datetime`, `datetime.date`, `copy_reg._reconstructor`, and builtins `object`, `dict`, `list`, `set`, `tuple`. Anything else raises `UnpicklingError`. Use `encoding="utf-8"` with a `latin-1` fallback for byte strings. Never use plain `pickle.load`.
- **`data.db`.** Read with `sqlite3` using the 2.x table layout in §3.1.
- **Process.** Everything goes into a new `memoryserves.db.importing` file in one transaction, which is renamed to `memoryserves.db` on success. IDs are preserved, so old connection strings `.../mems/<id>/` stay valid. `*_cmp` fields are dropped and recomputed. 2.x privileges and preferences are copied into `settings`.
- **Fixtures.** The tests need real 2.x data files. Generate small `data.pk` and `data.db` fixtures by running 2.1.3's own `dataloader.do_save` and `set_up_database` under Python 2.7 once (with Japanese text, both memtypes, users with MD5 hashes, and naive datetimes), and commit them with a README saying how they were made.

#### 5.2.5 Web UI safety

- **Escaping.** `TemplateLookup(default_filters=['h'])` autoescapes everything. Record `source`, `trans` and `context` are shown through a `rich` filter that runs `nh3.clean(text, tags={"b","i","u","sub","sup","br","span","font"}, attributes={"span":{"style"}, "font":{"color","face","size"}})` and marks the result safe. These are the tags Felix records use for formatting; P1 confirms the list against Felix's record formatting code.
- **Removed:** `MemoryServesApp.backdoor`. `exit` stays admin-only and becomes POST + CSRF.
- **Front-end libraries.** Upgrade jQuery to 3.7.1 and jQuery UI to 1.13.3, vendored. Template JavaScript is fixed as needed (`.live()`→`.on()`, and so on).

### 5.3 JSON API v1 (the contract; full text goes in `docs/api/v1.md`)

Base URL `http://<host>:<port>/api/v1`. All requests and responses use `Content-Type: application/json; charset=utf-8`. Auth is the optional `Authorization: Bearer <token>`; without it the caller is `anon`.

**Errors** are always JSON: `{"error": {"code": "<slug>", "message": "<English text>"}}`, with HTTP 400 `bad_request`, 401 `unauthenticated` (bad/expired token or bad login), 403 `forbidden` (missing privilege; the message names it), 404 `not_found`, 409 `conflict`, 410 `gone` (old endpoints), 500 `internal`. HTML is never returned under `/api/`.

**Objects**

```json
// Memory
{"id": 3, "name": "Acme manuals", "memtype": "m", "size": 12840,
 "creator": "ryan", "created_on": "2014-05-01T02:03:04Z", "client": "", "notes": "",
 "source_language": "Japanese", "target_language": "English",
 "modified_by": "ryan", "modified_on": "2026-11-30T08:00:00Z"}

// Record
{"id": 1042, "memory_id": 3, "source": "…", "trans": "…", "context": "",
 "created_by": "ryan", "modified_by": "ryan",
 "date_created": "2014-05-01T02:03:04Z", "last_modified": "2026-11-30T08:00:00Z",
 "reliability": 0, "validated": false, "ref_count": 0}

// Match = Record + {"score": 0.87}
```

`memtype` is `"m"` (memory) or `"g"` (glossary). `reliability` is 0–9. Unknown fields in requests are ignored, and clients must ignore unknown fields in responses (that's how v1 grows).

**Endpoints**

| Method & path | Privilege | Request body | Response |
|---|---|---|---|
| `GET /info` | none | – | `{"product":"Memory Serves","version":"3.0.0","api_version":1,"normalize":{"case":true,"width":true,"hira":true},"one_trans_per_source":false,"max_results":20}` |
| `POST /login` | none | `{"username","password"}` | `{"token","user":{"name","role"}}` · 401 |
| `POST /logout` | token | – | 204 |
| `GET /memories` | `tm_read` | – | `{"memories":[Memory…]}` |
| `POST /memories` | `tm_create` | Memory fields (no id) | 201 Memory |
| `GET /memories/{id}` | `tm_read` | – | Memory |
| `PATCH /memories/{id}` | `tm_update` | Memory fields to change | Memory |
| `DELETE /memories/{id}` | `tm_delete` | – | 204 |
| `GET /memories/{id}/records?page=N&page_size=S` | `rec_read` | – | `{"page","page_size","total","records":[Record…]}` (S ≤ 500, default 100; order by id) |
| `GET /memories/{id}/records/{rid}` | `rec_read` | – | Record |
| `POST /memories/{id}/records` | `rec_create` (+`rec_update` if it upserts) | Record fields (no id) | 201 Record (new) · 200 Record (existing key updated) |
| `PUT /memories/{id}/records/{rid}` | `rec_update` | Record fields | Record · 404 · 409 if the new key collides with another record |
| `DELETE /memories/{id}/records/{rid}` | `rec_delete` | – | 204 · 404 |
| `POST /memories/{id}/search` | `rec_read` | `{"query","min_score","field":"source"\|"trans"}` | `{"matches":[Match…]}` top `max_results` by score desc, ties by id asc |
| `POST /memories/{id}/gloss` | `rec_read` | `{"query","min_score"}` | `{"matches":[Match…]}`: `min_score` 1.0 = `source_cmp` is a substring of the query; else `subscore ≥ min_score`. Longest source first, top `max_results` |
| `POST /memories/{id}/concordance` | `rec_read` | `{"query","field":"source"\|"trans"}` | `{"records":[Record…]}`: normalized substring match, first `max_results` by id |
| `GET /memories/{id}/export?format=felix\|tmx` | `tm_read` | – | file download (`Content-Disposition: attachment`). TMX with unknown languages → 409 `languages_required` |
| `GET /export/all.zip` | `site_admin` | – | ZIP of every memory and glossary as Felix XML |

The old `/api/<anything>` and `/jsonapi/<anything>` paths return 410 with `message` = "Memory Serves 3 uses /api/v1/. Update Felix to 3.1 or later."

### 5.4 Contract artifacts shared by both repos

- `fixtures/contract/*.json` in the server repo: one file per exchange, `{"name","request":{"method","path","headers","body"},"response":{"status","body"}}`, covering every endpoint's success path plus 401, 403, 404, 409 and 410.
  - The server suite replays each request against a test instance seeded from `fixtures/contract/seed.json` and checks the response matches, ignoring time and token fields marked `"<any>"`.
- felix-cat vendors a copy at a pinned server tag in `TestData/memory_serves/v1/` (proposed path, beside the existing `TestData/`), with `PINNED_VERSION.txt`. Felix's `fake_http_transport` (§5.6.2) serves these exchanges, so the C++ tests run against the same bytes the real server is tested to produce. Updating the copy is a deliberate PR. A CI check in felix-cat fails if the files differ from those at the pinned tag (fetched with `gh api`), so drift is caught.
- `fixtures/scoring/vectors.json`: `[{"a","b","flags":{"case","width","hira"},"normalized_a","normalized_b","score","subscore"}]`. It is vendored the same way and run by both suites (§5.5).

### 5.5 Matching: normalization and score

`matching.py` reimplements the missing `edist`/`normalizer` modules **to match Felix**, not to recreate 2.x exactly:

- `normalize(text, case, width, hira)` mirrors Felix's `CmpMaker` ([Felix/segment.h](../../Felix/segment.h)): strip formatting tags, then apply `str::normalize_width` (`width`), lower-casing (`case`), and `str::normalize_hiragana_to_katakana` (`hira`, which folds **hiragana to katakana**). Felix's code is the spec, quirks included (for example, `normalize_width` doesn't fold half-width katakana). The scoring vectors pin it.
- `score(a, b)` is exactly `Distance::edist_score` ([common/distance.cpp:254](../../common/distance.cpp)): 0 if either is empty or if the length difference already rules out `min_score`; otherwise 1 − Levenshtein(a, b) / max(len). It uses `rapidfuzz.distance.Levenshtein.distance(a, b, score_cutoff=…)` for speed. Lengths are in UTF-16 code units, as `std::wstring::size()` counts them.
- `subscore(entry, query)` is exactly `Distance::subdist_score(entry, query)` ([common/distance.cpp:316](../../common/distance.cpp)), the approximate-substring (Sellers) score Felix uses for glossary lookups. It plays the role of 2.x's `get_subscore` (`test_edist.py: test_mixed_70`).
- **Invariant:** for any record and query, server `score ≥ min_score` whenever Felix's `edist_score ≥ min_score` with the same normalization flags. The scoring vectors pin this, including CJK, mixed width and supplementary-plane characters.

### 5.6 Felix client (this repo)

#### 5.6.1 Components (proposed paths)

| File | Responsibility |
|---|---|
| `common/http_transport.h` | `struct http_request { std::wstring method, url; std::vector<std::pair<std::wstring,std::wstring>> headers; std::string body; }`, `struct http_response { int status; std::string body; }`, and `class http_transport { public: virtual ~http_transport(); virtual http_response send(const http_request&) = 0; }`. Throws `except::CException` on transport failure. |
| `common/winhttp_transport.h/.cpp` | The real transport. Moves the RAII `internet_handle` and `last_error` helpers out of `update_check.cpp` so both share them. Timeouts: resolve 5 s, connect 5 s, send 15 s, receive 15 s. HTTP only (no TLS flags), any port, no redirects. |
| `Felix/memory_serves_client.h/.cpp` | Typed v1 client: `info()`, `login(user, pass)`, `get_memory(id)`, `search(id, query, min_score, field)`, `gloss`, `concordance`, `record_by_id`, `add_record`, `update_record`, `delete_record`. JSON via Boost.JSON (one TU includes `boost/json/src.hpp`). UTF-8 ↔ UTF-16 conversion uses the repo's existing helpers. Maps HTTP errors to a `memory_serves_error` exception that carries `status` and `code`. Re-logs in once on 401 when it holds credentials (R16). |
| `Felix/memory_remote.h/.cpp` | Rewritten to hold `std::shared_ptr<memory_serves_client>` instead of `CDispatchWrapper`. The constructor takes a `client_factory` (default: WinHTTP-backed), not a ProgID. Records it returns are `record_local` with `set_id(server id)`. `get_info` fields are cached for 10 s (as `INFO_REFRESH_INTERVAL` did), and the cache is cleared on every write. |
| `Felix/connection_string.h/.cpp` | `parse_connection_string(wstring) → {base_url, memory_id}` or error. |
| `Felix/record_remote.*` | **Deleted.** |
| `python_tools/MemoryEngine.py`, `MemoryEngineFake.py`, `test/test_remote_*.py` | **Deleted** in the same PR, with a note on [#14](https://github.com/ginstrom/felix-cat/issues/14). |

The three call sites (`ConnectionDlg.cpp`, `MemoryWindowFrame.cpp`, `GlossaryWindowFrame.cpp`) keep calling `new memory_remote(m_props)` and `connect(...)`; their code doesn't change. The `TRACE(password)` line in `ConnectionDlg.cpp` is removed.

#### 5.6.2 Shared fake

`Felix/fake_http_transport.h` (test code only) is the **one** fake for `http_transport`, used by every remote test, in line with [#117](https://github.com/ginstrom/felix-cat/issues/117):

- It loads the vendored contract exchanges (§5.4) and matches requests on method, path and body (ignoring fields marked `"<any>"`).
- It records each request so tests can assert what was sent.
- It can be scripted per test to fail: connection refused, 401 then success, 500, slow (timeout).

`test_memory_remote` and `test_record_remote` are rewritten against it, and `requires_prog_id` is no longer used by them.

#### 5.6.3 Connection strings

| Input | Parsed |
|---|---|
| `http://h:8765/api/v1/memories/3` (optional trailing `/`) | base `http://h:8765/api/v1`, id 3 |
| `http://h:8765/api/mems/3/` (2.x, shown by 2.1.3's UI) | same |
| `http://h:8765/jsonapi/mems/3/` | same |
| `h:8765/api/mems/3` (no scheme) | `http://` is assumed |
| `https://…` | error: "Memory Serves 3.0 doesn't support HTTPS yet." (non-goal) |
| anything else | error: "That isn't a Memory Serves connection string." |

The original string stays the key for Felix's history and Credential Manager entries, so existing remembered credentials still match (R15, R16).

#### 5.6.4 Mapping today's COM calls to v1

| `memory_remote` today | v1 call |
|---|---|
| `Connect(conn)` | `GET /info` (checks `api_version == 1`), then `GET /memories/{id}` |
| `Login(u, p)` | `POST /login` |
| `Search` / `ReverseSearch` | `POST …/search` with `field` source / trans |
| `Gloss` | `POST …/gloss` |
| `Concordance` / `ReverseConcordance` | `POST …/concordance` with `field` |
| `AddRecord` | `POST …/records`; the returned `id` is set on the record |
| `add_by_id(recid, …)` (scripting `ReflectChanges`, review) | `GET …/records/{recid}`. If found, `PUT` with the new source and trans. If not, `POST` and accept the server's id. (2.x's client also dropped `id` before adding.) |
| `UpdateRecord` | `PUT …/records/{rid}`; on 404, `POST …/records` |
| `DeleteRecord` | `DELETE …/records/{rid}`; 404 is treated as success |
| `RecordById` | `GET …/records/{rid}` |
| `GetInfo(key)`, `Count` | the cached `GET /memories/{id}` (`size` → count, `memtype == "m"` → `is_memory`) |

Calls stay synchronous on the calling thread, as the COM calls were. The timeouts in §5.6.1 bound the wait.

### 5.7 Packaging and release (server repo)

- **PyInstaller one-folder bundle** (`memoryserves.exe` windowed, plus `memoryserves-cli.exe` console). One-folder starts faster than one-file and triggers fewer antivirus false positives.
- **Inno Setup.** `AppId=Memory Serves` (2.1.3's implicit AppId), so it upgrades that install. It installs to `{autopf}\MemoryServes` and needs admin.
  - `[InstallDelete]` removes 2.1.3's py2exe files (`library.zip`, `*.pyd`, `python27.dll`, `w9xpopen.exe`).
  - Tasks: `startup` (Startup-folder shortcut, checked) and `firewall` (`netsh advfirewall firewall add rule name="Memory Serves" dir=in action=allow protocol=TCP localport=<port> profile=private`, checked; removed on uninstall).
  - The uninstaller never deletes `{commonappdata}\MemoryServes`.
- **CI.** `ci.yml` runs ruff and pytest on windows-latest with Python 3.12 and 3.13. `release.yml` runs on `v*` tags: pytest, PyInstaller, Inno Setup, `SHA256SUMS.txt`, build provenance attestation, and a draft release. The signing placeholders mirror felix-cat's and are disabled.

## 6. Consequences

### 6.1 Compatibility

- **Felix 3.1+ ↔ Memory Serves 3.0+ only.** Felix 1.x/2.x (pickle clients) can't use a 3.0 server, and Felix 3.1 can't use a 2.1.3 server (it says so, §4.3). An office upgrades both together. Since Felix 3.0.x can't reach any server today, no working setup breaks.
- **Data.** 2.x data imports one way. Rollback means uninstalling 3.0 and reinstalling 2.1.3, which still finds its untouched `data.pk`. Edits made under 3.0 are lost in that case; the Felix XML/TMX export is the way to carry them back. The release notes say this.
- **Connection strings** from 2.1.3 keep working in Felix (§5.6.3), and IDs are preserved by the import.

### 6.2 Rollout

| Phase | Where | Delivers | Requirements |
|---|---|---|---|
| P0 | new repo | Repo, provenance copy, ported tests running (red), CI skeleton | – |
| P1 | server | Python 3 port, `matching.py` + scoring vectors, SQLite store, auth hardening, web UI escaping/CSRF, legacy import | R1, R4–R9 |
| P2 | server | API v1, 410 for old paths, contract fixtures, `docs/api/v1.md` | R2, R3 |
| P3 | server | Export endpoints and ZIP; Exporter retired | R10 |
| P4 | server | PyInstaller + installer + release workflow; VM upgrade test from 2.1.3 | R11, R12 |
| P5 | felix-cat | Transport, client, `memory_remote` rewrite, connection-string parser, shared fake, vendored fixtures + drift check, delete `record_remote` and Python COM servers | R13–R18 |
| P6 | both | End-to-end acceptance A1–A12 on the VM; Felix manual pages for Connect and a "Memory Serves" page linking to its releases | all |

P5 can start as soon as P2 has tagged a fixture set, in parallel with P3 and P4. Felix ships the client in the release after P5 (3.1). Until a server release exists, the Connect page in Felix's manual keeps saying that Memory Serves isn't included.

### 6.3 Security

- **Fixed:** remote code execution through pickle (both directions); anonymous `site_admin` by default on new installs; unsalted MD5; stored XSS through record text; CSRF on admin forms; the quit backdoor.
- **Remaining, documented:** plain HTTP on the LAN. Passwords and tokens cross the network unencrypted, and anyone on the same network can read memory contents. The admin guide says to run Memory Serves only on trusted networks, and that the firewall rule is limited to the private profile. HTTPS is the first follow-up candidate.
- The legacy importer's restricted unpickler only ever reads a file from the server's own data folder. Even so, it never resolves classes outside the allowlist.

### 6.4 Performance and operations

- Writing through to SQLite adds roughly 1–5 ms per write. In exchange, no acknowledged write is lost (2.1.3 could lose up to 10 minutes).
- The match cache keeps search in memory, with roughly 2.1.3's RAM footprint for the normalized strings.
- Logs go to `%ProgramData%\MemoryServes\logs\memoryserves.log`, rotated at 5 MB × 5.

## 7. Verification

**Server (pytest, in CI)**

- **Ported 2.x tests.** Every 2.1.3 test is either ported and green, or deleted with a reason in the PR (for example, tests of the pickle API). The list is in the P1 PR description.
- **Contract tests** (§5.4): every fixture replays green.
- **Scoring vectors** (§5.5): green. A property test (hypothesis) checks the superset invariant against a pure-Python transcription of `Distance::edist_score`.
- **Legacy import:** the committed `data.pk` and `data.db` fixtures import with exact counts, IDs, text and times. A pickle containing a disallowed class (`os.system` via `__reduce__`) raises and imports nothing. The originals' hashes are unchanged.
- **Durability:** a subprocess test adds a record, gets 201, is killed with `TerminateProcess`, and is restarted; the record is present (A6).
- **Web UI:** escaping and CSRF tests over the CherryPy test client (A7). Old API paths return 410 (A8).
- **Passwords:** MD5 login works, and the hash is rehashed to scrypt afterward.

**Felix (C++ suites, `tools/run-test-suites.ps1`)**

- `test_connection_string`: every row of §5.6.3.
- `test_memory_serves_client`: each endpoint against the fake. The 401→relogin→retry path. 500 raises `memory_serves_error` with the right status; timeout and connection-refused raise the transport's `except::CException` (`memory_serves_error` derives from it), so callers catch `memory_serves_error` first. (Amended 2026-12-05 to match C7 in the plan.)
- `test_memory_remote` / `test_record_remote` (rewritten): today's 14 tests' behaviors, plus:
  - lookup failure → no candidates and a log entry (R17)
  - write failure → exception
  - `UpdateRecord` 404 → add
  - info cache cleared on write
- `test_scoring_vectors`: `Distance::edist_score` and Felix's cmp maker against the vendored vectors (A10).
- Suite result: 0 skipped remote tests (A11).
- `winhttp_transport` gets one integration test: the test starts a minimal Winsock listener thread on `127.0.0.1:<ephemeral port>`, and the transport sends it a request. If that proves flaky, it moves to the manual VM checklist.

**End to end (manual, on the Felix test VM):** A1–A5 and A9, plus the 2.1.3→3.0 upgrade (A2, A3). The results are recorded under `qa-runs/memory-serves-3.0/` with screenshots.

There are no bug fixes in this design that need regression tests first. The 2.x defects it removes (pickle, escaping, MD5, lossy saves) each get a test in the list above that fails against the 2.x behavior.

## 8. Open questions and assumptions

| # | Question | Blocks | Assumption until answered |
|---|---|---|---|
| Q1 | Owner and name of the new repo: `ginstrom/memory-serves`, or under `arktos-ai-lab`? | P0 | `ginstrom/memory-serves`, next to felix-cat. |
| Q2 | Default privileges per role on a new install (2.1.3 granted every role everything). | First release | The defaults in §5.2.3: anonymous callers can read and add/edit records, but deleting records, managing memories and admin require login. Migrated installs keep their 2.x settings. |
| Q3 | Should Felix 3.1's release notes and manual send users to the Memory Serves releases page? | P6 | Yes, a short "Sharing memories" page links to it. |
| Q4 | Does anyone still run 2.1.3 with Felix 2.x clients who would need the pickle API during a transition? | – | No. The 2.1.3 server keeps working for them, and its download stays in the original repo. |
| Q5 | Version number of the rescued server. | P0 | 3.0.0, to line up with Felix 3 and make "needs 3.0 or later" easy to say. |
| Q6 | Which Felix release ships the client. | P5 | The next minor release, called 3.1 in this design. It's not a 3.0.x patch, because it removes the Python COM path and changes behavior. |

**Assumptions to confirm during implementation (not blocking):**

- **Formatting tag list.** Felix record markup uses only the tags listed in §5.2.5. P1 confirms this against Felix's record formatting code before fixing the sanitizer allowlist.
- **Cmp-maker rules.** Felix's normalization rules can be fully expressed as scoring vectors. P1 reads the cmp-maker code to confirm.
- **Old 2.1.3 uninstaller.** It doesn't delete `{commonappdata}\MemoryServes`. The 3.0 installer upgrades in place and doesn't run the old uninstaller, so this only matters for users who uninstall 2.1.3 by hand. P4 checks it on the VM.
- **Boost.JSON.** It builds header-only with the repo's Boost 1.91 and the VS 2026 toolset, for Win32 (Felix.exe is 32-bit).

**Risks.**

- **Large memories.** A memory well beyond 100k records could make full-scan fuzzy search slow. Mitigation: rapidfuzz's cutoff, plus a length-bucket prefilter (the same bound `edist_score` already uses) if the P1 benchmark misses the target.
- **Web UI port effort.** This is the largest unknown in P1: about 40 templates and the jQuery upgrade. If it runs long, P2–P5 don't depend on it, so the API and client can ship first while the web UI stays on the ported templates with escaping but the old JavaScript.
