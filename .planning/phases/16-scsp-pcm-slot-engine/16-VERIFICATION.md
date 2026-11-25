---
phase: 16-scsp-pcm-slot-engine
verified: 2026-11-25T01:18:21Z
status: passed
score: 38/38 must-haves verified (1 accepted override)
# Requirement level: AUD-04, AUD-05, AUD-06 and AUD-08 are satisfied. AUD-07 is satisfied except
# its "total level bit weights" clause (ROADMAP SC4 "Total-level bit weights"), which is NOT MET
# literally for TL bits 0-3: they fault rather than being weighted. That is a deliberate narrowing
# recorded by the phase; the owner accepted it as an override on 2026-11-25 (see overrides).
covered_files:
  - .planning/phases/16-scsp-pcm-slot-engine/16-01-PLAN.md
  - .planning/phases/16-scsp-pcm-slot-engine/16-01-SUMMARY.md
  - .planning/phases/16-scsp-pcm-slot-engine/16-02-PLAN.md
  - .planning/phases/16-scsp-pcm-slot-engine/16-02-SUMMARY.md
  - .planning/phases/16-scsp-pcm-slot-engine/16-03-PLAN.md
  - .planning/phases/16-scsp-pcm-slot-engine/16-03-SUMMARY.md
  - .planning/phases/16-scsp-pcm-slot-engine/16-04-PLAN.md
  - .planning/phases/16-scsp-pcm-slot-engine/16-04-SUMMARY.md
  - .planning/phases/16-scsp-pcm-slot-engine/16-05-PLAN.md
  - .planning/phases/16-scsp-pcm-slot-engine/16-05-SUMMARY.md
  - .planning/phases/16-scsp-pcm-slot-engine/16-06-PLAN.md
  - .planning/phases/16-scsp-pcm-slot-engine/16-06-SUMMARY.md
  - .planning/phases/16-scsp-pcm-slot-engine/16-07-PLAN.md
  - .planning/phases/16-scsp-pcm-slot-engine/16-07-SUMMARY.md
  - CMakeLists.txt
  - docs/api-contract.md
  - docs/audio-profile.md
  - docs/qualification.md
  - include/virtuasaturn/core.h
  - scripts/build_sh2_tracer.py
  - scripts/check.py
  - scripts/sh2_audio_admission.py
  - src/core.c
  - src/headless.c
  - src/scsp.c
  - src/scsp.h
  - tests/audio_access_contract.c
  - tests/audio_fault_contract.c
  - tests/audio_profile_contract.c
  - tests/audio_profile_contract_runner.py
  - tests/audio_slot_contract_runner.py
  - tests/audio_slot_player.c
  - tests/execution_overflow.c
  - tests/fixtures/audio-diagnostic/expected-vectors.json
  - tests/fixtures/audio-diagnostic/manifest.json
  - tests/fixtures/audio-diagnostic/oracle.py
  - tests/fixtures/audio-diagnostic/program.s
  - tests/fixtures/audio-slot-cases/expected-vectors.json
  - tests/fixtures/audio-slot-cases/oracle.py
covered_digest: "v4:sha256:b0824ad2b08138dc79590b5ad0a6fa227d89fbe864372459711a0cd897dab5be"
behavior_unverified: 0
overrides_applied: 1
decision_coverage:
  honored: 0
  total: 0
  not_honored: []
overrides:
  - must_have: "Total-level bit weights match ratio vectors (ROADMAP SC4; AUD-07 total level bit weights behave per ratio vectors)"
    reason: "TL bits 4-7 apply as exact power-of-two shifts (1/2, 1/4, 1/16, 1/256), equal to the binary fractions Table 4.18 prints, and are ratio-verified by audio_slot_contract tl_bit4..tl_bit7. TL bits 0-3 (printed ratios about 0.958, 0.917, 0.841, 0.707) fault AUDIO_UNSUPPORTED at KYONEX with SDIR=0 (tl_low_bits; validator TL_LOW; skip-mask mutation control), consistent with the phase goal that unsupported behavior faults instead of producing partial output. Weighting bits 0-3 within a stated tolerance (for example a Q16 table) is a later reversible widening (16-CONTEXT D-10). REQUIREMENTS.md wording stays literal."
    accepted_by: "owner (answered 'Accept override' to the verification question)"
    accepted_at: "2026-11-25"
---

# Phase 16: SCSP PCM slot engine Verification Report

