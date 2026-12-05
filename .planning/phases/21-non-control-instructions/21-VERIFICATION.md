---
phase: 21-non-control-instructions
verified: 2026-12-05T06:22:43Z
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
covered_digest: "v4:sha256:9e4136cdc47a411dce4a0a847e10a81dad1ab80db51e1d279c8b550ae6c0b928"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: gaps_found
  previous_score: 11/11
  gaps_closed:
    - Fixture-admission enforcement rejects a symlink at each protected tree root and has a regression control.
  gaps_remaining: []
  regressions: []
decision_coverage:
  honored: 7
  total: 7
  not_honored: []
---

# Phase 21: Non-control instructions Verification Report

**Phase Goal:** Guest code on profile 6 gets documented results from every non-control instruction form, and a refused access changes nothing.
**Verified:** 2026-12-05T06:22:43Z
**Status:** passed
**Re-verification:** Yes — after closure of the fixture-root symlink gap

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | Data-transfer forms produce documented results across widths, sign extension, displacement scaling, register-indirect and GBR-relative addressing, auto-increment/decrement, and same-register cases. | ✓ VERIFIED | tests/fixtures/sh2-noncontrol/vectors.h supplies literal opcodes, expected decoded forms, CPU values, and memory states. The retained sh2_noncontrol_contract run reports 129/129 successful non-control forms. |
| 2 | Arithmetic and logic forms produce the expected carry, borrow, overflow, compare, test, and result values. | ✓ VERIFIED | The vector table covers boundary values and flags; the same integrated guest contract checks full CPU state. Retained headless and sanitizer regressions passed. |
| 3 | Shifts and rotates produce documented results and T values; operations change only intended SR bits without sanitizer findings. | ✓ VERIFIED | The test vectors seed and compare SR with other flags preserved. Both retained headless and sanitizer regressions passed with zero failures or skips. |
| 4 | Profile 6 handles SR, GBR, VBR, MACH, MACL, and PR at documented widths, with load/reset defaults defined. | ✓ VERIFIED | src/sh2.c, src/sh2.h, and lifecycle cases in tests/sh2_noncontrol_contract.c cover register and memory transfers, SR masking, load, and reset. profile6_contract and sh2_noncontrol_contract passed in retained evidence. |
| 5 | Multiply and MAC results, including saturation, are documented; fixed divide-step sequences equal host quotients over the stated domain. | ✓ VERIFIED | The vector contract checks signed/unsigned multiply, both MAC saturation directions, staged memory accesses, and DIV sequences. The retained compiled C oracle passed with 17/17 words. |
| 6 | Read-modify-write forms work, while a refused first/final or two-access operation leaves CPU, memory, and flags unchanged. | ✓ VERIFIED | The refusal paths in tests/sh2_noncontrol_contract.c snapshot complete architectural state and memory; the retained contract run passed. The implementation stages operands and commits register/flag changes only after successful bus operations. |
| 7 | Profile 6 executes MOVT while profiles 1–5 retain their prior opcode classification. | ✓ VERIFIED | sh2_form_enabled gates MOVT to profile 6; the test checks profile behavior and the retained classification sweep passed. |
| 8 | The first newly executable-form commit changes only outcome_pinned in the historical first-failure record. | ✓ VERIFIED | Inspection of commit 20cb261 shows that single JSON field change alongside the first executable-form source and contract changes in the same commit. |
| 9 | A terminating profile-6 C guest produces all 17 documented words equal to the independently sanitized host expectation. | ✓ VERIFIED | Retained sh2_kernel_oracle output records kernel_current=noncontrol_results words=17 instructions=116 and current_result=passed; current source hashes match the evidence identities. |
| 10 | The original seven source/image entries still match Phase 20's historical record with its outcome pin disabled. | ✓ VERIFIED | scripts/build_sh2_kernels.py checks the historical identities and current expected-vector record; retained kernel oracle and failure-control tests passed. |
| 11 | The current compiled comparison rejects a guest fault, missing or wrong result, and skipped compiler oracle. | ✓ VERIFIED | The script's result guard and self-test cover fault, absent/wrong output, and incomplete-oracle outcomes. The retained failure-control CTest passed (39 controls, per its CTest output). |

**Score:** 11/11 truths verified (0 present, behavior-unverified).

### Plan Prohibition Verification

