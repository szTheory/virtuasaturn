---
phase: 27-proof-and-closure
plan: "03"
subsystem: emulation-core
tags: [sega-saturn, sh2, scu, interrupts, mutation-testing, sensitivity, c17, cmake]

requires:
  - phase: 27-proof-and-closure
    provides: original assembly guest and public C contract (27-01)
  - phase: 27-proof-and-closure
    provides: compiled-C oracle, installed observation and named source policy (27-02)
  - phase: 24-raster-and-scu-registers
    provides: synthetic raster anchors, IMS/IST and Timer 0
  - phase: 25-acceptance-and-frame
    provides: production source selection, delivery and stacked SR/PC frame
  - phase: 26-wake-and-terminal-policy
    provides: frame-scoped SLEEP wake and the simultaneous-source rule

provides:
  - tests/profile6_mutant_contract.py — copy-tree twelve-mutant sensitivity harness
  - CMakeLists.txt — profile6_mutant_contract CTest with the sanitizer argument

affects: [27-04 headless count 44 -> 46, gate literals and docs closure]

actuals:
  tokens: 3322
  tasks: 2
  commits: 2
  plan_head_before: 3a508ef0695af1a8b18cbc29369d28d6717da022
  plan_head_after: e58d0df3fe949868e8f3726a703640564b4a3223

