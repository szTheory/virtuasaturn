---
phase: 21-non-control-instructions
verified: 2026-12-09T03:06:59Z
status: passed
score: 11/11 must-have truths verified
covered_files:
  - .planning/phases/21-non-control-instructions/21-01-PLAN.md
  - .planning/phases/21-non-control-instructions/21-01-SUMMARY.md
  - .planning/phases/21-non-control-instructions/21-02-PLAN.md
  - .planning/phases/21-non-control-instructions/21-02-SUMMARY.md
  - .planning/phases/21-non-control-instructions/21-03-PLAN.md
  - .planning/phases/21-non-control-instructions/21-03-SUMMARY.md
  - .planning/phases/21-non-control-instructions/21-04-PLAN.md
  - .planning/phases/21-non-control-instructions/21-04-SUMMARY.md
  - .planning/phases/21-non-control-instructions/21-05-PLAN.md
  - .planning/phases/21-non-control-instructions/21-05-SUMMARY.md
  - .planning/phases/21-non-control-instructions/21-06-PLAN.md
  - .planning/phases/21-non-control-instructions/21-06-SUMMARY.md
  - .planning/phases/21-non-control-instructions/21-07-PLAN.md
  - .planning/phases/21-non-control-instructions/21-07-SUMMARY.md
  - CMakeLists.txt
  - build/headless-sanitize/headless-ctest.xml
  - build/headless-sanitize/headless-evidence.json
  - build/headless/headless-ctest.xml
  - build/headless/headless-evidence.json
  - docs/api-contract.md
  - scripts/build_sh2_kernels.py
  - scripts/check.py
  - src/core.c
  - src/sh2.c
  - src/sh2.h
  - src/sh2_decode.h
  - tests/fixtures/sh2-noncontrol/vectors.h
  - tests/kernels/README.md
  - tests/kernels/expected-vectors.json
  - tests/kernels/noncontrol_results.c
  - tests/kernels/provenance.json
  - tests/profile6_contract.c
  - tests/qualification_evidence_contract.py
  - tests/sh2_noncontrol_contract.c
covered_digest: "v4:sha256:d3bfe7c11ad1bbaa74c79e56e41a81ee8e1a5b54c2d9937ed02c956682903f5c"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 11/11
  gaps_closed: []
  gaps_remaining: []
  regressions: []
decision_coverage:
  honored: 7
  total: 7
  not_honored: []
---

# Phase 21: Non-control instructions Verification Report

**Phase Goal:** Guest code on profile 6 gets documented results from every non-control instruction form, and a refused access changes nothing.
**Verified:** 2026-12-09T03:06:59Z
**Status:** passed
**Re-verification:** Yes — refreshed on the Phase 23 frozen source; dispositions unchanged

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | Data-transfer forms produce documented results across widths, sign extension, displacement scaling, register-indirect and GBR-relative addressing, auto-increment/decrement, and same-register cases. | ✓ VERIFIED | `tests/fixtures/sh2-noncontrol/vectors.h` supplies literal opcodes, expected decoded forms, CPU values, and memory states. The current headless `sh2_noncontrol_contract` run reports `successful non-control forms: 129/129`. |
| 2 | Arithmetic and logic forms produce the expected carry, borrow, overflow, compare, test, and result values. | ✓ VERIFIED | The vector table covers boundary values and flags; the integrated guest contract checks full CPU state. `sh2_noncontrol_contract` passes in the current headless record, and the Phase 21 cases pass in the retained sanitizer record. |
| 3 | Shifts and rotates produce documented results and T values; operations change only intended SR bits without sanitizer findings. | ✓ VERIFIED | Test vectors seed and compare SR with other flags preserved. `sh2_noncontrol_contract` passes in the current headless record, and the Phase 21 cases pass in the retained sanitizer record. |
| 4 | Profile 6 handles SR, GBR, VBR, MACH, MACL, and PR at documented widths, with load/reset defaults defined. | ✓ VERIFIED | `src/sh2.c`, `src/sh2.h`, and lifecycle cases in `tests/sh2_noncontrol_contract.c` cover register and memory transfers, SR masking, load, and reset. `clear_execution_state` zeroes the CPU model before direct load; `profile6_contract` and `sh2_noncontrol_contract` passed in the current headless record. |
| 5 | Multiply and MAC results, including saturation, are documented; fixed divide-step sequences equal host quotients over the stated domain. | ✓ VERIFIED | The vector contract checks signed/unsigned multiply, both MAC saturation directions, staged memory accesses, and DIV sequences. The current `sh2_kernel_oracle` run compared `noncontrol_results` at 17 words and 116 instructions with result passed. |
| 6 | Read-modify-write forms work, while a refused first/final or two-access operation leaves CPU, memory, and flags unchanged. | ✓ VERIFIED | Refusal paths in `tests/sh2_noncontrol_contract.c` snapshot complete architectural state and memory; the current contract run passed. The implementation stages operands and commits register/flag changes only after successful bus operations (`src/sh2.c` `range_fault`/`alignment_fault` paths return before any commit). |
| 7 | Profile 6 executes MOVT while profiles 1–5 retain their prior opcode classification. | ✓ VERIFIED | `sh2_form_enabled` gates `VS_SH2_FORM_MOVT_RN` to `VS_SH2_RULES_PROFILE6`; `tests/profile6_contract.c` checks the profile-6 result and the profile-4 unknown-opcode refusal, and `cpu_classification_sweep` passed. |
| 8 | The first newly executable-form commit changes only `outcome_pinned` in the historical first-failure record. | ✓ VERIFIED | `git show 20cb261` shows the single JSON field change (`"outcome_pinned": true` → `false`) alongside the first executable-form source and contract changes; the record currently reads `false`. |
| 9 | A terminating profile-6 C guest produces all 17 documented words equal to the independently sanitized host expectation. | ✓ VERIFIED | The current `sh2_kernel_oracle` output records `kernel_compared=noncontrol_results words=17 instructions=116` and `build_sh2_kernels: pass ... result=passed`. The evidence identities match the current source. |
| 10 | The original seven source/image entries still match Phase 20's historical record with its outcome pin disabled. | ✓ VERIFIED | `scripts/build_sh2_kernels.py` checks the historical identities and current expected-vector record; the current oracle reports `historical_kernels=7 verified_kernels=8`. |
| 11 | The current compiled comparison rejects a guest fault, missing or wrong result, and skipped compiler oracle. | ✓ VERIFIED | The script's result guard and self-test cover fault, absent/wrong output, and incomplete-oracle outcomes. The current `sh2_kernel_incomplete_control` run reports `self-test pass controls=41`. |

