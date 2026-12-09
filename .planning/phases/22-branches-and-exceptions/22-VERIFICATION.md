---
phase: 22-branches-and-exceptions
verified: 2026-12-09T03:06:58Z
status: passed
score: 17/17
covered_files:
  - ".planning/phases/20-cpu-seam-and-oracles/20-FIRST-FAILING-RUNS.json"
  - ".planning/phases/22-branches-and-exceptions/22-01-PLAN.md"
  - ".planning/phases/22-branches-and-exceptions/22-01-SUMMARY.md"
  - ".planning/phases/22-branches-and-exceptions/22-02-PLAN.md"
  - ".planning/phases/22-branches-and-exceptions/22-02-SUMMARY.md"
  - ".planning/phases/22-branches-and-exceptions/22-03-PLAN.md"
  - ".planning/phases/22-branches-and-exceptions/22-03-SUMMARY.md"
  - ".planning/phases/22-branches-and-exceptions/22-04-PLAN.md"
  - ".planning/phases/22-branches-and-exceptions/22-04-SUMMARY.md"
  - ".planning/phases/22-branches-and-exceptions/22-05-PLAN.md"
  - ".planning/phases/22-branches-and-exceptions/22-05-SUMMARY.md"
  - ".planning/phases/22-branches-and-exceptions/22-REVIEW-DISPOSITION.md"
  - ".planning/phases/22-branches-and-exceptions/22-REVIEW.md"
  - ".planning/phases/22-branches-and-exceptions/22-SECURITY.md"
  - ".planning/phases/22-branches-and-exceptions/22-VALIDATION.md"
  - ".planning/phases/22-branches-and-exceptions/deferred-items.md"
  - "CMakeLists.txt"
  - "build/headless-sanitize/headless-evidence.json"
  - "build/headless-sanitize/sh2-kernel-oracle/oracle-coverage.json"
  - "build/headless/headless-evidence.json"
  - "build/headless/sh2-kernel-oracle/oracle-coverage.json"
  - "docs/api-contract.md"
  - "include/virtuasaturn/core.h"
  - "scripts/build_sh2_kernels.py"
  - "src/core.c"
  - "src/scsp.c"
  - "src/sh2.c"
  - "src/sh2.h"
  - "src/sh2_decode.c"
  - "tests/cpu_classify_sweep.c"
  - "tests/fixtures/sh2-noncontrol/vectors.h"
  - "tests/kernel_runner.c"
  - "tests/kernels/README.md"
  - "tests/kernels/expected-vectors.json"
  - "tests/kernels/provenance.json"
  - "tests/profile6_contract.c"
  - "tests/sh2_decode_dump.c"
  - "tests/sh2_decode_oracle.py"
  - "tests/sh2_noncontrol_contract.c"
covered_digest: "v4:sha256:51acc7b105f0d873ca75655382ed9a3886127153f173af48bd367e2e3e510335"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 17/17
  gaps_closed: []
  gaps_remaining: []
  regressions: []
---

# Phase 22: Branches and Exceptions Verification Report

**Phase Goal:** Every valid SH-2 integer instruction word executes on profile 6, every invalid word raises the documented exception, and the independent semantic and compiled-C oracles agree with the core.

**Verified:** 2026-12-09T03:06:58Z  
**Status:** passed  
**Re-verification:** Yes — refreshed on the current frozen source (HEAD `a230c98`, last source change `cc87471`) after Phase 23 touched shared files; no gap closure was involved.

## Goal Achievement

I re-checked the phase requirements against the current tree and the recorded headless evidence rather than treating the plan summaries as proof. The previous report was `passed`; this pass confirms the same dispositions, re-cites evidence that still exists on the current tree, and regenerates the covered-input fingerprint. The five plans' 17 must-have truths cover all five roadmap success criteria.

