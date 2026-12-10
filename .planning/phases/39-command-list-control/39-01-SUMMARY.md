---
phase: 39-command-list-control
plan: "01"
subsystem: emulator-core/graphics
tags: [vdp1, command-list, jump-assign, skip-next, skip-assign, fault-taxonomy, profile-9, preservation-digest]

requires:
  - phase: 38-research-gate-contract-truth-up-and-profile-9-identity
    provides: "Frozen JP/CMDLINK facts (38-GATE.md rows 6-15), profile-9 identity and query contract, 62-test headless gate"

provides:
  - "Profile-9 decode of CMDCTRL JP bits 14-12: jump next (000), jump assign (001), skip-next (100) and skip-assign (101)"
  - "Decode-time next-command address stored in the private vdp1_next_command_address field and consumed by finish_sprite_pixel"
  - "Decode-time CMDLINK validation (32-byte alignment, <= 0x7FFE0) plus a fetch-site bounds guard before the unguarded read"
  - "VS_GUEST_FAULT_GRAPHICS_LINK_TARGET = 23 and VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED = 24 appended to the public enum"
  - "13-case guest-driven command_profile_contract covering jump/skip/validation/END-first/profile-8 preservation"

affects: [39-02, 40-per-sprite-priority, 41-guest-oracle, 42-proof-closure]

actuals:
  tokens: 5085
  tasks: 2
  commits: 2
  plan_head_before: "41a7f3d960f1fe244d6ff9612bad69d759c2c2f4"
  plan_head_after: "8370097a582da0b55d9c9e4a46e01f327a1ffffb"

tech-stack:
  added: []
  patterns:
    - "Profile-gated additive state machine: every new branch sits behind is_command_profile (profile 9 only)"
    - "Typed fault before side effects: validate guest-derived VRAM addresses at decode and at the fetch site before read_u16_be"
    - "Append-only public fault enum: values 23/24 appended after 22, both exhaustive -Wswitch -Werror consumers updated"
    - "Guest-driven public-API contract test: op/imm/put/launch/drain harness, no host write path into device state"

key-files:
  created: []
  modified:
    - include/virtuasaturn/core.h
    - src/core.c
    - src/headless.c
    - tests/command_profile_contract.c

key-decisions:
  - "END (bit 15) is checked before JP: only exactly 0x8000 with zero payload terminates; any other bit-15 word raises GRAPHICS_COMMAND (documented model policy)"
  - "An invalid jump-assign target faults at decode before the current record draws; check_invalid_link asserts no source read (documented model policy)"
  - "A sequential advance from 0x7FFE0 to 0x80000 raises LINK_TARGET rather than GRAPHICS_LIMIT because no fetch occurs (documented model policy)"
  - "Skip records validate only CMDCTRL; the used-field loop is not run for skip modes (documented model policy)"
  - "requirements-completed lists only CMD-02; CMD-03/CMD-04 remain open because the cap split, LIST_EXHAUSTED wiring and docs truth-up are Plan 39-02"

patterns-established:
  - "Private decode-time state: vdp1_next_command_address is internal, absent from vs_graphics_work_info, and zeroed in clear_execution_state and at the FBCR trigger reset"
  - "Fetch-site defence in depth: the fetch guard re-validates alignment and the 0x7FFE0 bound before every profile-9 read"

requirements-completed: [CMD-02]

coverage:
  - id: D1
    description: "Profile-9 jump next/assign execute from CMDCTRL bits 14-12; CMDLINK is a VRAM address/8 on a 32-byte boundary"
    requirement: CMD-02
    verification:
      - kind: integration
        ref: "build/headless/command_profile_contract#jump_assign"
        status: pass
      - kind: integration
        ref: "build/headless/command_profile_contract#jump_next_ignores_link"
        status: pass
    human_judgment: false
  - id: D2
    description: "Skip-next and skip-assign transition at decode without drawing or running sprite admission"
    requirement: CMD-02
    verification:
      - kind: integration
        ref: "build/headless/command_profile_contract#skip_next"
        status: pass
      - kind: integration
        ref: "build/headless/command_profile_contract#skip_assign"
        status: pass
    human_judgment: false
  - id: D3
    description: "Every jump target is validated before any fetch; a bad target raises LINK_TARGET with no VRAM read and pc_valid=0"
    requirement: CMD-03
    verification:
      - kind: integration
        ref: "build/headless/command_profile_contract#invalid_link"
        status: pass
      - kind: integration
        ref: "build/headless/command_profile_contract#sequential_overflow"
        status: pass
      - kind: integration
        ref: "build/headless/command_profile_contract#max_target"
        status: pass
    human_judgment: false
  - id: D4
    description: "Profiles 1-8 keep the flat list behavior and the 0x13d34bad preservation digest; profile 8 still rejects JP and CMDLINK"
    requirement: CMD-04
    verification:
      - kind: integration
        ref: "build/headless/command_profile_contract#preservation_digest"
        status: pass
      - kind: integration
        ref: "build/headless/command_profile_contract#profile8_preservation"
        status: pass
    human_judgment: false

