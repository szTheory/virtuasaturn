---
phase: 24-raster-and-scu-registers
plan: "02"
subsystem: emulation-core
tags: [sega-saturn, sh2, scu, raster, tvstat, register-window, typed-faults, cmake]

requires:
  - phase: 24-raster-and-scu-registers
    provides: profile-6 SCU device core, raster/Timer-0/TVSTAT tick and white-box contract from 24-01
  - phase: 23-proof-and-qualification
    provides: profile-6 CPU route and headless gate
provides:
  - Public VS_GUEST_FAULT_SCU_* fault values and vs_raster_profile_info/vs_interrupt_work_info queries
  - Profile-6 SCU register-window admission (IMS/IST/T0C/T1MD, longword cache-through) with typed faults and IMS staging
  - Guest word-readable TVSTAT shadow at VDP2 offset 0x004
affects: [24-03 acceptance and gate counts, 25 interrupt acceptance, 26 sleep wake]

actuals:
  tokens: 5476
  tasks: 3
  commits: 3
  plan_head_before: 659d9d17cccf6de1c272b83138d1da2587d5ae2c
  plan_head_after: 933970210aeb46fb687117e48280b10fbe5bde65

tech-stack:
  added: []
  patterns:
    - Profile-6-gated device dispatch at the top of the core read/write path, returning typed faults
    - Validate-before-commit admission that stages pending_ims and commits at the next tick
    - Profile-6-only public query that checks required pointers before the profile gate

key-files:
  created: []
  modified:
    - include/virtuasaturn/core.h
    - src/core.c
    - src/scu.c
    - src/scu.h
    - src/headless.c
    - tests/scu_raster_contract.c

key-decisions:
  - "SCU admission lives in src/scu.c (in_window/read/write); core.c only gates and translates the typed fault into set_data_fault."
  - "IMS writes stage pending_ims and ims_pending; ims = pending_ims and ist &= ims commit at the next vs_scu_tick, so a refusal mutates nothing."
  - "TVSTAT is exposed by a profile-6 word-only special case in vdp2_access_pointer; a longword read still falls through to the generic mask refusal."
  - "The four new fault kinds are mapped in src/headless.c's exhaustive fault-name switch (Rule 3 blocking fix)."

patterns-established:
  - "Every new profile-6 path is gated on is_sh2_profile; profiles 1-5 are untouched."
  - "Public queries place required-pointer checks before the profile check so output is unchanged on refusal."

requirements-completed: [TIM-01, SCU-01]

coverage:
  - id: D1
    description: "Public raster and interrupt-work queries report every synthetic-raster constant, the 0x1F not-modelled mask and hardware_timing_qualified 0, and full-frame work counters"
    requirement: "TIM-01"
    verification:
      - kind: unit
        ref: "tests/scu_raster_contract.c#scu_raster_query_case,scu_work_query_case"
        status: pass
    human_judgment: false
  - id: D2
    description: "Guest SCU window is longword-only and 4-byte aligned with typed ACCESS_WIDTH/UNADMITTED/WRITE_PROTECTED/UNIMPLEMENTED faults and no partial commit"
    requirement: "SCU-01"
    verification:
      - kind: unit
        ref: "tests/scu_raster_contract.c#scu_admission_case,scu_bit14_case"
        status: pass
    human_judgment: false
  - id: D3
    description: "TVSTAT shadow is guest word-readable for profile 6 with the DISP=0 one-tick word 0x000A and a refused longword read"
    verification:
      - kind: unit
        ref: "tests/scu_raster_contract.c#scu_tvstat_read_case"
        status: pass
    human_judgment: false

duration: 12min
completed: 2026-12-09
status: complete
---

# Phase 24 Plan 02: SCU Register Window, Public Queries and TVSTAT Read Summary

**Profile-6 SCU register admission with typed faults, public raster/interrupt-work queries, and a guest word-readable TVSTAT shadow.**

## Performance

- **Duration:** ~12 min
- **Started:** 2026-12-09T06:06:00Z (approx)
- **Completed:** 2026-12-09T06:18:39Z
- **Tasks:** 3
- **Files modified:** 6

