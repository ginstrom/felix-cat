# Step 04: Auth (passwords, tokens, privileges, attribution)

Plan: [index.md](index.md) · Design: [../../designs/memory-serves-rescue.md](../../designs/memory-serves-rescue.md) §5.2.3, §6.3 · Repo: **server** (`..\memory-serves`, sibling of the felix-cat checkout)

## 1. Objective

Create `src/memoryserves/auth.py`: the single module for password hashing (scrypt, with an upgrade path from 2.x MD5), API tokens, roles and privileges with the new-install defaults, and edit attribution. It replaces 2.1.3's `permissions.py`, the password and login parts of `admin.py`, `legacy.make_hash` and `api.Api.getuser`. This step doesn't touch any web or API handler; steps 05 and 07 wire this module in.

## 2. Requirements and context

- **R8.** Passwords are stored with a salted, slow hash (`hashlib.scrypt`). Imported MD5 hashes keep working and are rehashed at the next successful login.
- **Q2 (decision in force).** New-install default privileges are those in C4 below. 2.1.3 granted every role every privilege, so an anonymous caller was effectively `site_admin`. A migrated install keeps its stored 2.x privileges: step 06 copies them into the `privileges` setting, so `default_privileges()` is used only when that setting is absent.
- **Tokens** (design §5.2.3): random 256-bit, kept in memory with a 12 h sliding expiry, lost on restart. That loss is expected: clients re-login on 401 (R16, Felix side).
- **Edit attribution** (design §5.2.3): when a client sends no `created_by`/`modified_by`, use the logged-in user, else the user whose stored `ip` matches the request IP (kept from 2.1.3's `Api.getuser`), else `"anonymous"`.
- **2.1.3 behavior, for reference** (original sources under `legacy/MemoryServes/` in the server repo, per C1):
  - `legacy.make_hash` = `unicode(md5.new(password).hexdigest())`: unsalted, hex.
  - `permissions.requires_priv` maps an unknown or missing token to the role `anon`.
  - `settings.get_default_prefs` builds `user_privs` as `{role: {priv: True}}` for the roles `anon`, `guest`, `user` and `admin`.
  - `api.Api.getuser` loops over users comparing `user["ip"]` with `cherrypy.request.remote.ip`, then falls back to the session user.

## 3. Dependencies and prerequisites

- **Step 03 (must be done):** `memoryserves.model` and `memoryserves.store`. This step consumes these parts of **C2**, copied from the index:
  - `User(id: int, name: str, role: Literal["admin","user","guest","anon"], password_hash: str, ip: str)`
  - Users: `list_users()`, `get_user(id)`, `get_user_by_name(name)`, `create_user(name, role, password_hash, ip="")`, `update_user(id, fields)`, `delete_user(id)`.
  - Settings: `get_setting(key, default=None)`, `set_setting(key, value)` (JSON-serialisable values). The key used here is `privileges` (C4 shape).
  - Invariants: every mutating method commits before returning. Writes are serialised by one process-wide lock. User ids are never reused (`users.id` AUTOINCREMENT, maintainer decision 2026-12-02; `bulk_load` advances the users sequence).
- **Steps 01/03:** repo layout and tooling (**C1**): package `memoryserves` under `src/`, Python ≥ 3.12, and `tests/conftest.py` with the `store` fixture (an empty Store in `tmp_path`), added by 03. `requirements-dev.txt` includes `pytest`, `hypothesis` and `ruff`. **No new runtime dependency** is needed: scrypt, `secrets`, `hmac` and `hashlib` are stdlib.
- **Environment:** Python 3.12 must be installed. It isn't on the maintainer's machine by default, and installing it needs the maintainer's OK (step 01 handles this).

## 4. Contract produced: C4 (copied unchanged from the index)

**C4. Auth** (produced by 04; consumed by 05–08)
`memoryserves.auth`:
- `PRIVILEGES = ("site_admin","tm_create","tm_read","tm_update","tm_delete","rec_create","rec_read","rec_update","rec_delete")` and `ROLES = ("admin","user","guest","anon")`.
- `default_privileges() -> dict[str, dict[str, bool]]`:
  - admin: all
  - user: all except `site_admin` and `tm_delete`
  - guest: `tm_read`, `rec_read`
  - anon: `tm_read`, `rec_read`, `rec_create`, `rec_update`
- `hash_password(pw) -> str`. The format is `scrypt$32768$8$1$<salt b64>$<hash b64>`, with a 16-byte salt and 32-byte key. Imported hashes use the form `md5$<hex>`.
- `verify_password(pw, stored) -> tuple[bool, bool]` returns `(ok, needs_rehash)`.
- `TokenStore(store, ttl: timedelta = timedelta(hours=12), clock=time.monotonic)` (in memory, thread-safe, sliding expiry; `lookup` re-reads the user from `store`, so a deleted or demoted user takes effect at once): `issue(user) -> str` (`secrets.token_urlsafe(32)`), `lookup(token) -> User | None`, `revoke(token)`.
- `role_for(user: User | None) -> str`; `has_priv(role, priv, privileges) -> bool`.
- `attribute_user(request_user: User | None, remote_ip: str, store) -> str`: the user's name, else the name of a user whose `ip` matches, else `"anonymous"`.
- Errors `Unauthenticated` and `Forbidden(priv)`.

Nothing in C4 may change in this step. If implementation shows the contract is wrong, stop, record the problem in the execution record, and flag it in the index's blockers rather than changing the shape.

## 5. Scope and implementation guidance

**Create** `src/memoryserves/auth.py` and `tests/test_auth.py`. Port relevant assertions from the 2.x tests `legacy/MemoryServes/test/test_permissions.py`, the user/login parts of `test_admin.py`, and `test_ClearUsers.py`, where they still apply. Any 2.x test you drop gets a one-line reason in the execution record.

Behavior details. These are consistent with C4; they spell out what it leaves implicit.

- **`hash_password`.**
  - Use `hashlib.scrypt(pw.encode("utf-8"), salt=os.urandom(16), n=32768, r=8, p=1, dklen=32, maxmem=64 * 1024 * 1024)`. The default `maxmem` is too small for n=2^15.
  - Base64 is standard alphabet, unpadded or padded. Pick one and make `verify_password` accept what `hash_password` writes.
- **`verify_password`.**
  - Parse the scheme prefix.
  - `scrypt$...`: recompute with the stored parameters, compare with `hmac.compare_digest`, and return `(ok, False)`. Also return `needs_rehash=True` if the stored parameters differ from the current ones.
  - `md5$<hex>`: compare `hashlib.md5(pw.encode("utf-8")).hexdigest()` with `hmac.compare_digest`, and return `(ok, ok)`. A matching MD5 always needs a rehash.
  - A malformed or unknown scheme returns `(False, False)` and never raises.
  - Note that 2.x hashed the UTF-8 bytes of a Python 2 `unicode` password. Confirm with one non-ASCII test vector computed by hand (see §6).
- **Rehash on login is the callers' job** (05 for the web login form, 07 for `POST /login`). On `(True, True)` they call `store.update_user(user.id, {"password_hash": hash_password(pw)})`. This step's tests prove that `verify_password` signals it. Record this hand-off in the completion record, so 05 and 07 include a login-path test.
- **`TokenStore`.**
  - Use a `threading.Lock` around a dict `token -> (user_id, expires_at)`.
  - `lookup` refreshes the expiry (sliding), drops expired tokens, and returns the **current** `User`, read from the store by id. The injectable `clock` is for tests only. Deleted user → `None`.
  - `issue(user)` returns `secrets.token_urlsafe(32)`.
  - `revoke` is idempotent.
- **`role_for(None)`** is `"anon"`. Otherwise it returns `user.role`, and an unknown role string maps to `"anon"`.
- **`has_priv(role, priv, privileges)`** is `privileges.get(role, {}).get(priv, False)`. It raises `ValueError` for a `priv` not in `PRIVILEGES`, which catches typos in handlers.
- **Current privileges:** callers read `store.get_setting("privileges")` and fall back to `default_privileges()` when it's `None`. Don't write defaults into a store that lacks them. That keeps "absent = new-install defaults" distinguishable from "migrated".
- **`attribute_user`**: when `request_user` is given, return its name; else return the first user (by id) whose non-empty `ip` equals `remote_ip`; else `"anonymous"`.
- **`Unauthenticated` and `Forbidden(priv)`** are plain exceptions. `Forbidden` keeps `.priv`, and its message names the privilege, because the API 403 message must name it (C5). Mapping them to HTTP responses is done in 05 and 07.
- **Exclusions:** no CherryPy imports in `auth.py`, no sessions, no CSRF (step 05), no `/login` endpoint (step 07), and no legacy import of users (step 06; it writes `md5$<hex>` hashes and copies 2.x privileges as-is).

## 6. Verification

Run `python -m pytest tests/test_auth.py`, then `python -m pytest` and `ruff check` from the server repo root, all green. Tests are hermetic: the `store` fixture uses `tmp_path`, and there's no network.

`tests/test_auth.py` must cover:

1. `default_privileges()` equals the C4 table exactly for every role × privilege (36 asserted values). `PRIVILEGES` and `ROLES` match C4 order.
2. `hash_password` output matches the regex `^scrypt\$32768\$8\$1\$[A-Za-z0-9+/=]+\$[A-Za-z0-9+/=]+$`, and two hashes of the same password differ (salt).
3. `verify_password`:
   - right scrypt password → `(True, False)`; wrong → `(False, False)`
   - `md5$` of `"secret"` (`5ebe2294ecd0e0f08eab7690d2a6ee69`) with `"secret"` → `(True, True)`; with a wrong password → `(False, False)`
   - a non-ASCII password (`"パスワード"`), MD5 of its UTF-8 bytes precomputed in the test → `(True, True)`
   - malformed strings (`""`, `"md5$"`, `"bogus$x"`, a truncated scrypt string) → `(False, False)` without raising
   - scrypt with different stored parameters → `needs_rehash` True
4. `TokenStore`:
   - `issue` then `lookup` returns the user; the token has ≥ 43 URL-safe characters
   - an expired token (advance the fake clock past 12 h) → `None`
   - a lookup at 11 h extends the expiry (sliding), so a lookup at 22 h still works
   - `revoke` then `lookup` → `None`; a second `revoke` doesn't raise
   - a user deleted from the store → `None`
   - a role change in the store shows up on the next `lookup`
   - a concurrency smoke test: 8 threads issuing and looking up 500 tokens each, with no exception and every token found
5. `role_for(None) == "anon"`; an unknown role → `"anon"`. `has_priv` with defaults:
   - anon can `rec_update` and can't `rec_delete`
   - user can't `tm_delete`
   - guest can't `rec_create`
   - admin can do everything
   - an unknown privilege raises `ValueError`
6. `attribute_user`: a request user wins over an IP match; an IP match returns that user's name; users with an empty `ip` never match an empty `remote_ip`; no match → `"anonymous"`.
7. `Forbidden("rec_delete")` has `.priv == "rec_delete"`, and `"rec_delete"` appears in `str()`.

There are no bug fixes in this step. The 2.x defects it removes (unsalted MD5, anonymous `site_admin` by default) are covered by tests 1–3, which would fail against the 2.x code.

## 7. Completion criteria

- [ ] `src/memoryserves/auth.py` exposes exactly the C4 names and signatures.
- [ ] `tests/test_auth.py` covers items 1–7 above. `python -m pytest` and `ruff check` are green. Paste the counts into the execution record.
- [ ] Each 2.x permission/login test is ported or dropped with a reason.
- [ ] The execution record notes the hand-off: steps 05 and 07 must rehash on `(True, True)` and test that path.
- [ ] Committed in the server repo with a message starting `[MS-04]` and no AI attribution lines. Not pushed.
- [ ] The index row for 04 shows `done` and the commit hash.

## Execution record

Engineer, 2026-12-02. Server repo `memory-serves`, branch `main`, base `2e1d61a`. Go-ahead: Q2 defaults confirmed by the maintainer 2026-12-02, exactly as C4. Status: **in review**.

**Commits (memory-serves)**

- `7b43814` `[MS-04] auth.py: scrypt with MD5 upgrade, token store, default privileges, edit attribution`
- `4622a34` `[MS-04] Port the 2.x user and permission tests to auth; name the steps the rest wait for`

**Runs (runlog IDs, in the server repo)**

- Baseline at `2e1d61a`: `pytest -q` 647 passed, 499 skipped (#80).
- Red: `tests/test_auth.py` against the stub failed to import `PRIVILEGES` (#81). Against a signature-only skeleton (every function raising `NotImplementedError`): 119 failed, 21 errors, 3 passed (#83; the 3 were the constants, `Unauthenticated` and the no-CherryPy check).
- First green attempt: 3 failed, 145 passed (#84). All three were test bugs (the `compare_digest`/`token_urlsafe` spies called the patched attribute and recursed); fixed in the tests, then 148 passed (#85).
- Mutation check, 22 mutations of `auth.py`, each run against `test_auth.py` (#86): 18 killed. Survivors and what was done:
  - The two IP guards in `attribute_user` were redundant with each other; one was removed, and mutating the remaining one is killed (#88).
  - The revoke-during-lookup check: new test `test_a_token_revoked_during_a_lookup_stays_revoked` (a store wrapper revokes while `lookup` reads the user); killed (#88).
  - The `p` bound: new test `test_verify_refuses_costly_stored_parameters_without_computing_them` (p=1000 must return in under 1 s); killed by timeout (#88).
  - **Not pinned:** removing the lock in `TokenStore.issue` survives (#88). Under the GIL, dict operations don't fail visibly; the 8-thread tests are smoke tests only.
- `test_auth.py`: 150 passed (#87, #89). Ported legacy tests: 16 passed (#90).
- **Final, on committed HEAD `4622a34` with a clean tree:** `python -m pytest -q` **813 passed, 484 skipped** (#91). `ruff check`: All checks passed (#92).

**What `tests/test_auth.py` covers (items 1–7 of §6)**

1. `PRIVILEGES`/`ROLES` in C4 order; the 36 role × privilege defaults one by one; exactly the C4 roles and privileges in order; a fresh dict per call.
2. Format regex; parameters decoded and checked (n=32768, r=8, p=1, 16-byte salt, 32-byte key) and the key recomputed independently with `hashlib.scrypt`; salted (two hashes differ); UTF-8 bytes hashed.
3. `verify_password`: right/wrong scrypt; a hash built independently of `hash_password`; `md5$` of `"secret"` → `(True, True)`, wrong → `(False, False)`; `"パスワード"` with its UTF-8 MD5 `4bdfe7e594ac464a91fa62453879bd49` (computed with .NET's MD5, matching `hashlib`) → `(True, True)`; upper-case MD5 hex accepted; 28 malformed stored strings plus non-`str` values → `(False, False)` without raising (each malformed case differs from a valid hash in one way; truncated keys and full-width digits would verify if accepted); costly stored parameters refused without computing; a lone-surrogate password → `(False, False)` (and `hash_password` raises `ValueError`); other n/r/p/salt length/key length → `needs_rehash`; a wrong password with old parameters → `(False, False)`; `hmac.compare_digest` is called for both schemes (spy).
4. `TokenStore`: issue/lookup; ≥ 43 URL-safe characters; `secrets.token_urlsafe(32)` (spy); 1000 distinct tokens; unknown/empty/None tokens; expiry after 12 h, good at ttl − 1 ms and gone at ttl; expired tokens stay dropped; sliding (11 h, 22 h, then expiry); a failed lookup doesn't slide; configurable ttl; real monotonic clock; revoke and idempotent revoke (including never-issued and None); deleted user; **a new user reusing a deleted user's id doesn't inherit the token**; role change and other field changes show at once; rename ends the token; revoke during a lookup wins; expired tokens purged on `issue`; tokens are per `TokenStore`; 8 threads × 500 issue+lookup (4000 tokens all found); 8 threads revoking 2000 tokens.
5. `role_for` for None, each role, and `""`/`"spam"`/`"Admin"`/None roles; `has_priv` cases from §6 plus admin for all nine, unknown privilege `ValueError`, migrated (all-true) privileges honoured, missing role or privilege → False.
6. `attribute_user`: request user beats an IP match; IP match; first match by id; empty `ip` never matches an empty `remote_ip`; no match (and no whitespace-trimmed match) → `"anonymous"`.
7. `Forbidden("rec_delete")` keeps `.priv` and names it in `str()`; `Unauthenticated` is a plain exception; `auth.py` doesn't import CherryPy.

What the tests don't cover: constant time itself (they prove `hmac.compare_digest` is used, not timing); the lock in `issue` (see above); `MemoryError` from scrypt.

**2.x tests: ported, kept marked, dropped**

- *Deferred from step 03, `test_api.TestLogin.test_success`:* ported as `tests/test_auth.py::test_2x_login_success_md5_user_gets_a_token` (a user with an imported `md5$` hash of "foo" verifies, gets a token, and the token looks up to that user). The endpoint is step 07's. `TestLogin.test_user_does_not_exist` stays marked in `test_api.py` for step 07 (401 from `POST /login`).
- *Un-marked, ported in place:* `test_model.py` `TestUser` (9 tests → store + `auth`, plus a new `test_passwords_match_imported_2x_hash`; the five rank tests became `role_for` checks, since 3.0 has roles and no ranks); `test_permissions.py` `TestGetUserRole` (2, via `TokenStore` + `role_for`) and `TestUserHasPriv` (4, via `has_priv`). 16 pass (#90).
- *Kept marked, step named on the marker:* `test_permissions.TestRequiresPriv` (16, the handler decorator: step 07); `test_admin.py` (web pages, login form, permission form: step 05). Its credential checks (`TestUsers.test_submitlogin_nouser`, `_passwords_dontmatch`, `_passwords_match`) are composed from `get_user_by_name` + `verify_password` in `test_2x_login_unknown_user_or_wrong_password_gets_no_match` and the login test above; the redirects and messages stay with step 05. `test_admin.TestUserById` is store lookup (`get_user`), already covered by step 03. `test_ClearUsers.py` (Win32 message boxes around clearing users): step 05's `reset-admin`.
- *Dropped:* none.
- *Placeholders:* none obsolete. `memoryserves_2x` is still imported by `test_permissions.py` (`TestRequiresPriv`), `test_admin.py`, `test_ClearUsers.py` and the other marked modules; `tests/legacy/conftest.py` is unchanged.

**Deviations and decisions (C4 names and signatures unchanged)**

1. *(Superseded in review round 2: `users.id` is AUTOINCREMENT and tokens bind to the user id only.)* **Tokens are bound to the user's id and name.** `users.id` is `INTEGER PRIMARY KEY` without AUTOINCREMENT, so SQLite reuses the highest deleted id; a token bound to the id alone passed to the next user created (shown by `test_a_token_never_passes_to_a_new_user_that_reuses_the_id`, whose precondition asserts the reuse). Binding the name too closes it; the cost is that renaming a user ends their tokens (clients re-login on 401). The alternative, `users.id ... AUTOINCREMENT` in schema v1, is a C2 change for the maintainer; see the index's open questions.
2. **`TokenStore.__len__`** (diagnostic count of held tokens), extra to C4, used by the purge and concurrency tests. Expired tokens are purged on every `issue` (O(n) under the lock), so tokens nobody looks up again don't accumulate.
3. **`verify_password` bounds the stored scrypt parameters** (n a power of two ≥ 2, 1 ≤ r ≤ 32, 1 ≤ p ≤ 16, 128·r·n ≤ 32 MiB, salt non-empty, key 16–64 bytes, ASCII digits only) and treats anything else as malformed, so a corrupt row can't cost gigabytes or minutes, and a truncated key can't verify. The worst accepted cost is about 16 current hashes.
4. **scrypt `needs_rehash` is `ok and params differ`**, so a wrong password never reports a rehash (C4 says `(ok, needs_rehash)`; §5 says "also return needs_rehash=True if the stored parameters differ"; this is the reading where the flag means "rehash now that you know the password").
5. Base64 is standard alphabet **with padding** (`base64.b64encode`); decoding uses `validate=True`. MD5 hex is compared case-insensitively. `has_priv` returns `bool(value)`. Salt comes from `secrets.token_bytes(16)` (the task named `os.urandom`; same source).
6. A password UTF-8 can't encode (lone surrogates) verifies as `(False, False)`; `hash_password` raises `ValueError` (`UnicodeEncodeError`) for it.

**For later steps**

- **05 and 07 (hand-off):** on `verify_password(...) == (True, True)` call `store.update_user(user.id, {"password_hash": hash_password(pw)})` **before** `issue`, and include a login-path test for it (`test_rehash_on_login_replaces_the_md5_hash` shows the calls). Also: a login for an unknown user name still runs `verify_password` against a dummy hash (review round 1). Read privileges as `store.get_setting("privileges")`, falling back to `default_privileges()` when it is `None`; never write the defaults into the store.
- **05:** `hash_password` takes about 0.15 s and 32 MiB; don't call it on every request. Map `Forbidden` to the "not authorized for privilege …" message and `Unauthenticated` to the login redirect. A user rename keeps that user's API tokens (review round 2).
- **07:** `lookup(None)` and `lookup("")` return None, so a missing header can go straight in. An unknown or expired token is `None`: the handler must return 401 (C5), not fall back to anon, when a token was sent.

### Review round 1 (2026-12-02)

Reviewer (opus, runlog #93/#94 at `4622a34`): one blocking finding, two non-blocking. Commit `ea1ec34` `[MS-04] Review round 1: concurrent lookups of one token both succeed; no refresh of a token that expired mid-lookup; pin the lock in issue`.

- **Fixed (blocking): concurrent lookups of one token.** `lookup`'s second critical section checked that the entry was the same object it had read, but a concurrent lookup of the same token had already replaced it to slide the expiry, so the slower lookup returned None (a spurious 401 under CherryPy's thread pool). New test `test_concurrent_lookups_of_one_token_all_find_the_user` (the reviewer's repro: a store wrapper whose `get_user` waits on a 2-party barrier, so both lookups have read the entry): red `['ryan', None]` (#96). The fix checks that the token is still held, not that the entry is unchanged.
- **Fixed (same pattern, found while checking the other paths): a token that expired while its user was read was refreshed.** New test `test_a_token_that_expires_during_a_lookup_is_not_refreshed` (a store wrapper moves the fake clock 13 h during `get_user`): red, the user came back (#96). The second section now re-checks the current entry's expiry. Other paths checked: revoke vs lookup (presence check; `test_a_token_revoked_during_a_lookup_stays_revoked` still green), the purge in `issue` vs lookup (it removes only expired tokens, and lookup then sees the token gone), deletion vs lookup (the second lookup finds it gone and returns None). There is no ABA by token value: a token's user id and name never change, and a revoked 256-bit token isn't issued again.
- **Fixed (non-blocking): the lock in `issue` is pinned.** `test_issue_holds_the_lock_while_it_purges_and_adds`: the first `issue` blocks inside the lock on its clock call, and a second `issue` must still be running 0.3 s later. It passed against the locked code (#96, as expected); with the lock removed, it fails (mutation check #98, which also kills the removal of the new presence and expiry checks).
- **Hand-off added (non-blocking):** see the 05/07 item below.
- Runs: red #96; green `test_auth.py` 153 passed (#97); mutation check #98 (3/3 killed). **Final, on committed HEAD `ea1ec34` with a clean tree:** `python -m pytest -q` **816 passed, 484 skipped** (#99); `ruff check` clean (#100).

**Hand-off addition for 05 and 07:** a login for an unknown user name must still run `verify_password` against a fixed dummy scrypt hash (made once with `hash_password` at startup) and then fail, so the response time doesn't reveal which user names exist. Test that both failures return the same error.

### Review round 2: maintainer decision on user ids (2026-12-02)

The maintainer decided that user ids are never reused and that the id+name token binding goes. Commit `f7800f0` `[MS-04] users.id AUTOINCREMENT, so user ids are never reused; tokens bind to the user id only`.

- **Schema v1:** `users.id INTEGER PRIMARY KEY AUTOINCREMENT`. `bulk_load`'s explicit ids advance the users sequence (SQLite does this for explicit ids; the test proves it), as for memories and records. No released database has schema v1, so there is no migration.
- **`TokenStore`** binds a token to the user id only. Deletion and demotion still take effect at once (`lookup` re-reads the user); a rename keeps the tokens. Deviation 1 above is superseded.
- **Tests, red first (#102, 5 failed):** `test_store.py::test_user_ids_are_never_reused`, `test_user_ids_are_never_reused_after_reopening` and `test_bulk_load_advances_the_user_ids_past_the_loaded_ones` (new); `test_auth.py::test_a_token_never_passes_to_the_next_user_created` (was `..._that_reuses_the_id`; now asserts the new user gets a higher id and the old token stays dead) and `test_a_renamed_user_keeps_their_tokens` (was `test_a_renamed_user_must_log_in_again`; its expectation changed on purpose, per the decision). Green: the affected modules 312 passed, 40 skipped (#103).
- **Records:** C2 in [index.md](index.md) (schema note, `bulk_load`, invariant) and its copies in 03, 05 and 06 (and the 04 excerpt's invariant); the "Decisions in force" table; design §5.2.2's users line and the schema copy in 03. The users-id open question is removed from the index.
- **Final, on committed HEAD `f7800f0` with a clean tree:** `python -m pytest -q` **819 passed, 484 skipped** (#104); `ruff check` clean (#105).

### Review round 2 verdict (2026-12-02)

Reviewer (opus, runlog #106 pytest 819 passed / 484 skipped, #107 ruff clean, at `f7800f0`): **clean**. The reviewer confirmed the new regression tests fail on `4622a34`. Minor point, not acted on: `test_issue_holds_the_lock_while_it_purges_and_adds` waits with `join(0.3)`, so it can't fail falsely, but on a very slow machine it could pass falsely (if the second `issue` hadn't reached the lock within 0.3 s).

Status: **done**. memory-serves `7b43814`, `4622a34`, `ea1ec34`, `f7800f0`.
