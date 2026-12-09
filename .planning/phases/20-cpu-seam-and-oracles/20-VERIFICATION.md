---
phase: 20-cpu-seam-and-oracles
verified: 2026-12-09T03:06:20Z
status: passed
score: 5/5 roadmap must-haves verified
covered_files:
  - .planning/phases/20-cpu-seam-and-oracles/20-01-PLAN.md
  - .planning/phases/20-cpu-seam-and-oracles/20-01-SUMMARY.md
  - .planning/phases/20-cpu-seam-and-oracles/20-02-PLAN.md
  - .planning/phases/20-cpu-seam-and-oracles/20-02-SUMMARY.md
  - .planning/phases/20-cpu-seam-and-oracles/20-03-PLAN.md
  - .planning/phases/20-cpu-seam-and-oracles/20-03-SUMMARY.md
  - .planning/phases/20-cpu-seam-and-oracles/20-04-PLAN.md
  - .planning/phases/20-cpu-seam-and-oracles/20-04-SUMMARY.md
  - .planning/phases/20-cpu-seam-and-oracles/20-05-PLAN.md
  - .planning/phases/20-cpu-seam-and-oracles/20-05-SUMMARY.md
  - .planning/phases/20-cpu-seam-and-oracles/20-06-PLAN.md
  - .planning/phases/20-cpu-seam-and-oracles/20-06-SUMMARY.md
  - .planning/phases/20-cpu-seam-and-oracles/20-07-PLAN.md
  - .planning/phases/20-cpu-seam-and-oracles/20-07-SUMMARY.md
  - .planning/phases/20-cpu-seam-and-oracles/20-08-PLAN.md
  - .planning/phases/20-cpu-seam-and-oracles/20-08-SUMMARY.md
  - .planning/phases/20-cpu-seam-and-oracles/20-09-PLAN.md
  - .planning/phases/20-cpu-seam-and-oracles/20-09-SUMMARY.md
  - .planning/phases/20-cpu-seam-and-oracles/20-10-PLAN.md
  - .planning/phases/20-cpu-seam-and-oracles/20-10-SUMMARY.md
  - CMakeLists.txt
  - README.md
  - docs/api-contract.md
  - docs/qualification.md
  - include/virtuasaturn/core.h
  - scripts/build_sh2_kernels.py
  - scripts/capture_cpu_baseline.py
  - scripts/check.py
  - scripts/sh2_admission.py
  - src/core.c
  - src/sh2.c
  - src/sh2.h
  - src/sh2_decode.c
  - src/sh2_decode.h
  - tests/audio_fault_contract.c
  - tests/audio_profile_contract_runner.py
  - tests/cpu_classification_contract.py
  - tests/cpu_classify_public.c
  - tests/cpu_classify_sweep.c
  - tests/cpu_throughput_public.c
  - tests/execution_overflow.c
  - tests/fixtures/cpu-baseline/README.md
  - tests/fixtures/cpu-baseline/classification.json
  - tests/fixtures/cpu-baseline/qual01-baseline.json
  - tests/graphics_work_overflow.c
  - tests/host_audio_sink_contract.c
  - tests/illegal_slot_mutation_contract.py
  - tests/installed/consumer.c
  - tests/installed_consumer.py
  - tests/kernel_runner.c
  - tests/kernels/README.md
  - tests/kernels/arith_logic.c
  - tests/kernels/call_chain.c
  - tests/kernels/compare_test.c
  - tests/kernels/crt0.S
  - tests/kernels/dense_switch.c
  - tests/kernels/expected-vectors.json
  - tests/kernels/host_main.c
  - tests/kernels/kernel.h
  - tests/kernels/multiply_divide.c
  - tests/kernels/narrow_memory.c
  - tests/kernels/probe/ub_probe.c
  - tests/kernels/provenance.json
  - tests/kernels/shifts_rotates.c
  - tests/profile6_contract.c
  - tests/profile_contract.c
  - tests/qualification_evidence_contract.py
  - tests/sh2_decode_dump.c
  - tests/sh2_decode_forms.py
  - tests/sh2_decode_oracle.py
  - tests/smpc_contract.c
