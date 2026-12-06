# Step 09: Packaging and release

Index: [index.md](index.md) · Design: [../../designs/memory-serves-rescue.md](../../designs/memory-serves-rescue.md) (§5.7, §6.1, §6.2 P4) · Repo: **memory-serves** (`..\memory-serves`)

## Objective

Turn the finished server into a Windows release:

- a PyInstaller one-folder bundle with `memoryserves.exe` (windowed tray app) and `memoryserves-cli.exe` (console);
- an Inno Setup installer `MemoryServes-Setup-<version>.exe` that installs fresh and upgrades 2.1.3 in place without touching its data;
- a Sphinx manual built into the bundle;
- `release.yml`: a `v*` tag produces a draft GitHub release with the installer and `SHA256SUMS.txt`, unsigned, mirroring felix-cat's release workflow.

This step also deletes the `legacy/` folder of original 2.1.3 sources (C1), because by now everything worth keeping has been ported.

## Requirements and context

- **R11:** a Windows installer `MemoryServes-Setup-<version>.exe` installs the server. It offers start-at-login and an inbound firewall rule for the port as options, and upgrades a 2.1.3 install in place without touching its data.
- **R12:** CI on every push runs the tests (done in step 01's `ci.yml`). A version tag builds the installer and attaches it with `SHA256SUMS.txt` to a draft GitHub release, unsigned, following felix-cat's [unsigned-releases design](../../designs/unsigned-releases.md).
- **Acceptance:**
  - **A12:** pushing tag `v3.0.0` produces a draft release with the installer and `SHA256SUMS.txt`. Only a maintainer pushes tags. This step proves the workflow with a `workflow_dispatch` dry run, and only if the repo is on GitHub (see Blockers).
  - **A1/A2 install parts:** clean install and 2.1.3 upgrade on the test VM are run in step 13. This step makes them possible and does a local smoke install.
- **Design §5.7 decisions:**
  - **PyInstaller.** One-folder bundle: it starts faster and gets fewer antivirus false positives than one-file.
  - **Inno Setup:**
    - `AppId=Memory Serves`. That's 2.1.3's implicit AppId (2.1.3's `MemoryServes.iss` sets no `AppId`, so Inno used `AppName`), and it makes the 3.0 installer upgrade the old install and replace its uninstall entry.
    - `DefaultDirName={autopf}\MemoryServes`, `PrivilegesRequired=admin`.
    - `[InstallDelete]` removes 2.1.3's py2exe files from `{app}`: `library.zip`, `*.pyd`, `python27.dll`, `w9xpopen.exe`.
    - Tasks:
      - `startup`: a Startup-folder shortcut to `memoryserves.exe`. Checked by default.
      - `firewall`: `netsh advfirewall firewall add rule name="Memory Serves" dir=in action=allow protocol=TCP localport=<port> profile=private`. Checked by default. Removed on uninstall with `netsh advfirewall firewall delete rule name="Memory Serves"`.
    - The uninstaller **never** deletes `{commonappdata}\MemoryServes` (data and logs).
  - **CI:** `release.yml` runs on `v*` tags. It runs pytest, PyInstaller, Inno Setup and `SHA256SUMS.txt`, attests build provenance (tag pushes only) and creates a draft release. Signing placeholders mirror felix-cat's and are disabled.
  - **Compatibility (§6.1):** rollback is uninstall 3.0, reinstall 2.1.3. That only works if the upgrade leaves `data.pk`/`data.db` and the data folder untouched, so the installer must not touch them.
- **Contract C9** (copied from index):
  - Data folder: `%ProgramData%\MemoryServes\data` (2.x's default); the store is `memoryserves.db` there.
  - Logs: `%ProgramData%\MemoryServes\logs\memoryserves.log`.
  - Executables: `memoryserves.exe` (windowed tray app) and `memoryserves-cli.exe` (console: `serve`, `import-legacy`, `reset-admin`, `export`).
  - Installer: `packaging\Output\MemoryServes-Setup-<version>.exe` plus `SHA256SUMS.txt` (`<lowercase sha256><two spaces><name>`, LF line endings).
- **Contract C1** (relevant parts, copied from index):
  - Package `memoryserves` under `src/`, Python ≥ 3.12, `pyproject.toml` (setuptools).
  - `requirements.txt`: runtime, hash-pinned (`CherryPy`, `Mako`, `rapidfuzz`, `nh3`, `pywin32`).
  - `requirements-dev.txt`: `pytest`, `hypothesis`, `ruff`, `pyinstaller`.
  - Paths include `docs/manual/`, `packaging/`, `.github/workflows/ci.yml` (01) and `.github/workflows/release.yml` (09, this step).
  - CLI entry point: `memoryserves.cli.main(argv: list[str] | None = None) -> int` with subcommands `serve`, `import-legacy`, `reset-admin`, `export`. Tests call `main([...])` directly. 05 creates it with `serve` and `reset-admin`, 06 adds `import-legacy`, and 08 adds `export`.
  - `src/memoryserves/__init__.py` holds `__version__ = "3.0.0"`.
  - The original 2.1.3 sources are kept, untouched, under `legacy/MemoryServes/` and `legacy/memoryservesexporter/` until step 09 deletes the folder.

## Dependencies and prerequisites

- **06 (legacy import, C8):**
  - `memoryserves.legacy_import.run(data_folder: Path, store_path: Path) -> ImportReport | None`, called on first start (`store_path` absent).
  - CLI `memoryserves-cli import-legacy <data_folder> [--db <path>]`.
  - The installer depends on first-start import working from the installed bundle: the restricted unpickler must work frozen.
- **07 (API v1, C5):** the bundle must serve `/api/v1/` and the 410 paths. Nothing new is needed here beyond including the package.
- **08 (export):** `memoryserves-cli export` exists. The bundle must include whatever export needs (TMX writer, templates).
- **05 (app, C9):**
  - `app.py`, `tray.py` and `cli.py` exist with the `serve` and `reset-admin` commands.
  - Templates live in `src/memoryserves/templates/` and static files in `src/memoryserves/static/`.
  - The data folder and log paths follow C9.
  - Check how `app.py` locates templates and static files when frozen (`sys._MEIPASS` / `sys.frozen`) and fix it here if 05 didn't handle it. That's a packaging defect: test first (see Verification).
- **01:** `ci.yml` exists and runs `ruff check` and `python -m pytest` on `windows-latest` with Python 3.12 and 3.13.
- **Environment:**
  - Python 3.12 must be installed locally (step 01 asked the maintainer). Inno Setup is **not** installed on this machine. Installing it (`choco install innosetup` or the jrsoftware.org installer) is a download that needs the maintainer's OK. Ask, and don't work around it.
  - Without it, build the installer only in CI, or skip the local ISCC run and record that in the execution record.
  - `windows-latest` may not include Inno Setup either. Install it the same way felix-cat's `release.yml` does (`choco install innosetup -y --no-progress`).
- **Blockers:**
  - The GitHub repo `ginstrom/memory-serves` (Q1) must exist and be pushed by the maintainer before any workflow can run on GitHub.
  - Until then, validate the workflow by review only, and do the local build steps by hand.

## Scope and implementation guidance

**Proposed paths** (server repo; none exist yet):

- `packaging/memoryserves.spec`: one PyInstaller spec with two `EXE`s sharing one `COLLECT` (one folder, `dist/MemoryServes/`):
  - `memoryserves.exe`, `console=False`, entry: the `memoryserves` gui-script that `pyproject.toml` declares (`memoryserves.app:main`, the tray app from 05);
  - `memoryserves-cli.exe`, `console=True`, entry `memoryserves.cli:main`.
  - Include as data: `templates/`, `static/`, the built manual (`docs/manual/_build/html` → `manual/` in the bundle, if 05's help link expects another path, match 05), `LICENSE`.
  - Hidden imports as CherryPy, Mako and pywin32 need (`win32timezone` is a common pywin32 one).
  - Set the version resource from `memoryserves.__version__`. A small `packaging/version_info.py` generator, or PyInstaller's `--version-file` format, is fine.
- `packaging/MemoryServes.iss`: Inno Setup 6 script per the §5.7 decisions above.
  - `#define AppVersion` is passed in with `/DAppVersion=<x.y.z>`; fail if it's missing.
  - `OutputDir=Output`, `OutputBaseFilename=MemoryServes-Setup-{#AppVersion}`.
  - `[Files]` takes everything from `..\dist\MemoryServes\*` (recursesubdirs).
  - `[Dirs]` creates `{commonappdata}\MemoryServes\data` and `{commonappdata}\MemoryServes\logs` with `uninsneveruninstall` and users-modify permissions. The server runs as the signed-in user, who must be able to write there. 2.1.3's script also used `{commonappdata}`; read `legacy/MemoryServes/MemoryServes.iss` before deleting `legacy/` and keep whatever permission setup it used.
  - `[Icons]` creates a Start-menu shortcut. The `startup` task adds a `{userstartup}` shortcut (or `{commonstartup}`; pick one and say why in the execution record).
  - `[Run]`:
    - the firewall `netsh` command, with task `firewall`, `runhidden`;
    - an optional "Launch Memory Serves" postinstall entry.
  - `[UninstallRun]` deletes the firewall rule, with `RunOnceId`.
  - Port: use 8765 (C5's default). If the user changed the port in 2.x, the rule won't match it. Note that in the admin docs rather than parsing 2.x prefs in Pascal script.
  - English is enough. Japanese installer messages are optional.
- `tools/make-release-files.ps1` (server repo): mirror felix-cat's script, minus release notes unless they're wanted.
  - Input: `packaging\Output\MemoryServes-Setup-<Version>.exe`. Throw if it's missing, and validate `^\d+\.\d+\.\d+$`.
  - Output: `packaging\Output\SHA256SUMS.txt` in exactly the C9 format: lowercase SHA-256, two spaces, file name, LF line endings, UTF-8 without BOM, trailing LF.
  - It must run under Windows PowerShell 5.1 and `pwsh`.
- `.github/workflows/release.yml`: model it on felix-cat's `.github/workflows/release.yml`:
  - `on: push: tags: ['v*']` and `workflow_dispatch` (dry run: no attestation, no release).
  - Top-level `permissions: contents: read`. The job gets `contents: write`, `id-token: write`, `attestations: write`.
  - `concurrency` per ref. `env` defines `SIGNING_ENABLED: ${{ vars.SIGNING_ENABLED == 'true' }}` and `PUBLISH` (tag pushes only).
  - Steps:
    1. `actions/checkout@v7`; `actions/setup-python` with 3.12.
    2. A **Version** step: read `__version__` from `src/memoryserves/__init__.py`. On a tag, require the tag to equal `v<__version__>` and fail with a "bump the version first" message otherwise. On dispatch, use `__version__`.
    3. `pip install -r requirements.txt -r requirements-dev.txt --require-hashes` (or whatever install command step 01's `ci.yml` uses), then `pip install -e .`.
    4. `ruff check`, then `python -m pytest`.
    5. Build the Sphinx manual (add `sphinx` to `requirements-dev.txt` if 05 didn't).
    6. `pyinstaller packaging/memoryserves.spec --noconfirm`.
    7. Smoke test: `dist\MemoryServes\memoryserves-cli.exe --version`, which prints `3.0.0` (add `--version` to `cli.py` if it's missing, with a test).
    8. **Sign program files (SIGNING PLACEHOLDER)**: `if: env.SIGNING_ENABLED == 'true'`, throws. The comment lists `memoryserves.exe` and `memoryserves-cli.exe` as the only files to sign. Python DLLs and third-party `.pyd` files aren't signed with our certificate.
    9. `choco install innosetup -y --no-progress`; `iscc /DAppVersion=$version packaging\MemoryServes.iss`.
    10. **Sign installer (SIGNING PLACEHOLDER)**: gated the same way, throws.
    11. Release files (`tools\make-release-files.ps1 -Version ...`).
    12. `actions/attest@v4` (PUBLISH only) on the installer.
    13. `actions/upload-artifact@v7`, artifact name `memory-serves-<version>-release`, containing the installer and `SHA256SUMS.txt`, with `if-no-files-found: error`.
    14. **Create draft release** (PUBLISH only): `gh release create $TAG <installer> packaging\Output\SHA256SUMS.txt --draft --verify-tag --title "Memory Serves <version> (unsigned)"` with short notes, and check `$LASTEXITCODE`.
  - The header comment explains the unsigned flow and the dry run, as felix-cat's does.
- **Delete `legacy/`** after checking that nothing in `src/`, `tests/`, `fixtures/` or `packaging/` references it (`git grep -n "legacy/"`). Don't delete `fixtures/legacy/` (step 06's committed 2.x fixtures), which is a different folder. Update `PROVENANCE.md` to say the originals were removed in this step and can be found at the source commit it already records.
- **README.md** (server repo): add an "Installing" section. It covers:
  - the download from Releases;
  - SmartScreen on an unsigned installer;
  - checking `SHA256SUMS.txt`;
  - the start-at-login and firewall options;
  - the data folder;
  - upgrading from 2.1.3, including that data is imported on first start and the originals aren't changed;
  - rollback (§6.1: uninstall 3.0, reinstall 2.1.3; edits made under 3.0 are lost unless exported).
  - Say only what this step built and verified.

**Exclusions:**

- No code signing and no certificates.
- No Windows-service mode.
- No winget/choco packaging.
- No pushing, tagging or creating releases. The maintainer does those; dispatch dry runs only after the maintainer has pushed.
- No changes to felix-cat.
- No changes to server behavior, except frozen-path fixes, with tests.

## Verification

1. **Tests and lint:** `python -m pytest` and `ruff check` are green before and after deleting `legacy/`.
2. **Frozen-path test first.** If `app.py`/`settings.py` resolve templates, static files or the manual differently when `sys.frozen` is set, add a unit test that sets `sys.frozen` and `sys._MEIPASS` (monkeypatched) to a temp folder and asserts the resolved paths. Write it before any fix, and record the failing run if there was a defect.
3. **Local bundle** (needs Python 3.12): `pyinstaller packaging/memoryserves.spec --noconfirm`.
   - `dist\MemoryServes\memoryserves-cli.exe --version` prints `3.0.0`.
   - `memoryserves-cli.exe serve` with a temporary data folder (via whatever flag or environment variable 05 provides; don't touch the real `%ProgramData%\MemoryServes`) answers `GET http://127.0.0.1:<port>/api/v1/info` with `"api_version":1`.
   - `/` serves the web UI with CSS and JS loading (no 404s in the server log).
   - Record the commands and outputs.
4. **Frozen import:** run `dist\MemoryServes\memoryserves-cli.exe import-legacy <copy of fixtures/legacy data folder> --db <tmp>\memoryserves.db`. The counts match step 06's expected report, and the fixture files are byte-identical before and after (compare SHA-256).
5. **Installer** (needs Inno Setup locally, with the maintainer's OK; otherwise only in CI): `iscc /DAppVersion=3.0.0 packaging\MemoryServes.iss` produces `packaging\Output\MemoryServes-Setup-3.0.0.exe`.
   - Don't install it on this development machine. Installs go on the test VM in step 13.
   - Do check that the script compiles without warnings about missing files.
6. **Release files:** `tools\make-release-files.ps1 -Version 3.0.0` against a real or dummy installer file writes `SHA256SUMS.txt`. Check it byte by byte: LF only, no BOM, one line, the hash equals `Get-FileHash`, and there are two spaces. Run it under both `powershell` and `pwsh` if `pwsh` exists. Missing installer → throws. Bad version → throws.
7. **Workflow review:** read `release.yml` against felix-cat's.
   - Action majors match (`checkout@v7`, `upload-artifact@v7`, `attest@v4`).
   - Signing placeholders are gated on `SIGNING_ENABLED`, and attestation and release creation are gated on `PUBLISH`.
   - The tag/version check exists.
   - If the maintainer has pushed the repo and says so, trigger `workflow_dispatch` once and record the run URL and that the artifact contains both files. Otherwise record "dry run pending: repo not on GitHub".
8. **Upgrade-safety review** (static, since the real run is step 13):
   - The `.iss` has `AppId=Memory Serves`.
   - `[InstallDelete]` touches only `{app}`.
   - No `[UninstallDelete]` targets `{commonappdata}`.
   - The data and log `[Dirs]` entries carry `uninsneveruninstall`.

## Completion criteria

- [ ] `packaging/memoryserves.spec`, `packaging/MemoryServes.iss`, `tools/make-release-files.ps1` and `.github/workflows/release.yml` exist and follow C9's names and formats.
- [ ] The local bundle passes checks 3 and 4, and the frozen-path test is green.
- [ ] The installer compiles (locally or in CI), or the execution record says why it couldn't yet.
- [ ] `legacy/` is deleted, `PROVENANCE.md` and `README.md` are updated, and pytest and ruff are green.
- [ ] One commit (or a few) in the server repo, with messages starting `[MS-09]` and no AI attribution lines. Not pushed.
- [ ] The index row for 09 has its status and commits. Anything step 13 needs (installer path, known gaps such as a pending dry run) is noted in the execution record and in [log.md](log.md).

## Execution record

Engineer: Sonnet, 2026-12-05. Worktree `memory-serves-09`, branch `ms-09-packaging` cut from main `52f6df0`. **Not merged, not pushed, not tagged.** Baseline before changes: `pytest -q` 1656 passed, 93 skipped (#279 at `52f6df0`).

**Commits** (memory-serves, branch `ms-09-packaging`, all `[MS-09]`, no AI attribution):

| Commit | What |
|---|---|
| `a3a49a0` | Mako compiled modules go to `%LOCALAPPDATA%\MemoryServes\templates-<version>` (in memory if unset), never the shared temp folder |
| `3e606b6`, `2e50f5a` | Copy button: `static/copytext.js` with an `execCommand` fallback; Node test run from pytest (`2e50f5a` is a ruff fix to the runner) |
| `d8894a4` | `tests/test_packaging.py`: builds a wheel, checks every template and static file is in it |
| `1e1031a` | CLI: unencodable characters print as escapes (bug found in the frozen exe, below) |
| `16a4110` | Sphinx pinned in `requirements-dev` with hashes; `docs/manual/_build/` ignored |
| `23d44b8` | `packaging/memoryserves.spec`, `version_info.py`, `gui_entry.py`, `cli_entry.py` |
| `86688e2` | `packaging/MemoryServes.iss` and `tests/test_installer_script.py` (static upgrade-safety checks) |
| `ed61b5c` | `tools/make-release-files.ps1` and tests |
| `952e5fe` | `.github/workflows/release.yml` and text checks |
| `ce0b92b` | `legacy/` and `tests/legacy/exporter/` deleted; `PROVENANCE.md`, `fixtures/legacy` notes updated |
| `bbe94bd` | Manual (new "Installing and Upgrading" page, Memory Importer page retired, version from the package) and README "Installing" / "Building a release" |

**Final at clean HEAD `bbe94bd`** (runlog state `bbe94bde3a85`, no `+`): `pytest -q` **1717 passed, 37 skipped** (#284); `ruff check` clean (#285). Skips fell from 93 to 37 because the 56 Exporter tests went with `legacy/`; the remaining 37 are the ported 2.x tests still marked `legacy_port` plus step 06/07 skips (unchanged, not examined here). Build runs at the same state: PyInstaller #282 (exit 0), ISCC #283 (exit 0, no warnings: `runlog show 283 --grep warn` finds none).

**Verification checks (task file numbering)**

1. Tests and lint green before (1656 passed) and after (1717 passed) deleting `legacy/`; nothing in `src/`, `tests/`, `fixtures/`, `packaging/` read `legacy/` at run time (`git grep` found only comments, `fixtures/legacy/make_data_db.py`, which now takes the source folder as an argument, and README/docstring text).
2. **Frozen-path test: not needed, no defect.** `app.py`, `web/__init__.py`, `presentation.py` and `cli.py` find templates and static files through `Path(__file__)`, and in a PyInstaller 6 bundle the package folder is `_internal\memoryserves\`, where the spec places `templates/` and `static/` as data. So there is no `sys.frozen` branch to test. The real bundle covers it (check 3).
3. **Local bundle** (PyInstaller 6.22.3, Python 3.12.10). The serve, crawl and import checks below ran on the first bundle (#280, built before the CLI print fix and the manual page edits); the final bundle at `bbe94bd` (#282) was rebuilt afterwards and re-checked for `--version`, the Japanese-name export and the clipboard fallback in the browser (served by it), not re-crawled page by page. `dist\MemoryServes\` is 46 MB; `memoryserves-cli.exe --version` prints `memoryserves-cli 3.0.0`. Served from the bundle with a temp data folder (`--data-folder`, `LOCALAPPDATA` pointed at a scratch folder):
   - `memoryserves-cli.exe serve --port 8791 --host 127.0.0.1 --no-browser`: `GET /api/v1/info` is 200 with `"api_version": 1`; `GET /api/mems/1/` is 410; `/`, `/help`, `/memories/`, `/glossaries/`, `/globalsearch/`, `/users/login`, `/media/style.css`, `memoryserves.js`, `copytext.js`, both jQuery files, the jQuery UI css and an icon png, `/favicon.ico` all 200; the server log had no 404s for them and no tracebacks (the only 404s were my own wrong guesses at URLs).
   - The compiled templates were written to the scratch `%LOCALAPPDATA%\MemoryServes\templates-3.0.0`, which confirms item 1 in the frozen exe.
   - The **windowed `memoryserves.exe`** (`--port 8792 --no-browser --data-folder <folder holding the fixture data.pk>`): started with the tray icon, imported the 2.x data on first start (the home page showed the banner "Imported 2 memories, 1 glossaries, 5 records and 3 users ..."), served `/api/v1/memories`, `/memories/view/1`, `/memories/browse/1`, `/memories/search/1`, replace, `/globalsearch/`, API export (felix, tmx) with 200s. A restart on that folder was not tried.
4. **Frozen import:** `memoryserves-cli.exe import-legacy <copy of fixtures/legacy/v2-pickle> --db <tmp>\pk.db` and the same for `v2-data-db`: both print "Imported 2 memories, 1 glossaries, 5 records and 3 users" (step 06's expected report), exit 0. SHA-256 of `data.pk`, `prefs.pickle` and `data.db` identical before and after (`74a96687...`, `60fb1fc3...`, `a0b0fa7e...`). So the restricted unpickler works frozen.
5. **Installer compiled** (ISCC 6.7.3, `/DAppVersion=3.0.0`, #283): `packaging\Output\MemoryServes-Setup-3.0.0.exe`, **17,049,629 bytes**, SHA-256 `671c313a763ab2bac6b1e1c2afb50e0a6721a4c688359927fdffca8b0e47ef67` (changes with every build; not a reproducible-build claim). Authenticode `NotSigned`, as designed. Without `/DAppVersion` ISCC aborts with the `#error` message. **Not installed on this machine.**
6. **Release files:** `tools\make-release-files.ps1 -Version 3.0.0` wrote `SHA256SUMS.txt` (95 bytes): `<hash>  MemoryServes-Setup-3.0.0.exe` + LF; `od -c` shows no CR and no BOM; the hash equals `Get-FileHash`. `tests/test_release_files.py` (9 tests) covers format, hash, missing installer (throws, writes nothing), five bad versions (throw), stale file replaced. Run under **Windows PowerShell 5.1 only**: `pwsh` is not installed here, so PowerShell 7 is untested (the script uses nothing 5.1 lacks, and the tests parametrise over `pwsh` when present, so CI's runner, which has it, will run them under both).
7. **Workflow review:** `release.yml` read against felix-cat's. Action majors `checkout@v7`, `setup-python@v7` (as `ci.yml`), `upload-artifact@v7`, `attest@v4`; signing placeholders gated on `SIGNING_ENABLED` and throwing; attest and release creation gated on `PUBLISH`; tag must equal `__version__`. The YAML parses (PyYAML, scratch install only), every `pwsh` block parses in PowerShell, and the Version block was run locally: tag `v3.0.0` OK, `v3.0.1` throws "Bump the version first", `vfoo` throws, a branch uses `3.0.0`. 14 text tests in `tests/test_release_workflow.py`. **Dry run pending: repo not on GitHub.**
8. **Upgrade-safety review:** `tests/test_installer_script.py` (12 tests): `AppId=Memory Serves`; `[InstallDelete]` only `{app}\...` and two start-menu shortcuts under `{group}`; no `[UninstallDelete]` section; the three `{commonappdata}` `[Dirs]` entries carry `uninsneveruninstall`; data and logs have `users-modify`; both tasks checked by default; firewall rule and its uninstall delete match the default port (`app.DEFAULT_PORT`).

**Carried items**

1. **Mako module folder.** Red: 3 of 4 new tests failed (path was `%TEMP%\MemoryServes\...`). Green: `module_directory()` returns `%LOCALAPPDATA%\MemoryServes\templates-<version>`, or None (Mako compiles in memory, nothing written) when `LOCALAPPDATA` is unset. For a service running as SYSTEM that is SYSTEM's own profile, not `C:\Windows\Temp`. Old test `test_compiled_templates_go_to_temp` replaced (deliberate behaviour change). Not covered: the folder's ACL (it inherits the profile's), and a process running as SYSTEM.
2. **Edit onto an existing key** is in the manual (`installing.rst`, "Editing a record so that it matches another"), linked from the web interface page.
3. **Wheel and bundle contain templates/static.** `tests/test_packaging.py` builds a wheel offline and checks 11 named files plus every file under `templates/` and `static/`: passed on first run, so step 05's `package-data` was right (no defect). PyInstaller bundle: both folders are in `_internal\memoryserves\` and the server served them (check 3).
4. **Manual notes** (all in `installing.rst`): reverse proxy and `/admin/importlegacy`; service account and `memoryserves-cli import-legacy <folder>`; custom `--data-folder` still imports from ProgramData/LOCALAPPDATA when it has none. **Not done:** `web/import_failed.py`'s docstring says "(see the manual)"; the manual now has it, so no edit was needed.
5. **`tests/legacy/exporter/` deleted** with `legacy/`, as the plan says the whole folder goes in this step. `tests/legacy/` otherwise stays: it holds the ported (not skipped-away) 2.x tests. `PROVENANCE.md` now says the folder was removed and where the originals are (upstream commit `b523889...` and this repo's first commit `26d16f8`).
6. **Clipboard fallback.** There was no JS test setup, so: `static/copytext.js` (`copyText(input, clipboard, doc)`, UMD-style so Node can `require` it), loaded before `memoryserves.js` in `_common.html`; `tests/js/copytext.test.js` (5 `node:test` cases: works, rejects, throws, no clipboard, fallback refused) run by `tests/test_copytext_js.py` (skipped if Node is missing). Red: module not found; green: 5 pass. On failure the button reads "Press Ctrl+C" with the text left selected. **Repeatable real-browser check, run:** open `http://127.0.0.1:<port>/memories/view/<id>` from the bundle, then in the console replace `navigator.clipboard` with an object whose `writeText` rejects and `document.execCommand` with a stub: Copy shows "Copied" and the stub is called once; with the stub returning false the button shows "Press Ctrl+C" for 1.5 s. Both held in the built-in browser pane against the frozen server. Not covered: a real browser's clipboard permission prompt.
7. **Installer over 2.1.3:** the logic is written (see decisions below) and statically tested. **Nothing was installed and 2.1.3's installer was not run.** The actual upgrade is step 13.

**Bug found and fixed on the way (test-first).** The frozen `memoryserves-cli.exe export 1 --format tmx --out <folder>` on a memory called `日本語 TM` wrote the file and then died with `UnicodeEncodeError` printing the "Wrote ..." line to a cp1252 console. Red: new test `test_a_file_name_the_console_cannot_show_does_not_fail_the_export` failed with that error. Green: `cli.main` reconfigures stdout/stderr with `errors="backslashreplace"` (`1e1031a`); all `test_cli*` pass, and the rebuilt exe prints `...\u65e5\u672c\u8a9e_TM.tmx` and exits 0. This is not a frozen-only defect (any non-UTF-8 console), but it was found only by running the bundle. It changes CLI output for such names only.

**Deviations and decisions**

1. **Installer is 32-bit mode, not 64-bit.** The task file says `DefaultDirName={autopf}\MemoryServes` and AppId `Memory Serves` makes the 3.0 installer upgrade 2.1.3. That holds only if the new installer reads the same registry view as the old one. 2.1.3's script has no `ArchitecturesInstallIn64BitMode`, so it is a 32-bit installer: it registered its uninstall key under `Wow6432Node` and installed to `Program Files (x86)`. A 64-bit-mode installer looks in the 64-bit view, would not find it, and would install beside it. So `MemoryServes.iss` sets no architecture, so `{autopf}` is `Program Files (x86)` and the key is found. The PyInstaller bundle is still 64-bit and runs from there. **Step 13 must confirm** the upgrade really replaces the entry and folder. Alternative if the maintainer prefers `Program Files`: 64-bit mode plus code that detects and uninstalls the 2.1.3 entry; I'd only do that if step 13 shows the 32-bit approach failing.
2. **`{commonstartup}`, not `{userstartup}`:** Setup runs elevated (`PrivilegesRequired=admin`); if another administrator answers a standard user's UAC prompt, `{userstartup}` is that administrator's folder. The shortcut passes `--no-browser` so logging in starts the server quietly (a second copy finds the first on the port and exits).
3. **Extra `[InstallDelete]` entries** beyond the four py2exe ones: 2.1.3's `ClearUsers.exe`, `MemoryImporter.exe`, `{app}\media`, `{app}\templates`, and the `Clear Users` / `Memory Importer` start-menu shortcuts. All under `{app}` or `{group}`; none touch data. 2.1.3 copied its web files into `{app}` as well as into its data folder (the data-folder copies are not touched).
4. **Firewall:** the `[Run]` entries delete any "Memory Serves" rule before adding it, so a reinstall never leaves two. The uninstall delete runs whether or not the task was selected (harmless).
5. **Manual location in the bundle:** PyInstaller 6 puts data under `_internal\`, so the manual is `{app}\_internal\manual\index.html`; the Start menu has a "Memory Serves Manual" shortcut to it. The web UI's Help links still go to the online manual (05); I did not add a `/manual` route, because that would be a server behaviour change. Decision for the maintainer: add one later if wanted.
6. **Manual content:** only what 09 needs was edited (new Installing page, the Memory Importer page now says it is retired, version from the package, data-folder default). The rest of the 2.x manual text and screenshots are as 2.x had them and may be out of date; a review of the whole manual was not in scope.
7. `requirements-dev.txt` regenerated with `pip-compile` (pip-tools installed in the venv, not pinned) to add Sphinx 9.1.1 and its dependencies with hashes; the first line `-r requirements.txt` was put back by hand, as README documents. `pip install --require-hashes -r requirements-dev.txt` was run and succeeded.
8. `release.yml` also runs the tests (and so the PowerShell and Node tests) on the runner; the job installs the package with `pip install --no-deps -e .` after the hashed install.
9. Python 3.13 is not used for the release (3.12 only, as the plan says).

**For step 13 (VM)**

- Installer: `packaging\Output\MemoryServes-Setup-3.0.0.exe` in `memory-serves-09` (rebuild from `bbe94bd`, or from the merged main; commands in the README "Building a release"). `dist\` and `packaging\Output\` are git-ignored, so they exist only in that worktree.
- Clean install: both tasks on; check the `Memory Serves` firewall rule (private, TCP 8765), the common Startup shortcut, `%ProgramData%\MemoryServes\{data,logs}` writable by a standard user, Start menu entries, **Memory Serves Manual** opening, the tray app starting and the first-run admin page.
- 2.1.3 upgrade (run `C:\...\memory-serves-2.1.3-installer\MemoryServes_Setup_2.1.3.exe` only on the VM): install 2.1.3 with some data, then 3.0.0 over it. Check: one uninstall entry (not two), same folder, the py2exe files gone (`library.zip`, `*.pyd`, `python27.dll`, `w9xpopen.exe`, `ClearUsers.exe`, `MemoryImporter.exe`), 2.1.3's data files byte-identical (hash before and after), first start imports and shows the banner, both 2.1.3 data locations (`%ProgramData%` and `%LOCALAPPDATA%`), then uninstall 3.0 and reinstall 2.1.3 (rollback), and uninstall leaves `%ProgramData%\MemoryServes`. Also check Inno's close-applications behaviour when `memoryserves.exe` (3.0) or 2.1.3's `MemoryServes.exe` is running during the upgrade (the script relies on `CloseApplications=yes`; it does not kill processes).
- SmartScreen prompt on the unsigned installer; `Get-FileHash` against `SHA256SUMS.txt`.
- Silent install (`/VERYSILENT`) takes default tasks (both on).
- The run on GitHub (`workflow_dispatch` dry run) stays pending until the maintainer creates and pushes `ginstrom/memory-serves`.

**Not done, noticed**

- `memoryserves-cli import-legacy ... --db <path>` fails with "unable to open database file" when `--db`'s parent folder does not exist (found while using a scratch path). Step 06's code; a one-line `mkdir(parents=True)` would fix it. Not changed here.
- `ruff format --check` would still reformat many files (noted by step 06; CI runs only `ruff check`).
- Unknown: whether 2.1.3's installer is really a 32-bit Inno installer; that is read from its `.iss` (removed from the repo; still at the upstream commit), not from the installer binary. Step 13 settles it.
- No `pwsh` on this machine (see check 6); PyInstaller emits a warning list for conditionally imported modules (none missing at run time in the checks above).

### Review round 1 follow-ups (2026-12-05)

Reviewer verdict clean at `bbe94bd` (#286, #287). Follow-ups, in `f23b712` and `897262c`:

- **F1 (fixed, test-first).** `presentation.usable_module_directory()` creates the Mako folder and probes a write; on `OSError` it logs a warning and returns None, so templates compile in memory and pages don't 500. Red: 3 new tests failed (no such function); green: 145 passed in the three affected files.
- **B (fixed, test-first).** `import-legacy --db <path>` creates missing parent folders. Red: `test_cli_db_option_creates_the_missing_parent_folders` failed; green after `target.parent.mkdir(parents=True, exist_ok=True)`.
- **F6.** `installing.rst`: logs follow a custom data folder (`<parent>\logs`), and the installer sets no permissions there, so both must be writable by the server's account.
- **F7.** `PROVENANCE.md` (two passages reworded to the past tense, pointing at `26d16f8`), `.gitattributes` (`legacy/** -text` removed), `.gitignore` (`!legacy/**/*.db` removed). `git add --renormalize .` changed nothing else.
- **Final at clean HEAD `897262c`** (state `897262cab8f9`, no `+`): `pytest -q` **1721 passed, 37 skipped** (#291); `ruff check` clean (#292). Bundle rebuilt (#289, the manual is bundled) and ISCC (#290, exit 0, no warnings): `MemoryServes-Setup-3.0.0.exe` 17,049,088 bytes, SHA-256 `2d184852679d39c5dabf35fb74cbdf9521d1b8512d42a9c5ee2a60a765bd607e` (supersedes the hash above).
- **Landed:** `git merge --ff-only ms-09-packaging` in `memory-serves`: main `52f6df0` to `897262c`. No tag, no push; branch and worktree kept.

**Step 13 additions (must-check)**

- **F3, shared uninstall log.** Installing 3.0 over 2.1.3 under the same AppId merges 2.1.3's uninstall log into 3.0's. Uninstalling 3.0 may therefore remove files 2.1.3 installed into `{commonappdata}\MemoryServes` (for example `settings.cfg`, which holds `port=` and may have been edited, `msversion.txt`, `MITLicense*.txt`, `media\`, `templates\`, `modules\`), even though the 3.0 script never deletes data. Compare a listing of `%ProgramData%\MemoryServes` and `%LOCALAPPDATA%\MemoryServes` (names, sizes, SHA-256) before the upgrade, after the upgrade, and after uninstalling 3.0. The data files (`data.pk`, `data.db`, `prefs.pickle`) must survive all three; report any other file that disappears. A rollback to 2.1.3 needs its `settings.cfg` to still exist.
- **F2.** 2.1.3's desktop shortcut (`{userdesktop}\Memory Serves`) points at `{app}\MemoryServes.exe` with icon `{app}\media\MemoryServes.ico`. After the upgrade `media\` is deleted, so the shortcut may show a blank icon (the target still works). Look and record.
