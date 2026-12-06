# A12: tag v3.0.0 makes a draft release

2026-12-06. Tag `v3.0.0` (annotated) on ginstrom/memory-serves main `26a87f6d929a30abeedb7e25bdb81345a0a4c6d0`, pushed with the maintainer's OK.

- Release run: https://github.com/ginstrom/memory-serves/actions/runs/47588639503 (success, 6m59s; artifact `memory-serves-3.0.0-release`).
- Draft release "Memory Serves 3.0.0 (unsigned)", not published. Assets: `MemoryServes-Setup-3.0.0.exe` (17,152,058 bytes) and `SHA256SUMS.txt` (95 bytes, copied here).
- Downloaded installer sha256 `6a9d760a49ef6cd65192c32fd8693d5277db3750d4132bfe5cf796383cda6658`, equal to `SHA256SUMS.txt`.
- `gh attestation verify MemoryServes-Setup-3.0.0.exe --repo ginstrom/memory-serves`: exit 0; source ref `refs/tags/v3.0.0`, digest `26a87f6…`, signer workflow `release.yml@refs/tags/v3.0.0`, run 47588639503 (`attestation-verify.json`).
- Authenticode: NotSigned (expected; releases are unsigned for now).

Not done: this installer was not run on the VM (the earlier VM recheck used a local build of the same tree, `MemoryServes-Setup-3.0.0-review.exe` at `8cff882`; the tag adds only the `26a87f6` wording change).

Result: PASS.
