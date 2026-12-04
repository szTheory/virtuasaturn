---
phase: 20-cpu-seam-and-oracles
verified: 2026-12-04T21:02:54Z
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
  - .planning/phases/20-cpu-seam-and-oracles/20-BASELINE.md
  - .planning/phases/20-cpu-seam-and-oracles/20-FIRST-FAILING-RUNS.json
  - .planning/phases/20-cpu-seam-and-oracles/20-FIRST-FAILING-RUNS.md
  - .planning/phases/20-cpu-seam-and-oracles/20-LAUNCH-CHECK.md
  - .planning/phases/20-cpu-seam-and-oracles/20-QUAL01-RECHECK.json
  - .planning/phases/20-cpu-seam-and-oracles/20-REVIEW-FIX.md
  - .planning/phases/20-cpu-seam-and-oracles/20-REVIEW.md
  - .planning/phases/20-cpu-seam-and-oracles/20-SECURITY.md
  - .planning/phases/20-cpu-seam-and-oracles/20-VALIDATION.md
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
covered_digest: "v4:sha256:ff47858f40911f849bd166d0deca3875a0061c5310e937f8b7fa7fd171838c58"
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
**Verified:** 2026-12-04T21:02:54Z
**Status:** passed
**Re-verification:** Yes — refreshed against the final source and retained evidence at `edc86ac`.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | Public profile 6 is provisional, based on profile 4 graphics without audio, and reports interrupts and timing unavailable; only its documented compliant VDP2 tuple is admitted. | ✓ VERIFIED | `include/virtuasaturn/core.h:138-146`, `src/core.c:103-124,330-377,551-568,601-631,698-724,887-902`; public contract checks in `tests/profile6_contract.c:1-69,122-145,241-276`. Final-source headless and sanitized JUnit records both show `profile6_contract: ok` (`build/headless/headless-ctest.xml:361-364`; `build/headless-sanitize/headless-ctest.xml:361-364`). The tuple remains a provisional model policy, with hardware limits stated in `docs/qualification.md:1437-1506,1605-1606`. |
| 2 | Profiles 1-5 preserve every-word classification and fault outcomes after the CPU move. | ✓ VERIFIED | The pre-move table has 65,536 rows per profile, class histograms and digests (`tests/fixtures/cpu-baseline/classification.json:14-24,26-34,36-78,79-87`). Final-source plain and sanitized JUnit records say classification matches profiles 1-5 (`build/headless/headless-ctest.xml:366-370`; `build/headless-sanitize/headless-ctest.xml:366-370`); each row includes stop/fault fields (`tests/fixtures/cpu-baseline/classification.json:14`). Final run details are recorded in `20-LAUNCH-CHECK.md:184-199`. |
| 3 | Profiles 1-5 preserve the prior five-guest output digests as well as the classification table. | ✓ VERIFIED | The updated QUAL-01 record says `result: match`; all five guest entries say `comparison: match` across image, stop reason, fault kind, tick/instruction totals, video, PCM and WorkRAM fields (`20-QUAL01-RECHECK.json:2-15,16-95,98-119`). Its baseline record SHA matches the committed baseline when hashed read-only; each recorded source SHA matches current `src/core.c`, `src/headless.c`, `src/scsp.c`, `src/sh2.c` and `src/sh2_decode.c` (`20-QUAL01-RECHECK.json:3,121-127`; the changed decoder is `src/sh2_decode.c:22-25`). The run head and post-fix review commit are `edc86ac`; `reviewed_source_commit` remains the earlier approved source at `7ef8ba1` (`20-QUAL01-RECHECK.json:104-119`). Pre-move guest values are in `tests/fixtures/cpu-baseline/qual01-baseline.json:31-53,83-105,130-152,162-184,209-242`. This is one headless, non-canonical run per guest, not hardware evidence. |
| 4 | CPU execution is separated behind an internal header, wired to core bus services, and included in the library build; the decoder is pure and independently checked against pinned `objdump -m sh2` for all 65,536 words, with a mutant rejected. | ✓ VERIFIED | The internal seam and core-owned bus contract are in `src/sh2.h:4-15,39-67`; core dispatch is in `src/core.c` and `CMakeLists.txt:29`. The pure decoder uses bounded, defined signed arithmetic for masked fields (`src/sh2_decode.c:22-25,27-60`); its API and exhaustive dumper are in `src/sh2_decode.h:27-30,73-91` and `tests/sh2_decode_dump.c:26-45`. The oracle uses pinned `objdump -m sh2 -EB`, compares every row and requires the mutant to fail with `decode_mismatch` (`tests/sh2_decode_oracle.py:403-429,432-444`). Final-source JUnit reports 53,752 valid, 11,784 invalid, 142 forms and mutant rejection in both headless modes (`build/headless/headless-ctest.xml:371-376`; `build/headless-sanitize/headless-ctest.xml:371-376`). Delay-slot legality is outside this decoder (`tests/sh2_decode_oracle.py:1-14`). |
| 5 | Seven original freestanding kernels have host-sanitized expected vectors and reproducible pinned local SH-ELF builds; missing compiler/tool inputs fail as incomplete, and each kernel's first profile-6 failure is retained before those forms are executable. | ✓ VERIFIED | Host vectors have 17 words per kernel and are produced from the host build, not an SH-ELF image (`tests/kernels/README.md:3-18`, `tests/kernels/host_main.c:1-17`, `tests/kernels/kernel.h:14-20`, `scripts/build_sh2_kernels.py:130-142,508-532,577-585`). Pinned local toolchain scope, missing-input exit 77 and non-shipping policy are in `tests/kernels/README.md:22-28,58-74` and `tests/kernels/provenance.json:18-24,301-309`. The final-source kernel oracle passes all seven and the 30-control self-test passes in both modes (`build/headless/headless-ctest.xml:378-386`; `build/headless-sanitize/headless-ctest.xml:378-386`). Execution remains gated to 23 forms (`src/sh2.c:27-65`). The unchanged first-failure record has seven entries and pinned outcomes (`20-FIRST-FAILING-RUNS.json:1-8,9-144`); the reader now verifies its classification digests against profile 4 and rejects malformed claims (`scripts/build_sh2_kernels.py:573-583,755-800,1336-1357`; `20-REVIEW-FIX.md:25-30`). The recorded opcode is 12166 (`0x2f86`), with fault kind 5, five instructions and stop reason 3. The original record order is documented in `20-LAUNCH-CHECK.md:66-74,192-199`. These are headless core observations, not SH-2 correctness results. |

