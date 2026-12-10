# Phase 43: Libretro API and build skeleton - Pattern Map

**Mapped:** 2026-12-10
**Files analyzed:** 11 new/modified
**Analogs found:** 6 strong / 11 total (5 have no direct analog in this repo)

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|---|---|---|---|---|
| `src/libretro.c` | adapter (core wrapper) | request-response / callback loop | `tests/original_audio_game_consumer.c` | role-match |
| `src/libretro.map` | config (linker script) | build-time | none | no analog |
| `third_party/libretro/libretro.h` | vendored header | n/a | none (upstream) | no analog |
| `third_party/libretro/LICENSE` | license text | n/a | `LICENSE` | role-match |
| `third_party/libretro/README.md` | docs | n/a | `README.md` | partial |
| `virtuasaturn_libretro.info` | config (metadata) | n/a | none | no analog |
| `tests/libretro_smoke.c` | test | request-response | `tests/lifecycle_smoke.c` | role-match |
| `Dockerfile.libretro` | config (build) | build-time | `.github/workflows/core.yml` | partial |
| `CMakeLists.txt` (modify) | config (build) | build-time | itself | exact (self) |
| `NOTICE` (modify) | config (legal) | n/a | itself | exact (self) |
| `docs/libretro-core.md` (likely) | docs | n/a | `docs/api-contract.md` | partial |

`scripts/check.py` is intentionally **not** modified: the libretro smoke test must not enter the macOS headless `REQUIRED`/`HEADLESS` selection (`scripts/check.py:21-77`). It runs only in the Linux Docker build.

## Pattern Assignments

### `src/libretro.c` (adapter, request-response / callback loop)

**Analog:** `tests/original_audio_game_consumer.c` (pure C, public-API, profile-5 lifecycle)

This is the closest existing code to the wrapper's job: create a profile-5 instance, load a direct image, schedule input, advance in bounded chunks, drain audio, copy a frame, and reset/reload. The AppKit host (`src/host/macos/appkit_host.m`) shows the same seams but is Objective-C and frontend-driven; the consumer is C and is the better copy source for `src/libretro.c`.

**Imports pattern** (`tests/original_audio_game_consumer.c:30-42`):
```c
#define _POSIX_C_SOURCE 200809L
#if defined(__APPLE__)
#define _DARWIN_C_SOURCE
#endif
#include "virtuasaturn/core.h"
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
```

`src/headless.c:1-8` shows the project's simpler include ordering for a host-side C file:
```c
#include "virtuasaturn/core.h"

#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
```

`src/libretro.c` should include `libretro.h` as a system header (CMake uses `SYSTEM PRIVATE`), then `virtuasaturn/core.h`.

**Image admission pattern** (`tests/original_audio_game_consumer.c:492-512`) — size, evenness and growth checks; the libretro version validates `game->data`/`game->size` instead of a file descriptor:
```c
int fd = open(fixture, O_RDONLY | O_NONBLOCK);
if (fd < 0 || fstat(fd, &st) || !S_ISREG(st.st_mode) || st.st_size <= 0 ||
    (uint64_t)st.st_size > sizeof image || st.st_size % 2) {
    if (fd >= 0) close(fd);
    return fail("image_admission", 0, 0, 0);
}
...
uint8_t extra;
ssize_t grown = read(fd, &extra, 1);
close(fd);
if (grown != 0) return fail("image_changed", 0, 0, 0);
```
Constants come from `include/virtuasaturn/core.h:10-15` (`VS_DIRECT_LOAD_IMAGE_CAPACITY` = 65,536, `VS_DIRECT_LOAD_DEFAULT_ADDRESS` = `0x06004000`).

**Create / load / schedule pattern** (`tests/original_audio_game_consumer.c:528-543`):
```c
vs_instance *m = NULL;
...
if (vs_instance_create(profile == 5 ? VS_PROFILE_DIRECT_LOAD_AUDIO : VS_PROFILE_DIRECT_LOAD_GRAPHICS, &m) != VS_OK)
    goto done;
failure = "load";
if (vs_instance_load_direct(m, image, size, VS_DIRECT_LOAD_DEFAULT_ADDRESS, VS_DIRECT_LOAD_DEFAULT_ADDRESS) != VS_OK)
    goto done;
...
if (vs_instance_schedule_input(m, plan.schedule, events) != VS_OK) goto done;
```

