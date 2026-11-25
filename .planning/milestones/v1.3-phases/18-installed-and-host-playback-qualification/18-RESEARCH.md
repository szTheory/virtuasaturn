# Phase 18: Installed and host playback qualification - Research

**Researched:** 2026-11-25
**Domain:** macOS AppKit host + AVAudioEngine offline manual rendering; C17 installed consumer; CTest/check.py budget
**Confidence:** MEDIUM (repo inventory HIGH; Apple headers/docs HIGH for contract text; behavior on this host unobserved until the Wave 0 probe)
Tags: `[VERIFIED: path:lines]` = file opened with Read this session, values quoted; `[CITED: url]` = Apple doc page (GSD seam rates the web providers LOW; contract text is cross-read in the local SDK header, which is the primary); `[ASSUMED]`/`[U]` = unobserved, listed in the Assumptions Log. No native, AppKit or installed_* code was run for this research.

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions
**Host playback path (AUD-13)**
- The sink logic is a header-only pure-C src/host/macos/audio_sink.h (unit-testable headless, installed-copy pinned compile set unchanged) plus a small VSAudioOutput Objective-C class inside appkit_host.m; the host drains after every advance (at most 8 frames each, sized from vs_audio_profile_get), retries once on VS_NOT_READY after draining, then fails — **Reversibility:** costly — host contract and counters.
- Offline path: AVAudioEngine manual offline rendering driven synchronously from the main thread after each drain, never started in realtime mode in automation; if the Wave 0 probe shows it unusable or it touches audio hardware, fall back to a pure-C render with the same counters and record the disposition — **Reversibility:** costly — AUD-13 observation path.
- Counters: produced, enqueued, overrun, core NOT_READY, pulled, underrun, engine frames; identities produced == enqueued + overrun and engine_frames == produced, zero overrun/underrun in the offline smoke, asserted non-tautologically against a test-owned reference profile-5 instance on a different partition (identical byte digest), with forced-underrun and tiny-ring controls proving the counters move — **Reversibility:** costly.
- Rate: present a nominal 44100 Hz playback label with no resampling in project code (the Phase 17 WAV convention), claiming no pitch or real-time relation; at the default pace the host produces about 7680 frames/s so live playback underruns by design and the status text says unpaced best-effort — **Reversibility:** costly — user-visible text.
- Status text: profiles 3/4 strings stay byte-identical (layoutOK pins them); profile 5 gets its own strings with no "silent"; exact strings come from the research file — **Reversibility:** costly — user-visible, pinned.
- Live playback: a minimal live adapter behind the `--audio-live` flag only (no env var), refused together with `--automation-background`, off by default, never exercised by automation, recorded as unobserved — **Reversibility:** reversible — optional path (the requirement says owner-optional live playback; a code path is kept so the claim is true but it carries no qualification claim).
- Observation: a separate new test emits an `appkit-audio` schema-1 JSON record through tests/appkit_audio_runner.py; the existing schema-3 profile==4 record and validators are untouched; reuses the Prohibited-policy swizzles and counters from appkit_background_smoke.m and adds live_engine_constructed==0 and realtime_starts==0; target under 3 s — **Reversibility:** reversible — test.

**Installed consumer and canonical check (AUD-12, AUD-14)**
- One new compact C17 program tests/installed/audio_consumer.c (core.h only, embedded literals) checks literal profile-5 metadata, the four refusals, floor(ticks/512) on regular vs irregular partitions, and the fork image once on the Phase 17 schedule with literal collect/win/replay frames (onset-relative rule, 544 nonzero frames, peak 16,256); installed partition invariance is a prefix only (full-schedule invariance stays with original_audio_game_contract; owner-visible tradeoff) — **Reversibility:** costly — installed contract.
- Reuse the existing install/relocate/configure/build, run() and copy-admission controls with no duplicate setup; the consumer's PCM hash is compared to Phase 17's audio-digest.json pcm_sha256 (ctest DEPENDS, pinned-literal fallback) plus an offline drift control comparing the C literals to expected-vectors.json and manifest onsets — **Reversibility:** reversible — wiring.
- The copy aggregate cap (194,471 of 196,608 bytes used) must rise to fit about 21-25 KB of new test data/sources; this is the one unavoidable bound change and is recorded with its measured reason in the evidence/qualification text — **Reversibility:** reversible — a constant.
- Budget order: measure headless serial vs `ctest -j` first without running a pre-consolidation canonical check to failure (an overall_deadline kill during the AppKit wrapper is the Phase 10-14 failure shape); consolidate (ctest -j 3/4 with RESOURCE_LOCKs on tests that strictly walk build/, cost-record fix; micro-levers: shorter irregular prefix, no graphics Debug twin if measured safe); then add the audio installed consumer; then exactly one native and one sanitizer canonical run; if the sanitizer wall still exceeds 58 s do NOT raise the bound: record AUD-14 as unmet and ask the owner — **Reversibility:** costly — canonical check semantics.

**Decided autonomously**
- [Verification] "New test names" -> validator-only REQUIRED name installed_audio_contract plus the appkit audio host test name; check.py REQUIRED/files edits in the last plan only
- [Scope] "UI-SPEC" -> skip (status text only; strings pinned in tests)
- [Safety] "Native run discipline" -> preflight Prohibited-policy postconditions and evidence capture before each native run, run each native stage at most once plus one bounded diagnosis, background only, never take focus
- [Research] "Apple API facts" -> phase research verifies AVAudioEngine manual rendering facts against Apple documentation and runs the bounded Wave 0 probe plan (U1 hardware touch, U2 int16 round-trip exactness)

