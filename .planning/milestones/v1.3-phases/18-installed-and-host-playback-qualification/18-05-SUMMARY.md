---
phase: 18-installed-and-host-playback-qualification
plan: 05
subsystem: appkit-host-audio-qualification
status: complete
tags: [audio, appkit, avfaudio, offline-render, background-only, native-run, n-a, aud-13, input-order, json-types]
requires:
  - phase: 18-04
    provides: VSAudioOutput / VSAppKitHost profile 5 hooks (audioCounters, audioMode, scopeText, audioFailure, audioRingFrames, audioExtraPull, audioCaptureLimit, audioPulledPCM, audioEnginePCM), main.m --profile audio and the audio_live_refused refusal
  - phase: 18-01
    provides: src/host/macos/audio_sink.h and host_audio_sink_contract
provides:
  - tests/appkit_audio_smoke.m (probe and main controls, Phase 14 swizzles copied, engine counters, flag() JSON booleans, corrected input order)
  - tests/appkit_audio_runner.py (schema-1 appkit-audio-evidence, lint, probe gates, validate_main, controls, budget, serialization lint and record_types self-test)
  - tests/audio_reference.h and host_audio_sink_contract cases reference_helper and host_input_order
  - appkit_audio_smoke target and CTest (TIMEOUT 20, RESOURCE_LOCK vs_appkit_process, no fixture)
  - 18-BACKGROUND-PREFLIGHT.md and preflight_fresh.py (re-bound for the renewed run; reused by 18-06/18-07)
  - evidence/N-a/appkit-audio-evidence.json (renewed run, pass) and evidence/N-a/run-1-failed/ (first run, failed)
affects: [18-06, 18-07, 18-08]
actuals:
  tokens: 39497
  tasks: 3
  commits: 9
plan_head_before: 0e6930dcf40551ad3f09d474bebf3aba6b3b9078
plan_head_after: 0c23e027f82bc84ea416167314ede28d61ab8d77
tech-stack:
  added: []
  patterns: [run the host past its own tick-0 input before admitting a full 16-event schedule, explicit flag() for every JSON boolean plus a source lint, headless replica of the host pace loop against the core queue]
key-files:
  created:
    - tests/appkit_audio_smoke.m
    - tests/appkit_audio_runner.py
    - tests/audio_reference.h
    - .planning/phases/18-installed-and-host-playback-qualification/18-BACKGROUND-PREFLIGHT.md
    - .planning/phases/18-installed-and-host-playback-qualification/preflight_fresh.py
    - .planning/phases/18-installed-and-host-playback-qualification/evidence/N-a/appkit-audio-evidence.json
    - .planning/phases/18-installed-and-host-playback-qualification/evidence/N-a/run-1-failed/appkit-audio-evidence.json
  modified:
    - tests/host_audio_sink_contract.c
    - CMakeLists.txt
key-decisions:
  - "18-05: the smoke runs the host to the schedule start (its own {tick 0, buttons 0} admitted and consumed on the way) and only then admits the 16 Phase 17 events at their exact timestamps; start must be > 0"
  - "18-05: every boolean smoke record field goes through flag() (@YES/@NO); the runner self-test lints the smoke source so no boxed comparison can serialize as an integer"
  - "18-05: appkit_audio_smoke CTest TIMEOUT is 20, not the earlier planned 15, because 15 s cannot hold the 16.5 s child-deadline sum under the 18 s overall deadline; a new test's own bound, no existing bound changed"
  - "18-05: N-a passed on the one owner-approved renewed run; N-c and N-d keep their original once-only terms including the appkit_audio_smoke run inside each"
requirements-completed: [AUD-13]
metrics:
  duration: "about 45 min (14:37 base to 15:21 last commit, across the first run, the owner decision and the renewed run)"
  completed: 2026-11-25
---

# Phase 18 Plan 05: AppKit offline-render host test and N-a Summary

