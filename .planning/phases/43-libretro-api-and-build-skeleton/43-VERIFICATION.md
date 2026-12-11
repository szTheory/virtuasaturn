---
phase: 43-libretro-api-and-build-skeleton
verified: 2026-12-11T01:07:23Z
status: human_needed
score: 13/14 must-haves verified
covered_files: [".dockerignore", ".planning/phases/43-libretro-api-and-build-skeleton/43-01-PLAN.md", ".planning/phases/43-libretro-api-and-build-skeleton/43-01-SUMMARY.md", ".planning/phases/43-libretro-api-and-build-skeleton/43-02-PLAN.md", ".planning/phases/43-libretro-api-and-build-skeleton/43-02-SUMMARY.md", "CMakeLists.txt", "Dockerfile.libretro", "NOTICE", "docs/libretro-core.md", "scripts/verify_libretro_artifact.sh", "src/libretro.c", "src/libretro.map", "tests/libretro_smoke.c", "third_party/libretro/LICENSE", "third_party/libretro/README.md", "third_party/libretro/libretro.h", "virtuasaturn_libretro.info"]
covered_digest: "v4:sha256:4a522333def39c1086d5dd80b546162bd7153fadb9ab9cd58815b5038199b4f2"
behavior_unverified: 0
overrides_applied: 0
human_verification:
  - test: "Load the built core in a real RetroArch (native Linux or the Steam Deck Flatpak) and start a trivial .vsimg."
    expected: "RetroArch lists 'VirtuaSaturn (direct-load)', loads virtuasaturn_libretro.so, and presents a black 320x224 frame."
    why_human: "A real RetroArch/Deck is the owner's hardware and is not available here. The dlopen smoke test proves the exported ABI, metadata, negotiation, admission and callback behavior, but it cannot observe RetroArch's own core-discovery and loader path."
---

# Phase 43: Libretro API and build skeleton Verification Report

