# Phase 3: Input and Evidence Decisions

**Researched:** 2026-11-09  
**Confidence:** MEDIUM overall; project facts are source-read, Python guidance is official documentation, and new API/policy details are recommendations.

## Scope

Phase 3 covers `CORE-04`, `INPUT-01`, `RUN-02`, `RUN-03`, and `RUN-04`. The source requirements are:

- `[VERIFIED: .planning/REQUIREMENTS.md:24]` “A diagnostic observes shared-memory ordering across both SH-2 execution contexts and one explicitly modeled SCU DMA or interrupt interaction through the common scheduler; expectations cite independent source rationale.”
- `[VERIFIED: .planning/REQUIREMENTS.md:28]` “A caller can supply fixed logical digital-pad state at named guest-time sampling boundaries and reproduce its guest-visible observations.”
- `[VERIFIED: .planning/REQUIREMENTS.md:38]` “Repeated isolated runs with identical profile/content/input/budget produce matching semantic results and deterministic implemented raw outputs, without promoting repeatability to hardware accuracy.”
- `[VERIFIED: .planning/REQUIREMENTS.md:39]` “The evidence harness distinguishes wrong expectations, missing/malformed output, timeout, boot/guest failure, crash and harness failure through deliberate negative controls; skipped evidence cannot pass.”
- `[VERIFIED: .planning/REQUIREMENTS.md:40]` “Each run records build, profile, content provenance, input schedule, time bounds, expected-result origin and unsupported behaviors without protected content or private paths.”

## Project Constraints (from AGENTS.md)

- Keep deterministic machine behavior separate from clocks, filesystem, physical input mapping, presentation, and durable storage.
- Keep the C core portable and dependencies small. A digital diagnostic bridge must not be represented as Saturn SMPC protocol support.
- Keep profile support claims and evidence limits explicit. Do not infer hardware accuracy from repeatability.

## Current Contract (verified)

- `[VERIFIED: include/virtuasaturn/core.h:128-130]` “One attempted instruction, including a fault, costs one tick; these are not SH-2 or Saturn cycles. API refusals preserve instance and result; guest stops are reported in out_result.” The direct profile is the existing one-instruction-dispatch synthetic model.
- `[VERIFIED: docs/api-contract.md:72-74]` “The current header declares diagnostic `load`, `read_memory`, and `advance` operations. No logical-input, media, sector, durable-backup, or snapshot function is declared.”
- `[VERIFIED: tests/headless_record.py:92]` “Phase 2 input schedule must be empty”; the harness already launches the public runner through a Python `subprocess.run` wrapper and checks wrong expectations and budget exhaustion (`tests/headless_record.py:60-61,250-277`).
- `[VERIFIED: CMakeLists.txt:39-68]` CTest already requires a Python interpreter for the diagnostic fixture/harness and gives the headless evidence test a timeout. Host probe returned Python 3.14.4, CMake/CTest 4.4.3, Apple Clang 21. No Python package install is needed.

## Recommendations for Planning

1. **Preserve Phase 2:** `[ASSUMED]` Keep the existing direct-diagnostic profile, tick semantics, and admitted fixture behavior unchanged. Add a separately named shared-machine diagnostic profile that uses the same opaque instance/public advance boundary; do not rename/reinterpret Phase 2 tick records.
2. **Bounded synthetic scheduler:** `[ASSUMED]` Use profile-local integer timestamps and a fixed-capacity event queue. Charge every dispatched event against a finite caller work budget; report timestamp/time progress separately from event dispatch count. Preserve full-request preflight, overflow refusal, and caller-result preservation before mutation. These units are engineering controls, never Saturn cycles.
3. **Explicit ties:** `[ASSUMED]` Use a documented static key `(timestamp, event-class priority, stable source ordinal, per-source sequence)`; never let host arrival order choose a guest result. Proposed diagnostic tie order is input update/latch, SCU event, master SH-2, slave SH-2, then observation. This is a deterministic test policy, not a hardware-priority claim; lock or revise it only after the separate dual-CPU/SCU source findings are reconciled.
4. **Logical input:** `[ASSUMED]` Start with one digital-pad bitmask and a bounded schedule of absolute sample boundaries. Reject unknown bits, duplicate same-pad/same-time entries, past timestamps, and queue overflow atomically. Apply a scheduled state before any same-time guest sampling. Expose it through a documented diagnostic guest-visible latch/read path so guest execution stores the observed value into result memory; do not report the host-supplied mask itself as a guest observation or call this SMPC emulation.
5. **Refusal and guest-failure split:** `[ASSUMED]` Invalid schedule/advance requests consume zero time and preserve machine state, pending/sampled input, and caller outputs. A guest fault remains a guest outcome: retain prior commits, count the faulting dispatch consistently with Phase 2, and report typed cause plus consumed work.
6. **Harness:** `[CITED: https://docs.python.org/3.14/library/subprocess.html]` The current Python standard library supports argv-based child runs, captured streams, return codes, and bounded timeouts; `[CITED: https://docs.python.org/3.14/library/unittest.html]` it reports explicit skipped tests. Keep Python stdlib for the cross-process classifier and C tests for direct API semantics; a C-only harness would duplicate process, timeout, and report plumbing without adding an external package advantage.