### Claude's Discretion
File names, JSON field names, exact ring size within the FIFO bounds, probe design.

### Deferred Ideas (OUT OF SCOPE)
Non-macOS audio hosts, pacing to a real device clock, resampling, TL bits 0-3 weights, 68000/driver audio, release/publication.
</user_constraints>

<phase_requirements>
## Phase Requirements
| ID | Description | Research Support |
|----|-------------|------------------|
| AUD-12 | One installed/relocated public consumer reproduces stream + game-audio expectations against the packaged core | Consumer design B6, installed extension list B5, cap B5, digest tie |
| AUD-13 | AppKit host drains FIFO to a playback path; offline render, no speaker/focus; rendered == produced; under/overrun counted; live owner-optional | Apple facts A, sink/host inventory B1-B4, probe C |
| AUD-14 | Native + sanitizer canonical checks pass in unchanged limits; stage costs/dispositions retained; unobserved list stated | `-j` design B7, order of work B8, validation map |
</phase_requirements>

## Summary
Apple's header contract supports the CONTEXT design: a manual-offline `AVAudioEngine` is "not connected to an audio device", driven by `renderOffline:toBuffer:error:`, and an `AVAudioSourceNode` can feed it. The one hardware-touch risk Apple documents is call order (enable manual mode before touching `mainMixerNode`/`inputNode`/`outputNode`), which is observable by swizzling those getters. Whether `[[AVAudioEngine alloc] init]` itself contacts coreaudiod is not documented and cannot be observed in-process; the claim stays "documented contract + ordering proof + no realtime start", never "no device contact". int16 -> float32 -> int16 is mathematically exact for every int16 under a /32768 scale, so the host converts in its own render block and the engine only moves float32; Apple's own int16 conversion constants are unspecified and stay informational.

The repo inventory shows four things CONTEXT did not know: the `layoutOK` string pins never execute (quarantined `main`), the copy cap must reach about 262,144 (not "21-25 KB" of headroom) and an existing boundary test equals the cap exactly, `ctest -j` has a second hazard (the SH-2 tracer test rewrites a fixture directory other tests read), and `DEPENDS` belongs on the validator, not on `installed_consumer`.

**Primary recommendation:** AVAudioEngine offline stays the qualified path, gated by one bounded probe with written pass criteria; the pure-C render lives in `audio_sink.h` regardless and is a design-time fallback (never a runtime one). Do host + installed work headless-first, consolidate with `ctest -j3` plus two lock groups, then run each native stage exactly once under a source-bound preflight.

## Architectural Responsibility Map
| Capability | Primary Tier | Secondary | Rationale |
|---|---|---|---|
| Drain FIFO, counters, ring, scope text table | Host (pure-C header) | Core API | Core stays host-clock-free; header is headless-testable and portable |
| Offline engine render, live adapter, status label | Host (ObjC, appkit_host.m) | System AVFAudio | Only macOS framework use; confined to one class |
| Profile-5 stream/game expectations through installed package | Packaged core + C17 consumer | Python harness | Public header only; harness owns hashing, controls, identity |
| Canonical acceptance, budget, evidence | check.py / CTest | installed_consumer.py | One closed REQUIRED set; bounds unchanged |

## Standard Stack
| Item | Version | Purpose | Note |
|---|---|---|---|
| AVFAudio.framework | macOS SDK 26.5 (host 26.6.2); `AVAudioSourceNode` needs macOS 10.15, engine manual mode 10.13 | Offline manual rendering | System framework only (ROADMAP constraint); `find_library(AVFAudio REQUIRED)` like AppKit |
| `<stdatomic.h>` C11, CommonCrypto `CC_SHA256` (libSystem) | n/a | SPSC ring atomics; optional digest in the smoke | no registry package |
| CMake 4.4.3 / CTest, Python 3.14.4 stdlib, AppleClang 21 | [VERIFIED: tool versions run this session] | build/test | existing |
**Package Legitimacy Audit:** no registry packages are installed (system frameworks, stdlib only); `package-legitimacy` not applicable. Alternatives rejected: a third-party audio lib or resampler (Deferred Ideas; small-dependency policy).