**Phase Goal:** A Linux x86_64 `virtuasaturn_libretro.so` that RetroArch can load, with all 25 libretro exports, a vendored MIT `libretro.h` and notice, the CMake shared-library target, the `.info` file, a pinned Docker build and a dlopen smoke test.
**Verified:** 2026-12-11T01:07:23Z
**Status:** human_needed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| #   | Truth   | Status     | Evidence       |
| --- | ------- | ---------- | -------------- |
| 1 | The artifact exports exactly the 25 required `retro_*` symbols with no `vs_*` leakage, has the unversioned SONAME `virtuasaturn_libretro.so`, and links libc only. | ✓ VERIFIED | `src/libretro.c` has exactly 25 `RETRO_API` definitions; `src/libretro.map` has the same 25 in `global:` + `local: *;`; `scripts/verify_libretro_artifact.sh` asserts the exact sorted set, no `vs_*`, the SONAME and the libc/loader-only dependency set. Recorded post-fix Docker run reports `artifact: PASS` (43-REVIEW-FIX.iter2.md). Not independently re-run (see Observation Boundaries). |
| 2 | `retro_get_system_info` reports `VirtuaSaturn`, `0.1.0`, `vsimg`, `need_fullpath=false`, `block_extract=false`. | ✓ VERIFIED | `src/libretro.c:107-118`; smoke test asserts each field (`tests/libretro_smoke.c:134-146`). |
| 3 | `retro_get_system_av_info` reports 320x224 base and max, aspect 0, 59.83 fps and `526 * 59.83` sample rate. | ✓ VERIFIED | `src/libretro.c:120-133`; smoke test asserts each value (`tests/libretro_smoke.c:148-162`). |
| 4 | `retro_load_game` negotiates `SET_PIXEL_FORMAT` (RGB565) and `SET_INPUT_DESCRIPTORS` (one port-0 digital pad). | ✓ VERIFIED | `src/libretro.c:56-68,218-221`; the descriptor table is 13 port-0 `RETRO_DEVICE_JOYPAD` entries + terminator (`src/libretro.c:39-54`); smoke observes both commands (`tests/libretro_smoke.c:65-90,285-287`). The test asserts descriptor *count* >= 13, not each port/device/id (IN-07). |
| 5 | Each `retro_run` polls input and calls the video callback exactly once with a black 320x224 RGB565 frame at pitch 640; no audio callbacks. | ✓ VERIFIED | `src/libretro.c:245-253`; smoke runs two frames and asserts count, shape, pitch, all-zero pixels, poll >= 2 and zero audio calls (`tests/libretro_smoke.c:297-315`). |
| 6 | A real RetroArch / Steam Deck frontend loads the core and presents the black frame. | ? UNCERTAIN (human) | The ABI, `.info`, SONAME and dlopen path are proven, but no real frontend run was observed. See Human Verification. |
| 7 | `libretro.h` is vendored under `third_party/libretro/` with MIT text, source URL, commit, retrieval date and SHA-256; root `NOTICE` carries the MIT notice. | ✓ VERIFIED | Header SHA-256 `469b0fbe…f9da` matches `third_party/libretro/README.md:12`; header carries the 2010-2024 RetroArch copyright and `RETRO_API_VERSION 1`; `LICENSE` contains the MIT permission text; `NOTICE` names `libretro.h`, the copyright and `MIT License; see third_party/libretro/LICENSE`. |
| 8 | `virtuasaturn_libretro.info` declares Apache-2.0, `vsimg` only, `savestate=false`, `cheats=false`, `memory_descriptors=false`, `needs_fullpath=false`, `supports_no_game=false`. | ✓ VERIFIED | `virtuasaturn_libretro.info:5-25`; no disc-container extension and no `supports_no_game=true`. |
| 9 | A pinned Debian x86_64 Docker recipe builds reproducibly with PIC, the version script and no SOVERSION; two clean builds are byte-identical. | ✓ VERIFIED | `Dockerfile.libretro:6` pins the base digest; PIC + version script + `PREFIX ""` with no SOVERSION in `CMakeLists.txt:73-95`; recipe builds `build-libretro` and `build-repro` with identical flags, strips both and `cmp`s them (`Dockerfile.libretro:22-45`). Recorded post-fix run reports `reproducible build: PASS`. |
| 10 | The smoke test dlopens the `.so`, resolves all 25 symbols, `retro_api_version()` is 1, loads a trivial 2-byte `.vsimg`, and runs two frames. | ✓ VERIFIED | `tests/libretro_smoke.c:230-333` resolves 25 names via `dlsym`, asserts api version 1, loads `{0,0}` as `smoke.vsimg` and runs two frames. Recorded post-fix Docker run reports `libretro_smoke` passed. |
| 11 | `.vsimg` admission rejects null, empty, oversized (>65,536), odd and non-`.vsimg` inputs without crashing, and accepts a 2-byte even image. | ✓ VERIFIED | `src/libretro.c:200-227`; smoke exercises NULL, NULL data, size 0, 65,537, odd size 3 and `smoke.bin`, then a valid 2-byte load (`tests/libretro_smoke.c:181-214`). The exact 65,536 accept boundary is not separately exercised (IN-07), but the source admits `size == capacity`. |
| 12 | Serialize, memory, cheat and special-load calls return the honest 0/false/NULL values. | ✓ VERIFIED | `src/libretro.c:229-307`; smoke asserts all of them (`tests/libretro_smoke.c:317-325`). |
| 13 | `VS_ENABLE_LIBRETRO` is optional and default OFF; the smoke test registers only when ON; existing static-library and macOS targets build and pass unchanged; `scripts/check.py` and the machine sources are unchanged. | ✓ VERIFIED | `CMakeLists.txt:16` option default OFF; target guarded by `if(VS_ENABLE_LIBRETRO)` (`:66-95`); test guarded by `if(VS_ENABLE_LIBRETRO AND UNIX AND NOT APPLE)` (`:1059-1068`); `git diff --quiet HEAD` clean for `scripts/check.py` and the six machine sources; headless gate ran 62 tests, 0 failed, with no `libretro_smoke` in the selection. |
| 14 | `docs/libretro-core.md` documents the Linux and Docker builds, the install layout and the honest Phase 43 limits. | ✓ VERIFIED | `docs/libretro-core.md` contains `VS_ENABLE_LIBRETRO=ON`, `Dockerfile.libretro`, `virtuasaturn_libretro.info`, `vsimg`, `need_fullpath`, `320x224`, the black-frame limit, the no-retail-disc/no-BIOS limit, profile-5-only and the no-savestate/cheats/memory-descriptor limits. |

