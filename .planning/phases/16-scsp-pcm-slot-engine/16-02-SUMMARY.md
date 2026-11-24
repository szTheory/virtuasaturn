---
phase: 16-scsp-pcm-slot-engine
plan: 02
subsystem: audio
tags: [scsp, aud-15, provenance, fault-table, record, runner]

requires:
  - phase: 15-audio-profile-stream-seam-and-oracle-provenance
    provides: the AUD-15 record (docs/audio-profile.md) and the audio_profile_contract record validator
  - phase: 16-scsp-pcm-slot-engine
    provides: "16-01 fault kinds 13-16 and the access path the fault table describes"
provides:
  - corrected AUD-15 record (0x18 slot stride, re-read provenance, mix_saturation model policy)
  - the literal AUD-04 fault table, admitted set and postconditions
  - thirteen Phase 16 policy and source rows plus the SC4 TL statement
  - runner checks and rejection controls for the second label, the stride, the fault table and the new pins
affects: [16-03, 16-04, 16-05, 16-06, 16-07, phase-17]

actuals:
  tokens: 7598
  tasks: 2
  commits: 2
plan_head_before: f34860c65680ff1b1202a5104d0845ad0fd7ad53
plan_head_after: 01404ce5559f5838527d37c022fe84eca4182b29

tech-stack:
  added: []
  patterns:
    - "SOURCE_LABELS: a source-class row carries exactly the Phase 15 carried label or the re-read label; every other row 'project record'"
    - "check_fault_table: fixed four columns, rows numbered 1..N, kind order DATA_ALIGNMENT..AUDIO_UNINITIALIZED then AUDIO_UNSUPPORTED, at least nine rows"
    - "record controls independent of the checked constants (the nine-row control cuts at a literal 9)"

key-files:
  created: []
  modified:
    - docs/audio-profile.md
    - tests/audio_profile_contract_runner.py

key-decisions:
  - "16-02: slot_register_stride cites Table 4.24 on M p04_27, not p04_24 as the plan wrote; the executor's 2026-11-24 UTC mirror spot-check found Table 4.18 on p04_24 and Table 4.24 on p04_27"
  - "16-02: write_only_reads drops the Phase 15 reserved-bit clause and common_register_fields drops 'read-only VER'; the re-read pages (p04_20, Tables 1.2 and 4.3) state neither"
  - "16-02: record_reread_unlisted requires a Sources table row whose Accessed cell is exactly '2026-11-24 UTC', not just any line containing the date"
  - "16-02: fault-table Kind cells are the full backticked VS_GUEST_FAULT_* names; row 8's fault_address is the offending register word, every other row's the accessed address"

requirements-completed: [AUD-04, AUD-07, AUD-08]

coverage:
  - id: D1
    description: "AUD-15 record corrected: 0x18 stride with holes +18h..+1Eh, TL rows from the Table 4.18 real-number row, mix_saturation model policy, five rows relabeled re-read with a dated Sources entry"
    requirement: AUD-07
    verification:
      - kind: other
        ref: "python3 tests/audio_profile_contract_runner.py --vectors-only ... --record docs/audio-profile.md"
        status: pass
    human_judgment: false
  - id: D2
    description: "Literal fault table (AUD-04) in precedence order with kind and fault_address per row, admitted set and postconditions, machine-checked by record_fault_table"
    requirement: AUD-04
    verification:
      - kind: other
        ref: "audio_profile_contract runner record_controls (section removed, kinds swapped, Row cells swapped, eight rows)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Thirteen Phase 16 rows, the SC4 TL not-weighted statement and the narrowed KYONEX ENDED policy pinned by REQUIRED_ROWS, PINNED_CLASSES and record_tl_low_bits"
    requirement: AUD-08
    verification:
      - kind: integration
        ref: "ctest --test-dir build/audio-headless -R '^audio_profile_contract$'"
        status: pass
    human_judgment: false
  - id: D4
    description: "Paraphrase quality and the owner-facing reading of 'bit weights' (SC4) and AUD-06 (step ratios, not Hz)"
    requirement: AUD-07
    human_judgment: true
    rationale: "Wording fidelity to the mirror pages and acceptance of the requirement reading are judgments no check asserts; surfaced at phase verification"

