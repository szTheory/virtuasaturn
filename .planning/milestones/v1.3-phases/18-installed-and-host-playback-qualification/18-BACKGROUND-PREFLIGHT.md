# Phase 18 background source and invocation preflight

Status: **source/invocation prerequisite only.** The 18-05 executor wrote this after compile-only Tasks 1-2 and before the N-a launch. It records what the reviewed sources do and which commands may run. It does not accept any runtime result. 18-06 and 18-07 reuse it and re-bind it before N-b, N-c and N-d.

## Reviewed paths

- **Policy before observation.** `tests/appkit_audio_smoke.m` installs the Phase 14 refusals before `NSApplication` exists: the copied `VSBackgroundApplication` subclass, the NSWindow swizzles and the nine counters. It requests Prohibited, records before / request-return / after, and requires an actual Prohibited, inactive, windowless postcondition before any host or engine exists. If that fails, the detail is `background_policy_unavailable` and nothing is created.
- **Offline order.** The smoke counts `-[AVAudioEngine init]`, offline manual enables, starts outside offline manual mode (refused before the framework sees them) and mixer/output/input getter use before enable.
  - The host's `startOfflineEngine` order is init, enable offline manual mode, attach, connect to the main mixer, start.
  - The runner lint checks that order on the comment-stripped host source and requires that the source contains no input-node getter.
  - The probe child uses the same order with its own source node. It has no host, run loop, window or timer.
- **Refusals before NSApplication.** `main.m` refuses `--audio-live` with any background flag or with a non-audio profile. The refusal runs after the argument loop and before the usage check, the image read and `NSApplication`. The refusal children always carry a valid `--image` and a background flag.
- **Live never launched.** No command here starts the live adapter. `openBackground` refuses `audioLive`.
- **Phase 14 smoke unchanged.** `tests/appkit_background_smoke.m`, `tests/appkit_host_runner.py` and `tests/appkit_host_integration.m` are byte-identical to 60c80f8.
- **Bounds.** Child deadlines sum to 16.5 s: probe 3, main 6, production 3, three refusals at 1 each, three synthetic children at 0.5 each. That is below the runner's 18 s overall deadline, which is below the new test's own CTest TIMEOUT 20. The smoke's own alarms are probe 2 s and main 5 s. No existing bound changes.
- **Lock.** `appkit_audio_smoke` holds only `RESOURCE_LOCK vs_appkit_process`, shared with `installed_consumer`.

## Exact permitted runtime commands

N-a (18-05, run at most once):

```sh
ctest --test-dir build/native -R '^appkit_audio_smoke$' --output-on-failure --no-tests=error
```

N-a was consumed and failed. The owner then approved exactly one renewed N-a run of this same command; see "Renewed N-a" below.

- **N-b** (18-06, installed stage, run at most once). Written before the run:

  ```sh
  ctest --test-dir build/native -j1 -R '^(original_audio_game_contract|installed_consumer|installed_audio_contract|installed_copy_contract|installed_graphics_contract|original_game_contract|appkit_background_smoke)$' --output-on-failure --no-tests=error
  ```

  See "N-b (18-06)" below for what it launches and its deadline headroom.
- **N-c** (18-07, native canonical, run at most once). Written before the run:

  ```sh
  ./scripts/check.sh
  ```

- **N-d** (18-07, sanitizer canonical, run at most once and only after N-c passed). Written before the run:

  ```sh
  ./scripts/check.sh --sanitize
  ```

  N-c and N-d run sequentially, never concurrently. See "N-c and N-d (18-07)" below.

Validation-only commands may read the resulting records. No foreground, interactive, live-audio or other native command is permitted by this preflight.

## Counted unit

One N stage is one invocation of its named command, whatever its outcome. A `background_policy_unavailable` exit, a timeout or a failure each count. The unit is defined here, before the run, and is never narrowed afterwards (Phase 10 lesson).

## Desktop-service prerequisite

