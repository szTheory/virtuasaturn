---
phase: 27-proof-and-closure
verified: 2026-12-09T14:43:23Z
status: passed
score: 16/16 must-haves verified
covered_files:
  - ".planning/phases/27-proof-and-closure/27-01-PLAN.md"
  - ".planning/phases/27-proof-and-closure/27-01-SUMMARY.md"
  - ".planning/phases/27-proof-and-closure/27-02-PLAN.md"
  - ".planning/phases/27-proof-and-closure/27-02-SUMMARY.md"
  - ".planning/phases/27-proof-and-closure/27-03-PLAN.md"
  - ".planning/phases/27-proof-and-closure/27-03-SUMMARY.md"
  - ".planning/phases/27-proof-and-closure/27-04-PLAN.md"
  - ".planning/phases/27-proof-and-closure/27-04-SUMMARY.md"
  - ".planning/phases/27-proof-and-closure/27-QUAL03-FINAL.json"
  - ".planning/phases/27-proof-and-closure/27-REVIEW.md"
  - ".planning/phases/27-proof-and-closure/27-SECURITY.md"
  - ".planning/phases/27-proof-and-closure/27-VALIDATION.md"
  - "CMakeLists.txt"
  - "README.md"
  - "docs/api-contract.md"
  - "docs/qualification.md"
  - "include/virtuasaturn/core.h"
  - "scripts/build_sh2_kernels.py"
  - "scripts/capture_cpu_baseline.py"
  - "scripts/check.py"
  - "src/core.c"
  - "tests/fixtures/profile6-interrupt/README.md"
  - "tests/fixtures/profile6-interrupt/expected.json"
  - "tests/fixtures/profile6-interrupt/program.s"
  - "tests/installed/consumer.c"
  - "tests/installed_consumer.py"
  - "tests/kernels/profile6_interrupt.c"
  - "tests/profile6_contract.c"
  - "tests/profile6_interrupt_contract.c"
  - "tests/profile6_mutant_contract.py"
  - "tests/qualification_evidence_contract.py"
  - "tests/scu_raster_contract.c"
covered_digest: "v4:sha256:ed2d2016ea1fb5d493269b8f2f973932aa93b901c78bb039bc88ed927702f43e"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 16/16
  gaps_closed: []
  gaps_remaining: []
  regressions: []
---

# Phase 27: Proof and Closure Verification Report

