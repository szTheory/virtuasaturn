---
phase: 03-shared-machine-interaction-evidence
verified: 2026-11-10T07:36:00Z
status: passed
score: 10/10 must-haves verified
covered_files:
  - .planning/milestones/v1.0-phases/03-shared-machine-interaction-evidence/03-01-PLAN.md
  - .planning/milestones/v1.0-phases/03-shared-machine-interaction-evidence/03-01-SUMMARY.md
  - .planning/milestones/v1.0-phases/03-shared-machine-interaction-evidence/03-02-PLAN.md
  - .planning/milestones/v1.0-phases/03-shared-machine-interaction-evidence/03-02-SUMMARY.md
  - CMakeLists.txt
  - README.md
  - cmake/VirtuaSaturnConfig.cmake.in
  - docs/api-contract.md
  - docs/qualification.md
  - include/virtuasaturn/core.h
  - scripts/check.py
  - scripts/check.sh
  - src/core.c
  - src/headless.c
  - tests/execution_contract.c
  - tests/execution_overflow.c
  - tests/fixtures/shared-interaction/README.md
  - tests/fixtures/shared-interaction/encode.py
  - tests/fixtures/shared-interaction/manifest.json
  - tests/fixtures/shared-interaction/program.s
  - tests/installed/CMakeLists.txt
  - tests/installed/consumer.c
  - tests/installed_consumer.py
  - tests/interaction_record.py
  - tests/profile_contract.c
  - tests/shared_machine_contract.c
covered_digest: "v4:sha256:2fc27481208a69c45495073dbcbf0ebf2f1cdd2221b7b95f3a01f8590dd1c54c"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: "10/10"
  gaps_closed: []
  gaps_remaining: []
  regressions: []
decision_coverage:
  honored: 0
  total: 0
  not_honored: []
---

# Phase 3: Shared-Machine Interaction Evidence — Verification Report

**Phase Goal:** As a core developer, I want to reproduce source-justified dual-SH-2/SCU and logical-input observations, so that I can verify interactions and detect deliberately invalid evidence.
**Verified:** 2026-11-10T05:32:53Z  
**Status:** passed

## User Flow Coverage

| Step | Expected | Evidence | Status |
|---|---|---|---|
| Run the local check | Native build and registered checks execute | `./scripts/check.sh`; all 9 CTests passed | ✓ |
| Observe the interaction proof | Three fresh runner processes report matching guest results and work | CTest evidence: values `7,32767,4294934529,5,7`; 20 synthetic timestamps, 27 instructions, 1 transfer; repeatability passed | ✓ |
| Detect deliberately invalid evidence | Real process failures reach the expected classifier and cannot pass | 15 controls passed, including wrong expectation, malformed/missing output, timeout, guest fault, crash, harness failure, skipped/absent evidence | ✓ |
| Verify the outcome | Interactions are reproducible and invalid evidence is detected | `headless_interaction_record` report status `PASS`; required skip/absence probes classify `INCOMPLETE` | ✓ |

## Goal Achievement

