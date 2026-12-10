---
phase: 37-proof-and-closure
disposed_at: 2026-12-10
review_path: .planning/phases/37-proof-and-closure/37-REVIEW.md
---

# Phase 37 review dispositions

Dispositions for the findings selected for the Phase 37 fix pass. No product
bound was raised, the native route is unchanged, and profiles 1-7 behavior is
untouched. The headless selection stays at 61 tests.

| Finding | Disposition | Record |
| ------- | ----------- | ------ |
| WR-01 canonical cache guard | Recorded as accepted debt | `docs/qualification.md` Phase 37 delta, Residuals (trigger: native authority) |
| WR-02 canonical sanitizer deadline | Recorded as measured risk | `docs/qualification.md` Phase 37 delta, Residuals (deadline unchanged) |
| IN-01 PPM digest read-back | Fixed | `scripts/indexed_frame_ppm.py` re-reads the written file; doc updated |
| IN-02 converter coverage | Accepted, not fixed | One-shot presentation tool; a converter contract would move the headless count 61 -> 62. Recorded in the qualification delta and below. |
| IN-03 output cap buffering | Fixed | `tests/indexed_mutant_contract.py` redirects child output to temp files and reads back bounded |
| IN-04 bookkeeping endpoint | Fixed | `docs/qualification.md` states the gate HEAD `eba2cf7` next to the numbers |
| IN-05 PRINA three-site row | Not selected for this fix pass | No defect; the row enforces the exact occurrence count and fails loudly on drift |
| IN-06 raw-word surface coverage | Not selected for this fix pass | Coverage-granularity note; existing assertions still catch the behavior |
| IN-07 input-confinement wording | Fixed | `docs/qualification.md` now states output-only confinement and the capture handling |
| IN-08 sanitizer load contention | Not selected for this fix pass | Pre-existing known condition, recorded in the Phase 36/37 sanitizer retry evidence |

## IN-02 detail

`scripts/indexed_frame_ppm.py` is a build-local presentation converter, not a
correctness owner. The pinned RGB555-to-RGB24 rule it re-implements is
independently asserted by `tests/frame_artifact_contract.c` through
`headless_frame_artifact`. Adding a dedicated converter contract would add a
62nd headless test and its own CMake registration, count invariant, lock-group
and identity updates; that scope was not taken in this pass. The converter is
recorded in the qualification delta as a one-shot tool with no automated
coverage.
