---
phase: 40-per-sprite-priority
plan: 01
subsystem: core graphics composition
tags: [vdp1, vdp2, sprite-priority, profile-9, ctest]

requires:
  - phase: 38-research-gate-contract-truth-up-and-profile-9-identity
    provides: frozen SPTYPE/PR/PRISA-PRISD facts in 38-GATE.md and the profile-9 identity
  - phase: 39-command-list-control
    provides: profile-9 command-list decode and the per-record draw path

provides:
  - Profile-9 SPTYPE 0/1 admission and trigger-latched SPTYPE state
  - PRISA-PRISD two-field admission (0x0707) with reserved-bit DATA_RANGE refusal
  - Model-policy CMDCOLR PR carrier (0x180F) for profile 9 only
  - Per-sprite PR extraction and live PRISA-PRISD field selection
  - Literal above/below/tie/zero frames plus admission and preservation controls

affects: [41-guest-and-oracle, 42-proof-and-closure]

actuals:
  tokens: 6116
  tasks: 3
  commits: 4
  plan_head_before: daae42f9a1110f13238207091e87978502416637
  plan_head_after: 9a23e3315dd1a37cd3ffd5f6ef1f641d95885726

tech-stack:
  added: []
  patterns:
    - Profile-gated additive seam behind is_command_profile
    - Trigger-latched SPTYPE read with live per-pixel priority field

key-files:
  created: []
  modified:
    - src/core.c
    - tests/command_profile_contract.c

key-decisions:
  - "SPTYPE is latched at the FBCR=3 trigger; the selected PRISA-PRISD field is read live per pixel, matching profile 8"
  - "The profile-9 CMDCOLR 0x180F mask is model policy: it admits PR bits 15-13 as the carrier while refusing CC 12-11 and low 3-0"
  - "PRISA-PRISD use 0x0707 so reserved bits fault DATA_RANGE at the store rather than being masked"
  - "Profile-8 CMDCOLR checks were factored so the 0xF80F mutant anchor remains exactly once"

requirements-completed: [PRS-01, PRS-02, PRS-03, PRS-04]

coverage:
  - id: D1
    description: "Profile 9 admits SPTYPE 0/1 and selects one of eight PRISA-PRISD fields per sprite"
    requirement: "PRS-01, PRS-02"
    verification:
      - kind: unit
        ref: "ctest --test-dir build/headless -R '^command_profile_contract$' (priority_tracer, priority_type0_extraction, priority_type1_same_word_differs)"
        status: pass
    human_judgment: false
  - id: D2
    description: "One published frame places a sprite above and another below NBG0, with tie and priority-0 cases"
    requirement: "PRS-03, PRS-04"
    verification:
      - kind: unit
        ref: "ctest --test-dir build/headless -R '^command_profile_contract$' (priority_above_below_same_frame, priority_tie_sprite, priority_zero_transparent)"
        status: pass
    human_judgment: false
  - id: D3
    description: "SPTYPE 2-F, reserved PRISA-PRISD bits and reserved CMDCOLR bits are refused; profile 8 keeps 0x13d34bad"
    requirement: "PRS-01, PRS-02"
    verification:
      - kind: unit
        ref: "ctest --test-dir build/headless -R '^command_profile_contract$' (sptype_fault, prisa_prisd_admission, cmdcolr_reserved_refused, profile8_cmdcolr_preservation, preservation_digest)"
        status: pass
      - kind: integration
        ref: "./scripts/check.sh --headless (62-test selection, indexed_mutant_contract and sprite_profile_contract pass)"
        status: pass
    human_judgment: false

duration: 9min
completed: 2026-12-10
status: complete
---

# Phase 40 Plan 01: Per-sprite priority Summary

**Profile 9 reads each sprite's PR index from the surface word, selects one of the eight PRISA-PRISD fields, and composes it per pixel against NBG0 so one frame shows a sprite above and another below the background.**

## Performance