## Apple API facts (A)
| # | Fact | Evidence |
|---|---|---|
| A1 | `enableManualRenderingMode:format:maximumFrameCount:error:` needs a stopped engine; format "must be a PCM format and match the format of the buffer"; max frames = most the engine is asked for in one render call | [VERIFIED: AVAudioEngine.h:551-553, 540-542] [CITED: developer.apple.com/documentation/avfaudio/avaudioengine/enablemanualrenderingmode(_:format:maximumframecount:)] |
| A2 | Hardware-order rule, quoted: "It is advised to enable manual rendering mode soon after the engine is created, and before accessing any of mainMixerNode, inputNode or outputNode of the engine. Otherwise ... could have the unintended side-effect of configuring the hardware for device-rendering mode." | [VERIFIED: AVAudioEngine.h:555-559] |
| A3 | Manual mode is "not connected to an audio device and rendering in response to requests from the client"; offline: "the engine's input and output nodes are disconnected from the audio hardware" | [VERIFIED: AVAudioEngine.h:85-87] [CITED: developer.apple.com/documentation/avfaudio/performing-offline-audio-processing] |
| A4 | `renderOffline:toBuffer:error:` requires offline mode AND a started engine; buffer format must equal render format, capacity >= frames; Success = "All of the requested data was returned"; on exit `frameLength` = frames rendered regardless of status; timeline `manualRenderingSampleTime` starts at 0 in render-format units; errors -80800 InvalidMode, -80801 Initialized, -80802 NotRunning | [VERIFIED: AVAudioEngine.h:46-49, 60-61, 602-617, 678-686] |
| A5 | `startAndReturnError:` in manual mode "prepares the engine to render when requested by the client"; AVAudioSession activation applies only to session platforms (not macOS) | [VERIFIED: AVAudioEngine.h:348-350] |
| A6 | `AVAudioSourceNode` block "can be called on realtime or non-realtime threads depending on the engine's operating mode" - client must be thread-safe; `initWithFormat:` supports Linear PCM conversion "(sample rate, bit depth, interleaving)"; output buffers must be valid and sized to frameCount; in manual mode "source nodes can supply the input data" and the offline article lists `AVAudioSourceNode` under "Custom and offline rendering" | [VERIFIED: AVAudioSourceNode.h:28-36, 62-63, 86-87] [CITED: developer.apple.com/documentation/avfaudio/avaudioengine/enablemanualrenderingmode(_:format:maximumframecount:)] |
| A7 | Permission: only `inputNode` use implies microphone ("mic-in-use indicator"); output-only manual rendering never touches it. TCC behavior of an unbundled executable for output is undocumented | [VERIFIED: AVAudioEngine.h:465-466]; TCC part [ASSUMED] |
| A8 | Standard format = "deinterleaved float"; `AVAudioPCMFormatInt16` exists; Apple's int16 conversion scale/rounding is not specified | [VERIFIED: AVAudioFormat.h:21-26, 79-80] |
| A9 | int16 -> f32 (v/32768) -> int16 (x32768) is exact for all 65,536 values; Phase 17 cue values are within +-16,256 | [VERIFIED: python3 check run this session: 0 failures; value set from expected-vectors.json] |
| A10 | "Engine frames == produced frames" is provable with three independent counters: sum of `frameLength` over Success renders, `engine.manualRenderingSampleTime`, and the source block's summed `frameCount`; all must equal the core's `first_frame_id+frames` | design [I]; A4 gives the first two |
| A11 | Community report of leading silence in offline renders when using `AVAudioPlayerNode` (multiple of the max frame count); no Apple answer. A source node is pulled synchronously, but leading-offset must be measured | [CITED: developer.apple.com/forums/thread/111249] |
| A12 | Unobservable/unknown: coreaudiod contact at init, mixer bit-exactness at unity, render-block thread in offline mode, sanitizer interaction, engine create/render cost | probe C; Assumptions A1-A6 |

**Pure-C as primary? Recommendation: no.** Keep AVAudioEngine offline as the qualified path because (a) it is the only exercise of the macOS framework the milestone allows, (b) the live adapter reuses the same source node and sink so the offline run qualifies the shared render block, (c) cost is small. Pure-C render (`vs_host_audio_render_c` in `audio_sink.h`) is built anyway for the headless contract and is the fallback if any probe gate in section C fails. Fallback is decided at design time and recorded; the automation never falls back at runtime (a missing engine is `audio_engine_unavailable`, a failure).

## Architecture Patterns
```
pace: timer (main thread) -> vs_instance_advance(<=4096 ticks) -[NOT_READY: drain once, retry once, else fail "Audio drain stalled"]
   -> vs_host_audio_drain: vs_instance_audio_read (<=8 frames) -> SPSC ring (counters: produced/enqueued/overrun)
   -> end of callback: VSAudioOutput render loop: min(pending,512) -> renderOffline into AVAudioPCMBuffer
        source-node block (C only): ring -> float32 (v/32768) ; shortfall zero-filled + underrun counted
   -> engine_frames += frameLength ; refreshFrame ; status label from vs_host_scope_text(profile, mode)
live (--audio-live only): same ring/source node, engine NOT in manual mode, device-driven pull
```
Layout: `src/host/macos/audio_sink.h` (ring, counters, drain/advance, `vs_host_audio_pull`, `vs_host_audio_render_c`, `vs_host_scope_text` table incl. the profile 3/4 string byte-pinned); `appkit_host.m` (VSAudioOutput, per-profile label, drain-in-pace); `tests/host_audio_sink_contract.c`; `tests/appkit_audio_smoke.m` + `tests/appkit_audio_runner.py`; `tests/installed/audio_consumer.c`.
Patterns: drain after EVERY advance into a stack buffer of `read_frames_per_call` (256) frames from `vs_audio_profile_get`; render once per pace callback (<=128 frames at 65536 ticks) looping <=512; ring 512 frames (= 2x core FIFO) so the offline smoke has zero overrun, tiny-ring control uses 64. Engine setup order is fixed: init -> enable manual offline (float32 standard format, 44100 Hz, 2 ch, max 512) -> attach source node -> connect to `mainMixerNode` -> start; never read `inputNode`. Block captures only a C pointer; stop and release the engine before freeing the ring; reset the ring only while the engine is stopped.
Anti-patterns: ObjC messaging/allocation/locks in the render block; env var for live; editing `appkit_background_smoke.m` or adding a shared swizzle header (it is in COPY_MANIFEST; copy the ~70 lines into the new smoke instead); any engine started in realtime mode in automation.

