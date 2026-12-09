---
phase: 26-wake-and-terminal-policy
plan: "03"
subsystem: emulation-core
tags: [sega-saturn, sh2, scu, sleep, wake, terminal-policy, partition-invariance, documentation, c17, cmake]

requires:
  - phase: 26-wake-and-terminal-policy
    plan: "01"
    provides: frame-scoped wake predicate and the wakeable-level terminal gate
  - phase: 26-wake-and-terminal-policy
    plan: "02"
    provides: wake-capable entry and disjoint sleep_ticks accounting
  - phase: 25-acceptance-and-frame
    provides: profile-6 source selection, production delivery and the 44-test headless gate

provides:
  - tests/scu_raster_contract.c:scu_partition_case (five schedules plus full-frame sub-case)
  - docs/api-contract.md: Profile 6 SLEEP wake and terminal policy (Phase 26)
  - docs/qualification.md: Phase 26 wake and terminal policy delta; narrowed Unobserved bullets

affects: [27 qualification]

actuals:
  tokens: 4777
  tasks: 2
  commits: 2
  plan_head_before: 164ceca6b4e2b0a3742e4817ef66d8843b49576b
  plan_head_after: a42b7f640e74b299a972714bf9c03524d9ba620c

tech-stack:
  added: []
  patterns:
    - Compare cumulative state across chunked schedules, never per-call consumed ticks
    - FNV-1a 64 WorkRAM hash plus a field-by-field SCU vector; whole-vs_cpu memcmp is safe (all uint32_t)
    - Force a call boundary at every event/entry/RTE/post-LDC/branch/slot cut so the schedule, not the guest, is the only variable

key-files:
  created: []
  modified:
    - tests/scu_raster_contract.c
    - docs/api-contract.md
    - docs/qualification.md

key-decisions:
  - "Reuse the 26-02 scu_make_sleep_instance helper (VBR 0x06000000) instead of re-encoding the plan's VBR 0x06002000, which puts vector 0x42's slot at the asserted handler PC 0x06002108 and cannot hold both."
  - "Compare cumulative CPU/RAM/SCU/total/stop state, not per-call consumed_ticks: the start-of-advance terminal check can stop a call that begins exactly at a boundary with zero consumed."
  - "Hash the 1 MiB WorkRAM-H with FNV-1a 64; compare vs_cpu by memcmp and vs_scu field by field because the SCU struct has padding."
  - "Assert five primary HBlank wakes and 263 full-frame wakes so a trivially-terminal run cannot pass the invariance check."
  - "Keep the full-frame sub-case at schedules 997/4096 only, per the research's measured-time recommendation; the run fits the existing 10 s CTest timeout without raising it."

requirements-completed: [PART-01]

coverage:
  - id: D1
    description: "Schedules of 1/17/211/997/4096 ticks with forced cuts at SLEEP, wake entry, handler, RTE, post-LDC, branch/slot and later-HBlank ticks produce identical cumulative CPU, WorkRAM, SCU, total and stop state; the full-frame 997/4096 sub-case stops WAITING at the same tick after the last HBlank"
    requirement: "PART-01"
    verification:
      - kind: unit
        ref: "tests/scu_raster_contract.c#scu_partition_case"
        status: pass
      - kind: regression
        ref: "ctest --test-dir build/headless -R '^scu_raster_contract$' --output-on-failure --no-tests=error"
        status: pass
    human_judgment: false
  - id: D2
    description: "docs/api-contract.md and docs/qualification.md state the modeled Phase 26 wake/terminal policy with the model-policy qualifier, the preserved verbatim software-model label, and narrowed Unobserved bullets"
    requirement: "PART-01"
    verification:
      - kind: other
        ref: "grep -c '### Profile 6 SLEEP wake and terminal policy (Phase 26)' docs/api-contract.md -> 1"
        status: pass
      - kind: other
        ref: "grep -c '## Phase 26 wake and terminal policy delta' docs/qualification.md -> 1"
        status: pass
      - kind: regression
        ref: "./scripts/check.sh --headless (44 tests, pass; phase21 hardware-claim scan clean)"
        status: pass
    human_judgment: false