**Phase Goal:** Guest code produces bounded PCM playback through admitted sound RAM and slot registers, and every behavior that is out of scope or unsupported produces a deterministic typed fault instead of partial output.
**Verified:** 2026-11-25T01:18:21Z
**Status:** passed (38/38; SC4 TL-bit-weights narrowing accepted as an override by the owner, 2026-11-25)
**Re-verification:** No. This is the initial verification; an earlier verifier run was cut off before it wrote anything.

Evidence boundary: headless only, per AGENTS.md. `build/audio-headless` was configured with `VS_ENABLE_APPKIT=OFF`; every top-level executable and `libvirtuasaturn.a` were deleted, then rebuilt from HEAD `8da269a`. Each selection was listed with `ctest -N` before it ran. No `check.sh` or `check.py` run, and no native, AppKit or `installed_*` test ran. SUMMARY claims were not used as evidence. Every row below cites code that was read, a test that was run, or a verifier-authored probe in the session scratchpad. A passing check establishes only what it observes. Nothing here claims audible output, hardware timing or hardware accuracy.

## Goal Achievement

### Observable Truths: ROADMAP success criteria (the contract)

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| SC1 | Guest word accesses reach the 512 KiB sound RAM and the admitted registers. Byte, long, odd and unadmitted accesses give the typed faults of a literal table. Write-only registers read zero. Reset and reload clear RAM, registers and the FIFO, and a stale-state control confirms it | ✓ VERIFIED | Code: `src/scsp.c` `scsp_classify` checks rows 1-7 in the documented order, and `core.c` routes the store and load paths and the SNDON check (row 9). Verifier probe `probe_api.c` (public API, 61 checks, 0 failures; also clean under ASan/UBSan) observed: row 3 before row 5 (a pre-init byte store gives ACCESS_WIDTH); row 4 before row 5 (a pre-init hole store gives UNADMITTED); a misaligned long and an odd word give DATA_ALIGNMENT; an aligned long at the RAM end gives ACCESS_WIDTH; a 0x020F first write and a pre-init +400 read give UNINITIALIZED; post-init +402 writes, +EE2 reads and a 0x0201 write to +400 give UNSUPPORTED; +EE4 and 0x25A80000 give DATA_RANGE; a byte read at +EE3 gives ACCESS_WIDTH; slot 31 +1E gives UNADMITTED. In every case fault_pc is the accessing instruction and fault_address the accessed address. RAM end 0x25A7FFFE reads back; KYONEX and +400 read 0; reset zeroes RAM and slot words. The `stale_state` case passes (reset and load paths, empty FIFO, `first_frame_id` 0, a later guest read gives UNINITIALIZED) |
| SC2 | Diagnostic slots using key on/off, start address, loop start/end, 8/16-bit PCM and loop-off/normal-loop give output index sequences equal to hand-written expectations, including wrap and stop at loop end | ✓ VERIFIED | `audio_access_contract` holds literal index tables: `pitch_steps` rows {0,2,4,6,...}, {0,4,0,4,...}, wrap {0,4,3,2,1,5,4,3} and {0,1,2,3,4,2,3,4}; `pcm8_loop_off` stops after LEA. Both pass. Independent check: the verifier re-derived the 262-frame diagnostic vector from the two waveform formulas, `trunc_div` and the key-on tick 6+6x192+66 = 1224, without the oracle. It equals the player output under the regular, irregular and tiny schedules. A textual-include probe stepping 1 tick at a time saw slots 0 and 1 become PLAYING exactly at tick 1224 (f0 = 2). Patching the KYONEX literal 0x1820 to 0x0820 gives 262 all-zero frames, so the vector comparison is sensitive |
| SC3 | At OCT/FNS zero, pitch advances one source sample per frame. Each non-negative octave advances an exact integer step. Fractional and negative-octave rates stay within a tolerance or fault typed, measured by period against the manual's pitch examples | ✓ VERIFIED | `scsp_latch` sets step = 1<<OCT. The verifier's ramp probe observed index steps of exactly 1, 2, 4 ... 128 for OCT 0-7; the phase tests cover only OCT 0-3 by output and OCT 7 by latch. FNS!=0 and OCT<0 fault AUDIO_UNSUPPORTED at the +10 word (probe: OCT=Fh). `audio_slot_contract` re-measures periods of 32/16/8/4 frames for OCT 0-3 from the stream; Table 4.13 C5 (OCT 1, FNS 0) is admitted at period 16, and B3 (OCT Fh, FNS 38Dh) stops at 0x25B00010. Judgment below |
| SC4a | Total-level bit weights match ratio vectors | ✗ NOT MET (literal), intentional narrowing, owner decision | TL bits 4-7 are exact shifts (TL>>4 halvings). `tl_bit4`-`tl_bit7` give 1/2, 1/4, 1/16 and 1/256, and the probe saw 0x30 give 1/8, 0x80 give 1/256 and 0xF0 give 1/32768. TL bits 0-3 are **not weighted**: with SDIR=0 they fault AUDIO_UNSUPPORTED at the +0C word on KYONEX (`scsp_bad_tl_low`; probe confirmed; the `drop_tl_low_rule` mutation is caught). SC4 has no "or typed fault" escape, unlike SC3. Judgment and suggested override below |
| SC4b | MVOL endpoints match ratio vectors, 32-slot mixing saturates rather than wrapping per clip vectors, and idle slots give counted zero frames distinct from unavailable output | ✓ VERIFIED | MVOL 0 mutes and Fh is unity (`mvol_endpoints`, `mix_clamp`). The probe saw 32 x 0x7FFF give 32767 and 32 x 0x8000 give -32768. Clamp-once is sensitive: 0x7000+0x7000+0x9000 gives 28672, where a running clamp gives 4095; the `clamp_running` mutation is caught by `audio_access_contract`. `idle_counted_zero` passes with available=1, and profiles 1-4 report unavailable (preservation checks) |
| SC5 | Active FM, LFO, noise, alternate/reverse loops, DSP, DMA, timers, interrupt enables and SNDON each give a typed fault and publish no partial frame; mutation controls show each check detects its target | ✓ VERIFIED | `audio_fault_contract` (13 TAP cases) passes: the feature matrix, the common sweep of 1393 words, no partial frame at ticks 1600 and 2048, skip-mask controls asserting `seen == VS_SCSP_CHECK_ALL` over 21 checks, and paired programs. The verifier's own KYONEX atomicity probe refused a KYONEX at exactly tick 2048: fault at slot 2 +0E (0x25B0004E) with pc at the KYONEX store; 4 frames; frame 3 holds only slot 1 (not keyed off, slot 3 not started); slot 3 +00 stays 0x0020; next advance consumes 0; no later frame. The probe also saw LPCTL=3 fault at +00 and SNDON 0x06 fault at 0x2010001F on profile 5, with DATA_RANGE on profile 4 |

