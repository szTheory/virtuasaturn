---
phase: 23-proof-and-qualification
plan: "02"
subsystem: testing
tags: [C, SH-2, assembly, profile-6, CTest, CMake]
requires:
  - phase: 23-proof-and-qualification
    provides: 23-01 public CPU-state query and bounded developer runner
provides:
  - Original assembly exception guest and compiled-C guest proof through the public CLI
  - Three one-field rejection controls and a bounded, confined proof report
affects: [phase-23-03, phase-23-05, headless-verification]
actuals:
  tokens: 11965
  tasks: 2
  commits: 1
plan_head_before: 367950cfbe23d713596d529aa537f7fc25b4b7e0
plan_head_after: ab0e14d73c1fdcc16c7ff9cf672f323710ea6b4c
tech-stack:
  added: []
  patterns: [source-layout-pinned assembly fixture, double-build image identity, one-field negative controls]
key-files:
  created: [tests/fixtures/profile6-exception/program.s, tests/fixtures/profile6-exception/expected.json]
  modified: [scripts/build_sh2_kernels.py, CMakeLists.txt, scripts/check.py, tests/qualification_evidence_contract.py, tests/kernels/README.md, README.md]
key-decisions:
  - "Keep the independently authored exception words unchanged and make the guest realize its stated SR precondition."
  - "Publish the proof report only after both positive paths and all three isolated negative controls pass."
patterns-established:
  - "Assembly proof fixtures pin source layout, vector entries and image digests before any public-runner invocation."
  - "Negative controls change exactly one expected field and assert the exact comparison reason."
requirements-completed: [PRF-01]
coverage:
  - id: D1
    description: "An original assembly guest selects the TRAPA, general-illegal and slot-illegal vectors, records each stacked PC/SR and returns to controlled continuations through the public runner."
    requirement: PRF-01
    verification:
      - kind: integration
        ref: "ctest --test-dir build/headless -j 1 --fixture-exclude-any '.*' -R '^profile6_guest_proof$' --no-tests=error --output-on-failure"
        status: pass
    human_judgment: false
  - id: D2
    description: "A separately authored compiled-C guest matches a fresh sanitized host oracle on all 17 result words through the same public runner."
    requirement: PRF-01
    verification:
      - kind: integration
        ref: "build/headless/profile6-proof/profile6-proof.json compiled_c.host_words == run.words"
        status: pass
    human_judgment: false
  - id: D3
    description: "Wrong handler marker, wrong saved PC and one altered C word each fail their own comparison; an unrelated control fails closed."
    requirement: PRF-01
    verification:
      - kind: integration
        ref: "build/headless/profile6-proof/profile6-proof.json controls: wrong_vector, wrong_saved_pc, altered_c_result, reason_guard"
        status: pass
    human_judgment: false
duration: 15min active (resumed after a paused first run)
completed: 2026-12-08
status: complete
---

# Phase 23 Plan 02: Public-runner guest proof

**The public developer route now observes original exception frames and a compiled-C result, and rejects three deliberate one-field errors.**

## Performance

- **Duration:** About 15 minutes of active work across a paused run
- **Started:** 2026-12-06T01:12:00Z (initial run after the launch review)
- **Completed:** 2026-12-09T00:35:00Z
- **Tasks:** 2
- **Files modified:** 8

## Accomplishments

- Added an original freestanding SH-2 assembly guest that exercises `TRAPA #32`, the Phase 22 literal invalid word `0x0000`, and `TRAPA #33` in the slot of a taken `BRA`, recording distinct handler, stacked PC/SR, return and final markers at `0x06020000`.
- Added `--verify-profile6-proof` to `scripts/build_sh2_kernels.py`: two independent assembly builds, ELF entry/section/layout/vector checks, equal image digests, the 4,096-byte cap, and one admitted public runner path with both headless cache switches positively OFF.
- Ran the existing `tests/kernels/noncontrol_results.c` guest through the same public CLI and compared all 17 words with a fresh sanitized host build.
- Added the three required negative controls (handler marker, saved PC, one C word) plus a fail-closed reason guard, and published `profile6-proof.json` only after everything passes.
- Registered `profile6_guest_proof` as a fixture-free CTest with the existing 10-second timeout and `vs_build_tree` lock; pinned it in the headless allowlist and the 43-entry validator invariant.
- Documented reproducibility, guest-versus-host interpretation and the manual/project-model source of each exception expectation in `tests/kernels/README.md`.

## Task Commits

The implementation was present together in the shared working tree when execution resumed and was committed as one scoped change:

1. **Task 1: Prove both original guests through the bounded public runner** — `ab0e14d` (`feat`)
2. **Task 2: Demonstrate independent rejection of incorrect proof values** — `ab0e14d` (`feat`)

**Plan metadata:** the summary and launch-review artifacts are committed separately (`docs`).

## Files Created/Modified