**Score:** 13/14 truths verified (0 present, behavior-unverified); 1 truth routes to human verification.

### Required Artifacts

| Artifact | Expected    | Status | Details |
| -------- | ----------- | ------ | ------- |
| `third_party/libretro/libretro.h` | Vendored MIT API header | ✓ VERIFIED | 10,164 lines; `RETRO_API_VERSION 1`; SHA-256 matches the provenance record. |
| `third_party/libretro/LICENSE` | MIT text | ✓ VERIFIED | Contains the MIT permission text. |
| `third_party/libretro/README.md` | Provenance record | ✓ VERIFIED | Source URL, 40-hex commit, retrieval date, SHA-256, Debian digest, verification date, apt-pinning caveat. |
| `src/libretro.c` | 25 exports + skeleton lifecycle | ✓ VERIFIED | 307 lines; exactly 25 `RETRO_API` definitions; no `main`. |
| `src/libretro.map` | Version script exposing only 25 symbols | ✓ VERIFIED | 25 `global:` names + `local: *;`; matches header and source sets. |
| `tests/libretro_smoke.c` | dlopen smoke harness | ✓ VERIFIED | 335 lines; dlopen/dlsym, metadata, negotiation, admission, two frames, teardown. |
| `Dockerfile.libretro` | Pinned build + smoke + repro + artifact + install | ✓ VERIFIED | Digest-pinned; `cmake --fresh`; `ctest --no-tests=error`; two clean trees; strip + `cmp`; artifact script; install-tree check. |
| `.dockerignore` | Build-context filter | ✓ VERIFIED | Excludes `.git/`, `build*/`, `.planning/`, `.claude/`, `**/.DS_Store`. |
| `CMakeLists.txt` | Optional target, version script, install, test | ✓ VERIFIED | Option OFF; Linux-only guard; PIC; `-fvisibility=hidden`; version script; `.so` and `.info` install; test registration. |
| `virtuasaturn_libretro.info` | RetroArch metadata | ✓ VERIFIED | Required keys and honest description present. |
| `NOTICE` | Apache-2.0 + vendored MIT notice | ✓ VERIFIED | MIT notice for `libretro.h` appended. |
| `scripts/verify_libretro_artifact.sh` | nm/readelf/ldd assertions | ✓ VERIFIED | Executable (`0755`); exact 25-name set; no `vs_*`; SONAME; libc/loader-only. |
| `docs/libretro-core.md` | Build/install/limits doc | ✓ VERIFIED | All required strings and honest limits present. |

### Key Link Verification