**Phase Goal:** The interrupt milestone is proven headlessly through an original assembly guest and an additive compiled-C guest, qualified through the installed consumer and the full mutant/partition/throughput ladder, and published through the interrupt profile contract that resolves profile 6's provisional feature condition while keeping its one-way name.
**Verified:** 2026-12-09T14:43:23Z
**Status:** passed
**Re-verification:** Yes — re-run on the current tree after the closeout commit `eb4f8aa` changed `27-04-SUMMARY.md` and `27-VALIDATION.md` (stale fingerprint); no source changed.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | Original GNU-assembled guest sleeps, wakes per frame, counts HBlanks, marks one line with Timer 0 and completes with literal counters through the C contract in ≤4096-tick chunks (roadmap SC1 / GAME-01) | ✓ VERIFIED | `tests/fixtures/profile6-interrupt/program.s` (SLEEP loop, vectors 0x40-0x43, HBlank/Timer handlers); `ctest -R '^profile6_interrupt_guest$'` passed; report words `0000020e/00000002/00000002/434f4d50/.../54304d4b/48424c4b`; contract accepted `[0,2,526,2]` |
| 2 | Contract never textual-includes `src/*.c`, never advances with budget >4096, and observes via `vs_instance_read_memory`, `vs_instance_interrupt_work_get`, `vs_instance_get_cpu_state` | ✓ VERIFIED | `tests/profile6_interrupt_contract.c` includes only `virtuasaturn/core.h` + libc; `PIC_ADVANCE_BUDGET = 4096`; loop clamps `budget` to it; all three public queries called |
| 3 | Builder assembles with the pinned sh-elf toolchain, verifies elf32-sh/sh2/entry and section/symbol layout against `expected.json`, and reproduces the image bit-identically on a double build | ✓ VERIFIED | `build_profile6_interrupt_assembly_twice`; `profile6_interrupt_elf_not_*` checks; report `reproducibility_divergence: 0`; CTest passed |
| 4 | A sub-200,000-tick runner fragment observes the Timer 0 mark; no tick/time/size/width cap raised | ✓ VERIFIED | Runner report `ticks_requested/consumed = 103186` (<200000), memory `00000065000000000000000100000000` matches `expected.json`; `VS_RUN_TICK_LIMIT` and `PROFILE6_PROOF_TICK_LIMIT` both still 200000 |
| 5 | Profiles 1-5 digests and profile-6 exception words are byte-identical to v1.4; installed profile-6 public observation unchanged; bound header/archive identities re-recorded (roadmap SC2 / QUAL-01) | ✓ VERIFIED | `27-QUAL03-FINAL.json` five-guest digests equal baseline (0 mismatches); `profile6_guest_proof` (exception fixture) passed; installed run passed with harness-computed `header_sha256`/`archive_sha256` |
| 6 | Public header names the interrupt source policy as an enum/field for profile 6 only, alongside the raster time policy; asserts `interrupts_available=1`, `hardware_timing_qualified=0`, `0x1f` mask; no new stop reason/status (roadmap SC5 / API-01) | ✓ VERIFIED | `core.h:227` enum `VS_INTERRUPT_SOURCE_POLICY_HIGHEST_LEVEL_FIXED_ORDER = 0`, field at `:244`; `src/core.c:668` sets it in `vs_raster_profile_get`; `scu_raster_contract.c:235-237` and `profile6_contract.c:50,76-78` assert; stop-reason enum still four values |
| 7 | Work query publishes raised/accepted per source, sleep ticks and last line; one-way name `direct-load-sh2-provisional` unchanged while the provisional feature condition is resolved | ✓ VERIFIED | `vs_instance_interrupt_work_info` exposes `raised[4]`, `accepted[4]`, `sleep_ticks`, `last_line`, `last_tick_in_line`, `ims`, `ist`; `src/core.c:561` name unchanged; `docs/api-contract.md` §"Profile 6 interrupt profile contract (Phase 27)" states resolution |
| 8 | Additive compiled-C guest built with pinned sh-elf GCC produces the same 526/2/2 counters with a distinct completion marker; skipped-additive fallback exists | ✓ VERIFIED | `tests/kernels/profile6_interrupt.c`; report `additive.status=pass`, counters `0000020e/2/2`, marker `432b4d4b` vs assembly `434f4d50`; `skipped-additive` path in builder |
| 9 | New installed `--profile6-interrupt-state` record exercises the interrupt path through the installed header and re-records identities | ✓ VERIFIED | `tests/installed/consumer.c:466,521`; `installed_consumer.py:117`; fresh `python3 -B tests/installed_consumer.py ... --no-native` returned `status: pass`, `profile6_interrupt_state` rc 0, `accepted_hblank=1`, `sleep_ticks=754`, `ticks=774` |
| 10 | Each of the twelve named mutants fails its owning assertion (roadmap SC3 / QUAL-02) | ✓ VERIFIED | `tests/profile6_mutant_contract.py` has all 12 rows; `ctest -R '^profile6_mutant_contract$'` passed (4.61 s) |
| 11 | Harness compiles a copy tree, never real `src/*.c` in place; each mutant compiles cleanly under `-Werror` before its run failure is accepted | ✓ VERIFIED | `make_copy_tree` copies contract + 5 sources + headers + include into confined scratch; `COMPILE_FLAGS` include `-Werror`; `compile_failed` never counts as a passing mutant |
| 12 | Unpatched baseline passes (`scu_raster_contract: ok`) and `scu_accounting_ist_case` demonstrates the simultaneous-source rule | ✓ VERIFIED | Harness baseline `scu_raster_contract: ok`; `scu_accounting_ist_case` at `tests/scu_raster_contract.c:756`; CTest passed |
| 13 | Five-guest throughput on the final committed source reports identical image/video/PCM/WRAM digests and counts to the retained qual01 baseline for profiles 1-5, "measurement only, no speed claim" (roadmap SC4 / QUAL-03) | ✓ VERIFIED | `27-QUAL03-FINAL.json`: `status: match`, 5 guests, programmatic compare: 0 digest/count mismatches; `statement: measurement only, no speed claim` |
| 14 | Headless count moves 44→46 deliberately: `REQUIRED`/`HEADLESS` name both new tests (NATIVE unchanged); invariant asserts `len(HEADLESS)==46`; README reads "46 tests" | ✓ VERIFIED | `scripts/check.py:35-37,60-61`; `qualification_evidence_contract.py:856`; `README.md:23`; full headless gate passed |
| 15 | W4 is bound: headless `check.py` requires and digests `oracle-coverage.json` | ✓ VERIFIED | `scripts/check.py:492-496`; evidence `artifacts.oracle_coverage_report` present; report also binds `profile6_interrupt_report` (IN-01 fix) at `:497-501` |
| 16 | `docs/api-contract.md` closes the Phase 27 contract and replaces the "installed qualification remains Phase 27" deferrals; `docs/qualification.md` adds the Phase 27 delta without rewriting historical Phase 23-26 cost rows | ✓ VERIFIED | `docs/api-contract.md:1009` heading; no deferral sentence remains; `docs/qualification.md:1960` heading; Phase 27 doc commit diff removes only deferral sentences, adds the delta |