- Native runs need normal desktop-service access. In Phase 14 the tool sandbox made `setActivationPolicy` fail, with the actual policy at -1.
- Before N-a, read-only checks found:
  - The executing shell is not seatbelt-sandboxed (`sandbox_check` 0).
  - Its security session has graphic access and is not remote.
  - `launchctl managername` prints `Background`.
- If access is unavailable, the stage is not attempted, or its policy-unavailable exit is recorded. Either way the observation is **unobserved** with that reason. It is never worked around by foreground activation, an activatable policy or a retry.

## Process check

Exact names only, because a bare substring match also catches system XPC services. Run it before and after each N stage; it must exit 0 both times:

```sh
for n in virtuasaturn-appkit appkit_background_smoke appkit_audio_smoke; do pgrep -x "$n" >/dev/null && echo "live $n" && exit 1; done; exit 0
```

## Evidence rules

- Before each N stage:
  - Run `preflight_fresh.py --check`. It must report fresh; any bound source change re-opens review.
  - Inspect and save the `ctest -N` listing of the exact selection.
  - Run the process check.
- The runner unlinks its record at start and writes it atomically. The record holds a run id, owner pid, invocation and name-only sha256 identities, and no absolute paths.
- The retained copy goes under `evidence/<stage>/`.
- Failed predicate operands stay in the record. The smoke emits a partial record on abort, alarm or trap.

## Failure rule

A failed stage gets one bounded diagnosis, taken from the retained record's failing operands, and then the plan stops for an owner decision. There is no rerun, no source change before the owner answers, no foreground launch and no focus change. A timeout or failure never authorizes further native work.

## Approval basis

AUTONOMY.md `## Owner approval — v1.3 Phase 18 background-only native` (2026-11-25):

> Phase 18 may run the installed/relocated consumer, one automated AppKit offline-render host test and the native canonical check (the question put to the owner named scripts/check.sh including its 58 s sanitizer path, so the sanitizer canonical run is covered; each canonical stage runs once), all background-only: Prohibited/windowless activation policy verified by its actual postcondition before any observation, no speaker output, no focus change, bounded time and one bounded diagnosis per failure. A timeout or failure never authorizes taking focus, a foreground launch or further native retries.

The question the owner answered named the native canonical scripts/check.sh including its 58 s sanitizer path. That is the basis for N-d (`./scripts/check.sh --sanitize`) as well as N-c (W9, corrections_2). N-a is the one automated AppKit offline-render host test. Its `--control probe` child is the first, narrower observation of that test (correction 1), not a separate probe process.

## Observation coverage

- **Native runs.** `appkit_audio_smoke` runs once natively in N-a and again inside N-c (native canonical). It is first observed under ASan/UBSan inside N-d.
- **Covered headless under sanitizers before N-d.** These are its non-AppKit parts:
  - `audio_sink.h` through `host_audio_sink_contract`
  - the reference/comparison path `tests/audio_reference.h` through its `reference_helper` case
  - the runner's self-test

  Its AppKit-ON sanitizer build (`build/sanitize`) compiled with `-Werror`.
- **Unobserved under sanitizers until N-d.** The AppKit/AVFAudio part remains unobserved: the VSAudioOutput engine setup, the source-node block on the render thread, the host pace/render/close lifecycle with an engine, the swizzles and the production app launch.
- **Sanitizer-only faults.** A fault there would consume the one canonical sanitizer run. It is then recorded with its one diagnosis and never retried.
- **Not observable in process.** No in-process evidence shows the absence of coreaudiod contact or hardware I/O below the framework. The claim stays "documented contract + ordering proof + zero realtime starts".

## Current-source binding

The JSON block is authoritative for `preflight_fresh.py --check`. A change to any listed file invalidates this preflight until the change is reviewed and re-bound with `--write`. Documentation-only changes elsewhere do not invalidate it.