## Implementation inventory (B)
**B1 Host edits.** `appkit_host.m`: init guard lines 136-138 (`profile!=VS_PROFILE_DIRECT_LOAD && profile!=VS_PROFILE_DIRECT_LOAD_GRAPHICS` rejects 5; add `VS_PROFILE_DIRECT_LOAD_AUDIO`); `copyRawFrame` frame-id rule lines 296-297 (profile 5 follows the profile-4 `frame_id==0` rule, "profiles 4 and 5 increment it once after a complete charged composition", core.h:397-401); `pace:` advance at line 275 (`!=VS_OK` -> fail today: handle NOT_READY first); `prepareView` strings 178-181 (index 5 by profile/mode; add a `setScope:` helper beside `setStatus:` lines 215-219); `reloadImage` 238-251 and `close` 326-333 (reset sink/engine, engine stopped first); `fail:` 231-237 (stop engine). `appkit_host.h`: add only new properties/methods (existing initializers are used by the pinned smoke): `audioLive`, `audioRingFrames`, `audioExtraPull` (automation control), `audioCounters` (NSDictionary), `audioCaptureLimit` + `audioCapturedPCM`. `main.m`: `--profile audio` (line 17-21), `--audio-live`, usage line 27; refusal must be evaluated AFTER the loop because `--close-after` sets `background=YES` (line 23): `live && (profile!=audio || background)` -> `return 1` before `NSApplication` exists.
**B2 Strings** (none contains "silent"; profiles 3/4 keep `Silent, direct-loaded guest; firmware and CD boot are outside this route.`):
- offline (default and all automation): `Direct-loaded guest with synthetic-timing audio, rendered offline; no speaker output. Firmware and CD boot are outside this route.`
- live active: `Direct-loaded guest with synthetic-timing audio, played unpaced and best effort through the default output device (unqualified); underruns are expected. Firmware and CD boot are outside this route.`
- live requested, start failed: `Audio output unavailable; rendering offline with no speaker output. Firmware and CD boot are outside this route.`
Status label (index 6) strings stay `Waiting for guest frame` / `Guest frame ready`; 8 subviews. `layoutOK` pins (appkit_host_integration.m:21-26) never run: `main` returns the "legacy_focus_diagnostics_quarantined" failure (lines 445-453). So the new smoke must assert the profile 3/4 index-5 string at runtime (open a profile-4 and profile-3 host at stopAtTick 0) and zero engines created; the C table test pins the same bytes headless.
**B3 Smoke shape.** `appkit_audio_smoke.m` = copy of the swizzles/counters in appkit_background_smoke.m:6-66 plus: swizzled `-[AVAudioEngine startAndReturnError:]` (count starts when `!isInManualRenderingMode`, refuse), `-[AVAudioEngine init]`, `enableManualRenderingMode:...` (record mode), and the `mainMixerNode`/`outputNode`/`inputNode` getters (`touched_before_enable`). Run: `alarm(8)`; policy `{1.0/1000,1,NO}`; pre-schedule the 16 Phase 17 events with `vs_instance_schedule_input` (start 1,048,576, step 262,144, end 5,242,880, buttons from expected-vectors.json:17); step with per-boundary `through()` (do not copy the 2 s whole-run deadline; sanitized core is about 0.2 s per 1M ticks); host uneven chunks YES; capture <=65,536 B; reference instance (profile 5, 4096 regular, one drain per advance) must be byte-equal (40,960 B) with `frames==10240`, `nonzero_frames==544`, `peak==16256` (audio-digest.json:229,235,237, generated by `original_audio_game_contract`). Gates: produced==enqueued+overrun, enqueued==pulled+pending(0), produced==pulled, overrun==underrun==core_not_ready==0, engine_frames==engine_sample_time==source_frames==produced==10240, engine output re-quantized == pulled (exact if probe C says exact, else within the recorded bound), `live_engine_constructed==0`, `realtime_starts==0`, `touched_before_enable==0`, policy Prohibited before and after, nine safety counters 0. Controls (in-process, same record): `audioExtraPull=16` -> underrun moves, `audioRingFrames=64` -> overrun moves, wrong-digest and wrong-peak negative expectations fail with distinct `detail` (`audio_digest_mismatch`, `audio_counter_identity`). Runner `appkit_audio_runner.py` (schema 1, component `appkit-audio-evidence`, uses `interaction_record.collect/bounded_read`, deadline 9 s): success run, production launch `virtuasaturn-appkit --image F --profile audio --automation-background --close-after .2` (exit 0), refusals `--audio-live --automation-background` and `--audio-live` without `--profile audio` (exit 1, no engine), synthetic malformed/timeout/crash classification controls. Output `build/<mode>/appkit-audio-evidence.json`; `check.py` unlinks it at start (lines 104-107 pattern) and records `report["appkit_audio"]`.
**B4 CMake.** Root `CMakeLists.txt`: inside the AppKit block (69-87) `find_library(VS_AVFAUDIO_FRAMEWORK AVFAudio REQUIRED)` + link PUBLIC on `virtuasaturn-appkit-host`; `appkit_audio_smoke` target (ARC) beside lines 80-82; `add_executable(host_audio_sink_contract tests/host_audio_sink_contract.c)` outside the AppKit block with `target_include_directories(... PRIVATE src/host/macos)`, `add_dependencies(... audio_game_fixture)`; tests: `host_audio_sink_contract` (TIMEOUT 10, `--fixture`), `appkit_audio_smoke` (python runner, TIMEOUT 15, no FIXTURES_REQUIRED, after line 500 so fixture targets exist), `installed_audio_contract` (python validator, TIMEOUT 15, `FIXTURES_REQUIRED installed_route`, `DEPENDS original_audio_game_contract`). Dev target `installed_audio_consumer` (mirror lines 417-419) stays UNREGISTERED (registered tests must equal REQUIRED). No CMakePresets file exists. Names match the headless selection regex `^(installed_.*|original_game_contract|appkit_.*)$` correctly: only `host_audio_sink_contract` joins it (31 -> 32; AppKit-OFF total 36 -> 38; REQUIRED 37 -> 40 on Darwin).
**B5 Installed extension list** (installed_consumer.py): `COPY_MANIFEST` 27-42 (+`tests/installed/audio_consumer.c`->`audio_consumer.c`, +`audio_image`->`resources/audio-four-cell-game.bin`, +`src/host/macos/audio_sink.h` because copied `appkit_host.m` includes it); `GENERATED` 43-48 (+`audio_image: fixtures/audio-four-cell-game/program.bin`); `source_identities` 198-214 (+audio manifest.json, program.s, expected-vectors.json, `build/fixtures/audio-four-cell-game/build-evidence.json`); `fixture_admissions` tuple line 219 (+`"audio-four-cell-game"`; manifest/admission keys verified compatible); `validate_evidence` expected_targets 391-394 (+`installed_audio_consumer`), expected_sources 395-400 (+`audio_consumer.c`), components 428-431 and `--validate` choices 536 (+`audio_public`/`audio`), new `validate_audio` beside `validate_graphics` (244-256) called near 432; compile expected set 671-678 and `executables` 672-676; copy-control loop 643-644 (+`audio_consumer.c`); `audio_public()` run via `run()` beside line 752 (children: positive, `--wrong-metadata`, `--wrong-sample`, `--withheld-input`, `--no-drain`); `--audio-public-only` beside 540-550. `tests/installed/CMakeLists.txt`: new `installed_audio_consumer` target (mirror 27-29) and AVFAudio link in the AppKit block (36-50); add an `AVFAudio` check to the framework assertion at installed_consumer.py:706-708. `installed_copy_contract.py`: add `lambda p:p.pop("audio_public")` to the mutation list (163-168) AND fix the boundary test (56-69): `names[:3]` x 65,536 equals the old cap exactly. `qualification_evidence_contract.py`: hard-coded targets/sources 107-111, `aggregate=196608` line 106, `<=196608` line 328, setUp fixture copy 86-89 (+audio build-evidence), synthetic graphics block 126-135 (+audio block, mutation controls, drift control). `check.py`: REQUIRED 20-33 (+3 names), `files` 164-180 (+audio_consumer.c, audio_sink.h, appkit_audio_smoke.m/runner), `report["audio_public"]`, audio fixture identities (none recorded today).
**Cap:** payload 194,471 B [VERIFIED: build/native/installed-consumer.json copy_bounds, Phase 14 evidence]; additions estimated: audio_consumer.c ~14 KB, image 9,024, audio_sink.h ~8, appkit_host.m/main.m/.h growth ~8, CMake ~1 -> about 235-241 KB [I]. Set `TOTAL_CAP = 262,144` (4 x FILE_CAP; keeps the boundary test shape with `names[:4]`), per-file 65,536 unchanged; re-measure with the reader-only `--inventory-only` mode before committing; record the measured actual in qualification text. Do not copy the 8.5 KB audio manifest (admission is repo-side).
**B6 Audio consumer literals** (one JSON line; flags select controls; `--game F --out PCM`): metadata `profile 5 name "direct-load-scsp-audio"; cap {available 1, S16, channels 2, cadence 512/1}; info {S16, 2 ch, SYNTHETIC, unavailable_features 0x3ffe, ticks_per_frame 512, fifo 256, read_frames_per_call 256, frames_per_advance 8}` [VERIFIED: tests/audio_profile_contract.c:74-80]; refusal statuses [VERIFIED: core.h:385-387,410-419]: NULL/overlap `VS_INVALID_ARGUMENT`, other profile `VS_UNSUPPORTED`, short capacity `VS_LIMIT_EXCEEDED`, would-overflow advance `VS_NOT_READY`, all state/buffer-preserving; frames==floor(ticks/512) on 4096-regular vs chunks `{1,17,997,4096,211}` (first 1.84M ticks); game: schedule above, cue windows 2,7,10,13,15 with onsets 4,4,0,5,2 [VERIFIED: manifest.json:143-148], bound 16, collect 96 / win 192 / replay 64 frames (sha256 a9a9cdfe.., de246af8.., 16e7b7be.. per expected-vectors.json:138,242,442), 3x96+192+64 = 544 nonzero frames, peak 16,256, 10,240 frames, 17 checkpoints x (words 0-6, cue words 0-2) from `checkpoints[]` (lines 511-767); semantic record at 0x06020400, cue record at 0x06020420 [VERIFIED: tests/original_audio_game_consumer.c:50-51]. Write C literals as plain `{L,R}` arrays so the offline drift control can regex-parse them. Harness tie (in `installed_audio_contract`, not in `validate_evidence`, so synthetic trees still validate): consumer PCM sha256 == `pcm_sha256` `12e55fe492e8a78ce177ffbfb066e1b236d984f7e1703a77a8760199348c997b` and `image_sha256` `0fad450b...fa42` in `build/<mode>/evidence/audio-four-cell-game/main/audio-digest.json` [O: generated artifact, lines 229-237; pcm = WAV data chunk, original_audio_game_runner.py:419-426]; read it with `bounded_read`, not the strict reader (avoids `evidence/` directory churn); pinned-literal fallback if DEPENDS is rejected.
**B7 `ctest -j`.** Add `-j N` to the ctest argv (check.py:110-112; N=3 default, `min(N, cpu_count)`; choose 3 vs 4 by measurement). Lock groups (CMake `RESOURCE_LOCK`): `vs_build_tree` = installed_consumer, installed_copy_contract, installed_graphics_contract, original_game_contract, appkit_background_smoke, installed_audio_contract, qualification_evidence_contract (strict descriptor walks vs `TemporaryDirectory(dir=build)` churn, qualification_evidence_contract.py:83); `vs_sh2_tracer` = direct_load_assembled, sh2_tracer_fixture_contract, headless_tracer_record (CMakeLists.txt:526-540; `build_sh2_tracer.py:1042` rewrites `fixtures/sh2-tracer` at test time and `tracer_record.py:408` creates temp dirs there). `DEPENDS original_audio_game_contract` on `installed_audio_contract` only. Cost record (check.py:198-205): `ctest_seconds` is a per-test SUM and becomes wrong under `-j`; add `ctest_wall_seconds`, `ctest_parallel`, `cpu_count`, `load_average`, `critical_path_test`, rename the sum. Optional `cmake --build -j` measured the same way. Measurement (headless, no native, `build/audio-headless-san` rebuilt on final code): HX selection serial vs `-j3` vs `-j4` vs one `-j4 --schedule-random` (detects missing locks); record wall, sum, longest test, load, cpus. Baseline numbers: Phase 14 native 37.73 s / sanitizer 50.37 s with installed_consumer 15.6 / 20.84 s [VERIFIED: build/{native,sanitize}/check-evidence.json]; headless sanitizer 31 tests 32.34 s [CITED: 17-VERIFICATION.md]. Projection [I]: sanitizer wall about 37-42 s with -j3 (long pole installed_consumer about 25 s + validator chain about 8 s + build); not a measurement until the canonical run.
**B8 Order of work and native runs.** Plans: (1) sink + contract + scope table (headless); (2) audio_consumer + dev target + drift control (headless); (3) check.py/CMake concurrency + cost record + headless measurement; (4) probe source + preflight doc (compile only), then **N1 probe**; (5) host wiring + smoke + runner (AppKit-ON compile only, no launch); (6) installed wiring, offline validators, cap; (7) last plan: REQUIRED/files edits, `ctest -N` registry sync, then **N2** `appkit_audio_smoke` (one ctest/runner invocation), **N3** `ctest -R '^(original_audio_game_contract|installed_consumer|installed_audio_contract)$'` installed run (the digest tie needs the Phase 17 digest produced in the same build dir), **N4** `./scripts/check.sh`, **N5** `./scripts/check.sh --sanitize` (sequential, never concurrent); (8) docs + retained evidence (`.planning/phases/18-.../evidence/` then `.planning/milestones/v1.3-evidence/`). Preflight before every N (Phase 10/12/14 lessons): `18-BACKGROUND-PREFLIGHT.md` with exact permitted commands and a JSON block of sha256 for every native-affecting file (appkit_host.h/.m, main.m, audio_sink.h, appkit_audio_smoke.m/runner, tests/installed/CMakeLists.txt, installed_consumer.py, check.py, CMakeLists.txt, core.h); a freshness script compares them before each run (any change re-opens review); inspected `ctest -N` saved; compile-only AppKit-ON build passes with `-Werror`; exact-name `pgrep -x` for `virtuasaturn-appkit|appkit_background_smoke|appkit_audio_smoke` (a bare `pgrep appkit` matches system XPC services) clean before and after; commands run with normal desktop-service access, because in the tool sandbox `setActivationPolicy` fails (policy -1) and Phase 14 recorded this as a prerequisite, not a failure to work around [CITED: 14-BACKGROUND-PREFLIGHT.md]; actual `NSApp.activationPolicy==Prohibited` postcondition before observation; retain failed predicate operands (counters) in the record, no fixed wall-clock waits; define the counted unit as one invocation of the named command. A failed N gets one diagnosis from its record and then a `checkpoint:decision`; no retest (approval text). Never run the pre-consolidation canonical check. If N5 exceeds 58 s: do not edit 58/40/45 or child limits; record AUD-14 unmet with the stage table and ask the owner.