**Score:** 37/38 must-haves verified (SC4a not met literally; 0 present-but-behavior-unverified). The 38 are these 6 roadmap rows (SC4 split) plus the 32 plan truths below.

### Observable Truths: PLAN frontmatter (32, merged under the roadmap rows)

| Plan | Truths | Status | Evidence (verifier-observed) |
|---|---|---|---|
| 16-01 (6) | tracer; fault-table rows; write-only and host read; reset/reload and stale state; SNDON; sizeof recorded with heap snapshots under sanitizer | ✓ all | `audio_access_contract` 16/16 TAP in `B` and in `S` (ASan+UBSan, no report). 16-01-SUMMARY lines 147-148 record sizeof 2804528 then 3330616. `tests/execution_overflow.c` now uses `malloc` snapshots (diff read) |
| 16-02 (4) | 0x18 stride and re-read labels; literal fault table; TL bits 0-3 "not weighted" statement plus the KYONEX figure rows; runner pins and controls | ✓ all | `docs/audio-profile.md` read in full: 65 class rows, 9-row fault table, `tl_low_bits`, `kyonex_keyed_slot`, `kyonex_ended_ignored`. `audio_profile_contract` passes its record controls |
| 16-03 (6) | all-or-nothing validator; narrowed KYONEX state machine; latch/steps/wrap/pcm8/gain/clamp; key-off (T-1)//512 and busy; mask 0x3ffe; test_skip_mask | ✓ all | Code read (`scsp_kyonex` validates in a first loop and applies in a second). The `kyonex_nonatomic`, `ended_restarts`, `keyoff_ignored`, `busy_ignored`, `tick_before_cpu` and `validator_order_desc` mutations are all caught. The probe saw `test_skip_mask` = 0 after load. Mask 0x3ffe is pinned by `audio_profile_contract` |
| 16-04 (4) | 262 frames under 3 schedules plus the sensitivity control; trunc_div with negative-odd control; status lockstep active_phase_16; keyon_frame/loop_end wording | ✓ all | Player runs (above). Both oracles pass `--self-check` and `--check-vectors` with `python3 -I` from an empty cwd. `execution_status.slots` and the case status are `active_phase_16` |
| 16-05 (4) | AUD-08 matrix through guest programs; no partial frame at 1600/2048; mutation controls over the full check set; paired store-time programs | ✓ all | `audio_fault_contract` passes. Independent tick-2048 probe as in SC5 |
| 16-06 (4) | independent slot oracle with 36 cases; full-stream, window and SHA comparison with controls; OCT 0-3 periods and B3 fault; TL 4-7 ratios, MVOL 0, clamps | ✓ all | `audio_slot_contract` passes ("36 oracle cases"). The slot oracle imports only argparse, hashlib, json, pathlib and sys |
| 16-07 (4) | REQUIRED and identity list; docs deltas; headless and sanitizer gates; VALIDATION signed off and untouched files | ✓ all | Static parse of `scripts/check.py` REQUIRED (35 on Darwin) vs `ctest -N` (34 names): registry sync is `[]` both ways. `docs/api-contract.md` §"Profile 5 SCSP slot engine (Phase 16)" and `docs/qualification.md` §"Phase 16 SCSP slot engine delta" read. `git diff --quiet 1834d3d HEAD -- .planning/REQUIREMENTS.md src/host scripts/build_sh2_tracer.py` exits 0; `build_sh2_tracer.py` is 63,088 bytes. The verifier rebuilt the sanitizer tree (executables and library deleted first) and ran the full HX selection: 29/29 in 31.85 s, under the 45 s threshold, with no ASan or UBSan line. No bound was raised (CMake TIMEOUTs are 10/15 s) |

