---
phase: 27-proof-and-closure
plan: "02"
subsystem: emulation-core
tags: [sega-saturn, sh2, scu, interrupts, public-api, compiled-c, installed-consumer, c17, cmake]

requires:
  - phase: 27-proof-and-closure
    provides: original assembly interrupt guest, public contract and builder mode (27-01)
  - phase: 25-acceptance-and-frame
    provides: production source selection and stacked SR/PC frame
  - phase: 26-wake-and-terminal-policy
    provides: frame-scoped SLEEP wake and disjoint tick/sleep accounting

provides:
  - include/virtuasaturn/core.h — vs_interrupt_source_policy enum and vs_raster_profile_info.source_policy
  - src/core.c — vs_raster_profile_get sets source_policy for profile 6 only
  - tests/kernels/profile6_interrupt.c — additive compiled-C guest oracle
  - scripts/build_sh2_kernels.py — build_compiled_guest() and counter cross-check
  - tests/installed/consumer.c — --profile6-interrupt-state observation
  - tests/installed_consumer.py — closed-record validation and harness-computed identities

affects: [27-04 headless count and gate literals, docs qualification identity citation]

actuals:
  tokens: 6735
  tasks: 3
  commits: 3
  plan_head_before: ff486d623cf469e8372c3a504153705d0154fbe7
  plan_head_after: 65e79d819dbc7219349f51b2fb2ba523f3034a47

tech-stack:
  added: []
  patterns:
    - Named public policy enum/field asserted through both a white-box and a public-API contract
    - Additive compiled-C oracle cross-checked against the required assembly counters
    - Additive status recorded in the builder report so a toolchain limitation never fails the required proof
    - Installed observation publishes a second closed record under the same harness-computed package identities

key-files:
  created:
    - tests/kernels/profile6_interrupt.c
  modified:
    - include/virtuasaturn/core.h
    - src/core.c
    - tests/scu_raster_contract.c
    - tests/profile6_contract.c
    - scripts/build_sh2_kernels.py
    - tests/installed/consumer.c
    - tests/installed_consumer.py

key-decisions:
  - "The public source policy is a single enum value VS_INTERRUPT_SOURCE_POLICY_HIGHEST_LEVEL_FIXED_ORDER = 0, set only for profile 6; no second value, stop reason or status is added."
  - "The compiled-C guest is linked with crt0.S/libgcc.a and bounded by the 65,536 B direct-load cap, not the 4,096 B kernel-proof cap; a build/run failure records skipped-additive while a counter mismatch fails."
  - "The installed interrupt guest points vectors 0x40/0x41/0x43 at a benign RTE so an accepted Timer 0 cannot perturb the HBlank counter; sleep_ticks is derived as 768 - (13 + 1) = 754."
  - "The existing profile6_state record and its expected function are untouched; the new record binds the same harness-computed header/archive hashes, which changed with API-01."

requirements-completed: [API-01, QUAL-01]

coverage:
  - id: D1
    description: "The public header names the interrupt source policy and vs_raster_profile_get sets it for profile 6 only, asserted by scu_raster_contract and profile6_contract"
    requirement: API-01
    verification:
      - kind: integration
        ref: "ctest --test-dir build/headless -R '^(scu_raster_contract|profile6_contract)$' --output-on-failure --no-tests=error"
        status: pass
    human_judgment: false
  - id: D2
    description: "An additive compiled-C guest produces the same HBlank/VBlank-OUT/Timer counters (526/2/2) as the assembly guest with a distinct completion marker"
    requirement: QUAL-01
    verification:
      - kind: integration
        ref: "scripts/build_sh2_kernels.py --verify-profile6-interrupt (report additive.status=pass) and ctest -R '^profile6_interrupt_guest$'"
        status: pass
    human_judgment: false
  - id: D3
    description: "The installed --no-native consumer observes one HBlank wake through the installed header and re-records the bound header/archive identities while profile6_state stays byte-identical"
    requirement: QUAL-01
    verification:
      - kind: integration
        ref: "python3 -B tests/installed_consumer.py ... --no-native (installed-headless.json carries profile6_interrupt_state)"
        status: pass
    human_judgment: false

duration: 10min
completed: 2026-12-09
status: complete
---

# Phase 27 Plan 02: Public Source Policy, Compiled-C Oracle and Installed Interrupt Observation Summary

**Profile 6 now names its interrupt source policy in the public header, an additive compiled-C guest reproduces the assembly guest's 526/2/2 HBlank/VBlank-OUT/Timer counters with a distinct marker, and the installed headless consumer observes one HBlank wake while re-recording the changed header/archive identities.**

## Performance

- **Duration:** ~10 min
- **Started:** 2026-12-09T13:03:57Z
- **Completed:** 2026-12-09T13:14Z (approx.)
- **Tasks:** 3
- **Files modified:** 8

## Accomplishments

