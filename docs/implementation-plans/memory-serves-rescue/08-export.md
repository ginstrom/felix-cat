# Step 08: Export (Felix XML, TMX, ZIP); retire Memory Serves Exporter

Plan: [index.md](index.md) · Design: [../../designs/memory-serves-rescue.md](../../designs/memory-serves-rescue.md) (§2 R10, A9; §3.2; §5.1; §5.3) · Repo: **server** (`..\memory-serves`, a sibling of the felix-cat checkout)

## Objective

Any memory or glossary can be downloaded as Felix XML or TMX, both from the web UI and through API v1 (`tm_read`). An admin can download every memory and glossary as one ZIP. All export code lives in `memoryserves.export`. The 2.x Memory Serves Exporter (a separate wxPython tool) is retired: it isn't ported, and the manual says so.

## Requirements and context

- **R10.** Export folds in Memory Serves Exporter. Any memory or glossary can be downloaded as Felix XML or TMX through the web UI and through the API (`tm_read`). An admin can download every memory and glossary in one ZIP.
- **A9** (automated counterpart here; the manual run is step 13):
  1. Download a memory as Felix XML and open it in Felix: same record count and text.
  2. Do the same with TMX.
- **What the Exporter did** (design §3.2). `legacy/memoryservesexporter/` (`exportdata.py`, `main.py`) scraped the server's HTML browse pages and `rec_by_id`, and wrote a Felix XML `<memory>` file. All of that is covered by the server's own Felix XML download (2.x `repository.py:714`, `download`) and TMX download (`download_tmx`, `repository.py:729`) for any user with `tm_read`.
- **2.x behavior to keep** (in `legacy/MemoryServes/repository.py`, inspected):
  - `download(memid)` returns `create_download_file(item)` as `application/xml` with `Content-Disposition: attachment; filename=<search.make_xml_filename(name, is_memory)>`.
  - `download_tmx(memid)` (alias `download-tmx`) maps `source_language`/`target_language` to codes with `language.get_codes`. If either code is missing, it renders `download_tmx.html` so the user can pick languages from `LANG_CODES`, then builds the file with `make_tmx_download` using `TMX/writer.py`.
  - Port these behaviors and file formats. Don't redesign them.

### Contracts (copied from the index; don't change them)

**C5 (excerpt; this step produces these two endpoints).** Base `http://<host>:<port>/api/v1`; the default port is 8765. The optional header is `Authorization: Bearer <token>`; without it the caller is `anon`. Errors are `{"error":{"code":"<code>","message":"<text>"}}` with 400 `bad_request`, 401 `unauthenticated`, 403 `forbidden`, 404 `not_found`, 409 `conflict` or `languages_required`, 410 `gone`, 500 `internal`. Never HTML.

| Method & path | Privilege | Body | Response |
|---|---|---|---|
| `GET /memories/{id}/export?format=felix\|tmx` | tm_read | – | attachment · 409 `languages_required` (TMX without language codes) |
| `GET /export/all.zip` | site_admin | – | attachment, ZIP of Felix XML files |

An unknown path under `/api/v1/` returns 404 `not_found` (JSON), which is what the export rows return until step 08 adds them. **Import-failed mode** (C8): while the store is unavailable because a legacy import failed, every `/api/v1/` path except `GET /info` returns 500 `internal` with the message `Memory Serves could not import Memory Serves 2.x data. See the server log.` Route the new endpoints through 07's common entry point so this applies to them too.

**C6 (excerpt).** The C6 list of required exchange names is the minimum. Steps may add exchanges (08 adds `export-unknown-format` and `export-tmx-languages-required`), and re-pinning in felix-cat picks them up. Exchange files are `fixtures/contract/<NN>-<name>.json`: `{"name": str, "request": {"method", "path", "headers": {}, "body": object|null}, "response": {"status": int, "body": object|null}}`.

**C2 (consumed).** `memoryserves.store.Store`:
- `list_memories() -> list[Memory]`, `get_memory(id) -> Memory | None`, `memory_size(id) -> int`
- `list_records(memory_id, offset: int, limit: int) -> list[Record]` (ordered by id)
- `get_setting(key, default=None)`
- Exceptions `NotFound` and `KeyConflict`.

