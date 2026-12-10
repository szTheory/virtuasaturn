---
phase: 36-original-guest-and-independent-oracle
plan: 01
subsystem: qualification
tags: [profile-8, indexed-sprite, priority, sh2-guest, headless, provenance]
requires:
  - 34 research gate (frozen indexed/priority rules)
  - 35 priority comparator (PRINA/PRISA)
provides:
  - original profile-8 indexed/priority assembly guest
  - two literal frames (PRINA=1 and PRINA=3) through the public C contract
  - 59-test headless selection
affects:
  - docs/qualification.md
tech-stack:
  added: []
  patterns:
    - original GNU-assembled SH-2 guest built by the existing fixture builder
    - bounded public-API C contract in <=4096-tick chunks
    - provenance manifest with repeat-build digest check
key-files:
  created:
    - tests/fixtures/original-indexed-game/program.s
    - tests/fixtures/original-indexed-game/manifest.json
    - tests/fixtures/original-indexed-game/expected.json
    - tests/original_indexed_game_contract.c
    - tests/original_indexed_game_runner.py
  modified:
    - scripts/build_sh2_kernels.py
    - CMakeLists.txt
    - scripts/check.py
    - tests/qualification_evidence_contract.py
    - docs/qualification.md
decisions:
  - The guest writes constants only; every expected pixel lives in the C contract and manifest with its rule.
  - Two frames at identical coordinates isolate PRINA=1 (sprite above) from PRINA=3 (NBG0 above, opaque black + transparent fall-through).
  - Measured regular ticks are pinned exactly (401408, 471816); the irregular partition may differ by chunk quantization.
metrics:
  duration: 00:58:00
  completed: 2026-12-10
status: complete
actuals:
  tokens: 23820
  tasks: 3
  commits: 3
  plan_head_before: cd034a999a0b15dee9222073a05941324fbaeb82
  plan_head_after: 264f36a
---

# Phase 36 Plan 01: Original guest and independent oracle Summary

An original, rights-clean profile-8 SH-2 assembly guest publishes two literal
indexed/priority frames through the public C contract in at most 4096-tick
chunks: frame 0 at `PRINA=1` (sprite above NBG0) and frame 1 at `PRINA=3` (NBG0
above, including opaque black and transparent fall-through), at identical
coordinates. The fixture carries provenance and assembles reproducibly; the
deliberate headless count moves 58 -> 59 with no product bound raised.

## Tasks

| Task | Name | Commit | Key files |
|------|------|--------|-----------|
| 1 | End-to-end profile-8 indexed/priority frame 0 | `5f4cac0` | program.s, contract.c, runner.py, builder, CMakeLists, check.py, count |
| 2 | Second literal priority frame, manifest and measured ticks | `ef9e0f9` | program.s, contract.c, runner.py, builder, manifest.json, expected.json |
| 3 | Phase 36 guest delta and the full headless gate | `264f36a` | docs/qualification.md, qualification_evidence_contract.py |

## What changed

- `tests/fixtures/original-indexed-game/program.s` — the original guest. It
  clears VDP2 VRAM, writes the pinned profile-8 tile+sprite tuple, CRAM[1]=opaque
  black, CRAM[2]=red, CRAM[3]=green, CRAM[17]=blue, character 0x100 word
  0x1203, PNT cell 16 and one 8x1 indexed sprite (bank 1, source
  0x1011/0x0000), then drives FBCR 1->2->3 twice. It writes constants only.
- `tests/original_indexed_game_contract.c` — public-API contract: load, advance
  in <=4096-tick chunks, capture both frames, hand-authored `authored_pixel`
  literal rows, 320x224/stride-640/frame_id checks, bit-15-clear publication,
  the two-frame relation, one JSON line with both digests, `priority` [1,3] and
  both observed ticks.
- `tests/original_indexed_game_runner.py` — bounded admission, independent
  literal arithmetic, capture validation, regular/irregular partition
  invariance and the negative controls (status, digest, pixel, priority,
  measurement, malformed JSON, timeout, output limit, crash).
- `scripts/build_sh2_kernels.py` — `--verify-original-indexed-game` with pinned
  tuple/recipe/measurements, twice-build ELF/raw digest equality, layout checks,
  typed rejection of a changed source/linker/identity/layout/measurement/recipe.
- `CMakeLists.txt`, `scripts/check.py`, `tests/qualification_evidence_contract.py`
  — fixture/test registration and the deliberate 58 -> 59 count.
- `docs/qualification.md` — the Phase 36 delta and measured gate.

## Verification evidence

- `ctest -R '^original_indexed_game_contract$'` passed.
- Frame 0 (`PRINA=1`) row 0 x=0..3 = 0x7c00, 0x001f, 0x7c00, 0x7c00; frame 1
  (`PRINA=3`) row 0 x=0..3 = 0x0000, 0x001f, 0x7c00, 0x03e0; x=8 and x=319 are
  0x0000; rows 1, 100, 223 are all 0x0000. The frames differ only at row 0 x=0
  and x=3.
- Regular ticks: first 401408, second 471816 (exact). Irregular partition
  produces identical frames.
- Fixture: 1612-byte image, SHA-256
  `3d820a65a098ec3dbdc4855a2b4cae6fe2f1c03f896d0ac1892306d8b1554991`, repeat
  build identical.
- `./scripts/check.sh --headless` passed 59 selected tests (build 1.12 s, CTest
  14.20 s); `original_indexed_game_contract` ran in 0.40 s.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Registry-listing harness cap raised 64 KiB -> 72 KiB**
- **Found during:** Task 3 full headless gate.
- **Issue:** The new CTest registration pushed the normalized `ctest` json-v1
  registry listing to 66,519 bytes, over the 65,536-byte harness assertion in
  `tests/qualification_evidence_contract.py`.
- **Fix:** Raised the listing cap to 73,728 bytes (still under the 128 KiB
  collector stream cap) with a comment. This is a test-harness content cap, not
  a product time/size/tick bound; no product bound changed.
- **Files modified:** `tests/qualification_evidence_contract.py`.
- **Commit:** `264f36a`.

**2. [Rule 3 - Blocking] Manifest and expected literals created in Task 1**
- **Found during:** Task 1.
- **Issue:** The task 1 automated verify builds the fixture through the builder,
  which loads and validates `manifest.json` and `expected.json`; those files were
  listed only under task 2.
- **Fix:** Created both files in task 1 with pinned static fields and a pending
  image identity / empty measurements; task 2 filled the measured ticks and
  concrete image identity in the same commit as the builder constant.
- **Files modified:** `tests/fixtures/original-indexed-game/manifest.json`,
  `tests/fixtures/original-indexed-game/expected.json`.
- **Commit:** `5f4cac0` (created), `ef9e0f9` (pinned).

No other deviations. No auth gates.

## Known Stubs

None.

## Threat Flags

None beyond the plan's threat model. The guest crosses only the public bus; the
contract observes only `vs_instance_load_direct`/`vs_instance_advance`/
`vs_instance_copy_video_frame`; the manifest and builder pin provenance,
identity and measurements.

## Residual risk

- The tick values are software-model observations quantized by the regular
  4096-tick boundaries, not hardware timing.
- The guest exercises only sprite-vs-NBG0 priority; sprite-vs-sprite and the
  PRISB-D deferral remain out of scope.
- The independent Python oracle and mutant ladder are plan 36-02 and Phase 37.

## Self-Check: PASSED

- All five created files exist.
- All three task commits (`5f4cac0`, `ef9e0f9`, `264f36a`) are ancestors of HEAD.
- `./scripts/check.sh --headless` passed 59 tests.
