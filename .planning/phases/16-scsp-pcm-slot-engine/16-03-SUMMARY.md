---
phase: 16-scsp-pcm-slot-engine
plan: 03
subsystem: audio
tags: [scsp, kyonex, validator, gain, mix, busy, c17, headless]

requires:
  - phase: 16-scsp-pcm-slot-engine
    provides: "16-01 access seam (slot register file, KYONEX staging, total renderer); 16-02 fault table row 8 and slot_validation/tl_low_bits/dipan_odd_steps rows"
provides:
  - complete table-driven KYONEX validator (21 VS_SCSP_CHECK_* bits plus VS_SCSP_CHECK_ALL)
  - test-only vs_scsp.test_skip_mask, cleared by vs_scsp_reset
  - latched step, loop flag, gain shifts and mutes; truncating per-channel gain; int32 mix with one clamp
  - vs_scsp_busy = any slot PLAYING, gated by is_audio_profile in terminal_waiting
  - unavailable_features 0x3ffe for profile 5
  - audio_fault_contract CTest and eight engine cases in audio_access_contract
affects: [16-04, 16-05, 16-06, 16-07, phase-17]

actuals:
  tokens: 12382
  tasks: 2
  commits: 2
plan_head_before: 54654b3f21ac39adefa3ac408ed5c30fe289a96d
plan_head_after: 146d688089a371e0142f5ad9f5e3b4f31440dac0

tech-stack:
  added: []
  patterns:
    - "scsp_rules: static (word offset, check bit, predicate) table; scsp_offender returns the first unmasked failing word"
    - "scsp_latch: one total latch for every word, so a masked check still yields a defined, memory-safe slot"
    - "scsp_gain: mute ? 0 : x / (int32_t)(1u << shift); never a right shift"

key-files:
  created:
    - tests/audio_fault_contract.c
  modified:
    - src/scsp.h
    - src/scsp.c
    - src/core.c
    - include/virtuasaturn/core.h
    - tests/audio_access_contract.c
    - tests/audio_profile_contract.c
    - CMakeLists.txt

key-decisions:
  - "16-03: the EG check is two bits (EG_08, EG_0A), one per word, so each check bit names exactly one word for the Plan 05 mutation table; 21 check bits in total"
  - "16-03: VS_SCSP_CHECK_ALL added now (test-only comment); Plan 05 had made it conditional"
  - "16-03: DISDL 0 latches a DISDL shift of 0 (the slot is muted), so every latched shift is at most 15 + 6 + 7 = 28 whether or not muted"
  - "16-03: DIPAN n = 15 latches pan shift n >> 1 = 7 on the muted side; the shift is never used because that side is muted"

requirements-completed: [AUD-05, AUD-06, AUD-07, AUD-08]