tech-stack:
  added: []
  patterns:
    - Copy-tree mutation over a textual-include white-box contract; the real src/*.c is never compiled in place
    - Anchor occurrence count checked before a single literal replacement; a compile failure is never counted as a passing mutant
    - Owning CHECK expression matched from the bounded contract diagnostic
    - Measured CTest TIMEOUT at 3x the slowest recorded full serial harness run, rounded up to 5 s

key-files:
  created:
    - tests/profile6_mutant_contract.py
  modified:
    - CMakeLists.txt

key-decisions:
  - "The scratch tree mirrors the repository's ../src/ layout so the copied contract's textual includes and each copied translation unit's quoted includes resolve to the copy; the real sources are only read."
  - "Row 4 keeps the sh2_is_interrupt_inhibit_form call live and forces both ternary branches to 0, avoiding -Wunused-function under -Werror; control-flow forms return through sh2_latch_delayed_branch, so the first owning assertion is the inhibit-flag hold in the eight-form sub-block."
  - "Row 6 reads the later term through a never-true comparison (later == 2) instead of deleting it; the literal plan replacement trips -Wunused-but-set-variable under -Werror, and the mutant still drops the frame-scoped wake term."
  - "Row 11 reverses only the loop header of the unique three-line select_source anchor (i = 3U; i < 4U; --i), leaving the level at 15 - i, so Timer 0 is selected before HBlank-IN."
  - "TIMEOUT 30 s is 3x the slowest recorded full serial harness wall time (9.9 s sanitized, 4.4 s plain), rounded up to a multiple of 5 s."

requirements-completed: [QUAL-02]

coverage:
  - id: D1
    description: "Each of the twelve named mutants patches one source anchor in a copied tree, recompiles scu_raster_contract under -Werror, and fails its owning assertion; the unpatched baseline passes and demonstrates HBlank accepted while Timer 0 remains pending"
    requirement: QUAL-02
    verification:
      - kind: integration
        ref: "ctest --test-dir build/headless -R '^profile6_mutant_contract$' --output-on-failure --no-tests=error"
        status: pass
      - kind: integration
        ref: "python3 -B tests/profile6_mutant_contract.py --work-dir build/headless --compiler /usr/bin/cc"
        status: pass
    human_judgment: false

duration: 10min
completed: 2026-12-09
status: complete
---

# Phase 27 Plan 03: Twelve-Mutant Sensitivity Harness Summary

**A copy-tree harness now recompiles the white-box profile-6 contract twelve times, and every named mutant (vector, mask, inhibit, Timer 0, wake, IST clear, HBlank count, ordering, acceptance) fails its owning assertion while the unpatched baseline passes.**

## Performance

- **Duration:** ~10 min
- **Started:** 2026-12-09T13:16Z (approx.)
- **Completed:** 2026-12-09T13:25Z (approx.)
- **Tasks:** 2
- **Files modified:** 2

## Accomplishments

- Authored `tests/profile6_mutant_contract.py`, modeled on `tests/illegal_slot_mutation_contract.py`: it confines the work dir under `build/`, checks the headless cache, and copies `tests/scu_raster_contract.c`, the five production sources (`src/core.c`, `src/scu.c`, `src/sh2.c`, `src/sh2_decode.c`, `src/scsp.c`), their four private headers and `include/` into a fresh scratch tree per mutant. The real `src/*.c` is never compiled in place.
- The unpatched baseline compiles with `-std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -I <scratch>/include`, exits 0 and prints `scu_raster_contract: ok`; its `scu_accounting_ist_case` demonstrates HBlank accepted while Timer 0 remains pending.
- All twelve mutants fail their owning assertion after a clean `-Werror` compile: wrong_vector and inverted_mask fail the accept-delivery vector check; accept_in_slot and missing_inhibit fail the inhibit-hold checks; t0c_off_by_one fails the literal first tick; no_wake fails the frame-scoped wake predicate; no_ist_clear and clear_only_on_mask_change fail the IST-clear check; wrong_hblank_count fails the 263-HBlank raster count; clear_all_ist_bits fails simultaneous-source survival; masked_event_dropped fails the masked-IST maintenance; same_tick_order_reversed fails the all-four-pending fixed order.
- Registered `profile6_mutant_contract` in `CMakeLists.txt` with the `VS_ENABLE_SANITIZERS`-gated `--sanitize` argument, `--work-dir ${CMAKE_CURRENT_BINARY_DIR}`, `/usr/bin/cc`, `RESOURCE_LOCK vs_build_tree` and a measured `TIMEOUT 30`.
- Both targeted runs pass: plain 4.35 s and sanitizer 9.40 s (1/1 each); `ctest -N` lists exactly one `profile6_mutant_contract`.

## Task Commits

Each task was committed atomically:

1. **Task 1: Copy-tree twelve-mutant harness** - `f18b711` (feat)
2. **Task 2: Register the mutant ladder CTest** - `e58d0df` (feat)

**Plan metadata:** the docs commit that records this SUMMARY, STATE.md and ROADMAP.md.

## Files Created/Modified

- `tests/profile6_mutant_contract.py` - confined copy-tree harness with the twelve (name, file, anchor, replacement, occurrence, owning assertion) rows
- `CMakeLists.txt` - `profile6_mutant_contract` CTest, sanitizer argument preamble, `TIMEOUT 30`, `RESOURCE_LOCK vs_build_tree`

## Decisions Made

- **Copy-tree layout.** The scratch tree mirrors `tests/` + `src/` + `include/`, so the copied contract's `#include "../src/*.c"` and each copied translation unit's quoted `#include "*.h"` resolve inside the copy. Each mutant gets a fresh copy; the real sources are read-only inputs.
- **Row 4 stays compile-clean.** The mutation keeps `sh2_is_interrupt_inhibit_form` called and forces both ternary branches to `UINT32_C(0)`, so `-Wunused-function` cannot fire. Control-flow forms (BRA/BSR/JSR/RTE) return through `sh2_latch_delayed_branch` and are unaffected, so the first owning failure is `cpu->interrupt_inhibit_next == UINT32_C(1)` in the eight-form sub-block of `scu_inhibit_slot_case`.
- **Row 6 keeps `later` read.** See the deviation below.
- **Row 11 reverses only the loop header.** The three-line `vs_scu_select_source` anchor is unique; `i = 3U; i < 4U; --i` scans Timer 0 (i=3) first while the level stays `15 - i`.
- **Measured TIMEOUT.** Full serial harness wall time: 4.4 s plain and 9.9 s sanitized. 3x the slowest (29.7 s) rounds up to 30 s, above the 10 s floor; no existing bound was raised.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Row 6's literal replacement does not compile under -Werror**
- **Found during:** Task 1
- **Issue:** The plan's literal `if (pending || later) return level;` -> `if (pending) return level;` leaves `later` set but unused, which `/usr/bin/cc` rejects as `-Werror,-Wunused-but-set-variable` in `src/scu.c`. The plan also requires every mutant to compile cleanly under `-Werror` before its run failure is accepted.
- **Fix:** Mutate to `if (pending || later == 2) return level;`. The term is always false, so the frame-scoped `later` contribution is dropped (the mutant's intent) while `later` stays read (the compile contract).
- **Files modified:** `tests/profile6_mutant_contract.py` (mutant row only)
- **Commit:** `f18b711`

**2. [Rule 1 - Bug] Row 4's owning assertion is the inhibit-hold check, not the pc check**
- **Found during:** Task 1
- **Issue:** The plan suggested `cpu->pc == SCU_INH + UINT32_C(6)` as the owning failure. Control-flow forms return through `sh2_latch_delayed_branch`, so the common-tail ternary the mutation edits does not affect the BRA sub-block; the first failure is instead `cpu->interrupt_inhibit_next == UINT32_C(1)` in the eight-form sub-block (LDC/STC/LDS/STS).
- **Fix:** The harness requires the actual owning CHECK expression, which is still inside `scu_inhibit_slot_case`; the mutant still fails the inhibit contract.
- **Files modified:** `tests/profile6_mutant_contract.py` (mutant row only)
- **Commit:** `f18b711`

## Issues Encountered

- The full `./scripts/check.sh --headless` gate is red with `failure: registry_unclassified`. This is the known 27-04-owned gap: `profile6_interrupt_guest` (27-01) and the new `profile6_mutant_contract` are not yet in `scripts/check.py`'s expected name set or the qualification count literal. This plan deliberately did not touch the headless count or `scripts/check.py`; 27-04 owns the 44 -> 46 update. The targeted `profile6_mutant_contract` selection passes 1/1 in both plain and sanitizer trees.
- No other problems.

## Known Stubs

None. The harness, its CTest registration and the baseline are fully wired; all twelve mutants are exercised on every run.

## Threat Flags

None beyond the plan's threat register. T-27-04 is mitigated by confined build paths with symlink/file guards, `/usr/bin/cc` enforcement, process-group/timeout/output caps, copied (never in-place) sources, the anchor occurrence count check, and a compile failure never counting as a passing mutant. T-27-SC is vacuous (no package or dependency added).

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- QUAL-02 is complete: the twelve-mutant ladder is a registered green CTest and the simultaneous-source rule is demonstrated by the unpatched baseline.
- Plan 27-04 must add `profile6_interrupt_guest` and `profile6_mutant_contract` to `scripts/check.py`/`tests/qualification_evidence_contract.py` and update the deliberate headless count to 46; it also owns the five-guest throughput comparison and the W4 binding.
- No source semantics, profiles 1-5 or existing test bound changed; only the new harness and its registration were added.

---
*Phase: 27-proof-and-closure*
*Completed: 2026-12-09*

## Self-Check: PASSED