```json
{
  "src/host/macos/appkit_host.h": "a2762391e23a4935d066133f049ba3923d51b42773f5cf5841945055c739c24f",
  "src/host/macos/appkit_host.m": "6a6ef75bfdad24357b21ec8e46d100d2bf642b351294ae51a1f55e4fde1ac2d5",
  "src/host/macos/main.m": "478b8b0afa80b45c59f3399fa9e325428b45800d9638690abafe7c3775bceba9",
  "src/host/macos/audio_sink.h": "1b39e11f6f118b21b3cd6dbd016c56bdc8997156f661acbf881b141812806910",
  "tests/appkit_audio_smoke.m": "d8476b5ecdd7a3b30bdc1f2c782a1753134ddb43b659cae4f4c1eb156c7ef1bd",
  "tests/appkit_audio_runner.py": "2c8a6bce976503fc18a9a612654a29756b524d1cdf8be5de0be8e18e3c831f86",
  "tests/audio_reference.h": "a1511708064db3995510170cd987b5ef18238810cce261cc7d272b7a9f9ee6d9",
  "tests/appkit_background_smoke.m": "3f475809eb4757115ea622a3247d3de69e5a59f68b874927efa0a59819276ead",
  "tests/appkit_host_runner.py": "45c4211e637ae047b59a30fe8cbcc0966e30f86668b817a09afb8af2589314ae",
  "tests/interaction_record.py": "02d8e5948528d4d530e38d512a62f4eb278296cb97f9b17686d7d4977a31e142",
  "tests/installed/CMakeLists.txt": "bf0b739c285da2e2da1aff7d3d235d718f8d06ac12c7448d42e29c6a1fde9733",
  "tests/installed_consumer.py": "9aebd8c106c6edf8cd20dcc882cb4d0e3d8a27d39a8adcafeb5ccc126339db14",
  "scripts/check.py": "269c65cb5ee4e9d518ab1fa9a1cb01cbf59834164ef04dcd86359b36ba799fc2",
  "scripts/check.sh": "7ff4b30c9b702bc22696aa77faf6f49880c0366fd5db3a36c9a3a4e41a62f848",
  "CMakeLists.txt": "ed4e417c89792ce64da06ef07d7aac5fc59a9cf2cff8cc1f73ca4d1126cc465a",
  "include/virtuasaturn/core.h": "b9757a4f09b606a9b5387be6efb70cf68822a9b1af48fa633abc575916099416"
}
```

## N-a result and diagnosis (2026-11-25)

**N-a is consumed.** It was one invocation of the exact command above, at 20:02:04Z to 20:02:12Z. ctest exited 8 after 0.53 s, with runner failure `audio_main_child:fail:guest_time_or_fault`.

**Preflight.** The steps before the run passed:

- `cmake --build build/native` built with 0 warnings.
- `preflight_fresh.py --check` reported fresh (16 files).
- `-N` listed exactly `Test #32: appkit_audio_smoke`.
- The process check was clean before and after.

**Record.** The retained record is `evidence/N-a/run-1-failed/appkit-audio-evidence.json`. It was moved there byte-for-byte before the renewed run, whose record takes `evidence/N-a/appkit-audio-evidence.json`.

**Observed.** Safety held throughout, the probe passed, and the main child failed on its first callback:

- **Safety.** Policy was 2 before, after and at the end, with request_returned false. All nine unsafe counters were 0. All 12 safety samples were safe. There were 0 realtime starts, 0 getter touches before enable, 0 input-node touches and 0 live engines (3 inits, 3 offline enables).
- **Probe.** It passed every hard gate.
  - Call order: source_node, init, enable_offline, attach, mainMixerNode, connect, start_offline.
  - Renders: 343 calls, all Success with exact frameLength. Frames, sample time and block frames were all 32,768, with sample time starting at 0.
  - Round trip: leading offset 0, max error 0 LSB over all 65,536 values. All 343 block calls ran on the main thread.
  - Refusals: the 513-frame render was refused (status -1, error -10874) and the never-started render was refused (-80802).
  - Wall: 61.6 ms against the 1 s expectation, of which source-node creation took 54.1 ms.