`memoryserves.model` (times are timezone-aware UTC `datetime` or `None`):
- `Memory(id, name, memtype: Literal["m","g"], creator, created_on, client, source_language, target_language, notes, modified_by, modified_on)`
- `Record(id, memory_id, source, trans, context, created_by, modified_by, date_created, last_modified, reliability: int, validated: bool, ref_count: int)`

**C4 (consumed).** `memoryserves.auth`: `role_for(user)`, `has_priv(role, priv, privileges)`, errors `Unauthenticated` and `Forbidden(priv)`. The privileges come from the setting `privileges`.

**C1 (consumed).** The package is `memoryserves` under `src/`. Tests in `tests/` use the `store` fixture (added by 03) and the `app_client` fixture (added by 05) from `tests/conftest.py`; `app_client` has a `.login(username, password)` helper. CLI entry point: `memoryserves.cli.main(argv: list[str] | None = None) -> int` with subcommands `serve`, `import-legacy`, `reset-admin`, `export`. Tests call `main([...])` directly. 05 creates it with `serve` and `reset-admin`, 06 adds `import-legacy`, and 08 adds `export`. The original sources are under `legacy/MemoryServes/` and `legacy/memoryservesexporter/` (read-only; step 09 deletes the folder).

**C9 (consumed).** `memoryserves-cli.exe` has the subcommands `serve`, `import-legacy`, `reset-admin` and `export`. **This step implements `export`.**

## Dependencies and prerequisites

- **05 (done before this step):** the web UI's memories/glossaries pages, view page and `download_tmx.html` template are ported. Mako autoescape and CSRF are in place, and `cli.py` exists with `serve`/`reset-admin`.
- **07 (done before this step):** `api_v1.py` provides routing, the JSON error helper, Bearer-token auth and privilege checks per C5, the 410 handler, and the contract-fixture replay test over `fixtures/contract/`.
- This step **adds** the two export endpoints to `api_v1.py`, using 07's existing error and auth helpers.
- **Environment:** Python 3.12 is installed (the step 01 prerequisite), with the `requirements-dev.txt` packages. Felix 3.x installed locally is optional (see Verification).
- No blockers.

## Scope and implementation guidance

**New module `src/memoryserves/export.py`** (proposed path per C1):

- `felix_xml(store, memory_id) -> tuple[bytes, str]` returns the file bytes and file name.
  - Port 2.x `create_download_file` and `search.make_xml_filename`, and match their output byte for byte where practical: the `<memory>`/`<glossary>` root, the head node and the record elements. `legacy/memoryservesexporter/exportdata.py` (`make_head_data`, `create_record_xml`, `date2str`, `bool2str`) shows the same format and is a useful cross-check.
  - Escape XML properly. Record text that contains Felix markup must round-trip exactly as 2.x wrote it.
  - Stream records with `list_records` in pages, not one huge query.
- `tmx(store, memory_id, src_code=None, trans_code=None) -> tuple[bytes, str]` uses the ported `tmx/writer.py` and the ported `language.get_codes`.
  - Raises `LanguagesRequired` when the codes can't be resolved and none are passed in.
- `all_zip(store) -> bytes`: one Felix XML file per memory and glossary, with the names de-duplicated (append ` (<id>)` on a clash). Use `zipfile` with `ZIP_DEFLATED`.

**API.** Add `GET /memories/{id}/export?format=felix|tmx` and `GET /export/all.zip` to `api_v1.py` exactly as in C5. Responses carry `Content-Disposition: attachment; filename*=UTF-8''<percent-encoded name>` and a correct `Content-Type`: `application/xml` for Felix XML and TMX, `application/zip` for the ZIP.