coverage:
  - id: D1
    description: "Complete KYONEX validator: for every check bit, one refused and one admitted configuration (35 rows), attribution to the named word, whole-vs_scsp memcmp after a refusal including the staged +00 word and an unkeyed PLAYING witness slot"
    requirement: AUD-08
    verification:
      - kind: unit
        ref: "tests/audio_fault_contract.c#validator_matrix"
        status: pass
      - kind: unit
        ref: "tests/audio_fault_contract.c#attribution"
        status: pass
    human_judgment: false
  - id: D2
    description: "Narrowed KYONEX state machine: PLAYING and ENDED keyed slots unchanged, KYONB=0 idles them, a later KYONB=1 KYONEX starts at index 0"
    requirement: AUD-05
    verification:
      - kind: unit
        ref: "tests/audio_fault_contract.c#state_machine"
        status: pass
      - kind: integration
        ref: "tests/audio_access_contract.c#keyon_semantics"
        status: pass
    human_judgment: false
  - id: D3
    description: "Latched fields (SA/LSA/LEA, loop flag, width, step 1<<OCT, shifts, mutes); SDIR=1 bypass; later slot stores reach only slot_reg"
    requirement: AUD-06
    verification:
      - kind: unit
        ref: "tests/audio_fault_contract.c#latch"
        status: pass
    human_judgment: false
  - id: D4
    description: "Test-only skip mask: each bit skips exactly its check; masked configurations latch defined values and render; reset and load clear it"
    requirement: AUD-08
    verification:
      - kind: unit
        ref: "tests/audio_fault_contract.c#skip_mask"
        status: pass
    human_judgment: false
  - id: D5
    description: "Truncating gains, pan/DISDL, pitch steps with modular wrap, 8-bit expansion and loop-off, int32 mix with one clamp, MVOL 0, key-on/key-off frame (T-1)//512 at T=512/513 and 1024/1025"
    requirement: AUD-07
    verification:
      - kind: integration
        ref: "tests/audio_access_contract.c#gain_truncation, pan_disdl, pitch_steps, pcm8_loop_off, mix_clamp, keyoff_frame"
        status: pass
    human_judgment: false
  - id: D6
    description: "Busy-on-PLAYING: looping slot under SLEEP gives BUDGET_EXHAUSTED over 4096 ticks; loop-off slot gives WAITING_FOR_INTERRUPT at tick 1024 with 2 frames; mask 0x3ffe"
    requirement: AUD-05
    verification:
      - kind: integration
        ref: "tests/audio_access_contract.c#busy_waiting"
        status: pass
      - kind: integration
        ref: "ctest --test-dir build/audio-headless -R '^audio_profile_contract$'"
        status: pass
    human_judgment: false
  - id: D7
    description: "Sanitizer subset (ASan/UBSan) over audio_fault_contract, audio_access_contract, execution_overflow, graphics_work_overflow and smpc_contract"
    verification:
      - kind: other
        ref: "ctest --test-dir build/audio-headless-san -R '^(audio_fault_contract|audio_access_contract|execution_overflow|graphics_work_overflow|smpc_contract)$'"
        status: pass
    human_judgment: false
  - id: D8
    description: "Requirement reading: AUD-07 'bit weights' as TL bits 4-7 shifts plus typed faults for bits 0-3; AUD-06 as integer step ratios, not Hz"
    requirement: AUD-07
    verification: []
    human_judgment: true
    rationale: "Owner acceptance of the requirement reading is a judgment no test asserts; surfaced at phase verification (plan I3)"

duration: 12min
completed: 2026-11-24
status: complete
---

# Phase 16 Plan 03: SCSP Slot Engine (Validator, Gains, Mix, Busy) Summary

**A KYONEX store now checks every IDLE keyed slot against a 21-check table before it changes anything. The first failing word, in slot then word order, is reported as AUDIO_UNSUPPORTED. Started slots latch step 1<<OCT and their TL/DISDL/DIPAN shifts and mutes. Each channel is attenuated by one truncating division, the 32 slots are summed in int32 and the sum is clamped once. While any slot is PLAYING, ticks keep flowing under SLEEP. Profile 5 now reports unavailable_features 0x3ffe.**

## Performance
- **Duration:** 12 min (2026-11-24T03:07:03Z to 2026-11-24T03:19Z)
- **Tasks:** 2 | **Files:** 8 (1 created, 7 modified)
- **Context hand-off:** not needed. Task 1 was committed before Task 2 started, and both tasks ran in this executor.

## Accomplishments
- **src/scsp.h:**
  - 21 `VS_SCSP_CHECK_*` bits in evaluation order, plus `VS_SCSP_CHECK_ALL`, with a comment saying they exist for the mutation controls.
  - `test_skip_mask`, with the D-17 comment.
  - `vs_scsp_slot` gains `shift_l`, `shift_r`, `mute_l` and `mute_r`.
  - The `vs_scsp_busy` contract comment.
- **src/scsp.c:**
  - The `scsp_rules` table and `scsp_offender` replace the Plan 01 memory-safety subset. `scsp_latch` handles every word.
  - `scsp_gain` applies the attenuation; the renderer comment states the int32 sum and the single clamp.
  - `vs_scsp_busy` returns nonzero while any slot is PLAYING.
  - The full-FIFO push refusal and its WR-05 comment are unchanged.
- **src/core.c:**
  - `terminal_waiting` uses `!(is_audio_profile(instance->profile_id) && vs_scsp_busy(&instance->scsp))`.
  - `AUDIO_UNAVAILABLE_FEATURES` no longer includes SLOT_PLAYBACK.
- **include/virtuasaturn/core.h:** the drain comment now describes mixed slot output, with idle slots giving counted zero frames.
- **Tests:**
  - `audio_fault_contract` is a new textual-include CTest: TIMEOUT 10, PASS regex, no FIXTURES, not in check.py. It has 5 TAP cases.
  - `audio_access_contract` has 8 new cases, 16 in total.
  - `audio_profile_contract` pins 0x3ffe twice. The 14-macro OR assertion stays 0x3fff.

