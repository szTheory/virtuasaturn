---
phase: 24-raster-and-scu-registers
verified: 2026-12-09T14:43:04Z
status: passed
score: 9/9 must-haves verified
covered_files:
  - ".planning/milestones/v1.4-phases/23-proof-and-qualification/23-02-SUMMARY.md"
  - ".planning/phases/24-raster-and-scu-registers/24-01-PLAN.md"
  - ".planning/phases/24-raster-and-scu-registers/24-01-SUMMARY.md"
  - ".planning/phases/24-raster-and-scu-registers/24-02-PLAN.md"
  - ".planning/phases/24-raster-and-scu-registers/24-02-SUMMARY.md"
  - ".planning/phases/24-raster-and-scu-registers/24-03-PLAN.md"
  - ".planning/phases/24-raster-and-scu-registers/24-03-SUMMARY.md"
  - "CMakeLists.txt"
  - "README.md"
  - "build/headless/headless-evidence.json"
  - "docs/api-contract.md"
  - "docs/qualification.md"
  - "include/virtuasaturn/core.h"
  - "scripts/build_sh2_kernels.py"
  - "scripts/capture_cpu_baseline.py"
  - "scripts/check.py"
  - "src/core.c"
  - "src/headless.c"
  - "src/scu.c"
  - "src/scu.h"
  - "tests/audio_fault_contract.c"
  - "tests/cpu_classify_sweep.c"
  - "tests/execution_overflow.c"
  - "tests/graphics_work_overflow.c"
  - "tests/illegal_slot_mutation_contract.py"
  - "tests/installed/consumer.c"
  - "tests/kernel_runner.c"
  - "tests/profile6_contract.c"
  - "tests/qualification_evidence_contract.py"
  - "tests/scu_raster_contract.c"
  - "tests/sh2_noncontrol_contract.c"
  - "tests/smpc_contract.c"
covered_digest: "v4:sha256:07e2d7db7e654166127371e7b87a7b5324b590a95b95d93bf857e57dba4a0faf"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 9/9
  gaps_closed: []
  gaps_remaining: []
  regressions: []
---

# Phase 24: Raster and SCU Registers Verification Report

**Phase Goal:** Profile 6 gains a free-running synthetic raster and a bounded, fault-checked SCU interrupt-source window (TVSTAT shadow, IMS/IST, Timer 0) with source ordering, before any guest CPU acceptance; the public raster query and profile metadata land, profiles 1-5 stay byte-identical, and headless-safe debt W5/W6/W7 is folded. Builds on the archived v1.4 Phase 23 interrupt seam and CPU.
**Verified:** 2026-12-09T14:43:04Z
**Status:** passed
**Re-verification:** Yes — refreshed against the current tree after Phases 25-27 changed shared files (`src/scu.c`, `src/core.c`, `include/virtuasaturn/core.h`, `scripts/check.py`, tests)

## Goal Achievement

### Observable Truths