Roadmap criteria and both plans' `must_haves.truths` were merged and deduplicated into ten truths. All pass; the roadmap criteria are represented below.

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | Both SH-2 contexts execute against shared instance memory through the common decoder; the direct Phase 2 profile retains its behavior. | ✓ VERIFIED | `src/core.c`; passing `execution_contract` and `shared_machine_contract` CTests. |
| 2 | The diagnostic transfers actual guest-produced WorkRAM-H bytes to VDP1 VRAM, then guest code stores observed values with independent expectations and stated model limits. | ✓ VERIFIED | `tests/shared_machine_contract.c`; fixture listing and source rationale in `tests/fixtures/shared-interaction/manifest.json` and `03-SCU-RESEARCH.md`. |
| 3 | Guest-observed MOV.W sign extension and current-PC `A+4` PC-relative MOV.L semantics match independent literals. | ✓ VERIFIED | `isa_literals` cases in `tests/shared_machine_contract.c`; runner values match the manifest. |
| 4 | Fixed logical input states are sampled at named synthetic timestamps and guest reads store those observations. | ✓ VERIFIED | `causal_mutations` in `tests/shared_machine_contract.c`; runner records input result `5`. |
| 5 | Time partitioning and work counts are deterministic; refused requests preserve state and caller outputs. | ✓ VERIFIED | `partitions_and_ownership`, `admission_atomicity`, and `execution_overflow` tests passed. |
| 6 | Reset and separate instances isolate CPU, RAM, VRAM, queued input and SCU state; raw A/V remains explicitly unavailable. | ✓ VERIFIED | `reset_load_and_isolation`, `output_capabilities`, and legacy profile tests passed. |
| 7 | The public headless path runs the authored image from fresh state and records guest semantics separately from synthetic time/work. | ✓ VERIFIED | Current `headless_interaction_record` output contains three complete records; `src/headless.c` uses public API calls and reads guest result RAM. |
| 8 | Three isolated runs match on semantics, time/work, input, SCU and implemented output fields; repeatability is not hardware accuracy. | ✓ VERIFIED | Current CTest report: three `pass` runs, repeatability `true`; manifest records hardware/timing limits. |
| 9 | Wrong expectations, missing/malformed output, timeout, guest failure, crash and harness failure are distinguished; required skip/absence never passes. | ✓ VERIFIED | All 15 actual controls reached expected classifications; skip/absence aggregate to `INCOMPLETE`. Firmware/retail boot is bypassed by this profile and remains unqualified. |
| 10 | Records identify build/profile/content/rights/recipe/input/time/expectation origin and unsupported behavior without publishing private paths; collection is bounded and legacy checks remain green. | ✓ VERIFIED | Current report's provenance/admission/privacy/late-failure controls passed; 8 child privacy cases passed; all 9 native CTests passed. |

**Score:** 10/10 truths verified (0 present, behavior-unverified).

## Required Artifacts

| Artifact | Status | Evidence |
|---|---|---|
| `include/virtuasaturn/core.h` | ✓ VERIFIED | Separate shared profile and bounded copied input/SCU API; used by core, runner and public tests. |
| `src/core.c` | ✓ VERIFIED | Shared scheduler, two contexts, common decoder, bounded memory translation and transfer; public API tests pass. |
| `tests/shared_machine_contract.c` | ✓ VERIFIED | Literal causal, input, ISA, refusal, reset, partition and fault tests; registered and passed. |
| `tests/execution_overflow.c` | ✓ VERIFIED | Shared and direct overflow boundaries; registered and passed. |
| `docs/api-contract.md` | ✓ VERIFIED | Documents both profile names, limits, refusals and unsupported behavior. |
| `src/headless.c` | ✓ VERIFIED | `--interaction` uses public shared load/schedule/advance/read calls and a complete success predicate. |
| `tests/fixtures/shared-interaction/program.s` | ✓ VERIFIED | Original 152-byte producer/consumer listing with source-annotated instructions. |
| `tests/fixtures/shared-interaction/manifest.json` | ✓ VERIFIED | Pinned fixture identity, independent values, direct source URLs, provenance, rights and limits. |
| `tests/interaction_record.py` | ✓ VERIFIED | Bounded collection, strict validation, real classifier, repeatability and negative controls; CTest passes. |
| `CMakeLists.txt` | ✓ VERIFIED | Builds fixture and registers `headless_interaction_record` and `shared_machine_contract`. |

Artifact query result: plan 03-01 **5/5**, plan 03-02 **5/5** passed. Key-link query result: **3/3** for each plan.

## Key Link Verification

| From | To | Via | Status |
|---|---|---|---|
| `tests/shared_machine_contract.c` | `include/virtuasaturn/core.h` | Public create/load/schedule/advance/read calls | ✓ WIRED |
| `src/core.c` | WorkRAM-H and VDP1 VRAM | Due SCU event reads current source bytes and copies them | ✓ WIRED |
| `src/core.c` | Guest-stored input observations | Input phase updates latch before CPU dispatch | ✓ WIRED |
| `src/headless.c` | `include/virtuasaturn/core.h` | Shared load, input/SCU admission, finite advance and result reads | ✓ WIRED |
| `tests/interaction_record.py` | `virtuasaturn-headless` | Fresh subprocesses and shared actual classifier | ✓ WIRED |
| `CMakeLists.txt` | `tests/interaction_record.py` | Native and sanitizer CTest registration | ✓ WIRED |

## Data-Flow Trace