## Accomplishments

- Added `VS_GUEST_FAULT_SCU_ACCESS_WIDTH/UNADMITTED/WRITE_PROTECTED/UNIMPLEMENTED` (values 17-20, no renumbering) and the `vs_raster_time_policy`, `VS_RASTER_NOT_MODELLED_*`, `vs_raster_profile_info`, `vs_interrupt_work_info` and two query declarations to the installed header.
- Implemented `vs_scu_in_window`/`vs_scu_read`/`vs_scu_write` in `src/scu.c`: only `0x25FE0090/0x98/0xA0/0xA4` are admitted, longword-only and 4-byte aligned; IST is read-only; IMS staging validates the `0xBFF0` unimplemented-bit pattern before mutating; T0C masks to 10 bits.
- Dispatched SCU reads/writes from the profile-6 core bus and implemented `vs_raster_profile_get` (263/224/1024/768/224/262/269312, synthetic, mask 0x1F, unqualified) and `vs_instance_interrupt_work_get` (copied SCU counters).
- Made the TVSTAT shadow guest word-readable at VDP2 offset `0x004` for profile 6, with the longword path still refused.
- Extended `tests/scu_raster_contract.c` with the query, admission, bit-14 and TVSTAT-read cases; the full headless gate passes.

## Task Commits

Each task was committed atomically:

1. **Task 1: Add public raster/work query surface and SCU read/write admission** - `036a5c0` (feat)
2. **Task 2: Pin SCU-01 typed faults and TIM-01 query constants in the contract** - `3d2ca20` (test)
3. **Task 3: Make the TVSTAT shadow word-readable by the guest and pin it** - `9339702` (feat)

**Plan metadata:** see the docs commit that records this SUMMARY, STATE.md and ROADMAP.md.

## Files Created/Modified

- `include/virtuasaturn/core.h` - four SCU fault values, raster/work enums, masks, structs and query declarations
- `src/scu.c` - `vs_scu_in_window`, `vs_scu_read`, `vs_scu_write` admission and IMS staging
- `src/scu.h` - updated admission comment
- `src/core.c` - SCU read/write dispatch, the two query bodies and the TVSTAT word-read special case
- `src/headless.c` - fault-name switch cases for the four new kinds
- `tests/scu_raster_contract.c` - query, admission, bit-14 and TVSTAT-read contract cases

## Decisions Made

- Kept admission policy in `src/scu.c` and fault translation in `src/core.c`, mirroring the SCSP seam.
- Validated width, alignment, address and the IMS unimplemented-bit pattern before any mutation; a refusal leaves `ims`, `pending_ims`, `ims_pending`, `ist`, `t0c` and `t1md` unchanged.
- Special-cased only `size == 2` at VDP2 offset `0x004`; a longword read falls through to the existing refusal rather than admitting a reserved halfword.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Mapped the new fault kinds in the headless fault-name switch**
- **Found during:** Task 1 (build verification)
- **Issue:** `src/headless.c` has a `-Werror` exhaustive `switch` over `vs_guest_fault_kind`; appending four enum values broke the build with `-Wswitch`.
- **Fix:** Added `scu_access_width`, `scu_unadmitted`, `scu_write_protected` and `scu_unimplemented` cases to `fault_kind_name`.
- **Files modified:** `src/headless.c`
- **Verification:** `cmake --build build/headless -j4` succeeds and the full headless gate passes.
- **Committed in:** `036a5c0` (Task 1 commit)

---

**Total deviations:** 1 auto-fixed (1 blocking)
**Impact on plan:** Necessary to keep the tree building after the additive enum change; no behavior or scope change.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- TIM-01 and SCU-01 are observable and passing; TVSTAT is guest word-readable.
- Plan 24-03 can build on the public queries for acceptance/gate-count work and the W5/W6/W7 debt folds; production acceptance, vector selection and sleep wake remain Phase 25-26.
- The headless gate passes (`./scripts/check.sh --headless`).

---
*Phase: 24-raster-and-scu-registers*
*Completed: 2026-12-09*

## Self-Check: PASSED
