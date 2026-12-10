---
phase: 38-research-gate-contract-truth-up-and-profile-9-identity
plan: 03
subsystem: core-public-api-and-headless-contract-test
tags: [vdp1, vdp2, profile-9, command-record, per-sprite-priority, ctest, preservation-digest]

requires:
  - phase: 38
    plan: 01
    provides: the frozen BND-01 gate record whose literals this plan's query pins
  - phase: 38
    plan: 02
    provides: the 61-test headless baseline this plan moves to 62
  - phase: 34
    provides: the profile-8 enum/name/query recipe and the profiles 1-7 preservation digest

provides:
  - VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY = 9 and the direct-load-sh2-command-priority-provisional identity
  - vs_vdp1_command_profile_info and the exact-equality profile-9 vs_vdp1_command_profile_get query
  - command_profile_contract CTest with the 0x13d34bad profiles 1-7 digest guard
  - The deliberate 61 -> 62 headless count cascade

affects: [39-command-list-control, 40-per-sprite-priority, 41-original-guest-and-oracle, 42-proof-and-closure]

actuals:
  tokens: 7614
  tasks: 2
  commits: 2
  plan_head_before: 66d91ea5ddc71a887d59517a12a9b5fc44a5dd7a
  plan_head_after: 63afddd4b7a74cc0a7ab9f6412cc4fd4a6a7a171

tech-stack:
  added: []
  patterns:
    - Append-only profile enum with shared-predicate inheritance (profile 9 built on 8)
    - Required-pointer-first public query with exact-equality profile gate and caller storage preserved on refusal
    - Preservation digest as a regression guard over profiles 1-7 only
    - Deliberate one-line count cascade across CMake, the literal selection sets, the evidence count, README, qualification and STATE

key-files:
  created:
    - tests/command_profile_contract.c
  modified:
    - include/virtuasaturn/core.h
    - src/core.c
    - tests/profile6_contract.c
    - CMakeLists.txt
    - scripts/check.py
    - tests/qualification_evidence_contract.py
    - README.md
    - docs/qualification.md
    - .planning/STATE.md

key-decisions:
  - "Profile 9 is an append-only one-way identity built on profile 8; the enum value 9 and the name direct-load-sh2-command-priority-provisional are published."
  - "vs_vdp1_sprite_profile_get stays exact-equality profile 8; the new vs_vdp1_command_profile_get gates on exact equality to 9 and refuses 8, 10 and 99."
  - "The three shared predicates (is_sh2_profile, is_tile_profile, is_indexed_profile) include 9; no new command-profile predicate is added in Phase 38 because no command-list behavior exists for it to gate (deferred to Phase 39/40)."
  - "The profiles 1-7 preservation digest stays 0x13d34bad; profiles 8 and 9 are not added to the digest array and profile 9 is verified by explicit field assertions."
  - "The profile-9 query reports the pinned Phase 39-40 target contract, not behavior implemented in this phase; the struct and query comments state that."
  - "The headless count cascade moves 61 -> 62 in the evidence contract and README 57 -> 62, the Phase 38 qualification delta and the STATE budget baseline; no bound is raised."

patterns-established:
  - "A new profile query copies the profile-8 pointer-first/exact-equality refusal order and proves it with a 0xa5 sentinel plus memcmp."
  - "A new contract test repeats the FNV-1a preservation digest over profiles 1-7 without extending the digest to the new profile."

requirements-completed: [CMD-01, BND-02]

coverage:
  - id: D1
    description: "Profile 9 is a public enum, exact name and machine string built on profile 8, with a profile-9-only query that refuses every other profile and preserves caller storage."
    requirement: "CMD-01"
    verification:
      - kind: unit
        ref: "tests/command_profile_contract.c#query_contract"
        status: pass
      - kind: unit
        ref: "tests/command_profile_contract.c#identity"
        status: pass
    human_judgment: false
  - id: D2
    description: "Profiles 1-7 keep the 0x13d34bad preservation digest and the profile-8 sprite query still refuses profile 9."
    requirement: "CMD-01"
    verification:
      - kind: unit
        ref: "tests/command_profile_contract.c#preservation_digest"
        status: pass
      - kind: unit
        ref: "ctest --test-dir build/headless -R '^(command_profile_contract|profile6_contract|sprite_profile_contract|qualification_evidence_contract)$' --output-on-failure"
        status: pass
    human_judgment: false
  - id: D3
    description: "The headless gate registers command_profile_contract and every count literal moves 61 -> 62 with README at 62 tests."
    requirement: "BND-02"
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless (62 selected tests)"
        status: pass
      - kind: static
        ref: "python3 -I count-literal assertion over README.md, docs/qualification.md, .planning/STATE.md"
        status: pass
    human_judgment: false

duration: 24min
completed: 2026-12-10
status: complete
---

# Phase 38 Plan 03: Profile 9 Command-Record Identity and Query Summary

**Appended `VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY = 9` and `direct-load-sh2-command-priority-provisional` as a one-way public identity built on profile 8, added the exact-equality `vs_vdp1_command_profile_get` query pinned to the 38-GATE facts, registered `command_profile_contract`, and moved the headless count 61 -> 62 while keeping the profiles 1-7 `0x13d34bad` digest.**

## Performance

- **Duration:** ~24 min
- **Started:** 2026-12-10T17:41:00Z (approx.)
- **Completed:** 2026-12-10T18:05:32Z
- **Tasks:** 2
- **Files modified:** 10 (1 created, 9 modified)

## Accomplishments