**Advance / drain pattern** (`tests/original_audio_game_consumer.c:272-303` and `:231-245`):
```c
vs_status status = vs_instance_advance(m, budget, &last_result);
...
if (status == VS_NOT_READY) return 0;
if (status != VS_OK || last_result.consumed_ticks != budget ||
    last_result.fault_kind != VS_GUEST_FAULT_NONE) return 0;
ticks += budget;
if (p->profile == 5 && !p->no_drain && !drain(m)) return 0;
```
```c
static int drain(vs_instance *m) {
    int16_t buffer[DRAIN_FRAMES * 2U];
    for (;;) {
        vs_audio_read_info info;
        if (vs_instance_audio_read(m, buffer, DRAIN_FRAMES, &info) != VS_OK) return 0;
        if (info.frames == 0) return 1;
        if (info.frames > DRAIN_FRAMES || frames + info.frames > MAX_FRAMES) return 0;
        ...
        if (info.frames < DRAIN_FRAMES) return 1;
    }
}
```
The public contract for both calls is documented in `include/virtuasaturn/core.h:688-690` (advance) and `:719-722` (audio read). Phase 43 only needs the skeleton to load and present a black frame; the advance/drain loop is the Phase 44/45 seam this analog defines.

**Frame copy pattern** (`src/headless.c:1829-1840`) — the exact `VS_OK` / `VS_NOT_READY` handling the wrapper needs for "exactly one video callback per run":
```c
copy_status = vs_instance_copy_video_frame(instance, rgb555, sizeof rgb555, &frame_info);
if (copy_status == VS_OK) {
    observed_tick = last_result.total_ticks;
    have_frame = 1;
    break;
}
if (copy_status != VS_NOT_READY) {
    (void)snprintf(detail_buffer, sizeof detail_buffer, "copy_status_%d", (int)copy_status);
    detail = detail_buffer;
    (void)fail("copy frame", copy_status);
    goto cleanup;
}
```
The profile-5 variant at `src/headless.c:1734-1746` keeps the previous frame when `VS_NOT_READY`. For libretro, keep a static RGB565 buffer initialized to black and present it again on `VS_NOT_READY` (memo section 2.3).

**Pixel conversion pattern** (`src/headless.c:1173-1190`) — existing RGB555_BE field extraction; the wrapper's RGB565 conversion should follow the same bit-field order, but write `uint16_t`:
```c
static void frame_rgb555_to_rgb24(const uint8_t *rgb555, uint8_t *rgb24)
{
    for (pixel = 0; pixel < (size_t)FRAME_WIDTH * (size_t)FRAME_HEIGHT; ++pixel) {
        const unsigned word = ((unsigned)rgb555[pixel * 2U] << 8U) |
                              (unsigned)rgb555[pixel * 2U + 1U];
        const unsigned r5 = word & 0x1fU;
        const unsigned g5 = (word >> 5U) & 0x1fU;
        const unsigned b5 = (word >> 10U) & 0x1fU;
        ...
    }
}
```
The exact RGB565 function is in the research memo section 2.2; do not change `core.c`/`vdp2.c` (`src/headless.c:1173-1190` is evidence the machine contract is RGB555_BE).

**Static buffers / no per-frame allocation** (`tests/original_audio_game_consumer.c:101-112`):
```c
static uint8_t image[VS_DIRECT_LOAD_IMAGE_CAPACITY];
static size_t image_size;
static int16_t pcm[MAX_FRAMES * 2U];
static uint8_t wav_data[MAX_FRAMES * 4U];
...
static uint8_t *frame_buffer; /* FRAME_BYTES, heap */
```
For `src/libretro.c`, use fixed static buffers: 143,360 bytes RGB555 source, 143,360 bytes RGB565 destination, at least 526 audio frames (2,104 bytes) (memo section 2.3). `src/headless.c:1467-1471` shows the same fixed-buffer style.

**Host lifecycle / teardown pattern** (`src/host/macos/appkit_host.m:606-615`):
```objc
[self.timer invalidate]; self.timer=nil;
[self.audio invalidate];
vs_instance *owned=self.instance; self.instance=NULL; vs_instance_destroy(&owned);
```
`retro_unload_game` should mirror this order: stop/park the wrapper, null the handle, then `vs_instance_destroy`. `retro_deinit` clears callbacks and buffers. `src/host/macos/main.m:56-57` shows the final "closed and no instance" invariant:
```objc
[host close];
return host.closed && !host.timerActive && !host.instance ? 0 : 1;
```