- Added `vs_interrupt_source_policy` with the single value `VS_INTERRUPT_SOURCE_POLICY_HIGHEST_LEVEL_FIXED_ORDER = 0` and a `source_policy` field on `vs_raster_profile_info`; `vs_raster_profile_get` sets it for profile 6 only and both `scu_raster_contract` and the installed-header `profile6_contract` assert it. The profile name, machine string, `interrupts_available=1`, `hardware_timing_qualified=0`, the `0x1f` mask and the four stop reasons are unchanged.
- Authored `tests/kernels/profile6_interrupt.c` with `__attribute__((interrupt_handler))` handlers and a dedicated `build_compiled_guest()` path. It is linked with `crt0.S`/`libgcc.a`, bounded by the 65,536 B direct-load cap, and cross-checked to produce `hblank=526`, `vblank_out=2`, `timer0=2` with completion marker `0x432b4d4b` versus the assembly `0x434f4d50`.
- Added `--profile6-interrupt-state` to the installed consumer: a hand-encoded guest with `IMS=0x0000BFF1`, `T0C=1`, `T1MD=1`, a vector table at `0x06004100`/`0x06004200`, an HBlank counter handler and a benign RTE for the other vectors. It stops after the first HBlank wake and the handler's RTE: `accepted_hblank=1`, `handler_count=1`, `last_line=0`, `last_tick_in_line=773`, `sleep_ticks=754` (`768 - (13 + 1)`), `ticks=774`.
- The harness validates the new closed record with exact typed values and publishes it beside `profile6_public` under the same harness-computed header/archive identities; the existing `profile6_state` record and expected function are byte-identical.

## Task Commits

Each task was committed atomically:

1. **Task 1: Public named source policy (API-01)** - `c20b48e` (feat)
2. **Task 2: Additive compiled-C guest cross-check** - `01e3c6a` (feat)
3. **Task 3: Installed interrupt observation and identity re-record (QUAL-01)** - `65e79d8` (feat)

**Plan metadata:** the docs commit that records this SUMMARY, STATE.md and ROADMAP.md.

## Files Created/Modified

- `include/virtuasaturn/core.h` - `vs_interrupt_source_policy` enum and `source_policy` field
- `src/core.c` - `.source_policy` set in `vs_raster_profile_get` for profile 6 only
- `tests/scu_raster_contract.c` - source-policy assertion in `scu_raster_query_case`
- `tests/profile6_contract.c` - public-header source-policy assertion in `p6_metadata`
- `tests/kernels/profile6_interrupt.c` - additive compiled-C guest oracle
- `scripts/build_sh2_kernels.py` - `build_compiled_guest()`, counter cross-check and additive status
- `tests/installed/consumer.c` - `--profile6-interrupt-state` visitor and hand-encoded guest
- `tests/installed_consumer.py` - closed-record validation, run wiring and identity publication

## Decisions Made

- **Single public policy value.** `VS_INTERRUPT_SOURCE_POLICY_HIGHEST_LEVEL_FIXED_ORDER = 0` names the Phase 25 selector's highest-level-first fixed tie order. The field is set only for profile 6; profiles 1-5 are untouched and `vs_raster_profile_get` still returns `VS_UNSUPPORTED` for them.
- **Additive C guest semantics.** A build/link/contract-run failure records `additive.status = "skipped-additive"` with the failure reason; a successful run whose counters or marker disagree with the assembly guest raises a real failure. The assembly guest remains the required deliverable.
- **65,536 B cap.** The compiled-C guest is a guest, not a comparison kernel, so `IMAGE_LINKER_MAX_BYTES` (65,536) applies; the 4,096 B `IMAGE_MAX_BYTES` kernel-proof cap is neither used nor raised. The guest image is 312 B.
- **Installed guest vectors.** Vectors `0x40`, `0x41` and `0x43` point at a benign RTE so an accepted Timer 0 (T0C=1 fires with the first HBlank) cannot increment the HBlank counter. The observation stops at the tick after the HBlank handler's RTE (tick 773), so `accepted[Timer0]` is still 0.
- **Derived sleep_ticks.** The SLEEP instruction is word 13 of the guest, so it executes at tick 13 and the pure waiting ticks are `768 - (13 + 1) = 754`. The child derives the value from the builder-recorded sleep word; the harness pins 754.

## Deviations from Plan

None - plan executed exactly as written. The compiled-C path passed the counter cross-check on its first builder run, so the skipped-additive fallback was not needed.

## Issues Encountered

- The full `./scripts/check.sh --headless` gate is red with `failure: registry_unclassified`. This is the known 27-04-owned gap: `profile6_interrupt_guest` (added in 27-01) is not yet in `scripts/check.py`'s expected name set and the qualification count literal. This plan added no CTest, so the failure is unchanged from 27-01. The targeted selection (`scu_raster_contract`, `profile6_contract`, `profile6_guest_proof`, `profile6_interrupt_guest`) passes 4/4.
- No other problems.

## Known Stubs

None. All three deliverables are fully wired and pass their targeted checks.

## Threat Flags

None beyond the plan's threat register. T-27-02 is mitigated by the single enum value, profile-6 gating and the contract assertions; T-27-03 is mitigated by the harness-computed header/archive/executable identities re-read at publication; T-27-SC is vacuous (no package or dependency added).

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- API-01 and QUAL-01 are complete: the named source policy is public, the compiled-C oracle agrees with the assembly counters, and the installed interrupt record is published with recomputed identities.
- Plan 27-03 can add the twelve-mutant harness against `scu_raster_contract`; plan 27-04 must add `profile6_interrupt_guest` and `profile6_mutant_contract` to `scripts/check.py`/`tests/qualification_evidence_contract.py` and update the deliberate count to 46.
- The installed `profile6_public` identities changed with the API-01 header/archive change and are already recomputed by the harness; docs should cite them from `installed-headless.json`.

---
*Phase: 27-proof-and-closure*
*Completed: 2026-12-09*

## Self-Check: PASSED
