---
phase: 16-scsp-pcm-slot-engine
plan: 07
subsystem: audio
tags: [scsp, check-py, required-set, docs, phase-gates, sanitizer, headless]

requires:
  - phase: 16-scsp-pcm-slot-engine
    provides: "16-01..16-06: audio_access_contract, audio_fault_contract, audio_slot_contract, the active diagnostic vector and the record rows"
provides:
  - scripts/check.py REQUIRED with the three Phase 16 CTests and the audio_slot_contract runner identity
  - Phase 16 sections in docs/api-contract.md and docs/qualification.md; mask, owner and requirement-reading rows in docs/audio-profile.md
  - Phase 16 gate evidence and stage costs (Phase 18 / AUD-14 baseline)
  - signed-off 16-VALIDATION.md
affects: [phase-17, phase-18, gsd-verify-work]

actuals:
  tokens: 7079
  tasks: 2
  commits: 2
plan_head_before: 784171d03b4807ab3272dbe00aefae76765b6e32
plan_head_after: 13bfc59f27fc79384bbbaf26a822a80fa1885ebc

tech-stack:
  added: []
  patterns:
    - "REQUIRED edits land only in a phase's last plan; the registry sync (ctest -N vs check.REQUIRED minus appkit_background_smoke) must print []"

key-files:
  created: []
  modified:
    - scripts/check.py
    - docs/api-contract.md
    - docs/audio-profile.md
    - docs/qualification.md
    - .planning/phases/16-scsp-pcm-slot-engine/16-VALIDATION.md

key-decisions:
  - "16-07: the per-observation owner map stays in docs/audio-profile.md (preservation map); api-contract.md and qualification.md link it instead of copying it"
  - "16-07: tests/fixtures/audio-slot-cases/* needs no explicit identity entry; the existing tests/fixtures/*/* glob already hashes it"

requirements-completed: [AUD-04, AUD-05, AUD-06, AUD-07, AUD-08]

coverage:
  - id: D1
    description: "check.py REQUIRED holds audio_access_contract, audio_fault_contract, audio_slot_contract and audio_profile_contract; identity list hashes tests/audio_slot_contract_runner.py; 58 s deadline unchanged"
    verification:
      - kind: other
        ref: "registry sync: ctest --test-dir build/audio-headless -N vs check.REQUIRED-{'appkit_background_smoke'} prints []"
        status: pass
      - kind: integration
        ref: "ctest -R qualification_evidence_contract (imports check.REQUIRED) in the headless HX run"
        status: pass
    human_judgment: false
  - id: D2
    description: "Phase 16 doc deltas (API section, profile mask/owner rows, qualification delta) with the record still parseable"
    verification:
      - kind: other
        ref: "python3 tests/audio_profile_contract_runner.py --vectors-only ... --record docs/audio-profile.md"
        status: pass
    human_judgment: true
    rationale: "Wording accuracy and the claim limit are prose judgments; the runner only proves the record structure"
  - id: D3
    description: "Phase gates: headless HX 29/29, sanitizer HX 29/29 with ctest stage 34.42 s (<= 45 s), protected paths unchanged"
    verification:
      - kind: integration
        ref: "ctest --test-dir build/audio-headless --fixture-exclude-any '.*' -E '^(installed_.*|original_game_contract|appkit_.*)$'"
        status: pass
      - kind: integration
        ref: "ctest --test-dir build/audio-headless-san (same selection)"
        status: pass
      - kind: other
        ref: "git diff --quiet 2af5861 -- .planning/REQUIREMENTS.md src/host scripts/build_sh2_tracer.py"
        status: pass
    human_judgment: false
  - id: D4
    description: "Requirement readings for AUD-06 and AUD-07 (see For verification)"
    verification: []
    human_judgment: true
    rationale: "Owner acceptance of the requirement reading is a judgment no test asserts (plan I3)"

duration: 9min
completed: 2026-11-24
status: complete
---

# Phase 16 Plan 07: check.py Wiring, Doc Deltas and Phase Gates Summary

**The canonical REQUIRED set now names all four audio CTests. The API, profile and qualification docs state the Phase 16 contract: windows, fault kinds 13-16, read-back, host reads, mask 0x3ffe, the store-to-frame rule and the busy/WAITING trade-off. The claim limit is relative gain, period, loop position and silence. Headless (29/29, 8.20 s) and sanitizer (29/29, ctest stage 34.42 s, threshold 45 s) gates are green, and no bound was raised.**