covered_digest: "v4:sha256:ae6686dde15faef038a430de45d967c5dfbee67789bca7c8ebba77374fa384bf"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 5/5
  gaps_closed: []
  gaps_remaining: []
  regressions: []
decision_coverage:
  honored: 0
  total: 0
  not_honored: []
---

# Phase 20: CPU seam and oracles Verification Report

**Phase Goal:** Profile 6 exists as a provisional public profile on a separated CPU, and independent decode and compiled-C expectations are in place before new instruction behavior.
**Verified:** 2026-12-09T03:06:20Z
**Status:** passed
**Re-verification:** Yes — refreshed against the current integrated tree and retained evidence.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | Public profile 6 is provisional, based on profile 4 graphics without audio, and reports interrupts and timing unavailable; only its documented compliant VDP2 tuple is admitted. | ✓ VERIFIED | `include/virtuasaturn/core.h:154-163` declares `VS_PROFILE_DIRECT_LOAD_SH2 = 6` with the provisional comment; `src/core.c:108-124` makes it a graphics profile and not an audio profile, and `src/core.c:330-378` admits only the recorded CYCA0L 4444 / CYCA0U FFFF / CYCB0L FFFF / CYCB0U FFFF tuple for profile 6 while profiles 3-5 keep 44EF/FFFF. `tests/profile6_contract.c:1-4,38-49,302-320` checks the public name, the "graphics, no audio; interrupts and timing unavailable" machine string, the zeroed audio/interrupt/timing fields, and tuple admission/refusal. Current plain headless JUnit reports `profile6_contract: ok` (`build/headless/headless-ctest.xml:361-364`). The tuple remains a provisional model policy, not hardware evidence (`docs/qualification.md:1437-1506`). |
| 2 | Profiles 1-5 preserve every-word classification and fault outcomes after the CPU move. | ✓ VERIFIED | The pre-move table has 65,536 rows per profile with class histograms and digests (`tests/fixtures/cpu-baseline/classification.json`; profile entries 1-5 each `line_count: 65536`, class maps and `sha256`). `tests/cpu_classification_contract.py:34,61-85` compares each profile digest against that record and includes a one-digest negative control. Current plain headless JUnit reports `cpu_classification_contract: classification matches the baseline for profiles 1 to 5` (`build/headless/headless-ctest.xml:376-379`). Each baseline row carries stop/fault fields. |
| 3 | Profiles 1-5 preserve the prior five-guest output digests as well as the classification table. | ✓ VERIFIED | The Phase 20 retained QUAL-01 record says `result: match`; all five guest entries say `comparison: match` across image, stop reason, fault kind, tick/instruction totals, video, PCM and WorkRAM fields (`20-QUAL01-RECHECK.json:2-15,16-95,98-119`), captured at Phase 20 run head `edc86ac`. The current frozen-source Phase 23 record is stronger current evidence: `status: match`, run source commit `89aca68`, all five guests (`audio-four-cell-game`, `original-four-cell-graphics`, `original-game`, `sh2-tracer`, `vdp2-frame`) report `status: match` against the retained baseline (`.planning/phases/23-proof-and-qualification/23-QUAL01-FINAL.json`; `canonical: false`, `mode: final-source-throughput-measurement`). Pre-move guest values are in `tests/fixtures/cpu-baseline/qual01-baseline.json`. Both are retained local headless observations, not hardware truth. |
| 4 | CPU execution is separated behind an internal header, wired to core bus services, and included in the library build; the decoder is pure and independently checked against pinned `objdump -m sh2` for all 65,536 words, with a mutant rejected. | ✓ VERIFIED | The internal seam and core-owned bus contract are in `src/sh2.h:1-15,39-103`; core dispatch calls `vs_sh2_step` in the tick loop at `src/core.c:1728`; the library includes `src/sh2.c src/sh2_decode.c` at `CMakeLists.txt:29`. The decoder includes only its own header and `<stdint.h>` and uses bounded, defined signed arithmetic for masked fields (`src/sh2_decode.c:1-60`); its API and exhaustive dumper are in `src/sh2_decode.h` and `tests/sh2_decode_dump.c:1-45`. The oracle uses pinned `objdump -m sh2 -EB`, compares all 65,536 words with pinned counts 53,752 valid / 11,784 invalid, and requires the mutant to fail with `decode_mismatch` (`tests/sh2_decode_oracle.py:40-41,259-281,403-444`). Current plain headless JUnit reports `sh2_decode_oracle: pass valid=53752 invalid=11784 forms=142` and `mutant rejected code=decode_mismatch` (`build/headless/headless-ctest.xml:389-394`). Delay-slot legality is outside this decoder. |
| 5 | Seven original freestanding kernels have host-sanitized expected vectors and reproducible pinned local SH-ELF builds; missing compiler/tool inputs fail as incomplete, and each kernel's first profile-6 failure is retained before those forms are executable. | ✓ VERIFIED | Host vectors have 17 words per kernel and are produced from the host build, not an SH-ELF image (`tests/kernels/expected-vectors.json`; `tests/kernels/host_main.c:1-17`; `tests/kernels/kernel.h`; `scripts/build_sh2_kernels.py:716-744,796-804`). The seven Phase 20 kernels are `arith_logic`, `call_chain`, `compare_test`, `dense_switch`, `multiply_divide`, `narrow_memory` and `shifts_rotates`; a later Phase 21 kernel (`noncontrol_results`) is additive. Pinned local toolchain scope, missing-input exit 77 and non-shipping policy are in `tests/kernels/README.md` and `tests/kernels/provenance.json` (`compiler.target`: "local build, never committed or shipped"; no tracked binary/ELF/archive under `tests/kernels`). Current plain headless JUnit reports `sh2_kernel_incomplete_control: self-test pass controls=41` (`build/headless/headless-ctest.xml:396-399`) and `sh2_kernel_oracle: pass historical_kernels=7 verified_kernels=8 ... result=passed` (`:401-413`). Execution is now beyond the original 23-form Phase 20 gate, so the seven recorded first-failure outcomes are historical evidence from the pre-expansion Phase 20 run (`20-FIRST-FAILING-RUNS.json`, 7 kernels, `outcome_pinned: false`). They establish that the kernels reached then-unsupported forms, not current first failures or correct results for those instructions. |

