---
phase: 40-per-sprite-priority
plan: 02
subsystem: public contract and documentation
tags: [profile-9, sprite-priority, docs, machine-string, ctest]

requires:
  - phase: 40-per-sprite-priority
    plan: 01
    provides: implemented SPTYPE/PR/PRISA-PRISD behavior and literal frames
  - phase: 38-research-gate-contract-truth-up-and-profile-9-identity
    provides: frozen gate rows 1-5, 16, 17 and the profile-9 identity

provides:
  - Profile-9 machine string and query comments stating per-sprite priority as implemented in Phase 40
  - Identity assertion updated together with the machine string
  - Public docs for SPTYPE/PR positions, the eight-field selection table, the mask and comparator rule
  - Model-policy CMDCOLR 0x180F carrier paragraph with profile 8 unchanged

affects: [41-guest-and-oracle, 42-proof-and-closure]

actuals:
  tokens: 3845
  tasks: 2
  commits: 2
  plan_head_before: 4ffa34b926b2bc2391b5f4b67b22262eab8a5bc5
  plan_head_after: c509ed8b9f0c1be1f7b9cbac82691ea1198cc498

tech-stack:
  added: []
  patterns:
    - Machine string and its check_identity assertion change in one commit
    - Model-policy carrier documented beside the hardware fact it does not claim

key-files:
  created: []
  modified:
    - src/core.c
    - include/virtuasaturn/core.h
    - tests/command_profile_contract.c
    - docs/graphics-profile.md
    - docs/api-contract.md

key-decisions:
  - "The profile-9 machine string states per-sprite priority as implemented, and check_identity asserts the same exact substring"
  - "The CMDCOLR 0x180F PR carrier is labelled model policy, not a hardware CMDCOLR priority claim; profile 8 keeps 0xF80F"
  - "No struct field, profile 1-8 string, or preservation digest changed"

requirements-completed: [PRS-01, PRS-02, PRS-03, PRS-04]

coverage:
  - id: D1
    description: "Profile-9 machine string, query comments and header comments state per-sprite priority as implemented in Phase 40"
    requirement: "PRS-01, PRS-02, PRS-03, PRS-04"
    verification:
      - kind: unit
        ref: "ctest --test-dir build/headless -R '^command_profile_contract$' (identity, preservation_digest)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Public docs state the SPTYPE/PR contract, the eight-field selection table, the mask, the live read and comparator, and label the carrier as model policy"
    requirement: "PRS-01, PRS-02, PRS-03, PRS-04"
    verification:
      - kind: integration
        ref: "grep chain on docs/graphics-profile.md and docs/api-contract.md plus ./scripts/check.sh --headless (62-test selection)"
        status: pass
    human_judgment: false

duration: 2min
completed: 2026-12-10
status: complete
---

# Phase 40 Plan 02: Per-sprite priority Summary

**Profile-9 per-sprite priority is stated as implemented across the machine string, query comments, header and public docs, with the CMDCOLR PR carrier labelled model policy and profile 8 unchanged.**

## Performance

- **Duration:** 2 min
- **Started:** 2026-12-10T21:55:26Z
- **Completed:** 2026-12-10T21:57:20Z
- **Tasks:** 2
- **Files modified:** 5

## Accomplishments

- The profile-9 machine string now ends its priority clause with `implements per-sprite priority (SPTYPE 0/1, PRISA-PRISD, per-pixel comparison against NBG0)`, and `check_identity` asserts that exact substring alongside the Phase 39 command-list clause.
- The profile-9 enum, query struct and query function comments in `include/virtuasaturn/core.h`, and the `vs_vdp1_command_profile_get` comment in `src/core.c`, all state per-sprite priority as implemented in Phase 40.
- `docs/graphics-profile.md` gains a `Profile-9 per-sprite priority` section: SPTYPE is `SPCTL` bits 3-0, type 0/1 admission, PR bits 15-14 and 15-13, the eight-row PR2-PR0 field-selection table, the `0x0707` mask with store-time refusal, the live field read against the trigger-latched SPTYPE, and the larger-wins/tie-to-sprite/priority-0-transparent rule.
- The model-policy paragraph states that the model has no separate sprite-data word, repurposes the surface word high bits, keeps `(CMDCOLR & 0xFFF0) | code`, widens CMDCOLR admission to `0x180F`, and explicitly does not claim hardware CMDCOLR priority; profile 8's `0xF80F` mask is unchanged.
- Literal-frame rows cover above, below, tie and priority-0 cases with SPTYPE 0 and 1 and name `command_profile_contract` as their executable owner; the `docs/api-contract.md` row now states the priority contract as implemented in Phase 40.
- Profiles 1-8 and the `0x13d34bad` preservation digest are unchanged; the focused CTest and the 62-test headless gate pass.

## Task Commits

Each task was committed atomically:

1. **Task 1: Truth-up the profile-9 machine string, query comments and identity assertion** - `72f255b` (docs)
2. **Task 2: Document the implemented profile-9 priority contract and the model-policy carrier** - `c509ed8` (docs)

**Plan metadata:** the final `docs(40-02): complete per-sprite priority truth-up plan` commit

## Files Created/Modified

- `src/core.c` - profile-9 machine string clause and `vs_vdp1_command_profile_get` comment.
- `include/virtuasaturn/core.h` - profile-9 enum, query struct and query function comments.
- `tests/command_profile_contract.c` - file header, `check_identity` comment and machine-string assertion.
- `docs/graphics-profile.md` - implemented statement, `Profile-9 per-sprite priority` section, selection table, model-policy carrier paragraph and literal-frame table.
- `docs/api-contract.md` - `vs_vdp1_command_profile_get` row tail updated to implemented-in-Phase-40 wording.

## Decisions Made

- The machine string and its `check_identity` assertion changed in the same task so the public identity and the test cannot drift.
- The carrier paragraph says `This is model policy` and leaves gate row 17 standing; no hardware CMDCOLR priority is claimed.
- No public struct field was added, removed or renumbered; profiles 1-8 strings and the digest literal are untouched.

## Deviations from Plan

None - plan executed exactly as written.

## Auth Gates

None.

## Known Stubs

None.

## Threat Flags

None - the changes are comments, documentation and one test assertion; the plan's T-40-06/07/08 mitigations are satisfied by the model-policy wording, the single-task identity update, and the untouched `0x13d34bad` digest and profile 1-7 metadata.

## Self-Check: PASSED

- `src/core.c` contains the required substring exactly once; `tests/command_profile_contract.c` asserts it.
- `include/virtuasaturn/core.h` contains `implemented in Phase 40` in the enum, query struct and query function comments.
- `Phase 40 target` appears zero times across the five changed files.
- `docs/graphics-profile.md` has one `Profile-9 per-sprite priority` heading, one `0x180F`, one `0x0707`, the `This is model policy` sentence and all eight PR selection rows; `docs/api-contract.md` has one `implemented in Phase 40` and both fault-kind names.
- Focused CTest `command_profile_contract` passed; `./scripts/check.sh --headless` passed the 62-test selection.
- Commits `72f255b` and `c509ed8` are ancestors of HEAD.
