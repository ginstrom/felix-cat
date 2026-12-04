# Step 05: Web UI port (CherryPy + Mako on Python 3)

Plan: [index.md](index.md) · Design: [../../designs/memory-serves-rescue.md](../../designs/memory-serves-rescue.md) (§4.1, §5.1, §5.2.1, §5.2.3, §5.2.5) · Repo: server (`..\memory-serves`)

## Objective

When this step is done, the Memory Serves server runs on Python 3 as a CherryPy app with the 2.1.3 web UI, backed by the step 03 `Store` and step 04 `auth`. The UI is hardened in four ways:

- Mako templates escape output by default, and record text goes through a `rich` sanitizing filter.
- State-changing forms carry CSRF tokens.
- Sessions use secure cookie flags.
- The `backdoor` endpoint is gone.

Also in this step: jQuery and jQuery UI are upgraded, the tray icon is ported, and the CLI gains `serve` and `reset-admin`.

## Requirements and context

- **R1.** CPython 3.12+ on Windows 10/11 x64, with no Python 2 code or dependency left in the modules this step ports.
- **R4.** The web UI keeps the 2.1.3 features:
  - browse, view, add, edit and delete records
  - create, edit and delete memories and glossaries
  - search, and global search/replace
  - upload
  - download as Felix XML and TMX (the download *links and handlers* stay working here; step 08 moves their implementation into `export.py`)
  - users, roles and privileges
  - preferences
  - log
- **R9.** Web pages escape record text by default and allow only a fixed set of formatting tags. State-changing web forms are protected against CSRF. The `backdoor` quit endpoint is removed.
- **A7.** Add a record whose source is `<script>alert(1)</script><b>bold</b>`. The browse and view pages show the script as text and the bold as bold.
- **Design decisions in force:**
  - **Port, don't rewrite.** Keep CherryPy 18.x and Mako. Change handlers and templates mechanically (`unicode`→`str`, `iteritems`, `print`, `urllib2`, `cPickle`, `except X, e`). Port the 2.x tests to pytest first, then make them pass.
  - Handlers stop using the `model.Data` globals and use `Store` (C2) and `auth` (C4) instead.
  - Web sessions use CherryPy sessions with `HttpOnly; SameSite=Strict` cookies, and every POST form carries a per-session CSRF token.
  - `exit` stays admin-only and becomes POST + CSRF.
  - First run with no users redirects to the welcome page that creates the first admin (design §4.1, as in 2.1.3).
  - The memories and glossaries pages show the connection string `http://<host-ip>:<port>/api/v1/memories/<id>` with a copy button. 2.1.3 showed `http://${host}:${port}/api/mems/${id}/`; change it in `templates/memories/index.html`, `templates/glossaries/index.html` and `templates/view.html`.
  - Default port 8765.
- **The `rich` filter.** Record `source`, `trans` and `context` render through it. It runs `nh3.clean(text, tags={"b","i","u","sub","sup","br","span","font"}, attributes={"span":{"style"}, "font":{"color","face","size"}})` and marks the result safe. Everything else autoescapes via `TemplateLookup(default_filters=['h'])`.
  - Before fixing the allowlist, confirm it against Felix's record formatting code in felix-cat (`Felix/` record/HTML formatting and `strip_tags` in `Felix/segment.h`; read-only). Record what you found in the execution record. If Felix uses tags outside this list, add them and note the deviation in [log.md](log.md).
- **The MemoryImporter decision** (design §5.1) belongs here, because web upload is ported here. Compare `legacy/MemoryServes/MemoryImporter.py` (a GUI that uploads Felix files to a server) with the web upload's accepted formats.
  - If upload covers them, drop it and say so in the execution record.
  - Otherwise add a `memoryserves-cli upload` subcommand that posts to the web upload handler.

### Shared constraints that apply