**Score:** 5/5 roadmap criteria verified.

The plan-level must-haves were consolidated into these checks: the CPU seam and pre-move baseline (plans 20-02/05), profile 6 contract (20-06), decoder and gating behavior (20-03/09), kernel provenance and sanitizer controls (20-04/10), launch review, test registration and skip handling (20-01/07), and final evidence/security gates (20-08). Artifacts and their wiring were checked below. One GSD key-link heuristic reported `tests/kernels/expected-vectors.json` to `tests/kernels/host_main.c` as unmatched; manual tracing confirms the link: `scripts/build_sh2_kernels.py:508-532` compiles `host_main.c` with each kernel and `:577-585` compares those host words with the loaded vector file.

## Retained Observations and Limits

This refresh inspected retained source, Git history, review/security documents and existing evidence only. It did not run a build, test, check script, CTest, project binary, or probe. Current HEAD is `edc86ac`; the source review covers the classification-reader and portable sign-extension fixes (`20-REVIEW.md:72-78`, `20-REVIEW-FIX.md:25-42`). The final plain and sanitized headless records contain 40 passes with no failures or skips, omit the seven native/installed names, and record the changed decoder source hash (`20-LAUNCH-CHECK.md:166-204`; `build/headless/headless-evidence.json:434-445,567-575`; `build/headless-sanitize/headless-evidence.json:434-445,567-575`). Their exact evidence and JUnit hashes are recorded at `20-LAUNCH-CHECK.md:184-199`.

The updated QUAL-01 record was captured with `run_head` and `post_fix_review_commit` at `edc86ac`; it reports all five guests matched the committed pre-move baseline, one run per guest, with baseline and current source hashes (`20-QUAL01-RECHECK.json:2-15,16-95,98-129`). Read-only SHA-256 checks confirmed that the baseline and all five listed source hashes match the current files. `reviewed_source_commit` remains `7ef8ba1` as the earlier approved baseline source; it is distinct from the final run head. These outputs are retained local headless observations and are non-canonical.