- **Main child.** The first timer callback faulted at tick 0 with `Guest stopped: Input admission failed.` No advance happened, all audio counters were 0 and audio_failure was null.

**Diagnosis.** The smoke has two defects; the host and engine path are not at fault.

1. **Input capacity.** `VS_SHARED_INPUT_CAPACITY` is 16, and `vs_instance_schedule_input` refuses `count > 16 - input_count` with VS_LIMIT_EXCEEDED.
   - The smoke pre-scheduled all 16 Phase 17 events on `host.instance` before any callback.
   - The host's `reloadImage` (run by init) calls `clearInput`, which sets `inputDirty`. Its first `pace:` therefore schedules `{tick 0, buttons 0}` as a 17th pending event. The core refuses it, and the host fails with "Input admission failed".
   - The headless `reference_helper` never saw this, because it has no host and its 16 events exactly fill the queue.
2. **Latent type mismatch.** `capture.engine_frames_equal_pulled` is boxed from a C comparison, `@(engineFrames==pulledFrames)`. It is therefore serialized as integer `1`, while `validate_main` requires `is True`. A run that was otherwise passing would have failed `audio_counter_identity`.
   - The self-test's synthetic record used a boolean, so it did not catch this.
   - The only other int-boxed field, `has_responder`, is gated with `not` and is unaffected.

**Already observed in the same run.** The main child's later stages ran against the same image and schedule:

- The test-owned reference had 10,240 frames, 544 nonzero frames and peak 16,256, and its sha256 equals the pinned Phase 17 `pcm_sha256`.
- The underrun control (extra pull 16) moved: underrun 16 frames, 1 event, source 144 = pulled 128 + 16.
- The overrun control (64-frame ring, 2 callbacks) moved: produced 256 = enqueued 128 + overrun 128, and enqueued = pulled 128.
- Profiles 3 and 4 showed the byte-identical Silent literal in mode none, with 0 engines (inits 3 before and 3 after). Profile 5 showed the offline literal.

Not observed: the production launch, the refusal children and the synthetic children (the runner fails fast), and the main host's stream identities and engine-vs-pulled comparison.

**Disposition.** The plan stopped for an owner decision. There was no rerun and no source change. A renewed N-a needs explicit owner approval after a reviewed smoke fix and a re-bound preflight.

## Renewed N-a (owner approval 2026-11-25)

**Approval basis.** AUTONOMY.md `## Owner approval — one renewed N-a run, 2026-11-25`:

> After N-a (the first appkit_audio_smoke run) failed once on a defect in the test itself, the owner chose "Fix test, one more run": fix only the test file (input ordering, boolean type, matching self-test record), reproduce the input order headlessly, redo preflight, then run the AppKit host test exactly once more under the same background-only rules. A second failure stops with AUD-13 partly unmet; it authorizes no further native retry of this test.

**Reviewed test-side changes** (commit 835a535). Host, core, `main.m` and `include/` are unchanged; their bound hashes below are the same as for the first run.

- **Input order.** The main child now runs the host to boundary 0, the schedule start (1,048,576 > 0). The host admits its own `{tick 0, buttons 0}` at its first callback, and the core consumes it at tick 0. Only then are the 16 Phase 17 events admitted, at their exact timestamps. The first event is at the current tick. The smoke records `input_admission` and `host_events`, and its argument check requires a start above 0.
- **JSON booleans.** Every boolean record field now goes through `flag()`, which returns `@YES` or `@NO`. That includes `engine_frames_equal_pulled` and `has_responder`, which were boxed comparisons serialized as integers.
- **Runner self-test.**
  - A smoke serialization lint rejects any boxed comparison. It requires every boolean key to be `flag()`, `@YES` or `@NO`, and no other key to be. It rejects the pre-fix smoke source.
  - `record_types` checks the synthetic records. The synthetic `sample_rate` is now an integer, as the real probe emitted, and the controls carry `opened`/`closed`/`*_moved`.