- `tests/fixtures/profile6-exception/program.s` — Original exception guest with a fixed source layout and vector table.
- `tests/fixtures/profile6-exception/expected.json` — Independently authored words, final CPU fields and source references.
- `scripts/build_sh2_kernels.py` — Bounded proof admission, public-runner calls, strict comparators and report publication.
- `CMakeLists.txt` — `profile6_guest_proof` registration.
- `scripts/check.py`, `tests/qualification_evidence_contract.py` — Headless allowlist, 43-entry count and lock-group membership.
- `tests/kernels/README.md` — Proof reproducibility, interpretation and evidence sources.
- `README.md` — Corrected headless test count from 41 to 43.

## Decisions Made

- The fixture keeps its independently authored `0x000000f0` expected SR and the guest is corrected to actually enter the exceptions with T clear. This preserves the oracle rather than fitting it to observed output.
- The proof report is published exclusively, after both positive paths and all controls pass; a stale report is removed before the run.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Guest left the T bit set, so every exception saved SR `0x000000f1`**
- **Found during:** Task 1's first proof run
- **Issue:** The 17-iteration result-clear loop ends with `dt r5`, which sets T on the final decrement; the following `bf` is not taken and the trailing `nop` leaves T set. The independently authored expectation `0x000000f0` therefore failed at `trap_saved_sr`, and the run stopped before publishing a report.
- **Fix:** Replaced the loop's trailing `nop` with `clrt`. Under Phase 22 D-01 the instruction after a not-taken `BF/S` executes as ordinary flow, so T is cleared without changing any address, instruction size or expected word. Re-pinned `guest_source_sha256` in `expected.json`.
- **Files modified:** `tests/fixtures/profile6-exception/program.s`, `tests/fixtures/profile6-exception/expected.json`
- **Verification:** The targeted plain selection passed 3/3; both positive paths and all three controls then passed in the plain and focused sanitizer trees. The launch-sensitive files (`CMakeLists.txt`, `scripts/check.py`, `tests/qualification_evidence_contract.py`) kept their reviewed digests.
- **Committed in:** `ab0e14d`

**2. [Rule 3 - Blocking verification] README headless test count was stale**
- **Found during:** Wave-gate review
- **Issue:** `README.md` said 41 headless tests, but the gate selects and runs 43 (`HEADLESS` in `scripts/check.py`); it was already two behind at the start of the plan.
- **Fix:** Corrected the count to 43.
- **Files modified:** `README.md`
- **Verification:** The headless evidence record reports `costs.counts.tests == 43` and a passing run.
- **Committed in:** `ab0e14d`

**Total deviations:** 2 auto-fixed issues (Rule 1: 1, Rule 3: 1)
**Impact on plan:** Both fixes preserve the approved scope; the expected words remain the pre-execution oracle and the documentation now matches the actual selection.

## Issues Encountered

- The initial proof run stopped after building both images with `profile6_proof_assembly_word:trap_saved_sr`; the T-bit guest defect above explained it, and no CPU behavior was changed.
- The 23-02 launch review was clean/GO and its seven reviewed digests matched the working tree. The two fixture files changed after that review to fix the guest; the launch and selection paths it reviewed were not modified.

## Verification

- Plain targeted selection: 3/3 passed — `qualification_evidence_contract` 0.99 s, `profile6_guest_proof` 0.39 s, `sh2_kernel_oracle` 1.22 s.
- Full wave gate `./scripts/check.sh --headless`: pass, 43 tests, 7 native tests listed as not run, non-canonical record.
- Focused sanitizer selection: 8/8 passed in 6.96 s after `-N` and JSON registry inspection showed 8 fixture-free tests with 10-second timeouts.
- Proof report (plain): `status: pass`; controls `wrong_vector` rejected at `profile6_proof_assembly_word:trap_handler`, `wrong_saved_pc` at `profile6_proof_assembly_word:trap_saved_pc`, `altered_c_result` at `profile6_proof_c_word:4`, `reason_guard` failed closed.
- Proof report (sanitizer): `status: pass` with the same control outcomes and the `build/headless-sanitize/virtuasaturn-sh2-run` identity.
- Identities: guest source `60a9fd6f…b700d91`, expectations `269e8443…acc7e00`, assembly image `7d9f64f6…10b87a`, compiled-C image `a9b22ab8…1446c22`, plain runner `45d39b70…3d066a`.
- `git diff --check` clean.

> Correction (2026-12-09, folded debt W7 in Phase 24): the historical
> plain-runner digest `45d39b70…3d066a` above is retained exactly as recorded
> when this plan completed. The retained proof report records the current runner
> digest `536140a9…`. This dated note corrects the record forward; the
> historical line is not rewritten.

## User Setup Required

None.

## Next Phase Readiness

Plan 23-02 is complete. Plan 23-03 can proceed because the shared `tests/qualification_evidence_contract.py` edits are now integrated. Plan 23-05 still owns the frozen-source plain/focused sanitizer ladder, installed evidence, security audit and final qualification record. No native authority was used.

## Self-Check: PASSED

---
*Phase: 23-proof-and-qualification*
*Completed: 2026-12-08*
