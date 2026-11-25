---
phase: 18-installed-and-host-playback-qualification
plan: 01
subsystem: host-audio
status: complete
tags: [audio, host, spsc-ring, counters, not-ready, float32, scope-text, headless, asan, ubsan, tap]
requires:
  - phase: 15
    provides: vs_audio_profile_get, vs_instance_audio_read (all-or-nothing drain), VS_NOT_READY advance preflight
  - phase: 17
    provides: audio_game_fixture (audible fork image), Phase 17 schedule and step-2 collect cue
provides:
  - src/host/macos/audio_sink.h (header-only C17 sink, counters, drain/advance with one NOT_READY retry, pull with zero-fill, planar float32 pull, exact int16 round trip, vs_host_scope_text table)
  - host_audio_sink_contract CTest (10 TAP cases, headless and ASan/UBSan), headless selection 31 -> 32
affects: [18-02, 18-04, 18-05, 18-07]
tech-stack:
  added: []
  patterns: [SPSC ring with monotonic uint64 head/tail and acquire/release, drain-hook seam for the refused-retry branch, scratch header mutation controls]
key-files:
  created:
    - src/host/macos/audio_sink.h
    - tests/host_audio_sink_contract.c
  modified:
    - CMakeLists.txt
key-decisions:
  - "18-01: vs_host_audio_advance delegates to vs_host_audio_advance_with_drain(..., vs_host_audio_drain); the drain hook exists only so the contract can prove the refused-retry branch (a real drain always empties the core FIFO)"
  - "18-01: core_not_ready counts every VS_NOT_READY from vs_instance_advance, so a recovered retry adds 1 and a refused retry adds 2"
  - "18-01: audio_sink.h is 17,265 bytes, about 9 KB above the research estimate of ~8 KB; 18-04 must use the measured size in the copy-cap inventory"
requirements-completed: [AUD-13]
coverage:
  - id: D1
    description: "Sink counters and identities with a real profile-5 instance: drain after every advance, ring wrap, overrun and underrun controls, NOT_READY retry (real and stub), partitions, reset with pending frames, byte equality with a 4096-regular reference instance"
    requirement: "AUD-13"
    verification:
      - kind: unit
        ref: "tests/host_audio_sink_contract.c (ctest -R '^host_audio_sink_contract$' in build/audio-headless)"
        status: pass
      - kind: unit
        ref: "build/audio-headless-san/host_audio_sink_contract run directly (0 sanitizer lines)"
        status: pass
    human_judgment: false
  - id: D2
    description: "int16 -> float32 -> int16 exact for all 65,536 values, with clamp and rounding checks"
    requirement: "AUD-13"
    verification:
      - kind: unit
        ref: "tests/host_audio_sink_contract.c#f32_round_trip"
        status: pass
    human_judgment: false
  - id: D3
    description: "vs_host_scope_text: profile 3/4 bytes unchanged, three profile-5 strings from 18-RESEARCH.md B2 without 'silent', NULL otherwise"
    requirement: "AUD-13"
    verification:
      - kind: unit
        ref: "tests/host_audio_sink_contract.c#scope_text"
        status: pass
    human_judgment: false
  - id: D4
    description: "Headless registration: 32 tests in the HX selection, none installed_*, original_game_contract or appkit_*"
    requirement: "AUD-13"
    verification:
      - kind: integration
        ref: "ctest --test-dir build/audio-headless --fixture-exclude-any '.*' -E '^(installed_.*|original_game_contract|appkit_.*)$'"
        status: pass
    human_judgment: false
duration: "about 10 min (18:38Z to 18:48Z)"
completed: 2026-11-25
actuals:
  tokens: 13211
  tasks: 2
  commits: 3
commits: 3
plan_head_before: 90c329c65174dba710681728d90fe50891eb9499
plan_head_after: fc3f8304f4bc17a35d4c9fc1415eb930db52ef50
---

# Phase 18 Plan 01: Host audio sink header and headless contract Summary

**`src/host/macos/audio_sink.h` is a header-only C17 sink: an SPSC ring of 512 frames, ten counters with three identities, drain after every advance with one NOT_READY retry, zero-filling int16 and planar float32 pulls, an exact int16 round trip and the per-profile scope text table. `host_audio_sink_contract` proves it with ten TAP cases on real profile-5 instances, headless and under ASan/UBSan. The host path is byte-equal to a 4096-regular reference instance through 2,097,152 ticks, including the 96-frame collect cue.**

No core, public header, check.py, fixture or AppKit host file changed. Only `src/host/macos/audio_sink.h` was added under src/.

## Task commits

| Task | Name | Commit | Files |
|------|------|--------|-------|
| 1 | Tracer: profile-5 instance through vs_host_audio_advance into the ring and out through pull, registered headless | 9cbb854 | src/host/macos/audio_sink.h, tests/host_audio_sink_contract.c, CMakeLists.txt |
| 2 (RED) | Failing sink contract cases | 075e6c2 | tests/host_audio_sink_contract.c |
| 2 (GREEN) | Drain hook, NOT_READY retry branch and scope text table; sanitizer pass | fc3f830 | src/host/macos/audio_sink.h |