**Input polling seam** (`src/host/macos/appkit_host.m:467-474` and `:523-536`) — the host maps physical input to the 13-bit logical mask and schedules at the current tick; Phase 43 only needs `input_poll()` once per `retro_run`, Phase 45 fills the mapping:
```objc
uint32_t bit = event.keyCode==123?4:event.keyCode==124?8:event.keyCode==49?32:event.keyCode==36?16:0;
uint32_t next = down ? self.heldButtons|bit : self.heldButtons&~bit;
if (next != self.heldButtons) { self.heldButtons = next; self.inputDirty = YES; }
```
```objc
if (self.inputDirty) {
    vs_input_event event = {self.tick,self.heldButtons};
    if (vs_instance_schedule_input(self.instance,&event,1)!=VS_OK) { [self fail:@"Input admission failed"]; return; }
    self.inputDirty = NO;
}
```
Logical bit order is documented at `include/virtuasaturn/core.h:657-660`.

**Error handling pattern** (`src/headless.c:104-108`):
```c
static int fail(const char *operation, vs_status status)
{
    (void)fprintf(stderr, "virtuasaturn-headless: %s failed with status %d\n", operation, (int)status);
    return 1;
}
```
`src/libretro.c` must not exit or abort: log through the frontend (`RETRO_ENVIRONMENT_SET_MESSAGE` / log interface), keep presenting the last frame on a guest fault, and return honest false/NULL/0 for unsupported calls (memo sections 1.1 and 9.2).

---

### `tests/libretro_smoke.c` (test, request-response)

**Analog:** `tests/lifecycle_smoke.c` for the C test shape, with `tests/host_audio_sink_contract.c` for fixture-driven TAP-style checks.

**Test harness / CHECK pattern** (`tests/lifecycle_smoke.c:1-12`):
```c
#include "virtuasaturn/core.h"

#include <inttypes.h>
#include <stdio.h>

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            (void)fprintf(stderr, "lifecycle_contract:%d: check failed: %s\n", __LINE__, #condition); \
            return 1; \
        } \
    } while (0)
```
`tests/host_audio_sink_contract.c:54-70` shows the richer TAP-style macro form:
```c
#define FAIL_U64(expr, a, b) ...
#define CHECK_EQ(a, b) ...
#define CHECK(c) ...
```
Use the simpler `CHECK` for the smoke test; print one line per symbol/callback check and exit non-zero on the first failure.

**Fixture admission pattern:** the smoke test should load a small `.vsimg` from a path (or use an embedded 2-byte image) and validate it the same way as `tests/original_audio_game_consumer.c:492-512` (non-empty, even, at most 65,536 bytes).

**CMake registration pattern** (`CMakeLists.txt:328-331`):
```cmake
add_executable(lifecycle_smoke tests/lifecycle_smoke.c)
target_link_libraries(lifecycle_smoke PRIVATE virtuasaturn)
add_test(NAME lifecycle_contract COMMAND lifecycle_smoke)
set_tests_properties(lifecycle_contract PROPERTIES TIMEOUT 10)
```
For the libretro smoke test, do **not** link `virtuasaturn`; link `${CMAKE_DL_LIBS}` and `dlopen` the built `.so`. Register it only inside `if(VS_ENABLE_LIBRETRO)` (and ideally only on `UNIX AND NOT APPLE`, since the version script and Docker path are Linux-specific).

**dlopen / 25-symbol harness:** no existing analog in the repo. Follow the research memo section 5.4. If the planner chooses a Python `ctypes` harness instead, the bounded-process conventions are in `tests/bounded_process.py:1-20` (capped pipes, isolated process group, sanitizer-report detection) and `tests/installed_consumer.py:1-30` (stdlib-only, `sys.dont_write_bytecode = True`, explicit caps).

**Scope note:** research section 5.4 step 5 asserts ~526 audio frames per run, but Phase 43 defers input/audio to Phase 45 and its boundary only requires "loads a trivial `.vsimg`, and runs two frames". Scope the Phase 43 smoke test to: 25 symbols resolve, `retro_api_version` = 1, system/AV info values, environment accepts `SET_PIXEL_FORMAT`/`SET_INPUT_DESCRIPTORS`, two `retro_run` calls each invoke `video_refresh` once with pitch 640, then unload/deinit. Leave the audio-frame assertion to Phase 45.

---

### `CMakeLists.txt` (modify, build config)

**Analog:** itself. Copy the existing option, target, install and test-registration shapes.