| #   | Truth   | Status     | Evidence       |
| --- | ------- | ---------- | -------------- |
| 1   | The public raster query reports 263 lines, 224 effective, 1024 ticks/line, 768 HBlank tick, 224 VBlank-IN and 262 VBlank-OUT anchor lines, 269312 ticks/frame, the synthetic time policy, the 0x1F five-source not-modelled mask and `hardware_timing_qualified` 0; a wrong constant fails the owning contract | ✓ VERIFIED | `src/core.c:655-677` fills every field from the `VS_SCU_*` geometry macros (`src/scu.h:22-28`); `tests/scu_raster_contract.c:217-243` pins each literal, the 0x1F mask, the synthetic policy, `hardware_timing_qualified` 0, and the `VS_UNSUPPORTED`/`VS_INVALID_ARGUMENT` refusals with output unchanged |
| 2   | Over one 269,312-tick frame the SCU raises exactly 263 HBlank-IN, one VBlank-IN at line 224 and one VBlank-OUT at tick 0 at literal ticks; TVSTAT bits 3/2 agree at sampled ticks with DISP=1, and DISP=0 forces VBLANK=1 | ✓ VERIFIED | `src/scu.c:26-71` phase math and bit composition; `tests/scu_raster_contract.c:43-61` advances one real tick then drives ticks 1..269311 and asserts 263/1/1; `:141-152` asserts 0x0002/0x0006/0x000A/0x000E and the DISP=0 0x000A word; `:249-294` re-observes 263/1/1 through the public work query |
| 3   | Timer 0 sets IST bit 3 at T0C 0,1,2,224,225,263 at literal ticks (0/768/1792/229120/230144/269056), never at 264/1023, is suppressed by TENB=0, and its counter clears at VBlank-OUT | ✓ VERIFIED | `src/scu.c:42-65`; `tests/scu_raster_contract.c:66-137` asserts the full literal table, the 264/1023 never-fire rows, TENB=0 suppression for every T0C, and the counter clear at the frame boundary |
| 4   | The TVSTAT shadow reports VBLANK for line>=224 or DISP=0, HBLANK for in_line>=768, ODD=1/PAL=0; it is guest word-readable, a longword read is refused, and a guest write is refused | ✓ VERIFIED | `src/scu.c:69-70`; `src/core.c:1018-1024` profile-6 word-only pointer with longword fall-through; `tests/scu_raster_contract.c:415-439` asserts the DISP=0 one-tick word 0x000A, a word bus read, a refused longword read, and a refused guest word write that leaves the shadow unchanged |
| 5   | IMS resets 0x0000BFFF (1=masked), IST resets 0 and is read-only; only longword cache-through access is admitted; wrong width, unadmitted address, IST write or clearing an unimplemented IMS bit is a typed fault with no partial commit; reset-unmasked bit 14 never fires | ✓ VERIFIED | `src/scu.c:8-24` reset, `:76-141` window guard + validate-before-commit + full-word IMS pattern; `src/core.c:1438-1445,1582-1594` gated dispatch; `tests/scu_raster_contract.c:298-410` asserts ACCESS_WIDTH (read and write), UNADMITTED (IMS read, unadmitted offsets, 0x05FE alias), WRITE_PROTECTED, UNIMPLEMENTED (bit 4 and upper bits), state-unchanged snapshots, and bit 14 clear over a full frame |
| 6   | A masked event stays pending; an IMS write also applies to IST so enabled pending bits clear and masked bits maintain; acceptance clears exactly the taken bit and counts it while a simultaneously pending source stays pending | ✓ VERIFIED | `src/scu.c:34-40` staged `ims = pending_ims; ist &= ims` at the tick boundary; `:143-148` `vs_scu_accept` guards `source_index < 4` and clears one bit; `tests/scu_raster_contract.c:444-509` pins both mask-change directions through the guest write path, single-bit acceptance, the surviving simultaneous source, and a seam-injected entry |
| 7   | Within one tick HBlank-IN is processed before Timer 0; an IMS write takes effect at the next tick boundary | ✓ VERIFIED | `src/scu.c:55-65` increments the counter at HBlank then compares; `:34-40` commits staged IMS before events; `tests/scu_raster_contract.c:513-547` asserts neither bit at tick 767, both at 768 with `timer0_counter == 1`, and `ims` unchanged with `ims_pending == 1` until the next tick |
| 8   | Profile 6 reports `interrupts_available` 1, `hardware_timing_qualified` 0, reset SR 0xF0 and the one-way name `direct-load-sh2-provisional` unchanged; the headless gate is green and includes `scu_raster_contract`; W5/W6/W7 are folded | ✓ VERIFIED | `src/core.c:480` (SR 0xF0), `:561-565` (name and machine string), `:618` (`interrupts_available`), `:674` (`hardware_timing_qualified` 0); `tests/profile6_contract.c:39,50,372,416`; `tests/sh2_noncontrol_contract.c:1813,3104`; `tests/installed/consumer.c:405-407`; fresh headless gate 46/46 pass with `scu_raster_contract` present; `docs/qualification.md:1717-1792` records W5/W6/W7; `23-02-SUMMARY.md:145-148` carries the W7 dated note. Note: the plan's literal "44 tests" was true at phase-24 close; Phases 27 added `profile6_interrupt_guest` and `profile6_mutant_contract`, so the current gate runs 46 and `tests/qualification_evidence_contract.py:856` asserts 46. This is forward evolution, not a phase-24 regression |
| 9   | Profiles 1-5 stay untouched (byte-behavior identical) | ✓ VERIFIED | Every new path is gated on `is_sh2_profile`: `src/core.c:477-481` (reset), `:1020` (TVSTAT), `:1439,1582` (bus dispatch), `:1851-1855` (tick); `tests/scu_raster_contract.c:189-211` preservation case compares a profile-4 one-tick observable to a profile-6 control and confirms the profile-4 SCU state is never reset/ticked; the full 46-test gate (profiles 1-5 contracts included) passes; `docs/qualification.md:2078-2079` records the Phase 27 QUAL-01 re-confirmation of byte-identical profiles 1-5 digests |

