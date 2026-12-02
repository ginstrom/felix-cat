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