**Score:** 5/5 roadmap criteria verified.

The plan-level must-haves were consolidated into these checks: the CPU seam and pre-move baseline (plans 20-02/05), profile 6 contract (20-06), decoder and gating behavior (20-03/09), kernel provenance and sanitizer controls (20-04/10), launch review, test registration and skip handling (20-01/07), and final evidence/security gates (20-08). Artifacts and their wiring were checked below. One GSD key-link heuristic reported `tests/kernels/expected-vectors.json` to `tests/kernels/host_main.c` as unmatched; manual tracing confirms the link: `scripts/build_sh2_kernels.py:716-744` compiles `host_main.c` with each kernel, and `:796-804` compares those host words with the loaded vector file.

## Retained Observations and Limits

This refresh inspected retained source, Git history, review/security documents and existing evidence only. It did not run a build, test, check script, CTest, project binary, or probe. The current integrated HEAD is `a230c98`; implementation source was last changed at `cc87471`, and the only change after the Phase 23 frozen source (`89aca68`) is an additive `docs/qualification.md` Phase 23 delta section — no `src/`, `include/`, `tests/`, `scripts/` or `CMakeLists.txt` change. Current plain headless evidence is non-canonical and passes all 43 selected tests (`build/headless/headless-evidence.json`; `status: pass`, `canonical: false`, 43 tests, 0 failed, 0 skipped); it omits the seven native/installed names (`not_run`). The Phase 20 review covers its final source at `edc86ac`, including the classification-reader and portable sign-extension fixes (`20-REVIEW.md:1-90`, `20-REVIEW-FIX.md`).

