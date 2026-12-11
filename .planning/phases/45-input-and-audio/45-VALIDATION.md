---
phase: "45"
slug: "input-and-audio"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-11"
validated: "2026-12-11"
---

# Phase 45 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest 4.4.3 + the pinned Debian x86_64 Docker build; `tests/libretro_smoke.c` is a C `dlopen` harness that also links `libvirtuasaturn.a` for the reference instance |
| **Config file** | `CMakeLists.txt` (`VS_ENABLE_LIBRETRO`, smoke registration), `Dockerfile.libretro` |
| **Quick run command** | `./scripts/check.sh --headless` (macOS gate; machine unchanged, `VS_ENABLE_LIBRETRO` OFF) |
| **Full suite command** | `./scripts/check.sh --headless` plus `docker buildx build --platform linux/amd64 -f Dockerfile.libretro .` |
| **Libretro smoke command** | `ctest --test-dir build-libretro -R '^libretro_smoke$' --output-on-failure` |
| **Estimated runtime** | ~35–40 s native for the 3,590-run soak plus ~2 s other blocks; Docker build a few minutes |

---

## Sampling Rate

- **After every task commit:** `./scripts/check.sh --headless` for wrapper/test edits; the Docker smoke for `src/libretro.c`, `tests/libretro_smoke.c`, `CMakeLists.txt` or fixture changes.
- **After every plan wave:** both the macOS headless gate and the Docker smoke.
- **Before `/gsd-verify-work`:** both must be green.
- **Max feedback latency:** ~35–40 s local soak; Docker bounded to one build per relevant change.

---

## Per-Task Verification Map

> Task IDs are resolved when the planner creates PLAN.md; `validate-phase` reconciles this map at `verify:post`.

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 45-01-T1 | 01 | 1 | LIB-05 | T-45-01 | 13 descriptors; documented mapping; one poll and 13 queries per run; one event at current tick only when advanced | unit (smoke) | Docker smoke (`45-01a`) | ✅ | ✅ green |
| 45-01-T2 | 01 | 1 | LIB-05 | T-45-01 | Left/Right move, Saturn A (RetroPad B) collects, Start restarts; nine non-observed buttons do not alias; scheduling controls and reset bookkeeping | integration (smoke + reference) | Docker smoke (`45-01b`) | ✅ | ✅ green |
| 45-01-T3 | 01 | 1 | LIB-06 | T-45-02 | Per-chunk drain, FIFO empty, exactly 526 frames/run via batch; early stop submits only produced frames; batch > sample > discard | unit (smoke) | Docker smoke (`45-01c`) | ✅ | ✅ green |
| 45-02-T1 | 02 | 2 | LIB-06 | T-45-02 | 16-frame PCM byte-identical to the pinned WAV; 44.1 kHz header documented as a label | integration (smoke) | Docker smoke (`45-02a`) | ✅ | ✅ green |
| 45-02-T2 | 02 | 2 | LIB-06 | T-45-02 | 3,590-run soak: 1,888,340 frames, 3,590 batch calls, 3,590 video callbacks, no underrun/desync message | integration (soak) | Docker smoke (`45-02b`) | ✅ | ✅ green |
| 45-03-T1 | 03 | 3 | LIB-07 | T-45-03 | serialize 0/false, memory NULL/0 for all ids, cheats no-ops, `.info` flags false; reset reload still 526/run | unit (smoke) | Docker smoke (`45-03a`) | ✅ | ✅ green |
| 45-03-T2 | 03 | 3 | LIB-05, LIB-06 | T-45-01, T-45-02 | Deterministic-source scan (no sleep/clock calls) registered as CTest and run by Docker; PASS line observable | static + integration | Docker smoke (`45-03b`) | ✅ | ✅ green |
| 45-03-T3 | 03 | 3 | LIB-05, LIB-06, LIB-07 | — | Docs Phase 45 section and honest limits; both stale sample-discard sentences removed | docs | delta-anchored grep chain + `./scripts/check.sh --headless` | ✅ | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Negative Controls (required)

| Control | Expected observation |
|---------|----------------------|
| Poll twice | `g_input_polls > runs`; equality assertion fails |
| Query count not 13 | `g_input_state_calls != 13 * runs`; equality assertion fails |
| Wall-clock sleep in the wrapper | source scan finds `sleep`/`nanosleep`/`clock_gettime`/`gettimeofday`/`time(`; scan fails |
| Duplicate timestamp attempted | machine-level control returns `VS_INVALID_ARGUMENT`; wrapper sequence produces no refusal message |
| Stalled guest (SLEEP image) | 1 tick/run while scheduling, 0 frames, no batch call; no refusal message |
| Early stop / zero image | 1 tick, 0 frames, no batch call; one fault message for the zero image |
| FIFO left non-empty | a later run submits >526 or advance returns `VS_NOT_READY`; exact-526 fails |
| Over-submission / fabricated samples | per-run frames != 526 on a full run; assertion fails |
| Batch callback missing | 526 per-sample calls; no batch call |
| Both audio callbacks missing | no callback, no crash; next run with batch restored submits exactly 526 |
| Memory id not handled | `retro_get_memory_data(id) != NULL` or size != 0; all-id loop fails |
| Serialize buffer written | pattern buffer changes; assertion fails |
| Unsupported capability faked | `.info` flag or runtime return contradicts the declaration; assertion fails |

---

## Wave 0 Requirements

- [x] Extend `tests/libretro_smoke.c`: descriptor table, record oracle and frame equality, 16-frame audio capture and WAV comparison, 3,590-run soak, SLEEP/zero-image early-stop controls, callback fallback/discard, all-id memory, serialize-buffer, cheat and `.info` controls.
- [x] Add the 16-frame WAV fixture under `tests/fixtures/audio-four-cell-game/` with a provenance note and SHA-256 pin in `CMakeLists.txt`.
- [x] Update `CMakeLists.txt` to pass the WAV and `.info` paths and raise `libretro_smoke` `TIMEOUT` to 300.
- [x] Add the deterministic-source scan (no sleep/clock calls) as a CTest `-P` script or Docker step.
- [x] Update `docs/libretro-core.md` and `virtuasaturn_libretro.info`.
- [x] No machine change, no `scripts/check.py` change, no macOS target change, no `Dockerfile.libretro` change if the WAV is committed.

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Real RetroArch / Steam Deck input and audio | LIB-05, LIB-06 (frontend path) | The frontend and Deck are owner hardware; the dlopen smoke proves the ABI and callbacks, not RetroArch's loader or audio device | Load the core and `demo.vsimg`; press Left/Right, RetroPad B (labeled "A"), Start; expect movement, collection, restart and audio without drift |

---

## Validation Sign-Off

- [x] All tasks have `<automated>` verify or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [x] Feedback latency acceptable
- [x] `nyquist_compliant: true` set after validate-phase

**Approval:** validated 2026-12-11 — LIB-05/LIB-06/LIB-07 covered by the pinned Docker smoke (input record oracle, 526-frame/run, bit-exact WAV, 3,590-run soak, capability refusals) and the registered no-wall-clock scan; the 62-test macOS headless gate is unchanged.

## Validation Audit 2026-12-11

| Metric | Count |
|---|---|
| Gaps found | 0 |
| Resolved | 0 |
| Escalated | 0 |