The seven profile-6 kernel runs stop at their first unsupported form. They establish reproducible fault records and that the kernel programs reach a form not enabled yet; they do not establish correct results for those instructions. The JSON outcome records do not contain a per-entry profile field, but `scripts/build_sh2_kernels.py:641-643,859-872,1448-1449` enforces profile 6 while recording and rechecking each entry. The approved command also explicitly uses `--profile 6` (`20-LAUNCH-CHECK.md:66-74`).

No native/AppKit tests or installed-consumer routes ran in the final headless evidence (`20-LAUNCH-CHECK.md:140-146`). No Saturn hardware behavior was observed. Firmware and retail-disc boot, interrupt behavior, hardware timing, cycle-tuple behavior on a console, behavior under varying host load, canonical sanitizer time, and performance claims remain unqualified. The documentation explicitly says the VDP2 tuple is a provisional model policy and not hardware evidence (`docs/qualification.md:1500-1506,1570-1582`).

## Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| `src/sh2.c`, `src/sh2.h`, `src/core.c`, `CMakeLists.txt` | Internal CPU translation unit and core bus wiring | ✓ VERIFIED | Internal declarations are not part of the installed public header; the library includes the CPU source. |
| `src/sh2_decode.c`, `src/sh2_decode.h`, `tests/sh2_decode_dump.c`, `tests/sh2_decode_forms.py`, `tests/sh2_decode_oracle.py` | Pure decoder, full-word dumper, manual-derived forms and independent oracle | ✓ VERIFIED | Dumper reaches decoder directly; oracle independently calls pinned objdump and checks all words and mutant control. |
| `tests/fixtures/cpu-baseline/classification.json`, `tests/fixtures/cpu-baseline/qual01-baseline.json`, `tests/cpu_classification_contract.py`, `20-QUAL01-RECHECK.json` | Pre-move classification/output records and post-move comparisons | ✓ VERIFIED | Final-source plain and sanitized JUnit confirm classification parity; updated QUAL-01 record at run head `edc86ac` matches all five guests against the baseline across all eight fields (`20-QUAL01-RECHECK.json:6-15,16-95,98-129`). |
| `tests/kernels/*.c`, `tests/kernels/expected-vectors.json`, `tests/kernels/provenance.json`, `scripts/build_sh2_kernels.py`, `tests/kernel_runner.c` | Host expectations, pinned compiler recipe and bounded profile runner | ✓ VERIFIED | Seven source/vector entries are present; tracked kernel files contain no built image, object, ELF, archive or compiler payload. |
| `20-FIRST-FAILING-RUNS.json`, `20-LAUNCH-CHECK.md`, `20-REVIEW.md`, `20-REVIEW-FIX.md`, `20-SECURITY.md`, `docs/qualification.md` | Kernel outcome record, reviewed launch sequence, final code review/security and qualification limits | ✓ VERIFIED | Review is clean at final source `edc86ac`; WR-01/WR-02 are closed, and focused security audit reports zero open threats including T-20-27 (`20-REVIEW.md:72-78`, `20-REVIEW-FIX.md:23-42`, `20-SECURITY.md:29-42,85-90,110-115`). |

## Key Link Verification

| From | To | Via | Status | Details |
|---|---|---|---|---|
| `src/core.c` | `src/sh2.c` | Tick loop invokes the separated CPU step; core owns bus, devices and fault state | ✓ WIRED | `src/sh2.h:13-15,39-67`; `CMakeLists.txt:29`. |
| `src/sh2.c` | `src/sh2_decode.c` | Decode then dispatch by form, with profile-specific form gate | ✓ WIRED | `src/sh2.c:27-65,106-155`; decoder target in `CMakeLists.txt:29`. |
| `tests/sh2_decode_dump.c` | `src/sh2_decode.c` | Textual include permits mutant shadowing | ✓ WIRED | `tests/sh2_decode_dump.c:1-3,22-45`; `tests/sh2_decode_oracle.py:403-429`. |
| `tests/sh2_decode_oracle.py` | Pinned `objdump` | Absolute tool path, version/digest admission, full `-m sh2` comparison | ✓ WIRED | `tests/sh2_decode_oracle.py:403-429`; retained output at `build/headless/headless-ctest.xml:371-376`. |
| `tests/kernels/host_main.c` | `tests/kernels/expected-vectors.json` | Host sanitized kernel output is compared with the vector entry | ✓ WIRED | `scripts/build_sh2_kernels.py:508-532,577-585,909-924`; `tests/kernels/README.md:3-18`. |
| `tests/kernel_runner.c` | `20-FIRST-FAILING-RUNS.json` | Admitted runner result is checked and recorded per kernel | ✓ WIRED | `scripts/build_sh2_kernels.py:859-873,957-978`; `20-FIRST-FAILING-RUNS.json:1-144`. |
| `CMakeLists.txt` | `scripts/check.py` | Five registrations are classified in required/headless selections | ✓ WIRED | `CMakeLists.txt:681-718`; retained registry and selection review in `20-LAUNCH-CHECK.md:29-42,60-74`. |