**Score:** 11/11 truths verified (0 present, behavior-unverified).

### Plan Prohibition Verification

| Prohibition | Status | Evidence |
|---|---|---|
| Phase checks do not launch native applications. | ✓ VERIFIED | The current check record is headless; CMake/configure and `scripts/check.py` enforce the fixture-free headless selection. Native and installed tests are listed as not run. |
| Protected firmware, disc/SDK content, and linked test images are not admitted as Phase 21 fixtures. | ✓ VERIFIED | The registered test pins the Phase 21 fixture tree to `vectors.h` (verified on disk: the only entry, no symlinks); the shared tree checker rejects a symlink root, nested symlinks, unapproved or extensionless file types, non-regular files, NUL bytes, invalid UTF-8, and oversized text. Regression controls point the root at a valid text tree and confirm refusal. |
| Manual-derived and emulator evidence are not represented as hardware observations. | ✓ VERIFIED | The registered policy test scans Phase 21 Markdown and `docs/api-contract.md`, pins explicit software/manual labels, and exercises positive, direct-negative, unrelated-negation, and double-negation controls. The C runner requires Renesas Rev. 5 metadata for each vector (`269` section references). |

These checks establish only the current source tree and the known claim forms.
They do not independently establish legal provenance or create hardware
evidence. Current Phase 21 vectors are project-authored source data with
manual-section references; any future asset with uncertain origin still needs
a separate rights review.

### Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| src/sh2.h, src/sh2.c | Canonical CPU state, profile-6 instruction execution | ✓ VERIFIED | Existing, substantive implementations; the SH-2 engine uses the decoder and bounded `vs_core_read`/`vs_core_write` bus APIs. |
| tests/sh2_noncontrol_contract.c, tests/fixtures/sh2-noncontrol/vectors.h | Guest-level opcode contract and expected vectors | ✓ VERIFIED | Existing substantive harness and vector table; the test executes production translation units and checks state, memory, faults, and decoded-form coverage. |
| CMakeLists.txt, scripts/check.py | Contract registration in required headless selection | ✓ VERIFIED | `sh2_noncontrol_contract` is registered with a 10-second timeout and appears in required/headless sets; the headless selection check rejects mismatches. |
| tests/qualification_evidence_contract.py | Fixture and evidence policy contracts | ✓ VERIFIED | The test is registered in CTest and required in the headless selection; its four Phase 21 cases check the tree root and contents, bounded text policy, known claim boundaries, and regression controls. |
| docs/api-contract.md | Current profile scope and observation boundary | ✓ VERIFIED | Documents the software profile and limits evidence; it does not claim hardware, firmware, or disc qualification. The required observation-boundary sentence is present. |
| tests/kernels/noncontrol_results.c, tests/kernels/expected-vectors.json, tests/kernels/provenance.json, scripts/build_sh2_kernels.py | Compiled comparison, expected words, provenance and result guard | ✓ VERIFIED | All planned artifacts exist and are substantive; source is compiled into a bounded profile-6 image and compared to the host-sanitized words. |