### Judgment on the disclosed items

**(1) SC4 / AUD-07 "total-level bit weights", NOT MET literally.** AUD-07 says "Total level bit weights ... behave per ratio ... vectors", and SC4 says "Total-level bit weights ... match ratio vectors". Neither offers the "or produce a typed unsupported fault" alternative that SC3 gives for pitch. TL has 8 bits. The engine weights 4 of them, bits 4-7, matching the binary fractions that Table 4.18 prints. The other 4, bits 0-3, are typed faults with SDIR=0, so no ratio vector exists for them. Being absent is observable, so this is not UNCERTAIN, and it is not met as written.

The deviation is deliberate, documented and consistent with the goal's second clause, that unsupported behavior faults instead of producing partial output:
- 16-CONTEXT D-10;
- ROADMAP line 71;
- the `docs/audio-profile.md` rows `tl_low_bits` and `level_power_of_two`, plus the "Requirement wording" bullet, which says REQUIREMENTS.md is not edited and the reading is surfaced at verification.

The ROADMAP line-71 note was written by the phase itself, so it cannot stand in for owner acceptance. **This looks intentional.** To accept it, add the following to this file's frontmatter, then re-run verification:

```yaml
overrides_applied: 1
overrides:
  - must_have: "Total-level bit weights match ratio vectors (ROADMAP SC4; AUD-07 total level bit weights behave per ratio vectors)"
    reason: "TL bits 4-7 apply as exact power-of-two shifts (1/2, 1/4, 1/16, 1/256), equal to the binary fractions Table 4.18 prints, and are ratio-verified by audio_slot_contract tl_bit4..tl_bit7. TL bits 0-3 (printed ratios about 0.958, 0.917, 0.841, 0.707) fault AUDIO_UNSUPPORTED at KYONEX with SDIR=0 (tl_low_bits; validator TL_LOW; skip-mask mutation control), consistent with the phase goal that unsupported behavior faults instead of producing partial output. Weighting bits 0-3 within a stated tolerance (for example a Q16 table) is a later reversible widening (16-CONTEXT D-10). REQUIREMENTS.md wording stays literal."
    accepted_by: "{owner}"
    accepted_at: "{ISO timestamp}"
```

If the owner declines, this becomes a gap for `/gsd-plan-phase --gaps`. The missing piece is a gain rule for TL bits 0-3 with SDIR=0 and a stated tolerance against the Table 4.18 ratios, plus ratio vectors and a removal or narrowing of the TL_LOW check. Phase 17 cues would then be able to use those levels.

