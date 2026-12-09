---
phase: 23-proof-and-qualification
verified: 2026-12-09T02:41:00Z
status: passed
score: 7/7 must-haves verified
behavior_unverified: 0
overrides_applied: 0
source_commit: 89aca685ff47204ab6dde4e03cf9d772611e8df3
last_source_change: cc87471
covered_files:
  - .planning/phases/23-proof-and-qualification/23-01-PLAN.md
  - .planning/phases/23-proof-and-qualification/23-01-SUMMARY.md
  - .planning/phases/23-proof-and-qualification/23-02-PLAN.md
  - .planning/phases/23-proof-and-qualification/23-02-SUMMARY.md
  - .planning/phases/23-proof-and-qualification/23-03-PLAN.md
  - .planning/phases/23-proof-and-qualification/23-03-SUMMARY.md
  - .planning/phases/23-proof-and-qualification/23-04-PLAN.md
  - .planning/phases/23-proof-and-qualification/23-04-SUMMARY.md
  - .planning/phases/23-proof-and-qualification/23-05-PLAN.md
  - .planning/phases/23-proof-and-qualification/23-05-SUMMARY.md
  - .planning/phases/23-proof-and-qualification/23-QUAL01-FINAL.json
  - .planning/phases/23-proof-and-qualification/23-REVIEW.md
  - .planning/phases/23-proof-and-qualification/23-SECURITY.md
  - .planning/phases/23-proof-and-qualification/23-VALIDATION.md
  - build/headless-sanitize/installed-headless.json
  - build/headless/headless-evidence.json
  - build/headless/installed-headless.json
  - build/headless/profile6-proof/profile6-proof.json
  - docs/qualification.md
  - include/virtuasaturn/core.h
  - src/core.c
  - src/sh2_run.c
  - tests/installed/consumer.c
covered_digest: "v4:sha256:f49246be9954dfd395b382d2c2cd7a948617854e81f298fac9c06e203cca1fc0"
re_verification:
  previous_status: passed
  previous_score: 6/6 requirements
  gaps_closed: []
  gaps_remaining: []
  regressions: []
---

# Phase 23: Proof and Qualification Verification Report

**Phase Goal:** A developer can run their own small program on profile 6,
original guests and an installed consumer prove the route, and the record states
exactly what was and was not observed.

**Verified:** 2026-12-09T02:41:00Z on frozen source
`89aca685ff47204ab6dde4e03cf9d772611e8df3` (last source change `cc87471`).
**Status:** passed.
**Re-verification:** Yes — digest refresh against the current tree. The prior
report was stale only because it was written before the final `23-05-SUMMARY.md`,
`REQUIREMENTS.md`, `ROADMAP.md` and `STATE.md` writes. The covered
evidence/source files are unchanged: `git diff 89aca68..HEAD` over
`src/ include/ tests/ scripts/ CMakeLists.txt docs/` reports only
`docs/qualification.md` (an allowed post-freeze documentation edit); no measured
code changed after the freeze.

## Goal Achievement

All evidence below is headless, non-canonical software evidence. No native or
AppKit command ran during execution or verification. Canonical evidence remains
bound to its historical v1.3 source and is not claimed for this phase.