**Score:** 9/9 truths verified (0 present, behavior-unverified)

### Deferred Items

Items correctly deferred at phase-24 close; all are now addressed in later milestone phases.

| # | Item | Addressed In | Evidence |
|---|------|-------------|----------|
| 1 | Canonical profiles 1-5 digest re-record / byte-identity qualification | Phase 27 (QUAL-01, complete) | `docs/qualification.md:2078-2079` re-confirms profiles 1-5 digests and profile-6 exception words byte-identical |
| 2 | Guest interrupt acceptance, vector/level selection, RTE | Phase 25 (complete) | `src/scu.c:155-168` `vs_scu_select_source`; `src/core.c:1755-1774` delivery path; `scu_accept_delivery_case` passes |
| 3 | SLEEP wake predicate and partition invariance | Phase 26 (complete) | `src/scu.c:178-223` `vs_scu_wakeable_level`; `src/core.c:1812-1815,1858-1859`; `scu.sleep_ticks` |

### Advisory (New Scope, Unevidenced)

None. This re-verification pass found no new-scope Step 7 blocker lacking deterministic evidence.

### Required Artifacts

| Artifact | Expected    | Status | Details |
| -------- | ----------- | ------ | ------- |
| `src/scu.h` | vs_scu struct, VS_SCU_* constants, declarations | ✓ VERIFIED | 72 lines; geometry macros (269312/1024/263/224/768/262), four register offsets, four source bits, reset/tick/read/write/in_window/accept/select/wake declarations |
| `src/scu.c` | raster timeline, Timer 0, TVSTAT, IMS staging, admission, accept | ✓ VERIFIED | 223 lines; real implementations, no stubs; IMS full-word validation and window self-guard present |
| `tests/scu_raster_contract.c` | white-box raster/Timer0/TVSTAT/query/admission/accept/order contract | ✓ VERIFIED | 1678 lines, 478 CHECKs; 12+ cases; prints `scu_raster_contract: ok` |
| `include/virtuasaturn/core.h` | four fault values, raster/work enums+masks, structs, two query declarations | ✓ VERIFIED | `:130-134` faults 17-20 additive; `:221-263` policy, masks, structs, declarations |
| `src/core.c` | queries, SCU bus dispatch, TVSTAT word read, metadata/SR, tick wiring | ✓ VERIFIED | `:477-481,544-575,609-694,1003-1024,1433-1445,1578-1595,1849-1863` |
| `src/headless.c` | exhaustive fault-name switch covers the four SCU kinds | ✓ VERIFIED | Built with `-Werror`; tree compiles clean |
| `scripts/check.py` | scu_raster_contract in REQUIRED/HEADLESS; src/scu.c/h in identities | ✓ VERIFIED | `:35-37,60,439` |
| `tests/qualification_evidence_contract.py` | headless count invariant and subset include scu_raster_contract | ✓ VERIFIED | `:856-859` asserts 46 and the subset |
| `CMakeLists.txt` | library + test registration | ✓ VERIFIED | `:29` library includes `src/scu.c`; `:696-699` executable/test/TIMEOUT 10 |

