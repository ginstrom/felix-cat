# Step 06: Legacy 2.x data import

Plan: [index.md](index.md) · Design: [../../designs/memory-serves-rescue.md](../../designs/memory-serves-rescue.md) (§3.1, §4.2, §5.2.4, §6.1) · Repo: server (`..\memory-serves`)

## Objective

When Memory Serves 3.0 first starts on a machine that ran 2.x, it imports the 2.x data (`data.pk`, or failing that the older `data.db`) into a new `memoryserves.db`. It never changes the original files, and it reports what it imported. A CLI command and an admin action can retry the import.

## Requirements and context

- **R6:** on first start, import 2.x data from the data folder without changing the originals, and report counts of imported memories, records and users.
- **R8 (part):** imported MD5 password hashes are stored as `md5$<hex>`. Step 04's `verify_password` rehashes them to scrypt at the next login.
- **A2 (automated part):** a populated 2.x data folder imports with matching counts, users can log in, and `data.pk` is byte-identical afterwards. A2 on a real VM upgrade is step 13.
- **Design §6.1:** the import is one-way. IDs are preserved, so 2.x connection strings `.../api/mems/<id>/` still name the same memory.
- **Security (§6.3):** never `pickle.load` the snapshot. Use a restricted unpickler that resolves only allowlisted classes.

### What 2.x wrote (inspected in `legacy/MemoryServes/`, copied in step 01 from `felix-cat-original/companion-tools/memoryserves/MemoryServes/`)

- **`data.pk`** (`dataloader.do_save`): `cPickle` protocol 2 of the dict `{"memories", "users", "log", "next_id"}`.
  - `memories` maps `int id` to a memory dict: `name, memtype ('m'|'g'), creator, created_on, client, source_language, target_language, notes, modified_by, modified_on, normalize_case, normalize_width, normalize_hira, id`, plus `records`. `records` is a dict keyed by `(source, trans)`, or by `source` alone when one-translation-per-source was set, whose values are `model.MemoryRecord` objects.
  - A record's state (`MemoryRecord.__getstate__`/`__setstate__`) is `source, trans, source_cmp, trans_cmp, context, created_by, modified_by, date_created, last_modified, reliability, validated, ref_count, memory_id, id`.
  - `users` is a dict of user dicts (`model.user2d`: `id, name, role, password, ip`), where `password` is unsalted MD5 hex (`legacy.make_hash`).
  - `log` is a list of log entries (`model.log2d`).
  - Datetimes are naive. Strings may be `unicode` or byte `str`.
  - `dataloader.load_pickle_data` shows that old pickles may reference the module name `model` directly. Allow both `model` and `MemoryServes.model`.
- **`data.db`**: the older SQLAlchemy SQLite file. Its tables are `memories`, `records`, `users` and `log`, with the columns in design §3.1 / `dataloader.get_engine`.
- **Preferences and privileges** (`normalize_*`, `one_trans_per_source`, `data_folder`, `user_privs`) are in 2.x's prefs file, not in `data.pk`. Read `legacy/MemoryServes/settings.py` (`serialize_prefs`, `get_prefs`, and the config handling around line 265) to find its location and format before writing that part.
  - If it's a pickle, it goes through the same restricted unpickler.
  - If it's missing, fall back to the 2.x defaults (`get_default_prefs`), which grant every role every privilege. That's what the 2.x install was really running with, so carry it over unchanged. The new defaults (C4) apply only to new installs.
- **The archive's `data/data.db` and `testdata.db`** (11,264 bytes each) are real 2.x SQLite files. Use them as the starting `data.db` fixtures. Inspect them first; if they're schema-only, add rows with Python 3 `sqlite3` using the 2.x DDL. That's plain SQLite and needs no Python 2.

## Dependencies

