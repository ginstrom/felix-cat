# Memory Serves contract, v1 (vendored)

Pinned copy of the Memory Serves server's API contract fixtures and scoring vectors.
The source of truth is `fixtures/contract/` and `fixtures/scoring/vectors.json` in the
server repo (`ginstrom/memory-serves`), at the git tag named in `PINNED_VERSION.txt`.

- `contract/` : one JSON file per request/response exchange, plus `seed.json`.
- `scoring/vectors.json` : golden normalization and score vectors, checked by `common/scoring_vectors_test.cpp`.

**Do not edit these files.** To update them, change `PINNED_VERSION.txt` and re-copy the
files byte for byte from that tag, in a deliberate pull request.

Check for drift:

    powershell -ExecutionPolicy Bypass -File tools\check-memory-serves-fixtures.ps1 -LocalRepo ..\memory-serves
    powershell -ExecutionPolicy Bypass -File tools\check-memory-serves-fixtures.ps1

The second form reads the tag from GitHub (`ginstrom/memory-serves`). CI runs it.
