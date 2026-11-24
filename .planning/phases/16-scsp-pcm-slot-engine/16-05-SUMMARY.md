---
phase: 16-scsp-pcm-slot-engine
plan: 05
subsystem: audio
tags: [scsp, aud-08, fault-attribution, no-partial-frame, mutation-controls, skip-mask, guest-programs, headless]

requires:
  - phase: 16-scsp-pcm-slot-engine
    provides: "16-01 access seam and fault kinds 13-16; 16-03 validator (21 VS_SCSP_CHECK_* bits, VS_SCSP_CHECK_ALL, test_skip_mask); 16-04 active diagnostic vector"
provides:
  - AUD-08 feature matrix through guest programs with exact fault pc, opcode and address
  - no-partial-frame proofs at a mid-frame tick (1600) and a frame-boundary tick (2048)
  - skip-mask mutation controls for all 21 check bits, with a run-time coverage check against scsp_rules and VS_SCSP_CHECK_ALL
  - seven paired store-time programs, each pair mechanically one field apart
affects: [16-06, 16-07, phase-17]

actuals:
  tokens: 8206
  tasks: 2
  commits: 2
plan_head_before: 545d0f4895913197be47bcb7eb9bcbf47100e3c0
plan_head_after: c81887d4d0d2d7bd8b85eb5fde9d6c0d95b4cbd3

tech-stack:
  added: []
  patterns:
    - "fc_ guest encoder: one tick per executed instruction, encoder-computed ordinals, BRA-over-pool flush before NOP padding"
    - "fc_refuse: exact-budget step to the tick before the access, heap snapshots of vs_scsp and vs_cpu, then exact fault attribution plus stickiness"

key-files:
  created: []
  modified:
    - tests/audio_fault_contract.c

key-decisions:
  - "16-05: a refusal off a frame boundary equals the pre-access heap snapshot except carry+1, because the faulting tick still counts; at the boundary tick the whole vs_scsp equals an exact expected state"
  - "16-05: mutation programs key on at ordinal 607, so the refused stream is one counted zero frame; masked frames must be nonzero, and on the 6 rows whose field the latch uses they must also differ from the admitted twin"
  - "16-05: 'one field apart' is checked mechanically: the twin and refused images differ only inside one opcode or one aligned literal"

requirements-completed: [AUD-04, AUD-08]