**Score:** 16/16 truths verified (0 present-but-behavior-unverified)

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `tests/fixtures/profile6-interrupt/program.s` | Original two-frame assembly guest | ✓ VERIFIED | SLEEP loop, IMS/T0C/T1MD writes, 4 vector entries, HBlank/Timer markers |
| `tests/fixtures/profile6-interrupt/expected.json` | Pinned layout, 17 words, CPU, work, runner fragment | ✓ VERIFIED | All keys present; counters 526/2/2; runner N=103186 |
| `tests/fixtures/profile6-interrupt/README.md` | Provenance and counter derivation | ✓ VERIFIED | Provenance, memory map, register writes, counter derivation, evidence boundary |
| `tests/profile6_interrupt_contract.c` | Public-API C contract | ✓ VERIFIED | 7516 B, public header only, 4096-tick chunks, one JSON line |
| `tests/kernels/profile6_interrupt.c` | Additive compiled-C guest | ✓ VERIFIED | 3347 B, interrupt_handler handlers, distinct marker |
| `tests/profile6_mutant_contract.py` | Twelve-mutant copy-tree harness | ✓ VERIFIED | 11498 B, 12 rows, baseline + owning assertions |
| `scripts/build_sh2_kernels.py` | New guest mode + contract admission | ✓ VERIFIED | `--verify-profile6-interrupt`, `PROFILE6_CONTRACT_PATHS`, double build, additive fallback |
| `CMakeLists.txt` | Contract target + two CTests | ✓ VERIFIED | `profile6_interrupt_contract` target; `profile6_interrupt_guest` and `profile6_mutant_contract` tests |
| `include/virtuasaturn/core.h` | Source-policy enum + field | ✓ VERIFIED | Enum at `:227`, `source_policy` field at `:244` |
| `src/core.c` | Sets `source_policy` for profile 6 | ✓ VERIFIED | `.source_policy` in `vs_raster_profile_get` at `:668` |
| `tests/scu_raster_contract.c` | Source-policy assertion | ✓ VERIFIED | Asserts policy, mask `0x1f`, `hardware_timing_qualified` |
| `tests/profile6_contract.c` | Public-header assertion | ✓ VERIFIED | Asserts availability=1, policy, mask, hardware timing 0 |
| `tests/installed/consumer.c` | `--profile6-interrupt-state` mode | ✓ VERIFIED | Function at `:466`, dispatch at `:521` |
| `tests/installed_consumer.py` | Validate record + identities | ✓ VERIFIED | `validate_profile6_interrupt_state`, harness-computed hashes |
| `scripts/check.py` | 46 count + W4 + report binding | ✓ VERIFIED | Both tests in REQUIRED/HEADLESS; oracle-coverage and interrupt report bound |
| `tests/qualification_evidence_contract.py` | `len(HEADLESS)==46` | ✓ VERIFIED | Assertion at `:856` |
| `README.md` | "46 tests" | ✓ VERIFIED | Line 23 |
| `docs/api-contract.md` | Phase 27 profile contract | ✓ VERIFIED | § at `:1009`, deferrals removed |
| `docs/qualification.md` | Phase 27 delta | ✓ VERIFIED | § at `:1960`, historical rows untouched |
| `scripts/capture_cpu_baseline.py` | Archived recheck path | ✓ VERIFIED | `QUAL01_RECHECK_JSON` follows v1.4 archive |
| `27-QUAL03-FINAL.json` | Five-guest throughput record | ✓ VERIFIED | `status: match`, 5 guests, no speed claim |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `program.s` | `tests/profile6_interrupt_contract.c` | builder assemble/objcopy image | ✓ WIRED | Builder assembles and runs contract on the image; CTest green |
| `tests/profile6_interrupt_contract.c` | `src/core.c` | `vs_instance_load_direct` → `vs_instance_advance` (≤4096) → `vs_instance_interrupt_work_get` | ✓ WIRED | Contract links `virtuasaturn`; report shows accepted counters |
| `scripts/build_sh2_kernels.py` | `build/headless/virtuasaturn-sh2-run` | `--image --ticks 103186 --memory 0x06020000:16` | ✓ WIRED | Runner report memory bytes match `expected.json` |
| `tests/kernels/profile6_interrupt.c` | `scripts/build_sh2_kernels.py` | `build_compiled_guest` (-m2 -mb -O2 -ffreestanding + crt0/libgcc) | ✓ WIRED | `additive.status=pass`, counters cross-checked |
| `include/virtuasaturn/core.h` | `src/core.c` | `vs_raster_profile_get` sets `.source_policy` for profile 6 | ✓ WIRED | Enum/field set and asserted by both contracts |
| `tests/installed/consumer.c` | `tests/installed_consumer.py` | `--profile6-interrupt-state` record validated | ✓ WIRED | Fresh installed run passed |
| `scripts/check.py` | `build/headless/sh2-kernel-oracle/oracle-coverage.json` | W4 require + SHA artifact binding | ✓ WIRED | Evidence artifact `oracle_coverage_report` present |
| `scripts/capture_cpu_baseline.py` | `tests/fixtures/cpu-baseline/qual01-baseline.json` | qual01 `--compare` five-guest digests | ✓ WIRED | Record `status: match`, 0 digest mismatches |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| Assembly guest result block | 17 result words | Guest handlers via `vs_instance_read_memory` | Yes — `0x20e/2/2` counters and markers | ✓ FLOWING |
| Compiled-C guest result block | 17 result words | Guest handlers via builder contract run | Yes — same counters, distinct marker `432b4d4b` | ✓ FLOWING |
| Installed interrupt observation | `accepted_hblank`, `last_tick_in_line`, `sleep_ticks` | Installed consumer guest run | Yes — `1/773/754`, `ticks=774` | ✓ FLOWING |
| Throughput record | image/video/PCM/WRAM digests | Five guest runs vs retained baseline | Yes — 5/5 identical | ✓ FLOWING |
| Work query | `raised`, `accepted`, `sleep_ticks`, `last_line` | `instance->scu` state | Yes — report and expected agree | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Targeted interrupt/contract/mutant tests | `ctest --test-dir build/headless -R '^(profile6_interrupt_guest\|profile6_mutant_contract\|profile6_contract\|scu_raster_contract)$' --output-on-failure --no-tests=error` | 4/4 passed (4.92 s) | ✓ PASS |
| Exception-word preservation | `ctest --test-dir build/headless -R '^profile6_guest_proof$' --output-on-failure --no-tests=error` | 1/1 passed (0.71 s) | ✓ PASS |
| Full headless gate | `./scripts/check.sh --headless` | pass; 46-test headless selection; non-canonical | ✓ PASS |
| Installed headless consumer | `python3 -B tests/installed_consumer.py --build-dir build/headless --consumer-source tests/installed --fixture build/headless/fixtures/vdp2-frame/program.bin --original-image build/headless/fixtures/original-game/program.bin --original-manifest tests/fixtures/original-game/manifest.json --no-native` | `status: pass`; `profile6_interrupt_state` rc 0 | ✓ PASS |
| Builder report | `build/headless/profile6-interrupt/profile6-interrupt.json` | `status: pass`, reproducibility divergence 0, additive pass | ✓ PASS |
| Throughput parity | compare `27-QUAL03-FINAL.json` guests to baseline outputs | 0 mismatches across 5 guests | ✓ PASS |

