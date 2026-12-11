---
phase: "43"
slug: "libretro-api-and-build-skeleton"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-10"
validated: "2026-12-11"
---

# Phase 43 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest 4.4.3 + Python 3 `unittest`; libretro smoke test in a pinned Debian x86_64 Docker build |
| **Config file** | `CMakeLists.txt` (`VS_ENABLE_LIBRETRO` option), `scripts/check.py` (headless selection, unchanged) |
| **Quick run command** | `./scripts/check.sh --headless` (macOS gate must stay green; libretro target OFF) |
| **Libretro build** | `docker build -f Dockerfile.libretro -t virtuasaturn-libretro .` then run the smoke test inside the image |
| **Estimated runtime** | ~60 s macOS headless; Docker build a few minutes (first pull) |

---

## Sampling Rate

- **After every task commit:** Run the focused build/test for that task (macOS `./scripts/check.sh --headless` for source changes; Docker smoke for libretro changes)
- **After every plan wave:** Run both the macOS headless gate and the Linux libretro smoke test
- **Before `/gsd-verify-work`:** Both must be green

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 43-01-01 | 01 | 1 | LIB-01, LIB-02 | T-43-01..T-43-03 | All 25 exports, no `vs_*` leakage; system/AV info correct; optional symbols honest | dlopen smoke (Linux) | Docker smoke test resolves 25 symbols and checks info | ✅ | ✅ green |
| 43-01-02 | 01 | 1 | LIB-01, LIB-02 | T-43-04 | Optional CMake target, version script, `.info`, MIT notice; existing targets unchanged | build + macOS gate | `./scripts/check.sh --headless` and `cmake -DVS_ENABLE_LIBRETRO=ON` build | ✅ | ✅ green |
| 43-01-03 | 01 | 1 | LIB-08 | T-43-05 | Pinned Docker build reproducible; smoke loads a trivial `.vsimg` and presents two frames | integration | Docker build + smoke exit 0 | ✅ | ✅ green |
| 43-02-01 | 02 | 2 | LIB-01, LIB-08 | T-43-05 | `.info` metadata, MIT notice and provenance record; `.info` install rule | static checks | `test -f virtuasaturn_libretro.info` + key greps + README/CMake provenance greps | ✅ | ✅ green |
| 43-02-02 | 02 | 2 | LIB-08 | T-43-05, T-43-06 | Reproducible pinned build; exactly 25 exports, no `vs_*`, libc only, unversioned SONAME, populated install tree | integration | Docker build + `scripts/verify_libretro_artifact.sh` | ✅ | ✅ green |
| 43-02-03 | 02 | 2 | LIB-08 | T-43-05 | Build/install/limits doc present; macOS gate unchanged | docs + macOS gate | `test -f docs/libretro-core.md` + doc greps + `./scripts/check.sh --headless` | ✅ | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [x] `third_party/libretro/libretro.h` + MIT text; `NOTICE` update
- [x] `src/libretro.c` (25 exports, skeleton), `src/libretro.map`
- [x] `virtuasaturn_libretro.info`
- [x] `tests/libretro_smoke.c` and the Docker smoke harness
- [x] `Dockerfile.libretro`

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| RetroArch loads the core on a real Deck | LIB-08/REL-01 | The Deck is the owner's hardware; the Linux smoke test proves the ABI but not RetroArch's UI | Install the `.so` + `.info` in RetroArch and load a trivial `.vsimg`; report the result |

*The Deck load is the only manual step; the ABI and build are automated.*

---

## Validation Sign-Off

- [x] All tasks have `<automated>` verify or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [x] Feedback latency acceptable
- [x] `nyquist_compliant: true` set after validate-phase

**Approval:** validated 2026-12-11 — LIB-01/LIB-02/LIB-08 covered by the Docker dlopen smoke test, `scripts/verify_libretro_artifact.sh`, the double reproducible Docker build, and the unchanged 62-test macOS headless gate.

## Validation Audit 2026-12-11

| Metric | Count |
|---|---|
| Gaps found | 0 |
| Resolved | 0 |
| Escalated | 0 |