The latest full sanitizer aggregate record remains the earlier 41-test run and does **not** pass: its only failed selected test is `original_graphics_game_contract`, whose child timed out at the existing 10 s deadline (`build/headless-sanitize/headless-evidence.json`; `build/headless-sanitize/headless-ctest.xml`). That is an unrelated integration timeout, not a Phase 20 CPU test. The Phase 23 qualification records a fresh focused sanitizer selection passing 8/8 under the OFF/OFF cache and does not claim the full aggregate (`docs/qualification.md:1677`). This report claims neither a passing aggregate nor canonical sanitizer behavior.

The QUAL-01 guest-output comparison is a single local headless observation per guest and does not establish hardware correctness or performance. The seven profile-6 kernel runs stop at their first unsupported form; they establish reproducible fault records and that the kernel programs reach a form not enabled at that time, not correct results for those instructions. Execution has since advanced through Phases 21-22 to the full 142-form manual inventory.

No native/AppKit tests or installed-consumer routes ran in the final headless evidence. No Saturn hardware behavior was observed. Firmware and retail-disc boot, interrupt behavior, hardware timing, cycle-tuple behavior on a console, behavior under varying host load, canonical sanitizer time, and performance claims remain unqualified. The documentation explicitly says the VDP2 tuple is a provisional model policy and not hardware evidence (`docs/qualification.md:1500-1506,1570-1582`).

## Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| `src/sh2.c`, `src/sh2.h`, `src/core.c`, `CMakeLists.txt` | Internal CPU translation unit and core bus wiring | ✓ VERIFIED | Internal declarations are not part of the installed public header; the library includes the CPU and decoder sources (`CMakeLists.txt:29`), and the tick loop dispatches `vs_sh2_step` (`src/core.c:1728`). |
| `src/sh2_decode.c`, `src/sh2_decode.h`, `tests/sh2_decode_dump.c`, `tests/sh2_decode_forms.py`, `tests/sh2_decode_oracle.py` | Pure decoder, full-word dumper, manual-derived forms and independent oracle | ✓ VERIFIED | Dumper reaches the decoder directly via textual include; oracle independently calls pinned objdump and checks all words and mutant control. |
| `tests/fixtures/cpu-baseline/classification.json`, `tests/fixtures/cpu-baseline/qual01-baseline.json`, `tests/cpu_classification_contract.py`, `20-QUAL01-RECHECK.json`, `23-QUAL01-FINAL.json` | Pre-move classification/output records and post-move comparisons | ✓ VERIFIED | Current plain headless JUnit confirms classification parity; the Phase 20 record at run head `edc86ac` and the current frozen-source Phase 23 record at `89aca68` both match all five guests against the baseline. |
| `tests/kernels/*.c`, `tests/kernels/expected-vectors.json`, `tests/kernels/provenance.json`, `scripts/build_sh2_kernels.py`, `tests/kernel_runner.c` | Host expectations, pinned compiler recipe and bounded profile runner | ✓ VERIFIED | Seven Phase 20 source/vector entries are present (plus one later additive kernel); tracked kernel files contain no built image, object, ELF, archive or compiler payload. |
| `20-FIRST-FAILING-RUNS.json`, `20-LAUNCH-CHECK.md`, `20-REVIEW.md`, `20-REVIEW-FIX.md`, `20-SECURITY.md`, `docs/qualification.md` | Kernel outcome record, reviewed launch sequence, final code review/security and qualification limits | ✓ VERIFIED | Review is clean at final source `edc86ac`; WR-01/WR-02 are closed, and the focused security audit reports zero open threats including T-20-27 (`20-REVIEW.md:56-90`, `20-REVIEW-FIX.md`, `20-SECURITY.md:1-45`). |