- **Headless replica.** `host_audio_sink_contract` case `host_input_order` mirrors `reloadImage`/`pace:`: uneven chunks, a drain after every advance, pulls of at most 512 frames and the refreshFrame predicate, against the core's 16-slot queue.
  - The old order is refused at tick 0 with VS_LIMIT_EXCEEDED.
  - The corrected order runs 80 callbacks, 73 of them with a guest frame. Its pulled and float-round-tripped streams are byte-equal to the reference: 10,240 frames, 544 nonzero, peak 16,256.
  - A scratch mutation that pre-schedules in the corrected path fails the case. The case passes under ASan/UBSan.
- **Other children re-read.** No further latent defect was found in the main child's later stages, the production launch, the three refusals or the synthetic children. The real first-run probe, controls, scope and reference sections pass `validate_main` when combined with passing stream fields.

**Permitted command.** The N-a command above, exactly once more. Counted unit: one invocation, whatever the outcome. The same background-only rules, prerequisites, process check and evidence rules apply.

**If it fails.** One bounded diagnosis from the retained record, then stop. There is no rerun. AUD-13's native observation is recorded as partly unmet. `appkit_audio_smoke` is not run natively again, including inside N-c or N-d, without a new owner decision. 18-07 must exclude it from, or stop before, those canonical runs.

**If it passes.** N-c and N-d keep their original once-only terms, including the `appkit_audio_smoke` run inside each.

## Renewed N-a result (2026-11-25)

**The renewed N-a is consumed and passed.** It was one invocation of the N-a command, at 20:21:05Z to 20:21:08Z. ctest exited 0 with `Passed 3.02 sec`, and the runner reported pass in 2.88 s. The shared machine's load average was about 48 at the time.

**Preflight.** Each step ran once, and all passed:

- `cmake --build build/native` built with 0 warnings.
- `preflight_fresh.py --check` reported fresh (16 files).
- `-N` listed exactly `Test #32: appkit_audio_smoke`.
- The process check was clean before and after.
- The read-only access checks matched the first run's conditions:
  - `sandbox_check` 0
  - session graphic access, not remote
  - `launchctl managername` `Background`

**Record.** `evidence/N-a/appkit-audio-evidence.json` (no absolute paths).

**Safety.**

- Policy was 2 before, after and at the end in both children.
- All nine unsafe counters were 0, and all 12 main safety samples were safe.
- The main child had 3 engine inits and 3 offline enables, with 0 realtime starts, 0 getter touches before enable, 0 input-node touches and 0 live engines.

**Probe.** It was exact, as in the first run:

- 343 renders, all Success with exact frameLength.
- Frames, sample time and block frames were all 32,768.
- Offset 0 and max error 0 LSB.
- All block calls ran on the main thread.
- The 513-frame render was refused (-10874) and the never-started render was refused (-80802).
- Wall time was 42.2 ms.

**Main child.**

- **Input order.** The host's own `{tick 0, buttons 0}` was the only event it admitted. The 16 events were then admitted at tick 1,048,576 with status 0.
- **Run.** 80 host callbacks reached 5,242,880 ticks, and the status read "Guest frame ready".
- **Frame counts.** produced = enqueued = pulled = source = engine_frames = engine_sample_time = 10,240. Overrun, underrun, NOT_READY and pending were all 0.
- **Streams.** The pulled bytes equal the reference, and both sha256 values equal the pinned Phase 17 `pcm_sha256`. Engine against pulled: offset 0, max error 0 LSB, 0 mismatched frames. `engine_frames_equal_pulled` was `true`.

**Controls.**

- Underrun: 16 frames, 1 event.
- Overrun: 128 frames, with produced 256 = enqueued 128 + overrun 128.
- Profiles 3 and 4 showed the byte-identical Silent text in mode none, with 0 engines.
- The wrong-digest control failed `audio_digest_mismatch`, and the wrong-peak control failed `audio_counter_identity`.
- The production launch exited 0 in 0.33 s.
- The three refusals each exited 1 with the marker, empty stdout and no usage text.
- The synthetic children classified as malformed, timeout and crash.