## C. Wave 0 probe design (N1)
One command runs the same source built twice (plain and `-fsanitize=address,undefined`), sequentially, each with `alarm(8)`, sandbox off, outputs one JSON line each. Source retained at `.planning/phases/18-.../probe/audio_engine_probe.m`, not built by CMake. Steps: set Prohibited, require actual postcondition and `!NSApp.active`, `windows.count==0`; swizzle engine entry points as in B3; `init` -> `enableManualRenderingMode:Offline format:float32/44100/2ch standard maximumFrameCount:512` (NSError captured) -> attach `AVAudioSourceNode` (variant V1: float32 block, project scales v/32768; V2: int16 interleaved `initWithFormat:`, informational) -> connect to `mainMixerNode` -> start. Feed all 65,536 int16 values as 32,768 stereo frames plus the replay-cue ramp through renders of sizes {1,2,7,8,17,128,512}; controls: 513-frame render and render-before-start must return error (-80802 expected). Record: env (OS, arch, sanitized), policy before/after, per-step ms, `isInManualRenderingMode`, mode, manual format, per-call status and `frameLength`, `manualRenderingSampleTime`, summed block frames, `pthread_main_np()` split of block calls (thread, A6), leading-silence offset, max |error| in LSB and mismatch count per variant, float range, config-change notification count, getter-touch and start counters, total wall.
Pass gates (all required for the AVAudioEngine path): no exception/NSError; zero starts outside manual mode; `touched_before_enable==0`; every render Success with `frameLength==requested`; sample time == frames == block frames; V1 error 0 LSB and offset 0 (else record the bound and use a bounded-equality check, frame counts stay exact); policy Prohibited before and after with no activation/key/main notification; total wall <= 1 s plain, <= 2 s sanitized. Any gate failure -> pure-C fallback, recorded with the failing operand; no retry. Limits to state in qualification: in-process evidence cannot show absence of coreaudiod contact or hardware I/O below the framework.

