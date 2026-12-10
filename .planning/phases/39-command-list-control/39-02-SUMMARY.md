---
phase: 39-command-list-control
plan: "02"
subsystem: emulator-core/graphics
tags: [vdp1, command-list, list-exhaustion, fault-taxonomy, profile-9, docs-truth-up, preservation-digest]

requires:
  - phase: 39-command-list-control
    plan: "01"
    provides: "Profile-9 JP decode, decode-time next address, validated CMDLINK, LINK_TARGET/LIST_EXHAUSTED enum values, 13-case command_profile_contract"

provides:
  - "Cap split: a profile-9 FETCH at the 4,096-word cap raises VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED; every other cap keeps GRAPHICS_LIMIT"
  - "check_list_exhausted: self-loop list reaches 256 records / 4096 words then LIST_EXHAUSTED at stage GRAPHICS"
  - "check_profile8_cap_preservation: profile 8 keeps GRAPHICS_LIMIT at 0x05c02000 with 256 records / 4096 words"
  - "Phase 39 docs truth-up: implemented behavior, sole enforced list bound, appended fault values 23/24 at stage GRAPHICS"

affects: [40-per-sprite-priority, 41-guest-oracle, 42-proof-closure]

actuals:
  tokens: 3732
  tasks: 2
  commits: 2
  plan_head_before: "98ff2520b57e5c6a2a4c3780bbfbb2f5a85d8617"
  plan_head_after: "445a573a7e814d269fe8117f035f00d65abe047a"

tech-stack:
  added: []
  patterns:
    - "Cap split gated on is_command_profile and job == FETCH: the word cap selects the typed fault, no second bound"
    - "Reported-work-info counters: command_records is derived from the 4,096-word cap and never enforced"
    - "Guest-driven cap observation: self-loop and flat 256-record lists observed through public work info and fault ring"

key-files:
  created: []
  modified:
    - src/core.c
    - tests/command_profile_contract.c
    - docs/graphics-profile.md
    - docs/api-contract.md
    - .planning/STATE.md

key-decisions:
  - "The cap check splits on *category >= cap first: profile-9 FETCH raises LIST_EXHAUSTED, every other case keeps GRAPHICS_LIMIT; the transaction-unit cap stays a separate GRAPHICS_LIMIT check"
  - "No command_records bound is added; the record counter remains reported work info derived from the 4,096-word cap"
  - "Docs describe only implemented Phase 39 behavior: command-list control is done, per-sprite priority remains the Phase 40 target"

patterns-established:
  - "Profile-8 cap preservation is proven with a profile-8 indexed writer (CMDPMOD 0x0000) that reaches the same 256/4096 counts but keeps GRAPHICS_LIMIT"

requirements-completed: [CMD-03, CMD-04]

coverage:
  - id: D1
    description: "A profile-9 FETCH at the 4,096-word cap raises the distinct LIST_EXHAUSTED fault; profiles 1-8 and non-FETCH caps keep GRAPHICS_LIMIT; no command_records bound exists"
    requirement: CMD-03
    verification:
      - kind: integration
        ref: "build/headless/command_profile_contract#list_exhausted"
        status: pass
      - kind: integration
        ref: "build/headless/command_profile_contract#profile8_cap_preservation"
        status: pass
      - kind: integration
        ref: "python3 -I -c '...no-command-records-bound...'"
        status: pass
    human_judgment: false
  - id: D2
    description: "docs/graphics-profile.md and docs/api-contract.md state implemented Phase 39 command-list control, the 4,096-word cap as the sole enforced list bound, and appended faults 23/24 at stage GRAPHICS; full headless and sanitizer gates pass with profiles 1-7 at 0x13d34bad"
    requirement: CMD-04
    verification:
      - kind: integration
        ref: "python3 -I -c '...docs-truth-up-ok...'"
        status: pass
      - kind: integration
        ref: "./scripts/check.sh --headless (62 tests)"
        status: pass
      - kind: integration
        ref: "./scripts/check.sh --headless --sanitize (62 tests, no ASan/UBSan)"
        status: pass
    human_judgment: false

duration: 9min
completed: 2026-12-10
status: complete
---

# Phase 39 Plan 02: Cap Split and Contract Truth-Up Summary

**The 4,096-fetched-word cap is now the sole enforced list bound: a profile-9 FETCH at the cap raises LIST_EXHAUSTED while profiles 1-8 keep GRAPHICS_LIMIT, and the public docs state only the implemented Phase 39 behavior.**

## Performance