## Data-Flow Trace (Level 4)

| Artifact | Data variable | Source | Produces real data | Status |
|---|---|---|---|---|
| Profile 6 public metadata | Profile and capability fields | Explicit profile policy and graphics/audio predicates in `src/core.c` | Yes; public query returns configured capabilities | ✓ FLOWING |
| Profile 1-5 classification result | Per-word stop/fault row | Current headless runner; compared with committed pre-move digest table | Yes; retained final JUnit says all five match | ✓ FLOWING |
| Decoder row | Form/register/immediate/displacement fields | `vs_sh2_decode` for each 16-bit word, checked against objdump text | Yes; retained 65,536-word oracle output | ✓ FLOWING |
| Host kernel result words | 17-word vector per kernel | Host compiler runs each original C kernel under ASan/UBSan; output compared with committed vectors | Yes; retained kernel oracle passes all seven | ✓ FLOWING |
| First profile-6 kernel outcome | Fault tuple, ticks, PC/opcode and stop reason | Headless `kernel_runner` on compiled SH-ELF image | Yes, but stops on unsupported opcode 0x2f86 before producing kernel result words | ✓ FLOWING (failure observation only) |
| Post-move QUAL-01 guest outputs | Image, stop/fault, execution counts and output digests per guest | `capture_cpu_baseline.py qual01 --compare` | All five per-guest records match the pre-move baseline at final run head `edc86ac` (`20-QUAL01-RECHECK.json:16-95,98-129`) | ✓ FLOWING |

## Behavioral Spot-Checks

The following are retained outcomes, not runs performed by this verifier.

| Behavior | Command / record | Result | Status |
|---|---|---|---|
| Profile 6 public contract and tuple acceptance/refusal | `profile6_contract`; retained `build/headless/headless-ctest.xml:361-364` and sanitized record | `profile6_contract: ok` | ✓ PASS (retained) |
| Profiles 1-5 all-word classification parity | `cpu_classification_sweep`; retained `build/headless/headless-ctest.xml:366-370` | Baseline matched | ✓ PASS (retained) |
| Full decoder oracle and altered-row control | `sh2_decode_oracle`; retained `build/headless/headless-ctest.xml:371-376` | 53,752 valid, 11,784 invalid, 142 forms; mutant rejected | ✓ PASS (retained) |
| Missing-compiler and record safety controls | `sh2_kernel_incomplete_control`; retained `build/headless/headless-ctest.xml:378-382` | 30 controls pass | ✓ PASS (retained) |
| Seven kernel builds, host vectors and first-failure outcome comparison | `sh2_kernel_oracle`; retained `build/headless/headless-ctest.xml:383-386` | All seven pass the oracle; recorded guest runs stop at unsupported forms | ✓ PASS (retained) |
| Legacy five-guest output parity | `20-QUAL01-RECHECK.json:16-95,98-129` | All five comparisons match across image, stop/fault, execution counts and output digests at run head `edc86ac` | ✓ PASS (retained, non-canonical) |

## Probe Execution

No conventional `scripts/*/tests/probe-*.sh` probe is part of this phase. The host-only UB probe in `tests/kernels/probe/ub_probe.c` is invoked by the kernel verification path (`scripts/build_sh2_kernels.py:535-550,904-918`); the retained `sh2_kernel_oracle` pass is the evidence for that check. This verifier did not execute it.

## Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|---|---|---|---|---|
| CPU-01 | 20-02, 20-05, 20-06, 20-09 | Profile 6 contract; preserve profile 1-5 results/fault classes and admit the recorded compliant tuple | SATISFIED | Final-source profile contract, tuple, every-word classification and all five QUAL-01 outputs match their retained baselines; the latest comparison run is `edc86ac` (`20-QUAL01-RECHECK.json:16-129`). |
| CPU-02 | 20-03, 20-09 | Separate CPU and pure decoder; all words match pinned objdump; altered entry rejected | SATISFIED | Final-source decoder (`src/sh2_decode.c:22-60`, `src/sh2_decode.h`) and `tests/sh2_decode_oracle.py`; retained plain and sanitized full oracle and mutant outcomes (`build/headless/headless-ctest.xml:371-376`; `build/headless-sanitize/headless-ctest.xml:371-376`). |
| ORC-01 | 20-04, 20-10 | Reproducible original freestanding kernels, local compiler provenance, no compiler/image distribution, incomplete when prerequisites are absent | SATISFIED | `tests/kernels/README.md:22-28,58-74`, `tests/kernels/provenance.json:18-24,301-309`, and final-source retained `sh2_kernel_oracle` and incomplete-control results (`build/headless/headless-ctest.xml:378-386`; `build/headless-sanitize/headless-ctest.xml:378-386`). |
| ORC-02 | 20-04, 20-07, 20-08, 20-10 | Host-sanitized expectations and recorded first profile-6 failures before new forms | SATISFIED | Vectors and provenance are wired to host execution; the seven per-kernel fault outcomes, hashes, initial record chronology and post-fix classification validation are retained (`20-FIRST-FAILING-RUNS.json:1-144`, `20-LAUNCH-CHECK.md:66-74,192-199`, `scripts/build_sh2_kernels.py:755-800`). This does not prove the unsupported instructions' results. |
| VER-01 (carry) | 20-01, 20-07 | Explicit headless/native separation and test classification | SATISFIED (carry only) | `CMakeLists.txt:681-718`, `scripts/check.py`, `20-LAUNCH-CHECK.md:29-42,126-160`; roadmap maps VER-01 to Phase 19, so it is not an orphaned Phase 20 requirement. |

No additional requirement ID is mapped to Phase 20 in `.planning/REQUIREMENTS.md:88-91`; no orphaned Phase 20 requirement was found.

## Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|---|---:|---|---|---|
| `scripts/build_sh2_kernels.py` | 1249 | The self-test creates an executable labelled a “placeholder” | Info | It is a scratch runner fixture explicitly documented as never run; it is not production behavior or a result stub. No unreferenced `TBD`, `FIXME` or `XXX` markers or empty implementation stubs were found in the changed implementation files. The requirement-linked test files contain no disabled-test markers. |

## Gaps Summary

No source-level failure, missing artifact, unconnected required path, unverified behavior-dependent truth, or open security threat was found. All five roadmap criteria and all four mapped requirements are verified from source and retained evidence. The final review is clean at `edc86ac` (`20-REVIEW.md:56-78`); the focused security recheck reports zero open threats and all 32 threats closed or accepted-with-trigger, including T-20-27 (`20-SECURITY.md:29-42,85-90,110-115`). Qualification records the post-review headless checks and matching QUAL-01 result (`docs/qualification.md:1584-1606`). The guest-output comparison is a single local headless observation and does not establish hardware correctness or performance.

The security review closes T-20-27 and reports no open threats after the later source fixes (`20-SECURITY.md:21-42,85-90,110-115`). Native/AppKit and installed-consumer tests were not run; console behavior, firmware/disc boot, hardware timing and cycle-tuple behavior remain unobserved. Qualification explicitly limits the VDP2 tuple to a provisional model policy and says no hardware evidence was collected (`docs/qualification.md:1500-1506,1579-1606`). The retained emulator comparison is not independent hardware truth.

### Decision Coverage

The GSD decision-coverage gate found no trackable decisions in `20-CONTEXT.md`; result `honored=0`, `total=0`, `not_honored=[]`. This is advisory only and does not affect the status.

---

_Verified: 2026-12-04T21:02:54Z_
_Verifier: the agent (gsd-verifier)_