### Observable Truths

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | TRAPA enters `VBR + 4*imm`, saves next PC and original SR in the final frame, costs one synthetic dispatch tick, and permits the handler on the next tick. (22-01 T1; roadmap SC2) | ✓ VERIFIED | `src/sh2.c` dispatches TRAPA through `sh2_enter_exception`; `src/core.c` preflights SR write, PC write and vector read before committing. `sh2nc_run_trapa_exceptions` checks frame, alias and handler behavior; the current `sh2_noncontrol_contract` target passes (retained `build/headless/headless-ctest.xml`). |
| 2 | General illegal saves the faulting PC; an illegal control instruction in a real slot saves the latched target, takes vector 6, and has no instruction effects. (22-01 T2; roadmap SC2) | ✓ VERIFIED | `src/sh2.c` routes invalid words to vector 4 (`VBR+0x10`) and invalid/control slot words to vector 6 (`VBR+0x18`) before the switch. Literal slot cases and the full-word contract pass in the retained target. |
| 3 | A refused exception frame write or vector read preserves CPU state and would-be frame bytes and records one sticky typed terminal fault; data/address errors remain typed and address-error delivery is explicitly outside this model. (22-01 T3; roadmap SC3) | ✓ VERIFIED | `vs_core_exception_frame` in `src/core.c` prepares all three accesses before either write; `sh2_enter_exception` records one refusal. `sh2nc_run_exception_refusals` checks snapshots, refusal address and repeat stability. `docs/api-contract.md` documents typed faults and the address-error scope. |
| 4 | Taken `BT/S` and `BF/S` latch before the slot; false forms follow sequential flow without an architectural slot, as the selected model policy. (22-02 T1; roadmap SC1) | ✓ VERIFIED | `sh2_latch_delayed_branch` and the conditional dispatch in `src/sh2.c`; a false condition `break`s to ordinary sequential flow, while a taken branch latches. Retained `sh2nc_run_conditional_branches` covers taken/false paths across boundaries. Interrupt no-accept remains separately tested in truth 9. |
| 5 | Delay-slot PC-relative `MOV.W` and `MOV.L` use the latched target plus two, with the documented scale, alignment and sign extension. (22-02 T3; roadmap SC1) | ✓ VERIFIED | `sh2_pc_relative_base` and the two PC-relative load cases in `src/sh2.c`; `sh2nc_run_pc_relative_slots` checks target-derived data, decoys, refusals and partition equivalence. |
| 6 | Every non-RTE conditional/register/delayed branch has the documented target and PR behavior, and state/output/fault results agree across advance partitions. (22-02 T2/T3; roadmap SC1) | ✓ VERIFIED | Branch dispatch in `src/sh2.c`; literal branch fixtures call `sh2nc_check_partition_equivalence` over state, memory, faults and accounting. The retained `sh2_noncontrol_contract` target passes. |
| 7 | RTE reads saved PC then SR, restores masked SR and R15 only after both reads succeed, exposes restored SR in the slot, and commits the restored PC after that slot. (22-03 T1; roadmap SC2) | ✓ VERIFIED | `src/sh2.c` stages both reads before updates and latches the restored PC; `cpu->sr = restored_sr & VS_SH2_SR_WRITABLE`. `sh2nc_run_rte_cases` covers trap, handler, return slot and continuation; the retained target passes. |
| 8 | Either failed RTE stack read produces exactly one typed fault while preserving the original architectural and delay state. (22-03 T1; roadmap SC3) | ✓ VERIFIED | RTE's two fallible reads precede all commits in `src/sh2.c` (the stack pointer is a local until both succeed); the first- and second-read refusal cases check the snapshot and fault tuple in `sh2nc_run_rte_cases`. |
| 9 | The private interrupt seam tests acceptance/refusal, injected entry and waiting eligibility; manual no-accept points are independent of `delay_pending`. (22-03 T2/T3; roadmap SC4) | ✓ VERIFIED | Private declarations in `src/sh2.h`; eligibility in `vs_core_interrupt_request_eligible` (`src/core.c`); injected entry and no-accept matrices in `sh2nc_run_interrupt_entry` and `sh2nc_run_interrupt_inhibit_cases`. |
| 10 | Profile 6 continues to report interrupts unavailable; production has no request source, wake or delivery path. (22-03 T2; roadmap SC4) | ✓ VERIFIED | Production waiting supplies injected level zero in `src/core.c`; the seam is internal in `src/sh2.h`; `include/virtuasaturn/core.h` and `tests/profile6_contract.c` retain public unavailability. Headless caches have AppKit and native tests OFF. |
| 11 | All 65,536 words dispatch in bounded profile-6 state: each valid word executes without a guest fault, and each invalid word enters vector 4 with the defined frame. (22-04 T1; roadmap SC2) | ✓ VERIFIED | `sh2nc_run_word_sweep` executes each literal via `vs_instance_advance` and checks a complete seen bitmap and exact totals. Retained output: `valid=53752 invalid=11784 total=65536`; 129/129 non-control and 142/142 manual semantic forms also pass. |
| 12 | An independent pinned decoder anchors valid/invalid classification, while literal semantic cases check every named form; profiles 1–5 classification remains intact. (22-04 T1; roadmap SC2) | ✓ VERIFIED | Retained `sh2_decode_oracle` output reports `valid=53752 invalid=11784 forms=142` and rejects its deliberate mutant (`decode_mismatch`). `cpu_classification_sweep` reports baseline match for profiles 1–5. |
| 13 | The contract emits the exact canonical form set covered by passing semantic assertions, so each form can be accounted for in the report. (22-04 T2; roadmap SC5) | ✓ VERIFIED | `sh2nc_print_form_report` derives inventory from successful literal assertions; both retained coverage reports contain 142 manual forms and an empty `forms_without_semantic_check`. |
| 14 | All eight comparison kernels stop cleanly on profile 6 and match all 17 freshly rebuilt, sanitized host-C result words. (22-05 T1; roadmap SC5) | ✓ VERIFIED | `scripts/build_sh2_kernels.py` builds host expectations and validates profile-6 results; retained `sh2_kernel_oracle` output lists eight kernels, each with 17 words, and passes. |
| 15 | The same oracle gates reject a wrong expectation and a withheld kernel, while historical records and digests remain binding. (22-05 T1; roadmap SC5) | ✓ VERIFIED | The retained headless `sh2_kernel_incomplete_control` result reports 41 passing controls. The builder retains historical source/image/provenance checks; the Phase 20 first-failure record is included in the covered inputs. |
| 16 | The combined report identifies passing manual forms, kernels that actually dispatched forms, and any uncovered semantic form. (22-05 T2; roadmap SC5) | ✓ VERIFIED | Trace collection in `tests/kernel_runner.c` is tied to consumed guest dispatches; the builder joins trace and manual inventories. Retained report: `forms=142 manual_vectors=142 dispatch_observed=90 without_semantic_check=0`. |
| 17 | An independent source-grounded security review has zero open high-severity threats. (22-05 T3) | ✓ VERIFIED | `22-SECURITY.md` records ASVS L1, `threats_open: 0`, and four closed/accepted register rows. `22-REVIEW.md` is clean; both reviewed warnings were fixed in `08e46ce`, and disposition records `open: 0`. |