## Don't Hand-Roll
| Problem | Use | Why |
|---|---|---|
| Resampling / device format | `AVAudioMixerNode` in the live path only | Deferred; none in project code |
| Child capture, deadlines, reaping | `interaction_record.collect`/`bounded_read` | Existing process-control semantics |
| Hostile-copy admission | `read_regular`/`admit_copy` | No-follow, closed names, caps |
| Atomics | C11 `<stdatomic.h>` acquire/release | Render thread is unspecified (A6) |
| SHA-256 | `hashlib` / `CC_SHA256` | No custom hash |

## Common Pitfalls
| Pitfall | Avoidance |
|---|---|
| Touching mixer/input/output before enabling manual mode (A2) | Fixed setup order; getter-touch swizzle gate |
| Render count > max frames or capacity, or before start (A4) | Pull <=512; probe controls |
| Assuming render thread (A6) | C-only block, atomics, no ObjC/allocation |
| `--close-after` sets background (main.m:23) | Refusal check after the argument loop |
| NOT_READY from advance vs from `copy_video_frame` | Handle audio NOT_READY before the generic fail at pace line 275; frame NOT_READY stays "not ready yet" |
| Empty drain after a 17-tick chunk | `frames==0` is OK, not a stall |
| `appkit_host_integration.m` pins give a false sense of coverage | Runtime pin in the new smoke |
| Boundary test equals the cap (installed_copy_contract.py:60-69) | Change to `names[:4]` with the new cap |
| `-j` hidden shared writers | Two lock groups + `--schedule-random` measurement |
| Registered tests must equal REQUIRED exactly | Dev target unregistered; edit REQUIRED once, last plan |
| New `docs/audio-profile.md` rows must pass the strict record parser (`audio_oracle_self_check`) | Run that test after any doc row edit |
| Whole-run 2 s `through()` deadline from the old smoke under ASan | Per-boundary stepping with its own deadline |

