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

Server branch `ms-08-export` (worktree `memory-serves-08`), from main `5ab9607`; not pushed or tagged. Engineer: Sonnet.

**Commits** (server repo, all `[MS-08]`): `97f76e4` export.py, TMX writer/validator, surrogate policy · `b331d5c` API endpoints · `a737f2f` contract exchanges · `2f3fdb5` web UI · `7e11121` CLI · `2c1590f` manual page and `docs/api/v1.md` · `a7f4333` file-time tests · `61d89b1` ported 2.x TMX tests.

**What was built.**

- `memoryserves.export`: `felix_xml(store, id) -> (bytes, name)`, `tmx(store, id, src_code=None, trans_code=None)`, `all_zip(store)`, `LanguagesRequired`, `clean`, `iter_records` (pages of `PAGE_SIZE` = 1000 through `list_records`), plus `felix_xml_bytes(records, ...)` and `tmx_bytes` for the search-result downloads, `download_headers`, `to_date`. A missing memory raises `store.NotFound`. `web/downloads.py` is deleted; the web pages use `export`.
- `memoryserves.tmx.writer` (`create_tmx`, moved from `web/downloads`) and `memoryserves.tmx.validator` (new: the three rules 2.x's validator implemented, on ElementTree; the 2.x module was Python 2 and lxml, and had not been ported).
- API v1: `GET /memories/{id}/export?format=felix|tmx` (`tm_read`) and `GET /export/all.zip` (`site_admin`) in `ROUTES`, so they go through `dispatch` (auth, import-failed 500, JSON errors). Handlers return a `Download`; `dispatch` sends it as an attachment (`Cache-Control: no-store`; `Content-Type: application/xml; charset=utf-8` or `application/zip`; `Content-Disposition: attachment; filename="<ascii>"; filename*=UTF-8''<percent-encoded>`). `format` is checked before the memory lookup (400 before 404), after the privilege.
- Web: download links already pointed at the right URLs (step 05); they now call `export`. New `GET /memories/downloadall` and `/glossaries/downloadall` (`site_admin`, else the usual redirect to login), linked as "Download everything (ZIP)" in "Other Actions" on both index pages for admins only.
- CLI: `memoryserves-cli export <id|all> --format felix|tmx --out <path> [--db <path>] [--source-lang C] [--target-lang C]`. `--out` may be a folder. Exit 1 (nothing written, no store created) for a missing store or memory, TMX languages, or `all` with `tmx`; exit 2 for bad arguments. `--db` defaults to `memoryserves.db` in the default data folder.
- Docs: `docs/manual/source/exporting.rst` (in the toctree) says the Exporter is retired; `docs/api/v1.md` export rows and section are no longer "added in step 08".
- The Exporter (`legacy/memoryservesexporter/`, `tests/legacy/exporter/`) is not ported; its tests stay skipped for step 09 to delete with `legacy/`.

**Carried items.**

1. *Lone surrogates (policy, no design guidance; chosen, not escalated).* The design and step 03's record only say the store keeps them and 08 needs a policy. `export.clean`: a high+low pair held as two code points is joined into the character (this is what 2.x's narrow-build UTF-8 encoder produced); a lone surrogate becomes U+FFFD. Applied to record text, creator and file names, in Felix XML, TMX and the ZIP; 2.x wrote invalid UTF-8 for a lone one, which no XML parser (Felix included, presumably) accepts. Tests: `test_clean_joins_surrogate_pairs_and_replaces_lone_surrogates_with_fffd`, `test_exports_hold_no_lone_surrogates_and_still_parse`. Documented in `export.py`, the manual and `docs/api/v1.md`. Alternatives (drop them, or refuse the export) lose data silently or block a whole backup; the maintainer can change `clean` in one place.
2. *`_enc`.* Export runs no SQL filter on `source`/`trans`; it reads whole memories through `list_records` and `list_memories`, so `_enc` isn't needed. The ordering of `list_records` is by id.
3. *Dispatch and fixtures.* Both endpoints are in `ROUTES`; import-failed mode, auth and JSON errors come from `dispatch` (tests: 403/401/400/404/409/405, both paths in import-failed mode). Fixtures at `v3.0.0-api.1` are unchanged: `git diff v3.0.0-api.1 HEAD -- fixtures/contract` shows three added files and nothing else. **New contract exchanges, for step 10** (new files only): `25-memory-create.json` (POST /memories as `translator`, 201, memory 3 with no languages; it exists only to make the memory `27` needs, because the seed's memories both have Japanese/English), `26-export-unknown-format.json` (400), `27-export-tmx-languages-required.json` (409, message "The memory has no source and target language codes for TMX. Set its languages, or download the TMX from the web interface."). Step 10 must vendor all three; 27 must come after 25. `test_step_08_added_its_error_exchanges` pins this. `memory-create` is a third exchange beyond the two the brief named.
4. *Pre-1970 times.* `export.to_date` writes Felix file times in local time; where the platform can't convert (Windows, before 1970; years near 1 and 9999) it writes the UTC wall time, as step 07's web helper does. `web.mem_parser.parse_felix_time` falls back to UTC in the same cases, so a time round-trips exactly through export then import on one machine (test `test_file_times_round_trip_through_the_felix_reader_in_the_same_zone`, 1969/1970/2026). Across machines in different zones local times shift by the zone difference, as for any Felix file. Policy unchanged.
5. LF endings kept (`.gitattributes`).

**Deviations and parity with 2.x.**

- *Glossary root.* The task says "`<memory>`/`<glossary>` root". 2.x's `memory.xml` has `<memory>` for both, with `<is_memory>false</is_memory>` and the `.fgloss` extension for glossaries. Kept (what Felix reads); the test asserts that.
- *Parity file.* `fixtures/export/expected-memory.xml` is 2.1.3's `legacy/MemoryServes/templates/memory.xml` rendered with Mako 1.3.12 on the test's two records (the exporter's `exportdata.py` is Python 2 and can't be imported). The test compares bytes after substituting the version and with local-time conversion pinned to UTC (`export._to_local`). Differences from 2.x, all deliberate: (a) creator and head text are XML-escaped (2.x wrote them raw, so a `&` in a creator gave a broken file; the generator escaped the creator the same way); (b) `]]>` inside a field is split across CDATA sections (2.x wrote a malformed file; the sample for byte parity has none, and `test_felix_xml_round_trips_through_the_felix_reader` covers it); (c) lone surrogates as above.
- *Validator.* "Validates with the ported `tmx/validator.py`": there was none, so it was ported (three rules; bytes in, not a file object). 2.x tests `tests/legacy/tmx/test_writer.py` and `test_validator.py` are ported and un-skipped (23 tests); `test_reader.py` and `test_tmx.py` (import side) stay skipped.
- *ZIP name* `memory-serves-export.zip` is my choice (C5 doesn't name it).
- API 409 message differs from the CLI/web wording by necessity; the web page still lets the user choose languages (2.x behavior, unchanged).
- C5 is not changed beyond adding the two rows.

**Assumptions.**

- Web ZIP URL is `/memories/downloadall` (also under `/glossaries/`), in the existing `Repository` controller, instead of a new top-level mount.
- API TMX uses the memory's own `source_language`/`target_language` through `language.get_code` (name or code in the list); a code outside the 2.x language list is "not resolvable", as in 2.x.
- `ZIP` name clash is case-insensitive (Windows extraction), and names are made safe (`\ / : * ? " < > |`, control characters, leading dots become `_`), so a memory named `..\x` can't escape the archive. The same safe name is used for the single-file `Content-Disposition`.
- Records are read page by page by `OFFSET`; a record added or deleted during a very large export can shift a page. `num_records` counts what was written.

**Not done / limits.** The optional manual check (open an exported file in Felix 3.x) was not run: A9 proper is step 13. Control characters 0x0B, 0x0C, 0x0E-0x1F and U+FFFE/U+FFFF inside record text are still written raw as in 2.x and make strict XML parsers refuse the Felix file or TMX (1-9 are `&#N;` text in Felix XML, 1-8 and 10-31 in TMX, as 2.x); noted, not changed. `ruff format` untouched (CI runs `ruff check`).

**Red / green** (runlog run IDs, `MS-08 engineer …`).

| Behavior | Red | Green |
|---|---|---|
| export.py | #237: collection `ImportError: cannot import name 'validator' from 'memoryserves.tmx'` (module absent) | #239: 18 passed (22 after the file-time tests, #248) |
| API endpoints | #240: 17 failed, 3 passed (404 for every export path) | #241: 200 passed (`test_api_export`, `test_api_v1`, `test_contract_replay`) |
| contract exchanges | #242: 1 failed (`test_step_08_added_its_error_exchanges`) | #243: 33 passed |
| web ZIP link and download | #244: 2 failed, 6 passed (no link; 404 on `/memories/downloadall`); the other web tests passed already because step 05 had the download links | #245: 86 passed (`test_web_pages`, `test_model`, `test_api_export`) |
| CLI | #246: 5 failed, 1 passed (no `export` subcommand) | #247: 34 passed |
| ported 2.x TMX tests | #250-#253 were my own typos in the ported test files; no product red | #254: 23 passed |

**Final runs at HEAD `61d89b1`, clean tree:** pytest #255 **1625 passed, 93 skipped**; `ruff check` #256 clean. (Step 07's final was 1382 passed, 156 skipped; the rest of the difference is step 06's tests.)

**Hand-off.**

- Step 10: vendor `25-memory-create.json`, `26-export-unknown-format.json`, `27-export-tmx-languages-required.json` in addition to the 24 at the tag (pin to a new server tag once the orchestrator makes one); binary success bodies have no fixture.
- Step 09: delete `tests/legacy/exporter/` with `legacy/`; installers/docs should not mention the Exporter.
- Step 11/12: `409 languages_required` and `400 bad_request` on export are JSON; the success body is a file, not JSON (the client doesn't use it in 3.1 unless a later step wants a "download from server" feature).
- Step 13 (A9): download Felix XML and TMX from the web UI and open them in Felix; compare record counts.

### Review round 1 (2026-12-05)

Reviewer (sonnet) at `61d89b1`: clean (#257 pytest 1625 passed, #258 ruff). It read Felix's readers: Felix text-scans files, so the `<memory>` root for glossaries is right. The maintainer then decided five changes, done test-first in server commit `52d32db`.

1. **Lone surrogates.** Joining pairs and U+FFFD for lone ones stay. New: `export.clean` also maps U+FFFE and U+FFFF to U+FFFD, and every replacement logs one WARNING on `memoryserves.export` naming the memory and record (and the fields), or the memory's creator or file name. A joined pair loses nothing and logs nothing. Tests: `test_clean_replaces_the_two_non_characters`, `test_replacing_characters_logs_a_warning_naming_the_memory_and_record`, `test_nothing_is_logged_when_nothing_is_replaced`.
2. **Control characters, as Felix writes them.** Felix's `init_char_conversion` (data_converter.cpp 750-760) writes 1-31 and 127 as literal `&#N;` text inside CDATA and doesn't decode them on load. `_CONTROL_CHARS` is now 1-9, 11, 12, 14-31 and 127. LF and CR stay real (see decision below). The same applies to the new plain-text elements (head creator, per-record creator and modified_by: `&#N;` text, then XML-escaped, so it is well-formed) and to TMX segments and the TMX `creationid` and `changeid` attributes. `test_every_export_is_well_formed_whatever_characters_the_data_holds` puts 1-31, 127, U+FFFE/FFFF and lone and paired surrogates in the data (memory name and creator, record text, context and creators) and parses the Felix XML, the TMX (also with the validator) and every ZIP entry with ElementTree. `test_felix_xml_writes_control_characters_as_felix_does` checks the text form.
3. **Per-record `<creator>` and `<modified_by>`.** Felix's writer (data_converter.cpp 533-544, `load_extra` reads them) writes them as plain text nodes after `<ref_count>`, only when non-empty. Now written the same way (escaped for XML, which Felix's writer doesn't do, and which Felix's text-scanning reader won't undo: a `&` in a creator shows as `&amp;` in Felix. Felix 3 itself writes the raw `&`, which breaks strict parsers; the maintainer asked for well-formed files). The record's other elements keep 2.x's order (dates before reliability), so only the two new lines differ. `fixtures/export/expected-memory.xml` has them added by hand (so the parity file now differs from 2.x's template render by: the escaped head creator, and these two elements per record). Test: `test_felix_xml_has_creator_and_modified_by_after_ref_count`, plus the parity tests on the updated file.
4. **TMX line breaks.** `tmx_text` keeps TAB, LF and CR real; other control characters follow decision 2. A parser reads CR LF as LF (ElementTree doesn't write CR as `&#13;`). The ported 2.x `test_entities_doc` now asserts the real TAB and LF (2.x wrote `&#10;`).
5. **Reserved Windows names.** A file-name stem (before the first dot) of CON, PRN, AUX, NUL, COM1-9 or LPT1-9, in any case, gets a leading `_`, in ZIP entries and the single-file name (so in `Content-Disposition` too): `test_reserved_windows_names_get_a_prefix` (13 cases: `con`, `Aux`, `COM9`, `con.txt`, and `COM10`, `lpt0`, `console` unchanged).

Left as it is, as asked: F5 (file-name length cap) and the in-memory ZIP.

**Decisions I took where the instructions differed.** (a) The instruction lists 1-9, 11, 12, 14-31 (no LF/CR) but also says to match Felix exactly; Felix converts 9, 10 and 13 as well. I followed the list, with TAB converted in Felix XML (2.x did too) and LF and CR kept real, because a real LF in CDATA is legal and what 2.x wrote, and `&#10;` text would show up literally in Felix. If you want Felix's exact set (LF and CR as `&#10;`/`&#13;` text too), change `_CONTROL_CHARS` and `control_text`. (b) A mid-edit mistake I fixed: my own test file had joined two surrogate-pair literals into one character, so the pair-joining test and the paired context case in the surrogate test weren't testing a pair until now (both use `\ud83d\ude00` escapes now). The earlier `test_clean_joins_...` passed on the old code only for the lone cases.

**Red/green.** Red #259 (17 failed, 25 passed: parity, control characters, creators, reserved names, FFFE, log). Green #268 (133 passed, 22 skipped: export, API, CLI, web, TMX tests). Intermediate reds #260-#267 were my patch-script mistakes.

**Final runs at HEAD `52d32db`, clean tree:** pytest #269 **1645 passed, 93 skipped**; `ruff check` #270 clean.

### Review round 2 (2026-12-05)

Reviewer at `52d32db`: clean (#271 pytest 1645 passed, #272 ruff). Felix's `load_extra` accepts the per-record creator/modified_by there; a real LF in CDATA and TMX passes through. Three non-blocking follow-ups, server commit `52f6df0`:

- **F7 (warning flood).** `export._RecordCleaner` logs the first `MAX_LOGGED_RECORDS` = 20 affected records per export call (memory and record id, fields), then at the end one summary WARNING per memory ("N records of memory M (the first 20 are listed above)"). Exactly 20 affected records give no summary. Each memory in the ZIP is its own call, so it has its own cap. Tests: `test_the_first_20_affected_records_are_logged_then_one_summary`, `test_exactly_20_affected_records_need_no_summary`, `test_each_memory_in_the_zip_has_its_own_cap_and_summary` (red #274: 2 failed on the cap tests).
- **F6 (end to end).** `test_nasty_characters_export_as_parsable_files_through_the_api_and_the_web` exports the "every nasty character" data through `GET /api/v1/memories/{id}/export` (felix and tmx) and `/memories/download/{id}` and `/memories/download-tmx/{id}`, parses each body with ElementTree, and validates the TMX. It passed when written (the behavior already existed from round 1); it is a regression test, not a red-first one.
- **F8 (reserved names).** The pattern is now CON, PRN, AUX, NUL, COM0-9 and LPT0-9 (also the superscript digits U+00B9, U+00B2, U+00B3), CONIN$ and CONOUT$, case-insensitive, on the stem before the first dot. The `lpt0` case now expects `_lpt0.ftm`; new cases cover `com0`, `COM¹`, `lpt²`, `COM³`, `CONIN$`, `conout$`, and `CONIN` unchanged. Red: #274 (7 failed on names); green #276 (121 passed in the export, API, CLI and web tests).

One fix on the way: a record with only a joined surrogate pair (nothing replaced) must still be returned cleaned; `_RecordCleaner` returns the cleaned copy in that case too (caught by `test_nothing_is_logged_when_nothing_is_replaced`, #275).

**Final runs at HEAD `52f6df0`, clean tree:** pytest #277 **1656 passed, 93 skipped**; `ruff check` #278 clean.

**Landed on server main** by `git merge --ff-only ms-08-export` in `memory-serves`: main went from `5ab9607` to `52f6df0`. No tag (felix-cat stays pinned to `v3.0.0-api.1`; the Felix client doesn't use export, so steps 10-12 need no change for the three new exchanges 25-27 until they are vendored). No push; the branch and the `memory-serves-08` worktree are kept.