| Data | Source to observation | Status |
|---|---|---|
| SCU result | Guest stores to WorkRAM-H → scheduled transfer copies current bytes to VRAM → slave loads words and stores guest RAM → runner reads result RAM | ✓ FLOWING |
| Logical input | Scheduled event → latch update before CPU dispatch → guest load/store → runner reads guest RAM | ✓ FLOWING |

## Behavioral Spot-Checks

| Command | Result |
|---|---|
| `./scripts/check.sh` | PASS; fresh native build and all 9 CTests, including shared API behavior, runner evidence, and Phase 1/2 regressions. CTest took 4.25 seconds. |

## Probe Execution

No separate `scripts/*/tests/probe-*.sh` was declared or found. The aggregate skip/absence probes run through the retained `headless_interaction_record` test and were observed as `INCOMPLETE` with nonzero child status.

## Requirements Coverage

| Requirement | Status | Evidence |
|---|---|---|
| CORE-04 | ✓ SATISFIED | Two-context shared-memory diagnostic, actual bounded SCU transfer and independent source rationale. |
| INPUT-01 | ✓ SATISFIED | Fixed logical input events at timestamps 0 and 12; guest stores the sampled value. |
| RUN-02 | ✓ SATISFIED | Three fresh records match semantics and deterministic work/output fields; no hardware accuracy claim. |
| RUN-03 | ✓ SATISFIED | Actual controls cover wrong expectation, absent/malformed output, timeout, guest failure, crash and harness failure; required skip/absence is incomplete. Boot is bypassed and unqualified. |
| RUN-04 | ✓ SATISFIED | Complete machine-readable identity, provenance/rights, recipe, input/time, expectation origin and qualification limits; private text is omitted. |

No phase-mapped requirement is orphaned.

## Test Quality Audit

| Test file | Linked requirements | Active | Disabled | Assertion/provenance assessment | Verdict |
|---|---|---:|---:|---|---|
| `tests/shared_machine_contract.c` | CORE-04, INPUT-01 | Yes | 0 | Literal expected guest bytes, mutation/partition/refusal behaviors, independent A+4 and MOV.W cases | PASS |
| `tests/execution_overflow.c`, `tests/profile_contract.c` | CORE-04, INPUT-01 | Yes | 0 | Value-level overflow, profile and unavailable-output assertions | PASS |
| `tests/interaction_record.py` | RUN-02, RUN-03, RUN-04 | Yes | 0 | Three real processes, literal expected values/manual rationale, actual classifier controls and provenance mutations | PASS |

No circular expected-value generation or disabled requirement tests found. Source/manual review establishes semantic rationale only; it is not physical hardware evidence.

## Anti-Patterns Found

None. No debt markers, placeholders or empty user-visible implementations were found in the phase implementation files.

## Human Verification Required

None. The phase is a headless core/evidence foundation and its observable acceptance behavior is covered by automated native checks. Hardware, firmware/retail boot, SMPC, actual SCU register programming, interrupt resume, rendering and hardware timing remain explicitly unqualified rather than implied by this pass.

## Decision Coverage

No trackable decisions in CONTEXT.md (`honored: 0`, `total: 0`; non-blocking).

## Gaps Summary

No blocking gaps. Verification establishes the authored synthetic diagnostic and evidence harness on the current native host only. It does not establish Saturn hardware timing or compatibility.

---

_Verified: 2026-11-10T05:32:53Z_  
_Verifier: gsd-verifier_


## Final-state revalidation — 2026-11-10T07:36:00Z

**Status: passed.** Original dated sections above remain historical evidence; statements such as “no guest execution” describe the earlier slice, not the final checkout. This revalidation supersedes their current-state interpretation and binds the frontmatter fingerprint to the final source. Previous verification: 2026-11-10T05:32:53Z; previous score 10/10; no gaps or regressions. All 10/10 previously established truths remain VERIFIED, with zero behavior-unverified items or overrides.

Fresh verifier `./scripts/check.sh` exited 0: all twelve named CTests ran and passed, including the earlier lifecycle/profile/output/execution/shared/media/persistence behavior and the independent installed consumer. Whole native check: 4.715406s; CTest: 4.162749s. The retained final-code sanitizer result reports 9.858806s and twelve passing, unskipped tests. Independently checked all 27 recorded source identities, built archive/headless/CTest-result identities, and installed-result hash against current files in both modes: no mismatches. Sanitizer evidence was reused, not rerun.

