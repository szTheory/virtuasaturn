---
phase: 24-raster-and-scu-registers
verified: 2026-12-09T06:54:03Z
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
covered_digest: "v4:sha256:0a807ba84e0852fadc6a975b88f32b781287b469bdf11933a008552bd0e1e60c"
behavior_unverified: 0
overrides_applied: 0
---

# Phase 24: Raster and SCU Registers Verification Report

**Phase Goal:** Profile 6 gains a free-running synthetic raster and a bounded, fault-checked SCU interrupt-source window (TVSTAT shadow, IMS/IST, Timer 0) with source ordering, before any guest CPU acceptance; the public raster query and profile metadata land, profiles 1-5 stay byte-identical, and headless-safe debt W5/W6/W7 is folded. Builds on the archived v1.4 Phase 23 interrupt seam and CPU.
**Verified:** 2026-12-09T06:54:03Z
**Status:** passed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| #   | Truth   | Status     | Evidence       |
| --- | ------- | ---------- | -------------- |
| 1   | Public raster query reports 263 lines, 224 effective, 1024 ticks/line, 768 HBlank tick, 224 VBlank-IN, 262 VBlank-OUT anchor, 269312 ticks/frame, synthetic policy, 0x1F not-modelled mask, hardware_timing_qualified 0; a wrong constant fails the owning contract | ✓ VERIFIED | `src/core.c:655-676` fills every field from `src/scu.h` geometry macros; `tests/scu_raster_contract.c:220-235` pins each literal, the 0x1F mask, the synthetic policy, and the `VS_UNSUPPORTED`/`VS_INVALID_ARGUMENT` refusals |
| 2   | Over one 269,312-tick frame: 263 HBlank-IN, one VBlank-IN at line 224, one VBlank-OUT at tick 0 at literal ticks; TVSTAT bits 3/2 agree at sampled ticks with DISP=1 and VBLANK reads 1 with DISP=0 | ✓ VERIFIED | `src/scu.c:26-71` phase math; `tests/scu_raster_contract.c:37-56` asserts raised counts (263/1/1) after a one-tick advance plus ticks 1..269311; `:135-145` asserts 0x0002/0x0006/0x000A/0x000E and the DISP=0 0x000A word |
| 3   | Timer 0 sets IST bit 3 at T0C 0,1,2,224,225,263 at literal ticks (0/768/1792/229120/230144/269056), never at 264/1023, suppressed by TENB=0, counter clears at VBlank-OUT | ✓ VERIFIED | `src/scu.c:42-65`; `tests/scu_raster_contract.c:60-131` asserts the literal table, the 264/1023 never-fire rows, TENB=0 suppression, and the counter clear |
| 4   | TVSTAT shadow reports VBLANK for line>=224 or DISP=0, HBLANK for in_line>=768, ODD=1/PAL=0; guest word-readable, longword refused, guest write refused | ✓ VERIFIED | `src/scu.c:69-70` bit composition; `src/core.c:1017-1023` profile-6 word-only pointer, longword falls through to refusal; `tests/scu_raster_contract.c:405-432` asserts the DISP=0 one-tick word 0x000A, a word bus read, a refused longword read, and a refused guest word write |
| 5   | IMS resets 0x0000BFFF (1=masked), IST resets 0 and is read-only; longword-only/4-byte aligned; wrong width, unadmitted address, IST write, or clearing an unimplemented IMS bit is a typed fault with no partial commit; reset-unmasked bit 14 never fires | ✓ VERIFIED | `src/scu.c:8-24` reset, `:82-141` admission with validate-before-commit and full-word IMS validation; `src/core.c:1437-1445,1581-1594` dispatch; `tests/scu_raster_contract.c:291-403` asserts all four fault kinds, state-unchanged snapshots, upper-bit rejection, alias refusal, and bit 14 clear over a frame |
| 6   | A masked event stays pending; an IMS write also writes to IST so enabled pending bits clear and masked bits maintain; only the accepted bit clears while a simultaneous source stays pending | ✓ VERIFIED | `src/scu.c:36-40` staged `ims= pending; ist &= ims`; `:143-148` `vs_scu_accept` clears exactly one bit and counts it; `tests/scu_raster_contract.c:437-502` pins both mask-change directions, single-bit acceptance, surviving simultaneous source, and a seam-injected entry |
| 7   | Within one tick HBlank-IN is processed before Timer 0; an IMS write takes effect at the next tick boundary | ✓ VERIFIED | `src/scu.c:55-65` increments the counter at HBlank then compares; `:36-40` commits staged IMS before events; `tests/scu_raster_contract.c:506-540` asserts neither bit at tick 767, both at 768 with counter==1, and ims unchanged/ims_pending==1 until the next tick |
| 8   | Profile 6 reports interrupts_available 1, hardware_timing_qualified 0, reset SR 0xF0, one-way name `direct-load-sh2-provisional` unchanged; headless gate runs 44 tests; W5/W6/W7 folded | ✓ VERIFIED | `src/core.c:561,565,618,480`; `tests/profile6_contract.c:38,49,364,408`; `tests/sh2_noncontrol_contract.c:1813,3104`; gate evidence shows 44 tests / 0 failures; `docs/qualification.md:1770-1785` records W5 correction, W6 stale-file rename, W7 dated note; `23-02-SUMMARY.md:145-148` carries the dated correction |
| 9   | Profiles 1-5 stay untouched (byte-behavior identical) | ✓ VERIFIED | Every new path is gated on `is_sh2_profile` (profile 6 only): `src/core.c:111-114` definition, `:477-481` reset, `:1019` TVSTAT, `:1438,1581` bus dispatch, `:1806` tick; `tests/scu_raster_contract.c:183-204` preservation case; the full 44-test headless gate (profiles 1-5 contracts included) passes. Canonical digest re-record is deferred to QUAL-01 in Phase 27, not this phase |