**Score:** 17/17 truths verified (0 present, behavior-unverified)

### Deferred Items

Items not yet met but explicitly addressed in later milestone phases. None found: the retained sanitizer graphics timeout is an existing check-policy item tracked in `.planning/WINDOWS.md`, not a Phase 22 deliverable.

| # | Item | Addressed In | Evidence |
|---|------|-------------|----------|
| — | None | — | — |

### Advisory (New Scope, Unevidenced)

New-scope findings from the re-verification anti-pattern scan with no deterministic evidence — reported, not blocking.

| # | Finding | Category | Why Advisory |
|---|---------|----------|--------------|
| — | None | — | No new-scope blocker was found on the current tree. |

### Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| `src/sh2.c`, `src/sh2.h` | Profile-6 dispatch, delayed branch state, staged RTE and private seam | ✓ VERIFIED | Substantive source; actual core dispatch and internal-only declarations are wired into the core. |
| `src/core.c`, `src/scsp.c` | Bounded atomic frame access, interrupt eligibility and tick-cap protection | ✓ VERIFIED | Three-access exception preflight and production wait behavior are present; prior core contracts exercise the paths. |
| `tests/sh2_noncontrol_contract.c` | Literal exception, branch, RTE, interrupt and full-word contracts | ✓ VERIFIED | Includes the production translation units and drives `vs_instance_advance`; registered in CMake. |
| `tests/fixtures/sh2-noncontrol/vectors.h` | Independent literal semantic expectations and manual identities | ✓ VERIFIED | Used by contract and form-report mode; report mode contains only successful cases. |
| `src/sh2_decode.c`, `tests/sh2_decode_oracle.py`, `tests/sh2_decode_dump.c` | Canonical decoding cross-checked against the pinned disassembler | ✓ VERIFIED | Registered full-domain oracle and retained mutant rejection. |
| `tests/kernel_runner.c` | Real profile-6 result execution and opt-in consumed-dispatch trace | ✓ VERIFIED | Uses public advance; trace records only consumed guest instructions. |
| `scripts/build_sh2_kernels.py`, `tests/kernels/expected-vectors.json`, `tests/kernels/provenance.json` | Rebuild and compare exact kernel results with bounded failure controls | ✓ VERIFIED | Eight-kernel set, digest and host expectation gates feed the registered oracle. |
| `build/headless/sh2-kernel-oracle/oracle-coverage.json`, sanitized counterpart | Generated form coverage evidence | ✓ VERIFIED | Both retained reports have 142 forms and no missing semantic checks. |
| `CMakeLists.txt`, `scripts/check.py` | Required registration and safe headless selection | ✓ VERIFIED | Contract, decoder, incomplete-control and kernel-oracle entries are registered/allowlisted; cached AppKit/native toggles are OFF. |
| `docs/api-contract.md`, `tests/kernels/README.md` | Behavior, policies and qualification limits | ✓ VERIFIED | Explicitly labels synthetic tick, false-slot policy, software evidence and hardware/timing limits. |
| `22-SECURITY.md`, `22-REVIEW.md`, `22-REVIEW-DISPOSITION.md` | Independent security and code-review gates | ✓ VERIFIED | Zero open security threats and zero open review findings. |