**This plan built a background-only AppKit offline-render host test: a probe child, a main child, controls, refusals and synthetic children. Its first native run failed on two defects in the test itself. After the test was fixed, the input order reproduced headlessly and the preflight re-bound, the one owner-approved renewed N-a run passed every gate.** In that run, policy stayed Prohibited throughout, there were 0 realtime starts and 0 live engines, all 10,240 frames met every count identity, the pulled bytes equaled the reference and the pinned Phase 17 sha256, and the engine output was exact (offset 0, 0 LSB).

## Task commits

| Task | Name | Commit | Files |
| --- | --- | --- | --- |
| 1 | Tracer: smoke binary (probe and main), shared reference helper, runner main validation | acd455b | tests/appkit_audio_smoke.m, tests/appkit_audio_runner.py, tests/audio_reference.h, tests/host_audio_sink_contract.c, CMakeLists.txt |
| 2 | Runner controls, production/refusal/synthetic children, record, CTest registration | b4bed89 | tests/appkit_audio_runner.py, CMakeLists.txt |
| 2 | Fix: synthetic child classification in the per-child summary | 6ad02f6 | tests/appkit_audio_runner.py |
| 3 | Preflight, freshness binding, first N-a (failed) and its diagnosis | 7d64fcb | 18-BACKGROUND-PREFLIGHT.md, preflight_fresh.py, evidence/N-a/ |
| 3 | Test fix: input order, JSON booleans, serialization lint, headless host-order replica | 835a535 | tests/appkit_audio_smoke.m, tests/appkit_audio_runner.py, tests/host_audio_sink_contract.c |
| 3 | Re-bound preflight for the renewed run; first record moved to run-1-failed/ | 8aab362 | 18-BACKGROUND-PREFLIGHT.md, evidence/N-a/run-1-failed/ |
| 3 | Renewed N-a record (pass) and result | 0c23e02 | 18-BACKGROUND-PREFLIGHT.md, evidence/N-a/appkit-audio-evidence.json |

There were two state and approval commits in the range. 1ba72c9 recorded the N-a blocker. 43ed3eb, the orchestrator's commit, recorded the owner approval.

## N-a runs (counted unit: one invocation of the command)

Both runs used this command, each once, background-only:

```sh
ctest --test-dir build/native -R '^appkit_audio_smoke$' --output-on-failure --no-tests=error
```

**Preflight.** It was identical before each run, and every step passed:

- `cmake --build build/native` built with 0 warnings.
- `preflight_fresh.py --check` reported fresh (16 files).
- The `-N` listing was:

  ```
  Test project <repository>/build/native
    Test #32: appkit_audio_smoke

  Total Tests: 1
  ```
- The exact-name `pgrep -x` process check was clean before and after.
- The read-only access checks found `sandbox_check` 0, graphic access, not remote, and `launchctl managername` `Background`.

**Run 1 (20:02:04Z).**

- **Result.** It failed: ctest exited 8 after 0.53 s with runner failure `audio_main_child:fail:guest_time_or_fault`. Safety held and the probe passed.
- **Cause.** The main host faulted at tick 0 with "Input admission failed". The smoke had pre-scheduled all 16 events, which fills `VS_SHARED_INPUT_CAPACITY` (16). The host's own `{tick 0, buttons 0}` then became a 17th event.
- **Latent defect.** `capture.engine_frames_equal_pulled` was serialized as integer `1`. The runner's `is True` gate would have refused it.
- **Record.** `evidence/N-a/run-1-failed/appkit-audio-evidence.json`. The diagnosis is in 18-BACKGROUND-PREFLIGHT.md.
- **Owner decision.** "Fix test, one more run" (AUTONOMY.md, 2026-11-25).

**Run 2, the renewed run (20:21:05Z to 20:21:08Z).** It passed: ctest exited 0 with `Passed 3.02 sec`, and the runner reported pass in 2.88 s. The machine's load average was about 48 from other projects. The record is `evidence/N-a/appkit-audio-evidence.json`, and the plan's Task 3 verify passed on it.