### Probe Execution

Not applicable — no `scripts/*/tests/probe-*.sh` exists and no PLAN/SUMMARY declares a probe.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| API-01 | 27-02 | Interrupt profile reports availability/timing flags, named raster/source policy, not-modelled mask, work query; no new stop reason/status | ✓ SATISFIED | Truths 6, 7; contracts green |
| GAME-01 | 27-01 | Original assembly guest sleeps/wakes/counts/marks/completes through ≤4096-tick C contract, runner only for <200000-tick fragments | ✓ SATISFIED | Truths 1-4; CTest and builder report |
| QUAL-01 | 27-02 | Profiles 1-5 and profile-6 exception words byte-identical; installed observation unchanged; identities re-recorded | ✓ SATISFIED | Truths 5, 8, 9; gate + installed run |
| QUAL-02 | 27-03 | Twelve mutants each fail owning test; simultaneous-source rule demonstrated | ✓ SATISFIED | Truths 10-12; mutant CTest green |
| QUAL-03 | 27-04 | Five-guest throughput before/after identical, no speed claim | ✓ SATISFIED | Truth 13; record `status: match` |

No orphaned requirements: REQUIREMENTS.md maps exactly API-01, GAME-01, QUAL-01, QUAL-02, QUAL-03 to Phase 27, and all five are claimed by a plan and verified.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| — | — | No `TBD`/`FIXME`/`XXX` in any phase-covered file (debt-marker scan clean) | ℹ️ Info | Debt-marker gate clean |
| `tests/installed_consumer.py` | 117-129 | Installed interrupt validator lacks a synthetic negative-control class (review IN-02, consciously skipped) | ℹ️ Info | Real installed run is the observation; no goal impact. Not a blocker |