duration: 11min
completed: 2026-11-24
status: complete
---

# Phase 16 Plan 02: Record Corrections, Fault Table and Runner Pins Summary

**The AUD-15 record now applies the 2026-11-24 UTC primary-source recheck. Each slot uses 0x18 bytes and has four holes, TL bits 4-7 are exact shifts and bits 0-3 are faults (not weighted), and the mix clamps once as model policy. The record also carries the nine-row literal AUD-04 fault table and thirteen Phase 16 rows. The audio_profile_contract runner accepts exactly two source labels and rejects each new mutation with its exact predicate.**

## Performance

- **Duration:** 11 min (2026-11-24T02:53:17Z to 2026-11-24T03:04:07Z)
- **Tasks:** 2 | **Files:** 2 modified

## Accomplishments
- Record corrections (Task 1):
  - `slot_register_stride` now says 0x18 bytes, +00h..+16h, a 0x20 stride and holes at +18h/+1Ah/+1Ch/+1Eh. The Phase 15 note had read 18H as decimal (contradiction C1).
  - `tl_weights`, `tl_bit4_half` and `level_power_of_two` cite the Table 4.18 real-number row.
  - `mix_saturation` is now model policy: int32 sum, the MVOL endpoint, one clamp.
  - Five source rows carry `re-read 2026-11-24 UTC in Phase 16 research`, and Sources consulted has a second table whose Accessed cell is `2026-11-24 UTC`.
- New rows (Task 2): `slot_register_rw`, `kyonex_keyed_slot`, `kyonex_ended_ignored`, `kyonex_latch`, `key_off_frame`, `gain_division`, `tl_low_bits`, `dipan_odd_steps`, `reserved_bits`, `slot_validation`, `common_map_unsupported`, `sndon_fault` and `pitch_examples`. `pitch_admitted` and `loop_modes_unadmitted` now point at `slot_validation`.
- New sections:
  - `## Fault table (AUD-04)`: nine rows, the admitted set and the postconditions.
  - `## Phase 16 slot engine policy`: the SC4 statement, the AUD-06 reading, counted zeros, and the requirement-wording line. REQUIREMENTS.md was not edited.
  - Fault ordinals 13-16, four Unknowns bullets, and adversarial dispositions A1-A5 under `### Phase 16`.
- Runner: `RE_READ_LABEL`/`SOURCE_LABELS`, the new checks (`record_stride`, `record_reread_unlisted`, `record_tl_low_bits`, `record_fault_table`), the extended pins, and 15 new record controls.

## Task Commits

1. **Task 1: Record corrections with the runner label change in lockstep** - `05ce901` (fix)
2. **Task 2: Phase 16 policy rows, literal fault table, SC4 TL statement and runner pins** - `01404ce` (feat)

## TDD evidence (test-first, one commit per task as instructed)
- **Task 1 RED:** the runner was edited first and run against the unedited record. It failed `record_policy_class:mix_saturation`. A scratch copy of the record with only mix_saturation reclassified then failed `record_stride`. GREEN: the static checks passed.
- **Task 2 RED:** against the Task 1 record the runner failed `record_row_missing:slot_register_rw`. GREEN: the static checks passed.
- **Runner mutation spot-checks** (scratch copies, not committed). Each mutant failed with `mutation_accepted:<predicate>`:
  - any label on any row (caught by the eg_stub control)
  - stride check disabled
  - re-read check disabled
  - date matched without ` UTC`
  - mix_saturation unpinned
  - fault-table check removed
  - kind order compared as a set
  - row numbering unchecked
  - FAULT_MIN_ROWS lowered to 5
  - tl_low_bits check removed

## Verification (observed)
- Both `<automated>` runs, after each task's final edit, printed `audio profile contract static checks passed; vectors, oracle, provenance and record controls verified (C contract not run).` with exit 0, in 0.21-0.25 s.
- Acceptance greps (final files):
  - RE_READ_LABEL 4; `"mix_saturation": "unsupported-fault"` 0; mix_saturation model-policy row 1; `0x18 bytes` 1
  - re-read label 9; `| 2026-11-24 UTC |` 2; pin literal 1
  - record 36,625 bytes (limit 60,000; it was 23,148)
  - fault heading 1; `not weighted` 2; kyonex_ended_ignored model-policy row 1
  - `kyonex_ended_restart` 0 in the record and 0 in the runner
  - backtick rows 64 (was 51); `to be confirmed in Phase 16` 1
