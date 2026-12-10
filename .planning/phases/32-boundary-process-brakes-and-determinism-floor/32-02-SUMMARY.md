---
phase: 32-boundary-process-brakes-and-determinism-floor
plan: 02
subsystem: determinism-floor-and-fault-history
tags: [determinism, two-process-replay, mutation-twin, no-mutable-globals, partition-invariance, time-model, fault-history, harness-gate]

# Dependency graph
requires: [32-01]
provides:
  - tests/determinism_replay.py (two-process frame/PCM/CPU/interrupt digest replay with a one-byte mutation twin)
  - tests/core_determinism_lint.py (archive no-mutable-globals and core host-symbol lint)
  - tests/fault_history_contract.c and the vs_fault_stage/vs_fault_event/vs_fault_history public contract
  - tests/original_tile_game_contract.c irregular-partition mode and the runner cross-partition equality check
  - VS_TIME_MODEL_VERSION plus the per-profile tick-to-frame table in docs/api-contract.md
  - tests/profile6_mutant_contract.py compile-failure control and the gated launch_guard_self_test
affects: [phase-33, phase-37, v1.7-closure]

actuals:
  tokens: 12771
  tasks: 3
  commits: 3
plan_head_before: e0120c23021f5feb483e2aaee39788e7e4d247f5
plan_head_after: da4ecbc05d7f8fb11be5a6d13a50910b5069876b

tech-stack:
  added: []
  patterns:
    - "Two fresh OS processes must produce byte-identical stdout before any digest is trusted"
    - "A one-byte mutation twin is rejected by the same digest comparison that accepts the replay"
    - "The core archive is linted for writable data symbols; the six deterministic sources for host facilities"
    - "The tile contract runs under regular and irregular chunk cycles with identical observations"
    - "Every graphics, raster and audio profile record ends with time_model_version"
    - "The fault ring is a fixed eight-entry, oldest-overwritten, numeric-only copy with no allocation"

key-files:
  created:
    - tests/determinism_replay.py
    - tests/core_determinism_lint.py
    - tests/fault_history_contract.c
  modified:
    - CMakeLists.txt
    - scripts/check.py
    - tests/qualification_evidence_contract.py
    - tests/original_tile_game_contract.c
    - tests/original_tile_game_runner.py
    - tests/profile_contract.c
    - tests/profile6_mutant_contract.py
    - tests/scu_raster_contract.c
    - tests/tracer_record.py
    - tests/execution_overflow.c
    - include/virtuasaturn/core.h
    - src/core.c
    - src/headless.c
    - docs/api-contract.md
    - docs/qualification.md

key-decisions:
  - "The plan's two-byte 0xaffe loop image is written literally; it branches forward and faults DATA_RANGE at tick 2, so the replay exercises a short deterministic fault path rather than a long loop. The two-process equality claim is unaffected."
  - "The registry content sanity bound moves 60000 -> 65536 so the four mandated tests fit while staying at half the 128 KiB collector stream cap; no runtime or product resource bound changed."
  - "execution_overflow.c whole-instance snapshots now include the new fault ring fields, because the ring is part of the production instance struct."
  - "The tracer exact-key set gains fault_history; the --interaction schema-2 record and tests/interaction_record.py are unchanged."
  - "The fault ring is reset in clear_execution_state, covering both reset and load."

metrics:
  duration: "~30 min"
  completed: 2026-12-09
  tasks: 3
  files_changed: 18
status: complete
---

# Phase 32 Plan 02: Determinism floor and fault history Summary

Landed a two-process digest replay with a one-byte mutation twin, a
no-mutable-globals lint, tile partition invariance, a versioned time model, a
bounded fault stage/event ring, and gated harness self-tests, with the full
headless gate passing 55 tests and no graphics behavior change.

## What changed

- **Two-process replay.** `tests/determinism_replay.py` runs the tile, audio and
  interrupt public contracts twice in fresh processes, requires byte-identical
  stdout, compares frame/PCM/CPU/interrupt digests, and rejects a twin built by
  flipping one byte of the frame digest. Registered as `determinism_replay`
  (TIMEOUT 60, `RESOURCE_LOCK vs_build_tree`).
- **No-mutable-globals lint.** `tests/core_determinism_lint.py` runs
  `nm -S --defined-only` on the core archive and fails on `b`/`B`/`d`/`D`, then
  scans exactly the six core sources for host clock/entropy/thread/atomic/float
  tokens and includes. `src/headless.c` and `src/sh2_run.c` are excluded.
- **Partition invariance.** `tests/original_tile_game_contract.c` gained
  `--partition regular|irregular`; the regular path keeps 4096-tick chunks and
  the irregular path cycles 1/17/211/997/4096. The runner now runs both and
  requires identical `frames`, `scroll` and `vblank_in`.
