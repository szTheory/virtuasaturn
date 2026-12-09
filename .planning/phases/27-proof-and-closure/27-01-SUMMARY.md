---
phase: 27-proof-and-closure
plan: "01"
subsystem: emulation-core
tags: [sega-saturn, sh2, scu, interrupts, synthetic-raster, assembly-fixture, public-api, c17, cmake]

requires:
  - phase: 24-raster-and-scu-registers
    provides: synthetic raster phase, HBlank/VBlank anchors, IMS/IST and Timer 0
  - phase: 25-acceptance-and-frame
    provides: production source selection, delivery, stacked SR/PC and RTE
  - phase: 26-wake-and-terminal-policy
    provides: frame-scoped SLEEP wake and disjoint tick/instruction/sleep accounting

provides:
  - tests/fixtures/profile6-interrupt/program.s — original two-frame GNU-assembled guest
  - tests/fixtures/profile6-interrupt/expected.json — pinned layout, 17 words, work and fragment
  - tests/fixtures/profile6-interrupt/README.md — provenance and counter derivation
  - tests/profile6_interrupt_contract.c — public-API contract in <=4096-tick chunks
  - scripts/build_sh2_kernels.py:--verify-profile6-interrupt — guest builder mode
  - CMakeLists.txt:profile6_interrupt_contract + profile6_interrupt_guest CTest

affects: [27-02 compiled-C and installed observation, 27-04 headless count literals]

actuals:
  tokens: 13253
  tasks: 3
  commits: 3
  plan_head_before: c66bd432ed90d3976a904e367025af699e979700
  plan_head_after: e99731a452653e53175a154411085f5a02db1e28