coverage:
  - id: D1
    description: "FM, LFO, noise (SSCTL 1), SBCTL 1, LPCTL 2/3, DSP input and EFSDL send give AUDIO_UNSUPPORTED at the KYONEX MOV.W with fault_address at the changed word; vs_scsp and CPU kept; the admitted twin starts slot 0"
    requirement: AUD-08
    verification:
      - kind: unit
        ref: "tests/audio_fault_contract.c#feature_matrix"
        status: pass
    human_judgment: false
  - id: D2
    description: "DMA, timer A, both interrupt-enable words, the DSP span 0x25B00700 and +402 by guest store and load (R5 unchanged), plus a direct seam sweep of all 1393 even words 0x25B00402..0x25B00EE2 with no state change"
    requirement: AUD-08
    verification:
      - kind: unit
        ref: "tests/audio_fault_contract.c#common_words"
        status: pass
      - kind: unit
        ref: "tests/audio_fault_contract.c#common_sweep"
        status: pass
    human_judgment: false
  - id: D3
    description: "SNDON/SNDOFF COMREG byte stores give AUDIO_UNSUPPORTED only on profile 5; profiles 3 and 4 give DATA_RANGE at 0x2010001F, the same as 2af5861"
    requirement: AUD-08
    verification:
      - kind: unit
        ref: "tests/audio_fault_contract.c#sndon_matrix"
        status: pass
    human_judgment: false
  - id: D4
    description: "No partial frame: T=1600 keeps produced at 3 with vs_scsp kept; T=2048 raises produced 3 to 4 with exactly one frame rendered from pre-fault state; no frame after the fault"
    requirement: AUD-08
    verification:
      - kind: unit
        ref: "tests/audio_fault_contract.c#no_partial_frame_inside"
        status: pass
      - kind: unit
        ref: "tests/audio_fault_contract.c#no_partial_frame_boundary"
        status: pass
    human_judgment: false
  - id: D5
    description: "Mutation controls for all 21 VS_SCSP_CHECK_* bits: masks 0 and ALL&~b give the exact fault; mask b starts and sounds; the tested set equals the scsp_rules set and VS_SCSP_CHECK_ALL; reset and load clear the mask"
    requirement: AUD-08
    verification:
      - kind: unit
        ref: "tests/audio_fault_contract.c#mutation_controls"
        status: pass
    human_judgment: false
  - id: D6
    description: "Seven paired store-time programs one field apart: +400 0x020F/0x020E, +16/+18, +400/+402 read, RAM 0x25A7FFFE/0x25A80000, MOV.W/MOV.B, first 0x0200/0x020F, COMREG 0x10/0x06"
    requirement: AUD-04
    verification:
      - kind: unit
        ref: "tests/audio_fault_contract.c#paired_programs"
        status: pass
    human_judgment: false
  - id: D7
    description: "Every masked and refused run under ASan/UBSan (T-16-20)"
    verification:
      - kind: other
        ref: "ctest --test-dir build/audio-headless-san -R '^(audio_fault_contract|audio_access_contract|audio_profile_contract|execution_overflow|graphics_work_overflow|smpc_contract)$'"
        status: pass
    human_judgment: false

duration: 14min
completed: 2026-11-24
status: complete
---

# Phase 16 Plan 05: AUD-08 Adversarial Proof Summary

**Every AUD-08 feature now faults through a real guest program, at the faulting store and the named word. No refusal publishes a partial frame or partial state, at a mid-frame tick or at a frame boundary. Each of the 21 validator checks has a skip-mask mutation control showing it detects its own target. The tests exposed no defect, so src/ is unchanged.**

## Performance
- **Duration:** 14 min (2026-11-24T03:37:26Z to 03:50:58Z)
- **Tasks:** 2 | **Files:** 1 modified (tests/audio_fault_contract.c: 752 insertions, 6 deletions)

## Accomplishments
- **Guest-program path:** an fc_ copy of the smpc_contract literal encoder (pool fixup). It flushes the pool behind a BRA before NOP padding, and it computes each access's ordinal and pc. `fc_refuse` steps with an exact budget to the tick before the access, takes heap snapshots of vs_scsp and vs_cpu, then requires the exact kind, pc, opcode and address, exactly one consumed tick, an unchanged CPU and stickiness.
- **Task 1 cases:**
  - feature_matrix: 8 features and an admitted twin.
  - common_words: 6 addresses × store and load.
  - common_sweep: 1393 words, read and write.
  - sndon_matrix: 6 rows on profiles 3, 4 and 5.
  - no_partial_frame_inside and no_partial_frame_boundary.
  - 5 `_Static_assert` ordinal pins (12-16).
- **Task 2 cases:** mutation_controls (21 rows, one per bit, each on its own slot 0-20) and paired_programs (7 pairs).
- The test now has 13 TAP cases, up from 5.

## Task Commits
1. **Task 1: AUD-08 feature matrix through guest programs, attribution and no-partial-frame assertions** - `6d9a9eb` (test)
2. **Task 2: Mutation controls for every validator check and paired store-time programs** - `c81887d` (test)

## Measurements (plan-required)
- **Ordinals,** computed by the encoder and asserted before running:
  - tracer KYONEX 36;
  - 79 ticks before the padding;
  - the refused KYONEX at 1600 (1520 NOPs) and 2048 (1968 NOPs).