- **03 (C2)**: `Store.open`, `Store.bulk_load` (empty store only; keeps ids; advances AUTOINCREMENT; one transaction), `set_setting`, `NotFound`/`KeyConflict`, and the model dataclasses.
- **04 (C4)**: the stored hash form `md5$<hex>`, and `verify_password` returning `needs_rehash` for it.
- **05 (must be done)**: creates `app.py` with the C8 hook stub `run_legacy_import_if_needed` (marked `# STEP 06`), `cli.py` with `main` (C1), the admin templates, the CSRF form helper, the `app_client` fixture, and the home-page banner rendered from the `legacy_import_report` setting. This step fills in the hook, adds import-failed mode, the admin "Import 2.x data…" route and template, and the `import-legacy` subcommand.
- **Runs in parallel with 07.** Both register a route in `app.py`; whichever lands second rebases.
- **Environment:** Python 3.12 (index blocker). Generating the `data.pk` fixtures needs **Python 2.7**, which is a download that needs the maintainer's OK. Alternatively, run on the Felix test VM. Ask, and don't work around it, for example by hand-crafting Python 2 pickles.

### Contracts (copied from the index)

**C2. Data model and Store** (produced by 03; consumed by 04–08)
`memoryserves.model` (dataclasses; times are timezone-aware UTC `datetime` or `None`):
- `Memory(id: int, name: str, memtype: Literal["m","g"], creator: str, created_on, client: str, source_language: str, target_language: str, notes: str, modified_by: str, modified_on)`
- `Record(id: int, memory_id: int, source: str, trans: str, context: str, created_by: str, modified_by: str, date_created, last_modified, reliability: int, validated: bool, ref_count: int)`
- `User(id: int, name: str, role: Literal["admin","user","guest","anon"], password_hash: str, ip: str)`
- `LogEntry(id: int, severity: str, at, message: str, user: str)`

`memoryserves.store.Store` (the parts this step uses):
- `Store.open(path: Path) -> Store` creates the schema if absent, WAL, `synchronous=FULL`, `schema_version` = 1. Also `close()`.
- Settings: `get_setting(key, default=None)`, `set_setting(key, value)` (JSON-serialisable values). Setting `normalize_*` calls `rebuild_match_cache()`. Setting `one_trans_per_source` to true collapses each memory to the most recently modified record per source, then rebuilds the cache, in the same transaction. Keys: `normalize_case`, `normalize_width`, `normalize_hira` (bool, default true), `one_trans_per_source` (bool, default false), `privileges` (C4 shape), `legacy_import_report` (C8 shape or absent), `data_folder` (str).
- `bulk_load(memories, records, users, settings: dict, log)` works only on an empty store. It keeps the given ids and advances the records, memories and users AUTOINCREMENT sequences past them, all in one transaction.
- Invariants: every mutating method commits before returning; record, memory and user ids are never reused.

**C4. Auth** (the part this step uses): `PRIVILEGES = ("site_admin","tm_create","tm_read","tm_update","tm_delete","rec_create","rec_read","rec_update","rec_delete")`, `ROLES = ("admin","user","guest","anon")`. The `privileges` setting has the shape `dict[str, dict[str, bool]]` (role → privilege → granted). Imported hashes use the form `md5$<hex>`, and `verify_password(pw, stored) -> tuple[bool, bool]` returns `(ok, needs_rehash)`.

**C8. Legacy import** (produced by this step)
`memoryserves.legacy_import.run(data_folder: Path, store_path: Path) -> ImportReport | None`:
- Returns None if there's no legacy data.
- Otherwise it writes `store_path.with_suffix(".db.importing")` and renames it on success. On failure it raises `LegacyImportError` and leaves `store_path` absent.
- `ImportReport(source: Literal["data.pk","data.db"], memories: int, glossaries: int, records: int, users: int, imported_at: datetime)` is stored as the setting `legacy_import_report` = `{"source","memories","glossaries","records","users","imported_at"}`.

Hook: `memoryserves.app.run_legacy_import_if_needed(data_folder: Path, store_path: Path) -> ImportReport | None`. 05 creates it as a stub that returns None, marked `# STEP 06`, and 06 fills it in.