### Plan Prohibitions and Owner Decisions

| Constraint | Status | Evidence |
|---|---|---|
| Do not use protected firmware, retail software or private inventories as fixtures. | ✓ VERIFIED | Phase fixture is synthetic literal opcodes and manual-derived expected values; no protected fixture is in the changed inputs. |
| Keep the interrupt seam test-only; do not add production source, delivery or wake authority. | ✓ VERIFIED | Private seam in `src/sh2.h`; production waiting passes level zero; public profile continues to report unavailable. |
| Do not describe software-oracle agreement as Saturn hardware or timing qualification. | ✓ VERIFIED | `docs/api-contract.md`, kernel README and retained records state the limits; evidence marks `canonical: false`. |
| Do not treat host-C comparison as authority for native app or installed validation. | ✓ VERIFIED | Headless cache has AppKit/native tests OFF; records classify native/installed targets as not run. |
| Preserve D-01, D-02, D-04, D-06, D-08 and D-09. | ✓ VERIFIED | Truths 3–10 verify atomic failures, no actual slot on false `BT/S`/`BF/S`, target+2 slot loads, staged RTE, and no-accept state separate from slot state. |

### Key Link Verification

| From | To | Via | Status | Details |
|---|---|---|---|---|
| `src/sh2.c` | `src/core.c` | `sh2_enter_exception` calls `vs_core_exception_frame` before CPU commit | ✓ WIRED | Direct call and access preparation/commit path verified in source. |
| `tests/sh2_noncontrol_contract.c` | `src/sh2.c`, `src/core.c`, `src/sh2_decode.c` | Test translation unit includes production sources and drives `vs_instance_advance` | ✓ WIRED | Includes `../src/core.c`, `../src/scsp.c`, `../src/sh2_decode.c` and `../src/sh2.c`; CMake registers the contract executable. |
| `tests/sh2_noncontrol_contract.c` | `tests/fixtures/sh2-noncontrol/vectors.h` | Literal expected values and semantic source identities | ✓ WIRED | Included by the contract; successful vector assertions generate the semantic inventory. |
| `CMakeLists.txt` | contract and oracle commands | Registers `sh2_noncontrol_contract`, decoder oracle and `sh2_kernel_oracle` with the admitted runner paths | ✓ WIRED | CMake passes both runner executable paths to the builder (`--forms-runner`, `--runner`). |
| `scripts/build_sh2_kernels.py` | `tests/kernel_runner.c` | Exact admitted runner path, profile 6, batch/trace comparison | ✓ WIRED | Registered oracle compares batch results with actual consumed-dispatch traces. |
| `scripts/build_sh2_kernels.py` | `sh2_noncontrol_contract --report-forms` | Exact semantic companion path and bounded JSON inventory | ✓ WIRED | Coverage JSON is published only after result, trace and form checks pass. |
| `src/core.c` | private interrupt request seam | Production waiting checks eligibility with injected level zero | ✓ WIRED | `terminal_waiting` calls `vs_core_interrupt_request_eligible` with level zero; no production request is sourced or delivered. |