- **Inside (T=1600):**
  - At tick 1599, produced = 3, pending = 3, first_frame_id = 0 and carry = 63.
  - After the fault, total ticks are 1600 and produced is 3 (delta 0); pending and first_frame_id are unchanged.
  - vs_scsp equals the snapshot with carry 64.
  - The drain gives 0x1234, 0x5678, 0x1234.
- **Boundary (T=2048):**
  - At tick 2047, produced = 3 and carry = 511.
  - After the fault, produced is 4 (+1).
  - vs_scsp equals the exact expected state: carry 0, FIFO frame 3 = 0x5678/0x5678, count 4, produced 4, slot 0 pos 1 to 0. slot_reg, ram and slot 1 are byte-equal, and slot 1 is IDLE.
  - The drain gives 0x1234, 0x5678, 0x1234, 0x5678.
- **After the fault:** in both cases a further 4096 advance consumed 0 ticks and added 0 frames (3 and 4 = floor(ticks/512)).
- **Check-bit coverage:** 21 of 21 defined bits are covered (`# mutation_controls: 21 of 21 check bits covered, 6 differ from the admitted twin`). The tested set equals the OR of `scsp_rules[].check`, which equals VS_SCSP_CHECK_ALL. Each violating config fails exactly its own rule, and each twin passes all 21.
- **Production behavior is unchanged:**
  - `git diff 545d0f4..HEAD -- src CMakeLists.txt scripts .planning/REQUIREMENTS.md` is empty.
  - `test_skip_mask` is read only at scsp.c:134.
  - The full-FIFO push refusal and its WR-05 preflight comment are unchanged.
  - Every mask-0 path, including the Plan 03 matrix, is unchanged and passes.
- **SNDON at HEAD:** a scratch public-API probe built from `git archive 2af5861` gives kind 4 (DATA_RANGE) at 0x2010001F, pc 0x06004004, on profiles 3 and 4, identical to the current tree. Only profile 5 moved, to kind 16.
- **Timing:**
  - audio_fault_contract: 0.03-0.04 s native, 0.12 s under ASan/UBSan.
  - The five-test verify set: 0.34 s.

## TDD evidence
- **Unexpected GREEN, investigated:** both tasks passed against the unmodified core on their first run. Plans 01 and 03 had already implemented the behavior. This plan verifies that behavior and fixes src/ only if a defect appears; none did, so there is no GREEN (feat/fix) commit.
- **RED, shown with scratch mutants:** each mutant is a scratch copy of src/ with one change. None was committed. Every mutant was caught.
  - **Task 1:**
    - faulting tick not ticked: 5 cases fail, including both no_partial cases
    - refusal latches the offender: feature_matrix and both no_partial cases
    - load writes the destination before the refusal: common_words
    - SNDON check on every profile: sndon_matrix
    - common writes admitted, or the DSP span admitted: common_words and common_sweep
    - FM predicate neutered: feature_matrix and no_partial
    - fault pc+2: 5 cases
    - partial frame flushed on fault: feature_matrix and no_partial_frame_inside
    - SSCTL=1 escapes (mask 0x0100): feature_matrix
  - **Task 2:**
    - mask ignored, or bit-shifted: mutation_controls
    - mask survives reset: mutation_controls and others
    - +400 0x020E admitted, +18 admitted, first 0x020F admitted, byte RAM store admitted, or +400 readable: paired_programs
    - FM/LFO bits swapped: mutation_controls
    - VS_SCSP_CHECK_ALL widened to 22 bits: mutation_controls
    - LPCTL 2 latched as a loop: mutation_controls (twin difference)
    - negative OCT step changed: mutation_controls
- `gsd check tdd-red-evidence` gave RED_EVIDENCE_OK for both tasks: no_partial_frame_boundary under the faulting-tick mutant, and mutation_controls under the FM/LFO-swap mutant.
- **Semantic assessment:** each mutant RED fails on the planned assertion for a reason that names the injected defect.