tech-stack:
  added: []
  patterns:
    - Public-API contract over a raw fixture image; no src/*.c textual include
    - Builder-owned fixture admission with pinned sh-elf toolchain and double-build reproducibility
    - Contract executable admission mirrors the public-runner path admission
    - Result-block word order shared by the contract, expected.json and the builder

key-files:
  created:
    - tests/fixtures/profile6-interrupt/program.s
    - tests/fixtures/profile6-interrupt/expected.json
    - tests/fixtures/profile6-interrupt/README.md
    - tests/profile6_interrupt_contract.c
  modified:
    - scripts/build_sh2_kernels.py
    - CMakeLists.txt

key-decisions:
  - "The result block is 17 words: HBlank count, VBlank-OUT count, Timer 0 count, completion marker, done word, Timer marker, HBlank marker, error marker, then nine reserved words."
  - "The tick-0 VBlank-OUT is raised but dropped by the staged IMS write, so raised[VBlank-OUT] is 3 while accepted[VBlank-OUT] is 2; both are pinned rather than forced to parity."
  - "Timer 0 is accepted at tick 103178, not 103169: the HBlank handler runs at SR level 13 and masks Timer 0 (level 12) until its RTE restores SR 0. The fragment N = 103186 is derived from the actual handler instructions, not guessed."
  - "The contract's 807936-tick loop bound is a harness run length (three frames), not an API cap; the two-frame guest stops earlier under WAITING_FOR_INTERRUPT at 538646 ticks."
  - "The contract uses only the public header and links virtuasaturn; the builder admits only build/headless(-sanitize)/profile6_interrupt_contract."

requirements-completed: [GAME-01]

coverage:
  - id: D1
    description: "An original GNU-assembled profile-6 guest sleeps, wakes per frame, counts 526 HBlanks, marks line 100 with Timer 0 and completes with literal counters through the public API in <=4096-tick chunks"
    requirement: GAME-01
    verification:
      - kind: integration
        ref: "ctest --test-dir build/headless -R '^profile6_interrupt_guest$' --output-on-failure --no-tests=error"
        status: pass
    human_judgment: false
  - id: D2
    description: "A sub-200000-tick public-runner fragment observes the Timer 0 mark at N = 103186 with memory words [101, 0, 1, 0]"
    requirement: GAME-01
    verification:
      - kind: integration
        ref: "scripts/build_sh2_kernels.py --verify-profile6-interrupt --public-runner ... --contract ..."
        status: pass
    human_judgment: false
  - id: D3
    description: "The builder assembles the guest with the pinned toolchain, verifies elf32-sh/sh2/entry/sections/symbols, reproduces the image byte-identically and runs the contract"
    requirement: GAME-01
    verification:
      - kind: integration
        ref: "build/headless/profile6-interrupt/profile6-interrupt.json (reproducibility_divergence: 0)"
        status: pass
    human_judgment: false

duration: 18min
completed: 2026-12-09
status: complete
---

# Phase 27 Plan 01: Original Assembly Interrupt Guest Summary

**An original GNU-assembled profile-6 guest now sleeps, wakes on HBlank, counts 526 HBlanks, marks line 100 with Timer 0 and completes with literal counters through a public-API C contract in <=4096-tick chunks, with a sub-200000-tick runner fragment observing the Timer 0 mark.**

## Performance

- **Duration:** ~18 min
- **Started:** 2026-12-09T12:56:40Z
- **Completed:** 2026-12-09T13:15Z (approx.)
- **Tasks:** 3
- **Files modified:** 6

## Accomplishments

- Authored the original, rights-cleared `tests/fixtures/profile6-interrupt/program.s`: image base `0x06004000`, VBR `0x06004100`, result block `0x06020000`, stack `0x06100000`; IMS `0x0000BFF1`, `T0C = 101`, `T1MD = 1`, and a SLEEP loop.
- The guest completes two synthetic frames with literal counters: 526 HBlanks, 2 VBlank-OUT (the second sets the done word), and 2 Timer 0 events that mark line 100. A VBlank-IN defence handler writes an error marker that never runs because IMS masks it.
- Added the public-API contract `tests/profile6_interrupt_contract.c`, which loads the raw image, calls `vs_instance_advance` in exactly 4096-tick chunks, refuses any `VS_LIMIT_EXCEEDED`, and prints one JSON line with the 17 result words, the work query and the CPU state.
- Added `--verify-profile6-interrupt` to `scripts/build_sh2_kernels.py`, a sibling of the profile-6 proof mode: pinned-toolchain admission, assemble/link/objcopy, `elf32-sh`/`sh2`/entry/section/symbol and vector checks against `expected.json`, a double build with zero digest divergence, contract execution, and the public-runner fragment.
- Registered `profile6_interrupt_contract` and the `profile6_interrupt_guest` CTest; the targeted gate passes (`profile6_contract`, `scu_raster_contract`, `profile6_interrupt_guest`).

## Task Commits

Each task was committed atomically:

1. **Task 1: Original assembly wake-marker guest, public contract and builder admission** - `4b45f4d` (feat)
2. **Task 2: Full two-frame guest, literal counters, Timer 0 mark and runner fragment** - `1ca3956` (feat)
3. **Task 3: Register profile6_interrupt_contract and profile6_interrupt_guest in CMake** - `e99731a` (test)

**Plan metadata:** the docs commit that records this SUMMARY, STATE.md and ROADMAP.md.

## Files Created/Modified

- `tests/fixtures/profile6-interrupt/program.s` - original two-frame assembly guest
- `tests/fixtures/profile6-interrupt/expected.json` - pinned layout, 17 result words, final CPU, work counters and runner fragment
- `tests/fixtures/profile6-interrupt/README.md` - provenance, register-window writes, counter derivation and evidence boundary
- `tests/profile6_interrupt_contract.c` - public-API C contract executable
- `scripts/build_sh2_kernels.py` - `--verify-profile6-interrupt` mode, contract admission and validators
- `CMakeLists.txt` - `profile6_interrupt_contract` target and `profile6_interrupt_guest` CTest

## Decisions Made

- **Result-block layout.** Words 0-7 are HBlank count, VBlank-OUT count, Timer 0 count, completion marker, done word, Timer marker, HBlank marker and error marker; words 8-16 are reserved zeros. The contract, `expected.json` and the builder share this order.
- **Raised vs accepted VBlank-OUT.** The tick-0 VBlank-OUT is raised while IMS still masks it and is dropped by the staged IMS commit; `raised[VBlank-OUT] = 3` and `accepted[VBlank-OUT] = 2` are pinned as observed rather than forced to equality.
- **Timer 0 fragment timing.** The HBlank at tick 103168 is accepted first and Timer 0 remains pending, but the HBlank handler runs at SR level 13, so Timer 0 (level 12) is ineligible until RTE restores SR 0. Timer 0 is accepted at tick 103178; its marker store is the seventh handler instruction at tick 103185; the fragment is `--ticks 103186`.
- **Run length is not a cap.** The contract's 807936-tick loop bound is a harness run length of three frames; the two-frame guest stops earlier under the existing `WAITING_FOR_INTERRUPT` reason at 538646 ticks.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Vector-entry offset used the absolute vector number**
- **Found during:** Task 1 (first builder run)
- **Issue:** `__vector_base` is the table start for vector `0x40`, but the check computed `vector_base + 4 * vector`, reading offset `0x300` instead of `0x200` and failing `profile6_interrupt_vector_link_mismatch`.
- **Fix:** Compute `vector_base + 4 * (vector - 0x40)` and document the table base.
- **Files modified:** `scripts/build_sh2_kernels.py`
- **Verification:** the builder passes and the vector words match the handler symbols.
- **Committed in:** `4b45f4d`

**2. [Rule 1 - Bug] Expected hex words were compared with their `0x` prefix**
- **Found during:** Task 1 (first contract comparison)
- **Issue:** `expected.json` stores `"0x48424c4b"`, while the contract prints `"48424c4b"`; the direct string comparison failed.
- **Fix:** Normalize expected values with `format(profile6_hex(value), "08x")` before comparison.
- **Files modified:** `scripts/build_sh2_kernels.py`
- **Verification:** the builder passes with the pinned HBlank marker.
- **Committed in:** `4b45f4d`

**3. [Plan assumption corrected] Timer 0 is not accepted on the tick after the HBlank tick**
- **Found during:** Task 2 (runner fragment derivation)
- **Issue:** The plan's research sketch said Timer 0 "remains pending one extra tick" and the handler's marker store runs one tick later. The model instead enters the HBlank handler at SR level 13, which masks Timer 0 (level 12) until the handler's RTE restores SR 0.
- **Fix:** Derive N from the actual model and handler instructions: Timer 0 accepted at 103178, marker store at 103185, fragment `--ticks 103186`. No production code changed; the pinned values come from the public runner and the model.
- **Files modified:** `tests/fixtures/profile6-interrupt/expected.json`, `tests/fixtures/profile6-interrupt/README.md`
- **Verification:** `virtuasaturn-sh2-run --ticks 103186 --memory 0x06020000:16` returns `00000065000000000000000100000000`, matching `expected.json`.
- **Committed in:** `1ca3956`

---

**Total deviations:** 3 (2 auto-fixed bugs, 1 plan assumption corrected by model evidence).
**Impact on plan:** No production semantics, bound or profile changed; the guest, contract and builder meet GAME-01.

## Issues Encountered

- The full `./scripts/check.sh --headless` run reports `registry_unclassified` because `profile6_interrupt_guest` is registered but `scripts/check.py` `REQUIRED`/`HEADLESS` and the `tests/qualification_evidence_contract.py` count literal are deliberately owned by plan 27-04 (this plan's Task 3 explicitly says not to edit them). The targeted gate for this plan passes. Plan 27-04 must add `profile6_interrupt_guest` (and `profile6_mutant_contract`) to the headless literals and update the count to 46.
- No other problems.

## Known Stubs

None. The guest, contract, builder mode and CTest are fully wired; the compiled-C guest and installed observation are intentionally 27-02 work.

## Threat Flags

None beyond the plan's threat register. T-27-01 is mitigated by the contract's regular-file/even-size/65536-byte image bound, the 4096-tick per-call cap and the deterministic total; T-27-06 is mitigated by the double-build digest comparison, the elf/section/symbol/vector checks and the contract-path admission; T-27-SC is vacuous (no package or dependency added).

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- GAME-01's assembly guest, public contract, builder mode and CTest are in place and green in the targeted headless selection.
- Plan 27-02 can add the additive compiled-C guest and the installed `--profile6-interrupt-state` observation against this fixture's 526/2/2 counters.
- Plan 27-04 must update `scripts/check.py` and `tests/qualification_evidence_contract.py` so the full headless gate recognizes the new CTest and reports the deliberate count of 46.

---
*Phase: 27-proof-and-closure*
*Completed: 2026-12-09*

## Self-Check: PASSED