## Key Link Verification

| From | To | Via | Status | Details |
|---|---|---|---|---|
| `src/core.c` | `src/sh2.c` | Tick loop invokes the separated CPU step; core owns bus, devices and fault state | ✓ WIRED | `src/sh2.h:39-103`; `src/core.c:1728`; `CMakeLists.txt:29`. |
| `src/sh2.c` | `src/sh2_decode.c` | Decode then dispatch by form, with profile-specific form gate | ✓ WIRED | `src/sh2.c:463-526`; decoder target in `CMakeLists.txt:29`. |
| `tests/sh2_decode_dump.c` | `src/sh2_decode.c` | Textual include permits mutant shadowing | ✓ WIRED | `tests/sh2_decode_dump.c:1-3,9,22-45`; `tests/sh2_decode_oracle.py:403-444`. |
| `tests/sh2_decode_oracle.py` | Pinned `objdump` | Absolute tool path, version/digest admission, full `-m sh2` comparison | ✓ WIRED | `tests/sh2_decode_oracle.py:226-281,403-429`; retained output at `build/headless/headless-ctest.xml:389-394`. |
| `tests/kernels/host_main.c` | `tests/kernels/expected-vectors.json` | Host sanitized kernel output is compared with the vector entry | ✓ WIRED | `scripts/build_sh2_kernels.py:716-744,796-804,1776`; `tests/kernels/README.md`. |
| `tests/kernel_runner.c` | `20-FIRST-FAILING-RUNS.json` | Admitted runner result is checked and recorded per kernel | ✓ WIRED | `scripts/build_sh2_kernels.py:1205,1815-1836`; `20-FIRST-FAILING-RUNS.json`. |
| `CMakeLists.txt` | `scripts/check.py` | Five registrations are classified in required/headless selections | ✓ WIRED | `CMakeLists.txt:691-744`; retained registry and selection review in `20-LAUNCH-CHECK.md`. |

## Data-Flow Trace (Level 4)

| Artifact | Data variable | Source | Produces real data | Status |
|---|---|---|---|---|
| Profile 6 public metadata | Profile and capability fields | Explicit profile policy and graphics/audio predicates in `src/core.c` | Yes; public query returns configured capabilities | ✓ FLOWING |
| Profile 1-5 classification result | Per-word stop/fault row | Current plain headless runner; compared with committed pre-move digest table | Yes; current JUnit says all five match | ✓ FLOWING |
| Decoder row | Form/register/immediate/displacement fields | `vs_sh2_decode` for each 16-bit word, checked against objdump text | Yes; retained 65,536-word oracle output | ✓ FLOWING |
| Host kernel result words | 17-word vector per kernel | Host compiler runs each original C kernel under ASan/UBSan; output compared with committed vectors | Yes; retained kernel oracle passes all seven historical kernels | ✓ FLOWING |
| First profile-6 kernel outcome | Fault tuple, ticks, PC/opcode and stop reason | Headless `kernel_runner` on compiled SH-ELF image | Yes, but each historical run stopped on an unsupported opcode before producing kernel result words | ✓ FLOWING (failure observation only) |
| Post-move QUAL-01 guest outputs | Image, stop/fault, execution counts and output digests per guest | `capture_cpu_baseline.py qual01 --compare` | All five guests matched the pre-move baseline at Phase 20 run head `edc86ac` and again on the current frozen source `89aca68` (`23-QUAL01-FINAL.json`); non-canonical | ✓ FLOWING |

## Behavioral Spot-Checks

The following are retained outcomes, not runs performed by this verifier. Current plain headless evidence is non-canonical and reports 43 passing selected tests. The earlier full sanitizer record has one unrelated `original_graphics_game_contract` child timeout; the Phase 20 CPU-specific rows listed below pass, and the Phase 23 focused sanitizer selection passes 8/8, but no passing full aggregate is claimed.