duration: 4min
completed: 2026-12-10
status: complete
---

# Phase 39 Plan 01: Profile-9 Command-List Control Flow Summary

**Profile 9 now decodes JP next/assign/skip-next/skip-assign at record decode, validates every CMDLINK target before the unguarded VRAM read, and advances through a private decode-time next address while profiles 1-8 stay byte-identical.**

## Performance

- **Duration:** 4 min
- **Started:** 2026-12-10T19:54:56Z
- **Completed:** 2026-12-10T19:58:26Z
- **Tasks:** 2
- **Files modified:** 4

## Accomplishments

- Appended `VS_GUEST_FAULT_GRAPHICS_LINK_TARGET` (23) and `VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED` (24) to the public fault enum, updating both exhaustive `-Wswitch -Werror` switches.
- Added `is_command_profile`, the private `vdp1_next_command_address` field (reset in `clear_execution_state` and at the FBCR trigger), and the profile-9 decode branch with END checked before JP.
- Guarded the profile-9 fetch site before `read_u16_be` and validated decode-time targets: `CMDLINK*8` 32-byte aligned and `<= 0x7FFE0`, including the sequential `0x7FFE0 + 0x20` overflow.
- Extended `tests/command_profile_contract.c` from 3 to 13 guest-driven cases without registering a new test, so the headless count stays 62.

## Task Commits

Each task was committed atomically:

1. **Task 1: End-to-end profile-9 jump-assign with a validated link target** - `40e3507` (feat)
2. **Task 2: Skip modes, END-first ordering, CMDLINK admission and profile-8 preservation** - `8370097` (test)

**Plan metadata:** (this SUMMARY + STATE/ROADMAP commit)

## Files Created/Modified

- `include/virtuasaturn/core.h` - appended fault values 23/24 after value 22
- `src/core.c` - `is_command_profile`, private next-address field with reset/FBCR init, fetch-site guard, profile-9 decode branch, decode-time advance in `finish_sprite_pixel`, fault-stage cases
- `src/headless.c` - `graphics_link_target` and `graphics_list_exhausted` name cases
- `tests/command_profile_contract.c` - guest harness, profile-9 record writer, ordinal pins, and 10 new cases

## Decisions Made

- Followed the frozen `38-GATE.md` rows 6-15 verbatim; no gate fact was re-opened.
- END-first ordering: only exactly `0x8000` with zero payload terminates; `0x9000` faults. This preserves profiles 1-8 and avoids inventing END+JP semantics.
- Invalid-link and sequential-overflow faults are raised at decode before sprite admission, so the current record does not draw; documented as model policy per the plan's planner assumptions.
- `requirements-completed` records only CMD-02. CMD-03 and CMD-04 are partly satisfied here (typed `LINK_TARGET`, decode-time advance) but the cap split, `LIST_EXHAUSTED` wiring and docs truth-up land in Plan 39-02, so they remain open.

## Deviations from Plan

None - plan executed exactly as written. Task 2 required no additional `src/core.c` change because the skip-mode transitions, END-first ordering, and CMDLINK admission were already implemented in Task 1's command branch; Task 2's work was the proving test cases and the profile-8 launcher.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Plan 39-02 can build on the decode-time address and typed fault kinds: the 4,096-word cap split to `LIST_EXHAUSTED`, the self-loop exhaustion case, and the docs truth-up remain.
- Focused contract: 13/13 cases pass; full headless gate: 62 tests pass.
- Profiles 1-7 still hash to `0x13d34bad`; profile 8 still rejects JP and nonzero CMDLINK.

---
*Phase: 39-command-list-control*
*Completed: 2026-12-10*

## Self-Check: PASSED

- `39-01-SUMMARY.md` exists.
- Task commits `40e3507` and `8370097` are ancestors of HEAD.
