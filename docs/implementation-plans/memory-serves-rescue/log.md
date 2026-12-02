# Log: Rescue Memory Serves

Plan-wide record: measurements (search benchmark, test counts), review notes, and anything that accumulates across steps. Newest entries at the bottom. Step status lives in [index.md](index.md); per-step evidence lives in each task file's execution record.

## Entries

- 2026-12-02: Plan written from [../../designs/memory-serves-rescue.md](../../designs/memory-serves-rescue.md). 13 steps. No implementation yet.
- 2026-12-02: Step 01 (server repo bootstrap) done. Engineer sonnet, reviewer sonnet, verdict clean, 1 review round. Engineer runlog #5, #6, #12-#18; reviewer runlog #19-#23 at c627e48 (1 passed, 850 skipped, ruff clean).
- 2026-12-02: Step 02 (matching) engineer run. memory-serves `bad2c85`. Server suite 196 passed, 847 skipped (runlog #48 in the server store). Felix harness crosscheck: 120,000 random cases, 0 mismatches (#42, #50). Speed smoke (informational): `matching.score`, one query vs 100,000 synthetic 40-char entries at 0.7: 0.15-0.55 s (target 1 s). `matching.subscore`, 100,000 two-word terms vs a 108-char query: 7.8 s (no target; note for step 07).
- 2026-12-02: Step 02 (matching) done. Engineer opus, reviewer opus, verdict clean, 1 review round. memory-serves `bad2c85`, `0b597a2`. Engineer runlog #27-#50 (server store), review fixes #54-#57; reviewer runlog #51-#53 at `bad2c85`. HEAD `0b597a2`: 196 passed, 847 skipped, ruff clean. Maintainer accepted the C3 below-min_score refinement.