## Task Commits
1. **Task 1: Complete KYONEX validator, narrowed state machine, latched fields and the test-only skip mask** - `35758f5` (feat)
2. **Task 2: Gains, pitch, 8-bit expansion, key-off, saturating mix, busy-on-PLAYING and the 0x3ffe mask** - `146d688` (feat)

## TDD evidence (test-first, one commit per task as instructed)
- **Task 1 RED:**
  - Against HEAD, the new test failed to compile (undeclared `VS_SCSP_CHECK_*`, no member `test_skip_mask`).
  - After only the scsp.h declarations were added (macros, field and slot members, with no validator or latch logic), 4 of 5 cases failed on their planned assertions:
    - validator_matrix: row 0 (RESERVED_00) was not refused;
    - attribution: the slot 2 FM / slot 5 LFO KYONEX was admitted;
    - latch: step was not 8;
    - skip_mask: masked LPCTL 3 latched as 3.
  - `gsd check tdd-red-evidence` gave `RED_EVIDENCE_OK` (target validator_matrix).
  - **Semantic assessment:** every failure is missing Task 1 behavior. state_machine already passed, because Plan 01 had implemented the narrowed IDLE-only start.
- **Task 2 RED:**
  - 5 of the 8 new cases failed, each on a frame assertion:
    - gain16 frame 0 gave -3 where -1 was expected;
    - gain8 gave -256 where 0 was expected;
    - every pan_disdl row gave 16384/16384;
    - mix_clamp gave L=R=0, because the unpanned slots cancel;
    - keyon_semantics frame 0 gave 512, the unpanned sum;
    - busy_waiting stopped WAITING at tick 43.
  - audio_profile_contract failed tracer_stream and profile5_identity on the 0x3ffe pins.
  - `RED_EVIDENCE_OK` (target gain_truncation).
  - **Semantic assessment:** each failure is missing gain, pan, busy or mask behavior. pitch_steps, pcm8_loop_off and keyoff_frame already passed: Task 1 latched the step, and Plan 01 already idles KYONB=0 slots at KYONEX. They are kept as regression pins.
- **GREEN:** 5/5 and 16/16 after each task, and audio_profile_contract printed PASS.
- **Mutation spot-checks** (scratch copies, not committed). Each was caught by the named case.
  - Task 1:
    - staged-word restore removed: validator_matrix (memcmp)
    - mask ignored: validator_matrix
    - ENDED slots restart: state_machine
    - TL_LOW rule dropped: validator_matrix
    - pan side swapped: latch
  - Task 2:
    - right-shift attenuation: gain_truncation
    - running clamp: mix_clamp
    - busy always 0: busy_waiting
    - mutes ignored: pan_disdl and keyon_semantics
    - overshoot wrap replaced by `pos = lsa`: pitch_steps
    - KYONB=0 not idled: keyoff_frame and keyon_semantics
    - TL not shifted: gain_truncation and pan_disdl
    - busy gate replaced by 1: busy_waiting

## Measurements (plan-required)
- Worked arithmetic, observed through the public API:
  - -3 with TL 0x10 gives -1;
  - 8-bit 0xFF with TL 0x90 gives 0, and 0x80 gives -64;
  - 0x4000 with DIPAN 02/1F/0F/0E/12 and DISDL 6/0;
  - OCT 1 gives indices 0,2,4,6; OCT 2 gives 0,4; OCT 2 with LSA 1, LEA 6 gives 0,4,3,2,1,5,4,3;
  - 8-bit loop-off with step 2 and LEA 5 gives 4096, -28672, 32512, then zeros;
  - two slots at 0x7000 give 32767 and two at 0x9000 give -32768; 0x7000+0x7000+0x9000 gives 28672 (a single clamp);
  - a 0x0200 store at tick 1118 gives 0 from frame 2.
- Key-on and key-off frames:
  - key-on at T=512 sounds from frame 0, and at T=513 from frame 1;
  - key-off at T=1025 is silent from frame 2, and at T=1024 from frame 1.
- Busy: a looping slot gives BUDGET_EXHAUSTED over 4096 ticks with 8 frames. A loop-off slot gives WAITING_FOR_INTERRUPT at consumed_ticks 1024 with 2 frames.
- Latched shifts for TL 0x90, DISDL 6, DIPAN 0x04 are left 12 and right 10.
- Sanitizer subset: `-N` listed 5 tests and 5/5 passed. There were 0 `ERROR: AddressSanitizer`, `stack-overflow` or `runtime error:` lines. Wall time was 3.13 s, including the incremental rebuild.

