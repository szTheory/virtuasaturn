---
phase: 15-audio-profile-stream-seam-and-oracle-provenance
plan: 02
subsystem: docs
tags: [scsp, audio, profile-5, aud-15, provenance, api-contract]

requires:
  - phase: 15-01
    provides: "profile 5 public API (vs_audio_profile_get, vs_instance_audio_read, 14 unavailable bits, NOT_READY preflight), audio_profile_contract TAP 1-8"
  - phase: 15-05
    provides: "is_graphics_profile inheritance and TAP 9 check_profile4_inheritance"
provides:
  - "docs/audio-profile.md: single AUD-15 numeric-behavior record (51 classified rows), sources consulted, unknowns, claim limit, open AUD-15 item, Phase 16 fault naming, adversarial dispositions, executable preservation map"
  - "docs/api-contract.md: profile-5 declaration rows and the 'Profile 5 audio stream seam (Phase 15)' section (drain refusal order, video-copy difference, NOT_READY preflight, sole per-tick order statement)"
  - "docs/libfuturo-fit.md Audio row evidence (fit Unknown, adoption blocked); docs/qualification.md Phase 15 delta"
affects: [15-03 oracle and vectors, 15-04 record runner, phase-16 slot engine]

actuals:
  tokens: 7983
  tasks: 2
  commits: 3
plan_head_before: a0c2cc4975cf9a346e807a3cd8cb631202856ce7
plan_head_after: d66f05d1d6dd9d7f624a2060420dd1e781453b3e

tech-stack:
  added: []
  patterns:
    - "One-class-per-row numeric record with a fixed carried-from-discuss Provenance label on every source row"
    - "Lines naming the ST-077 scan always say it was not consulted (runner-checkable)"

key-files:
  created: [docs/audio-profile.md]
  modified: [docs/api-contract.md, docs/libfuturo-fit.md, docs/qualification.md]

key-decisions:
  - "TL bit 4 is recorded twice: source-backed nominal -6 dB (tl_weights) and model-policy exact halving (tl_bit4_half, 0.24 percent / 0.021 dB, at most 20 LSB at 16384); other power-of-two level steps follow the same rule (level_power_of_two)"
  - "The per-tick order lives only in api-contract.md; audio-profile.md links to it and keyon_frame cites it"

patterns-established:
  - "AUD-15 record rows start with a backticked key and have exactly five cells, so Plan 04 can parse them"

requirements-completed: [AUD-15, AUD-01, AUD-02]

coverage:
  - id: D1
    description: "AUD-15 record: 51 rows, each with one class and a Source; every source row carries the exact carried-from-discuss label; ST-077 scan not consulted; Unknowns, claim limit and open item present"
    requirement: AUD-15
    verification:
      - kind: other
        ref: "Task 1 python3 -I structure check (51 [] [] [], exit 0) plus the nine acceptance greps"
        status: pass
    human_judgment: true
    rationale: "The AUD-15 scanned-figure clause is not met literally (scan not obtainable) and needs owner disposition at verification; paraphrase-only review of the Note cells is manual"
  - id: D2
    description: "api-contract.md profile-5 rows and section, libfuturo-fit.md Audio row kept Unknown, qualification.md Phase 15 delta"
    requirement: AUD-01
    verification:
      - kind: other
        ref: "Task 2 grep chain (2,1,1,1,1,1; exit 0)"
        status: pass
    human_judgment: false

duration: 9min
completed: 2026-11-23
status: complete
---

# Phase 15 Plan 02: AUD-15 Record and Profile-5 Contract Docs Summary

**docs/audio-profile.md is the single AUD-15 record. It classifies 51 SCSP behaviors (19 source-backed, 2 source-backed-figure, 15 model-policy, 6 inference, 6 unsupported-fault, 3 unknown). It says the ST-077 scan was not consulted, and it lists the scanned-figure clause as an open item. api-contract.md now holds the drain, NOT_READY preflight and per-tick order contract, matching the code as built.**

## Performance