**Option pattern** (`CMakeLists.txt:9-13`):
```cmake
option(VS_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(VS_ENABLE_APPKIT "Build the native macOS public consumer" ON)
# Native tests start AppKit programs: registered, and the installed route given --native, only on request
# (scripts/check.py --native passes ON on macOS); the app and test executables still build by default.
option(VS_ENABLE_NATIVE_TESTS "Register native AppKit tests and run the installed route natively" OFF)
```
Add `option(VS_ENABLE_LIBRETRO "Build the libretro core" OFF)` in this block. The default must be OFF.

**Static library and include dirs** (`CMakeLists.txt:29`, `:30`, `:42-46`):
```cmake
add_library(virtuasaturn STATIC src/core.c src/scsp.c src/scu.c src/vdp2.c src/sh2.c src/sh2_decode.c)
include(GNUInstallDirs)
...
target_include_directories(virtuasaturn
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
```
Set `POSITION_INDEPENDENT_CODE ON` on `virtuasaturn` only inside the `VS_ENABLE_LIBRETRO` block, before adding the shared target (memo section 5.1). Do not change the archive's default properties for non-libretro builds.

**Target property / install pattern** (`CMakeLists.txt:35-37`, `:50-51`):
```cmake
add_custom_command(TARGET virtuasaturn POST_BUILD
    COMMAND "${CMAKE_RANLIB}" -D "$<TARGET_FILE:virtuasaturn>"
    VERBATIM)
...
install(TARGETS virtuasaturn EXPORT VirtuaSaturnTargets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}")
```
The libretro target uses `PREFIX ""`, `OUTPUT_NAME "virtuasaturn_libretro"`, no `SOVERSION`, and installs to `${CMAKE_INSTALL_LIBDIR}/libretro`; the `.info` installs to `${CMAKE_INSTALL_DATADIR}/libretro/info` (memo section 5.1).

**Compile-option pattern** (`CMakeLists.txt:84`):
```cmake
target_compile_options(virtuasaturn-appkit-host PRIVATE -fobjc-arc)
```
Apply `-fvisibility=hidden` the same way to the libretro target; include `third_party/libretro` with `SYSTEM PRIVATE` because the project builds with `-Wall -Wextra -Wpedantic -Werror` (`CMakeLists.txt:15-19`).

**Test registration block** (`CMakeLists.txt:104`, `:328-331`, `:1021-1026`):
```cmake
if(BUILD_TESTING)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    ...
    add_executable(lifecycle_smoke tests/lifecycle_smoke.c)
    target_link_libraries(lifecycle_smoke PRIVATE virtuasaturn)
    add_test(NAME lifecycle_contract COMMAND lifecycle_smoke)
    set_tests_properties(lifecycle_contract PROPERTIES TIMEOUT 10)
    ...
    # Last statements of this block (D-09): registrations added later must go above them.
    get_directory_property(VS_ALL_TESTS TESTS)
    set_tests_properties(${VS_ALL_TESTS} PROPERTIES FAIL_REGULAR_EXPRESSION
        ":[0-9]+:[0-9]+: runtime error: ;==[0-9]+==ERROR: [A-Za-z]*Sanitizer;SUMMARY: [A-Za-z]*Sanitizer:")
endif()
```
Register the libretro smoke test **above** the final sanitizer `set_tests_properties` block, inside `if(VS_ENABLE_LIBRETRO)`, and do not add it to `scripts/check.py`'s `REQUIRED`/`HEADLESS` sets (`scripts/check.py:21-77`). The default macOS gate stays unchanged.

---

### `NOTICE` (modify, legal)

**Analog:** itself (`NOTICE:1-9`):
```
VirtuaSaturn
Copyright 2026 VirtuaSaturn contributors

Licensed under the Apache License, Version 2.0 (see LICENSE).

This project cites Sega Saturn hardware documentation by section and page as
design references. It does not include or redistribute Sega firmware, boot
ROMs, retail discs or tracks, cartridge dumps, or SDK material, and it
reproduces no substantial manual text.
```
Append the vendored-header notice exactly as the memo section 5.2 specifies:
```
libretro.h
Copyright (C) 2010-2024 The RetroArch team
MIT License; see third_party/libretro/LICENSE
```
The root `LICENSE` is Apache-2.0; the MIT text lives under `third_party/libretro/LICENSE`.

---

### `third_party/libretro/LICENSE` (license text)