- **Duration:** 9 min
- **Started:** 2026-12-10T21:41:39Z
- **Completed:** 2026-12-10T21:50:02Z
- **Tasks:** 3
- **Files modified:** 2

## Accomplishments

- Profile-9 SPTYPE 0/1 admission at the FBCR=3 trigger, latched as `graphics_sptype` with the rest of the frame state; types 2-F refuse with `GRAPHICS_CONFIGURATION`.
- `PRISA`-`PRISD` admit their two 3-bit fields through a profile-9-only `0x0707` mask, so reserved bits fault `DATA_RANGE` at the store.
- The model-policy CMDCOLR carrier (`0x180F`) admits PR bits 15-13 while still refusing CC bits 12-11 and low bits 3-0; profile 8 keeps `0xF80F`.
- The indexed compositor selects the priority field from PR2-PR0 per latched SPTYPE (type 0 bits 15-14, type 1 bits 15-13) and reuses `vs_vdp2_priority_sprite_wins` unchanged.
- Literal frames pin above/below in one frame, a tie to the sprite, priority-0 transparency, and both SPTYPE widths; the profile-8 preservation digest stays `0x13d34bad`.

## Task Commits

Each task was committed atomically:

1. **Task 1: End-to-end profile-9 sprite priority (type-1 above NBG0)** - `7f52684` (feat)
2. **Task 2: Full PR field selection and composition rules** - `6178279` (test)
3. **Task 3: Admission faults and profile-8 preservation controls** - `e7b6c23` (test)
4. **Deviation fix: keep the profile-8 CMDCOLR mutant anchor intact** - `9a23e33` (fix)

**Plan metadata:** the final `docs(40-01): complete per-sprite priority plan` commit

## Files Created/Modified

- `src/core.c` - `graphics_sptype` state/reset, profile-9 PRISA-PRISD mask, SPTYPE 0/1 admission, trigger latch, CMDCOLR `0x180F` carrier, compositor PR extraction and field selection.
- `tests/command_profile_contract.c` - Literal-frame harness (tile tuple, sprite records, bounded wait, erase span), `priority_tracer`, five composition cases, four admission/preservation cases.

## Decisions Made

- SPTYPE is latched at the trigger and the priority field is read live per pixel, matching profile 8's live `PRISA` read.
- The CMDCOLR carrier is model policy, not a hardware CMDCOLR priority claim; gate row 17 stands and profile 8 is unchanged.
- `PRISA`-`PRISD` use `0x0707` (not `0x7777`) so reserved bits are refused at the store.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Preserved the profile-8 CMDCOLR mutant anchor**
- **Found during:** Task 3 wave gate (`./scripts/check.sh --headless`)
- **Issue:** Replacing the inline profile-8 CMDCOLR check with a mask variable removed the exact literal `(c[3] & UINT16_C(0xF80F)) != 0` that `tests/indexed_mutant_contract.py` mutates; the mutant ladder failed its `anchor_count` check.
- **Fix:** Factored the shared `c[2]`/`c[4]`/`c[5]` checks into `common_bad` and kept the profile-8 and profile-9 `c[3]` literals in separate arms, so each anchor literal appears exactly once and profile-8 behavior is unchanged.
- **Files modified:** `src/core.c`
- **Commit:** `9a23e33`

## Auth Gates

None.

## Known Stubs

None.

## Threat Flags

None - the new surface is fully covered by the plan's threat register (T-40-01..05): the PR index is masked to 3 bits, the register mask refuses reserved bits, every branch is gated on `is_command_profile`, and the SPTYPE/CMDCOLR refusals reuse the existing typed faults.

## Self-Check: PASSED

- `src/core.c` contains exactly one `0x0707`, one `0x180F`, and one profile-8 `0xF80F` literal.
- `tests/command_profile_contract.c` registers all nine new cases; the binary reports 27/27 cases.
- Focused CTest `command_profile_contract` passes; `./scripts/check.sh --headless` passes the 62-test selection.
- Commits `7f52684`, `6178279`, `e7b6c23`, `9a23e33` are ancestors of HEAD.