### Key Link Verification

| From | To  | Via | Status | Details |
| ---- | --- | --- | ------ | ------- |
| `src/scu.c` | `src/core.c` | `vs_scu_tick` once per consumed tick before the CPU step; `vs_scu_reset` from `clear_execution_state` | WIRED | `src/core.c:477-481` reset; `:1851-1862` tick before `vs_sh2_step` at `:1871` |
| `src/scu.c` | `instance->vdp2_registers[0x004]` | tick returns TVSTAT, core writes it big-endian | WIRED | `src/core.c:1854-1855` `write_u16_be(...+0x004, tvstat)` |
| `tests/scu_raster_contract.c` | `src/core.c` + `src/scu.c` | textual include with direct `instance->scu` access | WIRED | test `:4-8` includes core.c/scu.c/scsp.c/sh2_decode.c/sh2.c; links no library |
| `src/core.c` read/write | `src/scu.c` `vs_scu_read`/`vs_scu_write` | profile-6-gated dispatch, `set_data_fault` on refusal | WIRED | `src/core.c:1438-1445`, `:1582-1594` |
| `src/core.c` queries | `instance->scu` state | copied output structs | WIRED | `src/core.c:679-694` |
| `vdp2_access_pointer` | `vdp2_registers[0x004]` | profile-6 word-read special case | WIRED | `src/core.c:1018-1024`; longword falls through to refusal |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
| -------- | ------------- | ------ | ------------------ | ------ |
| TVSTAT shadow | `vdp2_registers[0x004]` | `vs_scu_tick` computed from `diagnostic_ticks` phase and TVMD.DISP | Yes — real tick-derived word | ✓ FLOWING |
| `vs_instance_interrupt_work_get` | `raised/accepted/ims/ist/last_line/last_tick_in_line/sleep_ticks` | `instance->scu` mutated by `vs_scu_tick`/`vs_scu_accept` | Yes — real device state | ✓ FLOWING |
| `vs_raster_profile_get` | raster constants | `VS_SCU_*` geometry macros | Yes — shared constants, not duplicated literals | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| Raster/Timer0/TVSTAT/query/admission/accept/order contract | `./build/headless/scu_raster_contract` | `scu_raster_contract: ok`, exit 0 | ✓ PASS |
| Profile-6 metadata contract | `./build/headless/profile6_contract` | `profile6_contract: ok`, exit 0 | ✓ PASS |
| SH-2 non-control + interrupt seam contract | `./build/headless/sh2_noncontrol_contract` | `sh2_noncontrol_contract: PASS`, exit 0 | ✓ PASS |
| Full headless gate (build + registry + 46 tests) | `./scripts/check.sh --headless` | `VirtuaSaturn headless: pass`; evidence JSON: 46 tests, 0 failed, `scu_raster_contract` present | ✓ PASS |

### Probe Execution

No probe scripts are declared or implied for this phase (no `scripts/*/tests/probe-*.sh`, and the PLAN/SUMMARY do not reference probes). Step 7c: NOT APPLICABLE.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ---------- | ----------- | ------ | -------- |
| TIM-01 | 24-02 | Public raster query constants, synthetic policy, not-modelled mask; `hardware_timing_qualified` 0 | ✓ SATISFIED | `src/core.c:655-677`; `tests/scu_raster_contract.c:217-243` |
| TIM-02 | 24-01 | One-frame 263 HBlank-IN, 1 VBlank-IN, 1 VBlank-OUT; TVSTAT bits with DISP gating | ✓ SATISFIED | `src/scu.c:26-71`; `tests/scu_raster_contract.c:43-61,141-152,249-294` |
| TIM-03 | 24-01 | Timer 0 literal T0C table, 264/1023 never, TENB=0 suppression, counter clear | ✓ SATISFIED | `src/scu.c:42-65`; `tests/scu_raster_contract.c:66-137` |
| SCU-01 | 24-02 | IMS reset 0x0000BFFF, IST reset 0 read-only, longword-only admission, typed faults no partial commit, bit 14 never fires | ✓ SATISFIED | `src/scu.c:8-141`; `tests/scu_raster_contract.c:298-410` |
| SCU-02 | 24-03 | Masked stays pending; IMS mask-change clear; single-bit acceptance; simultaneous source survives | ✓ SATISFIED | `src/scu.c:34-40,143-148`; `tests/scu_raster_contract.c:444-509` |
| SCU-03 | 24-03 | HBlank-IN before Timer 0 within a tick; IMS write next-tick boundary | ✓ SATISFIED | `src/scu.c:34-40,55-65`; `tests/scu_raster_contract.c:513-547` |