## Code Examples
```c
/* audio_sink.h sketch: producer = main thread, consumer = render block. */
typedef struct { int16_t *ring; uint32_t cap; _Atomic uint64_t head, tail, pulled, underrun_frames, underrun_events;
  uint64_t produced, enqueued, overrun, core_not_ready; } vs_host_audio_sink;
vs_status vs_host_audio_advance(vs_instance *m, vs_host_audio_sink *s, uint64_t ticks, vs_advance_result *r,
                                int16_t *scratch, size_t scratch_frames); /* NOT_READY: drain, retry once */
size_t vs_host_audio_pull(vs_host_audio_sink *s, int16_t *dst, size_t frames); /* zero-fills shortfall */
```
```objc
// Source: AVAudioEngine.h:555-559, 606-607 (order and start requirements)
AVAudioEngine *e = [[AVAudioEngine alloc] init];
[e enableManualRenderingMode:AVAudioEngineManualRenderingModeOffline format:fmt maximumFrameCount:512 error:&err];
[e attachNode:src]; [e connect:src to:e.mainMixerNode format:fmt]; [e startAndReturnError:&err];
st = [e renderOffline:n toBuffer:buf error:&err]; /* require st==Success && buf.frameLength==n */
```

## Assumptions Log
| # | Claim | Section | Risk if wrong |
|---|---|---|---|
| A1 | `AVAudioEngine init` and manual-mode start do not open a hardware device or need TCC for output | A, C | Owner approval ("no speaker output") may be unprovable; fallback to pure-C |
| A2 | Mixer at unity (volume 1, pan 0) passes float32 bit-exactly | C | Bounded-equality instead of exact |
| A3 | Offline render block runs on the calling thread | A | Atomics already assumed; none |
| A4 | Engine create/start/render <=1 s plain, <=2 s ASan; ASan + AVFAudio has no false positives | B3, C | Smoke budget; AUD-14 sanitizer wall |
| A5 | `ctest -j3` gives 25+ s sanitizer savings; lock groups are complete | B7 | AUD-14 unmet, owner question |
| A6 | Payload about 235-241 KB (estimated) | B5 | Cap value; re-measure |
| A7 | Host PCM digest equals Phase 17 `pcm_sha256` for the same schedule (partition invariance, AUD-10) | B3 | Reference-instance oracle is primary anyway |

## Open Questions (RESOLVED)
1. **Where does the AppKit audio smoke run?** RESOLVED: root-build direct CTest `appkit_audio_smoke` (separate process, overlaps under `-j`, no installed-route critical-path cost, no copied smoke); only `audio_sink.h` joins COPY_MANIFEST. AUD-13 does not require the relocated host.
2. **Render cadence?** RESOLVED: drain per advance, render once per pace callback.
3. **Source format / pure-C primary?** RESOLVED: float32 from project scaling; AVAudioEngine primary behind probe gates; pure-C design-time fallback (section A).
4. **Aggregate cap value?** RESOLVED: 262,144 with measured need recorded (B5).
5. **DEPENDS placement?** RESOLVED: on `installed_audio_contract` (B6/B7).
6. **Can the smoke schedule equal Phase 17's (U6)?** RESOLVED: yes, 16 events pre-scheduled at start + k x step; reference instance remains the oracle.
7. **How is "no hardware" observed?** RESOLVED: ordering swizzles + zero realtime starts + manual-mode flags; coreaudiod contact stays an explicit unobserved item.
8. **Does the probe fit the AUTONOMY approval list?** RESOLVED with a flag: the approval names the installed consumer, one offline host test and the native canonical check; the probe is a separate native process. Plan it as the first, narrower observation of the offline-render host test (no run loop, window or timer) and record that reading in the preflight doc; if the owner rejects it, the same probe becomes `--control probe` of the first N2 run.
9. **Keep the live adapter?** RESOLVED: keep the minimal `--audio-live` adapter only if it fits within the host-wiring plan; cut it otherwise and document the trigger.
10. **`-j` N?** RESOLVED: default 3, decided by the headless measurement; serial remains the documented fallback.