| Behavior | Command / record | Result | Status |
|---|---|---|---|
| Profile 6 public contract and tuple acceptance/refusal | Current `profile6_contract`; `build/headless/headless-ctest.xml:361-364` | `profile6_contract: ok` | ✓ PASS (retained plain) |
| Profiles 1-5 all-word classification parity | Current `cpu_classification_sweep`; `build/headless/headless-ctest.xml:376-379` | Baseline matched for profiles 1 to 5 | ✓ PASS (retained plain) |
| Full decoder oracle and altered-row control | Current `sh2_decode_oracle`; `build/headless/headless-ctest.xml:389-394` | 53,752 valid, 11,784 invalid, 142 forms; mutant rejected | ✓ PASS (retained plain) |
| Missing-compiler and record safety controls | Current `sh2_kernel_incomplete_control`; `build/headless/headless-ctest.xml:396-399` | 41 controls pass | ✓ PASS (retained plain) |
| Seven kernel builds and host vectors | Current `sh2_kernel_oracle`; `build/headless/headless-ctest.xml:401-413` | `historical_kernels=7 verified_kernels=8 ... result=passed` | ✓ PASS (retained plain) |
| Aggregate sanitizer headless result | Earlier `build/headless-sanitize/headless-evidence.json`; JUnit | Failed only at `original_graphics_game_contract`: child timeout at the existing 10 s deadline | ✗ FAIL (separate unrelated integration timeout; not represented as Phase 20 CPU evidence; full aggregate not claimed) |
| Focused sanitizer selection | Phase 23 qualification record; `docs/qualification.md:1677` | 8/8 pass under the OFF/OFF cache, 7.18 s | ✓ PASS (retained, non-canonical) |
| Legacy five-guest output parity | `20-QUAL01-RECHECK.json` and `23-QUAL01-FINAL.json` | All five comparisons match across image, stop/fault, execution counts and output digests (Phase 20 at `edc86ac`; Phase 23 at frozen source `89aca68`) | ✓ PASS (retained, non-canonical) |

## Probe Execution

No conventional `scripts/*/tests/probe-*.sh` probe is part of this phase. The host-only UB probe in `tests/kernels/probe/ub_probe.c` is invoked by the kernel verification path (`scripts/build_sh2_kernels.py:744-756`); the retained `sh2_kernel_oracle` pass is the evidence for that check. This verifier did not execute it.

## Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|---|---|---|---|---|
| CPU-01 | 20-02, 20-05, 20-06, 20-09 | Profile 6 contract; preserve profile 1-5 results/fault classes and admit the recorded compliant tuple | SATISFIED | Current-source profile contract, tuple, every-word classification and all five QUAL-01 outputs match their retained baselines; the latest comparison run is the frozen-source Phase 23 record at `89aca68` (`23-QUAL01-FINAL.json`), with the Phase 20 record at `edc86ac` retained (`20-QUAL01-RECHECK.json`). |
| CPU-02 | 20-03, 20-09 | Separate CPU and pure decoder; all words match pinned objdump; altered entry rejected | SATISFIED | Current decoder (`src/sh2_decode.c:1-60`, `src/sh2_decode.h`) and `tests/sh2_decode_oracle.py`; retained plain full oracle and mutant outcomes (`build/headless/headless-ctest.xml:389-394`). |
| ORC-01 | 20-04, 20-10 | Reproducible original freestanding kernels, local compiler provenance, no compiler/image distribution, incomplete when prerequisites are absent | SATISFIED | `tests/kernels/README.md`, `tests/kernels/provenance.json`, and current plain headless `sh2_kernel_oracle` and incomplete-control results (`build/headless/headless-ctest.xml:396-413`); no tracked compiler or image artifact. |
| ORC-02 | 20-04, 20-07, 20-08, 20-10 | Host-sanitized expectations and recorded first profile-6 failures before new forms | SATISFIED | Vectors and provenance are wired to host execution; the seven per-kernel fault outcomes, hashes, initial record chronology and post-fix classification validation are retained (`20-FIRST-FAILING-RUNS.json`, `20-LAUNCH-CHECK.md`, `scripts/build_sh2_kernels.py`). This does not prove the unsupported instructions' results. |
| VER-01 (carry) | 20-01, 20-07 | Explicit headless/native separation and test classification | SATISFIED (carry only) | `CMakeLists.txt`, `scripts/check.py`, `20-LAUNCH-CHECK.md`; roadmap maps VER-01 to Phase 19, so it is not an orphaned Phase 20 requirement. |