duration: 5min
completed: 2026-12-09
status: complete
---

# Phase 26 Plan 03: Partition Invariance, Documentation and Preservation Summary

**The tick loop is pinned partition-invariant across five chunked schedules and a full-frame sub-case, and the modeled Phase 26 SLEEP wake/terminal policy is now documented with the software-model qualifier and narrowed Unobserved bullets.**

## Performance

- **Duration:** ~5 min
- **Started:** 2026-12-09T09:50Z (approx.)
- **Completed:** 2026-12-09T09:55Z (approx.)
- **Tasks:** 2
- **Files modified:** 3

## Accomplishments

- Added `scu_partition_case` to `tests/scu_raster_contract.c` and registered it from `main` (no new CTest; headless count stays 44). It reuses the 26-02 sleep/wake guest and drives the same total ticks under schedules 1/17/211/997/4096 with a forced call boundary at every cut in `{0..4, 768..777, 1792..1801, 2816..2825, 3840..3849, 4864..4873}` over a 5000-tick primary run.
- After each schedule the case snapshots cumulative state and compares: whole `vs_cpu` via `memcmp`, an FNV-1a 64 hash of the 1 MiB `direct_load_ram`, the SCU fields `ims/ist/pending_ims/ims_pending/t0c/t1md/timer0_counter/raised[4]/accepted[4]/sleep_ticks/last_line/last_tick_in_line` field by field, and the totals `diagnostic_ticks/instructions/total_ticks/total_instructions` plus `stop_reason` and `fault_kind`.
- Added a full-frame sub-case (`total = 269312`) at schedules 997 and 4096 with cuts at `229376..229377` and `269056..269065`, including VBlank-IN and the last HBlank. The guest becomes terminal after the last HBlank; both schedules stop `WAITING_FOR_INTERRUPT` at the same tick with identical state.
- Strengthened the case so a trivially-terminal run cannot pass: it asserts five primary HBlank wakes (`accepted[HBlank] == 5`, handler counter `0x06000200 == 5`) and 263 full-frame wakes (`accepted[HBlank] == 263`, counter `263`), proving the guest genuinely looped through SLEEP, wake entry, handler, RTE, post-LDC and branch/slot.
- Added the `docs/api-contract.md` "Profile 6 SLEEP wake and terminal policy (Phase 26)" subsection; refreshed the `vs_instance_advance` row; updated both deferral sentences so modeled wake lands in Phase 26 and installed qualification stays Phase 27.
- Added the `docs/qualification.md` "Phase 26 wake and terminal policy delta" (observed behavior, model policy, sensitivity controls, measured cost row) and narrowed both Unobserved bullets to hardware SLEEP wake latency/behavior plus Phase 27 installed qualification.
- Preserved the required verbatim label "These are software-model rules, not Saturn timing or hardware observations." (whitespace-normalized) and kept the phase21 unsupported-hardware-claim scan clean.
- Ran the full headless gate: `./scripts/check.sh --headless` passes with 44 tests, non-canonical evidence; profiles 1-5 digests and profile-6 exception words are unchanged; no bound was raised.

## Task Commits

Each task was committed atomically:

1. **Task 1: Add scu_partition_case with forced-cut schedule invariance** - `335037b` (feat)
2. **Task 2: Document the Phase 26 policy and re-confirm preservation** - `a42b7f6` (docs)

**Plan metadata:** the docs commit that records this SUMMARY, STATE.md and ROADMAP.md.

## Files Created/Modified