## Cases and what each observes

| # | Case | Observation |
|---|------|-------------|
| 1 | drain_identity | 16 x 4096-tick host advances, then pull: produced 128 == core_next_frame_id == pulled, pending 0, overrun/underrun/not_ready 0 |
| 2 | wrap | A 558-frame pre-roll outside the sink makes the collect cue (frames 3076-3171) cross ring slot 511 -> 0, and the case asserts this premise. Then 5 cycles of feed 509 / pull 7 / feed 7 / pull 509 (2,580 frames, 5.04 wraps); every pull equals the reference bytes |
| 3 | overrun_control | 64-frame ring, one 65,536-tick callback: produced 128, enqueued 64, overrun 64, pending 64. The 64 kept frames are the oldest |
| 4 | underrun_control | Pull 144 frames with 128 pending: 128 real, exactly 16 zeros, sentinel past the request intact; underrun 16, events 1, source = pulled + 16. Then an empty pull_f32 zero-fills 4 frames (underrun 20, events 2); NULL-destination pulls count nothing |
| 5 | not_ready_retry | Scratch of 255 is refused (VS_LIMIT_EXCEEDED) before the core runs: the next raw advance reports total_ticks 4096. Then 32 raw advances leave 256 frames pending; the host advance drains, retries and succeeds with core_not_ready 1, produced 264, bytes equal to the reference. A stub drain that never drains gets VS_NOT_READY on the retry, with core_not_ready 2, the result bytes unchanged and the core FIFO kept (a later drain returns 256 frames from id 0) |
| 6 | partitions | 4 callbacks each with regular 4096 chunks and with the {997,4096,211,17} cycle. frames == floor(ticks/512) and at most 8 new frames after every advance; at least one 17-tick advance drained 0 frames; the two runs are byte-identical and equal the reference |
| 7 | reset_pending | Reset with 6 pending (after underrun 3, produced 24, captured 18) zeroes all eleven counter fields and head/tail. After a machine reset and reload, the rerun equals a fresh sink and instance on every counter, the pulled bytes and the capture |
| 8 | reference_equality | Phase 17 schedule (first five events) through 2,097,152 ticks. The host path uses 32 x 65,536-tick callbacks with uneven chunks and pull_f32, then vs_host_audio_s16_from_f32. Both the re-quantized output and the s16 capture equal the reference instance byte for byte (4,096 frames, 96 nonzero) |
| 9 | f32_round_trip | All 65,536 int16 values give 0 mismatches. Clamps at +-1.0 and +-2.0 hold, and 0.4/0.6 LSB round to 0/1/-1 |
| 10 | scope_text | Profiles 3 and 4 give the Silent bytes in all four modes. Profile 5 gives the three B2 strings by mode and NULL for NONE. Profiles 0, 1, 2 and 6 give NULL. The case-insensitive "silent" search finds the 3/4 string (the control) and misses all three profile-5 strings |

## Gate evidence