**Child times (s).**

| Child | Time |
| --- | --- |
| probe | 0.25 |
| main | 1.55 |
| production | 0.33 |
| refusals | 0.07, 0.02, 0.01 |
| synthetic | 0.05, 0.50, 0.09 |

**Disposition.** AUD-13's native background observation exists from this run. The claim stays "documented contract + ordering proof + zero realtime starts". coreaudiod or device contact below the framework remains unobserved. N-c and N-d keep their original once-only terms.

## N-b (18-06)

**Approval basis.** The installed/relocated consumer in the Phase 18 owner approval above, run once (D-14). Counted unit: one invocation of the N-b command, whatever its outcome.

**Serial by design** (corrections_2). `-j1` keeps one AppKit process group at a time and gives an installed wall with no overlapping test. The 18-07 canonical runs keep the parallel level N = 4 from `evidence/headless-parallel.json`.

**What it launches natively.** Only `installed_consumer` launches native AppKit code: inside its relocated work tree it runs the copied Phase 14 background wrapper (`appkit_host_runner.py`, the copied `appkit_background_smoke` binary and the copied `virtuasaturn-appkit` app), exactly as before this plan. `original_audio_game_contract` runs the headless Phase 17 consumer and writes `evidence/audio-four-cell-game/main/audio-digest.json` in the build tree. The five other tests are validators that only read retained records: `installed_audio_contract` (with its digest tie), `installed_copy_contract`, `installed_graphics_contract`, `original_game_contract` and the `appkit_background_smoke` validator. `appkit_audio_smoke` is not selected.

**Reviewed delta since the N-a binding** (commits c4021ea, c6da895, 02a883a):

- `tests/installed_consumer.py`: the audio consumer source and the 9,024 B audio image join `COPY_MANIFEST`; the hidden-copy control covers both; the compile and target sets add `audio_consumer.c` and `installed_audio_consumer`; `audio_public` runs its five headless children through the shared `run()` (10 s child deadline within the unchanged 40 s internal deadline); `validate_evidence` requires the audio component; `--validate audio` adds the digest tie; audio identities and admission join the source and admission records.
- `tests/installed/CMakeLists.txt`: one more `-Werror` C target linked to the relocated package.
- `CMakeLists.txt`: the validator-only `installed_audio_contract` registration.
- No native source, wrapper argument, policy or bound changes: `appkit_host.m`, `main.m`, `audio_sink.h`, `appkit_background_smoke.m`, `appkit_host_runner.py` and `interaction_record.py` keep their bound hashes, and the 40 s internal deadline, 45 s `installed_consumer` TIMEOUT and wrapper deadlines are unchanged.

**Contention headroom for the 40 s internal deadline** (inference, from `evidence/headless-parallel.json` `installed_deadline_headroom`):

- Sanitizer `installed_consumer`: quiet 24.64 s, contended 31.72 s (ratio 1.2873), leaving 8.28 s.
- Under the canonical `ctest -j N` runs, CTest acquires the `vs_build_tree` and `vs_appkit_process` locks before it starts a process. Lock waits therefore consume neither the 40 s internal deadline nor the 45 s TIMEOUT. CPU contention from up to N-1 concurrent tests does.
- Stop rule: sanitizer inference = N-b native `installed_consumer` wall x (20.84 / 15.60) x (41.63 / 32.34). If it exceeds 36 s (90 % of 40 s), 18-06 stops for an owner decision before 18-07 and no bound is edited.
- The N-b observed wall is recorded in "N-b result" below.

## N-b result (2026-11-25)

**N-b is consumed and passed.** It was one invocation of the N-b command above, at 20:41:20Z to 20:41:36Z. ctest exited 0, 7 of 7 tests passed, and the total test time was 16.38 s. Load average was 9.02 before and 8.47 after.

**Preflight.** Each step ran once, and all passed:

