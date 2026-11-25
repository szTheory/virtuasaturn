---
phase: 18-installed-and-host-playback-qualification
reviewed: 2026-11-25T21:20:00Z
depth: standard
files_reviewed: 15
files_reviewed_list:
  - CMakeLists.txt
  - scripts/check.py
  - src/host/macos/appkit_host.h
  - src/host/macos/appkit_host.m
  - src/host/macos/audio_sink.h
  - src/host/macos/main.m
  - tests/appkit_audio_runner.py
  - tests/appkit_audio_smoke.m
  - tests/audio_reference.h
  - tests/host_audio_sink_contract.c
  - tests/installed/CMakeLists.txt
  - tests/installed/audio_consumer.c
  - tests/installed_consumer.py
  - tests/installed_copy_contract.py
  - tests/qualification_evidence_contract.py
findings:
  critical: 0
  warning: 5
  info: 7
  total: 12
  necessity: 1
status: issues_found
---

# Phase 18: Code Review Report

**Reviewed:** 2026-11-25T21:20:00Z
**Depth:** standard, plus a cross-file contract check
**Files Reviewed:** 15
**Status:** issues_found

## Summary

Scope: `git diff 60c80f8..HEAD`, with `.planning/` excluded. The retained evidence under `evidence/` and `build/{native,sanitize}/appkit-audio/` was also scanned for privacy.

No blocker could be proven. The host audio path holds up under tracing:
- **Ring and counters.** The SPSC acquire/release indices, the modulo ring and the three counter identities are sound. Each advance is followed by a drain. A `VS_NOT_READY` refusal triggers one drain and one retry; a second refusal is counted and reported as a stall.
- **Render loop.** Each request is at most 512 frames, which matches the engine's maximum frame count.
- **Engine order.** The engine is created, then switched to manual mode, then the mixer is touched, then attach, connect and start. The runner lint pins this order.
- **Teardown.** In offline mode, `invalidate` stops and releases the engine and its node before the ring, capture and sink are freed. The render block runs only on the main thread, inside `renderOffline` (the probe shows 343 main-thread calls and 0 off-main calls).
- **Profiles 3 and 4.** Behaviour and status bytes are unchanged.
- **Live output.** `--audio-live` is refused before any image read or engine exists. `openBackground` also refuses it, and the smoke rejects any realtime start.

The installed consumer's bounds, literal tables and controls are correct. `check.py` keeps the 58 s deadline. The REQUIRED, identity and lock-group edits are consistent.

The findings are about test strength and fragility, not the shipped audio math:
- Sanitizer reports and some engine-observation counters are recorded but never gated.
- The runner's mutation self-test never runs in CTest.
- The profile-5 reload path has no coverage.
- The installed copy cap has 1,866 bytes of headroom.

**Headless probes (scratchpad `r18/`, VS_ENABLE_APPKIT not involved, no native binaries launched):**
- **Sink contract and consumer.** `host_audio_sink_contract` and `audio_consumer.c` were rebuilt with `-fsanitize=address,undefined -fno-sanitize-recover=all`. The sink contract passes all 12 cases. The consumer passes its positive run and all 4 controls with the exact records `installed_consumer.py` expects. Its PCM SHA-256 is `12e55fe4…997b`.
- **Runner self-test.** `appkit_audio_runner.py --self-test` passes. It launches only Python children.
- **Copy inventory.** `installed_consumer.py --inventory-only` (reader-only) reports 260,278 of 262,144 bytes.
- **Privacy.** No private paths, user names or host names appear in the diff or the retained evidence. The only host fields are `Darwin`, `25.6.0` and `arm64`.

## Warnings

### WR-01: Sanitizer reports are recorded but never fail the sanitize-mode audio evidence

**File:** `tests/appkit_audio_runner.py:202-205`, `:600-633`; `CMakeLists.txt:22-23`, `:498-500`
**Issue:** UBSan is built in its default recover mode: there is no `-fno-sanitize-recover`, and no `UBSAN_OPTIONS` or `FAIL_REGULAR_EXPRESSION` anywhere. In that mode a runtime error prints to stderr and the program exits 0 (shown with a scratch `ub.c`: it reports the error, prints `PASS`, and returns `rc=0`).
- `stream_summary` computes `address_sanitizer` and `ubsan_runtime_error`, but `run()` never requires them to be false for the probe, main or production children.
- `host_audio_sink_contract` passes on `PASS_REGULAR_EXPRESSION` alone.

So "observed under ASan/UBSan" (`audio_reference.h:5-7`) cannot fail on UB in `appkit_host.m`, `audio_sink.h` or the smoke. By contrast, `audio_public` requires `stderr==b""`.

The phase result itself is not affected: the retained sanitize record shows `stderr_bytes` 0 for probe, main and production, and the headless rebuild with no-recover is clean.