## Verification (observed)
- Task 1 `<automated>`: the build was clean. `-N` listed 5 tests and 5/5 passed.
- Task 2 `<automated>`: the build had 0 warnings. `-N` listed 9 tests and 9/9 passed in 0.76 s. There was no `audio profile contract failed` line.
- Wave gate:
  - `-N -E '^(installed_.*|original_game_contract|appkit_.*)$'` listed 28 tests, including audio_access_contract and audio_fault_contract and no excluded name.
  - 28/28 passed in 8.71 s.
- Acceptance greps:
  - Task 1: `VS_SCSP_CHECK_` in scsp.h 23 (at least 20 required); `test_skip_mask` in scsp.h 2; CMakeLists `audio_fault_contract` 5; FIXTURES near it 0; unprefixed scsp.c statics 0; check.py 0; the binary prints PASS.
  - Task 2: `0x3ffe` 2; `0x3fff` 1; busy gate 1; SLOT_PLAYBACK in core.c 0 and in core.h 1; right-shift-by-shift 0; all 8 named cases `ok` and PASS.
- Production code only reads `test_skip_mask` (scsp.c:134). REQUIREMENTS.md and scripts/check.py are unchanged.

## Deviations from Plan

**1. [Rule 2 - Missing verification] Engine pins beyond the behavior list**
- **Found during:** Task 2.
- **Issue:** the listed cases did not distinguish a single clamp from a running clamp, a store at the frame boundary, or the key-on frame. The action states that key-on and key-off share the (T-1)//512 rule.
- **Fix:**
  - `mix_clamp_once`: 0x7000+0x7000+0x9000 gives 28672 (a running clamp gives 4095).
  - `keyoff_frame` key-on rows at T=512/513 and key-off rows at T=1024/1025.
  - Extra pan rows (DIPAN 0x12, 0x0F, 0x0E, TL+DISDL+DIPAN).
  - An OCT 0 LSA 2/LEA 5 loop row.
- **Files:** tests/audio_access_contract.c. **Commit:** 146d688.

**2. [Rule 2 - Missing verification] The refusal memcmp has a witness that would change**
- **Found during:** Task 1.
- **Issue:** a whole-state memcmp after a refusal shows nothing about "no key-off" unless some slot would have been keyed off. If the pre-store +00 equals the staged word, it shows nothing about the restore either.
- **Fix:**
  - Every matrix row first starts witness slot 31, clears its KYONB and plays it to position 2, so a committed KYONEX would idle it.
  - The candidate's pre-store +00 is unkeyed, so a kept staged word changes the register file.
- **Files:** tests/audio_fault_contract.c. **Commit:** 35758f5.

**Total deviations:** 2, both added verification. **Impact:** test-only additions. No assertion was weakened, no bound was raised and no expectation was edited to fit core output. Every expected frame was computed by hand before GREEN.

## Issues Encountered
None. One test-authoring slip was caught before RED: with a normal loop, LEA 0 also fails the +04 order check. The LEA_ZERO row therefore uses loop-off, and the masked-LEA-0 latch masks both checks. The comment in the test says why.

## Known Stubs
None.

## User Setup Required
None.

## Next Phase Readiness
- Plan 04 can turn on the diagnostic vector. The diagnostic slots (TL 0/16, DISDL 7, DIPAN 0, OCT 0) pass the validator, and frames now carry the gains.
- Plan 05 can table-drive `test_skip_mask` over every `VS_SCSP_CHECK_*` bit:
  - `VS_SCSP_CHECK_ALL` already exists;
  - each bit names one word;
  - the audio_fault_contract `fc_rows` table gives a violating and an admitted value per bit;
  - the RANGE row varies +00 (SA[19:16]) and faults at +06.
- Plan 07 owns the check.py REQUIRED entry for audio_fault_contract and the doc wording (mask 0x3fff, the "idle zeros" profile intro).
- Owner-facing item for phase verification: the AUD-07 and AUD-06 requirement readings (D8).

## Self-Check: PASSED
- All 8 key files exist.
- Commits 35758f5 and 146d688 are ancestors of HEAD. `git rev-list --count 54654b3..HEAD` = 2.
- Both tasks' acceptance criteria, the sanitizer subset and the wave gate were re-run on the final tree and passed.

---
*Phase: 16-scsp-pcm-slot-engine*
*Completed: 2026-11-24*