GSD artifact queries passed all 17/17 declared plan artifacts. No missing or stub artifacts were found.

### Key Link Verification

| From | To | Via | Status | Details |
|---|---|---|---|---|
| src/core.c | src/sh2.c | `vs_core_rules` selects `VS_SH2_RULES_PROFILE6` | WIRED | Confirmed at `src/core.c:1493`; GSD's link query also verified this link. |
| CMakeLists.txt | scripts/check.py | Contract is registered and selected as required/headless | WIRED | Confirmed in CTest registration (`CMakeLists.txt:718-721`) and both selection sets (`scripts/check.py:35-36,58-59`); GSD's link query also verified this link. |
| tests/sh2_noncontrol_contract.c | tests/fixtures/sh2-noncontrol/vectors.h | Included vectors drive guest execution | WIRED | Direct `#include "fixtures/sh2-noncontrol/vectors.h"` at line 9; the current test reports 129/129 covered forms. |
| CMakeLists.txt, scripts/check.py | tests/qualification_evidence_contract.py | Policy contract is registered and selected in headless checks | WIRED | CTest registers it as a required headless test; the current report records it passing. |
| src/sh2.c | src/sh2.h, src/sh2_decode.h, src/core.c | CPU model fields, decode forms, bounded bus accesses | WIRED | Includes at `src/sh2.c:1-2` and 16 `vs_core_read`/`vs_core_write` call sites were traced. Static link queries report false negatives for cross-file references. |
| scripts/build_sh2_kernels.py | tests/kernels/noncontrol_results.c, tests/kernels/expected-vectors.json | Compile, bounded guest execution, expected-word comparison | WIRED | Script source admission, build, run, and compare path were traced; GSD verified the `noncontrol_results.c` link, and the current oracle output confirms the expected-vector comparison. |

The GSD key-link query directly matched 3/15 links; its remaining "Target not referenced in source" results do not follow textual include or cross-translation-unit call relationships. Manual source tracing and the current execution evidence confirm those links.

### Data-Flow Trace (Level 4)

| Artifact | Data variable | Source | Produces real data | Status |
|---|---|---|---|---|
| tests/sh2_noncontrol_contract.c | Opcode, form, CPU snapshot, memory bytes | Literal vector rows loaded into a profile-6 guest and executed through the production decoder/core | Yes; observed guest state is compared to explicit expected state | ✓ FLOWING |
| scripts/build_sh2_kernels.py | 17 result words | `noncontrol_results.c` compiled into a guest image and executed by `kernel_runner` | Yes; guest output is compared to the separate host-sanitized expectation | ✓ FLOWING |
| tests/qualification_evidence_contract.py | Fixture and public-claim policy | Tracked fixture paths, bounded UTF-8 text, and Phase 21/API contract prose | Yes; direct positive/negative controls exercise the rejection rules | ✓ FLOWING |

### Behavioral Spot-Checks

No tests were launched during this verification. The following are retained results from the current headless evidence records, whose source identities match the current files.

| Behavior | Command/evidence | Result | Status |
|---|---|---|---|
| Every non-control decoded form has an execution vector | `sh2_noncontrol_contract` in `build/headless/headless-ctest.xml` and the retained sanitizer record | successful non-control forms: 129/129; manual semantic forms: 142/142; PASS | ✓ PASS |
| Compiled C output agrees with host expectations and historical entries remain valid | `sh2_kernel_oracle` in the current headless CTest XML | words=17, instructions=116; seven historical kernels and eight verified kernels passed | ✓ PASS |
| Fault, missing/wrong result, and skipped-oracle controls fail closed | `sh2_kernel_incomplete_control` in the current headless CTest XML | 41 controls; PASS | ✓ PASS |
| Fixture and evidence policy contracts | `qualification_evidence_contract` in the current headless CTest XML | Root-symlink, fixture-type, extensionless-file, and known hardware-claim controls passed; no app or guest launches in the policy checks. | ✓ PASS |
| Current headless regression | `build/headless/headless-evidence.json` and `headless-ctest.xml` | Status pass; 43 tests selected, none failed or skipped. Native and installed checks are explicitly not run. | ✓ PASS |
| Phase 21 sanitizer cases (retained earlier record) | `build/headless-sanitize/headless-evidence.json` and `headless-ctest.xml` | `qualification_evidence_contract`, `profile6_contract`, `cpu_classification_sweep`, `sh2_noncontrol_contract`, `sh2_kernel_incomplete_control`, and `sh2_kernel_oracle` all passed. The record carries no source-identity map, so it corroborates rather than pins the current tree. | ✓ PASS |
| Full sanitizer check (retained earlier record) | `build/headless-sanitize/headless-evidence.json` | Overall status fail: `original_graphics_game_contract` timed out in its child process. The Phase 21 sanitizer cases above passed; this full-check failure is not a pass and is recorded separately from Phase 21 instruction evidence. | ⚠️ SEPARATE FAILURE |