**Fix:** In `run()`, after each of the probe, main and production children, add `require(not item["address_sanitizer"] and not item["ubsan_runtime_error"], "sanitizer_report:"+name)`, with a self-test mutation. Add `FAIL_REGULAR_EXPRESSION "runtime error:|AddressSanitizer"` to `host_audio_sink_contract`, or add `-fno-sanitize-recover=undefined` next to line 22.

**Verification:** The runner and CTest-property changes can be checked headlessly (self-test plus a headless sanitize build). The real effect on the AppKit children only shows in a new native sanitize run; no fix to native code is needed.

### WR-02: Input-node and configuration-change counters are never gated

**File:** `tests/appkit_audio_runner.py:232-238`
**Issue:** The smoke counts `inputNode` getter calls (`input_touches`, `appkit_audio_smoke.m:127`) and `AVAudioEngineConfigurationChangeNotification` (`config_changes`, `:583`). `safety_ok` gates only `realtime_starts`, `touched_before_enable` and `live_engine_constructed`.

An `inputNode` access after enable, or a device configuration change, therefore passes. That is the runtime half of D-07's no-input, no-hardware claim. The source lint (`"inputNode" not in code`) covers `appkit_host.m` only, not framework-internal or test-path access. `check.py:60` copies `input_touches` into the summary without checking it.

**Fix:** Add `record["engine"]["input_touches"] == 0 and record["engine"]["config_changes"] == 0` to `safety_ok`, with one `main_mutations` entry for each.

**Verification:** Headless (runner self-test). All four retained records (native and sanitize, probe and main) show 0 for both counters, so the gate would have passed and no native rerun is needed to accept it.

### WR-03: The runner's sensitivity controls never run in CTest or the canonical check

**File:** `CMakeLists.txt:553-559`; `tests/appkit_audio_runner.py:483-579`, `:651-666`
**Issue:** The CTest command runs only `run()`. The `--self-test` path is the only place these controls execute:
- the three lint mutations;
- the smoke serialization lint (the first N-a defect class);
- `record_types`;
- the 14 `validate_main` mutations and the probe-gate mutations;
- the refusal-classifier cases;
- the budget invariant.

Nothing invokes `--self-test`; it runs only by hand. 18-05-SUMMARY presents it as the guard against boxed booleans. The self-test needs no AppKit (I ran it headlessly).

**Fix:** Register `add_test(NAME appkit_audio_runner_self_test COMMAND python appkit_audio_runner.py --self-test --vectors ... --host-source ...)` on every platform, with a pass regex, and add it to `REQUIRED`. Alternatively, call the static self-test checks at the start of `run()`.

**Verification:** Headless.

### WR-04: The profile-5 reload path ships without any test

**File:** `src/host/macos/appkit_host.m:167-186`, `:499-522`
**Issue:** `reloadImage:` on a host with audio runs `resetWithRingFrames:` (engine stop, sink reset or a ring rebuild when `audioRingFrames` changed, capture rebind) and then `resume`, which restarts the engine and rebases `_sampleBase`. `appkit_host.h:43-45` documents this path ("apply at the next open or reload").

Nothing covers it:
- `appkit_audio_smoke` never reloads.
- `appkit_host_integration` and `appkit_background_smoke` reload only profile 3/4 hosts.
- The headless `host_input_order` replica has no reload.

It is therefore unproven that a stopped manual-mode engine restarts, that `manualRenderingSampleTime` behaves as `_sampleBase` assumes, and that the identities hold after a rebuild. `main.m` has no reload caller today, so the risk is latent API behaviour rather than shipped app behaviour.

**Fix:** Add a reload stage to `--control main`: after one boundary, set `audioRingFrames=1024`, call `reloadImage:` and re-run to a short end. Then gate `engine_sample_time == produced`, `pending == 0` and a fresh capture equal to the reference prefix.

**Verification:** Needs a new native run. It cannot be observed headlessly.

### WR-05: The installed copy cap leaves 1,866 bytes of headroom

**File:** `tests/installed_consumer.py:26`
**Issue:** `TOTAL_CAP` was raised to 262,144. The canonical record and `--inventory-only` both measure 260,278 bytes, which leaves 0.7% headroom. The copied set includes `appkit_host.m` (33,049 B), `audio_sink.h` (17,265 B) and `audio_consumer.c` (22,045 B).

Any fix to a copied file, including WR-04 or IN-01/IN-02, can push the installed route over the cap (`copy_total_size`). That fails `installed_consumer` and every validator that depends on it, and forces another cap edit. The "Compact layout: the installed copy cap" comment in `audio_consumer.c:6` shows the cap is already shaping source style.

**Fix:** Set the cap with an explicit, documented margin (for example 327,680), or drop non-essential copied bytes. Re-run `--inventory-only` after any edit to a copied file.

**Verification:** Headless (`--inventory-only` is reader-only).

## Info

### IN-01: `invalidate` takes its final snapshot before stopping the engine

**File:** `src/host/macos/appkit_host.m:216-222`, `:238-241`
**Issue:** `_final` and `_finalPulled` are captured before `[_engine stop]`. In live mode, `pulledPCM` returns empty while the engine runs, so `_finalPulled` is always empty, and `_final` is read while the device thread is still pulling. The offline mode is unaffected.