- **Duration:** 9 min (2026-11-23T23:41:40Z to 2026-11-23T23:50:02Z)
- **Tasks:** 2 | **Files:** 4 (1 created, 3 modified)

## Accomplishments
- audio-profile.md has the ten sections in the plan's order with exact headings. It records the coincidence, not derivation, of 512 and `keyon_frame` `(T-1)//512` (to be confirmed in Phase 16). It also covers the cited GIFs, the wiki fetch block, 12 unknowns plus 4 manual inconsistencies, and a preservation map naming TAP checks `check_*` 1-9.
- The api-contract.md section and rows match core.h/core.c as built. Refusal order is NULL, then profile, then overlap of `min(capacity_frames,256)*4` bytes, then capacity. An empty FIFO returns OK with the next `first_frame_id`. Preflight is `pending + floor((carry+budget)/512) > 256`, ranked after LIMIT_EXCEEDED/OVERFLOW. Per-tick order is input, SMPC, CPU, graphics (skipped on fault), tick increment, then the frame clock.

## Task Commits

1. **Task 1: docs/audio-profile.md AUD-15 record** - `e719849` (docs), `d66f05d` (docs, id key)
2. **Task 2: api-contract, libfuturo-fit, qualification deltas** - `aabc04b` (docs)

## Deviations from Plan

1. **[Rule 2 - Record completeness] Nine rows beyond the plan's list.** Added `tick_carry`, `oct_encoding`, `interpolation_integer_step` (split from `interpolation_weights` so each row has one class), `level_power_of_two`, `mix_sum`, `loop_off_silence`, `sample_addressing`, `common_register_fields` and `slot_register_stride`. Phase 16 and the Plan 03 scenario use these: the OCT sign bit at the fault boundary, a two-slot sum, silence after a loop-off LEA, and power-of-two gains. Each source row was matched to a line in the discuss notes. Commit `e719849`.
2. **[Rule 2 - Contract accuracy] Stale api-contract rows corrected while adding profile 5.** `vs_video_capability` now lists direct-load profiles 3, 4 and 5, since the code reports RGB555 for all three. The copy-video row's "baseline stage" wording was replaced with NOT_READY until a composition is published. `vs_instance_create` lists profile 5, and the future raw-audio row links the new section. Commit `aabc04b`.
3. **[Rule 2 - Clarity] D-/AUD- id key added to audio-profile.md;** api-contract.md uses no D-ids. Commit `d66f05d`.
4. **libfuturo-fit cell choice:** the plan says "evidence cell". I rewrote the fourth (mapping/consequence) cell. The needs column and the `Unknown` fit column are unchanged.
5. **Not run: `requirements.mark-complete`.** The orchestrator directive forbids editing REQUIREMENTS.md, and the AUD-15 scanned-figure clause stays open.

**Total deviations:** 3 Rule 2 fixes plus 2 recorded choices. **Impact:** a more complete record and an accurate contract, with no scope change.

## Open Items
- AUD-15 scanned-figure clause: scan not obtainable; clause not met literally; surface to owner at verification (Plan 04 repeats it).

## Next Phase Readiness
- Plan 04 can parse the record: rows start with "| `" and have five cells, Unknowns has 12 bullets, and every ST-077 line contains "not consulted". Plan 03's vectors can cite `tl_bit4_half`, `pcm8_expansion`, `keyon_frame`, `loop_end` and `loop_off_silence`.

## Self-Check: PASSED
- Files: docs/audio-profile.md exists, and the three modified docs carry the new content.
- Commits: e719849, aabc04b and d66f05d are on main (`git rev-list --count a0c2cc4..HEAD` = 3).
- Task 1 verify exit 0 (`51 [] [] []`). ST-077 appears 2 times and every such line says "not consulted"; no line claims consultation. Other counts: coincidence 3, confirm 1, i073_02 1, clause 1, anchor 1, "CPU attempt" 0, 0x3fff 2, "a wiki" 1.
- Task 2 grep chain exit 0. The section is 39 non-blank lines. The privacy scan of the added doc lines found 0 hits.
- This plan is documentation only, so no build or CTest was run, per the plan's `<verification>`.