### Probe Execution

Not applicable. Phase 21 declares no probe scripts or probe-based success criteria.

### Requirements Coverage

| Requirement | Source plan | Description | Status | Evidence |
|---|---|---|---|---|
| ISA-01 | 21-01, 21-03, 21-06, 21-07 | Data-transfer forms and addressing/alias cases | ✓ SATISFIED | Transfer vectors plus 129-form integrated coverage; current guest/kernel checks pass. |
| ISA-02 | 21-04, 21-05, 21-06, 21-07 | Arithmetic, logic, shift, rotate and flags | ✓ SATISFIED | Boundary and status vectors; `sh2_noncontrol_contract` passes in the current headless record. |
| ISA-03 | 21-01, 21-02, 21-06 | SR and special registers, with load/reset defaults | ✓ SATISFIED | Register/memory vectors, lifecycle state checks, and `profile6_contract` passed. |
| ISA-04 | 21-05, 21-06, 21-07 | Multiply, MAC, and divide-step behavior | ✓ SATISFIED | Manual vectors and compiled host/guest comparison passed (17 words, 116 instructions). |
| ISA-05 | 21-02, 21-03, 21-05, 21-06 | RMW and refusal postconditions | ✓ SATISFIED | Explicit refusal snapshots and memory checks passed in the integrated contract. |

No additional requirement mapped to Phase 21 is orphaned.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|---|---:|---|---|---|
| — | — | None found | — | No unreferenced TBD, FIXME, or XXX markers or actionable placeholder implementations were found in the phase implementation set. Normal refusal returns and the deliberate fake executable used by a self-test are not stubs. |

### Test Quality Audit

| Test File | Linked Requirement | Active | Skipped | Circular | Assertion Level | Verdict |
|---|---|---|---:|---:|---|---|---|
| tests/sh2_noncontrol_contract.c and tests/fixtures/sh2-noncontrol/vectors.h | ISA-01 through ISA-05 | Yes | 0 in the retained gates | No | Behavioral/value: guest instructions are run and full CPU/memory/fault postconditions are compared with explicit vector values. | PASS |
| tests/qualification_evidence_contract.py | Phase 21 fixture and evidence prohibitions | Yes (61 validator methods, 4 Phase 21 policy cases) | 0 in the retained gates | No | Value and negative controls: root/nested symlinks, unapproved and extensionless files, bounded text, and known positive, direct-negative, unrelated-negation, and double-negation claim cases. | PASS |
| scripts/build_sh2_kernels.py and tests/kernels/noncontrol_results.c | ISA-01, ISA-02, ISA-04 | Yes | 0 in the retained gates | No | Behavioral/value: bounded guest results are checked against the separately compiled host expectation and pinned historical identities. | PASS |

The policy controls run under the already registered headless CTest, including
the root-symlink regression. The current plain headless record has no skipped
tests. In the retained sanitizer record the Phase 21 cases pass, while the
separate graphics-game contract times out as reported above.

### Decision Coverage

The canonical context-decision audit found all 7 of 7 trackable decisions in
the shipped artifacts; none were unhonored.

### Advisory (New Scope, Unevidenced)

None. The re-verification found no new-scope blocker without deterministic
evidence.

### Human Verification Required

N/A — infrastructure/foundation phase with no user-facing elements. All
acceptance criteria are verifiable from code and the retained headless reports.
No user action is needed for this phase. The fixture checks do not establish
legal rights or authorship; any future fixture with uncertain provenance
still requires a separate rights review.

### Gaps Summary

All 11 must-have truths and five roadmap success criteria remain verified on the
current frozen source. The native-launch, fixture-admission, and
hardware-claim prohibitions are covered by active contracts. No Phase 21
implementation gaps or human UAT items remain. The current plain headless run
passes 43 of 43 selected tests with no failures or skips, and Phase 21's
retained sanitizer cases pass. The retained overall sanitizer record remains
unsuccessful because the separate `original_graphics_game_contract` child timed
out; that failure is not represented as a passing full sanitizer run. Evidence
remains headless and manual-derived; it does not determine legal provenance or
establish Saturn hardware behavior.

---

_Verified: 2026-12-09T03:06:59Z_
_Verifier: Claude (gsd-verifier)_