## Performance
- **Duration:** about 9 min (2026-11-24T04:12:33Z to 04:21Z)
- **Tasks:** 2 | **Files:** 5 modified

## Task Commits
1. **Task 1: check.py REQUIRED and identity wiring, Phase 16 doc deltas** - `57c56e6` (feat)
2. **Task 2: Phase gates and VALIDATION sign-off** - `13bfc59` (test)

## Accomplishments
- **scripts/check.py:** the REQUIRED update gains `audio_access_contract`, `audio_fault_contract` and `audio_slot_contract`, and the identity list gains `tests/audio_slot_contract_runner.py`. Nothing else changed; `grep -c '58-'` is still 1. REQUIRED has 35 names on Darwin.
- **docs/api-contract.md:** new `## Profile 5 SCSP slot engine (Phase 16)` covering D-01 to D-04, D-07, D-12, D-13, D-15 and D-16. The Phase 15 "idle zeros until Phase 16" sentence and the mask sentence now point to it, and so do the `vs_instance_read_memory`, `vs_instance_audio_read` and `vs_instance_advance` rows.
- **docs/audio-profile.md:**
  - the intro now gives mask 0x3ffe (the Phase-15 mask was 0x3fff);
  - the preservation-map mask row now reads 0x3ffe;
  - five new rows name the TAP cases or runner checks of `audio_access_contract`, `audio_fault_contract`, `audio_profile_contract` (diagnostic vector) and `audio_slot_contract`, plus the I3 requirement-reading row.
- **docs/qualification.md:** the new `## Phase 16 SCSP slot engine delta` adds 50 lines and deletes none. It covers what the four CTests observe, counted zero versus unavailable, the I3 reading, the claim limit and the checks not run.

## Gate evidence (observed)
| Gate | Command (abridged) | Result |
|---|---|---|
| (a) headless `-N` | `ctest --test-dir build/audio-headless -N` + HX | 29 tests: all four `audio_*_contract` names present; no `installed_*`, `original_game_contract` or `appkit_*` name |
| (a) headless run | same selection, `--output-on-failure --no-tests=error` | 29/29 passed, 8.20 s; rerun after a forced core-object rebuild 29/29 in 8.98 s; 0 `***Failed` lines |
| (b) registry sync | `python3 -I -B -c ... names^want` | `[]`, exit 0 |
| (c) sanitizer pass | `build/audio-headless-san`, `VS_ENABLE_SANITIZERS=ON`, `VS_ENABLE_APPKIT=OFF` | 29/29 passed; 0 `***Failed`, `ERROR: AddressSanitizer`, `runtime error:` or `stack-overflow` lines |
| (e) protected paths | `git diff --quiet 2af5861 -- .planning/REQUIREMENTS.md src/host scripts/build_sh2_tracer.py` | exit 0; build_sh2_tracer.py is still 63,088 bytes |

## Stage costs (`/usr/bin/time -p`, wall seconds)
| Stage | Native `build/audio-headless` | Sanitizer `build/audio-headless-san` |
|---|---:|---:|
| Configure | not rerun (cache current) | 0.40 |
| Build (four audio executables deleted first) | 0.87 | 0.88 |
| `-N` listing | under 0.1 | 0.03 |
| ctest run | 8.20 (rerun 8.98) | **34.42** (threshold 45) |

| Test | Native (s) | Sanitizer (s) |
|---|---:|---:|
| `audio_access_contract` | 0.01 / 0.01 | 0.12 |
| `audio_fault_contract` | 0.04 / 0.04 | 0.16 |
| `audio_profile_contract` | 0.30 / 0.31 | 0.97 |
| `audio_slot_contract` | 0.25 / 0.26 | 3.44 |

- **Native against the +3 s target:** 8.20 s, then 8.98 s, against Phase 15's 7.61 s for 26 tests. That is +0.59 s and +1.37 s, inside the target. The three new tests add 0.30-0.31 s. The rest is `audio_profile_contract` running the diagnostic (it took 0.13-0.17 s in 15-04) and host variance in the slow tests.
- **Sanitizer:** 34.42 s. Phase 15 measured 22.56 s (15-REVIEW-FIX) and 26.15 s (15-04).
  - The three new tests add 3.72 s, and `audio_profile_contract` grew by 0.49 s.
  - The other 25 tests rose about 4 s against 15-04. No single test dominates: original_graphics_game_contract 8.48 to 8.86, headless_interaction_record 4.00 to 5.12, headless_tracer_record 3.05 to 3.88.
  - The gate passed, so this was recorded, not investigated further.
