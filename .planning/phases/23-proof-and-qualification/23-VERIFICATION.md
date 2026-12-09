---
phase: 23-proof-and-qualification
verified: 2026-12-09T02:40:00Z
status: passed
score: 6/6 requirements
behavior_unverified: 0
overrides_applied: 0
source_commit: 89aca685ff47204ab6dde4e03cf9d772611e8df3
last_source_change: cc87471
covered_files:
  - .planning/phases/23-proof-and-qualification/23-QUAL01-FINAL.json
  - .planning/phases/23-proof-and-qualification/23-REVIEW.md
  - .planning/phases/23-proof-and-qualification/23-SECURITY.md
  - .planning/phases/23-proof-and-qualification/23-VALIDATION.md
  - .planning/phases/23-proof-and-qualification/23-01-SUMMARY.md
  - .planning/phases/23-proof-and-qualification/23-02-SUMMARY.md
  - .planning/phases/23-proof-and-qualification/23-03-SUMMARY.md
  - .planning/phases/23-proof-and-qualification/23-04-SUMMARY.md
  - build/headless/headless-evidence.json
  - build/headless/installed-headless.json
  - build/headless-sanitize/installed-headless.json
  - build/headless/profile6-proof/profile6-proof.json
  - docs/qualification.md
  - include/virtuasaturn/core.h
  - src/core.c
  - src/sh2_run.c
  - tests/installed/consumer.c
---

# Phase 23: Proof and Qualification Verification Report

**Phase Goal:** A developer can run their own small program on profile 6,
original guests and an installed consumer prove the route, and the record states
exactly what was and was not observed.

**Verified:** 2026-12-09T02:40:00Z on frozen source
`89aca685ff47204ab6dde4e03cf9d772611e8df3` (last source change `cc87471`).
**Status:** passed.
**Re-verification:** Yes — after the authorized `image_sha256` fix and the fresh
frozen-source evidence rerun.

## Goal Achievement

All evidence below is headless, non-canonical software evidence. No native or
AppKit command ran. Canonical evidence remains bound to its historical v1.3
source and is not claimed for this phase.

### Observable Truths

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | A developer runs their own image headlessly with a tick budget and gets stop reason, typed fault, CPU state and requested memory; oversized, malformed or missing input is refused. (RUN-01) | ✓ VERIFIED | `src/sh2_run.c` is a bounded POSIX public-API runner (`virtuasaturn-sh2-run`); `tests/profile6_runner_contract.py` and `tests/profile6_contract.c` cover positive results, typed faults, tick/memory bounds and input refusals; the frozen plain gate passes 43/43. |
| 2 | A public consumer reads copied CPU state through an additive query whose refusals leave caller storage and machine state unchanged. (RUN-02) | ✓ VERIFIED | `vs_cpu_state` and `vs_instance_get_cpu_state` in `include/virtuasaturn/core.h`/`src/core.c` stage a local copy and publish only on success; contract cases cover null/profile precedence and unchanged storage/ticks; the relocated probe observes the same shape. |
| 3 | An original assembly guest exercising exceptions and a compiled C guest reach independently authored results; wrong-vector, wrong-saved-PC and altered-result controls fail. (PRF-01) | ✓ VERIFIED | `tests/fixtures/profile6-exception/program.s` and `expected.json`; `profile6-proof.json` records `status: pass` with `wrong_vector`, `wrong_saved_pc`, `altered_c_result` rejected and `reason_guard` fail-closed; the compiled-C guest matches all 17 freshly built sanitized host words. |
| 4 | An installed, relocated consumer exercises profile 6 through public headers only. (PRF-02) | ✓ VERIFIED | `tests/installed/consumer.c` exact `argc==2 --profile6-state` mode runs only on the `--no-native` route; both fresh installed reports pass with `profile6_public` bound to the moved header/archive/executable identities. |
| 5 | The qualification record gives before/after throughput with identical output digests and no speed claim, measured check time and size against unchanged bounds, and observed/unobserved items; without an owner grant, claims are headless-only. (QUAL-01, QUAL-02) | ✓ VERIFIED | `23-QUAL01-FINAL.json` `status: match` for all five guests with five after samples per median; `docs/qualification.md` Phase 23 section records medians/rates, load, tracer noise, sizes vs caps, and the unobserved boundary; no native grant exists. |
| 6 | Independent review and a source-grounded security audit close the integrated path with no open high finding. | ✓ VERIFIED | `23-REVIEW.md` (0 critical; 4 fixed: WR-02, IN-01, IN-03, IN-05; 3 accepted residuals: WR-01, IN-02, IN-04) and `23-SECURITY.md` (ASVS L1, 16/16 closed/accepted, `threats_open: 0`). |

### Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| `.planning/phases/23-proof-and-qualification/23-QUAL01-FINAL.json` | Frozen-source per-guest output equality and measured throughput | ✓ VERIFIED | `status: match`, run source commit `89aca68`, baseline `036f4816…`, five guests, five samples per median; SHA-256 `3eca211f…1374f1`. |
| `docs/qualification.md` | Current measurement, bound and observation summary | ✓ VERIFIED | Phase 23 delta appended with the five medians/rates, digest parity, load, sizes and the observed/unobserved boundary. |
| `.planning/phases/23-proof-and-qualification/23-VALIDATION.md` | Final command ladder results and matrix | ✓ VERIFIED | Status `complete`, `nyquist_compliant: true`; plain, sanitizer, installed and QUAL-01 results recorded with identities. |
| `.planning/phases/23-proof-and-qualification/23-REVIEW.md` | Independent review and dispositions | ✓ VERIFIED | Integrated review plus focused re-review of the `image_sha256` fix. |
| `.planning/phases/23-proof-and-qualification/23-SECURITY.md` | Independent source-grounded security verdict | ✓ VERIFIED | `status: verified`, `threats_open: 0`, 16 register rows. |
| `include/virtuasaturn/core.h`, `src/core.c`, `src/sh2_run.c` | Public copied query and bounded developer runner | ✓ VERIFIED | Frozen identities match the plain-gate identity map. |
| `tests/installed/consumer.c`, `tests/installed_consumer.py` | Relocated public-only profile-6 observation | ✓ VERIFIED | Both fresh installed modes pass and bind package identities. |

### Key Links

| From | To | Via | Status |
|---|---|---|---|
| `docs/qualification.md` | `23-QUAL01-FINAL.json` | Baseline hash, current source hashes and five-guest comparison | ✓ WIRED |
| `23-VERIFICATION.md` | `23-SECURITY.md` | Independent source-bound disposition and review closure | ✓ WIRED |
| `scripts/build_sh2_kernels.py` | `virtuasaturn-sh2-run` | Exact admitted runner path and headless cache switches | ✓ WIRED |
| `tests/installed_consumer.py` | installed public header/archive | Relocated configure/build/link closure and identity binding | ✓ WIRED |

### Requirements Coverage

| Requirement | Source Plan | Status | Evidence |
|---|---|---|---|
| RUN-01 | 23-01 | ✓ SATISFIED | Bounded public runner, typed faults, exact stops and refusals; frozen plain gate 43/43. |
| RUN-02 | 23-01, 23-03 | ✓ SATISFIED | Additive copied query with refusal preservation; relocated observation binds the same shape. |
| PRF-01 | 23-02 | ✓ SATISFIED | Assembly exception guest, compiled-C guest, three one-field controls plus reason guard. |
| PRF-02 | 23-03 | ✓ SATISFIED | Relocated installed consumer through public headers only, both headless modes. |
| QUAL-01 | 23-04, 23-05 | ✓ SATISFIED | Five-guest before/after medians with identical outputs; measurement only, no speed claim. |
| QUAL-02 | 23-05 | ✓ SATISFIED | Check time, sizes vs unchanged caps, review/security closure, explicit unobserved boundary; headless-only. |

### Behavioral Spot-Checks

These are retained results from the final frozen-source runs, not commands rerun
during verification.

| Behavior | Command / evidence | Result | Status |
|---|---|---|---|
| Full headless allowlist | `./scripts/check.sh --headless`; `build/headless/headless-evidence.json` | PASS, 43/43, non-canonical, 6.039 s / 4.852 s CTest | ✓ PASS |
| Focused sanitizer selection | `ctest -N` + json-v1, then the exact 8-test run | 8/8 PASS, 7.18 s, no fixtures, OFF/OFF cache | ✓ PASS |
| Installed plain route | `tests/installed_consumer.py … --no-native` | PASS, 5.967 s of 40, `canonical:false` | ✓ PASS |
| Installed sanitize route | `… --no-native --sanitize` | PASS, 16.434 s of 40, `canonical:false` | ✓ PASS |
| Five-guest measurement | `capture_cpu_baseline.py qual01 … --runs 5 --measurement-output …` | `status: match`, all five guests, 30.08 s wall | ✓ PASS |
| Measurement pure controls | `python3 -B tests/test_cpu_baseline_measurement.py` | 12/12 OK | ✓ PASS |
| Proof report | `build/headless/profile6-proof/profile6-proof.json` | `status: pass`, all controls rejected | ✓ PASS |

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
native/AppKit behavior, and canonical evidence (bound to its historical v1.3
source) remain unobserved. The full sanitizer aggregate is not claimed: Phase 22
retained an unrelated `original_graphics_game_contract` child timeout, and this
plan does not retry it.

### Gaps Summary

No blocking gap remains. The only defect found during execution — the frozen
`run_throughput` omitting `image_sha256` — was fixed in `cc87471`, independently
re-reviewed clean (`89aca68`), and the complete evidence set was rerun on the
new frozen source. All six Phase 23 requirements are satisfied by headless
software evidence with the stated observation limits.

---

_Verified: 2026-12-09T02:40:00Z_
_Verifier: the agent (gsd-verifier)_