### Data-Flow Trace (Level 4)

| Artifact | Data variable | Source | Produces real data | Status |
|---|---|---|---|---|
| `sh2_noncontrol_contract` | CPU state, memory, typed fault and consumed ticks | Actual profile-6 execution via `vs_instance_advance` for literal inputs | Yes | ✓ FLOWING |
| `kernel_runner` | 17 result words and traced form IDs | Guest image execution; trace added only after a one-tick slice consumed an instruction | Yes | ✓ FLOWING |
| Host comparison | Expected 17 words per kernel | Fresh sanitized host-C build of each project kernel source | Yes, independent of guest output | ✓ FLOWING |
| `oracle-coverage.json` | Manual coverage and dispatched kernel list | Successful form assertions joined with validated trace IDs | Yes | ✓ FLOWING |

### Behavioral Spot-Checks

These are retained results from the current frozen-source headless run and the retained sanitizer run; no command was rerun during this verification (no rebuild, no CTest).

| Behavior | Command / evidence | Result | Status |
|---|---|---|---|
| Full fixture-free headless allowlist | `./scripts/check.sh --headless`; `build/headless/headless-evidence.json` (Dec 8 21:30) | PASS, 43/43 selected tests, noncanonical software evidence | ✓ PASS |
| Every profile-6 opcode word and semantic form | Retained `sh2_noncontrol_contract` output in `build/headless/headless-ctest.xml` | `valid=53752 invalid=11784 total=65536`; 129/129 non-control and 142/142 manual semantic forms; PASS | ✓ PASS |
| Independent full-domain decoder | Retained `sh2_decode_oracle` output | `pass valid=53752 invalid=11784 forms=142`; deliberate mutant rejected (`decode_mismatch`) | ✓ PASS |
| Compiled-C comparison and combined form report | Retained `sh2_kernel_oracle` output | Eight kernels × 17 words; `forms=142 manual_vectors=142 dispatch_observed=90 without_semantic_check=0` | ✓ PASS |
| Oracle negative controls | Retained `sh2_kernel_incomplete_control` output | `self-test pass controls=41`, including wrong-result and incomplete-set detection | ✓ PASS |
| Full sanitized headless wrapper | `build/headless-sanitize/headless-evidence.json` (retained Dec 5 run) | Aggregate failed: unrelated `original_graphics_game_contract` timed out at 10.12 s; `sh2_noncontrol_contract` and `sh2_kernel_oracle` passed | ⚠️ Recorded caveat; not a Phase 22 behavior failure |

### Probe Execution