| From | To  | Via | Status | Details |
| ---- | --- | --- | ------ | ------- |
| `CMakeLists.txt` | `src/libretro.map` | `target_link_options -Wl,--version-script` | ✓ WIRED | `CMakeLists.txt:88-89`. |
| `CMakeLists.txt` | `src/libretro.c` | `add_library(virtuasaturn_libretro SHARED ...)` | ✓ WIRED | `CMakeLists.txt:76-77`. |
| `tests/libretro_smoke.c` | built `.so` | `dlopen(argv[1])` + `dlsym` for 25 symbols | ✓ WIRED | `tests/libretro_smoke.c:230,236-260`. |
| `Dockerfile.libretro` | `tests/libretro_smoke.c` | `ctest -R '^libretro_smoke$' --no-tests=error` | ✓ WIRED | `Dockerfile.libretro:30-32`. |
| `CMakeLists.txt` | `virtuasaturn_libretro.info` | `install(FILES ... DESTINATION .../libretro/info)` | ✓ WIRED | `CMakeLists.txt:93-94`. |
| `NOTICE` | `third_party/libretro/LICENSE` | MIT notice line naming the vendored license | ✓ WIRED | `NOTICE` last three lines. |
| `Dockerfile.libretro` | `scripts/verify_libretro_artifact.sh` | `sh scripts/verify_libretro_artifact.sh` on the stripped `.so` | ✓ WIRED | `Dockerfile.libretro:46`. |
| `scripts/check.py` | `CMakeLists.txt` | libretro test excluded from REQUIRED/HEADLESS/NATIVE | ✓ WIRED | 0 `libretro_smoke` occurrences in `scripts/check.py`; headless selection omits it. |

### Data-Flow Trace (Level 4)

N/A — the phase has no rendered data path. `retro_run` presents a deliberately static zeroed `uint16_t[320*224]` buffer; Phase 44 replaces it with the profile-5 machine frame. The smoke test confirms the frame is black at the correct shape and pitch, so the static source is the intended Phase 43 behavior, not a disconnected data flow.

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| `src/libretro.c` compiles cleanly under the project warning policy | `clang -std=c17 -Wall -Wextra -Wpedantic -Werror -fsyntax-only -Ithird_party/libretro -Iinclude src/libretro.c` | no diagnostics | ✓ PASS |
| `tests/libretro_smoke.c` compiles cleanly | `clang -std=c17 -Wall -Wextra -Wpedantic -Werror -fsyntax-only -Ithird_party/libretro tests/libretro_smoke.c` | no diagnostics | ✓ PASS |
| macOS headless gate stays green with libretro OFF | `./scripts/check.sh --headless` | `status: pass`; 62 tests, 0 failed, 0 skipped; `libretro_smoke` absent from the selection | ✓ PASS |
| Pinned Linux Docker build + smoke + repro + artifact + install | `docker buildx build --platform linux/amd64 -f Dockerfile.libretro .` | Not re-run here (scope). Recorded post-fix evidence: `libretro_smoke` passed, `reproducible build: PASS`, `artifact: PASS`, `install layout: PASS`. | ? SKIP — recorded evidence only |

### Probe Execution

N/A — no probes are declared by the plans and this is not a migration/CLI phase.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ---------- | ----------- | ------ | -------- |
| LIB-01 | 43-01, 43-02 | Linux x86_64 `.so` exports all 25 symbols; `nm -D` exact set; `readelf -d` SONAME; `ldd` libc only. | ✓ SATISFIED | Source/map/artifact-script sets match; recorded `artifact: PASS`. |
| LIB-02 | 43-01 | System/AV info, `.vsimg`, 320x224 RGB565 and derived frame rate; environment negotiates pixel format and input descriptors. | ✓ SATISFIED | `src/libretro.c` metadata + negotiation; smoke assertions; recorded pass. |
| LIB-08 | 43-01, 43-02 | Pinned Linux x86_64 Docker recipe builds reproducibly; smoke dlopens, checks 25 exports and loads a trivial `.vsimg`. | ✓ SATISFIED | `Dockerfile.libretro` + `tests/libretro_smoke.c` + `scripts/verify_libretro_artifact.sh`; recorded `reproducible build: PASS` and smoke pass. |

No orphaned requirements: REQUIREMENTS.md maps exactly LIB-01, LIB-02 and LIB-08 to Phase 43.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
| ---- | ---- | ------- | -------- | ------ |
| — | — | No `TBD`/`FIXME`/`XXX`/`TODO`/`HACK`/`PLACEHOLDER` debt markers in phase-modified files | ℹ️ Info | Debt-marker gate clean. |
| — | — | No empty/stub exports; the static black frame is the intended skeleton behavior | ℹ️ Info | Not a stub. |