**(2) AUD-06 / SC3, verified as integer step ratios and periods, not Hz.** I judge this met on its literal text, so no override is needed:
- SC3 itself says "measured by period against the manual's pitch examples".
- The admitted example, C5 (OCT 1, FNS 0), is measured by period: 16 frames for a 32-sample table, half of OCT 0's 32. That is the one-octave relation Table 4.13 states.
- The other example, B3 (OCT Fh, FNS 38Dh), is fractional and negative, which AUD-06 explicitly allows to be "typed unsupported"; it faults at the +10 word.

Absolute frequency in Hz cannot be claimed because the cadence is synthetic policy, and neither text demands Hz.

**(3) The AUD-15 scanned-figure override** was accepted by the owner in Phase 15 and is not re-raised.

**(4) Model policy.** The key-on/key-off frame rule (T-1)//512 and the narrowed KYONEX rule (an ENDED slot with KYONB=1 is ignored) are labeled model-policy in the record (`keyon_frame`, `key_off_frame`, `kyonex_ended_ignored`), each with a change trigger. They are verified as model behavior, not hardware truth.

## Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| `src/scsp.c` | sound RAM, register file, init gate, complete KYONEX validator, latch, renderer, `test_skip_mask` | ✓ VERIFIED | 364 lines, read in full. No fault path in `scsp_render`. Every RAM index is masked. Shift is at most 28; the mix is int32 |
| `src/scsp.h` | private seam, check bits, state | ✓ VERIFIED | 21 check bits; `VS_SCSP_CHECK_ALL` = (1<<21)-1 |
| `src/core.c` hooks | store, load, SNDON, read view, terminal_waiting gate, tick order, profile-5-only reset | ✓ WIRED | Diff read. `vs_scsp_write16`/`vs_scsp_read16`/`vs_scsp_peek` are called only under `is_audio_profile`. `vs_scsp_tick` runs after the tick's CPU/SMPC/graphics work |
| `include/virtuasaturn/core.h` | kinds 13-16 appended, busy and read-view comments | ✓ VERIFIED | Ordinals pinned by `fault_ordinals` |
| `tests/audio_access_contract.c` | public-API contract | ✓ VERIFIED | Contains `audio_access_contract: PASS`; 16 TAP cases |
| `tests/audio_fault_contract.c` | textual-include matrix and mutation controls | ✓ VERIFIED | 13 TAP cases; sets `test_skip_mask` after load |
| `tests/audio_slot_player.c` | image and script player | ✓ VERIFIED | `--schedule` regular/irregular/tiny exercised directly |
| `tests/fixtures/audio-slot-cases/oracle.py` | stdlib-only second oracle | ✓ VERIFIED | `def trunc_div` present; runs isolated (`-I`, empty cwd) |
| `tests/audio_slot_contract_runner.py`, `tests/audio_profile_contract_runner.py` | runners and controls | ✓ VERIFIED | Both pass; the slot runner imports `check_oracle_source` |
| `docs/audio-profile.md` | record, fault table, Phase 16 rows | ✓ VERIFIED | Contains `## Fault table (AUD-04)` |
| `scripts/check.py` | REQUIRED and identities | ✓ VERIFIED | All four audio tests are in REQUIRED; `tests/audio_slot_contract_runner.py` is hashed |
| `docs/qualification.md` | Phase 16 delta | ✓ VERIFIED | Section present; claim limit kept |

## Key Link Verification

| From | To | Via | Status |
|---|---|---|---|
| `core.c` write_guest_data and step_cpu load | `scsp.c` | `vs_scsp_in_window` then `vs_scsp_write16`/`vs_scsp_read16`, ahead of the other profile-5 data paths | ✓ WIRED (probe faults and data flow observed) |
| `core.c` range_fault | `core.h` kinds | `data_access_fault` + `data_fault_address` | ✓ WIRED; profile-4 graphics reports unchanged (`graphics_register_write` passes the accessed address; graphics tests pass) |
| `core.c` terminal_waiting | `scsp.c` busy | `!(is_audio_profile(...) && vs_scsp_busy(...))` | ✓ WIRED (`busy_ignored` mutation caught) |
| CMake | the four audio tests | `add_test`, TIMEOUT 10/15, no FIXTURES | ✓ WIRED |
| profile runner | diagnostic vector | `--player ... --image program.bin` against `diagnostic_keyon_mix` | ✓ WIRED |
| slot runner | profile runner | `check_oracle_source` import | ✓ WIRED |
| `check.py` REQUIRED | CTest registry | registry sync | ✓ `[]` |

