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
  - Invariants: every mutating method commits before returning. Writes are serialised by one process-wide lock.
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