**Score:** 9/9 truths verified (0 present, behavior-unverified)

### Deferred Items

Items not yet met but explicitly addressed in later milestone phases.

| # | Item | Addressed In | Evidence |
|---|------|-------------|----------|
| 1 | Canonical profiles 1-5 digest re-record / byte-identity qualification | Phase 27 | QUAL-01: "Profiles 1-5 digests and the profile-6 exception words are byte-identical to v1.4" |
| 2 | Guest interrupt acceptance, vector/level selection, RTE | Phase 25 | INT-01/02/04; `vs_scu_accept` is present but not called by the tick loop |
| 3 | SLEEP wake predicate and partition invariance | Phase 26 | INT-03/PART-01 |

### Required Artifacts

| Artifact | Expected    | Status | Details |
| -------- | ----------- | ------ | ------- |
| `src/scu.h` | vs_scu struct, VS_SCU_* constants, function declarations | ✓ VERIFIED | 61 lines; all constants (0x25FE0000/0x100, T0C 0x090, T1MD 0x098, IMS 0x0A0, IST 0x0A4, 269312/1024/263/224/768/262) and source bits present |
| `src/scu.c` | raster timeline, Timer 0, TVSTAT, IMS staging, read/write admission, accept | ✓ VERIFIED | 149 lines; real implementations, no stubs |
| `tests/scu_raster_contract.c` | white-box raster/Timer0/TVSTAT/query/admission/acceptance/ordering contract | ✓ VERIFIED | 558 lines; 12 cases; prints `scu_raster_contract: ok` |
| `include/virtuasaturn/core.h` | four fault values, raster/work enums+masks, structs, two query declarations | ✓ VERIFIED | `:131-134` faults (17-20, additive); `:222-257` policy, masks, structs, declarations |
| `src/core.c` | queries, SCU bus dispatch, TVSTAT word read, metadata/SR | ✓ VERIFIED | `:478-481,561-565,618,655-693,1017-1023,1437-1445,1581-1594,1806-1810` |
| `scripts/check.py` | scu_raster_contract in REQUIRED/HEADLESS; src/scu.c/h in identities | ✓ VERIFIED | `:37,60,438`; HEADLESS literal count 44 |
| `tests/qualification_evidence_contract.py` | len(HEADLESS)==44 and subset includes scu_raster_contract | ✓ VERIFIED | `:853,855` |
| `CMakeLists.txt` | library + test registration | ✓ VERIFIED | `:696-699` add_executable/add_test/TIMEOUT 10 |

### Key Link Verification