**Analog:** root `LICENSE` for the file role only. Content is the upstream MIT text for `libretro.h`; do not copy the Apache-2.0 text. Keep the upstream copyright line intact (memo section 5.2).

---

### `Dockerfile.libretro` (build config)

**Analog:** `.github/workflows/core.yml:33-42` is the existing Linux CMake recipe; the Docker layer is new.

Existing configure/build shape:
```yaml
cmake -G "Unix Makefiles" -S . -B build/core \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_C_COMPILER=clang \
  -DBUILD_TESTING=OFF \
  -DVS_ENABLE_APPKIT=OFF \
  -DVS_ENABLE_NATIVE_TESTS=OFF \
  -DVS_ENABLE_SANITIZERS=${{ matrix.sanitizers }}
cmake --build build/core --target virtuasaturn --parallel
```
For `Dockerfile.libretro`, use the pinned Debian x86_64 recipe from memo section 5.3:
```dockerfile
FROM debian:bookworm-slim@sha256:<pin>
RUN apt-get update \
 && apt-get install -y --no-install-recommends build-essential cmake ca-certificates \
 && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY . .
RUN cmake -S . -B build-libretro \
      -DCMAKE_BUILD_TYPE=Release \
      -DVS_ENABLE_APPKIT=OFF \
      -DVS_ENABLE_LIBRETRO=ON \
      -DBUILD_TESTING=OFF \
      -DCMAKE_C_FLAGS="-O2 -ffile-prefix-map=/src=." \
 && cmake --build build-libretro --target virtuasaturn_libretro -j"$(nproc)" \
 && strip --strip-unneeded build-libretro/virtuasaturn_libretro.so
```
Notes: do not enable sanitizers for the release `.so`; verify with `file`, `readelf -d` (SONAME), `nm -D --defined-only` (exactly 25 exports) and `ldd` (libc only).

---

### `docs/libretro-core.md` (likely, docs)

**Analog:** `docs/api-contract.md:1-10` for the doc shape:
```markdown
# Native API contract

This document separates the source API implemented by the current library from
the requirements for future time, input, media, output, and persistence APIs.
The future rows are design constraints; they are not declarations or shipped
behavior.
```
If Phase 43 adds a doc, keep it short: build/run commands, the `.info` install locations, the honest limits from memo section 8, and the `need_fullpath`/extension policy. Do not restate Saturn hardware claims. Packaging/release prose is Phase 46.

---

## Shared Patterns

### Public API only; never change the machine
**Source:** `include/virtuasaturn/core.h:93-99`, `docs/api-contract.md:45-50`
**Apply to:** `src/libretro.c`, `tests/libretro_smoke.c`
The machine is a clean C17 library; the wrapper owns format conversion, host input and pacing. `src/headless.c:1173-1190` and the existing frame tests are evidence that the RGB555_BE contract must not change. Convert in the wrapper only.

### Bounded static buffers, no per-frame allocation
**Source:** `tests/original_audio_game_consumer.c:101-112`, `src/headless.c:1467-1471`
**Apply to:** `src/libretro.c`
Use fixed buffers for the RGB555 source, RGB565 destination and audio run buffer. The audio FIFO capacity is 256 frames (`include/virtuasaturn/core.h:42-48`); advance in 4,096-tick chunks and drain after each advance (memo sections 2.3 and 2.4).

### Error reporting: status codes, log callback, never crash
**Source:** `src/headless.c:104-108`, `src/host/macos/appkit_host.m:491-498`
**Apply to:** `src/libretro.c`
Return `false`/`NULL`/`0` for unsupported calls; on a guest fault, stop advancing and keep presenting the last frame; log via `RETRO_ENVIRONMENT_SET_MESSAGE` or the log interface. Never call `exit()` or abort from `retro_run`.

### Optional build targets default OFF
**Source:** `CMakeLists.txt:9-13`
**Apply to:** `CMakeLists.txt`, `Dockerfile.libretro`
`VS_ENABLE_LIBRETRO` defaults OFF; the existing static library, CLI and macOS targets keep building and passing unchanged. The Docker recipe is the only place it is turned ON.

### Test registration stays out of the macOS gate
**Source:** `CMakeLists.txt:328-331`, `CMakeLists.txt:1021-1026`, `scripts/check.py:21-77`
**Apply to:** `CMakeLists.txt`, `tests/libretro_smoke.c`
Register the libretro smoke test only under `VS_ENABLE_LIBRETRO` and above the final sanitizer block. Do not add it to `REQUIRED` or `HEADLESS`; it runs in the Linux Docker build.

