---
phase: "06"
slug: "direct-load-profile-and-sh-2-tracer"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-11-10"
---

# Phase 6 — Validation Strategy

## Test Infrastructure

| Property | Value |
|----------|-------|
| Framework | Existing CMake/CTest, strict C17, Python standard library |
| Config file | CMakeLists.txt; scripts/check.py |
| Quick run command | `ctest --test-dir build/native --output-on-failure --no-tests=error -R '^(direct_load_contract|direct_load_assembled|sh2_tracer_fixture_contract|headless_tracer_record)$'` after build |
| Full suite command | `./scripts/check.sh` |
| Sanitizers | `./scripts/check.sh --sanitize`; existing ASan/UBSan mode includes new core/public route |
| Estimated runtime | Current full native 5.99 s; sanitizer 11.91 s (local observations) |

## Sampling Rate

- Verify each observable implementation task with its exact planned automated
  command before committing. Newly created tests must exist before they are
  treated as verification; no passing empty selections.
- Run the canonical full suite after each completed plan wave and before phase
  qualification. Broaden/repeat only after relevant changes or unresolved issues.
- Do not rebuild/download the cross tools in recurring tests. Their validated
  pinned local binaries produce the fixture; missing tooling fails actionably.

## Per-Task Verification Map

All commands run at repository root. New tests are authored before implementation
and must fail on the intended behavioral seam, not a missing executable. CMake
uses the established Unix Makefiles tree and CTest always rejects empty selections.

| Task | Requirements | Type | Automated command | Failure signal | Threat Ref | Status |
|------|--------------|------|-------------------|----------------|------------|--------|
| 06-01 task 1 | PROF-03, LOAD-01, CORE-05, CORE-06 | Public literal tracer | `cmake -G "Unix Makefiles" -S . -B build/native -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DVS_ENABLE_SANITIZERS=OFF && cmake --build build/native --target direct_load_contract profile_contract_tests execution_contract && python3 -c 'import json,subprocess,sys; p=subprocess.run(["ctest","--test-dir","build/native","--show-only=json-v1"],capture_output=True,text=True,timeout=10,check=True); assert len(p.stdout)<=1048576,"registration output too large"; names=[t["name"] for t in json.loads(p.stdout)["tests"]]; required=set(sys.argv[1:]); missing=required-set(names); assert not missing,"missing registered tests: "+repr(sorted(missing)); assert all(names.count(n)==1 for n in required),"duplicate required test"' direct_load_contract profile_contract output_capabilities execution_contract && ctest --test-dir build/native --output-on-failure --no-tests=error -R '^(direct_load_contract\|profile_contract\|output_capabilities\|execution_contract)$'` | Missing test, wrong literal 128/count, changed metadata, ownership/refusal or old-profile regression | T-06-01, T-06-02, T-06-05 | passed; see summaries and current canonical evidence |
| 06-01 task 2 | CORE-05, LOAD-01 | Tool/fixture admission | `python3 scripts/build_sh2_tracer.py --output-dir build/native/fixtures/sh2-tracer --verify --self-test` | Tool/ELF/map/opcode/bounds/reproducibility mismatch or negative admission control accepted | T-06-04, T-06-06 | passed; see summaries and current canonical evidence |
| 06-02 task 1 | all four | ISA/bus/refusal/time | `cmake --build build/native --target direct_load_contract execution_overflow && build/native/direct_load_contract --fixture build/native/fixtures/sh2-tracer/program.bin && python3 -c 'import json,subprocess,sys; p=subprocess.run(["ctest","--test-dir","build/native","--show-only=json-v1"],capture_output=True,text=True,timeout=10,check=True); assert len(p.stdout)<=1048576,"registration output too large"; names=[t["name"] for t in json.loads(p.stdout)["tests"]]; required=set(sys.argv[1:]); missing=required-set(names); assert not missing,"missing registered tests: "+repr(sorted(missing)); assert all(names.count(n)==1 for n in required),"duplicate required test"' direct_load_contract execution_overflow execution_contract shared_machine_contract profile_contract output_capabilities && ctest --test-dir build/native --output-on-failure --no-tests=error -R '^(direct_load_contract\|execution_overflow\|execution_contract\|shared_machine_contract\|profile_contract\|output_capabilities)$'` | Slot skip/duplication, partial fault, sentinel mutation, overflow, mismatched real-guest results/counts or old semantics | T-06-03, T-06-12, T-06-13 (plus prior admission invariants) | passed; see summaries and current canonical evidence |
| 06-03 task 1 | all four | Assembled public headless tracer | `cmake -G "Unix Makefiles" -S . -B build/native -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DVS_ENABLE_SANITIZERS=OFF && cmake --build build/native --target virtuasaturn-headless direct_load_contract && python3 -c 'import json,subprocess,sys; p=subprocess.run(["ctest","--test-dir","build/native","--show-only=json-v1"],capture_output=True,text=True,timeout=10,check=True); assert len(p.stdout)<=1048576,"registration output too large"; names=[t["name"] for t in json.loads(p.stdout)["tests"]]; required=set(sys.argv[1:]); missing=required-set(names); assert not missing,"missing registered tests: "+repr(sorted(missing)); assert all(names.count(n)==1 for n in required),"duplicate required test"' direct_load_assembled sh2_tracer_fixture_contract headless_tracer_record && ctest --test-dir build/native --output-on-failure --no-tests=error -R '^(direct_load_assembled\|sh2_tracer_fixture_contract\|headless_tracer_record)$'` | Missing real observations, wrong values/count, chunk mismatch, offline fixture failure | T-06-07, T-06-08, T-06-09 | passed; see summaries and current canonical evidence |
| 06-03 task 2 | all four | Failure controls/canonical | `ctest --test-dir build/native --output-on-failure --no-tests=error -R '^headless_tracer_record$' && ./scripts/check.sh` | Any wrong-result/fault/short-budget/process failure passes, valid control fails, required evidence skipped/missing | T-06-07, T-06-08, T-06-09, T-06-10 | passed; see summaries and current canonical evidence |
| 06-03 task 3 | all four | Full native/sanitizer/claims | `./scripts/check.sh && ./scripts/check.sh --sanitize` | Either check fails; stale identity, absent/skipped evidence or claims exceed software observations | T-06-11 and all implementation threats | passed; see summaries and current canonical evidence |