| From | To  | Via | Status | Details |
| ---- | --- | --- | ------ | ------- |
| `src/scu.c` | `src/core.c` | `vs_scu_tick` once per consumed tick before the CPU step; `vs_scu_reset` from `clear_execution_state` | WIRED | `src/core.c:478` (reset), `:1806-1810` (tick, before `vs_sh2_step` at `:1818`) |
| `src/scu.c` | `instance->vdp2_registers[0x004]` | tick returns TVSTAT word, core writes it big-endian | WIRED | `src/core.c:1809-1810` `write_u16_be(...+0x004, tvstat)` |
| `tests/scu_raster_contract.c` | `src/core.c` + `src/scu.c` | textual include with direct `instance->scu` access | WIRED | test `:4-8` includes core.c/scu.c/scsp.c/sh2_decode.c/sh2.c; links no library |
| `src/core.c` read/write | `src/scu.c` `vs_scu_read`/`vs_scu_write` | profile-6-gated dispatch, `set_data_fault` on refusal | WIRED | `src/core.c:1438-1444`, `:1581-1594` |
| `src/core.c` queries | `instance->scu` state | copied output structs | WIRED | `src/core.c:678-693` |
| `vdp2_access_pointer` | `vdp2_registers[0x004]` | profile-6 word-read special case | WIRED | `src/core.c:1017-1023` |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
| -------- | ------------- | ------ | ------------------ | ------ |
| TVSTAT shadow | `vdp2_registers[0x004]` | `vs_scu_tick` computed from `diagnostic_ticks` phase + TVMD.DISP | Yes — real tick-derived word | ✓ FLOWING |
| `vs_instance_interrupt_work_get` | `raised/accepted/ims/ist/last_line` | `instance->scu` counters mutated by `vs_scu_tick`/`vs_scu_accept` | Yes — real device state | ✓ FLOWING |
| `vs_raster_profile_get` | raster constants | `VS_SCU_*` geometry macros | Yes — shared constants, not duplicated literals | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| Raster/Timer0/TVSTAT/query/admission/accept/order contract | `./build/headless/scu_raster_contract` | `scu_raster_contract: ok`, exit 0 | ✓ PASS |
| Profile-6 metadata contract | `./build/headless/profile6_contract` | `profile6_contract: ok`, exit 0 | ✓ PASS |
| SH-2 non-control + interrupt seam contract | `./build/headless/sh2_noncontrol_contract` | `sh2_noncontrol_contract: PASS`, exit 0 | ✓ PASS |
| Full phase gate (build + registry + 44 tests) | `./scripts/check.sh --headless` | `VirtuaSaturn headless: pass`; evidence JSON: 44 tests, 0 failed, `scu_raster_contract` present | ✓ PASS |

### Probe Execution

No probe scripts are declared or implied for this phase (no `scripts/*/tests/probe-*.sh`, and the PLAN/SUMMARY do not reference probes). Step 7c: NOT APPLICABLE.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ---------- | ----------- | ------ | -------- |
| TIM-01 | 24-02 | Public raster query constants, synthetic policy, not-modelled mask; hardware_timing_qualified 0 | ✓ SATISFIED | `src/core.c:655-676`; `tests/scu_raster_contract.c:211-235` |
| TIM-02 | 24-01 | One-frame 263 HBlank-IN, 1 VBlank-IN, 1 VBlank-OUT; TVSTAT bits with DISP gating | ✓ SATISFIED | `src/scu.c:26-71`; `tests/scu_raster_contract.c:37-56,135-145,242-286` (public query also observes 263/1/1) |
| TIM-03 | 24-01 | Timer 0 literal T0C table, 264/1023 never, TENB=0 suppression, counter clear | ✓ SATISFIED | `src/scu.c:42-65`; `tests/scu_raster_contract.c:60-131` |
| SCU-01 | 24-02 | IMS reset 0x0000BFFF, IST reset 0 read-only, longword-only admission, typed faults no partial commit, bit 14 never fires | ✓ SATISFIED | `src/scu.c:8-141`; `tests/scu_raster_contract.c:291-403` |
| SCU-02 | 24-03 | Masked stays pending; IMS write mask-change clear; single-bit acceptance; simultaneous source survives | ✓ SATISFIED | `src/scu.c:36-40,143-148`; `tests/scu_raster_contract.c:437-502` |
| SCU-03 | 24-03 | HBlank-IN before Timer 0 within a tick; IMS write next-tick boundary | ✓ SATISFIED | `src/scu.c:36-40,55-65`; `tests/scu_raster_contract.c:506-540` |

No orphaned requirements: ROADMAP maps exactly TIM-01/02/03 and SCU-01/02/03 to Phase 24, and all six appear across the plan `requirements` fields.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
| ---- | ---- | ------- | -------- | ------ |
| — | — | None | — | No TBD/FIXME/XXX, TODO/HACK/PLACEHOLDER, empty implementations, or hardcoded-empty render paths in the phase files; Wave-1 stubs were replaced with real bodies in 24-02/24-03 |

### Human Verification Required

None. All truths are deterministic, headless, and exercised by passing contract tests; no visual, real-time, or external-service behavior is in scope.

### Gaps Summary

No gaps. Every roadmap success criterion and every merged plan must-have is observably true in the codebase and pinned by a passing contract test. The full headless gate passes at 44 tests with zero failures, profile-6 metadata is flipped (`interrupts_available` 1, `hardware_timing_qualified` 0, reset SR 0xF0, name unchanged), and W5/W6/W7 are folded with the stale Phase 22 aggregate renamed and the archived 23-02 summary carrying a dated correction. All new paths are gated on `is_sh2_profile` (profile 6 only), so profiles 1-5 keep their prior behavior; canonical digest re-recording belongs to QUAL-01 in Phase 27 and is correctly deferred.

---

_Verified: 2026-12-09T06:54:03Z_
_Verifier: Claude (gsd-verifier)_