The two code-review warnings (WR-01 headless identity map, WR-02 dead budget guard) and info findings IN-01/IN-03/IN-04 are confirmed fixed in the current source; IN-02 is the only skipped, non-blocking info item.

### Human Verification Required

None. Every roadmap success criterion and plan must-have is headless and programmatically verified on the current tree; the only manual-only items in `27-VALIDATION.md` (Saturn hardware timing, native/canonical evidence) are explicitly out of scope and unclaimed.

### Gaps Summary

No gaps. All 16 must-haves are VERIFIED against the committed source. The full headless gate passes on the 46-test headless selection, the installed `--no-native` route passes with the exact interrupt tuple, the twelve-mutant ladder passes, and the five-guest throughput record matches the retained baseline digest-for-digest with no speed claim.

This re-verification was triggered because the closeout commit `eb4f8aa` changed `27-04-SUMMARY.md` and `27-VALIDATION.md` (validation moved to `status: validated`), invalidating the previous fingerprint. No source file changed between the two reports; all truths re-checked against the current tree and remain VERIFIED.

`27-VALIDATION.md` is now `status: validated` with all checkboxes closed and a zero-gap validation audit, so the prior draft-status note no longer applies.

---

_Verified: 2026-12-09T14:43:23Z_
_Verifier: Claude (gsd-verifier)_