- Wave gate:
  - `cmake --build build/audio-headless` was up to date (AppKit OFF, Debug).
  - `-N` listed 27 tests, with no `installed_`, `original_game_contract` or `appkit_` name.
  - The run passed 27/27 in 8.91 s, and audio_profile_contract printed its full-mode pass line (0.29 s).
- REQUIREMENTS.md untouched; nothing outside the two files changed (`git diff --name-only f34860c..HEAD`).

## Decisions Made
See key-decisions. All four are record or runner choices beyond the plan text; no engine behavior changed.

## Deviations from Plan

**1. [Rule 1 - Bug] Wrong source page for Table 4.24 in the stride row**
- **Found during:** Task 1.
- **Issue:** The plan gave Source `M p04_11, p04_24, p01_10`, but p04_24 holds Table 4.18 (TL). A read-only fetch of the public mirror at 2026-11-24T02:55Z showed Table 4.24 (EFSDL/EFPAN at 100017H) on p04_27.
- **Fix:** Source `M p04_11, p04_27, p01_10`. The Note says the main-side base is carried from p01_10 (`sound_memory_map`). Sources consulted records the executor spot-check.
- **Files:** docs/audio-profile.md. **Commit:** 05ce901.

**2. [Rule 1 - Bug] Two re-read rows claimed more than the re-read pages state**
- **Found during:** Task 1 (confirm notes against the recheck).
- **Issue:** `write_only_reads` said reserved bits must be written 0, and `common_register_fields` called VER read-only. p04_20 addresses neither reserved bits nor access width, and neither Table 1.2 nor Table 4.3 gives VER an access class.
- **Fix:** Both claims were removed and each Note says why. The `reserved_bits` row cross-references the change.
- **Files:** docs/audio-profile.md. **Commit:** 05ce901.

**3. [Rule 2 - Missing verification] Fault-table controls strengthened beyond the planned row swap**
- **Found during:** Task 2 mutation spot-check.
- **Issue:** A whole-line swap of rows 3 and 4 was caught only by the row-number rule. A mutant that compared kinds as a set therefore passed, and nothing covered the nine-row minimum.
- **Fix:**
  - the 3/4 swap keeps the Row cells in place, so only the kinds move;
  - a 6/7 whole-line swap tests numbering;
  - an eight-row table (literal cut at 9) tests the minimum.
  - All three give `record_fault_table`.
- **Files:** tests/audio_profile_contract_runner.py. **Commit:** 01404ce.

**Total deviations:** 3 auto-fixed (2 record accuracy, 1 missing verification). **Impact:** no assertion was weakened and no expectation was edited to fit core output. Each fix narrows a claim or adds a control.

## Issues Encountered
- A `python3 -I -m py_compile` check wrote an untracked `tests/__pycache__/`. The single .pyc it created was removed before the Task 2 commit.

## Known Stubs
None. The `keyon_frame` wording ("to be confirmed in Phase 16") stays by design and is Plan 04's change, in lockstep with the runner pin.

## User Setup Required
None.

## Next Phase Readiness
- Plan 03's validator should follow fault-table row 8 and `slot_validation`, `reserved_bits`, `tl_low_bits`, `dipan_odd_steps` and `pitch_admitted`.
- Plan 04 changes `keyon_frame`/`loop_end` and the runner keyon pin together.
- Plan 06 owns the clip vectors that `mix_saturation` names.
- Plan 07 owns the remaining doc wording (profile intro "Phase 15 frames are idle zeros", mask 0x3fff, preservation map).
- Owner-facing item for phase verification: the SC4 "bit weights" and AUD-06 readings in `## Phase 16 slot engine policy`.

## Self-Check: PASSED
- docs/audio-profile.md and tests/audio_profile_contract_runner.py exist.
- Commits 05ce901 and 01404ce are ancestors of HEAD. `git rev-list --count f34860c..HEAD` = 2.
- Every Task 1 and Task 2 acceptance criterion was re-run on the final files and passed.

---
*Phase: 16-scsp-pcm-slot-engine*
*Completed: 2026-11-24*
