---
phase: 18-installed-and-host-playback-qualification
plan: 04
subsystem: appkit-host-audio
status: complete
tags: [audio, appkit, avfaudio, offline-render, manual-rendering, scope-text, live-refusal, installed-copy, copy-cap, compile-only, aud-13, aud-12]
requires:
  - phase: 18-01
    provides: src/host/macos/audio_sink.h (vs_host_audio_advance, vs_host_audio_pull_f32, vs_host_audio_s16_from_f32, vs_host_scope_text, capture, counters)
  - phase: 18-03
    provides: tests/installed/audio_consumer.c size (26,084 B) for the cap projection
provides:
  - VSAudioOutput in src/host/macos/appkit_host.m (offline engine in the fixed order, live adapter, render pass, captures, reload/close ordering)
  - VSAppKitHost profile 5 and hooks audioCounters, audioMode, scopeText, audioFailure, audioRingFrames, audioExtraPull, audioCaptureLimit, audioPulledPCM, audioEnginePCM, audioLive
  - main.m --profile audio, --audio-live and the audio_live_refused refusal
  - AVFAudio PUBLIC on virtuasaturn-appkit-host in both CMake projects
  - installed_consumer.inventory_report, audio_sink.h in COPY_MANIFEST, TOTAL_CAP 262144
affects: [18-05, 18-06, 18-07]
tech-stack:
  added: [AVFAudio (system framework)]
  patterns: [C-only source-node block over the SPSC sink, fixed manual-mode setup order pinned by a source-order gate, reader-only over-cap measurement before a cap change]
key-files:
  created: []
  modified:
    - src/host/macos/appkit_host.h
    - src/host/macos/appkit_host.m
    - src/host/macos/main.m
    - CMakeLists.txt
    - tests/installed/CMakeLists.txt
    - tests/installed_consumer.py
    - tests/installed_copy_contract.py
    - tests/qualification_evidence_contract.py
key-decisions:
  - "18-04: TOTAL_CAP = 262144 (4 x FILE_CAP 65,536) on the measured payload of 229,097 B against the old 196,608. The growth is audio_sink.h 17,265 B, appkit_host.m +15,097 B, appkit_host.h +1,555 B, main.m +624 B and the copied CMakeLists +85 B"
  - "18-04: the host exposes a readonly audioFailure with fixed details (audio_setup_refused, audio_engine_unavailable, audio_render_failed, audio_drain_stalled) so the 18-05 smoke can map host failures without parsing status text"
  - "18-04: out-of-range hooks (ring outside 8..4096, capture above 65,536 B) refuse open/reload instead of clamping; profiles 3/4 refuse audioLive, like main.m"
requirements-completed: [AUD-13, AUD-12]
coverage:
  - id: D1
    description: "Profile 5 through the host: one offline AVAudioEngine in the fixed order, a drain after every advance, one render pass per pace callback, and counters. Compiles with -Werror in build/native and build/sanitize; nothing launched"
    requirement: "AUD-13"
    verification:
      - kind: build
        ref: "cmake --build build/native and build/sanitize --target virtuasaturn-appkit appkit_background_smoke appkit_host_integration"
        status: pass
      - kind: static
        ref: "Task 1 order gate (order True; three in-memory mutations rejected) and comment-stripped inputNode count 0"
        status: pass
    human_judgment: false
  - id: D2
    description: "Scope text per profile, frame-id rule, lifecycle ordering, smoke hooks, owner-only live adapter and the --audio-live refusal placed after the loop and before the image read and NSApplication"
    requirement: "AUD-13"
    verification:
      - kind: static
        ref: "Task 2 refusal-order gate (refusal_order True) and acceptance greps"
        status: pass
    human_judgment: false
  - id: D3
    description: "Installed copy closure: audio_sink.h copied, AVFAudio linked and asserted, over-cap payload reportable, cap raised by measured need, tests derive the cap"
    requirement: "AUD-12"
    verification:
      - kind: integration
        ref: "inventory_report over-cap control (TOTAL_CAP 1 -> copy_total_size 229097); --inventory-only pass 229097 <= 262144"
        status: pass
      - kind: integration
        ref: "ctest --test-dir build/audio-headless --fixture-exclude-any '.*' -E '^(installed_.*|original_game_contract|appkit_.*)$' (32/32)"
        status: pass
    human_judgment: false
duration: "about 10 min (19:26Z to 19:36Z)"
completed: 2026-11-25
actuals:
  tokens: 9327
  tasks: 3
  commits: 3
commits: 3
plan_head_before: 38479894437ea0a28e491c3739c16f2ae19a28f0
plan_head_after: 61aa42b12cb2fff2607fc5269ae02659c2197da7
---