### Evidence controls and records

Use three fresh public-runner processes with identical profile, admitted content, input schedule, and budget; compare semantic results and any implemented raw-output digests, excluding host-only timing. Repeatability means repeatability only.

| Primary classification (proposed) | Deliberate control using the same classifier |
|---|---|
| `wrong_expectation` | Existing runner expectation override; require nonzero result and observed mismatch. |
| `missing_output` / `malformed_output` | Wrapper executes the real runner then drops or corrupts stdout; pass captured bytes through normal parser/classifier. |
| `timeout` | Process fixture exceeds the same timeout used by production runner invocation; verify cleanup and retained partial evidence. |
| `guest_failure` | Real runner consumes an authored invalid/unsupported diagnostic and emits its typed guest-fault record; no IPL/firmware boot is in scope. |
| `crash` | Small child fixture terminates abnormally; classify from process termination before attempting JSON validation. |
| `harness_failure` | Invalid executable/launch or injected validator error; distinguish from guest failure and malformed child output. |
| `skipped` | Report reason explicitly. Aggregate status is `INCOMPLETE`/nonzero if any required control was skipped or absent; skip is never pass. |

Each primary failed attempt gets one classification plus raw return code, timeout, bounded stdout/stderr evidence, and parser/guest detail. Preserve per-run profile/build IDs, runner/content/source/manifest digests, fixture recipe, input schedule, requested and consumed bounds, expectation source, unsupported behavior list, and raw-output availability/digests. Strip host paths; bound child output while collecting it, not only after buffering.

## Verification and Adversarial Review

- Public C client: prove same-timestamp tie ordering, input change visible at the named guest boundary, guest-stored observations, deterministic reset/fresh-instance results, and refusal state/output preservation.
- Harness: verify all listed classifier outcomes through its real classifier; require three fresh-run records to match on semantic fields and raw artifact hashes; ensure missing/malformed JSON cannot be masked by exit status zero.
- Adversarial check: hashes and three matching runs can still preserve a deterministic bug. The independently sourced fixture expectations and the separately reported hardware qualification limit remain mandatory; never mark a control pass just because its fixture produced the expected label.
- Security: `[CITED: https://github.com/OWASP/ASVS/blob/master/5.0/docs_en/OWASP_Application_Security_Verification_Standard_5.0.0_en.json]` ASVS 5.0.0 V2.2 Input Validation applies to schedule sizes, timestamps, masks, records, and output bounds; V1 Encoding and Sanitization applies to JSON output. `[ASSUMED]` This local runner has no account, session, or access-control surface. The API is not an in-process sandbox; never place protected fixtures or private paths in evidence.

## Change Triggers / Open Decision

- Reconcile the proposed timestamp priorities against the separate primary-source dual-CPU/SCU research before freezing the Phase 3 diagnostic profile. If that research contradicts the assumed order or identifies an observable event the policy omits, change the priority table, guest expectation source, and tie tests together.
- If deterministic results differ across fresh runs, isolate the first differing semantic/time/raw-output field before changing scheduler policy; host wall-clock observations are not guest state.
- If a required negative control cannot run on a target host, keep that evidence `skipped` and aggregate status incomplete; do not silently downgrade it to pass.

## Sources

- `[VERIFIED: .planning/ROADMAP.md:58-68]` Phase 3 goal and acceptance criteria.
- `[VERIFIED: include/virtuasaturn/core.h:128-134]`, `[VERIFIED: docs/api-contract.md:60-74]`, `[VERIFIED: tests/headless_record.py:60-61,250-347]`, `[VERIFIED: CMakeLists.txt:39-68]` current API, refusal, runner, and harness patterns.
- `[CITED: https://docs.python.org/3.14/library/subprocess.html]` child process capture, return codes, and timeout behavior.
- `[CITED: https://docs.python.org/3.14/library/unittest.html]` explicit skip outcomes.
- `[CITED: https://github.com/OWASP/ASVS/blob/master/5.0/docs_en/OWASP_Application_Security_Verification_Standard_5.0.0_en.json]` current ASVS 5.0.0 chapter mapping.

## Assumptions Log

| # | Assumption | Risk if wrong |
|---|---|---|
| A1 | Separate diagnostic profile can preserve Phase 2 compatibility while sharing one core/API implementation. | Planner may need a different profile boundary if requirements demand one profile only. |
| A2 | Input-first, SCU, master, slave, observation is an acceptable synthetic tie policy after hardware-source reconciliation. | Incorrect/contradictory order changes diagnostic results; do not freeze before the trigger above. |
| A3 | Three fresh runs are enough for this small deterministic evidence slice. | More repetitions may be warranted if runtime noise or intermittent nondeterminism appears. |

**Package audit:** Not applicable; recommendations add no external package.  
**Research date:** 2026-11-09. **Revisit:** before Phase 3 plan approval if the hardware research changes event semantics.
