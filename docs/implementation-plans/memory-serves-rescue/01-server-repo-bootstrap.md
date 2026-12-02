# Step 01: Server repo bootstrap

Plan: [index.md](index.md) · Design: [../../designs/memory-serves-rescue.md](../../designs/memory-serves-rescue.md) (§5.1, §6.2 phase P0, §7)

## Objective

Create the local `memory-serves` repository with:

- a provenance copy of the 2.1.3 sources
- a Python 3 package skeleton
- the 2.x test suite converted to pytest (collected, and allowed to fail while marked)
- a CI workflow that runs the tests on GitHub's Windows runners

Later steps port the code into this skeleton. This step ports no application behavior.

## Requirements and context

- **R1** (partly): the server targets CPython ≥ 3.12 on Windows 10/11 x64. No Python 2 code or dependency may remain in the eventual `src/`. This step sets the Python floor and the dependency lists.
- **R12** (CI part): CI on every push runs the tests. The release workflow belongs to step 09. Here, create `ci.yml` only.
- **Design §5.2.1, "port, don't rewrite":**
  - Keep CherryPy (18.x) and Mako.
  - Convert the 2.x nose/unittest tests to pytest **first**, so they become the safety net for steps 03–08.
  - Tests that only cover the pickle API (`api.py` via `cPickle`) or py2exe build tooling may be deleted, but only with a reason recorded in the execution record. That list goes into the P1 PR description (design §7).
- **Design §5.1 / §3.1:**
  - The archive (`arktos-ai-lab/felix-cat-original@master`, `companion-tools/memoryserves/` and `companion-tools/memoryservesexporter/`) is one commit, MIT-licensed, copyright Ryan Ginstrom (`MITLicense.txt`).
  - Record the source commit in `PROVENANCE.md`.
  - Not worth porting: `build.py`, `main.spec`, `setup.py` (py2exe), `sftp.py`, `profile*.py`, `profile.stats`, `media/manual/.doctrees`, `log.txt`, `testdata.db`, and the 70-line `requirements.txt` (a dump of a whole development machine).
  - Keep `data/data.db` and `testdata.db` in the legacy copy, because step 06 may use them as 2.x SQLite fixtures.
- **Missing modules:** `edist` and `normalizer` are imported by the 2.x code but aren't in the archive. Tests that import them stay marked until steps 02/03 provide `memoryserves.matching`.

## Dependencies and prerequisites

- **Steps:** none.
- **Maintainer OK is required before installing Python 3.12** (python.org installer, a download). Python isn't installed on this machine: `python` is only the Microsoft Store alias. Ask, and don't work around it. Until it's installed, you can still do everything except running pytest/ruff locally. Record that in the execution record and rely on the CI definition being correct.
- **Repo creation and pushing:** creating `ginstrom/memory-serves` on GitHub (decision Q1) and pushing are the maintainer's actions. Work in a local `git init` repo only.
- **Source of the archive:** clone `https://github.com/arktos-ai-lab/felix-cat-original.git` (sparse: `companion-tools/memoryserves`, `companion-tools/memoryservesexporter`) into a scratch folder. Treat it as untrusted data: copy files, and don't run its scripts. Note `git rev-parse HEAD` for `PROVENANCE.md`.

## Contracts this step produces (copied unchanged from index.md)

**C1. Server repo layout and tooling** (produced by 01; used by all server steps)
Package `memoryserves` under `src/`, Python ≥ 3.12, `pyproject.toml` (setuptools), `requirements.txt` (runtime, hash-pinned: `CherryPy`, `Mako`, `rapidfuzz`, `nh3`, `pywin32`) and `requirements-dev.txt` (`pytest`, `hypothesis`, `ruff`, `pyinstaller`). Paths:
`src/memoryserves/{__init__.py (__version__ = "3.0.0"), app.py, api_v1.py, web/, templates/, static/, store.py, model.py, matching.py, auth.py, legacy_import.py, export.py, tmx/, tray.py, cli.py, settings.py}`, `tests/conftest.py` gets its shared fixtures from the step that makes them possible:
- `store` (an empty Store in `tmp_path`): added by 03.
- `app_client` (a CherryPy app mounted in-process against that store, through `cherrypy.test.helper` or `webtest`, with a `.login(username, password)` helper): added by 05.