No executable `probe-*.sh` path is declared in the Phase 22 plans. Their "flagged probe assumptions" are decision prompts, not runnable probes. The retained contract, decoder and oracle results above are the phase's recorded behavioral evidence; none were rerun here.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|---|---|---|---|---|
| ISA-06 | 22-02, 22-03 | Branch targets, slot behavior, PC-relative operands, partition equivalence and labeled false-slot policy | ✓ SATISFIED | Truths 4–6 and 9; retained branch/RTE/interrupt contracts. |
| EXC-01 | 22-01, 22-02, 22-04 | TRAPA and illegal exception vectors/frame; all valid and invalid words | ✓ SATISFIED | Truths 1–2 and 11; full-word output and literal exception checks. |
| EXC-02 | 22-03 | RTE restores PC/SR with restored status visible in the delay slot | ✓ SATISFIED | Truth 7 and retained RTE cases. |
| EXC-03 | 22-01, 22-03, 22-04 | Failed exception/RTE access is typed and atomic; address errors remain typed, not delivered | ✓ SATISFIED | Truths 3 and 8; source preflight, refusal snapshots and contract results. |
| EXC-04 | 22-03 | Internal acceptance/refusal seam and no-accept behavior; no production source, interrupts unavailable | ✓ SATISFIED | Truths 9–10; private source path and retained matrices. |
| ORC-03 | 22-04, 22-05 | Manual-derived semantic vectors cover all forms and the report names missing coverage | ✓ SATISFIED | Truths 12–13 and 16; 142 manual vectors, no uncovered forms. |
| ORC-04 | 22-05 | Compiled kernels match profile 6 and wrong-result/withheld-kernel controls fail | ✓ SATISFIED | Truths 14–15; eight kernels and retained negative controls. |

All seven Phase 22 requirement IDs are claimed by plans and mapped to Phase 22 in `REQUIREMENTS.md`; no orphaned Phase 22 requirement was found.

### Decision Coverage

All trackable CONTEXT.md decisions are honored by shipped artifacts (9/9; `not_honored: []`). The decision gate is non-blocking and did not influence the status.

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
|---|---|---|---|---|---|---|
| `tests/sh2_noncontrol_contract.c` | EXC-01..04, ISA-06, ORC-03 | Yes | 0 | No | Behavioral (state, memory, fault, ticks) | ✓ PASS |
| `tests/sh2_decode_oracle.py` | EXC-01, ORC-03 | Yes | 0 | No (pinned `objdump` is the external oracle) | Value (all 65,536 words) | ✓ PASS |
| `tests/kernel_runner.c` | ORC-04 | Yes | 0 | No (guest execution vs host-C build) | Behavioral (17 words, consumed dispatches) | ✓ PASS |
| `tests/cpu_classify_sweep.c` | EXC-01 | Yes | 0 | No | Value (baseline digest for profiles 1–5) | ✓ PASS |
| `tests/profile6_contract.c` | EXC-04 | Yes | 0 | No | Value (public unavailability) | ✓ PASS |
| `scripts/build_sh2_kernels.py` | ORC-03, ORC-04 | Yes | 0 | No (host-C expectations independent of guest) | Behavioral (result/trace/set gates, 41 controls) | ✓ PASS |

**Disabled tests on requirements:** 0. (`SKIP_RETURN_CODE 77` marks a missing pinned toolchain as *incomplete*, never pass; it is not a disabled requirement test.)
**Circular patterns detected:** 0.
**Insufficient assertions:** 0.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|---|---:|---|---|---|
| — | — | No debt markers (`TBD`/`FIXME`/`XXX`), placeholder implementations or empty stubs found in phase-touched files. | — | None |

### Human Verification Required

N/A — Infrastructure/foundation phase with no user-facing elements. All acceptance criteria are verifiable programmatically, every behavior-dependent truth is exercised by a retained passing contract target, and the plans contain no `<human-check>` blocks.

### Gaps Summary

No blocking or uncertain gaps remain. The recorded full-sanitizer wrapper timeout is preserved as a separate load-sensitive graphics test limitation; it does not invalidate the retained passing SH-2 contract and kernel-oracle targets. The verification evidence is software-only and does not establish Saturn hardware behavior or timing. The report was refreshed because Phase 23 changed shared files (`src/core.c`, `include/virtuasaturn/core.h`, `docs/api-contract.md`, `scripts/build_sh2_kernels.py`, `CMakeLists.txt`, `tests/profile6_contract.c`); the Phase 22 behavior paths remain intact and the current headless run passes all selected tests.

---

_Verified: 2026-12-09T03:06:58Z_  
_Verifier: Claude (gsd-verifier)_