## Verification (observed)
- **Task 1 and Task 2 `<automated>`:** build clean with 0 warnings. `-N` listed 5 tests and 5/5 passed in 0.34 s. There were no `***Failed` lines and no `audio_fault_contract:` diagnostics.
- **Wave gate:** `-N -E '^(installed_.*|original_game_contract|appkit_.*)$'` listed 28 tests, with no excluded name and no fixtures. 28/28 passed in 7.70 s.
- **Sanitizer subset** (build/audio-headless-san, ASan/UBSan, stale binary deleted first): `-N` listed 6 tests and 6/6 passed in 1.47 s. There were 0 `ERROR: AddressSanitizer`, `runtime error:` or `stack-overflow` lines.
- **Acceptance greps:**
  - `_Static_assert` 5
  - no_partial names 4
  - 0x25b00700 1
  - unprefixed scsp.c statics 0
  - `(16-05)` commits touching CMakeLists.txt or scripts/ 0
  - `VS_SCSP_CHECK_ALL` 1 in scsp.h and 9 in the test
  - mutation_controls/paired_programs 5
  - the binary prints `ok` for all 13 cases and `audio_fault_contract: PASS`.

## Deviations from Plan

**1. [Plan-text conflict] Snapshot equality allows the frame-clock carry**
- **Found during:** Task 1.
- **Issue:** the plan asks that vs_scsp after a refusal off a frame boundary be memcmp-equal to the snapshot taken before the store. The faulting tick still counts, which is the documented row postcondition and core.c's "a faulting tick still counts". That tick therefore advances `carry` by one, so a literal memcmp cannot hold.
- **Fix:** `fc_kept` compares the state against the snapshot with only `carry + 1`, every other byte identical. The boundary case compares against a fully constructed expected state. Both comparisons are exact; neither weakens the assertion.
- **Commit:** 6d9a9eb.

**2. [Rule 2 - Added verification] Controls beyond the behavior list**
- **Found during:** Tasks 1-2.
- **Additions:**
  - SNDOFF (0x07) rows;
  - the feature matrix's admitted twin;
  - a sentinel on refused seam reads;
  - the GRAPHICS_LIMIT=12 pin;
  - each violating mutation config fails exactly one rule at the row's word;
  - masked frames must differ from the twin on the 6 latch-consumed rows (LPCTL, SA parity, loop order, LEA 0, range, negative OCT);
  - the mutation KYONEX moved to ordinal 607, so the refused stream is a counted zero frame;
  - a mechanical one-field-apart check on the pair images;
  - the scratch 2af5861 SNDON probe.
- **Commits:** 6d9a9eb, c81887d.

**Total deviations:** 1 plan-text conflict resolved minimally and 1 group of added verification. **Impact:** test-only. No src/ fix, no bound raised and no assertion weakened. CMakeLists.txt, scripts/, check.py and REQUIREMENTS.md are untouched.

## Issues Encountered
Two scratch mutants first removed a rule-table row. That left the predicate unused, which broke the `-Werror` build. Both were rewritten to neuter the predicate instead, and both were then caught. This was scratch only.

## Known Stubs
None.

## User Setup Required
None.

## Next Phase Readiness
- Plan 06 can add clip vectors. The fc_ encoder and `fc_refuse` are available in this file if a guest-program check is needed.
- Plan 07 owns the check.py REQUIRED entry for audio_fault_contract (13 cases now). REQUIREMENTS.md was not edited, per the plan boundary, so AUD-04 and AUD-08 marking stays with the phase close.

## Self-Check: PASSED
- tests/audio_fault_contract.c exists, and both commits are ancestors of HEAD.
- `git rev-list --count 545d0f4..c81887d` = 2.
- Both tasks' acceptance criteria, the plan `<automated>` commands, the wave gate and the sanitizer subset were re-run on the final tree and passed.

---
*Phase: 16-scsp-pcm-slot-engine*
*Completed: 2026-11-24*