- **Phase 18 baseline (inference):** the Phase 14 canonical sanitizer wall was 50.37 s against the 58 s deadline. Phase 15 and 16 headless tests add about 4.7 s under ASan, which projects to about 55 s. Phase 18 should treat this margin as a risk and measure it before adding work. `audio_slot_contract` is the largest new cost (36 player launches plus controls).

## For verification
The owner or verifier must accept these readings. REQUIREMENTS.md was not edited by this plan or this phase.
- **AUD-07 "bit weights"** means TL bits 4-7 as exact shifts (halvings 1, 2, 4 and 8) plus typed `AUDIO_UNSUPPORTED` faults for nonzero TL bits 0-3 with SDIR=0 (`tl_low_bits`, "not weighted"). Bits 0-3 are not weighted, and a Q16 table is a deferred widening. **"Master volume endpoints"** means MVOL 0 and Fh only; 1h-Eh fault.
- **AUD-06** is verified as integer step ratios and the admitted Table 4.13 examples, not absolute frequency in Hz. OCT 0-7 with FNS 0 give steps 1 to 128, and periods of 32/16/8/4 frames are measured for OCT 0-3. C5 (OCT 1, FNS 0) is admitted as step 2, and B3 (OCT Fh, FNS 38Dh) faults. Fractional and negative-octave rates take the requirement's "typed unsupported" branch.
- **Counted zero versus unavailable:** profile-5 frames with no PLAYING slot are counted zeros with `available=1`, and profiles 1-4 report unavailable. Neither claims speaker silence.
- **Claim limit:** only relative gain, period, loop position and silence are claimed. Audibility, absolute level, hardware timing, DAC and sound-CPU behavior are not. Both oracles are project-authored.
- **Not run:** native `./scripts/check.sh` and `scripts/check.py`, installed_* and AppKit (AGENTS.md headless boundary; Phase 18).
- **Carried open item:** the AUD-15 scanned-figure clause from Phase 15 stays open in the record.

## Deviations from Plan
**1. [Rule 2 - Accuracy] `vs_instance_advance` row pointer.** The row describes waiting stops generically, and that wording is now incomplete on profile 5. One sentence links the D-13 trade-off. This row is outside the two rows the plan named. Commit `57c56e6`.

**2. [Added verification] Stale-object check.** Native core objects were stamped within 0.15 s of the sources, so the timestamps could mislead. `core.c.o` and `scsp.c.o` were deleted and rebuilt (2.67 s). Both were byte-identical to the prior objects, and the native suite was rerun on the relinked binaries (8.98 s). Measurement only; no commit.

**Total deviations:** 1 doc accuracy addition and 1 added verification. **Impact:** no bound, deadline or TIMEOUT changed, and no source, test or REQUIREMENTS.md edit was made.

## Issues Encountered
None. No stray `__pycache__` was created outside build/.

## Known Stubs
None.

## Next Phase Readiness
- The phase is complete and ready for `/gsd-verify-work 16`. The verifier must accept the For verification readings.
- REQUIREMENTS.md marking for AUD-04 to AUD-08 is left to phase close (`requirements.mark-complete` was not run, per the no-edit boundary).
- Phase 17 can reuse the script format and the slot-case oracle. Phase 18 inherits the stage costs above and the sanitizer margin risk.

## Self-Check: PASSED
- All 5 modified files exist. `57c56e6` and `13bfc59` are ancestors of HEAD, and `git rev-list --count 784171d..13bfc59` = 2.
- Task 1 acceptance: REQUIRED names 1/1/1, `58-` 1, the headings 1/1, qualification numstat rows 1 with 0 deleted, `not absolute frequency` 1, and the runner record re-parse passed.
- Task 2 acceptance: sync `[]`, `wave_0_complete: true` 1, sanitizer ctest 34.42 s at most 45 s, and the protected-path diff exits 0.

---
*Phase: 16-scsp-pcm-slot-engine*
*Completed: 2026-11-24*