# Phase 18 Plan 04: Host profile-5 wiring and installed copy closure Summary

**VSAppKitHost now accepts profile 5 and owns one `VSAudioOutput`. Its offline AVAudioEngine is set up in a fixed order: init, manual offline enable (float32, 44,100 Hz label, 2 channels, at most 512 frames), attach the source node, connect it to the main mixer, start. Any error fails closed with `audio_engine_unavailable`; there is no silent fallback. `pace:` drains after every advance through `vs_host_audio_advance`, so VS_NOT_READY after the retry becomes "Audio drain stalled". After the chunk loop it renders every pending frame in requests of at most 512, each required to return Success with frameLength equal to the request. Label 5 comes from `vs_host_scope_text`, and `--audio-live` is refused with a single `virtuasaturn-appkit: audio_live_refused` line. The installed copy now includes `audio_sink.h`, links AVFAudio, and has an aggregate cap of 262,144, raised on a measured payload of 229,097 bytes.**

This plan only compiled code. No AppKit or native binary, installed_* test, check.sh or check.py ran, and ctest ran only on the AppKit-OFF headless tree.

## Task commits

| Task | Name | Commit | Files |
|------|------|--------|-------|
| 1 | Tracer: profile 5 through the host, one offline engine, drain-in-pace and render-after-pace; compile-only AppKit-ON | 1531cba | src/host/macos/appkit_host.h, src/host/macos/appkit_host.m, src/host/macos/main.m, CMakeLists.txt |
| 2 | Scope text, frame-id rule, lifecycle ordering, smoke hooks, live adapter and the --audio-live refusal; compile-only native and sanitizer | 135b0e1 | src/host/macos/appkit_host.h, src/host/macos/appkit_host.m, src/host/macos/main.m |
| 3 | Installed copy closure and measured aggregate cap | 61aa42b | tests/installed_consumer.py, tests/installed/CMakeLists.txt, tests/installed_copy_contract.py, tests/qualification_evidence_contract.py |

## Host contract for 18-05

- **Hooks:** `audioCounters` returns the 13 planned keys, and an empty dictionary for profiles 3/4. After `close` it returns the last snapshot.
- **Engine sample time:** `engine_sample_time` is the raw `manualRenderingSampleTime` on the first start. After a reload it is measured from the restarted engine's base.
- **`audioMode`:** one of `none`, `offline`, `live` or `live_failed`.
- **`scopeText`:** the current string of label 5, or nil before a view exists.
- **`audioFailure`:** nil, or one of four fixed details.
- **Ring size and capture limit:** `audioRingFrames` and `audioCaptureLimit` apply at the next open or reload.
- **Extra pull:** `audioExtraPull` is read on every render pass.
- **Captures:** `audioPulledPCM` holds the sink's pulled frames. `audioEnginePCM` holds each render's output re-quantized with `vs_host_audio_s16_from_f32`, appended on the main thread. Both are interleaved native int16 and stop at the limit.
- **Ordering:**
  - `fail:` stops the engine.
  - `reloadImage` stops the engine, then resets the sink (or rebuilds it for a new ring size), clears the captures and the engine counters, reloads, and resumes.
  - `close` stops the engine, detaches and releases it, frees the capture, ring and scratch, and only then destroys the instance.
- **Source block:** it captures only the C sink pointer and calls `VSAudioSourceRender`, which is C only. A buffer list that is not two planar float buffers of frameCount samples is zero-filled and refused, so the render that asked for it fails.
- **Live path:** live mode uses a separate engine that is not in manual mode, and the render pass is skipped. If it fails to start, the host falls back to the offline engine and shows the live-failed text. `openBackground` refuses `audioLive`. The live path never ran.

## Measurements

- **Copy payload (reader-only `--inventory-only`, build/audio-headless):** 229,097 bytes over 18 inputs, against the old cap of 196,608. The over-cap report showed `copy_total_size` with that actual before the raise.
  - Additions since 194,471: audio_sink.h 17,265 B (new), appkit_host.m 17,952 to 33,049 B (+15,097), appkit_host.h 1,741 to 3,296 B (+1,555), main.m 3,011 to 3,635 B (+624) and the copied CMakeLists.txt 2,751 to 2,836 B (+85).
  - The re-measurement after the raise passed: 229,097 is at most 262,144.
- **Boundary at the new cap (scratch replica of the edited test body):** 4 names x 65,536 B equals 262,144 exactly, and cap-1 is refused with `copy_total_size`.
- **Builds:** native 3.4 s for configure plus three targets on an existing tree. Sanitizer configure plus build took about 6 s in total.
  - Flags were `-std=c17 -Wall -Wextra -Wpedantic -Werror -fobjc-arc`, plus ASan/UBSan in build/sanitize.
  - link.txt has `-framework AppKit -framework AVFAudio`.