No orphaned requirements: ROADMAP maps exactly TIM-01/02/03 and SCU-01/02/03 to Phase 24, and all six appear across the plan `requirements` fields.

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
|-----------|-----------|--------|---------|----------|-----------------|---------|
| `tests/scu_raster_contract.c` | TIM-01/02/03, SCU-01/02/03 | Yes (12+ cases, 478 CHECKs) | 0 | No — literals are independently pinned in the test | Value / Behavioral | ✓ PASS |
| `tests/profile6_contract.c` | SCU-01 metadata, API-01 | Yes | 0 | No | Value | ✓ PASS |
| `tests/sh2_noncontrol_contract.c` | SCU-01 metadata, INT-02 | Yes | 0 | No | Value / Behavioral | ✓ PASS |
| `tests/qualification_evidence_contract.py` | gate registry invariant | Yes (Darwin-only native validator skip is platform-gated, not a requirement test) | 0 requirement-linked | No | Value | ✓ PASS |

**Disabled tests on requirements:** 0.
**Circular patterns detected:** 0.
**Insufficient assertions:** 0.

### Decision Coverage

No trackable decisions in CONTEXT.md (`skipped: true`, `total: 0`, `honored: 0`, `not_honored: []`).

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
| ---- | ---- | ------- | -------- | ------ |
| — | — | None | — | No TBD/FIXME/XXX, TODO/HACK/PLACEHOLDER, empty implementations, hardcoded-empty render paths, or console-only bodies in the phase files. The Wave-1 admission stubs were replaced by real bodies in 24-02/24-03. All eight 24-REVIEW findings are dispositioned `fixed` in `24-REVIEW-DISPOSITION.md` (IMS upper-bit validation, TVSTAT write-refusal test, shared geometry constants, `<string.h>`, window self-guard, alias/wrong-width rows) |

### Human Verification Required

N/A — infrastructure/foundation phase (emulation device core and public queries) with no user-facing elements. All acceptance criteria are deterministic, headless and exercised by passing contract tests; no visual, real-time, or external-service behavior is in scope. No truth is `PRESENT_BEHAVIOR_UNVERIFIED`.

### Gaps Summary

No gaps. Every roadmap success criterion and every merged plan must-have is observably true in the current codebase and pinned by a passing contract test. The fresh headless gate passes 46/46 with zero failures and includes `scu_raster_contract`; profile-6 metadata is `interrupts_available` 1, `hardware_timing_qualified` 0, reset SR 0xF0, name `direct-load-sh2-provisional` unchanged; W5/W6/W7 are folded with the stale Phase 22 aggregate renamed and the archived 23-02 summary carrying a dated correction. All new paths are gated on `is_sh2_profile`, so profiles 1-5 keep their prior behavior, and Phase 27's QUAL-01 now confirms their byte-identical digests. The plan-level "44 tests" literal was correct at phase-24 close and has legitimately grown to 46 after Phase 27's two additive tests; that is milestone progression, not a phase-24 regression.

---

_Verified: 2026-12-09T14:43:04Z_
_Verifier: Claude (gsd-verifier)_