No additional requirement ID is mapped to Phase 20 in `.planning/REQUIREMENTS.md`; no orphaned Phase 20 requirement was found.

## Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|---|---:|---|---|---|
| `scripts/build_sh2_kernels.py` | 2240 | The self-test creates an executable labelled a "placeholder" | Info | It is a scratch runner fixture explicitly documented as never run; it is not production behavior or a result stub. No unreferenced `TBD`, `FIXME` or `XXX` markers or empty implementation stubs were found in the changed implementation files. The requirement-linked test files contain no disabled-test markers. |

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
|---|---|---|---|---|---|---|
| `tests/profile6_contract.c` | CPU-01 | Yes | No | No | Value/behavioral (name, fields, tuple admit/refuse) | Sufficient |
| `tests/cpu_classification_contract.py` | CPU-01 | Yes | No | No | Value (per-profile digest equality plus negative control) | Sufficient |
| `tests/sh2_decode_oracle.py` | CPU-02 | Yes | No | No | Behavioral (all 65,536 words plus mutant rejection) | Sufficient |
| `tests/kernel_runner.c` / `scripts/build_sh2_kernels.py` | ORC-01, ORC-02 | Yes | No | No | Value/behavioral (host words, provenance, exit 77 controls) | Sufficient |

**Disabled tests on requirements:** 0.
**Circular patterns detected:** 0 (vectors are host-build outputs; oracle compares against pinned objdump).
**Insufficient assertions:** 0.

## Advisory (New Scope, Unevidenced)

None. This refresh found no new-scope blocker outside the previous must-haves contract.

## Human Verification Required

N/A — infrastructure/foundation phase with no user-facing elements; every Phase 20 acceptance criterion is verifiable programmatically. No truth was left ⚠️ PRESENT_BEHAVIOR_UNVERIFIED.

### Decision Coverage

The GSD decision-coverage gate found no trackable decisions in `20-CONTEXT.md`; result `honored=0`, `total=0`, `not_honored=[]`. This is advisory only and does not affect the status.

## Gaps Summary

No source-level failure, missing artifact, unconnected required path, unverified behavior-dependent truth, or open Phase 20 security threat was found. All five roadmap criteria and all four mapped requirements are verified from the current integrated source plus retained Phase 20 and current plain headless evidence. The final Phase 20 review is clean at `edc86ac` (`20-REVIEW.md:56-90`); its focused security recheck reports zero open threats and all threats closed or accepted-with-trigger, including T-20-27 (`20-SECURITY.md:1-45`). Current plain headless passes all 43 tests. The earlier full sanitizer aggregate fails only on the unrelated `original_graphics_game_contract` child timeout described above; the Phase 23 focused sanitizer selection passes 8/8 and no passing full aggregate is claimed. Qualification records the Phase 20 post-review headless checks and matching QUAL-01 result (`docs/qualification.md:1508-1606`). The guest-output comparison is a single local headless observation and does not establish hardware correctness or performance.

Native/AppKit and installed-consumer tests were not run; console behavior, firmware/disc boot, hardware timing and cycle-tuple behavior remain unobserved. Qualification explicitly limits the VDP2 tuple to a provisional model policy and says no hardware evidence was collected (`docs/qualification.md:1500-1506,1570-1606`). The retained emulator comparison is not independent hardware truth.

---

_Verified: 2026-12-09T03:06:20Z_
_Verifier: Claude (gsd-verifier)_
