---
phase: 06-direct-load-profile-and-sh-2-tracer
plan: "02"
subsystem: emulator-core
tags: [c17, sh-2, direct-load, workram-h, delay-slots, bounded-execution]

requires:
  - phase: 06-01
    provides: Admitted original SH-2 tracer source, pinned local toolchain, final map and literal public execution slice
provides:
  - Profile-gated SH-2 arithmetic, memory, comparison, branch, delay-slot and fault behavior for the direct-load profile
  - Literal and assembled public-path evidence for loader bounds, aliases, work limits, refusals and overflow
  - Direct-load API contract for the admitted 1 MiB windows, 64 KiB image and stack policy, and synthetic instruction ticks
affects: [06-03, direct-load-profile, sh-2-tracer]

actuals:
  tokens: 17757
  tasks: 1
  commits: 2
plan_head_before: 4aa85d43d660c3050ed0a816a0c7b262648235d9
plan_head_after: 4b6914c1e428559b6f224eb7101625fcee49541b

tech-stack:
  added: []
  patterns: [profile-gated generic decoder, preflight-before-commit memory effects, latched delayed-branch state, independent guest-result oracles]

key-files:
  created:
    - .planning/milestones/v1.1-phases/06-direct-load-profile-and-sh-2-tracer/06-02-tdd-red-evidence.json
  modified:
    - include/virtuasaturn/core.h
    - src/core.c
    - tests/direct_load_contract.c
    - tests/execution_overflow.c
    - docs/api-contract.md
    - tests/fixtures/sh2-tracer/program.s
    - tests/fixtures/sh2-tracer/manifest.json

key-decisions:
  - "Keep one private decoder and CPU state; gate the added forms and delayed-branch behavior to VS_PROFILE_DIRECT_LOAD."
  - "Implement signed CMP/GE according to Renesas SH-2 Software Manual Rev. 5.00 §6.1.16: T is set when signed Rn >= Rm."
  - "Keep PC-relative loads and SLEEP in a delay slot typed unsupported; branch/control instructions in a slot have their own fault kind."
patterns-established:
  - "Validate full bus spans before reading or committing a store, and stage slot state until the instruction succeeds."
  - "Check complete advance-budget overflow before no-image, waiting, fault or pending-slot handling."

requirements-completed: [PROF-03, LOAD-01, CORE-05, CORE-06]
coverage:
  - id: D1
    description: Direct-load profile metadata, copied image bounds, initial/reset state, alias reads and refusal postconditions.
    requirement: LOAD-01
    verification:
      - kind: unit
        ref: "ctest --test-dir build/native -R '^(direct_load_contract|profile_contract)$'"
        status: pass
      - kind: unit
        ref: "ctest --test-dir build/sanitize -R '^(direct_load_contract|profile_contract)$'"
        status: pass
    human_judgment: false
  - id: D2
    description: Original admitted tracer produces independent guest-memory results through the public API, including an advance split after its delayed branch.
    requirement: CORE-05
    verification:
      - kind: integration
        ref: "build/native/direct_load_contract --fixture build/native/fixtures/sh2-tracer/program.bin"
        status: pass
      - kind: integration
        ref: "build/sanitize/direct_load_contract --fixture build/native/fixtures/sh2-tracer/program.bin"
        status: pass
    human_judgment: false
  - id: D3
    description: Direct-load attempts, instruction/tick overflow, terminal-state refusal, faulting slots and bounded request behavior are exact and preserve state.
    requirement: CORE-06
    verification:
      - kind: unit
        ref: "build/native/execution_overflow and required six-test native CTest set"
        status: pass
      - kind: unit
        ref: "build/sanitize/execution_overflow and required six-test sanitizer CTest set"
        status: pass
    human_judgment: false

duration: 40min
completed: 2026-11-10
status: complete
---

# Phase 6 Plan 02: Direct-load Profile and SH-2 Tracer Summary

**The direct-load profile now executes the admitted SH-2 subset with bounded memory, delayed branches, typed faults and exact synthetic instruction accounting.**

## Performance

- **Duration:** 40 minutes
- **Started:** 2026-11-10T17:09:16Z
- **Completed:** 2026-11-10T17:49:16Z
- **Tasks:** 1
- **Files modified:** 8, including the committed TDD evidence record

## Accomplishments

- Added profile-gated `ADD`, `CMP/EQ`, signed `CMP/GE`, byte/word/longword access, PC-relative loads, `BT`/`BF`, `BRA`/`BSR`, `JSR`/`RTS`, and delayed-slot execution through the existing private CPU and decoder.
- Added distinct appended faults for illegal control flow in a delay slot and deliberately unsupported instructions. Faulting instructions retain no partial effects; completed branch/link effects remain latched if the slot faults.
- Exercised the admitted 296-byte assembled tracer through public load, advance and copied-read APIs. Its 14 independent result words, cache-through alias, and `SLEEP` stop match after 94 attempts; the 52+42 split produces the same output and total.
- Covered loader endpoints and cap, zero-length reads, alias identity, reset/reload behavior, result sentinels, 4096/4097 budgets, `UINT64_MAX` tick/instruction preflight, and no-image/running/waiting/faulted/pending-slot preservation.
- Documented the selected software map and exact subset, synthetic scheduling, validation order, delay-slot behavior and remaining boot/hardware limits in `docs/api-contract.md`.