| Requirement | Source Plan | Description | Status | Current source and behavioral evidence |
|---|---|---|---|---|
| CORE-04 | 03-01 | A diagnostic observes shared-memory ordering across both SH-2 execution contexts and one explicitly modeled SCU DMA or interrupt interaction through the common scheduler; expectations cite independent source rationale. | ✓ SATISFIED | shared_machine_contract causal_path/causal_mutations/isa_literals and original shared rationale; real guest-produced WorkRAM-H bytes reach VRAM and guest stores, with 20/27/1 installed predicate. |
| INPUT-01 | 03-01 | A caller can supply fixed logical digital-pad state at named guest-time sampling boundaries and reproduce its guest-visible observations. | ✓ SATISFIED | Copied input events at 0/12 update latch before guest dispatch; causal_mutations tests timing and value changes; headless and installed guest result is 5. |
| RUN-02 | 03-02 | Repeated isolated runs with identical profile/content/input/budget produce matching semantic results and deterministic implemented raw outputs, without promoting repeatability to hardware accuracy. | ✓ SATISFIED | headless_interaction_record runs three fresh processes and compares declared deterministic fields; shared/installed whole-versus-partition tests agree. Repeatability remains distinct from hardware accuracy. |
| RUN-03 | 03-02 | The evidence harness distinguishes wrong expectations, missing/malformed output, timeout, boot/guest failure, crash and harness failure through deliberate negative controls; skipped evidence cannot pass. | ✓ SATISFIED | interaction_record failure_controls uses actual wrong/missing/malformed/deadline/guest-fault/crash/harness paths; required skip/absence is INCOMPLETE; direct controls and installed missing-artifact/wrong-value checks also pass. |
| RUN-04 | 03-02 | Each run records build, profile, content provenance, input schedule, time bounds, expected-result origin and unsupported behaviors without protected content or private paths. | ✓ SATISFIED | Strict runner/enriched schema, pinned manifests and actual runner digest cover build/profile/content/rights/input/time/origin/limits; admission/privacy/late-failure controls validate bounded omission and partial evidence. |

Source→behavior links remain substantive: public calls reach per-instance implementation, guest results come from actual copied-image execution and memory reads, and native media bytes come from host supply into owned storage. Existing named tests exercise state transitions/refusal postconditions; none are verified on symbol presence alone. The relocated installed consumer independently checks direct 19-tick results and shared 20 timestamps/27 attempts/one transfer plus media/persistence isolation/refusals. Actual missing config/archive/header and wrong-expectation controls pass their required failure checks.

The public qualification document's native artifact/timing table identifies the earlier execution run. Fresh verifier identities are recorded in [Phase 5 verification](../05-installed-consumer-and-milestone-qualification/05-VERIFICATION.md); fresh installation changes archive metadata through macOS ranlib. No historical aggregate digest is represented as unchanged. Current canonical `verification.fingerprint` output supplies the exact covered set/digest above; mutable roadmap/state/model-routing configuration is not machine input and is excluded.

No unresolved debt markers, disabled requirement tests, circular semantic oracles, hollow data paths, newly unsupported behavior or human-verification items were found. Scope remains synthetic diagnostic execution/native media, waiting-only SLEEP (PC/resume must be revisited for interrupts), no hardware timing/accuracy, guest CD, raw A/V, retail/firmware boot, positive persistence or playability. Other host/tool tuples are untested; current LibFuturo source and complete playable-route rights remain unknown. Publication/license/hardware/new-milestone stops remain intact.

### Advisory (New Scope, Unevidenced)

None. No new blocking scope or deferred current-phase gap was introduced.


## Archive Location Reconciliation

The default installed milestone completion moved this phase without deleting evidence. Relative Markdown links and covered-file locations now point to the retained archive; canonical fingerprint recomputed from identical source and location-adjusted planning inputs. This is metadata maintenance, not a new behavior run or changed verdict. Final pre-archive fingerprint: `v4:sha256:1f725e6f63cee1fd7effd6cf8230342a8190a8522da836b1b89ef273c4656a2f`.