### Observable Truths

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | A developer runs their own image headlessly with a tick budget and gets stop reason, typed fault, CPU state and requested memory; oversized, malformed or missing input is refused. (RUN-01) | ✓ VERIFIED | `src/sh2_run.c` is a bounded POSIX public-API runner (`virtuasaturn-sh2-run`): `O_NOFOLLOW` open, regular-file and before/after `fstat` checks, empty/oversize/odd refusal (`:206-221`), 1..200000 tick limit (`:136-137`), 4096-byte memory span (`:99-115`), and a result line carrying `stop_reason`, `fault`, `cpu` and `memory` (`:304-341`). `tests/profile6_runner_contract.py` exercises the schema, stops, bounds and refusals; the recorded plain gate ran it (43/43). |
| 2 | A public consumer reads copied CPU state through an additive query whose refusals leave caller storage and machine state unchanged. (RUN-02) | ✓ VERIFIED | `vs_cpu_state` and `vs_instance_get_cpu_state` in `include/virtuasaturn/core.h`/`src/core.c:793-815` stage a local `state` and publish only on success; null and non-profile-6 refusals return before `*out_state` is written, and no machine field is mutated. `tests/profile6_contract.c` covers null/profile precedence and sentinel-unchanged storage across refusals. |
| 3 | An original assembly guest exercising exceptions and a compiled C guest reach independently authored results; wrong-vector, wrong-saved-PC and altered-result controls fail. (PRF-01) | ✓ VERIFIED | `tests/fixtures/profile6-exception/program.s` + `expected.json`; `build/headless/profile6-proof/profile6-proof.json` records `status: pass`, with `wrong_vector` (`profile6_proof_assembly_word:trap_handler`), `wrong_saved_pc` (`:trap_saved_pc`) and `altered_c_result` (`profile6_proof_c_word:4`) all `rejected`, and `reason_guard` `failed_closed`. The compiled-C guest's 17 host words equal its run words (freshly built sanitized expectations). |
| 4 | An installed, relocated consumer exercises profile 6 through public headers only. (PRF-02) | ✓ VERIFIED | `tests/installed/consumer.c:458` exact `argc==2 --profile6-state` mode reads branch-delay state through `vs_instance_get_cpu_state`; both `build/headless/installed-headless.json` (5.967 s) and `build/headless-sanitize/installed-headless.json` (16.434 s) report `status: pass`, `canonical: false`, and identical `profile6_public` state. |
| 5 | The qualification record gives before/after instruction throughput with identical output digests and no speed claim. (QUAL-01) | ✓ VERIFIED | `23-QUAL01-FINAL.json` `status: match` for all five guests, five after samples per selected median, run source commit `89aca68`, bound to the retained baseline `036f4816…`. `docs/qualification.md` records the medians/rates, load and tracer noise, and states it is a measurement only with no speed claim. |
| 6 | The qualification record gives measured check time and size against unchanged bounds and states observed and unobserved items; without an owner grant, claims are headless-only. (QUAL-02) | ✓ VERIFIED | `docs/qualification.md` Phase 23 delta records 43/43 plain (6.039 s), 8/8 focused sanitizer (7.18 s), both installed routes (5.967 s / 16.434 s of 40), 219,609 of 262,144 copied bytes, 51,459 of 65,536 tracer bytes, all unchanged bounds, and an explicit unobserved list (hardware, timing, interrupts, native, canonical, other hosts). No owner grant exists; the qualification is headless-only. |
| 7 | Independent reviewers examine the integrated source and audit the identified threats; no high severity threat remains open. | ✓ VERIFIED | `23-REVIEW.md`: 0 critical; WR-02, IN-01, IN-03, IN-05 and the post-freeze QUAL-01 `image_sha256` fix fixed; WR-01, IN-02, IN-04 accepted residuals. `23-SECURITY.md`: independent ASVS L1 audit, 16/16 threats closed or accepted, `threats_open: 0`. |

**Score:** 7/7 truths verified (0 present, behavior-unverified).

### Deferred Items

None. All Phase 23 requirements are closed in this phase; the native-authority
question remains an owner boundary, not a deferred implementation item.

### Advisory (New Scope, Unevidenced)

None. No new-scope blocker was raised; no advisory downgrade was needed.

### Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| `.planning/phases/23-proof-and-qualification/23-QUAL01-FINAL.json` | Frozen-source per-guest output equality and measured throughput | ✓ VERIFIED | `status: match`, run source commit `89aca68`, baseline `036f4816…`, recheck `9f5a61d2…`, five guests, five samples per median. |
| `docs/qualification.md` | Current measurement, bound and observation summary | ✓ VERIFIED | Phase 23 delta appended and linked to `23-QUAL01-FINAL.json`; records medians/rates, digest parity, load, sizes and the observed/unobserved boundary. |
| `.planning/phases/23-proof-and-qualification/23-VALIDATION.md` | Final command ladder results and matrix | ✓ VERIFIED | `status: complete`, `nyquist_compliant: true`; plain, sanitizer, installed and QUAL-01 results recorded with identities. |
| `.planning/phases/23-proof-and-qualification/23-REVIEW.md` | Independent review and dispositions | ✓ VERIFIED | Integrated review plus focused re-review of the `image_sha256` fix. |
| `.planning/phases/23-proof-and-qualification/23-SECURITY.md` | Independent source-grounded security verdict | ✓ VERIFIED | `status: verified`, `threats_open: 0`, 16 register rows. |
| `include/virtuasaturn/core.h`, `src/core.c`, `src/sh2_run.c` | Public copied query and bounded developer runner | ✓ VERIFIED | Declarations/definitions present and substantive; frozen identities match the plain-gate identity map (`src/core.c` `85d475e0…`, `src/sh2_run.c` `56eafb42…`, header `3d610038…`). |
| `tests/installed/consumer.c`, `tests/installed_consumer.py` | Relocated public-only profile-6 observation | ✓ VERIFIED | Both fresh installed modes pass and bind the moved package identities. |
| `tests/profile6_contract.c`, `tests/profile6_runner_contract.py` | Public query and runner contracts | ✓ VERIFIED | Registered in `CMakeLists.txt:691-707`; recorded as run and passing in the plain gate. |