**Review findings assessment (9 Info, 0 critical, 0 warning).** The iteration-2 re-review found 0 critical/0 warning; 9 Info findings remain open in `43-REVIEW-DISPOSITION.md`. None blocks the phase goal:

- IN-01 (inert Phase 43 state) and IN-02 (empty controller no-op) are intentional scaffolding for Phases 44/45.
- IN-03 (`retro_deinit` clears callbacks) is a robustness nit; the smoke test's double-deinit does not crash and the frontend re-registers callbacks per the libretro contract.
- IN-04 (`-O2` overridden by Release `-O3`) is cosmetic; both Docker trees use identical flags, so reproducibility is unaffected.
- IN-05 (docs rely on the default rather than asserting `VS_ENABLE_LIBRETRO=OFF`) is a documentation-precision nit. The observed `build/headless` gate passed with 62 tests and no `libretro_smoke`; `scripts/check.py` is intentionally unchanged per the phase constraint.
- IN-06 (docs wording) and IN-08 (NULL-suffix comment) are documentation nits.
- IN-07 (smoke coverage gaps: 65,536 accept boundary, descriptor port/device/id contents, unused `<stdlib.h>`) is a test-strength warning, not a must-have failure: the source plainly implements the behavior and the smoke test asserts the primary paths.
- IN-09 (RGB565-rejection branch untested) leaves a defensive negative path without an automated control; it does not weaken any verified must-have truth.

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
|-----------|-----------|--------|---------|----------|-----------------|---------|
| `tests/libretro_smoke.c` | LIB-01, LIB-02, LIB-08 | yes | 0 | none | Behavioral (dlopen, 25 symbols, exact metadata, pixel/pitch, admission, two frames, teardown) | Adequate; minor gaps (IN-07) |

**Disabled tests on requirements:** 0.
**Circular patterns detected:** 0 (expected values are the libretro contract constants, not outputs of the system under test).
**Insufficient assertions:** 1 minor — descriptor contents and the exact 65,536 accept boundary are not asserted → WARNING, not a blocker.

### Decision Coverage

No trackable decisions in CONTEXT.md (the decisions are prose bullets, not D-NN ids).

### Human Verification Required

### 1. Real RetroArch / Steam Deck core load

**Test:** Install `virtuasaturn_libretro.so` and `virtuasaturn_libretro.info` into a real RetroArch (native Linux or the Deck Flatpak) core/core-info directories and load a trivial `.vsimg`.
**Expected:** RetroArch lists "VirtuaSaturn (direct-load)", loads the core without an ABI error, and presents a black 320x224 frame.
**Why human:** A real frontend and Deck are the owner's hardware and are not available. The dlopen smoke test proves the exported ABI, metadata, negotiation, admission and callback behavior, but it cannot observe RetroArch's own core-discovery and loader path.

### Gaps Summary

No gaps found. All 13 code-observable must-have truths are verified, and the only outstanding item is the manual real-frontend load. The phase goal is achieved in code: the vendored MIT header and notice, the 25-export wrapper, the linker version script, the optional CMake shared target, the `.info`, the pinned Docker recipe and the dlopen smoke test are all present, wired and consistent with each other. The nine open Info findings are non-blocking quality/documentation nits and should not prevent moving to Phase 44.

### Observation Boundaries

- I did not re-run the Docker build (the caller scoped it out as unbounded). The Linux-only evidence (smoke pass, byte-identical double build, artifact ABI, install layout) is the recorded post-fix run in `43-REVIEW-FIX.iter2.md`, cross-checked against the recipe and smoke-test source. A recorded pass establishes only what that run observed.
- I did not re-fetch `libretro.h` from upstream. The local file's SHA-256 matches the recorded provenance; upstream identity at commit `ae22debd…` was not independently re-resolved.
- I did not observe a real RetroArch/Steam Deck load; that is the human verification item above.
- The macOS headless gate result is a non-canonical headless record, not the native/canonical qualification.

---

_Verified: 2026-12-11T01:07:23Z_
_Verifier: Claude (gsd-verifier)_