- `tests/scu_raster_contract.c` - `scu_partition_ram_hash`, `scu_partition_state`, `scu_partition_capture`, `scu_partition_equal`, `scu_drive_schedule`, `scu_partition_case`, registration from `main`
- `docs/api-contract.md` - Phase 26 SLEEP wake/terminal subsection, `vs_instance_advance` row, two deferral sentences
- `docs/qualification.md` - Phase 26 delta with cost row; two narrowed Unobserved bullets

## Decisions Made

- **Reuse the 26-02 guest helper.** The plan sketches `VBR 0x06002000` with vector `0x42`, but that places the vector slot at `0x06002108`, the same address asserted as the handler PC (the exact collision 26-02 resolved). The case uses the existing `scu_make_sleep_instance` (`VBR 0x06000000`, vector slot `0x06000108`), so the asserted handler PC is unchanged and no production code moves.
- **Cumulative state, not per-call ticks.** The start-of-advance terminal check can stop a call that begins exactly at a boundary with zero consumed; comparing cumulative state and `total_ticks` is the property the test proves.
- **Hash plus field vector.** `vs_cpu` is all `uint32_t`, so a whole-struct `memcmp` is defined; `vs_scu` has padding, so it is compared field by field. WorkRAM is hashed with FNV-1a 64 rather than compared byte by byte.
- **Assert the wakes.** Checking `accepted[HBlank]` and the handler counter prevents a regression where the guest never wakes but all schedules agree because they all terminal identically.
- **Full-frame schedules 997/4096 only.** Per the research, schedule 1 over a full frame is unnecessary for the VBlank-IN/last-HBlank cuts; the case fits the 10 s CTest timeout (0.04 s measured).

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Test guest uses the 26-02 VBR layout instead of the plan's colliding VBR**
- **Found during:** Task 1 (`scu_partition_case` setup)
- **Issue:** The plan's `VBR 0x06002000` with vector `0x42` addresses the vector slot at `0x06002108`, which the plan also asserts as the handler PC. The slot and the handler code cannot occupy the same four bytes. 26-02 already resolved this for the shared sleep/wake guest.
- **Fix:** Reused `scu_make_sleep_instance`, which sets `VBR 0x06000000` so the vector slot is `0x06000108` and the handler code stays at `0x06002108` (`pc == 0x06002108`). No production code change; every asserted value except the test-only VBR matches the plan.
- **Files modified:** `tests/scu_raster_contract.c`
- **Verification:** `ctest -R '^scu_raster_contract$'` passes; the case asserts five primary and 263 full-frame wakes.
- **Committed in:** `335037b`

---

**Total deviations:** 1 auto-fixed (1 blocking, inherited from the 26-02 layout).
**Impact on plan:** Test-only; no production code, bound, fixture builder or test count changed.

## Issues Encountered

- The first full headless gate run failed transiently in `qualification_evidence_contract` with `Validator input changed during read: program.bin` / `copy_changed` in the audio evidence mutation harness. Re-running that test alone and then the full gate passed; the failure is a pre-existing filesystem race in the mutation harness, unrelated to this plan's files (the gate passed twice more, including the final run).

## Known Stubs

None. The partition case is a complete in-contract test and the docs are complete for the Phase 26 scope; guests and installed qualification remain Phase 27 by design.

## Threat Flags

None. T-26-06 is mitigated because the case drives only the in-range WorkRAM guest and existing seams, and the full headless gate re-verified the profiles-1-5 digests and profile-6 exception words. T-26-SC is vacuous (no package or dependency added).

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- PART-01 is complete: the tick loop is proven partition-invariant across 1/17/211/997/4096 and the full-frame sub-case.
- The Phase 26 wake/terminal policy is documented with the software-model qualifier and narrowed Unobserved bullets; installed qualification and hardware wake behavior stay Phase 27.
- `./scripts/check.sh --headless` passes with 44 tests; profiles 1-5 digests and profile-6 exception words are unchanged and no bound was raised.

---
*Phase: 26-wake-and-terminal-policy*
*Completed: 2026-12-09*

## Self-Check: PASSED