### Key Link Verification

| From | To | Via | Status | Details |
|---|---|---|---|---|
| `docs/qualification.md` | `23-QUAL01-FINAL.json` | Baseline hash, current source hashes and five-guest comparison | ✓ WIRED | The delta links the record and repeats its `status: match`, commit and medians; the record's `source_identity.after_sha256` matches the frozen sources. |
| `23-VERIFICATION.md` | `23-SECURITY.md` | Independent source-bound disposition and review closure | ✓ WIRED | This report cites the security verdict and review dispositions; both artifacts are present and internally consistent. |
| `scripts/build_sh2_kernels.py` | `virtuasaturn-sh2-run` | Exact admitted runner path and headless cache switches | ✓ WIRED | The proof report was produced through the admitted runner and records image/runner identities. |
| `tests/installed_consumer.py` | installed public header/archive | Relocated configure/build/link closure and identity binding | ✓ WIRED | Both installed reports record the moved header/archive and copied consumer identities. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|---|---|---|---|---|
| `23-QUAL01-FINAL.json` | per-guest `after_wall_ns_all` / `baseline_outputs` | `scripts/capture_cpu_baseline.py` `run_throughput` over the retained five guests | Yes — five measured samples per guest, compared to the retained baseline | ✓ FLOWING |
| `profile6-proof.json` | assembly/compiled-C `run.words` and controls | `scripts/build_sh2_kernels.py` proof mode invoking the real runner | Yes — real guest execution, with four negative controls rejected | ✓ FLOWING |
| `installed-headless.json` | `profile6_public` | `tests/installed/consumer.c` through the moved public API | Yes — branch/slot/final state from a real relocated consumer | ✓ FLOWING |

### Behavioral Spot-Checks

These are retained recorded results from the final frozen-source runs, inspected
during verification; they were not rerun, so the covered evidence bytes are
unchanged.

| Behavior | Command / evidence | Result | Status |
|---|---|---|---|
| Full headless allowlist | `./scripts/check.sh --headless`; `build/headless/headless-evidence.json` | PASS, 43/43 run/pass, `canonical:false`, 6.039 s wall / 4.852 s CTest | ✓ PASS (recorded) |
| Focused sanitizer selection | `23-VALIDATION.md`; `23-05-SUMMARY.md` | 8/8 PASS, 7.18 s, no fixtures, OFF/OFF cache | ✓ PASS (recorded) |
| Installed plain route | `tests/installed_consumer.py … --no-native`; `build/headless/installed-headless.json` | PASS, 5.967 s of 40, `canonical:false`, `profile6_public` pass | ✓ PASS (recorded) |
| Installed sanitize route | `… --no-native --sanitize`; `build/headless-sanitize/installed-headless.json` | PASS, 16.434 s of 40, `canonical:false`, `profile6_public` pass | ✓ PASS (recorded) |
| Five-guest measurement | `23-QUAL01-FINAL.json` | `status: match`, all five guests, five after samples each | ✓ PASS (recorded) |
| Measurement pure controls | `python3 -B tests/test_cpu_baseline_measurement.py` | 12/12 OK | ✓ PASS (recorded) |
| Proof report | `build/headless/profile6-proof/profile6-proof.json` | `status: pass`, three controls rejected, reason guard failed closed, host words match | ✓ PASS (recorded) |