| Prohibition | Status | Evidence |
|---|---|---|
| Phase checks do not launch native applications. | ✓ VERIFIED | Both final check records are headless; CMake/configure and `scripts/check.py` enforce the fixture-free headless selection. Native and installed tests are listed as not run. |
| Protected firmware, disc/SDK content, and linked test images are not admitted as Phase 21 fixtures. | ✓ VERIFIED | The registered test pins the Phase 21 fixture tree to `vectors.h`; the shared tree checker rejects a symlink root, nested symlinks, unapproved or extensionless file types, non-regular files, NUL bytes, invalid UTF-8, and oversized text. A regression control points the root at a valid text tree and confirms refusal. |
| Manual-derived and emulator evidence are not represented as hardware observations. | ✓ VERIFIED | The registered policy test scans Phase 21 Markdown and `docs/api-contract.md`, pins explicit software/manual labels, and exercises positive, direct-negative, unrelated-negation, double-negation, and hardware-equivalence controls. The C runner requires Renesas Rev. 5 metadata for each vector. |

These checks establish only the current source tree and the known claim forms.
They do not independently establish legal provenance or create hardware
evidence. Current Phase 21 vectors are project-authored source data with
manual-section references; any future asset with uncertain origin still needs
a separate rights review.

### Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| src/sh2.h, src/sh2.c | Canonical CPU state, profile-6 instruction execution | ✓ VERIFIED | Existing, substantive implementations; the SH-2 engine uses the decoder and bounded vs_core_read/vs_core_write bus APIs. |
| tests/sh2_noncontrol_contract.c, tests/fixtures/sh2-noncontrol/vectors.h | Guest-level opcode contract and expected vectors | ✓ VERIFIED | Existing substantive harness and vector table; test executes production translation units and checks state, memory, faults, and decoded-form coverage. |
| CMakeLists.txt, scripts/check.py | Contract registration in required headless selection | ✓ VERIFIED | sh2_noncontrol_contract is registered with a timeout and appears in required/headless sets; the headless selection check rejects mismatches. |
| tests/qualification_evidence_contract.py | Fixture and evidence policy contracts | ✓ VERIFIED | The test is registered in CTest and required in the headless selection; its Phase 21 cases check the tree root and contents, bounded text policy, known claim boundaries, and regression controls. |
| docs/api-contract.md | Current profile scope and observation boundary | ✓ VERIFIED | Documents the software profile and limits evidence; does not claim hardware, firmware, or disc qualification. |
| tests/kernels/noncontrol_results.c, tests/kernels/expected-vectors.json, tests/kernels/provenance.json, scripts/build_sh2_kernels.py | Compiled comparison, expected words, provenance and result guard | ✓ VERIFIED | All planned artifacts exist and are substantive; source is compiled into a bounded profile-6 image and compared to the host-sanitized words. |

GSD artifact queries passed all 17/17 declared plan artifacts. No missing or stub artifacts were found.

### Key Link Verification

| From | To | Via | Status | Details |
|---|---|---|---|---|
| src/core.c | src/sh2.c | vs_core_rules selects profile-6 SH-2 execution | WIRED | Confirmed at the call site; GSD's link query also verified this link. |
| CMakeLists.txt | scripts/check.py | Contract is registered and selected as required/headless | WIRED | Confirmed in CTest registration and both selection sets; GSD's link query also verified this link. |
| tests/sh2_noncontrol_contract.c | tests/fixtures/sh2-noncontrol/vectors.h | Included vectors drive guest execution | WIRED | Direct include and iteration verified; the retained test reports 129/129 covered forms. |
| CMakeLists.txt, scripts/check.py | tests/qualification_evidence_contract.py | Policy contract is registered and selected in headless checks | WIRED | CTest registers it as a required headless test; both final reports record it passing. |
| src/sh2.c | src/sh2.h, src/sh2_decode.h, src/core.c | CPU model fields, decode forms, bounded bus accesses | WIRED | Includes and actual field, decoder, and bus calls were traced. Static link queries report false negatives for cross-file references. |
| scripts/build_sh2_kernels.py | tests/kernels/noncontrol_results.c, tests/kernels/expected-vectors.json | Compile, bounded guest execution, expected-word comparison | WIRED | Script source admission, build, run, and compare path were traced and confirmed by retained oracle output. |

The GSD key-link query directly matched 2/15 links; its remaining “Target not referenced in source” results do not follow textual include or cross-translation-unit call relationships. Manual source tracing and the retained execution evidence confirm those links.

### Data-Flow Trace (Level 4)

| Artifact | Data variable | Source | Produces real data | Status |
|---|---|---|---|---|
| tests/sh2_noncontrol_contract.c | Opcode, form, CPU snapshot, memory bytes | Literal vector rows loaded into a profile-6 guest and executed through the production decoder/core | Yes; observed guest state is compared to explicit expected state | ✓ FLOWING |
| scripts/build_sh2_kernels.py | 17 result words | noncontrol_results.c compiled into a guest image and executed by kernel_runner | Yes; guest output is compared to the separate host-sanitized expectation | ✓ FLOWING |
| tests/qualification_evidence_contract.py | Fixture and public-claim policy | Tracked fixture paths, bounded UTF-8 text, and Phase 21/API contract prose | Yes; direct positive/negative controls exercise the rejection rules | ✓ FLOWING |