- `cmake --build build/native` (AppKit ON, Debug, no sanitizers) built with 0 warnings.
- `preflight_fresh.py --check` reported fresh (16 files).
- `-N` listed exactly the seven selected tests (#1, #2, #24, #26, #27, #31, #32).
- The exact-name process check was clean before and after.
- The read-only access checks matched N-a: `sandbox_check` 0, session graphic access, not remote, `launchctl managername` `Background`.

**Record.** `evidence/N-b/installed-summary.json` is a normalized extract of `build/native/installed-consumer.json` (no absolute paths).

**Observed.**

- `installed_consumer` passed in 14.73 s (internal 14.66 s against its 40 s deadline), against 15.53 s for v1.2 native. One install, one relocation, one primary configure and one primary build; the copy actual is 260,278 of 262,144 bytes.
- The five audio children passed with their exact records (positive `none`, then `audio_metadata`, `audio_sample`, `audio_cue_window`, `fifo_full`), and the positive PCM sha256 equals the pinned Phase 17 digest (40,960 bytes). Audio stages took 0.60 s in total.
- The copied background wrapper kept policy 2 in all safety samples with 0 activation, window, key and policy requests; graphics, legacy game and AppKit observations passed.
- `installed_audio_contract` passed its digest tie against the `audio-digest.json` that `original_audio_game_contract` wrote in the same invocation.

**Headroom (inference).** 14.73 s x (20.84 / 15.60) x (41.63 / 32.34) = 25.33 s for a contended sanitizer `installed_consumer`, below the 36 s stop threshold, so 18-07 may proceed. The 18-02 inference was 31.72 s.

**Disposition.** AUD-12's native installed/relocated observation exists from this run. The installed audio consumer under ASan/UBSan is first observed inside N-d; its dev twin already passed headless under the sanitizers.

## N-c and N-d (18-07)

**Approval basis.** N-c is the native canonical check in the Phase 18 owner approval. N-d is covered by the same approval: the question the owner answered named the native canonical scripts/check.sh including its 58 s sanitizer path (see "Approval basis" above, W9, corrections_2). Each runs once. Counted unit: one invocation of its command, whatever its outcome.

**Order.** N-c first. N-d runs only if N-c passed, and only after the headless sanitizer gates on final code: `host_audio_sink_contract` with its `reference_helper` case passed in `build/audio-headless-san` at `-j 4` (32 of 32 tests). Never concurrently.

**What each launches natively.** `check.py` configures and builds its tree (`build/native` or `build/sanitize`, AppKit ON, Debug), then runs one `ctest -j 4` over all 40 REQUIRED tests. Two tests launch native AppKit code:

- `installed_consumer` runs the copied Phase 14 background wrapper (`appkit_host_runner.py`, the copied `appkit_background_smoke` and the copied `virtuasaturn-appkit`), as in N-b.
- `appkit_audio_smoke` runs the N-a children: probe, main, the production launch with `--automation-background`, the three refusals and the synthetic children.

They share `RESOURCE_LOCK vs_appkit_process`, so the two AppKit process groups never overlap. CTest takes locks before it starts a process, so lock waits consume neither child deadlines nor CTest TIMEOUTs. Every other test is headless or a validator that only reads retained records.

**Reviewed delta since the N-b binding** (commit dd5e3e3, `scripts/check.py` only):

- REQUIRED adds `host_audio_sink_contract`, `installed_audio_contract` and, on Darwin, `appkit_audio_smoke` (40 names on Darwin). No name is removed.
- The ctest argv gains `-j min(4, cpu count)`; `VS_CHECK_RUN_ID` and every other argument are unchanged.
- The stale `appkit-audio/appkit-audio-evidence.json` is unlinked with the other stale records. After ctest it is read (512 KiB bound) and must have status pass and this invocation.
- Identities add `audio_sink.h`, `tests/audio_reference.h`, `tests/installed/audio_consumer.c`, `tests/appkit_audio_smoke.m` and `tests/appkit_audio_runner.py`. `audio_public` and the audio fixture identities are recorded.
- `cost_record` keeps the ctest stage wall apart from the per-test sum, with N, CPU count, load averages and the critical-path test.
- No native source, wrapper argument, policy or bound changes. `remaining=58-(time.monotonic()-start)` and `time.monotonic()-start<=58` are byte-unchanged. So are the 40 s internal and 45 s CTest bounds of `installed_consumer`, the smoke's 18 s and TIMEOUT 20, and every child deadline.

**Temporary-directory churn under `-j` (inference, headless probe).** `installed_consumer` strict-reads a few files in its system-temp home, and other tests create entries in the same `$TMPDIR` (18-02 risk note). A throwaway probe called `read_regular` in a loop on a file under `$TMPDIR` during the 32-test headless selection at `-j 4`. It saw `copy_changed` in 5 of 31,876 calls (AppKit-OFF native tree) and 7 of 130,804 calls (sanitizer tree). With about ten such home reads per `installed_consumer` run, the inferred chance of a spurious `copy_changed` is about 0.2 % per canonical run. That is accepted. If it happens, it is the first diagnosis.

**Preflight for each run.** Before each run, in order:

1. `preflight_fresh.py --check`.
2. A configure-only call with `check.py`'s arguments for that tree.
3. Inspect `ctest --test-dir <tree> -N`. It must list exactly the 40 REQUIRED names.
4. The read-only access checks.
5. The exact-name process check.

After the run, the process check runs again.

**Failure rule.** As above: one bounded diagnosis from `check-evidence.json` (failure code, stage table, failing test), then stop for the owner. No rerun. An `overall_deadline` failure or a sanitizer wall above 58 s is recorded as AUD-14 unmet with the stage table. No bound is edited and no REQUIRED name or registration is dropped.

## N-c and N-d results (2026-11-25)

**Both are consumed and passed, once each, sequentially.** Each preflight passed every step:

- `preflight_fresh.py --check` reported fresh (16 files).
- The configure-only call exited 0.
- `-N` listed exactly the 40 REQUIRED names, the same listing for both trees.
- The access checks gave `sandbox_check` 0, graphic access, not remote and `Background`.
- The exact-name process check was clean before and after each run.

| | N-c `./scripts/check.sh` | N-d `./scripts/check.sh --sanitize` |
|---|---|---|
| Interval (UTC) | 20:54:23Z to 20:54:45Z | 20:56:02Z to 20:56:45Z |
| Result | pass, exit 0, 40/40 | pass, exit 0, 40/40 |
| Total wall (s, deadline 58) | 21.31 | 43.38 |
| configure / build (s) | 0.36 / 1.10 | 0.32 / 7.22 |
| ctest wall at `-j 4` (s) | 19.80 | 35.79 |
| Per-test sum (s) | 37.41 | 94.91 |
| Critical path | installed_consumer 17.88 (internal 17.83 of 40) | installed_consumer 32.34 (internal 32.26 of 40) |
| appkit_audio_smoke (s) | 1.74 | 3.43 |
| Load average before / after | 11.80 / 11.05 | 9.42 / 10.97 |

**Records.** `evidence/N-c/check-summary.json` and `evidence/N-d/check-summary.json` are normalized extracts of `build/<mode>/check-evidence.json`. They hold no run ids or absolute paths.

**Background safety.** In both runs, policy was 2 before, after and at the end in `appkit_audio_smoke`. It had 0 realtime starts and 0 live engines. The copied wrapper inside `installed_consumer` passed its background record.

**Disposition.**

- **AUD-14.** Both canonical checks are observed passing under the unchanged 58 s deadline.
- **ASan/UBSan.** The installed audio consumer and the AppKit/AVFAudio smoke under ASan/UBSan are first observed here, in N-d.
- **Headroom (observation).** The sanitizer `installed_consumer` used 32.26 s of its 40 s internal deadline under `-j 4`. That leaves 7.74 s, above the 18-06 inference of 25.33 s.