Import-failed mode: if the hook raises `LegacyImportError`, the app starts without a store. Every web page shows the error with a **Retry import** button (admin), the API behaves as in C5, and `GET /info` still works.

First start = `store_path` absent. The banner text is `Imported {memories} memories, {glossaries} glossaries, {records} records and {users} users from Memory Serves 2.x on {date}. The original files were not changed.` The CLI is `memoryserves-cli import-legacy <data_folder> [--db <path>]`.

**C5 (the part this step uses), copied from the index:** **Import-failed mode** (C8): while the store is unavailable because a legacy import failed, every `/api/v1/` path except `GET /info` returns 500 `internal` with the message `Memory Serves could not import Memory Serves 2.x data. See the server log.` Step 07 owns the API handlers. Implement this as an app-level check that 07's dispatcher calls (or a CherryPy tool on `/api/v1/`), so whichever step lands second only wires it in.

**C9. Server data folder** (the part this step uses): the data folder is `%ProgramData%\MemoryServes\data` (2.x's default), and the store is `memoryserves.db` there. Logs go to `%ProgramData%\MemoryServes\logs\memoryserves.log`.

## Scope and implementation guidance

**Files** (all proposed; the server repo layout is C1):

- `src/memoryserves/legacy_import.py`
- `src/memoryserves/cli.py` (add the `import-legacy` subcommand; `cli.py` is created by 05)
- the startup hook and admin route in `src/memoryserves/app.py`, plus one small template for the failure page
- `tests/test_legacy_import.py`
- `fixtures/legacy/`

**`legacy_import.py`:**

1. **Source selection.** Use `data.pk` if it's in `data_folder`; else `data.db`; else return None. If the 2.x prefs file names a different `data_folder`, look there too (the caller passes the default folder).
2. **Restricted unpickler.** Subclass `pickle.Unpickler`; `find_class` allows only:
   - `model.MemoryRecord` / `MemoryServes.model.MemoryRecord` → a local shim class accepting `__setstate__`
   - `datetime.datetime`, `datetime.date`
   - `copy_reg._reconstructor` (Python 2 name) → `copyreg._reconstructor`
   - `__builtin__.object/dict/list/set/tuple` (Python 2 names)

   Anything else raises `pickle.UnpicklingError`. Load with `encoding="utf-8"`. If that raises `UnicodeDecodeError`, retry with `encoding="latin-1"`, and decode any `bytes` values as UTF-8 with `latin-1` as the fallback, so all text ends up as `str`.
3. **`data.db`.** Read with stdlib `sqlite3` in read-only URI mode (`file:...?mode=ro`), so the file can't be modified.
4. **Mapping to C2:**
   - Drop `source_cmp`/`trans_cmp`; 03's match cache recomputes them.
   - Naive datetimes are server-local time: convert with the local zone (`datetime.astimezone()` on the naive value), then to UTC.
   - `None` text fields become `""`.
   - `reliability` is clamped to 0–9, and `validated` becomes `bool`.
   - A user's `password` becomes `password_hash = "md5$" + hex`. A role not in `ROLES` maps to `user`, with a log entry.
   - Each log entry becomes `LogEntry`.
   - Settings: `normalize_case/width/hira`, `one_trans_per_source`, `privileges` (2.x `user_privs`, filled out to every C4 role and privilege; missing ones are `False`), and `data_folder`.
5. **Duplicate keys.** If two records collide on the 3.0 key rule (possible only through data quirks), keep the one with the later `last_modified`. Log each one dropped and count them in the log entry, not in the report.
6. **Write.** Delete any stale `*.db.importing`. Then `Store.open(importing_path)`, `bulk_load(...)`, `set_setting("legacy_import_report", ...)`, `close()`, and `os.replace(importing_path, store_path)`. Wrap failures in `LegacyImportError` and remove the partial file. Never open the source files for writing, and never rename, move or delete them.
7. **Counts.** `memories` = memtype `m`, `glossaries` = memtype `g`, `records` = every imported record, `users` = imported users.

**Startup hook (`app.py`).** Fill in 05's stub `run_legacy_import_if_needed(data_folder, store_path)`: if `store_path` is absent, call `legacy_import.run` and return its result.

- **Success:** log the C8 banner text at info level. The store now exists, and 05's banner reads the setting.
- **None:** create the empty store as usual.
- **`LegacyImportError`:** log it with its traceback. **Don't create `memoryserves.db`.** Start in import-failed mode, as C8 and C5 define it: web pages show the error and a **Retry import** button, and the API answers per C5 (`GET /info` works; everything else is 500 `internal` with the C5 message).

  Nothing is stored in this mode, so no edits can be lost. A successful retry switches to normal mode without a restart.

**Admin "Import 2.x data…"** (POST + CSRF, using 05's form helper). This is available in import-failed mode, or to a `site_admin` while the store is still empty (no memories and no users).

- It runs the same import into a temp path. On success it closes the empty store and swaps in the imported one.
- In any other state it refuses with "Import is only possible into an empty server."

**CLI.** `memoryserves-cli import-legacy <data_folder> [--db <path>]` (the default `--db` is `<data_folder>\memoryserves.db`).

- It refuses if the target exists.
- On success it prints the banner text; on failure it prints the error and exits 1. With no legacy data it prints `No Memory Serves 2.x data found in <folder>.` and exits 2.

**Fixtures (`fixtures/legacy/`)**, each with its expected counts in `fixtures/legacy/README.md`, along with how the file was made:

- `v2-data-db/data.db` (and, if it differs usefully, `v2-testdata-db/data.db`) from the archive's `data/data.db` and `testdata.db`, with rows added via `sqlite3` if they're schema-only.
- `v2-pickle/data.pk` + prefs file. Generated **once with Python 2.7** by running the archive's own `dataloader.do_save` and `settings.serialize_prefs` against hand-built data. Include:
  - two memories and one glossary
  - Japanese text, full-width characters and a supplementary-plane character
  - a record with `None` context
  - a `str` (byte) field and a `unicode` field
  - naive datetimes
  - three users with MD5 hashes and known plain passwords (recorded in the README; they're test values)
  - log entries
  - non-default `user_privs`
- `v2-pickle-onetrans/data.pk`: the same with `one_trans_per_source` set (records keyed by source).
- `malicious/data.pk`: a pickle whose `__reduce__` calls `os.system`. **Build it in the test at runtime with Python 3, and don't commit it.**

**Exclusions.** No changes to the Store schema or to C2/C4/C8 shapes. No Felix changes. No importing of 2.x web sessions or tokens. No downgrade or export back to 2.x format (export is step 08).

## Verification

`python -m pytest tests/test_legacy_import.py` and `ruff check`, both green. All tests use `tmp_path` copies of the fixtures.

1. **Pickle import:** `run()` on `v2-pickle` returns the README's counts. Every memory keeps its id and fields. Record text, context, ids, `memory_id`, reliability, validated and ref_count match. Times are UTC-aware and equal the local→UTC conversion of the fixture values (pin the zone with `TZ`/`time.tzset` where available, or compute the expected value with the same conversion). The settings `privileges` and `normalize_*` match the fixture prefs.
2. **Old-SQLite import:** the same checks on `v2-data-db`, with `source == "data.db"`.
3. **Originals untouched:** the SHA-256 of every file in the fixture folder is identical before and after a run, including a failed run (A2).
4. **Passwords:** an imported user logs in through step 04's `verify_password` with the README password (`ok=True, needs_rehash=True`). After the login flow (`app_client.login`), the stored hash starts with `scrypt$`.
5. **Restricted unpickler:** the runtime-built malicious pickle raises `LegacyImportError`, no `memoryserves.db` or `.db.importing` file is left behind, and the payload's side effect didn't happen. Use a harmless marker-file command and assert the file doesn't exist.
6. **Atomicity:** inject a failure in `bulk_load` (monkeypatch) and check that `store_path` is absent and no `.importing` file remains.
7. **No legacy data:** `run()` returns None, and startup creates an empty store with no `legacy_import_report`.
8. **Startup modes** (through `app_client`, from C1):
   - With legacy data, the home page shows the C8 banner with the right counts.
   - With a corrupt `data.pk`, pages show the import error, `GET /api/v1/info` still answers 200, `GET /api/v1/memories` returns 500 `internal` with the C5 import-failed message, and `memoryserves.db` doesn't exist. (If step 07 hasn't landed yet, test the app-level check directly and add the HTTP assertion when 07 lands.)
   - After replacing the fixture with a good one, "Retry import" succeeds and the API answers normally.
9. **Admin action guard:** on a store with data, the import action refuses with "Import is only possible into an empty server." and changes nothing.
10. **CLI:** exit code 0 with the banner text, 1 on failure, 2 with no data; it refuses an existing target.
11. **ID sequence:** after importing, a new record gets an id greater than the highest imported one (`bulk_load` advanced the sequence).

## Completion criteria

- [ ] `legacy_import.py`, the startup hook, the admin action, the CLI subcommand and fixtures (with README) are committed in the server repo with message `[MS-06] Legacy 2.x data import`, with no attribution lines.
- [ ] Tests 1–11 pass. `python -m pytest` (whole suite) and `ruff check` are green.
- [ ] The `data.pk` fixtures were generated with Python 2.7 (or on the VM) with the maintainer's OK, and the README records the exact commands.
- [ ] index.md: step 06 status and commit updated. Any C8 deviation is recorded in the execution record **and** raised with the maintainer before changing the index.

## Execution record

Engineer, 2026-12-04. Server repo worktree `memory-serves-06`, branch `ms-06-legacy-import`, base `dc64df0` (not rebased; step 07 is in parallel). Status: **in progress — everything except the Python 2.7 `data.pk` fixtures is built and green; those are made on the test VM next.**

**Commits (memory-serves, branch `ms-06-legacy-import`)**

- `908882f` `[MS-06] legacy_import: restricted unpickler, data.pk and data.db mapping, run() with atomic write`
- `2da8f35` `[MS-06] First-start import, import-failed mode, Retry import / Import 2.x data, CLI import-legacy`
- `df7e114` `[MS-06] Port the 2.x dataloader/legacy/date tests to legacy_import; fixtures README and the Python 2.7 pickle generator`
- `495b4f3` `[MS-06] VM script for the Python 2.7 pickle fixtures`

The completion criterion's single commit `[MS-06] Legacy 2.x data import` became four sub-task commits (implement-step: one per sub-task). The fixture commit comes after the VM run.

**Runs (runlog IDs, server repo)**

- Baseline `dc64df0`: `pytest` 1155 passed, 268 skipped (#143); `ruff` clean (#145).
- Mid-step at `908882f` + changes: 1225 passed, 279 skipped (#151); ruff clean (#152). At `2da8f35` + changes: 1261 passed, 240 skipped (#154); ruff clean (#155).
- **Final, clean HEAD `495b4f3`: `pytest -q` 1261 passed, 240 skipped (#156); `pytest tests/test_legacy_import.py` 70 passed, 11 skipped (#158); `ruff check` clean (#159).** The 11 skips: 10 need `fixtures/legacy/v2-pickle*/` (VM), 1 needs step 07's `/api` mount.
- Red/green (direct pytest runs, not runlog): unpickler tests red 19/19 (`NotImplementedError` stub), green. `run()` mapping tests red 10/10 (no `run`), green. Hook, import-failed web mode, retry, admin action and API guard red 13/13 (no `open_store`/`import_into`/tool), green after two test fixes (an open store has `-wal`/`-shm` files; the `/api` skip test asked for a 404 the failure page doesn't give). CLI red 6/6, green. Ported 2.x tests red 22/22 (`record_from_2x`, `memory_from_2x`, `parse_pickled` missing), green.
- Written after the code they cover, and green on first run: the repair, location and failure tests in `test_legacy_import.py` (except three, below) and the `data.db` tests. Of the three that failed first, one was a real defect: **2.x times before 1970 failed the import** (`datetime.astimezone()` raises `OSError` on Windows for them, and so did the fallback's 1970-01-02 reference); fixed by using the local offset of 2000-01-01 for those times. The other two were test-helper bugs (records keyed by the same `(source, trans)` collapsed in the test's own dict; a keyword clash).

**What is done (verification items)**

1. Pickle import: tests run on the stand-in pickle (green) and are parametrized over the committed `v2-pickle` fixture (skipped until it exists). 2. `data.db` import: `v2-data-db` (real archive file plus rows) and `v2-testdata-db` (archive file as is), green. 3. Originals untouched: SHA-256 of the fixture folder before/after a successful, a malicious and a failed (`bulk_load` raises) run, green. 4. Passwords: every imported user verifies with `(True, True)`; `app_client.login` stores `scrypt$` (in the retry test), green. 5. Restricted unpickler: runtime-built `os.system` pickle raises `LegacyImportError`, no marker file, no `memoryserves.db` or `.importing`, green; plus every other global refused (11 cases). 6. Atomicity: `bulk_load` monkeypatched to raise, nothing left, green. 7. No legacy data: `run()` returns None; `open_store` creates an empty store without `legacy_import_report`, green. 8. Startup modes: banner on the home page; corrupt `data.pk` gives the error page (503) on every page with **Retry import**, static files still served, no `memoryserves.db`; retry after fixing the file switches to normal mode without a restart. API: `tools.ms_import_failed` tested on a stand-in `/api/v1` app (info 200; others 500 `internal` with the C5 message, JSON); the HTTP test against the real tree skips until 07 mounts `/api`. 9. Admin guard: a server with data refuses with "Import is only possible into an empty server." and is unchanged, green. 10. CLI: 0 + banner, 1 on failure, 2 with no data, refuses an existing target, `--db`, green. 11. ID sequence: new record, memory and user ids are above the imported ones, green.

**Stand-in pickles (said exactly).** `tests/py2pickle.py` writes opcode streams by hand, following 2.7's `Modules/cPickle.c` for the types 2.x saved: protocol 2 with `fast = True` (no memo; `SETITEMS`/`APPENDS` batches of 1000; `TUPLE1-3`; `SHORT_BINSTRING`/`BINSTRING` for a 2.x `str`; `BINUNICODE` with UTF-8 `surrogatepass` as a narrow build wrote; `datetime` as `GLOBAL` + 10-byte state + `REDUCE`; `MemoryRecord` as `GLOBAL model MemoryRecord`, `EMPTY_TUPLE`, `NEWOBJ`, `(None, state)`, `BUILD`) and protocol 0 with memo for the prefs, with `\n` → `\r\n` for Windows text mode. It is a faithful stand-in for the opcodes, not for what 2.1.3's code put in them; the committed VM fixtures are the evidence for that. The malicious pickle is built by Python 3's own `pickle`, as the task says.

**Deviations and decisions (no C2/C4/C8 shape changed)**

1. **Unpickler encoding.** Loads with `encoding="bytes"`, then decodes every byte string as UTF-8 (`surrogatepass`), else Latin-1. The task's `encoding="utf-8"` then `latin-1` retry doesn't work for 2.x data: every 2.x `datetime` state is a byte string that isn't valid UTF-8 for years 2000-2031, so the first attempt always fails, and the Latin-1 retry turns UTF-8 byte strings (2.x `str` with Japanese) into mojibake. `bytes` keeps `str` and `unicode` apart and `datetime` states intact.
2. The allowlist also accepts the Python 3 spellings (`builtins.*`, `copyreg._reconstructor`) of the same allowed objects.
3. **`data_folder` setting** is the folder of the new store, not the 2.x prefs' `data_folder`. Storing the 2.x folder would make `app.resolve_data_folder` switch to it on the next start, find no `memoryserves.db` there, and import a second copy. The 2.x prefs' folder is still where `data.pk` is looked for first (2.x saved it there; `data.db` lived in the default folder).
4. `show_systray_icon` is carried over from the prefs as well (05's tray reads it).
5. **Who may retry.** In import-failed mode there is no store and so no users or admin. Retry and "Import 2.x data…" are allowed from a loopback address (the server computer) or to a logged-in `site_admin`; other browsers see "open Memory Serves on the computer that runs Memory Serves". "Empty" is no memories and no users (as the task says), which in practice means before the first admin is created, so the link is on the welcome page; the admin page lists it only while the store is empty (possible only if the stored privileges give `anon` `site_admin`, as the 2.x defaults did). A GET shows the page; only POST + CSRF imports.
6. Repairs, each logged to the server log and as an entry in the imported store's log (one entry per item; there is no separate count entry): duplicate keys (later `last_modified` kept, ties by id), empty source or translation (skipped), missing or repeated record ids (new ids above the highest), repeated or empty user names (first kept), unknown role (`user`), unknown memtype (`m`), empty memory name (`Memory <id>`), records whose memory doesn't exist in `data.db` (skipped, server log only). A record or memory of the wrong type fails the whole import (2.x logged and skipped such a memory; the ported 2.x test documents the change).
7. Unreadable 2.x times are stored as empty (2.x substituted the current time). Times before 1970 use the 2000-01-01 local offset (Windows limit).
8. `run()` refuses an existing `store_path` (`LegacyImportError`); the report setting is written by `bulk_load` in the same transaction; failed-mode pages answer 503; `reset-admin` prints the import error and exits 1 instead of a traceback.
9. The banner text moved to `legacy_import.BANNER`/`banner()`; 05's home page calls it.

**For step 07 (C5 import-failed mode)**

- Turn on the check on the `/api` mount: call `app.install_tools()` and add `"tools.ms_import_failed.on": True, "tools.ms_import_failed.state": state` (or call `app.import_failed_api_error(state, method, full_path)` in the dispatcher). `tests/test_legacy_import.py::test_api_in_import_failed_mode_over_http` then stops skipping (it checks `"/api" in tree.apps`).
- `AppState.store` can be None (import-failed mode) and can be replaced while running (`attach_store` after a retry or an admin import), which also replaces `state.tokens`. Read `state.store`/`state.tokens` per request; don't cache them.

**Waiting on the VM (next run)**

- Download `python-2.7.18.amd64.msi` from python.org (maintainer OKed), make `fixtures/legacy/v2-pickle/` and `v2-pickle-onetrans/` with `fixtures/legacy/make_v2_pickles.cmd` in the VM (steps in `fixtures/legacy/README.md`), commit them with the console log in the README, and rerun `pytest`: the 10 fixture skips must pass. Until then completion criteria 2 (all tests pass) and 3 (fixtures made with Python 2.7) are open, and index.md is not updated (the orchestrator owns it in this parallel run).

**Ported 2.x tests.** `tests/legacy/server/test_dataloader.py` and `test_legacy.py` rewritten onto `legacy_import`/`model.parse_validated`; the step-06 classes in `test_model.py` (`TestModelFuncs`, `TestRecordModel`, `TestMassageRecords`, `TestMassageMemories`, `TestMemory`, `TestModelParsing`, `TestRecord`) ported to `legacy_import.legacy_time`, `record_from_2x`, `memory_from_2x` and `parse_pickled`; no `legacy_port` marker for step 06 remains. Dropped: `TestRecordModel.test_cmp*` (cmp values are the match cache, covered by `TestMemoryRecord`) and the `memory_id=None` case (a record's memory is the one holding it).