- **Duration:** 9 min
- **Started:** 2026-12-10T20:00:51Z
- **Completed:** 2026-12-10T20:09:35Z
- **Tasks:** 2
- **Files modified:** 5

## Accomplishments

- Split the graphics cap check so a profile-9 FETCH at 4,096 words raises `VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED`; every other cap and every non-FETCH job keeps `VS_GUEST_FAULT_GRAPHICS_LIMIT`.
- Added `check_list_exhausted`: a jump-assign self-loop reaches `command_records == 256` / `command_words == 4096` and faults `LIST_EXHAUSTED` at stage GRAPHICS with `pc_valid == 0` and `address_valid == 1`.
- Added `check_profile8_cap_preservation`: a 256-record profile-8 list without END still faults `GRAPHICS_LIMIT` at `0x05c02000`, proving the cap split is profile-gated.
- Truth-upped `docs/graphics-profile.md` (quota-table annotation, appended-fault prose, profile-9 contract) and `docs/api-contract.md` (profile-9 query row) to the implemented Phase 39 behavior and the sole-bound policy.
- The full headless gate passes with 62 tests and the sanitizer variant reports no memory error; profiles 1-7 keep `0x13d34bad`.

## Task Commits

Each task was committed atomically:

1. **Task 1: LIST_EXHAUSTED at the 4,096-word cap with no record-count bound** - `b57aea7` (feat)
2. **Task 2: Contract truth-up and the full headless and sanitizer gates** - `445a573` (docs)

**Plan metadata:** (this SUMMARY + STATE/ROADMAP commit)

## Files Created/Modified

- `src/core.c` - split the cap check into a category-cap fault split and a separate transaction-unit check
- `tests/command_profile_contract.c` - `sprite8` helper plus `check_list_exhausted` and `check_profile8_cap_preservation` cases (13 -> 15 cases)
- `docs/graphics-profile.md` - Phase 39 implemented-behavior statement, quota-table annotation, appended-fault prose (values 23/24, stage GRAPHICS, profiles 1-8 keep GRAPHICS_LIMIT)
- `docs/api-contract.md` - profile-9 query row states implemented command-list control and the two appended fault kinds
- `.planning/STATE.md` - trimmed back under the 80-line process brake (deviation fix)

## Decisions Made

- The category cap is checked before the transaction-unit cap, so a profile-9 FETCH at the word cap reports exhaustion rather than a generic transaction limit.
- `command_records` stays reported work info: the self-loop case proves 256 records are reachable only at 4,096 words, and no `command_records >= 256` check exists.
- Docs name the two appended fault values (23 `LINK_TARGET`, 24 `LIST_EXHAUSTED`) and keep per-sprite priority as the Phase 40 target.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Trimmed STATE.md under the 80-line process brake**
- **Found during:** Task 2 (full headless gate)
- **Issue:** `process_brakes_contract` failed with `FAIL: STATE is under 80 lines`; STATE.md was 81 lines after the Plan 39-01 completion commit, so the required `./scripts/check.sh --headless` gate could not pass.
- **Fix:** Merged the Budget-baseline and Residuals bullets and removed the redundant Phase 38 per-plan prose line, preserving all live content and the archive link (77 lines).
- **Files modified:** `.planning/STATE.md`
- **Verification:** `process_brakes_contract` passes; full headless gate passes with 62 tests.
- **Committed in:** `445a573` (part of Task 2 commit)

---

**Total deviations:** 1 auto-fixed (1 blocking)
**Impact on plan:** The trim is bookkeeping only and restores the documented short-digest brake; no behavior change and no scope creep.

## Issues Encountered

- The first full sanitizer run failed `original_graphics_game_contract` with `child_timeout` under `ctest -j 4`. Diagnosis: the known load-sensitive residual; the test passes isolated (12.46 s) and uses a non-profile-9 fixture, so the failure is unrelated to this plan. Per the diagnosis-bounded retry policy, one retry was run and the full sanitizer gate then passed (56.4 s, 62 tests, no ASan/UBSan diagnostics).

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- CMD-03 and CMD-04 are complete: an invalid target and list exhaustion are distinct typed faults, and the 4,096-word cap is the sole enforced list bound documented as model policy.
- Phase 40 (per-sprite priority) can build on the profile-9 command-list control; the docs already scope priority as its target.
- Full headless gate: 62/62 tests pass. Sanitizer gate: 62/62 tests pass. Profiles 1-7 hash to `0x13d34bad`.

---
*Phase: 39-command-list-control*
*Completed: 2026-12-10*

## Self-Check: PASSED

- `39-02-SUMMARY.md` exists.
- Task commits `b57aea7` and `445a573` are ancestors of HEAD.