Every multi-name batch first uses Python standard-library subprocess/json to
require every expected registered test exactly once. CTest metadata collection has
a 10-second deadline and nonzero, malformed, oversized or missing-name output fails.
The --no-tests=error flag alone is not treated as proof of all required names.

Planning-time registration-guard baseline: the three existing legacy names
profile_contract/output_capabilities/execution_contract pass the guard (exit 0).
Adding the not-yet-created direct_load_contract fails (exit 1), establishing that
one missing name among otherwise matching tests is detected. Running only each
authored metadata guard against the current tree also fails as expected: 06-01
and 06-02 each report missing direct_load_contract; 06-03 reports missing
direct_load_assembled, headless_tracer_record and sh2_tracer_fixture_contract.
These are registration checks, not implementation test results or completed
independent plan review. No guest or source implementation was executed.

The escaped table pipes render literal regex alternation; copy executable command
text from each PLAN.md `<automated>` block. Phase checks retain separate native
and sanitizer 58-second canonical deadlines; baseline timings are observations,
not a guaranteed runtime. The one-time GNU build is outside these checks.

## Edge-Probe Dispositions

The eight rows in 06-EDGE-PROBE.json remain the audit source. Five classified
LOAD-01 rows have defensible explicit criteria in 06-01 `must_haves.truths` and
06-02 task 1. No row is dismissed or silently discarded.