## Environment Availability
| Dependency | Required By | Available | Version | Fallback |
|---|---|---|---|---|
| macOS + Xcode SDK AVFAudio | host, probe | yes | 26.6.2 / SDK 26.5 | none (macOS-only host) |
| cmake, ctest, python3, clang | all | yes | 4.4.3, 3.14.4, AppleClang 21 | none |
| SH-2 toolchain (`build/research-sh2-toolchain`) | audio fixture build | yes | present | none |
| Desktop-service access for native runs | N1-N5 | not verifiable here | n/a | stop and ask; never foreground |

## Validation Architecture
| Property | Value |
|---|---|
| Framework | CTest 4.4.3 + C17 contracts + Python 3.14 stdlib runners; ObjC smoke (native) |
| Config | `CMakeLists.txt`, `scripts/check.py` REQUIRED (edited in the last plan) |
| Quick run | `ctest --test-dir build/audio-headless --fixture-exclude-any '.*' -R '^(host_audio_sink_contract\|audio_oracle_self_check\|original_audio_game_contract)$' --output-on-failure --no-tests=error` (inspect with `-N` first) |
| Full headless | `ctest --test-dir build/audio-headless --fixture-exclude-any '.*' -E '^(installed_.*\|original_game_contract\|appkit_.*)$' --output-on-failure --no-tests=error` (32 tests after Phase 18; `-N` first) |
Headless-testable: sink/counters/identities/NOT_READY retry with a real profile-5 instance, wrap, reload, scope-text table bytes (host_audio_sink_contract, sanitizer too); audio consumer via dev target + `installed_consumer.py --audio-public-only`; offline validators (`qualification_evidence_contract`, unit part of `python3 -I tests/installed_copy_contract.py` without `--build-dir`); `ctest -j` measurement; reader-only `--inventory-only`. Needs background-native: probe, `appkit_audio_smoke`, installed route run, both canonical runs.
| Req | Behavior | Test | Command / owner | Exists |
|---|---|---|---|---|
| AUD-12 | Literal metadata, 4 refusals, floor(ticks/512), cues, 544/16,256, digest tie, 4 controls | `installed_audio_contract` (validator) <- `installed_consumer`; headless twin = dev target | ctest / `--audio-public-only` | Wave 0 |
| AUD-12 | C literals == expected-vectors.json + onsets; cap; copy closure | `qualification_evidence_contract`, `installed_copy_contract` unit part | offline | extend |
| AUD-13 | Counters/identities, NOT_READY, under/overrun, text table | `host_audio_sink_contract` | headless | Wave 0 |
| AUD-13 | Offline engine, no focus/speaker, 10,240 frames, reference digest, profile 3/4 text, refusals | `appkit_audio_smoke` | native N2 | Wave 0 |
| AUD-14 | -j measurement, locks, cost record, one native + one sanitizer pass, dispositions, unobserved list | `check.sh`, `check.sh --sanitize`, docs/qualification.md | N4, N5 | edit |
Sampling: per task its quick subset; per wave the full headless selection; native stages once each. Wave 0 gaps: `audio_sink.h`, `host_audio_sink_contract.c`, `audio_consumer.c`, `appkit_audio_smoke.m`, `appkit_audio_runner.py`, probe source, `18-BACKGROUND-PREFLIGHT.md`, freshness script, measurement notes; no framework install needed.

## Security Domain (ASVS L1)
| ASVS | Applies | Control |
|---|---|---|
| V5 Input validation | yes | `VSReadImage` caps (65,536 B, even, regular, no-follow); strict JSON (`decode`, no NaN/duplicates); bounded child output (65,536) |
| V12 Files/resources | yes | `read_regular`/`admit_copy` closed names, no-follow, caps; digest read bounded |
| V14 Config/build | yes | `-Wall -Wextra -Wpedantic -Werror`; ASan/UBSan canonical pass; bounds unchanged except the measured cap |
| V2/V3/V4/V6 | no | no accounts, sessions or secrets; hashing is not a security control |
| Threat | STRIDE | Mitigation |
|---|---|---|
| Ring overrun/underrun, data race on render thread | Tampering/DoS | Counters, SPSC atomics, tiny-ring control, ASan/UBSan |
| Focus/activation theft by a test | DoS (usability) | Prohibited policy postcondition, own-process counters, no timeout fallback |
| Stale or replayed evidence | Spoofing/Repudiation | run_id/owner_pid/invocation checks, unlink-at-start, source-binding JSON |
| Hostile copied payload / cap raise | Tampering | Closed COPY_MANIFEST, per-file cap kept, measured cap |

## Sources
Primary: AVAudioEngine.h, AVAudioSourceNode.h, AVAudioFormat.h, AVAudioIONode.h, AVAudioMixing.h (local MacOSX 26.5 SDK AVFAudio Headers, read this session); repo files cited by path:lines above; AUTONOMY.md approval and Phase 10/12/14 lessons; 14-BACKGROUND-PREFLIGHT.md; 17-VERIFICATION.md.
Secondary [CITED]: developer.apple.com/documentation/avfaudio (avaudioengine, enablemanualrenderingmode, renderoffline, avaudioenginemanualrenderingmode/status, avaudiosourcenode, performing-offline-audio-processing; JSON doc endpoints fetched); developer.apple.com/forums/thread/111249 (leading silence, community only, no Apple reply).
## Metadata
Confidence: stack HIGH (system framework, no packages); Apple contract text HIGH; host behavior MEDIUM (probe pending); `-j` savings and cap size LOW-MEDIUM (inference). Valid until: 30 days or the first source change to the files in the preflight JSON block.