Live teardown safety also relies on `[_engine stop]` being synchronous with the device IO proc before the ring is freed. That is the usual CoreAudio behaviour but is not documented by AVFAudio.

**Fix:** Move `[_engine stop]` before the two snapshots.

**Verification:** The reorder does not change offline behaviour, but `appkit_host.m` executes natively, so confirming it needs a native run. The live path is owner-only.

### IN-02: `audioExtraPull` is unbounded

**File:** `src/host/macos/appkit_host.m:189-194`; `appkit_host.h:43-50`
**Issue:** Ring size and capture limit are range-checked, but `pending + extra` is not. A large value wraps the `uint64_t` sum or spins the main thread through millions of 512-frame renders. The hook is automation-only.

**Fix:** Refuse values above `VS_HOST_AUDIO_RING_MAX_FRAMES` at open and reload, as the ring size is.

**Verification:** Needs a native run.

### IN-03: The counter snapshot is not consistent while a consumer runs

**File:** `src/host/macos/audio_sink.h:145-159`, `:277-280`
**Issue:** The consumer publishes `tail` before it increments `pulled`. `get_counters` reads `pulled` and then `pending`. During live output, `enqueued == pulled + pending` can therefore read short, even though the type comment says the snapshot is "for reports and identity checks". All gated uses (offline, main-thread consumer) are quiescent.

**Fix:** State that the identities hold only with the consumer quiescent. If live identities are ever needed, use a seqlock or a single packed atomic.

**Verification:** Headless (C header).

### IN-04: Several sub-gates cannot fail

**File:** `tests/appkit_audio_runner.py:294-296`; `tests/appkit_audio_smoke.m:494`; `tests/installed_consumer.py:174`; `tests/host_audio_sink_contract.c:725-734`
**Issue:**
- `engine_offset <= OFFSET_LIMIT` can never fail, because the smoke searches only offsets 0..16. The error bound does the real work.
- `bound = max(1, probe["max_error_lsb"])` allows 1 LSB on every frame even when the probe proved exact. The observed values are 0.
- `validate_audio(result, result["identities"])` compares the identities with themselves.
- `reference_helper` compares a buffer with itself, and its "never overwritten" claim for the short-capacity refusal is not checked.

**Fix:** Use `bound = probe["max_error_lsb"]`. Search offsets up to `OFFSET_LIMIT+1` so the offset gate can trip. Pass independent identities, or drop the identity half of the self-compare. Put a sentinel in the last frame before the short-capacity run.

**Verification:** Headless, except the smoke-side change, which needs a native run.

### IN-05: The nested `ctest --show-only` writes into the build tree under test

**File:** `tests/qualification_evidence_contract.py:572-575`
**Issue:** `test_resource_lock_groups` runs `ctest --test-dir <build> --show-only=json-v1` inside the canonical `ctest -j` run. `--show-only` rewrites `<build>/Testing/Temporary/LastTest.log`: in a scratch project it truncated a 635-byte log to 121 bytes. That is an unlocked build-tree write from a `vs_build_tree` test. The retained native and sanitize logs list all 40 tests and contain no NUL holes, so no damage has been observed.

**Fix:** Read the registry once in `check.py` before ctest, or export it at configure time. Alternatively, record why the write is safe.

**Verification:** Headless.

### IN-06: The audio digest tie is not tied to the current run

**File:** `CMakeLists.txt:490`; `tests/installed_consumer.py:590-601`
**Issue:** CTest `DEPENDS` orders tests but does not require the earlier one to pass. If `original_audio_game_contract` is excluded or fails, a stale `audio-digest.json` from an earlier run with the same image still satisfies `validate_audio_digest`. The canonical check requires both tests to pass, so there is no false overall pass.

**Fix:** Have the digest writer record `VS_CHECK_RUN_ID` and compare it here, or pair the two tests through `FIXTURES_SETUP` / `FIXTURES_REQUIRED`.

**Verification:** Headless.

### IN-07: Impossible-state guard — re-validating core constants

**File:** `src/host/macos/audio_sink.h:100`, `:177`; `src/host/macos/appkit_host.m:89`
**Category:** necessity
**Issue:**
- `read_frames_per_call == 0` and `> 4096` guard against a constant: `src/core.c:760` returns `VS_AUDIO_READ_FRAMES_PER_CALL` (256, `core.h:40`).
- `info.frames > scratch_frames` guards a state the `core.h:415-419` contract rules out. If it were ever hit, the core frames would already be consumed and lost uncounted, which contradicts the drain comment "no counter moved".

This is Info rather than Warning because the core is a separate module boundary, so the impossibility rests on its documented contract.

**Fix:** Keep the guards as documented assertions, or drop them. In either case, correct the drain comment.

**Verification:** Headless.

---

_Reviewed: 2026-11-25T21:20:00Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
