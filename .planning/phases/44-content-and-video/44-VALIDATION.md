---
phase: "44"
slug: "content-and-video"
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-12-11"
---

# Phase 44 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest 4.4.3 + Python 3 `unittest`; `tests/libretro_smoke.c` is a C `dlopen` harness inside the pinned Debian x86_64 Docker build |
| **Config file** | `CMakeLists.txt` (`VS_ENABLE_LIBRETRO`, smoke registration), `Dockerfile.libretro`, `.dockerignore` |
| **Quick run command** | `./scripts/check.sh --headless` (macOS gate; machine unchanged, `VS_ENABLE_LIBRETRO` OFF) |
| **Full suite command** | `./scripts/check.sh --headless` plus `docker buildx build --platform linux/amd64 -f Dockerfile.libretro .` |
| **Libretro smoke command** | `ctest --test-dir build-libretro -R '^libretro_smoke$' --output-on-failure` |
| **Estimated runtime** | ~35 s macOS headless; Docker build a few minutes |

---

## Sampling Rate

- **After every task commit:** `./scripts/check.sh --headless` for wrapper/test edits; the Docker smoke for libretro changes.
- **After every plan wave:** both the macOS headless gate and the Docker smoke.
- **Before `/gsd-verify-work`:** both must be green.
- **Max feedback latency:** ~60 s local headless; Docker bounded to one build per relevant change.

---

## Per-Task Verification Map

> Task IDs are resolved when the planner creates PLAN.md; `validate-phase` reconciles this map against the actual task list at `verify:post`.

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 44-01-T1 | 01 | 1 | LIB-03 | T-44-01 | Valid `.vsimg` creates/loads a profile-5 instance and renders the demo | integration (Docker smoke) | `ctest --test-dir build-libretro -R '^libretro_smoke$'` | ❌ W0 | ⬜ pending |
| 44-01-T2 | 01 | 1 | LIB-03 | T-44-01 | 65,537-byte, odd, non-`.vsimg`, empty and NULL inputs rejected with a message and no crash | unit (smoke) | same | ❌ W0 | ⬜ pending |
| 44-01-T3 | 01 | 1 | LIB-03 | T-44-01 | 65,536-byte boundary accepted; a 2-byte zero image faults without crashing | unit (smoke) | same | ❌ W0 | ⬜ pending |
| 44-02-T1 | 02 | 2 | LIB-04 | T-44-02 | Each `retro_run` advances 269,312 ticks in <=4,096 chunks and drains the FIFO | integration (smoke + reference instance) | same | ❌ W0 | ⬜ pending |
| 44-02-T2 | 02 | 2 | LIB-04 | T-44-02 | One `retro_video_refresh` per run at 320x224 pitch 640 | unit (smoke) | same | ❌ W0 | ⬜ pending |
| 44-02-T3 | 02 | 2 | LIB-04 | T-44-02 | RGB555_BE -> RGB565 is pixel-exact vs an independent reference | integration (smoke) | same | ❌ W0 | ⬜ pending |
| 44-02-T4 | 02 | 2 | LIB-04 | T-44-02 | No-new-composition runs duplicate the previous frame; before the first the frame is black | unit (smoke) | same | ❌ W0 | ⬜ pending |
| 44-02-T5 | 02 | 2 | LIB-04 | T-44-02 | Reset reloads the image and restarts the demo | unit (smoke) | same | ❌ W0 | ⬜ pending |
| 44-02-T6 | 02 | 2 | LIB-04 | T-44-02 | A guest fault stops advancing, keeps the last frame and reports once | unit (smoke) | same | ❌ W0 | ⬜ pending |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [ ] Extend `tests/libretro_smoke.c` with the demo load, run, compare, duplication, reset and fault assertions.
- [ ] Add `tests/fixtures/audio-four-cell-game/demo.vsimg` with a SHA-256 provenance check (recommended), or add a Docker toolchain builder stage.
- [ ] Update `CMakeLists.txt` to pass the fixture path and raise the smoke timeout.
- [ ] No `Dockerfile.libretro` change: the committed fixture is already inside the build context via `COPY . .`.
- [ ] Update `docs/libretro-core.md` for Phase 44 behavior and limits.
- [ ] No new test framework: CTest and the existing Docker recipe cover it.

---

## Negative Controls (required)

| Control | Expected observation |
|---------|----------------------|
| 65,537-byte image | `retro_load_game` false; message; no instance; no crash |
| Odd-length image (3 bytes) | `retro_load_game` false; message |
| Non-`.vsimg` path (`smoke.bin`) | `retro_load_game` false; message |
| Empty size / NULL data / NULL game | `retro_load_game` false; message |
| Frontend rejects RGB565 | `retro_load_game` false; message (closes Phase 43 IN-09) |
| 2-byte zero image | First run: one video callback, black frame, one fault message; second run: one callback, no new message; exit 0 |
| No-new-composition run | Frame byte-identical to the previous run |
| Before-first run | Frame all zero |
| Reset after fault | Fault cleared; next run faults again with a new message |
| 32 chunks without draining (throwaway instance) | 33rd `vs_instance_advance` returns `VS_NOT_READY` (proves why per-chunk drain is required) |

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Real RetroArch / Steam Deck load | LIB-03/LIB-04 (frontend path) | The frontend and Deck are owner hardware; the dlopen smoke proves the ABI and callbacks, not RetroArch's loader | Load the core in RetroArch and start `demo.vsimg`; expect the authored four-cell demo with a black first frame |

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Feedback latency acceptable
- [ ] `nyquist_compliant: true` set after validate-phase

**Approval:** pending