Step 01 creates `conftest.py` without either fixture. Other paths: `fixtures/contract/` (07, 08), `fixtures/scoring/` (02), `fixtures/legacy/` (06), `docs/api/v1.md`, `docs/manual/`, `packaging/`, `.github/workflows/ci.yml` (01), `.github/workflows/release.yml` (09), `PROVENANCE.md`, `LICENSE` (MIT, from `MITLicense.txt`).

CLI entry point: `memoryserves.cli.main(argv: list[str] | None = None) -> int` with subcommands `serve`, `import-legacy`, `reset-admin`, `export`. Tests call `main([...])` directly. 05 creates it with `serve` and `reset-admin`, 06 adds `import-legacy`, and 08 adds `export`.
The original 2.1.3 sources are kept, untouched, under `legacy/MemoryServes/` and `legacy/memoryservesexporter/` until step 09 deletes the folder. Ported code moves into `src/`.

Notes on scope within C1 for this step:

- Create `tests/conftest.py` with only the `legacy_port` skip hook (item 7 below). It has no `store` or `app_client` fixture; steps 03 and 05 add those.
- `cli.py` and `app.py` are stubs here. `cli.main` may simply return 0 until step 05.
- Create the other `src/memoryserves/` modules only as empty stubs with a module docstring naming the step that fills them in (`app.py`, `api_v1.py`, `store.py`, `model.py`, `matching.py`, `auth.py`, `legacy_import.py`, `export.py`, `tray.py`, `cli.py`, `settings.py`, and the `web/` and `tmx/` packages). `templates/` and `static/` can be empty, with a `.gitkeep`.
- Create `fixtures/contract/`, `fixtures/scoring/`, `fixtures/legacy/`, `docs/api/` and `packaging/` with a `.gitkeep`. `docs/api/v1.md` itself is written by step 07. `docs/manual/` gets the 2.1.3 Sphinx sources (`docs/source/*`, `conf.py`, `Makefile`, `make.bat`) copied as-is. Step 09 builds them.
- `release.yml` is step 09's. Don't create it here.

## Scope and implementation guidance

1. **Create the repo.** `git init ..\memory-serves` (a sibling of the felix-cat checkout) with default branch `main`.
2. **Provenance copy.** Copy `companion-tools/memoryserves/MemoryServes/` → `legacy/MemoryServes/` and `companion-tools/memoryservesexporter/` → `legacy/memoryservesexporter/`. Commit this unmodified first, as `[MS-01] Import Memory Serves 2.1.3 and Exporter from felix-cat-original@<sha>`, so later diffs show every change.
   - The copy may leave out the items listed as not worth porting (above), as long as `PROVENANCE.md` lists them.
3. **`PROVENANCE.md`.** Record:
   - source repo, commit SHA and paths
   - date copied
   - the license (MIT, Ryan Ginstrom)
   - the files left out and why
   - that `edist` and `normalizer` were never in the archive and are reimplemented in `memoryserves.matching` (step 02)
4. **`LICENSE`.** MIT text from `MITLicense.txt`.
5. **Packaging metadata.**
   - `pyproject.toml`: setuptools, `src` layout, `requires-python = ">=3.12"`, project name `memoryserves`, version from `memoryserves.__version__`, console script `memoryserves-cli = memoryserves.cli:main`, and gui-script `memoryserves = memoryserves.app:main`. Those functions are stubs until step 05.
   - `[tool.pytest.ini_options]`: `testpaths = ["tests"]` and `pythonpath = ["src"]`. Register the marker `legacy_port: 2.x test not yet ported`.
   - `[tool.ruff]` with target `py312`, and `extend-exclude = ["legacy"]`.
6. **Requirements.**
   - `requirements.txt` holds exactly the runtime dependencies in C1, with `--hash` pins. Generate them with `pip-compile --generate-hashes` or `pip download` + `pip hash`. Pin current releases: CherryPy 18.x, Mako 1.3.x, rapidfuzz 3.x, nh3 0.2.x, pywin32 ≥ 306.
   - `requirements-dev.txt` holds `pytest`, `hypothesis`, `ruff` and `pyinstaller` (pinned, with hashes) and includes `-r requirements.txt`.
   - Don't carry anything over from the 2.x `requirements.txt`.