- **Versioned time model.** `VS_TIME_MODEL_VERSION` is 1 and the graphics,
  raster and audio profile records carry `time_model_version`. The per-profile
  tick-to-frame table is published in `docs/api-contract.md`.
- **Fault history.** `vs_fault_stage`, `VS_FAULT_EVENT_RING_CAPACITY`,
  `vs_fault_event`, `vs_fault_history` and `vs_instance_fault_history_get` are
  public. `record_fault` appends one numeric event with a kind-derived stage;
  the ring is fixed at eight, oldest-overwritten, reset on load/reset, and the
  getter copies in order with no allocation and preserves caller storage on
  refusal.
- **Headless records.** The diagnostic and tracer JSON print a `fault_history`
  array; the tracer exact-key validator was updated. The `--interaction`
  schema-2 record is untouched.
- **Gated harness self-tests.** `tests/fault_history_contract.c` and the
  white-box ring-overwrite case were added; `tests/profile6_mutant_contract.py`
  gained the compile-failure control; `launch_guard_self_test` now runs the
  scan and its file checks in the headless selection.

## Tasks and commits

| Task | Name | Commit |
|---|---|---|
| 1 | Add the two-process determinism replay with a one-byte mutation twin | `8d52ea4` |
| 2 | Add the no-mutable-globals lint, irregular tile partition and versioned time units | `f14ea98` |
| 3 | Add the fault stage/event ring and gate the harness self-tests | `da4ecbc` |

## Verification evidence

- `./scripts/check.sh --headless` -> `pass`, 55 tests, non-canonical record
  `build/headless/headless-evidence.json`; 7 native tests not run by name.
- Task 1: `determinism_replay` passes in 0.21 s and prints the frame, PCM, CPU
  and interrupt digests plus `mutation twin rejected`.
- Task 2: `core_determinism_lint`, `original_tile_game_contract` and
  `profile_contract` pass; direct regular and irregular tile runs are
  byte-identical; the archive reports zero `b`/`B`/`d`/`D` symbols.
- Task 3: `fault_history_contract`, `profile6_mutant_contract`,
  `launch_guard_self_test`, `headless_diagnostic_record`,
  `headless_tracer_record`, `scu_raster_contract` and `execution_overflow` pass.
- Tile frame digests: `5cc9fc25af3261d230226ba3e3ea97e774abb5f9624e7592c8b18a8604b212a0`
  and `4c18eb5ba2a384b51cc0ea38299cf7df8750f149dafadd8d3f2f88ac1a6eb57f`.
- Profiles 1-7 preservation is covered by the unchanged digest/contract tests
  in the same headless gate.
- No time, size or tick bound in the product was raised; each new test carries
  its own CTest timeout.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking issue] Whole-instance snapshot test broke on the new ring fields**
- **Found during:** Task 3 (full gate)
- **Issue:** `tests/execution_overflow.c` textual-includes `src/core.c` and
  `memcmp`s the entire `vs_instance`. The new `fault_events` and
  `fault_event_count` fields made the pre-fault snapshot differ after the ring
  appended its first event.
- **Fix:** The snapshot now also records the single expected event at the tick
  the fault occurred; no behavior assertion was weakened.
- **Files modified:** `tests/execution_overflow.c`
- **Commit:** `da4ecbc`

**2. [Rule 3 - Blocking issue] Registry content sanity bound overflowed**
- **Found during:** Task 3 (full gate)
- **Issue:** `qualification_evidence_contract` asserts the normalized unfiltered
  registry listing is at most 60000 bytes. The four mandated Phase 32 tests grew
  it to 62263 bytes.
- **Fix:** Raised the test-internal listing bound to 65536 (half the 128 KiB
  collector stream cap). This is not one of the named product resource bounds
  (300 s headless, 58 s canonical, 200,000-tick caps, 262,144 B installed cap);
  no runtime, tick or installed-size limit changed.
- **Files modified:** `tests/qualification_evidence_contract.py`
- **Commit:** `da4ecbc`

## Known Stubs

None.

## Residual risk

- All evidence is headless and non-canonical; native/AppKit, Saturn hardware
  timing, retail/firmware/disc boot, other hosts and other host loads remain
  unobserved.
- The `0xaffe` interrupt image is deterministic but faults DATA_RANGE at tick 2
  (it is a forward branch, not a self-loop), so the replay covers a short fault
  path rather than a long-running CPU/interrupt workload.
- The fault ring is bounded to eight events; longer fault sequences keep only
  the newest eight by design.

## Self-Check: PASSED

- `tests/determinism_replay.py`, `tests/core_determinism_lint.py`,
  `tests/fault_history_contract.c`, the core/headless changes, the docs and the
  test registrations all exist and are committed.
- Commits `8d52ea4`, `f14ea98`, `da4ecbc` are ancestors of HEAD.
- The full `./scripts/check.sh --headless` gate passed 55 tests after the three
  task commits.
