---
phase: 43-libretro-api-and-build-skeleton
plan: 02
subsystem: libretro-core-packaging
tags: [libretro, retroarch, metadata, notice, mit, docker, reproducible, symbols]

# Dependency graph
requires:
  - phase: 43-libretro-api-and-build-skeleton
    provides: loadable core skeleton, vendored header, Docker recipe and dlopen smoke test (43-01)
provides:
  - RetroArch `.info` metadata with the `.info` install rule
  - root NOTICE extended with the vendored MIT libretro.h notice
  - pinned Debian digest and header/artifact provenance record
  - artifact ABI and dependency assertion script
  - reproducible double Docker build with stripped byte comparison
  - build/install/honest-limits documentation
affects: [44-content-and-video, 45-input-and-audio, 46-packaging-and-release]

actuals:
  tokens: 2926
  tasks: 3
  commits: 3
plan_head_before: 25cbaf598472f307b20d497a3cf9d9736800e899
plan_head_after: c4d0b6dc15376bbadd5c2c012cd40406af603731

tech-stack:
  added: []
  patterns: [pinned-digest reproducible Docker build, nm/readelf/ldd artifact gate, .info metadata install]

key-files:
  created:
    - virtuasaturn_libretro.info
    - scripts/verify_libretro_artifact.sh
    - docs/libretro-core.md
  modified:
    - CMakeLists.txt
    - NOTICE
    - third_party/libretro/README.md
    - Dockerfile.libretro

key-decisions:
  - "Declare need_fullpath=false with vsimg only, and savestate/cheats/memory_descriptors false"
  - "Require byte-identical stripped .so files from two clean trees built with the same -Wl,--build-id=none policy"
  - "Assert exactly the 25 retro_* dynamic exports and no vs_* leakage in the stripped artifact"

patterns-established:
  - "Artifact gate: file/readelf -d/nm -D --defined-only/ldd on the stripped .so inside the pinned image"
  - "Reproducibility: two build trees with identical flags, strip both, cmp, then check the installed tree"

requirements-completed: [LIB-01, LIB-08]

duration: ~5min
completed: 2026-12-11
status: complete
---

# Phase 43 Plan 02: Core metadata, artifact proof and documentation Summary

**RetroArch `.info` metadata with its install rule, the vendored MIT notice, a pinned-provenance record, an nm/readelf/ldd artifact gate, a byte-identical double Docker build, and honest build/install/limit documentation.**

## Performance

- **Duration:** ~5 min
- **Started:** 2026-12-11T00:17:28Z
- **Completed:** 2026-12-11T00:22:44Z
- **Tasks:** 3
- **Files modified:** 7 (3 created, 4 modified)

## Accomplishments

- Added `virtuasaturn_libretro.info` declaring Apache-2.0, `vsimg` only,
  `savestate`/`cheats`/`memory_descriptors` false, `needs_fullpath=false` and
  `supports_no_game=false`, with a description naming the direct-load profile
  and the no-retail-disc/no-BIOS limits.
- Added the `.info` install rule to `${CMAKE_INSTALL_DATADIR}/libretro/info`.
- Extended `NOTICE` with the vendored `libretro.h` MIT notice and recorded the
  pinned Debian digest, retrieval date and artifact verification date in
  `third_party/libretro/README.md`.
- Added `scripts/verify_libretro_artifact.sh`, which fails unless the artifact
  is an ELF 64-bit x86-64 shared object with SONAME
  `virtuasaturn_libretro.so`, exactly the 25 `retro_*` dynamic exports, no
  `vs_*` leakage, and only libc plus the dynamic loader as dependencies.
- Extended `Dockerfile.libretro` to build a second clean `build-repro` tree
  with identical flags and `-Wl,--build-id=none`, strip both outputs, `cmp`
  them, run the smoke test, run the artifact script and check the installed
  tree.