- **No pushing, tagging, releases, repo creation, or GitHub settings changes.** No AI attribution in commits or files. Commit message format `[MS-05] <summary>`.
- **Tests first.** Any defect fix gets a failing regression test before the fix, in the same step. Use the **one shared test harness** from C1 (`tests/conftest.py` fixtures `store` and `app_client`). Don't create a second fake CherryPy. Drop `legacy/MemoryServes/test/fake_cherrypy.py` in favor of `app_client`. Be exact about what each test covers.
- Python 3.12 must already be installed (step 01 got the maintainer's OK). Don't install anything else without asking.
- **Server tests:** `python -m pytest` from the repo root, with `ruff check` clean. Tests are hermetic: `tmp_path` data folders, port 0 / ephemeral ports, no network beyond loopback.
- Legacy data is read-only. Leave `legacy/` untouched; ported code goes into `src/`.
- Run long commands with a generous timeout and read only the tail.

## Dependencies and prerequisites

- **01** (done before this step) produces the **C1 layout**, copied unchanged:

  > Package `memoryserves` under `src/`, Python ≥ 3.12, `pyproject.toml` (setuptools), `requirements.txt` (runtime, hash-pinned: `CherryPy`, `Mako`, `rapidfuzz`, `nh3`, `pywin32`) and `requirements-dev.txt` (`pytest`, `hypothesis`, `ruff`, `pyinstaller`). Paths:
  > `src/memoryserves/{__init__.py (__version__ = "3.0.0"), app.py, api_v1.py, web/, templates/, static/, store.py, model.py, matching.py, auth.py, legacy_import.py, export.py, tmx/, tray.py, cli.py, settings.py}`, `tests/conftest.py` gets its shared fixtures from the step that makes them possible:
  > - `store` (an empty Store in `tmp_path`): added by 03.
  > - `app_client` (a CherryPy app mounted in-process against that store, through `cherrypy.test.helper` or `webtest`, with a `.login(username, password)` helper): added by 05.
  >
  > Step 01 creates `conftest.py` without either fixture. Other paths: `fixtures/contract/` (07, 08), `fixtures/scoring/` (02), `fixtures/legacy/` (06), `docs/api/v1.md`, `docs/manual/`, `packaging/`, `.github/workflows/ci.yml` (01), `.github/workflows/release.yml` (09), `PROVENANCE.md`, `LICENSE` (MIT, from `MITLicense.txt`).
  >
  > CLI entry point: `memoryserves.cli.main(argv: list[str] | None = None) -> int` with subcommands `serve`, `import-legacy`, `reset-admin`, `export`. Tests call `main([...])` directly. 05 creates it with `serve` and `reset-admin`, 06 adds `import-legacy`, and 08 adds `export`.
  > The original 2.1.3 sources are kept, untouched, under `legacy/MemoryServes/` and `legacy/memoryservesexporter/` until step 09 deletes the folder. Ported code moves into `src/`.

  **This step adds the `app_client` fixture** to `tests/conftest.py` (the `store` fixture is step 03's). Step 01 left the 2.x tests under `tests/legacy/`, marked `legacy_port`; this step removes the marker from the web-UI ones it makes pass.

- **03** produces **C2 Store**, copied unchanged:

  > `memoryserves.model` (dataclasses; times are timezone-aware UTC `datetime` or `None`):
  > - `Memory(id: int, name: str, memtype: Literal["m","g"], creator: str, created_on, client: str, source_language: str, target_language: str, notes: str, modified_by: str, modified_on)`
  > - `Record(id: int, memory_id: int, source: str, trans: str, context: str, created_by: str, modified_by: str, date_created, last_modified, reliability: int, validated: bool, ref_count: int)`
  > - `User(id: int, name: str, role: Literal["admin","user","guest","anon"], password_hash: str, ip: str)`
  > - `LogEntry(id: int, severity: str, at, message: str, user: str)`
  >
  > `memoryserves.store.Store`:
  > - `Store.open(path: Path) -> Store` creates the C2 schema (design §5.2.2) if absent, WAL, `synchronous=FULL`, `schema_version` = 1. Also `close()`.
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

  Preferences page edits go through `set_setting`, which already rebuilds the cache and performs the one-translation collapse. Don't reimplement either in the handler.

- **04** produces **C4 Auth**, copied unchanged:

  > `memoryserves.auth`:
  > - `PRIVILEGES = ("site_admin","tm_create","tm_read","tm_update","tm_delete","rec_create","rec_read","rec_update","rec_delete")` and `ROLES = ("admin","user","guest","anon")`.
  > - `default_privileges() -> dict[str, dict[str, bool]]`:
  >   - admin: all
  >   - user: all except `site_admin` and `tm_delete`
  >   - guest: `tm_read`, `rec_read`
  >   - anon: `tm_read`, `rec_read`, `rec_create`, `rec_update`
  > - `hash_password(pw) -> str`. The format is `scrypt$32768$8$1$<salt b64>$<hash b64>`, with a 16-byte salt and 32-byte key. Imported hashes use the form `md5$<hex>`.
  > - `verify_password(pw, stored) -> tuple[bool, bool]` returns `(ok, needs_rehash)`.
  > - `TokenStore(store, ttl: timedelta = timedelta(hours=12), clock=time.monotonic)` (in memory, thread-safe, sliding expiry; `lookup` re-reads the user from `store`, so a deleted or demoted user takes effect at once): `issue(user) -> str` (`secrets.token_urlsafe(32)`), `lookup(token) -> User | None`, `revoke(token)`.
  > - `role_for(user: User | None) -> str`; `has_priv(role, priv, privileges) -> bool`.
  > - `attribute_user(request_user: User | None, remote_ip: str, store) -> str`: the user's name, else the name of a user whose `ip` matches, else `"anonymous"`.
  > - Errors `Unauthenticated` and `Forbidden(priv)`.

  Web login verifies with `verify_password`. When `needs_rehash` is true, store `hash_password(pw)` immediately. Privilege checks replace 2.x's `cherrybase.requires_priv` and use `has_priv(role_for(session user), priv, store.get_setting("privileges"))`. A failed check shows the 2.x error message page; it is not a JSON error, since that's the API's job in step 07. `created_by`/`modified_by` for edits made in the web UI come from `attribute_user`.

- **C8 (from step 06, may land after this step), copied unchanged:**

  > `memoryserves.legacy_import.run(data_folder: Path, store_path: Path) -> ImportReport | None`:
  > - Returns None if there's no legacy data.
  > - Otherwise it writes `store_path.with_suffix(".db.importing")` and renames it on success. On failure it raises `LegacyImportError` and leaves `store_path` absent.
  > - `ImportReport(source: Literal["data.pk","data.db"], memories: int, glossaries: int, records: int, users: int, imported_at: datetime)` is stored as the setting `legacy_import_report` = `{"source","memories","glossaries","records","users","imported_at"}`.
  >
  > Hook: `memoryserves.app.run_legacy_import_if_needed(data_folder: Path, store_path: Path) -> ImportReport | None`. 05 creates it as a stub that returns None, marked `# STEP 06`, and 06 fills it in.
  >
  > Import-failed mode: if the hook raises `LegacyImportError`, the app starts without a store. Every web page shows the error with a **Retry import** button (admin), the API behaves as in C5, and `GET /info` still works.
  >
  > First start = `store_path` absent. The banner text is `Imported {memories} memories, {glossaries} glossaries, {records} records and {users} users from Memory Serves 2.x on {date}. The original files were not changed.` The CLI is `memoryserves-cli import-legacy <data_folder> [--db <path>]`.

  This step renders the banner on the home page whenever the setting `legacy_import_report` is present, using the exact text above, and tests that with a setting written directly. In `app.py` startup, call the hook before `Store.open`, as a stub that returns None, marked `# STEP 06`. The import itself, import-failed mode, and the "Import 2.x data…" admin menu item are step 06's. Step 06 runs after this step and edits `app.py`, `cli.py` and an admin template you create here.

- **C9** (this step produces the data folder, logs, and the two executables' entry points; step 09 packages them), copied unchanged:

  > - Data folder: `%ProgramData%\MemoryServes\data` (2.x's default); the store is `memoryserves.db` there.
  > - Logs: `%ProgramData%\MemoryServes\logs\memoryserves.log`.
  > - Executables: `memoryserves.exe` (windowed tray app) and `memoryserves-cli.exe` (console: `serve`, `import-legacy`, `reset-admin`, `export`).
  > - Installer: `packaging\Output\MemoryServes-Setup-<version>.exe` plus `SHA256SUMS.txt` (`<lowercase sha256><two spaces><name>`, LF line endings).

  Here, provide `pyproject.toml` entry points for a GUI script `memoryserves` (tray + server) and the console script `memoryserves-cli` → `memoryserves.cli:main` (C1's `main(argv: list[str] | None = None) -> int`), with subcommands `serve` and `reset-admin` implemented in this step. Steps 06 and 08 add `import-legacy` and `export`. Logs rotate at 5 MB × 5. The data folder is overridable by `--data-folder` and the `data_folder` setting, and tests always pass a `tmp_path`.

- **Not in this step:** `api_v1.py` (step 07), `export.py` and moving download logic (step 08; keep the existing download handlers working via ported code), legacy import (step 06), packaging (step 09).

## Scope and implementation guidance

**Existing (inspected), under `legacy/MemoryServes/`:**

- `main.py` (`MemoryServesApp`: `index`, `help`, `preferences`, `editprefs`, `backdoor`, `exit`; `configure_application`, `set_up_logging`, `launch_app`)
- `repository.py` (`Memories`, `Glossaries`: browse, view, add, edit, delete, merge, `download`, `download_tmx`, upload)
- `site_records.py`
- `admin.py` (`Users`, `Admin`, `Log`)
- `globalsearch.py`, `search.py`, `cherrybase.py` (context, messages, `requires_priv`), `presentation.py` (Mako `TemplateLookup`, `format_num`), `settings.py`, `loc.py`, `language.py`
- `SysTrayIcon.py`, `ClearUsers.py`
- `templates/` (about 40 Mako files)
- `media/js/jquery-1.4.2.min.js`, `media/js/jquery-ui-1.8.custom.min.js`, `media/css/jquery-ui-1.8.custom.css`
- Tests: `test/test_admin.py`, `test_repository.py`, `test_site_records.py`, `test_globalsearch.py`, `test_search.py`, `test_main.py`, `test_cherrybase.py`, `test_presentation.py`, `test_glossary.py`, `test_settings.py`, `test_sys_tray_icon.py`, `test_ClearUsers.py`, `test_loc.py`, `test_language.py`

**Proposed (new), under `src/memoryserves/`:**

- `app.py`: CherryPy wiring.
  - Mounts the web UI at `/`. Leaves `/api/` for step 07: don't mount the 2.x `Api`/`JsonApi`.
  - Configures sessions (`tools.sessions.on`, `httponly`, `samesite='Strict'`), logging (C9), the default port 8765, and the single-instance check (a second launch opens the browser at the running instance, as 2.x `launch_app` did).
  - Contains the step 06 hook described above.
- `web/` (`repository.py`, `site_records.py`, `admin.py`, `globalsearch.py`, `search.py`, `context.py` replacing `cherrybase.py`, `csrf.py`): ported handlers that use the `Store` and `auth`.
  - Fuzzy and substring searching inside the web UI uses `matching` (C3) via `Store.match_entries`. Ported code must not import `edist` or `normalizer`.
- `presentation.py`:
  - `TemplateLookup(directories=[...], default_filters=['h'], output_encoding='utf-8', encoding_errors='replace')`, with `module_directory` under the user's temp/cache folder, not the install folder.
  - The `rich` filter.
  - `format_num` ported to `locale.format_string`.
- `templates/`: ported templates.
  - Escaping is on by default, so remove any manual `|h`. Use `${record.source | rich}` (etc.) where record text is shown.
  - Use `| n` only for already-safe HTML that the code builds, such as flash messages built from constant strings. Escape any user data inside those first.
  - Every `<form method="post">` gets `<input type="hidden" name="csrf_token" value="${csrf_token}">`.
- `csrf.py`: a per-session random token (`secrets.token_urlsafe(32)`), checked on every POST to a web handler. A mismatch or missing token returns 403 with an error page and changes nothing. GET handlers must never change state: convert any 2.x GET that mutates (for example delete links, `exit`) to POST forms.
- `static/`: vendored jQuery 3.7.1 and jQuery UI 1.13.3 (download from code.jquery.com; record SHA-256 hashes in the execution record). Fix template JavaScript for removed APIs (`.live()`→`.on()`, `.bind`, `$.browser`, and so on).
- `tray.py`: port of `SysTrayIcon.py` (pywin32). Its menu has Open, Help and Quit; Quit stops the server cleanly.
- `cli.py`:
  - `serve [--port N] [--data-folder PATH] [--no-browser]`
  - `reset-admin`, which replaces `ClearUsers.py`. It creates or resets an `admin` user with a password typed at the prompt (not echoed), hashed with `hash_password`, and logs the action.
- **Remove:** `backdoor` (no route at all), `profile_app.py`, `sftp.py`, the `media/manual/.doctrees` artifacts (the manual is step 09's).

**Invariants to keep:**

- URL paths of web pages stay as in 2.x, so bookmarks still work. The one exception is the connection-string text.
- Pages work with JavaScript disabled where they did in 2.x.

## Verification

All via `python -m pytest` (plus `ruff check`), using the C1 `app_client` and `store` fixtures:

1. **Ported 2.x tests.** Every 2.x web-UI test file listed above is ported, and either green or deleted with a reason. Put the list with dispositions in the execution record.
2. **A7, written first and expected to fail on the unescaped port.** `test_rich_text_escaping`:
   - Add a record with source `<script>alert(1)</script><b>bold</b>`.
   - GET the browse page and the record view page.
   - Assert the body contains `&lt;script&gt;alert(1)&lt;/script&gt;` and `<b>bold</b>`, and no `<script>alert`.
   - Also cover `context` and `trans`, a disallowed attribute (`<span onclick=...>`) being removed, and a memory name containing `<script>` being escaped by the default filter.
3. **CSRF.**
   - For each state-changing form (record add/edit/delete, memory create/edit/delete, user add/edit/delete, permissions, preferences, global replace, upload, exit), a POST without a token, and one with a wrong token, returns 403 and leaves the store unchanged.
   - The same POST with the page's token succeeds.
   - A GET to each former mutating URL doesn't change state.
4. **Backdoor.** `GET /backdoor` returns 404. `exit` as non-admin is refused. `exit` as admin via POST + CSRF sets the quit flag (assert the flag or hook; don't kill the test process).
5. **Sessions.** The `Set-Cookie` session header includes `HttpOnly` and `SameSite=Strict`.
6. **Auth integration.**
   - An MD5-hashed user (`md5$<hex>`, created directly in the store) logs in through the web form. Afterwards its stored hash starts with `scrypt$`.
   - Default privileges are enforced: anon can browse but gets the "not authorized" page for memory delete.
   - The first run with no users redirects `/` to `/users/welcome`.
7. **Edit attribution.** A record added while logged in as `alice` has `created_by == "alice"`. One added anonymously from a remote IP that matches a user's `ip` gets that user's name. Otherwise it's `"anonymous"`.
8. **Preferences.** Toggling `normalize_case` calls `rebuild_match_cache()`: a web search that depends on case gives the new result.
9. **Connection string.** The memories, glossaries and view pages show `http://<host>:<port>/api/v1/memories/<id>`.
10. **Legacy banner.** With setting `legacy_import_report` set to `{"source":"data.pk","memories":2,"glossaries":1,"records":10,"users":3,"imported_at":"2026-12-01T00:00:00Z"}`, the home page shows the exact C8 banner text. Without it, there's no banner.
11. **CLI.**
    - `memoryserves-cli reset-admin` against a `tmp_path` store (feed the prompt through stdin or monkeypatched `getpass`) creates an admin whose password verifies.
    - `memoryserves-cli serve --port 0 --no-browser --data-folder <tmp>` starts. Then `GET /` on loopback answers 200 or a redirect, and the server shuts down.
12. **Manual smoke check** (record in the execution record): run `memoryserves-cli serve` locally, click through browse, search, global replace, upload, download Felix XML/TMX, users, preferences and log in a browser (the built-in browser pane is fine), and check the jQuery UI widgets work with no console errors.

## Completion criteria

- [ ] All web-UI features in R4 work on Python 3 against `Store` and `auth`; ported tests green or deleted with reasons.
- [ ] Verification checks 2–11 are automated and green; `ruff check` is clean.
- [ ] Manual smoke check (12) recorded, with any console errors fixed.
- [ ] The `rich` allowlist is confirmed against Felix's formatting code (finding recorded).
- [ ] The MemoryImporter decision is made and recorded (dropped, or `upload` subcommand added and tested).
- [ ] jQuery 3.7.1 / jQuery UI 1.13.3 are vendored with their hashes recorded; the old 1.4.2/1.8 files are no longer referenced.
- [ ] The C8 hook stub `run_legacy_import_if_needed` exists in `app.py` and is called before `Store.open`. `cli.main` exists per C1 with `serve` and `reset-admin`.
- [ ] The `app_client` fixture is in `tests/conftest.py`.
- [ ] Committed in the server repo as `[MS-05] …` (no AI attribution); index.md status and commit hash updated.

## Execution record

Engineer, 2026-12-02. Server repo `memory-serves`, branch `main`, base `f7800f0`. Status: **in review**.

**Commits (memory-serves)**

- `f4b008c` `[MS-05] Web UI port: templates, handlers, CSRF, tray, CLI serve/reset-admin`

**Runs (runlog IDs, in the server repo)**

- Baseline at `f7800f0`: green (#108).
- Red, then green: clear-log form (#109, #110 red; #111 green). A7 red on the record view (#112: nh3 dropped `<script>` with its content instead of showing it escaped), fixed by the tag-escaping pass; #113 2 failures (test fixes), security suite green 79 (#114). Pages red (#115: `/memories/list-mems` 404, prefs default), green 38 (#116). CLI and tray green 24 (#117). Legacy ports: #118 red (`format_num`, control characters), #119 green; site_records red (#120, #121: edit onto an existing key), green (#122); admin green 43 (#123); repository #124 (5 failed), #125 (1 failed), search/globalsearch/repository green (#126).
- Full suite before commit: 1126 passed, 268 skipped (#127); ruff red, 12 findings (#128), fixed.
- **Final, clean HEAD `f4b008c`: `pytest -q` 1126 passed, 268 skipped (#129); `ruff check` clean (#130).**

**Security behaviours pinned (tests/test_web_security.py unless noted)**

- A7: `<script>` in record source/trans/context shows as `&lt;script&gt;…`, `<b>` kept, on browse and view; `onclick`, `javascript:` links and `<img onerror>` removed or shown as text, `span style="color:…"` kept; a memory name with `<script>` escaped by the default filter; a template scan fails if any template uses `| n` other than `| n, rich`.
- CSRF, parametrized over 19 forms (record add, edit, edit in place, delete; memory create, edit, delete; upload; merge; per-memory and global replace and replace all; user add, edit, delete; permissions; preferences; clear log): missing or wrong token gives 403 and no change; the page's token succeeds; a GET to each URL changes nothing. `exit` and logout have their own token tests; `exit` by GET is 405.
- Session cookie `HttpOnly` and `SameSite=Strict`; session id regenerated on login; `X-Frame-Options: DENY`.
- `/backdoor` is 404; `exit` refused for non-admins, POST + CSRF as admin calls `AppState.request_quit`.
- Auth: MD5 user logs in and is rehashed to `scrypt$`; wrong password and unknown user give identical pages and both run a scrypt check (dummy hash for unknown users); `next` only accepts local paths; anon delete is refused; no users → `/` redirects to `/users/welcome`, and welcome is refused once a user exists; a non-admin can't change their own role; site_admin pages refuse non-admins.
- Attribution, preferences (`normalize_case` toggles a case-dependent search result), connection strings and the C8 banner: `tests/test_web_pages.py`. CLI checks 11: `tests/test_cli.py`. Tray: `tests/test_tray.py` against a fake win32 API.

**`rich` allowlist finding (felix-cat, read-only).** Felix writes three tags outside the design's list into record text: `<p>` (the HTML record editor, `Felix/SourceAndHtmlEdit.cpp` lines 413 and 427), `<P>` paragraphs (`common/html_formatter.cpp`, used for Word-formatted text) and `<a href=…>` hyperlinks (Excel import, `Felix/data_importer.cpp` lines 406 and 490). Added `p` and `a` (`href` only, `http`/`https`/`mailto` schemes). `span` `style` is limited to colour, background, font and text-decoration properties. Noted in [log.md](log.md).

**MemoryImporter decision: dropped.** It was a wx desktop dialog that uploaded a file to the running server; the web upload page (`/memories/add`, `/glossaries/add`) accepts the same Felix XML formats. `wx` was removed from the legacy placeholder roots. No `upload` subcommand.

**Legacy test dispositions (tests/legacy/server)**

- Ported, `legacy_port` removed, green: `test_admin.py` (deleted `TestUserById`, `test_clear_raises`; reasons in its docstring), `test_site_records.py`, `test_main.py` (`test_backdoor` checks the 404), `test_cherrybase.py` (deleted `test_time`), `test_presentation.py`, `test_settings.py` (deleted `TestGetGlobalConfig`, `test_echo`: `--echo-settings` is not ported), `test_loc.py` (rewritten to the C9 paths), `test_language.py`, `test_mem_parser.py`.
- Step-05 classes ported, step-08 classes left marked: `test_repository.py` (`TestRepository`, `TestMerge`, `TestMemories`, `TestGlossaries`, `TestMergeUpload`), `test_globalsearch.py` (`TestGlobalSearchPage`), `test_search.py` (`TestSearchGlossaries`, `TestSearchMemoriesPage`; the 2.x `SearchTester` base removed).
- Deleted: `test_ClearUsers.py` (replaced by `reset-admin`, `tests/test_cli.py`), `test_sys_tray_icon.py` (replaced by `tests/test_tray.py`), `test_memory_importer.py` (MemoryImporter dropped). `test_glossary.py` was already deleted in step 01.
- Kept for later steps: `fake_cherrypy.py` (still used by `test_api.py`, `test_legacy.py`, `test_repository.py` step-08 classes, `usertests.py`); `lxml` and `sqlalchemy` placeholders (step 06/08 tests).

**Deviations**

- **jQuery not vendored (blocker).** Downloading needs the user's permission, which an orchestrator message is not. Templates reference `/media/js/jquery-3.7.1.min.js`, `/media/js/jquery-ui-1.13.3.min.js` and `/media/css/jquery-ui-1.13.3.min.css` (plus the theme's `images/`). Sources: https://code.jquery.com/jquery-3.7.1.min.js, https://code.jquery.com/ui/1.13.3/jquery-ui.min.js, https://code.jquery.com/ui/1.13.3/themes/base/jquery-ui.min.css and its images. Hashes not yet recorded. The old 1.4.2/1.8 files are not referenced or shipped.
- `rich` shows a disallowed tag as escaped text rather than stripping it (the A7 check requires `&lt;script&gt;` in the body; nh3 alone drops it).
- The data folder is read-only in the web UI (shown on the preferences page); it is set with `serve --data-folder`.
- `submittmx` does not save the chosen languages back to the memory.
- `format_num` always groups with commas (2.x called `setlocale` on each call, which is not thread-safe).
- A missing privilege always redirects to the login page (2.x sent memory delete to the view page).
- Edit onto an existing key replaces that record (2.x behaviour) via `Store.update_record_replacing`.
- XML control characters in uploaded files go through placeholders and are restored, instead of failing the parse.
- 2.x `response.timeout = 1200` is not ported (CherryPy 18 has no response-timeout monitor).
- `memoryserves-cli` console script: not installed in the dev venv (no editable install), so the smoke check ran `memoryserves.cli.main`.

**Manual smoke check (12), partial.** `cli.main(["serve", "--host", "127.0.0.1", "--port", "8797", "--no-browser", "--data-folder", <scratch>])` in the built-in browser: `/` redirected to the welcome page; creating the admin through the CSRF form worked; the home page showed the URL, preferences and admin nav; Quit (POST `/exit`) showed the exit page and the process exited 0. Console: 404s for the three jQuery files and `$ is not defined` at `memoryserves.js:8`, all from the blocker above. Browse, search, replace, upload, download, users and log were exercised by the automated page tests only; the widget check waits for the jQuery files.

**Open questions**

1. Permission to download jQuery 3.7.1 and jQuery UI 1.13.3 from code.jquery.com (URLs above). Recommended: yes; then record SHA-256 hashes, rerun the smoke check with widgets.

**Review round 1 (reviewer runlog #131/#132 at `f4b008c`): fixes**

- Commit (memory-serves): `dc64df0` `[MS-05] Review round 1: rich ampersands, absolute links, inert styles, body-only CSRF, login timing`.
- Red: 16 new regression tests failed (#133). Green: security, pages and affected legacy tests 209 passed (#134). **Final, clean HEAD `dc64df0`: `pytest -q` 1155 passed, 268 skipped (#135); `ruff check` clean (#136).**
- `rich` ampersands: the tag-escaping pass now decodes character references and re-escapes the text. Before, `AT&T rocks` came out as `AT&T; rocks` and `a&b` as `ab`. Tests: `AT&T rocks`, `R&D, Q&A.`, `a&b`, `x & y`, `&lt;b&gt;` (shows as the literal text `<b>`), `&amp;` and numeric references, plus the record view page.
- `rich` links: `a href` keeps only absolute `http(s)://host` and `mailto:` links. Relative, protocol-relative (`//evil.example/`), fragment, `javascript:` and `data:` links lose the `href`. Tested both ways.
- `rich` styles: a `span style` that calls any CSS function except `rgb`/`rgba`/`hsl`/`hsla`, or contains a CSS escape (`\`) or comment, is dropped whole. This covers `url(...)` in any case and `image-set(...)`. Colours and `background:<colour>` are kept. Tested both ways.
- CSRF: the token is read from the request body only. A token in the query string is removed and ignored. Test: a POST to `/log/clear?csrf_token=<valid>` gets 403 and the log is kept.
- Login timing: unknown names and users still on a non-scrypt hash (`md5$`) also run a dummy scrypt check, so every login path does scrypt work. Test: a spy on `auth.verify_password` sees a `scrypt$` check for an md5 user (right and wrong password), a wrong scrypt password and an unknown name.

**Test changes the first record did not list**

- `test_cherrybase.py`:
  - `TestToDate.test_plain` and `test_uni` deleted: they passed a date string through `to_date`. Store values are datetimes and `downloads.to_date` takes only datetimes or `None` (Python 3 has no separate unicode type for `test_uni` to cover). Replaced by `test_aware_utc_is_shown_in_local_time` and `test_none_is_now`.
  - `TestMessages.test_add_fresh` and `test_get_plain` deleted: they poked the 2.x `session["msgs"]` list through `fake_cherrypy`. Messages are now `(kind, text)` pairs shown escaped. The kept tests check them through `app_client` (shown once, then cleared).
  - `TestLog.test_info`/`test_warn`/`test_error` merged into one test parametrized over the severity; the log is now the store's.
  - `TestGetUserName.test_session_no_user_ip_match_username_set`, `test_session_nouser_ip_nomatch_username_set` and `test_session_has_username` deleted. 2.x cached the name in `session["username"]` and named anonymous users after the server's computer name. 3.x attribution is `auth.attribute_user(user, ip, store)`: the logged-in user, else a stored user `ip` match, else `anonymous` (C4), with no session cache.
- `test_loc.py`, 24 tests down to 9. The 2.x tests covered `module_path`/`we_are_frozen` (`TestGetModulePath`, 2), the frozen variants of the folder lookup (`TestGetDirFrozen`, 6), `%LOCALAPPDATA%` lookup (`TestGetFakedDirs`, 6) and resource copying (`TestEnsureResDir`, 4). 3.x has none of these: templates and static files live in the package and data lives in the C9 folder. `TestGetDir` (6 → 5) checks the package and C9 folders, and `TestResolveDataFolder` (4, new) covers `--data-folder` and the `data_folder` setting redirect. Frozen-exe paths are step 09's.

**More deviations**

- `Store.clear_log()` was added, extra to C2, for the web UI's Clear Log (test in `tests/test_store.py`).
- Edit onto an existing key: `Records.update` uses `Store.update_record_replacing`, so saving a record whose new source/trans equals another record's deletes that other record. This only needs `rec_update`, not `rec_delete`. It matches 2.x, where records were keyed by (source, trans). There are no user-facing release notes yet; step 09 should mention it in the manual or release notes.

**Hand-off to step 09.** Mako's compiled template modules go to `%TEMP%\MemoryServes\templates-<version>` (`presentation.module_directory`). If the server ever runs as SYSTEM (a service), that is `C:\Windows\Temp`, which other users can write to: a code-planting path. Use a private per-install directory, for example under the data folder with an ACL limited to the service account, or turn off module caching.

**Review round 2: clean.** Reviewer opus at `dc64df0`: `pytest -q` 1155 passed, 268 skipped (#137); `ruff check` clean (#138). The reviewer confirmed the 16 round-1 regression tests fail on `f4b008c` and re-probed the style and href filters with bypass attempts. Remaining: vendor jQuery 3.7.1 / jQuery UI 1.13.3 (with SHA-256 hashes) and rerun the widget smoke check, pending the maintainer's download OK.

**jQuery vendored and widget smoke check (engineer, 2026-12-04; maintainer OK given 2026-12-02 for these downloads from code.jquery.com only).**

- Commit (memory-serves): `830ea53` `[MS-05] Vendor jQuery 3.7.1 and jQuery UI 1.13.3 with hashes; package static files and templates`. This closes the "jQuery not vendored" deviation and open question 1.
- Files, under `src/memoryserves/static/` (served at `/media/`): `js/jquery-3.7.1.min.js`, `js/jquery-ui-1.13.3.min.js`, `css/jquery-ui-1.13.3.min.css`, `css/images/ui-icons_{444444,555555,777620,777777,cc0000,ffffff}_256x240.png` (the theme's relative `images/` folder). SHA-256 of every file, source URLs and the MIT note are in the server repo's `PROVENANCE.md` ("Vendored third-party files"). Version banners checked. The base64 SHA-256 of the two `.js` files equals the SRI hash code.jquery.com publishes (`/jquery/`, `/ui/` pages); it publishes none for the theme CSS or images.
- `pyproject.toml` gained `[tool.setuptools.package-data]` for `templates/**/*` and `static/**/*` (there was none, so a built wheel would have lacked both). Not built or installed here; step 09 should confirm in the real package.
- Runs: `pytest -q` 1155 passed, 268 skipped (#142); `ruff check` clean (#144). (#140 and #141 were my quoting mistakes, exit 127.)
- Smoke check, `cli.main(["serve", "--host", "127.0.0.1", "--port", "8798", "--no-browser", "--data-folder", <scratch>])`, admin created with `reset-admin` (password only in a scratch file, since deleted), built-in browser pane:
  - `jQuery.fn.jquery === "3.7.1"`, `jQuery.ui.version === "1.13.3"`; style.css, the jQuery UI CSS, both scripts and memoryserves.js all 200; the icon PNGs serve 200.
  - Pages exercised: memories list, create memory, add record, browse (Details and Edit blind toggles, in-place edit over AJAX: translation and message updated, `modified_by` admin), memory delete confirmation dialog (jQuery UI dialog rendered with theme icon; Cancel closes it), view page connection string `http://127.0.0.1:8798/api/v1/memories/1` and Copy button label change; search, replace, global search, users, preferences, log, glossaries and help return 200.
  - Console: no errors from the pages. Two entries came from my own probing: a 404 for a URL I guessed (`/records/browse/1/`), and a clipboard `NotAllowedError` when the copy click was triggered by script while the pane was unfocused (`writeText` promise has no `.catch`; a real click in a focused page is fine). Not tested in the browser: upload, TMX/XML download, global replace, users edit, preferences save; these remain covered by the automated tests.
  - Server stopped through the Quit button (POST `/exit`); port 8798 no longer answers.