### License and notice obligations
**Source:** `NOTICE:1-9`, research memo section 5.2
**Apply to:** `NOTICE`, `third_party/libretro/LICENSE`, `third_party/libretro/README.md`, `virtuasaturn_libretro.info`
Apache-2.0 + MIT are compatible; retain the MIT copyright/permission text and extend `NOTICE`. The `.info` `license` field is `Apache-2.0`; the MIT notice covers the vendored header.

### No host clock or sleep in the core loop
**Source:** research memo sections 1.3 and 9.3; `tests/core_determinism_lint.py` (registered at `CMakeLists.txt:970-977`)
**Apply to:** `src/libretro.c`
The frontend paces the core. `retro_run` must not call `sleep()` or read wall-clock time.

## Decision Conflicts To Resolve Before Planning

These are contradictions between the project-owned CONTEXT decisions and the research memo. CONTEXT is authoritative unless the owner revisits it; the planner should state the resolution explicitly.

1. **`need_fullpath` is `true` in CONTEXT, `false` in RESEARCH.**
   - CONTEXT line 18: `retro_get_system_info` reports `need_fullpath=true`.
   - RESEARCH section 4.1: `info->need_fullpath = false;` and section 7.1 `.info` has `needs_fullpath = "false"`.
   - Consequence: with `true`, the frontend supplies `path`, not `data`/`size`; `retro_load_game` must open and read the `.vsimg` itself (reuse `src/headless.c:292-355` or `tests/original_audio_game_consumer.c:492-512` admission logic), and the `.info` must say `needs_fullpath = "true"` to agree. The smoke test must pass a path rather than in-memory bytes.
   - Recommended resolution: follow CONTEXT (`true`), and make `.info` `needs_fullpath = "true"`. Record the choice in the phase plan and release notes.

2. **Smoke-test audio assertion is Phase 45, not Phase 43.**
   - RESEARCH section 5.4 step 5 checks ~526 audio frames per run.
   - CONTEXT phase boundary defers input/audio to Phase 45 and only requires the trivial image plus two frames.
   - Recommended resolution: Phase 43 smoke test checks symbols, system/AV info, two `retro_run` calls with one `video_refresh` each (pitch 640), unload/deinit. Leave the audio-frame assertion to Phase 45.

3. **Audio sample rate declaration.**
   - CONTEXT says `retro_get_system_av_info` reports the model-derived frame rate.
   - RESEARCH section 2.4 says declare `526 * fps` (31,470.58 Hz at 59.83 fps), not 44,100.
   - Recommended resolution: `fps = 59.83`, `sample_rate = 526.0 * 59.83`, matching `include/virtuasaturn/core.h:42-48` and `VS_AUDIO_TICKS_PER_FRAME`. The `.info` does not carry a rate; the AV info does.

## No Analog Found

| File | Role | Data Flow | Reason |
|---|---|---|---|
| `src/libretro.map` | config (linker script) | build-time | No linker version scripts exist in the repo; use the memo section 5.1 script verbatim. |
| `third_party/libretro/libretro.h` | vendored header | n/a | No `third_party/` tree exists; vendor the upstream MIT header and record the URL/commit/date in `README.md`. |
| `third_party/libretro/README.md` | docs | n/a | No third-party provenance file exists; use memo section 5.2 (source URL, commit/tag, retrieval date). |
| `virtuasaturn_libretro.info` | config (metadata) | n/a | No `.info` files exist; use memo section 7.1 and reconcile `needs_fullpath` with the CONTEXT decision. |
| `Dockerfile.libretro` | config (build) | build-time | No Dockerfile exists; `.github/workflows/core.yml:33-42` is the closest Linux build recipe, and memo section 5.3 supplies the pinned image and flags. |
| `docs/libretro-core.md` | docs | n/a | No libretro doc exists; `docs/api-contract.md` is a structural analog only. |

## Metadata

**Analog search scope:** repository root, `src/`, `src/host/macos/`, `include/`, `tests/`, `scripts/`, `docs/`, `.github/`
**Files scanned:** ~20 (required reading plus targeted grep/read of host, tests, CMake, CI, docs)
**Tracked-source check:** every analog path above is git-tracked (`git ls-files -- <path>` non-empty); no `.gsd/capabilities/` mirror paths used.
**Pattern extraction date:** 2026-12-10