- Added `docs/libretro-core.md` with the Linux and Docker build commands, the
  install/launch paths and the honest Phase 43 limits.
- Kept `scripts/check.py` and the machine sources unchanged; the macOS headless
  gate stays green at 62 tests with `VS_ENABLE_LIBRETRO` off.

## Task Commits

Each task was committed atomically:

1. **Task 1: Core metadata, MIT notice and provenance record** - `74c4608` (feat)
2. **Task 2: Artifact assertions and reproducible Docker build** - `06658b1` (feat)
3. **Task 3: Build/install documentation and macOS gate preservation** - `c4d0b6d` (docs)

**Plan metadata:** committed after this SUMMARY (docs: complete 43-02 plan)

## Verification Evidence

- **Task 1:** the `.info`/NOTICE/README/CMake grep chain passed.
- **Task 2:** `docker buildx build --platform linux/amd64 ...` reported
  `libretro_smoke: PASS`, `reproducible build: PASS`, `artifact: PASS` and
  `install layout: PASS`; the installed tree contained both
  `libretro/virtuasaturn_libretro.so` and
  `share/libretro/info/virtuasaturn_libretro.info`.
- **Task 3:** `./scripts/check.sh --headless` passed with 62 tests and zero
  failures; `git diff --quiet HEAD -- scripts/check.py` passed; the
  `libretro_smoke` literal count in `scripts/check.py` is 0.

## Files Created/Modified

- `virtuasaturn_libretro.info` - RetroArch core metadata and honest limits.
- `scripts/verify_libretro_artifact.sh` - ELF/SONAME/symbol/dependency gate.
- `docs/libretro-core.md` - Linux and Docker build, install/launch and limits.
- `CMakeLists.txt` - installs the `.info` beside the core.
- `NOTICE` - adds the vendored MIT `libretro.h` notice.
- `third_party/libretro/README.md` - pins the Debian digest and records the
  artifact verification date.
- `Dockerfile.libretro` - adds the reproducibility, artifact and install checks.

## Decisions Made

- The `.info` follows the CONTEXT/RESEARCH `need_fullpath=false` decision and
  advertises only `.vsimg`; no disc-container extension or `supports_no_game`.
- The artifact gate embeds the exact 25-name expected set and compares the
  sorted dynamic symbol table, so an extra or missing export fails.
- The reproducibility comparison strips both outputs before `cmp`, matching the
  release-artifact shape and the shared `-Wl,--build-id=none` policy.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Fixed the `file` assertion's substring order**
- **Found during:** Task 2, first Docker verification run.
- **Issue:** The script required `x86-64` to appear before `shared object`, but
  `file` prints `ELF 64-bit LSB shared object, x86-64, ...`; the check failed
  on an otherwise correct artifact.
- **Fix:** Split the check into three independent substring assertions.
- **Files modified:** `scripts/verify_libretro_artifact.sh`.
- **Commit:** `06658b1`.

## Issues Encountered

- None beyond the fixed assertion. The first Docker run already proved the two
  builds byte-identical; the second run completed the artifact and install
  checks.

## User Setup Required

None - no external service configuration required.

## Known Stubs

None. The black 320x224 frame is the intended Phase 43 skeleton behavior;
Phase 44 wires the profile-5 machine and RGB555-to-RGB565 conversion.

## Next Phase Readiness

- Phase 44 can replace the static frame path with a profile-5 instance,
  `vs_instance_load_direct`, 269,312-tick advancement in at-most-4,096-tick
  chunks, RGB555_BE-to-RGB565 conversion and reset reload.
- The `.info`, install rule, artifact gate and Docker reproducibility check are
  reusable for the release artifact in Phase 46.
- The documented limits match the `.info` and the CONTEXT boundary; no new
  surface beyond the plan's threat model was introduced.

---
*Phase: 43-libretro-api-and-build-skeleton*
*Completed: 2026-12-11*

## Self-Check: PASSED