- **Safety.**
  - Policy was 2 before, after and at the end in both children, with request_returned false.
  - All nine unsafe counters were 0, and all 12 main safety samples were safe.
  - There were 3 engine inits and 3 offline enables, with 0 realtime starts, 0 getter touches before enable, 0 input-node touches, 0 off-main touches, 0 config changes and 0 live engines.
- **Probe facts** (as in run 1; recorded observations where not gates):
  - Call order: source_node, init, enable_offline, attach, mainMixerNode, connect, start_offline.
  - Renders: 343 calls over sizes {1,2,7,8,17,128,512}, all Success with exact frameLength. Frames, sample time and block frames were all 32,768, with sample time starting at 0.
  - Round trip: leading offset 0, int16 max error 0 LSB over all 65,536 values. All 343 block calls ran on the main thread.
  - Refusals: the 513-frame render was refused (status -1, error -10874), and the never-started render was refused (-80802).
  - Wall: 42.2 ms against the 1 s research expectation, of which source-node creation took 30.0 ms.
- **Main child (1.55 s).**
  - Input order: the host admitted only its own `{0,0}`. The 16 events were then admitted at tick 1,048,576 with status 0.
  - Run: 80 host callbacks reached 5,242,880 ticks, with status "Guest frame ready" and audio_failure null.
  - Frame counts: produced = enqueued = pulled = source = engine_frames = engine_sample_time = core_next_frame_id = 10,240. Overrun, underrun, NOT_READY and pending were all 0. There were 80 render calls.
  - Reference: 10,240 frames, 544 nonzero, peak 16,256, in 339 ms. The pulled bytes equal the reference, and both sha256 values equal `12e55fe4…8c997b`.
  - Engine against pulled: offset 0, max error 0 LSB (bound 1), 0 mismatched frames. `engine_frames_equal_pulled` was `true`.
- **Controls.**
  - Underrun: 16 frames, 1 event, with source 144 = pulled 128 + 16.
  - Overrun: produced 256 = enqueued 128 + overrun 128.
  - Profiles 3 and 4 showed the byte-identical Silent text in mode none, with 0 engines (3 inits before and after). Profile 5 showed the offline text.
  - The wrong-sha256 control failed `audio_digest_mismatch`, and the peak-16,255 control failed `audio_counter_identity`.
- **Other children.**
  - The production launch (`--profile audio --automation-background --close-after .2`) exited 0 in 0.33 s.
  - The three `--audio-live` refusals each exited 1 with the `virtuasaturn-appkit: audio_live_refused` line, empty stdout and no usage text (0.07, 0.02 and 0.01 s).
  - The synthetic children classified as malformed, timeout and crash (0.05, 0.50 and 0.09 s).
- **Child timings (s).** probe 0.25, main 1.55, production 0.33. The 16.5 s deadline sum is below the overall 18 s, which is below the CTest TIMEOUT of 20.

**Unobserved.**

- coreaudiod or device contact below AVFAudio. The claim stays "documented contract + ordering proof + zero realtime starts".
- The AppKit/AVFAudio parts under ASan/UBSan, until N-d.
- Foreground and interactive behaviour, which is never launched.
- The live adapter, which is refusal-only (D-06).

## Deviations from Plan

### Auto-fixed issues (owner-approved test-only fix after the failed first run)

**1. [Rule 1 - Bug] The main child's input order overflowed the core's 16-slot queue.**
- **Found during:** Task 3, N-a run 1.
- **Fix:** The host now runs to boundary 0, the schedule start, before the 16 events are admitted at their exact timestamps. The smoke records `input_admission` and `host_events` and requires start > 0.
- **Headless reproduction:** `host_audio_sink_contract` case `host_input_order` mirrors `reloadImage`/`pace:`: uneven chunks 997/4096/211/17, a drain after every advance, pulls of at most 512 frames and the refreshFrame predicate.
  - The old order is refused at tick 0 with VS_LIMIT_EXCEEDED.
  - The corrected order runs 80 callbacks, 73 of them with a guest frame. Its streams are byte-equal to the reference.
  - A scratch mutation that pre-schedules in the corrected path fails the case. The case passes under ASan/UBSan.