### Probe Execution

N/A — Phase 23 declares no `probe-*.sh` and no probe-based success criterion.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|---|---|---|---|---|
| RUN-01 | 23-01 | Bounded headless developer runner with stop/fault/CPU/memory output and input refusals | ✓ SATISFIED | `src/sh2_run.c`; `tests/profile6_runner_contract.py`; frozen plain gate 43/43. |
| RUN-02 | 23-01, 23-03 | Additive copied CPU-state query with refusal preservation | ✓ SATISFIED | `include/virtuasaturn/core.h`, `src/core.c:793-815`; `tests/profile6_contract.c`; relocated observation binds the same shape. |
| PRF-01 | 23-02 | Assembly exception guest and compiled-C guest with failing negative controls | ✓ SATISFIED | `tests/fixtures/profile6-exception/`; `profile6-proof.json` all controls rejected, reason guard failed closed. |
| PRF-02 | 23-03 | Relocated installed consumer through public headers only | ✓ SATISFIED | `tests/installed/consumer.c:388-458`; both headless installed reports pass. |
| QUAL-01 | 23-04, 23-05 | Before/after throughput with identical outputs and no speed claim | ✓ SATISFIED | `23-QUAL01-FINAL.json` `status: match`; `docs/qualification.md` measurement-only statement. |
| QUAL-02 | 23-05 | Observed/unobserved boundary, check time and size against unchanged bounds, headless-only without grant | ✓ SATISFIED | `docs/qualification.md`; `23-VALIDATION.md`; unchanged bounds and explicit unobserved list; no owner grant. |

### Bounds and Authority

- Unchanged: 58 s canonical, 300 s headless, 40 s installed (36 s trigger),
  65,536 per copied file / 262,144 aggregate, 65,536-byte tracer builder,
  4,096-byte proof image, 200,000-tick cap, 10 s CTest timeout, 7 s proof child.
- Copy actual 219,609 of 262,144; tracer builder 51,459 of 65,536.
- No native or AppKit command ran. Native authority is not granted. Any
  native-authority question is deferred to the orchestrator/owner with the
  DEBT-VERIFICATION.md §6 terms and does not change this headless-only verdict.

### Unobserved

Saturn hardware behavior, hardware timing, production interrupt delivery,
native/AppKit behavior, canonical evidence (bound to its historical v1.3
source), and behavior on other hosts remain unobserved. The full sanitizer
aggregate is not claimed: Phase 22 retained an unrelated
`original_graphics_game_contract` child timeout, and this phase does not retry
it.

### Decision Coverage

No trackable decisions in CONTEXT.md (handler skipped, non-blocking).

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
|---|---|---|---|---|---|---|
| `tests/profile6_contract.c` | RUN-02 | yes | 0 | no | value/behavioral | ✓ PASS |
| `tests/profile6_runner_contract.py` | RUN-01 | yes | 0 | no | behavioral (schema, stops, refusals) | ✓ PASS |
| `scripts/build_sh2_kernels.py` proof mode | PRF-01 | yes | 0 | no (independently authored expectations + compiled-C oracle) | behavioral + negative controls | ✓ PASS |
| `tests/installed_consumer.py` / `tests/installed/consumer.c` | PRF-02 | yes | 0 | no | behavioral | ✓ PASS |

**Disabled tests on requirements:** 0. **Circular patterns detected:** 0.
**Insufficient assertions:** 0.

### Anti-Patterns Found

None. No unreferenced `TBD`/`FIXME`/`XXX` markers in any phase-modified source,
test, script or doc file; no placeholder/empty-return stubs in the changed
implementation paths.

### Human Verification Required

N/A — infrastructure/foundation phase with no user-facing elements. All
acceptance criteria are verifiable programmatically, and no truth is
behavior-unverified.

### Gaps Summary

No blocking gap remains. The only defect found during execution — the frozen
`run_throughput` omitting `image_sha256` — was fixed in `cc87471`, independently
re-reviewed clean (`89aca68`), and the complete evidence set was rerun on the
new frozen source. All six Phase 23 requirements are satisfied by headless
software evidence with the stated observation limits.

---

_Verified: 2026-12-09T02:41:00Z_
_Verifier: the agent (gsd-verifier)_