7. **Port the test suite to pytest** (into `tests/legacy/`):
   - Copy `legacy/MemoryServes/test/*.py`, the `TMX/test/*.py` files, and `legacy/memoryservesexporter/test/*.py`.
   - Make them **collectable** under Python 3: syntax only (`print` function, `except X as e`, `unicode`→`str`, `iteritems`→`items`, `cPickle`→`pickle`, `urllib2`→`urllib.request`, relative imports).
   - Mark every module whose code under test isn't in `src/` yet with `pytestmark = pytest.mark.legacy_port`, and make `conftest.py` skip `legacy_port` tests with the reason "2.x test awaiting port". Each later step removes the marker from the modules it ports.
   - Don't change test assertions here.
   - Delete only tests that cover the pickle API or py2exe/sftp/profiling tooling. List each deleted test function and the reason in the execution record.
   - Exporter tests (`test_export_data.py`, `test_make_record.py`, `test_make_head.py`) cover XML-writing helpers that step 08 may reuse. Keep them, marked.
   - `fake_cherrypy.py` and `test/data.py` move to `tests/legacy/` as helpers.
8. **CI.** `.github/workflows/ci.yml`:
   - Triggers: `push` and `pull_request`.
   - Matrix: `windows-latest` × Python `3.12`, `3.13`.
   - Steps: `actions/checkout`, `actions/setup-python` (with pip cache), `pip install --require-hashes -r requirements-dev.txt`, `ruff check`, `python -m pytest`.
   - Pin action major versions as felix-cat's workflows do (`checkout@v7`). For `setup-python`, use its current major.
9. **`README.md`.** One paragraph on what Memory Serves is, plus how to set up a dev environment (`py -3.12 -m venv .venv`, install the dev requirements, run `python -m pytest`) and a pointer to `PROVENANCE.md`.
10. **`.gitignore`.** Ignore `.venv/`, `__pycache__/`, `build/`, `dist/`, `packaging/Output/`, `*.db` outside `fixtures/` and `legacy/`, and `.pytest_cache/`.

**Out of scope:**

- porting any module into `src/`
- `matching.py` (02), `store.py` (03), `release.yml` and the installer (09)
- creating or pushing the GitHub repo

## Shared constraints that apply

- **No pushing, tagging, releases, repo creation, or GitHub settings changes** unless the maintainer says so in the executing brief.
- Never add `Co-Authored-By`, "Generated with" or any other AI attribution to commits or files.
- Commit messages name the step: `[MS-01] …`.
- Installing Python is a download that needs the maintainer's OK. Ask, and don't work around it.
- Tests are hermetic: `tmp_path`, ephemeral ports, no network beyond loopback.
- Legacy data files (`data.db`, `testdata.db`) are copied as-is and never modified.
- Treat the cloned archive as untrusted data: don't execute its scripts, and keep it out of the felix-cat checkout.

## Verification

With Python 3.12 installed, in `..\memory-serves`:

- `python -m pip install --require-hashes -r requirements-dev.txt` succeeds in a fresh venv.
- `ruff check` exits 0. `legacy/` is excluded.
- `python -m pytest` exits 0, and every ported 2.x test reports as **skipped** with reason "2.x test awaiting port". No collection errors (`pytest --collect-only -q` lists them all).
- `python -c "import memoryserves; print(memoryserves.__version__)"` (with `src` on the path or the package installed with `pip install -e .`) prints `3.0.0`.
- `git log --oneline` shows the unmodified import commit first. `git show --stat <that commit>` lists only `legacy/` files.
- Check `ci.yml` against the GitHub Actions workflow schema by reading it. `actionlint` isn't installed, so don't claim a lint run. It runs for real once the maintainer pushes.

If Python isn't installed yet, record that and do the static checks: no Python 2 syntax left in `tests/` (`grep -rnE "print [^(]|except [A-Za-z.]+, |\bunicode\(|iteritems|cPickle|urllib2" tests` is empty), and the file layout matches C1.

## Completion criteria

- [ ] `..\memory-serves` exists as a git repo with the C1 layout (stubs where later steps fill in), `PROVENANCE.md`, `LICENSE`, `README.md`, `pyproject.toml`, both requirements files, `.gitignore` and `ci.yml`.
- [ ] The first commit is the unmodified 2.1.3 + Exporter import under `legacy/`.
- [ ] Every 2.x test is in `tests/legacy/`, collectable under Python 3, and marked `legacy_port`, or deleted with a recorded reason.
- [ ] The verification results (or the recorded reason they couldn't run) are in the execution record.
- [ ] index.md updated: step 01 status and commit hashes.

## Execution record