| Case | Response |
|---|---|
| Missing or invalid `format` | 400 `bad_request` |
| Unknown memory | 404 `not_found` |
| TMX without resolvable language codes | 409 `languages_required` (the API can't prompt) |

**Web UI.**
- Repoint the existing download links (memories/glossaries index and view pages) and the `download_tmx.html` language-picker flow at `export.py`.
- Add an admin-only "Download everything (ZIP)" link on the memories page, checked with `site_admin`.
- Downloads are GETs, so CSRF doesn't apply.

**CLI.** `memoryserves-cli export <memory_id|all> --format felix|tmx --out <path> [--db <path>]` reads the store directly. TMX accepts `--source-lang`/`--target-lang` codes.

**Retire the Exporter.**
- Don't port `legacy/memoryservesexporter/`.
- Add a short "Exporting memories" page to `docs/manual/` (the Sphinx source). It covers the web download, the API endpoint, the ZIP, and the CLI, and says the separate Memory Serves Exporter tool is no longer needed.
- Leave deleting `legacy/` to step 09.

**Exclusions.**
- No import or upload changes.
- No new formats (no XLIFF or CSV).
- No client-side exporter.
- Don't change C5 beyond adding these two endpoints. If you think the contract needs a change, record it as a deviation and stop.

## Verification

Run `python -m pytest` and `ruff check` from the server repo root. Tests are hermetic: `tmp_path` stores and ephemeral ports, with no network beyond loopback.

**`tests/test_export.py`** (new):
- **Felix XML round trip.** Seed a memory with Japanese text, Felix markup (`<b>`), XML special characters (`&`, `<`, `"`), a context, `validated=True` and a non-zero reliability. `felix_xml` output parses with `xml.etree`, has the same record count, and has field values equal to the store's.
- **2.x parity.** Generate Felix XML for the same seed data with the 2.x formatting logic. A test helper can import the pure functions from `legacy/memoryservesexporter/exportdata.py` if they still import under Python 3; otherwise, compare against a committed expected file `fixtures/export/expected-memory.xml`. Assert that root, head and record element names and attributes match.
- **Glossary.** A `memtype="g"` memory produces the glossary root and file name.
- **TMX.** Output validates with the ported `tmx/validator.py`, has one `<tu>` per record, and has the expected `xml:lang`. Unknown languages without codes raise `LanguagesRequired`; with codes passed, the export succeeds.
- **ZIP.** It contains one entry per memory and glossary. Duplicate names are de-duplicated. Each entry parses.

**`tests/test_api_export.py`** (new, with `app_client`):
- 200 for anon with the default privileges (C4: anon has `tm_read`), with the right `Content-Type` and `Content-Disposition`.
- 403 `forbidden` for `all.zip` as anon or as `user`; 200 as admin.
- 404 for an unknown id; 400 for `format=xls`; 409 `languages_required` for TMX without languages.
- All error bodies are JSON per C5.

**Contract fixtures.** Add exchanges for the error cases only: `export-unknown-format` (400) and `export-tmx-languages-required` (409). Binary success bodies don't fit the JSON fixture format, so they're covered by the tests above. Put them in `fixtures/contract/` with the next free `NN-` numbers, and confirm the replay test still passes. Per C6 these are additions to the required minimum.

**Web UI.** An `app_client` test GETs the memory view page's download link and the admin ZIP link, and checks the status and headers. A non-admin's memories page has no ZIP link.

**CLI.** A test runs `cli.main(["export", "all", "--format", "felix", "--out", str(tmp_path / "all.zip"), "--db", ...])` and checks the ZIP.

**Optional manual check** (record it if done; A9 proper is in step 13): open an exported Felix XML file in a local Felix 3.x and compare the record count.

## Completion criteria

- [ ] `export.py`, the two API endpoints, the web links and `memoryserves-cli export` are implemented as above.
- [ ] The new tests and contract exchanges pass. The full `python -m pytest` and `ruff check` are green.
- [ ] The manual's "Exporting memories" page is written, and the Exporter isn't ported.
- [ ] Committed in the server repo with a message starting `[MS-08]` and no AI attribution lines. Not pushed or tagged unless the brief says so.
- [ ] Index status for 08 is updated, with commits. Evidence (test counts, any parity differences from 2.x output and why) is in the execution record. Any deviation from C5/C6 is noted for step 10, which vendors the fixtures.

## Execution record