| Gate | Result |
|---|---|
| Task 1 verify | Configure, build and `-N` all passed. `-N` listed only `host_audio_sink_contract` (#27), and ctest passed 1/1. Acceptance printed 1, 7, 0 and 0. The tracer gate (auto mode) reran the same verify, which passed |
| RED (Task 2) | The real build of the committed RED test against the committed Task 1 header fails only on the three planned names: `vs_host_audio_advance_with_drain`, `vs_host_audio_mode`/`VS_HOST_AUDIO_*` and `vs_host_scope_text`. A scratch shim declared them with the behavior absent (scope text NULL, hook ignored). With it, `not ok 5 - not_ready_retry` failed on the stub-retry assertion (`0 vs 6`), `not ok 10 - scope_text` failed on the first string check, and the other eight cases passed, because Task 1 had already implemented those functions as planned |
| GREEN headless | Stale binaries were deleted before the rebuild. `-N` listed 1 test, ctest passed 1/1 in 0.20 s, and there were 10 `ok` lines |
| Sanitizer binary | `build/audio-headless-san` (AppKit OFF, sanitizers ON) was reconfigured and rebuilt. The direct run exited 0 with 10/10 and PASS, and printed 0 `ERROR: AddressSanitizer` or `runtime error:` lines. `/usr/bin/time -p`: real 1.11, user 1.00, sys 0.08 |
| Native time (H7 target < 0.5 s) | Three runs took 0.21, 0.22 and 0.26 s real at load average 7-11. About 6.94M guest ticks per run |
| Mutation controls (scratch header copies) | Each mutation failed its intended case: ring index +1 (wrap and reference_equality), overrun not counted (overrun_control), retry removed (not_ready_retry), underrun event not counted (underrun_control), reset keeps captured_frames (reset_pending), truncation instead of rounding (f32_round_trip), one text byte changed (scope_text), zero-fill one frame short (underrun_control) |
| Task 2 acceptance | The offline string printed 1, the Silent string in the header 1 and in appkit_host.m 1. There were 10 `^ok ` lines, and the HX `-N` listed 32 tests |
| Wave gate | HX `-N` listed 32 tests, with 0 installed_*, original_game_contract or appkit_* names. The run passed 32/32 in 18.44 s total test time, with host_audio_sink_contract at 0.31 s. Load average was about 10-11, so this total is not comparable to Phase 17's 11.66 s as a cost measurement |
| Protected paths | `git diff --quiet 60c80f8 -- src/core.c src/scsp.c src/scsp.h include scripts/check.py .planning/REQUIREMENTS.md tests/fixtures` exited 0. `git diff --name-only 60c80f8 -- src include scripts tests/fixtures .planning/REQUIREMENTS.md` lists only src/host/macos/audio_sink.h |

Not run: AppKit, AVFAudio, installed_* tests, scripts/check.sh and check.py. This follows the plan's headless-only boundary; native stages N-a..N-d belong to later plans.

## Deviations from Plan

1. **[Rule 3, seam] Drain hook for the stub case.** The plan asks for "a stub that never drains returns VS_NOT_READY on the retry". With a real drain the retry always succeeds, because the read is all-or-nothing and one 4096-tick advance adds at most 8 frames. So the retry logic now lives in `vs_host_audio_advance_with_drain(..., vs_host_audio_drain_fn)`. `vs_host_audio_advance`, the plan's host entry with its signature unchanged, passes `vs_host_audio_drain`, and host behavior is the same.
2. **[Discretion, helpers] Small API additions.** These are `vs_host_audio_sink_set_capture` (binds the capture buffer the plan's sink holds), `vs_host_audio_counters` with `vs_host_audio_get_counters` (the copied view used for identities and the no-decrease check), `VS_HOST_AUDIO_RING_MAX_FRAMES` (4096, init's upper bound) and a `read_frames_per_call` field filled from `vs_audio_profile_get(5)` at init.
3. **[Clarification] core_not_ready counts every core refusal.** The plan text allows one or two counts for a refused retry. The header documents two, and the contract asserts 1 for the recovered retry and 2 for the stub.
4. **[Stricter than planned]** reference_equality also pins exactly 96 nonzero reference frames, the step-2 collect cue, beyond the plan's "at least one". It runs the host side through pull_f32 and re-quantization (the design-time fallback chain, correction 2) and checks the capture. Wrap asserts its own premise that nonzero frames sit in ring slots 511 and 0 back to back. Partitions also equals the reference, and underrun also covers pull_f32 zero-fill and refused NULL pulls.
5. **[TDD evidence class]** The committed RED is a build failure on the new names, which tdd.md classes as `build_failure`. Assertion-level RED was shown with a scratch shim; the table above describes it. `tdd_mode` is false and the plan type is `execute`, so the gate rules are advisory. The one `test(18-01)` commit precedes the GREEN `feat(18-01)` commit.

**Total deviations:** 5 (1 seam, 1 helper set, 1 clarification, 1 stricter, 1 evidence class). **Impact:** no scope change, and no assertion was weakened.

## Notes for later plans

- **18-04 copy cap.** audio_sink.h measures 17,265 bytes against the research estimate of about 8 KB. The 262,144 projection still has room (194,471 + ~14 KB + 9,024 + 17,265 + ~9 KB is about 244 KB), but the inventory must use the measured size.
- **18-02 / 18-07 budget.** The sanitized binary takes about 1.1 s real (native about 0.2 s). It enters the canonical sanitizer stage when 18-07 adds it to REQUIRED.
- **Header style.** Three header lines exceed 120 characters. They are the profile-5 strings, each kept on one line so the byte pins grep cleanly.
- **Weak content in one check.** overrun_control's "newest dropped" byte check covers reference frames 0-63, which are zero. The identity and counts carry that case; wrap and reference_equality carry the byte-order sensitivity, as the ring-index mutation shows.

## Known Stubs

None.

## Next Phase Readiness

Ready for 18-02. The sink API that 18-04 and 18-05 use (`vs_host_audio_advance`, `vs_host_audio_pull_f32`, `vs_host_audio_s16_from_f32`, `vs_host_scope_text`, capture and counters) is committed and pinned headless.

## Self-Check: PASSED

- The three key files exist. Commits 9cbb854, 075e6c2 and fc3f830 are ancestors of HEAD, and `git rev-list --count 90c329c..HEAD` is 3 before this docs commit.
- Both tasks' acceptance criteria and the plan verification (HX 32/32, sanitizer binary, protected diff) were run after the last code commit, with the results shown above. The stub and private-path scans are empty, and there is no `__pycache__` under scripts/ or tests/.