- **Files:** tests/appkit_audio_smoke.m, tests/host_audio_sink_contract.c.
- **Commit:** 835a535.

**2. [Rule 1 - Bug] A boxed C comparison serialized as an integer.**
- **Found during:** Task 3, N-a run 1 diagnosis.
- **Fix:** All 14 boolean record fields now use `flag()` (`@YES`/`@NO`), including `engine_frames_equal_pulled` and `has_responder`. The runner self-test adds a smoke serialization lint and `record_types` on the synthetic records. The lint rejects boxed comparisons, non-flag boolean keys and flag use on other keys, and it rejects the pre-fix smoke source. The synthetic `sample_rate` is now an integer, as the real record shows. Five serialization mutations and three type mutations are rejected.
- **Files:** tests/appkit_audio_smoke.m, tests/appkit_audio_runner.py.
- **Commit:** 835a535.

**3. [Rule 2 - Missing check] The host's refreshFrame predicate could only fail natively.** It is now mirrored headless in `host_input_order`: each callback must get either no frame or a 320 x 224 frame with stride 640 and a nonzero id.

**Other children.** No further latent defect was found on a careful read of the main child's later stages, the production launch, the refusals and the synthetic children. The run-1 record's real probe, control, scope and reference sections pass `validate_main` when combined with passing stream fields.

### Recorded plan adjustments

- **CTest TIMEOUT.** It is 20 rather than the earlier planned 15, because 15 s cannot hold the 16.5 s child-deadline sum. This is a new test's own bound; no existing bound changed.
- **Evidence path.** The first-run record moved unchanged to `evidence/N-a/run-1-failed/`. The renewed record takes the plan's `evidence/N-a/` path.

## Verification (headless, before the renewed run)

- **`host_audio_sink_contract`.**
  - `build/audio-headless`: 12 ok and PASS.
  - `build/audio-headless-san`: PASS with 0 sanitizer lines, in 3.2 to 6.1 s at load average 38 to 48.
- **Full HX selection in `build/audio-headless`.** `-N` listed 32 tests, with no installed, appkit or original_game_contract test; 32 of 32 passed.
- **AppKit-ON compile.** `appkit_audio_smoke` and `virtuasaturn-appkit` compiled in `build/native` and `build/sanitize` with 0 warnings.
- **Runner.** `py_compile` passed, and the runner self-test printed `appkit audio runner self-test passed`.
- **Protected paths.** `git diff --quiet 60c80f8 -- src/core.c src/scsp.c src/scsp.h include scripts/check.py tests/appkit_background_smoke.m tests/appkit_host_runner.py tests/appkit_host_integration.m tests/fixtures .planning/REQUIREMENTS.md` returned 0. Nothing under `src/` or `include/` changed in this continuation.

## Notes for later plans

- **18-07.** Run `appkit_audio_smoke` once inside N-c and once inside N-d under the original terms. Bind `preflight_fresh.py` again before those runs.
- **18-07.** The sanitized `host_audio_sink_contract` grew by one full-schedule replica run. It took 3.2 to 6.1 s at load average 38 to 48 against its TIMEOUT of 10. 18-04 measured 0.91 s before this change on an idle machine.

- **REQUIREMENTS.md.** It was not edited, by this continuation's constraint. AUD-13's checkbox and traceability are left for the phase closeout.

## Known Stubs

None.

## Self-Check: PASSED

- All files listed under key-files exist.
- All commits are ancestors of HEAD: acd455b, b4bed89, 6ad02f6, 7d64fcb, 835a535, 8aab362 and 0c23e02.
- The record passes the Task 3 verify, with no absolute paths.
- The preflight binding is fresh.