## TDD Gate Compliance

- **RED:** `f717395` added the independent assembled-path expectation and evidence. Before implementation, the public test failed at `0x0600400e` on the first unsupported `MOV.B` store (`0x2430`), after fixture loading and test execution succeeded. `06-02-tdd-red-evidence.json` records the target TAP assertion and semantic assessment.
- **GREEN:** `4b6914c` implements the profile-gated subset. The admitted binary passes with the independent literal results and 94-attempt count; literal, overflow, legacy and sanitizer checks pass.

## Task Commits

1. **Task 1 RED: failing assembled tracer expectation** — `f717395` (`test`)
2. **Task 1 GREEN: direct-load SH-2 tracer semantics and fixture oracle correction** — `4b6914c` (`feat`)

The summary/state/roadmap bookkeeping is committed separately after self-check.

## Files Created/Modified

- `include/virtuasaturn/core.h` — Appended fault kinds without changing existing enum values; documented profile-specific counter fields.
- `src/core.c` — Added profile-gated instruction semantics, WorkRAM-H width/alignment checks, and latched delayed-branch handling.
- `tests/direct_load_contract.c` — Added assembled and literal public-path tests, boundary/refusal checks, signed comparison vectors and distinct fault classifications.
- `tests/execution_overflow.c` — Added direct-load tick/instruction overflow and terminal/pending/faulting-slot state-preservation checks.
- `docs/api-contract.md` — Documented the direct-load model and unsupported boundaries.
- `tests/fixtures/sh2-tracer/program.s` and `manifest.json` — Corrected fixture operand order and refreshed source, opcode, binary and ELF identities.
- `.planning/milestones/v1.1-phases/06-direct-load-profile-and-sh-2-tracer/06-02-tdd-red-evidence.json` — Recorded the pre-implementation RED observation.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Corrected all contradictory CMP/GE fixture operands**

- **Found during:** Task 1 assembled-path execution and source review.
- **Issue:** All three original `CMP/GE` uses contradicted their intended taken/non-taken `BT`/`BF` paths. Renesas SH-2 Software Manual Rev. 5.00 §6.1.16 defines `CMP/GE Rm,Rn` as setting T when signed `Rn >= Rm`; each operand pair was reversed relative to its surrounding branch assertion.
- **Fix:** Reviewed every CMP/GE use, changed the two true-condition checks to `cmp/ge r5,r3` and the false-condition check to `cmp/ge r3,r5`, documented the independent signed-value outcomes, and refreshed opcode and image hashes. CPU semantics remain `Rn >= Rm`.
- **Evidence:** The corrected source admission reports 296 bytes and four passing negative controls. Independent signed literal vectors verify the `-128 < 2147483647` and `-1 >= -128` paths. The actual binary passes whole and 52+42 chunked execution with 14 expected words and 94 attempts.
- **Files modified:** `tests/fixtures/sh2-tracer/program.s`, `tests/fixtures/sh2-tracer/manifest.json`, `tests/direct_load_contract.c`.
- **Verification:** Native and ASan/UBSan direct-load and required CTest runs pass.
- **Committed in:** `4b6914c`.

**Total deviations:** 1 auto-fixed Rule 1 fixture-oracle defect.
**Impact on plan:** Required to make the fixture's assertions agree with the primary manual and independently expected signed values; no game-specific core behavior or scope was added.

## Verification

- `python3 scripts/build_sh2_tracer.py --output-dir build/native/fixtures/sh2-tracer --verify --self-test` — admitted 296-byte image and map; four negative controls passed. Image SHA-256 `80482798a2680b99d02015267fb699be1138410a5f67f0ea7de148922a61b37c`; ELF SHA-256 `830cf4110ce669e9206d9f995b9978a310491d6ba73f28a5e78003ebf950ca09`.
- Required native registration assertion and six-test CTest set — passed; direct-load, overflow, execution, shared-machine, profile and output-capability tests are each registered once.
- Targeted ASan/UBSan builds and the same six-test set — passed. The assembled fixture also passed in the sanitized executable.
- `git diff --check` — passed before commit.

## Issues Encountered

None remaining. The fixture mismatch was corrected and all affected whole, chunked and fault paths were rerun.

## User Setup Required

None.

## Next Phase Readiness

Plan 06-03 can add its public headless-runner evidence and fixture README, reconcile the full canonical native/sanitizer artifacts, and perform the independent source/security review. This plan does not qualify normal Saturn boot, hardware timing, gameplay, broad-host behavior, firmware/media rights or publication. Phase 6 remains in progress; EVID-02 and PLAY requirements remain pending.

---
*Phase: 06-direct-load-profile-and-sh-2-tracer*
*Completed: 2026-11-10*

## Self-Check: PASSED

- Summary file exists and the three coverage entries validate with no classification errors.
- RED commit `f717395` and GREEN commit `4b6914c` are ancestors of HEAD.
- The plan ledger measures 2 commits from `plan_head_before` through `plan_head_after`.