## Data-Flow Trace (Level 4)

| Artifact | Data | Source | Real data | Status |
|---|---|---|---|---|
| `vs_instance_audio_read` frames | `scsp.fifo` | `scsp_render`, which reads `ram[]` from guest stores through latched slots, mixes, applies MVOL and clamps | Yes: the diagnostic and probe frames vary with guest-written samples and registers | ✓ FLOWING |
| host read of SCSP windows | `vs_scsp_peek` | `ram[]` and `slot_reg[]` | Yes (probe read back 0xBEEF and the stored words) | ✓ FLOWING |

## Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|---|---|---|---|
| Full headless selection | `ctest --test-dir build/audio-headless --fixture-exclude-any '.*' -E '^(installed_.*\|original_game_contract\|appkit_.*)$'` (after `-N`: 29 tests, none installed or AppKit) | 29/29 twice: 33.88 s on the cold first run after the rebuild, then 8.86 s (the four audio tests took 0.83 s; SUMMARY recorded 8.20 s) | ✓ PASS |
| Sanitizer | `build/audio-headless-san` (VS_ENABLE_SANITIZERS=ON) rebuilt; the 4 audio tests, then the full HX selection, each after `-N` | 4/4, then 29/29 in 31.85 s; no `AddressSanitizer` or `runtime error:` line | ✓ PASS |
| Diagnostic vector | `audio_slot_player --image program.bin --frames 262 --schedule {regular,irregular,tiny}` | 262 frames each; equal to the literal vector and to the verifier's formula recompute | ✓ PASS |
| KYONEX tick | textual-include 1-tick stepping (`probe_ti.c`) | slots 0 and 1 PLAYING at tick 1224, f0 = 2 | ✓ PASS |
| Fault precedence, atomicity, clamp-once, truncation, OCT 0-7 | `probe_api.c` (public API; also run with ASan/UBSan) | 61/61 ok | ✓ PASS |
| Oracles | `python3 -I oracle.py --self-check` / `--check-vectors` for both oracles, empty cwd | slot 6/6 PASS, diagnostic PASS; both vector files regenerate equal | ✓ PASS |
| Mutation sensitivity | `mutate.py`: 27 source mutations on a scratch copy, 4 audio contracts rebuilt with `cc` | 27/27 detected by at least one contract (list under Gaps Summary) | ✓ PASS |

Probe sources: `/private/tmp/claude-501/-Users-jon-projects-virtuasaturn/fc5358b3-83bd-47f4-aadb-b5122e775fcf/scratchpad/v/probe_api.c`, `.../v/probe_ti.c`, `.../v/mutate.py`. They are throwaway and are not committed.

## Probe Execution

Step 7c: not applicable. No `scripts/*/tests/probe-*.sh` is declared or present for this phase. The verifier's own C and Python probes are listed above.

## Requirements Coverage

| Requirement | Source Plans | Status | Evidence |
|---|---|---|---|
| AUD-04 | 16-01, 16-02, 16-05, 16-07 | ✓ SATISFIED | SC1 evidence; literal fault table rows 1-9 |
| AUD-05 | 16-01, 16-03, 16-04, 16-06, 16-07 | ✓ SATISFIED | SC2 evidence |
| AUD-06 | 16-03, 16-06, 16-07 | ✓ SATISFIED | SC3 evidence and judgment (2) |
| AUD-07 | 16-02, 16-03, 16-04, 16-06, 16-07 | ⚠ PARTIAL, owner decision | MVOL endpoints, the saturating mix and counted zeros are satisfied. The "total level bit weights" clause is not met for TL bits 0-3 (judgment (1)) |
| AUD-08 | 16-02, 16-03, 16-05, 16-07 | ✓ SATISFIED | SC5 evidence |

Orphaned requirements: none. REQUIREMENTS.md maps exactly AUD-04 to AUD-08 to Phase 16, and each appears in at least one plan's `requirements`. REQUIREMENTS.md has been unchanged since the Phase 15 close (`1834d3d`), with its last commit before this phase.

## Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|---|---|---|---|---|
| (all 23 phase-modified non-planning files) | — | TBD/FIXME/XXX/TODO/HACK/placeholder scan | none found | — |
| `src/scsp.c` | 194 | unreachable FIFO-full early return in the renderer | ℹ️ Info | Documented; the advance preflight is its only guard (Phase 15 WR-05 disposition) |
| privacy/rights | — | diff scan for private paths, names, emails and binaries | none found | The only added files are tests, fixtures (JSON and oracle source) and planning docs; no binary |

## Warnings (non-blocking)

1. **IN-04 (skipped review item): a regression-protection gap, not a current verification gap.** CTest never runs the slot oracle's `--self-check`, and the slot runner does not cross-check the cases' `policy_rows`/`source_rows` against the record. The verifier ran both checks itself:
   - `--self-check` passes 6/6.
   - All 36 cases' cited rows exist in `docs/audio-profile.md` with the right class family: policy rows are model-policy, inference or unsupported-fault, and source rows are source-backed or source-backed-figure. Mismatches: 0.

   So no phase-16 truth depends on the missing wiring today. A later oracle change regenerated together with its vectors, or a mis-citation, would go unnoticed. The fix is cheap: call `self_check()` from the runner and add a `--record` cross-check. Phase 17, which reuses the oracle pattern, is the natural place.
2. **WR-02 lint, which the fixer flagged for human judgment.** The lint is still a static name-and-shape check, not isolation, and its wording now says so. The independence evidence here does not rely on it: both oracles import only stdlib modules and run correctly under `python3 -I` from an empty working directory.
3. **Latch-at-KYONEX (adversarial A1).** A guest write to a PLAYING slot's words is silently kept out of playback until the next KYONEX, rather than faulted. It is deterministic and labeled model policy (`kyonex_latch`, change trigger: any guest cue that edits a playing slot). Hardware behavior is unknown, so this does not contradict the phase goal. Phase 17 cue authors must not rely on live edits.
4. **Coverage note.** The phase's own tests check OCT 4-6 only through the shared `1 << OCT` latch formula, not by output. The verifier's ramp probe observed exact steps for OCT 0-7, so SC3 holds, but no retained test pins OCT 4-6 output.

## Human Verification Required

### 1. Owner decision: SC4 / AUD-07 "total-level bit weights"

**Test:** Choose one:
- accept the suggested override above (TL bits 4-7 exact and ratio-verified, TL bits 0-3 typed faults); or
- reopen the phase to weight TL bits 0-3 within a stated tolerance.

**Expected:** If you accept, add the override to the frontmatter and re-run verification; the status becomes `passed`, 38/38. If you reopen, plan a gap-closure task for the TL bits 0-3 gain rule and its vectors.
**Why human:** The literal requirement is not met, and narrowing a requirement is an owner scope decision. The phase left REQUIREMENTS.md literal on purpose and surfaced this reading for verification. This is not a UI or UAT check; all behavior is verified automatically.

No other human checks. This is a core-library phase with no user-facing element, and every remaining truth has automated evidence.

## Gaps Summary

No code or wiring gap was found. Every roadmap criterion except SC4's TL clause holds in the codebase, and each holds with behavioral evidence observed directly by the verifier, not taken from SUMMARY claims. This includes independent public-API and textual-include probes, an independent recompute of the diagnostic vector, a measured key-on tick of 1224, and 27 source mutations that all fail at least one audio contract:
- `gain_rshift`, `clamp_running`, `no_clamp_wrap`;
- `kyonex_nonatomic`, `no_restore_word`, `ended_restarts`, `keyoff_ignored`, `validator_order_desc`;
- `drop_{tl_low,fm,lpctl,fns}_rule`;
- `init_accepts_020f`, `mvol0_not_mute`, `wrap_to_lsa`, `pcm8_shift7`, `tick_before_cpu`;
- `no_sndon_fault`, `hole_admitted`, `byte_admitted_after_init_check`, `busy_ignored`, `kyonex_bit_stored`;
- `reset_skips_scsp`, `tl_shift_wrong`, `oct_step_plus1`, `drop_common_row6_reads`, `drop_row7_value`.

The single open item is an intentional, documented narrowing: TL bits 0-3 fault instead of being weighted. It needs the owner's accept-or-reopen decision, not a code fix by default.

Deferred items: none. Phases 17 and 18 do not cover TL low-bit weighting.

---

_Verified: 2026-11-25T01:18:21Z_
_Verifier: Claude (gsd-verifier)_