| Requirement/category | Resolution/check | Verification |
|---|---|---|
| LOAD-01 adjacency | Exact-cap and span ending at stack base succeeds; crossing by two bytes or entry at end refuses without mutation | explicit, direct_load_contract |
| LOAD-01 empty | Null, zero, one-byte and odd images refuse; valid zero-size reads follow documented existing sentinel policy | explicit, direct_load_contract |
| LOAD-01 ordering | No collection ordering is introduced; complete-image and entry validation have documented deterministic precedence for simultaneous errors | explicit, direct_load_contract |
| LOAD-01 idempotency | Identical successful reload restarts identical copied state; failed replacement preserves current state | explicit, direct_load_contract |
| LOAD-01 concurrency | Existing per-handle serialization precondition remains; peer instances and interruption between calls preserve independence/reload semantics | explicit, direct_load_contract plus API review |
| PROF-03 unclassified | Flagged unresolved classification; exact requirement is checked by profile/subset/state/output metadata and API source review | unresolved assumption, never auto-resolved |
| CORE-05 unclassified | Flagged unresolved classification; exact requirement is checked by all-form literal/assembled vectors, guest stores and fault/slot assertions | unresolved assumption, never auto-resolved |
| CORE-06 unclassified | Flagged unresolved classification; exact requirement is checked by finite exact work, chunking, zero/cap/overflow and terminal assertions | unresolved assumption, never auto-resolved |

## Prohibition Recall and Gate Scope

Recall considered profile overclaims, protected-content/tool provenance, hardware
access, publication authority, bounds/mutation, hidden host shortcuts, scheduling,
and evidence false positives for each requirement. Routine engineering candidates
are covered by tests/code review; general memory-safety canon goes to independent
security review. Two genuine project values/stops survive: protected-content and
owner hardware/files authority; truthful software-only qualification without
publication authority. All three plans retain the exact `projectProhibitions` projection
as descriptor-less unresolved entries. They are flagged-unverified until honest
semantic source/provenance review adds evidence; no mechanical check is invented.

API coverage is declaration/definition/public-call coverage for this project's
C API; 06-03 contains its concrete matrix. No external service SDK/API is integrated
(Binutils is a command build tool), so an external-integration COVERAGE.md is
inapplicable. No database/schema, AI feature or UI contract is introduced. New
material assumption deltas still require a decision before dependent work; none
was found while planning. Independent implementation/security review follows the
code, with high findings blocking qualification.

## Wave 0 Requirements

- Plan and create meaningful new contract/fixture/runner checks before accepting
  their behaviors. Existing test framework is available; no new framework needed.
- Resolve exact final fixture opcodes, entry, image extent and stack fit from the
  actual assembly/listing/map before freezing the contract.
- Carry toolchain/source evidence from 06-TOOLS-RESEARCH.md; canonical tests use
  local tools offline and never a second encoder fallback.

## Manual-Only Verifications

| Behavior | Why semantic review | Disposition |
|----------|---------------------|-------------|
| Instruction/manual and original-content provenance | Runtime tests do not establish source interpretation or rights | Independent agent source/listing/provenance review; no owner action needed |

Hardware timing, normal boot, physical input/display and other hosts are outside
Phase 6. Missing evidence is not accepted or converted into a human UAT gate.

## Validation Sign-Off

- [x] Plans contain exact runnable commands and observable failure signals.
- [x] Every task has automation or a concrete Wave 0 dependency.
- [x] No three consecutive implementation tasks lack useful feedback.
- [x] New tests are present, nonempty and included in recurring coverage.
- [x] Canonical native and supported sanitizer results are observed after edits.
- [x] Independent semantic review is dispositioned with actual evidence.
- [x] Set validated/compliant fields only after checks establish them.

**Approval:** Validated 2026-11-10 under delegated local scope. Independent coverage review found one LOAD-01 observation gap; `check_successful_load_clears_guest_state` now dirties and reloads state and observes R0–R14, R15, PR, T, prior RAM and reset execution state through guest instructions/public reads. Both canonical modes passed after the last source edits, with all 16 required tests run and no skips/failures. Current machine-readable evidence is `build/{native,sanitize}/check-evidence.json`; historical planning baseline paragraphs above remain dated observations. Code-review fixes add real kept-open FIFO refusal and actionable missing-tool build evidence. Independent semantic/provenance review is retained in 06-COVERAGE-AUDIT.md. Hardware, rights and publication limitations remain explicit; no human UAT needed for this software scope.