### Behavioral Spot-Checks

No tests were launched during this verification. The following are retained results from the current headless evidence records, whose source identities match the current files.

| Behavior | Command/evidence | Result | Status |
|---|---|---|---|
| Every non-control decoded form has an execution vector | sh2_noncontrol_contract in build/headless/headless-ctest.xml and sanitizer record | successful non-control forms: 129/129; PASS | ✓ PASS |
| Compiled C output agrees with host expectations and historical entries remain valid | sh2_kernel_oracle in retained headless CTest XML | words=17, instructions=116, seven historical kernels and current kernel passed | ✓ PASS |
| Fault, missing/wrong result, and skipped-oracle controls fail closed | sh2_kernel_incomplete_control in retained headless CTest XML | 39 controls; PASS | ✓ PASS |
| Fixture and evidence policy contracts | qualification_evidence_contract in both retained headless CTest XML reports | Root-symlink, fixture-type, extensionless-file, and known hardware-claim controls passed; no app or guest launches in the policy checks. | ✓ PASS |
| Full headless and sanitizer regressions | headless-evidence.json for invocations `949f5bf316ac444ebcb0fb93532ed719` and `ec885168f0574e46aa4283318b507199` | Each records 41 selected, 0 failed, 0 skipped; status pass. Native and installed checks are explicitly not run. | ✓ PASS |

### Probe Execution

Not applicable. Phase 21 declares no probe scripts or probe-based success criteria.

### Requirements Coverage

| Requirement | Source plan | Description | Status | Evidence |
|---|---|---|---|---|
| ISA-01 | 21-01, 21-03, 21-06, 21-07 | Data-transfer forms and addressing/alias cases | ✓ SATISFIED | Transfer vectors plus 129-form integrated coverage; current guest/kernel checks pass. |
| ISA-02 | 21-04, 21-05, 21-06, 21-07 | Arithmetic, logic, shift, rotate and flags | ✓ SATISFIED | Boundary and status vectors; sanitizer regression passed. |
| ISA-03 | 21-01, 21-02, 21-06 | SR and special registers, with load/reset defaults | ✓ SATISFIED | Register/memory vectors, lifecycle state checks, and profile contract passed. |
| ISA-04 | 21-05, 21-06, 21-07 | Multiply, MAC, and divide-step behavior | ✓ SATISFIED | Manual vectors and compiled host/guest comparison passed. |
| ISA-05 | 21-02, 21-03, 21-05, 21-06 | RMW and refusal postconditions | ✓ SATISFIED | Explicit refusal snapshots and memory checks passed in the integrated contract. |

No additional requirement mapped to Phase 21 is orphaned.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|---|---:|---|---|---|
| — | — | None found | — | No unreferenced TBD, FIXME, or XXX markers or actionable placeholder implementations were found in the phase implementation set. Normal refusal returns and the deliberate fake executable used by a self-test are not stubs. |

### Test Quality Audit

| Test File | Linked Requirement | Active | Skipped | Circular | Assertion Level | Verdict |
|---|---|---:|---:|---|---|---|
| tests/sh2_noncontrol_contract.c and tests/fixtures/sh2-noncontrol/vectors.h | ISA-01 through ISA-05 | Yes | 0 in the retained gates | No | Behavioral/value: guest instructions are run and full CPU/memory/fault postconditions are compared with explicit vector values. | PASS |
| tests/qualification_evidence_contract.py | Phase 21 fixture and evidence prohibitions | 57 validator cases | 0 in the retained gates | No | Value and negative controls: root/nested symlinks, unapproved and extensionless files, bounded text, and known positive, direct-negative, unrelated-negation, and double-negation claim cases. | PASS |
| scripts/build_sh2_kernels.py and tests/kernels/noncontrol_results.c | ISA-01, ISA-02, ISA-04 | Yes | 0 in the retained gates | No | Behavioral/value: bounded guest results are checked against the separately compiled host expectation and pinned historical identities. | PASS |

The policy controls run under the already registered headless CTest, including
the root-symlink regression.
The OS-gated Darwin validator case is active on this host, and each final check
record reports zero skipped tests.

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

All 11 must-have truths and five roadmap success criteria remain verified.
The native-launch, fixture-admission, and hardware-claim prohibitions are
covered by active contracts. No gaps or human UAT items remain for this
infrastructure phase. Evidence remains headless and manual-derived; it does
not determine legal provenance or establish Saturn hardware behavior.

---

_Verified: 2026-12-05T06:22:43Z_  
_Verifier: the agent (gsd-verifier)_