- **HX wave gate:** `-N` listed 32 tests, with 0 installed_*, original_game_contract or appkit_* names. All 32 passed in 9.89 s at load average about 6.5-7.
- **Sanitizer sink contract:** build/audio-headless-san `host_audio_sink_contract --fixture` exited 0 with 10 `ok` lines and PASS. It took real 0.91 s, with 0 sanitizer lines.

## Deviations from Plan

1. **[Discretion, additive] `audioFailure` property.** A readonly member with fixed details. 18-05's smoke can map host failures to its own details (`audio_engine_unavailable`, `audio_render_failed`, `audio_drain_stalled`) without parsing the status line.
2. **[Clarification] Format object before the engine.** `startOfflineEngine` creates the AVAudioFormat value object before `[[AVAudioEngine alloc] init]`, and nothing runs between init and enable. The manual-rendering format is read back after start. The order gate passes, and it rejected in-memory mutations that put the mixer access, the output-node access or the start before enable.
3. **[Rule 2] Render-path validation.** The source block refuses malformed buffer lists (see the host contract above). After start, the engine's rendering format must be float32, 2 channels, deinterleaved and 44,100 Hz, or the start fails closed.
4. **[Discretion] Refusal instead of clamping.** Out-of-range ring or capture hooks refuse open/reload with `audio_setup_refused`. Profiles 3/4 `open` with `audioLive` set returns NO. The pulled capture reads as empty while a live engine is running, because the device thread may still be writing it.
5. **[Discretion, superset] `inventory_report` failure record.** It also carries `inputs`, the per-file sizes the I4 contingency asks to record, and `--inventory-only` exits 1 on that record. `inventory()` still fails closed with `copy_total_size`.
6. **[Stricter] Boundary test.** It now also asserts `TOTAL_CAP % FILE_CAP == 0`, so the derived name count lands exactly on the cap.
7. **[Placement] Refusal before the usage check.** The `--audio-live` refusal comes immediately after the argument loop, before the `--image` usage check as well as before the image read and NSApplication. A refused invocation therefore never prints the usage text.
8. **[Plan fact] py_compile and `__pycache__`.** `python3 -I -B -m py_compile` wrote tests/__pycache__ (py_compile ignores -B, contrary to the verify note). It was removed before the Task 3 commit, and no `__pycache__` remains.
9. **[Coverage note] Boundary test run.** `installed_copy_contract` is outside the HX selection (installed_ prefix, installed_route fixture). Its edited boundary body ran as a scratch replica, because the module imports scripts/check.py. That test's CTest run belongs to the installed stage.

**Total deviations:** 9. No assertion was weakened, FILE_CAP is unchanged, and the Phase 14 smoke, runner and integration sources are byte-identical to 60c80f8.

## Notes for later plans

- **18-06 cap headroom [I, measured inputs].** Current payload 229,097 + tests/installed/audio_consumer.c 26,084 + the audio image 9,024 = 264,205 bytes. That is 2,061 over 262,144, before the copied CMakeLists gains the installed_audio_consumer target. 18-06's re-measurement will therefore reach the over-cap owner stop unless a copied input shrinks. The owner can approve a larger cap with that measured reason, or a copied input (for example appkit_host.m comments or the consumer tables) can shrink without removing a check.
- **Unobserved here.** The copied AVFAudio link, any engine construction and the refusal's runtime behavior are first observed by 18-05's smoke and the installed stage.

## Known Stubs

None.

## Self-Check: PASSED

- All eight modified files exist. Commits 1531cba, 135b0e1 and 61aa42b are ancestors of HEAD, and `git rev-list --count 3847989..HEAD` printed 3 before this docs commit.
- **Task 1:** the verify printed `order True` and `inputNode_code_refs 0`, and the tracer re-run also passed. Acceptance printed 3, 5, 2, 0 for the code-reference count and 0 for the Phase 14 diff.
- **Task 2:** the verify printed `refusal_order True` and both trees built. Acceptance printed 2, 1, 0, 1, 1, 1.
- **Task 3:** the verify chain passed (overcap_report `copy_total_size` 229097; `229097 262144 True`; py_compile; HX 32/32). Acceptance printed 1, 1, 0, 0, 1, 1.
- **Plan verification:** `git diff --quiet 60c80f8 -- src/core.c src/scsp.c src/scsp.h include scripts/check.py tests/appkit_background_smoke.m tests/appkit_host_runner.py tests/fixtures .planning/REQUIREMENTS.md` exited 0. The diff contains no private path and there is no `__pycache__`.