- Appended `VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY = 9` after the profile-8 enum value with the provisional built-on-profile-8 comment, and added the `VS_VDP1_COMMAND_UNAVAILABLE_8BPP`, `..._CALL_RETURN` and `..._HARDWARE_TIMING` macros (`0x0001`, `0x0002`, `0x1000`).
- Added `vs_vdp1_command_profile_info` with every 38-GATE-pinned value and `vs_vdp1_command_profile_get`; the struct and query comments state that `command_list_available`, the JP fields and the priority fields are the Phase 39-40 target contract, not behavior implemented in this phase.
- Extended `is_sh2_profile`, `is_tile_profile` and `is_indexed_profile` to include 9, and inserted the exact-equality profile-9 branch before the profile-8 branch in both the name and machine chains. No new command-profile predicate is added in Phase 38.
- Implemented `vs_vdp1_command_profile_get` immediately after the sprite query: `VS_INVALID_ARGUMENT` for NULL, `VS_UNSUPPORTED` for any profile other than 9, assignment only after both checks, `VS_OK` for 9. The profile-8 sprite query is unchanged.
- Moved the profile-6 unknown-id literal from 9 to 10.
- Created `tests/command_profile_contract.c` with `query_contract`, `identity` and `preservation_digest` cases; it asserts the enum value, exact name, `built on profile 8`, every gate field, the refusal order with a `0xa5` sentinel, the sprite-query refusal, the inherited queries, destroys the created instance, and asserts the profiles 1-7 digest `0x13d34bad`.
- Registered `command_profile_contract` in CTest (`TIMEOUT 10`, `command_profile_contract: PASS`) and added it by hand to both `REQUIRED` and `HEADLESS`; the evidence contract now asserts `len(HEADLESS) == 62`.
- Moved README to "62 tests", added a "Headless count: 62" Phase 38 delta statement to `docs/qualification.md`, and updated the STATE budget baseline to 62 tests.

## Task Commits

Each task was committed atomically:

1. **Task 1: Land the profile-9 identity, query, registered test and gate selection** - `09e8954` (feat)
2. **Task 2: Guard the profiles 1-7 digest and move the doc count literals** - `63afddd` (test)

**Plan metadata:** committed after this SUMMARY (docs: complete plan).

## Files Created/Modified

- `include/virtuasaturn/core.h` - enum 9, three command-unavailable macros, `vs_vdp1_command_profile_info`, the query declaration and the target-contract comments.
- `src/core.c` - predicate extensions, profile-9 name/machine branches, `vs_vdp1_command_profile_get`.
- `tests/command_profile_contract.c` - new contract test (query, identity, preservation digest).
- `tests/profile6_contract.c` - unknown-id literal 9 -> 10.
- `CMakeLists.txt` - `command_profile_contract` registration with `TIMEOUT 10`.
- `scripts/check.py` - `command_profile_contract` in the literal `REQUIRED` and `HEADLESS` sets.
- `tests/qualification_evidence_contract.py` - `len(HEADLESS)` 61 -> 62 and the required-subset tuple.
- `README.md` - 57 -> 62 tests.
- `docs/qualification.md` - Phase 38 headless-count delta.
- `.planning/STATE.md` - budget baseline 61 -> 62 tests.

## Decisions Made

- The profile-9 identity is append-only and one-way; the profile-8 sprite query stays exact-equality 8 so the published profile-8 contract is not widened.
- The new query uses exact equality to 9 rather than a new predicate; the plan records that the command-profile predicate is deferred to Phase 39/40 where it will gate actual command-list behavior.
- The preservation digest remains a profiles 1-7 guard; profile 9 is proven by explicit field assertions instead of extending the digest.
- The query's command-list, JP and priority values are labelled as the Phase 39-40 target contract, matching 38-GATE.md's disposal of Open Question 5.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

- `build/headless` had to be re-configured (`cmake -S . -B build/headless -DVS_ENABLE_APPKIT=OFF -DVS_ENABLE_NATIVE_TESTS=OFF`) before the new `command_profile_contract` target existed; this is the normal CMake regeneration for a newly registered target, not a deviation or a bound change.

## User Setup Required

None - no external service configuration required.

## Threat Flags

None. The new query is the plan's threat surface and is mitigated as planned: exact-equality profile gate (T-38-07), pointer-first refusal (T-38-08), caller storage preserved on refusal (T-38-09), append-only enum asserted numerically (T-38-10), unchanged profile-8 sprite query (T-38-11), and the atomic count cascade (T-38-12). No new network, auth, file-access or schema surface was added.

## Known Stubs

None. The command-list/JP/priority fields are a declared, gate-pinned target contract with real values, not unwired placeholders; the struct and query comments say they are implemented by Phases 39-40.

## Next Phase Readiness

- CMD-01 is satisfied: profile 9 is a public enum, name and query built on profile 8, and profiles 1-8 preserve behavior and the `0x13d34bad` digest except the deliberate profile-6 9 -> 10 literal.
- BND-02's README count clause is satisfied: README says 62 tests and the headless gate selects 62.
- `./scripts/check.sh --headless` passes the 62-test selection (build 4.55 s, CTest 25.27 s); the focused selection passes all four tests. No time, size or tick bound was raised.

---

*Phase: 38-research-gate-contract-truth-up-and-profile-9-identity*
*Completed: 2026-12-10*

## Self-Check: PASSED

- FOUND: `tests/command_profile_contract.c`
- FOUND: `.planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-03-SUMMARY.md`
- FOUND: commit `09e8954`
- FOUND: commit `63afddd`
