# Phase 44: Content and video - Research

**Researched:** 2026-12-10
**Domain:** libretro content admission, profile-5 deterministic execution, 269,312-tick frame pacing, RGB555_BE to RGB565 conversion, reset reload and guest-fault survival
**Confidence:** HIGH for the in-repo machine/wrapper mechanics; MEDIUM for the authored demo's exact first-composition tick and the Docker fixture path

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

#### Content lifecycle
- `retro_load_game` creates the profile-5 instance with `vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, ...)` and calls `vs_instance_load_direct(instance, image, size, 0x06004000, 0x06004000)` after the Phase 43 admission checks pass; a failed create or load destroys any partial instance, reports a message and returns false. — **Reversibility:** reversible — wrapper code.
- The admitted image copy (`g_image`/`g_image_size`) is retained for the instance lifetime and is the reset source; `retro_unload_game` and `retro_deinit` destroy the instance and clear the image. — **Reversibility:** reversible — wrapper state.
- `retro_reset` restarts the stored image: reset the instance's execution state and re-run `vs_instance_load_direct` with the retained image; if no valid image or the reload is refused, clear the frame to black, report a message and keep running without crashing. — **Reversibility:** reversible — wrapper behavior.

#### Frame advance and presentation
- Each `retro_run` advances exactly 269,312 synthetic ticks as 65 chunks of 4,096 plus one chunk of 3,072, never exceeding the API's 4,096-tick cap. — **Reversibility:** reversible — fixed arithmetic.
- Profile 5 refuses an advance (`VS_NOT_READY`) when pending audio frames plus the chunk's worst-case frames would exceed the 256-frame FIFO. Phase 44 therefore drains the FIFO after each chunk and discards the samples; Phase 45 replaces the discard with `retro_audio_sample_batch` submission. This keeps the declared 269,312-tick frame exact without faking or skipping guest time. — **Reversibility:** reversible — Phase 45 supersedes the drain call.
- After advancing, copy the latest completed composition with `vs_instance_copy_video_frame`; when it reports `VS_NOT_READY` (no new composition yet), present the previous RGB565 buffer again. The buffer is initialized to black so the first `retro_run` always has a valid frame. Exactly one `retro_video_refresh` call is made per run at pitch 640. — **Reversibility:** reversible — wrapper presentation.
- A guest stop of kind `VS_ADVANCE_STOP_GUEST_FAULT` stops the remaining chunks for that run and every later run, keeps presenting the last frame, and reports the fault once via `RETRO_ENVIRONMENT_SET_MESSAGE`; it never aborts the frontend. — **Reversibility:** reversible — wrapper error handling.

#### RGB565 conversion
- The wrapper converts each big-endian RGB555 word (`B[14:10] G[9:5] R[4:0]`) to RGB565 as `r5 << 11 | ((g5 << 1) | (g5 >> 4)) << 5 | b5`, matching the research memo's bit-replication rule. The machine's RGB555_BE contract and the existing frame tests are unchanged. — **Reversibility:** reversible — wrapper-local conversion.
- The smoke test derives its expected RGB565 independently from the source RGB555 bytes (a separate reference implementation), not by calling the wrapper's converter, so the comparison can fail. — **Reversibility:** reversible — test approach.

#### Diagnostics
- Load, validation, reset and guest-fault messages use `RETRO_ENVIRONMENT_SET_MESSAGE`, consistent with Phase 43; no new log interface dependency. — **Reversibility:** reversible — wrapper diagnostics.

#### Testing
- Extend `tests/libretro_smoke.c` inside the pinned Docker build to load the authored four-cell demo image, assert one video callback per run, a 320x224 pitch-640 RGB565 frame, pixel-exact conversion against the independent reference, reset reload, frame duplication before the first composition, and the guest-fault keep-last-frame path. The macOS headless gate stays unchanged and `VS_ENABLE_LIBRETRO` stays OFF there. — **Reversibility:** reversible — test recipe.

#### Decided autonomously
- [Content] Q: "Where is the profile-5 instance created and loaded?" → Selected: "In retro_load_game after admission; destroy partial state on failure" — wrapper code, local undo.
- [Content] Q: "What does retro_reset reload?" → Selected: "The retained admitted image via load_direct; black frame plus message on refusal" — wrapper behavior, local undo.
- [Pacing] Q: "How are 269,312 ticks advanced within the 4,096 cap?" → Selected: "65 x 4,096 + 3,072 loop" — fixed arithmetic, local undo.
- [Pacing] Q: "How is the profile-5 audio FIFO kept from blocking video advance before Phase 45?" → Selected: "Drain and discard after each chunk; Phase 45 submits instead" — wrapper-local, superseded next phase.
- [Video] Q: "How is one callback per run guaranteed with no new composition?" → Selected: "Keep and re-present the previous RGB565 buffer, black-initialized" — wrapper-local, local undo.
- [Video] Q: "What conversion is used?" → Selected: "Research memo's RGB555_BE to RGB565 bit-replication formula" — wrapper-local, local undo.
- [Faults] Q: "What happens on a guest fault?" → Selected: "Stop advancing, keep the last frame, report once, never crash" — wrapper error handling, local undo.
- [Diagnostics] Q: "How are errors reported?" → Selected: "RETRO_ENVIRONMENT_SET_MESSAGE, as in Phase 43" — wrapper diagnostics, local undo.
- [Tests] Q: "How is conversion proven?" → Selected: "Independent RGB565 reference in the Docker smoke test" — test recipe, local undo.

### Claude's Discretion
Exact helper layout inside `src/libretro.c`, the drain-loop shape, static buffer sizing, message text, and the smoke-test assertion organization are at Claude's discretion. Reuse the existing static machine library and `vs_instance_copy_video_frame`; do not change the machine, `scripts/check.py`, or the macOS targets.

### Deferred Ideas (OUT OF SCOPE)
Input scheduling and audio submission (Phase 45); packaging/release (Phase 46); retail disc/BIOS/firmware; profiles 6-9; save states; a 44.1 kHz in-core resampler; PAL; multitap/analog; cheats; commercial compatibility.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| LIB-03 | `retro_load_game` validates a `.vsimg` direct-load image (at most 64 KiB, even length, load/entry `0x06004000`), creates a profile-5 instance, loads it, and rejects malformed or oversized content with a clear message rather than crashing. | Phase 43 admission is already in `src/libretro.c:200-227`; add create/load after it. The machine re-validates size/even/address in `vs_instance_load_direct` (`src/core.c:1226-1251`). `clear_execution_state` proves reset wipes the image, so `g_image` must be retained (`src/core.c:520-544`). |
| LIB-04 | `retro_run` advances one 269,312-tick video frame in at most 4,096-tick chunks, converts the machine's RGB555 big-endian frame to RGB565 in the wrapper, and presents exactly one frame per run (duplicating the last frame when no new composition exists). | The 4,096 cap and 512-tick audio cadence are `core.h:12,42-48`; the FIFO preflight is `src/core.c:2502-2504`; the composition publish is `src/core.c:1798-1803`; the frame copy contract is `core.h:691-704`; the conversion rule is in the memo and `src/headless.c:1173-1190`; the chunk-and-drain precedent is `src/headless.c:1708-1777`. |
</phase_requirements>

## Summary

Phase 44 replaces the Phase 43 static black frame with a real profile-5
`vs_instance`: `retro_load_game` admits and retains the `.vsimg`, creates
`VS_PROFILE_DIRECT_LOAD_AUDIO`, and calls `vs_instance_load_direct` at
`0x06004000`. Each `retro_run` advances exactly 269,312 synthetic ticks as
65 x 4,096 plus one 3,072 chunk, draining the 256-frame audio FIFO after every
chunk (and discarding the samples until Phase 45), copies the latest completed
composition, converts its 320x224 RGB555 big-endian payload to RGB565, and
calls `retro_video_refresh` exactly once. When no new composition exists it
re-presents the previous RGB565 buffer (black before the first), and a guest
fault stops advancing, keeps the last frame and reports once. `retro_reset`
reloads the retained image.

The decisive in-repo facts are: the 4,096-tick cap and 512-tick audio cadence
(`include/virtuasaturn/core.h:12,42-48`); the profile-5 FIFO preflight that
returns `VS_NOT_READY` before mutation (`src/core.c:2502-2504`); the
`vs_scsp_would_overflow` arithmetic (`src/scsp.c:221-226`); the graphics
composition completion that flips the published surface after 71,680 pixels
(`src/core.c:1798-1803`); and `clear_execution_state` wiping the direct-load
image, fault and SCSP on reset (`src/core.c:520-544`). The headless profile-5
path already implements the exact chunk-and-drain loop and the RGB555-to-RGB24
reference the smoke test needs (`src/headless.c:1708-1777,1173-1190`).

The two unsettled items are (a) how the pinned Docker build gets the authored
demo image into the smoke test — the build context excludes `build*/` and the
image has no SH-2 toolchain — and (b) the smallest independent RGB565 reference.
The smallest reproducible Docker path is a committed `demo.vsimg` (9,024 bytes,
SHA-256 `0fad450bc8dd9e90bd0aa6d5286a3db01edf69e2e4c2b76e58a460c36d05fa42`,
already the release demo) copied into the context and hash-checked; the
alternative is building the pinned `binutils-2.47.tar.xz` sh-elf toolchain in a
builder stage. The smallest independent conversion reference is a second
profile-5 instance advanced in lockstep whose RGB555 bytes the test converts
with its own formula; the headless PPM path (RGB24) can cross-check it because
`r5 = r8 >> 3`, `g6 = g8 >> 2`, `b5 = b8 >> 3` exactly.

**Primary recommendation:** Keep the machine and `scripts/check.py` untouched.
Implement the wrapper lifecycle, chunked advance + per-chunk drain, copy-or-dupe
presentation, wrapper-local RGB555_BE-to-RGB565 conversion and one-shot fault
reporting in `src/libretro.c`; commit `demo.vsimg` with a SHA-256 check and pass
it to `tests/libretro_smoke.c` in the pinned Docker build; prove the conversion
pixel-for-pixel against a test-local reference over a second profile-5
instance, with manifest literal colors as independent spot checks.

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| `.vsimg` admission and suffix/size/even checks | Core wrapper (API/backend) | Machine core | The wrapper validates the frontend-supplied bytes; `vs_instance_load_direct` re-validates size, even length, load range and entry. |
| Profile-5 instance lifecycle (create/load/destroy) | Core wrapper | Machine core | The wrapper owns the `vs_instance *`; the machine owns execution state and the retained image copy. |
| 269,312-tick frame pacing in <=4,096 chunks | Core wrapper | Machine core | The wrapper drives the loop; `vs_instance_advance` enforces the budget cap and reports stops. |
| Audio FIFO drain/discard | Core wrapper | Machine core | The machine produces one frame per 512 ticks and owns the 256-frame FIFO; the wrapper drains it. |
| RGB555_BE to RGB565 conversion | Core wrapper | — | The machine's public video contract is RGB555_BE; conversion is host-facing and must not change the machine. |
| One-callback-per-run presentation and duplication | Core wrapper -> frontend callback | — | The wrapper holds the previous RGB565 buffer; the frontend displays exactly what it is handed. |
| Guest execution, composition and fault typing | Machine core | — | Unchanged deterministic machine; the wrapper only interprets `stop_reason`/`fault_kind`. |
| Reset reload | Core wrapper | Machine core | The wrapper retains the bytes and calls reset + `load_direct`; the machine clears state and the image on reset. |

## Standard Stack

### Core

| Library / Component | Version | Purpose | Why Standard |
|---------------------|---------|---------|--------------|
| `third_party/libretro/libretro.h` | vendored, MIT, `RETRO_API_VERSION 1` | libretro ABI and callback contracts | Already vendored and exported by the Phase 43 core; the header recommends RGB565 for 16-bit output (`libretro.h:7686-7691`). |
| `virtuasaturn` static library | in-repo C17 | Deterministic profile-5 machine | The machine is the only source of guest frames/audio; it is linked into the `.so` and (for the reference instance) into the smoke test. |
| `VS_PROFILE_DIRECT_LOAD_AUDIO` (profile 5) | in-repo enum | Video + SCSP audio profile | The only profile that provides both video and audio; profiles 6-9 report `audio_available=0`. |
| CMake + CTest | 4.4.3 (observed) | Build and test registration | The existing project build; the smoke test is registered only under `VS_ENABLE_LIBRETRO AND UNIX AND NOT APPLE`. |
| Pinned Debian bookworm x86_64 Docker | digest-pinned | Reproducible Linux build + smoke test | Phase 43's recipe; the smoke test runs in the image (`Dockerfile.libretro:30-32`). |

### Supporting

| Component | Version | Purpose | When to Use |
|-----------|---------|---------|-------------|
| GNU binutils sh-elf | `2.47.20260726` | Assemble the authored demo fixture | Only if the Docker build generates `program.bin` from source instead of using a committed `demo.vsimg`; the local build proves the version string. |
| `virtuasaturn-headless` | in-repo | RGB555-to-RGB24 PPM reference | Optional cross-check of the conversion; it depends on several fixtures, so it is heavier than a second in-test instance. |
| `tests/fixtures/audio-four-cell-game/program.bin` | 9,024 bytes, SHA-256 `0fad450b...` | Authored four-cell demo image | The content the smoke test loads; already built in the local `build/headless` tree. |

### Alternatives Considered

| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| Committed `demo.vsimg` | Build sh-elf binutils in a Docker builder stage | Keeps generated binaries out of git but adds a network download, a multi-minute toolchain build, and a new Dockerfile stage. |
| Second in-test profile-5 instance | Headless PPM path (`virtuasaturn-headless --frame ... --out expected.ppm`) | The PPM path is the named independent reference but forces the Docker build to build the headless binary and its fixture dependencies. |
| Keeping the previous RGB565 buffer | `RETRO_ENVIRONMENT_GET_CAN_DUPE` + NULL data | The context chose the buffer; it avoids a capability query and keeps the first frame non-NULL. |
| Wrapper-local conversion | Change the machine to emit RGB565 | Forbidden: the RGB555_BE contract is public and covered by the existing frame tests. |

**Installation:** No new package-manager dependency. The only new build input is either a committed `demo.vsimg` or the pinned `binutils-2.47.tar.xz` source archive (already recorded in `tests/fixtures/audio-four-cell-game/manifest.json:40-42`).

**Version verification:** `libretro.h` is vendored at the Phase 43 commit; the machine API is in-repo; the local sh-elf tools report `2.47.20260726` (`GNU assembler (GNU Binutils) 2.47.20260726`); the Docker base image is digest-pinned. The sh-elf version in a Docker build is an inference from the pinned archive, not observed this session.

### Docker fixture availability (the one structural gap)

The pinned image cannot currently see the demo: `.dockerignore` excludes
`build*/` (`build*/`), the image installs no SH-2 toolchain
(`Dockerfile.libretro:14-17`), and `program.bin` is a build-tree output
(`CMakeLists.txt:308-328`). Two concrete ways to close the gap:

**Option A — commit the release image (recommended, smallest):**
1. Add `tests/fixtures/audio-four-cell-game/demo.vsimg` with the exact bytes of
   the built `program.bin` (9,024 bytes, SHA-256
   `0fad450bc8dd9e90bd0aa6d5286a3db01edf69e2e4c2b76e58a460c36d05fa42`).
2. Verify it in CMake (`file(SHA256 ...)` compare) and pass
   `${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-four-cell-game/demo.vsimg`
   to `libretro_smoke`.
3. No Dockerfile stage is needed; the file is already in the context.
This is also the `REL-01` bundled demo, so it is not a test-only artifact; the
owner should confirm a tracked generated binary is acceptable (see A2).

**Option B — build the pinned toolchain in the image (no tracked binary):**
```dockerfile
# install curl/xz-utils alongside the existing build tools
RUN apt-get install -y --no-install-recommends build-essential cmake \
      ca-certificates python3 file curl xz-utils
# CMakeLists.txt:190 hard-codes this tool root; sh2_admission.py:22-28 expects
# gas/as-new, ld/ld-new, binutils/{objcopy,objdump,readelf} under it.
RUN mkdir -p /src/build/research-sh2-toolchain/source \
             /src/build/research-sh2-toolchain/work/sh-elf \
 && cd /src/build/research-sh2-toolchain/source \
 && curl -fsSLO https://sourceware.org/pub/binutils/releases/binutils-2.47.tar.xz \
 && echo "154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff  binutils-2.47.tar.xz" | sha256sum -c - \
 && tar -xf binutils-2.47.tar.xz \
 && cd /src/build/research-sh2-toolchain/work/sh-elf \
 && ../../source/binutils-2.47/configure --target=sh-elf --disable-nls \
      --disable-werror --disable-gprofng --enable-gold=no --with-system-zlib --without-zstd \
 && make -j"$(nproc)" all-gas all-ld all-binutils
# then build the fixture target and pass ${AUDIO_GAME_FIXTURE} to the smoke test
RUN cmake --build build-libretro --target virtuasaturn_libretro libretro_smoke \
      audio_game_fixture -j"$(nproc)"
```
The configure flags mirror the recorded local build
(`build/research-sh2-toolchain/work/sh-elf/config.log`) and the pinned version
`2.47.20260726` (`scripts/sh2_admission.py:17`). The archive SHA-256 is the one
recorded in `tests/fixtures/audio-four-cell-game/manifest.json:40-42`. This
keeps generated files out of git but adds a network download, a multi-minute
toolchain build, and a heavier Dockerfile.

## Package Legitimacy Audit

No npm/PyPI/crates package is added in Phase 44. The build inputs are the existing vendored MIT `libretro.h`, the in-repo machine, and either a project-authored `demo.vsimg` or the already-recorded GNU binutils source archive. No registry audit is required.

## Architecture Patterns

### System Architecture Diagram

```
RetroArch / frontend
  |
  | retro_load_game(struct retro_game_info{data,size,path})
  v
+--------------------------- src/libretro.c (wrapper) ---------------------------+
| admission: non-NULL, 0 < size <= 65536, even, .vsimg suffix                   |
|   -> destroy old instance; vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO)    |
|   -> vs_instance_load_direct(g_image, size, 0x06004000, 0x06004000)            |
|   -> retain g_image/g_image_size for reset                                     |
+--------------------------------------------------------------------------------+
  |
  | retro_run()
  v
+--------------------------- wrapper pacing loop --------------------------------+
| input_poll() at least once                                                     |
| if instance && !faulted:                                                       |
|   remaining = 269312                                                           |
|   while remaining:                                                             |
|     chunk = min(4096, remaining)                                               |
|     vs_instance_advance(instance, chunk, &r)  <-- 4,096 cap enforced here      |
|       VS_NOT_READY -> drain, retry once                                        |
|       stop_reason == GUEST_FAULT -> set faulted, message once, break            |
|       NO_IMAGE / WAITING -> break (cannot advance)                              |
|     drain FIFO (discard in Phase 44)                                            |
|     remaining -= r.consumed_ticks                                               |
|   vs_instance_copy_video_frame(instance, rgb555, 143360, &info)                 |
|     VS_OK -> convert RGB555_BE -> RGB565 into g_frame                           |
|     VS_NOT_READY -> keep previous g_frame                                       |
+--------------------------------------------------------------------------------+
  |
  | retro_video_refresh(g_frame, 320, 224, 640)   (exactly once)
  v
frontend displays RGB565 frame

  retro_reset() -> vs_instance_reset -> vs_instance_load_direct(g_image) -> black g_frame
  retro_unload_game()/retro_deinit() -> vs_instance_destroy -> clear image/frame
```

### Recommended Project Structure

```
src/libretro.c                 # wrapper: lifecycle, pacing, drain, conversion, fault handling
tests/libretro_smoke.c         # dlopen ABI checks + content/video/fault/reset assertions
tests/fixtures/audio-four-cell-game/
  program.s                    # authored source (unchanged)
  manifest.json                # image identity + observations (unchanged)
  demo.vsimg                   # NEW (recommended): committed release image, SHA-256 checked
CMakeLists.txt                 # smoke-test registration + fixture path + timeout
Dockerfile.libretro            # fixture availability (committed file or toolchain stage)
docs/libretro-core.md          # update Phase 44 behavior and limits
```

### Pattern 1: Bounded chunked advance with per-chunk drain

**What:** Advance 269,312 ticks as 65 x 4,096 + 3,072 and drain the SCSP FIFO
after every chunk, discarding the samples in Phase 44.
**When to use:** Every `retro_run` for profile 5, before audio submission exists.
**Why:** `vs_instance_advance` caps the budget at 4,096
(`VS_DIRECT_LOAD_TICKS_PER_CALL`, `core.h:12`) and refuses with `VS_NOT_READY`
when pending + worst-case new frames exceed 256 (`src/core.c:2502-2504`;
`src/scsp.c:221-226`). A single 269,312 call is both over the cap and a FIFO
overflow; a full run without draining overflows after 32 chunks (131,072 ticks).

**Verified constants (quote before using):**
```c
/* include/virtuasaturn/core.h:12 */
#define VS_DIRECT_LOAD_TICKS_PER_CALL UINT64_C(4096)
/* include/virtuasaturn/core.h:42-44 */
#define VS_AUDIO_TICKS_PER_FRAME UINT64_C(512)
#define VS_AUDIO_FIFO_FRAMES UINT64_C(256)
#define VS_AUDIO_READ_FRAMES_PER_CALL UINT64_C(256)
/* include/virtuasaturn/core.h:10-13 */
#define VS_DIRECT_LOAD_IMAGE_CAPACITY ((size_t)65536)
#define VS_DIRECT_LOAD_DEFAULT_ADDRESS UINT32_C(0x06004000)
```

**Example (mirrors the already-tested headless loop at `src/headless.c:1708-1777`):**
```c
uint64_t remaining = 269312U; /* 65 * 4096 + 3072 */
while (remaining > 0U) {
    uint64_t chunk = remaining < VS_DIRECT_LOAD_TICKS_PER_CALL
                         ? remaining : VS_DIRECT_LOAD_TICKS_PER_CALL;
    vs_advance_result result;
    vs_status status = vs_instance_advance(g_instance, chunk, &result);
    if (status == VS_NOT_READY) {
        drain_audio(); /* discard; Phase 45 submits instead */
        status = vs_instance_advance(g_instance, chunk, &result);
    }
    if (status != VS_OK) { report_and_stop(); break; }
    remaining -= result.consumed_ticks;
    drain_audio();
    if (result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) {
        report_fault_once(&result); break;
    }
    if (result.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED) break;
    if (result.consumed_ticks == 0U) break; /* never spin */
}
```
*Source: `src/headless.c:1708-1777` (chunk/drain loop), `src/core.c:2502-2504` (FIFO preflight), `src/scsp.c:221-226` (overflow arithmetic).*

### Pattern 2: Copy-or-duplicate presentation

**What:** After the chunks, call `vs_instance_copy_video_frame`; on `VS_OK`
convert and replace the buffer, on `VS_NOT_READY` keep the previous buffer, then
call the video callback once.
**When to use:** Every `retro_run`, including faulted and duplicate runs.
**Why:** The machine publishes a composition only when a complete 71,680-pixel
composition finishes (`src/core.c:1798-1803`); before the first, the copy returns
`VS_NOT_READY` (`core.h:691-704`). The buffer is black-initialized in
`retro_init`/`retro_load_game`/`retro_reset`.

```c
vs_video_frame_info info;
if (vs_instance_copy_video_frame(g_instance, g_rgb555, sizeof g_rgb555, &info) == VS_OK) {
    rgb555be_to_rgb565(g_rgb555, g_frame, 320U * 224U);
}
/* else keep g_frame (black before the first composition) */
g_video_refresh(g_frame, 320U, 224U, 640U);
```
*Source: `src/headless.c:1734-1745` (copy-or-keep precedent), `core.h:691-704`.*

### Pattern 3: Wrapper-local RGB555_BE to RGB565

**What:** Read each big-endian RGB555 word and repack to RGB565 with green
bit-replication; never change the machine.
**When to use:** On every successful `vs_instance_copy_video_frame`.
**Why:** The machine contract is `VS_VIDEO_FORMAT_RGB555_BE`, fields
`B[14:10] G[9:5] R[4:0]`, bit 15 clear, 640 bytes/row (`core.h:260-264,691-704`);
the headless path already extracts the same fields (`src/headless.c:1173-1190`).

```c
static void rgb555be_to_rgb565(const uint8_t *src, uint16_t *dst, size_t pixels)
{
    size_t i;
    for (i = 0; i < pixels; ++i) {
        uint16_t w = (uint16_t)(((uint16_t)src[2U * i] << 8U) | src[2U * i + 1U]);
        uint16_t r5 = (uint16_t)(w & 0x1FU);
        uint16_t g5 = (uint16_t)((w >> 5U) & 0x1FU);
        uint16_t b5 = (uint16_t)((w >> 10U) & 0x1FU);
        uint16_t g6 = (uint16_t)((g5 << 1U) | (g5 >> 4U));
        dst[i] = (uint16_t)((r5 << 11U) | (g6 << 5U) | b5);
    }
}
```
*Source: `.planning/research/libretro-core/RESEARCH.md` section 2.2; `src/headless.c:1173-1190`.*

### Pattern 4: Lifecycle and reset reload

**What:** Create/load in `retro_load_game`; retain the bytes; on reset clear the
machine state and reload the retained bytes; on unload/deinit destroy and clear.
**When to use:** `retro_load_game`, `retro_reset`, `retro_unload_game`,
`retro_deinit`.
**Why:** `vs_instance_reset` calls `clear_execution_state`, which zeroes
`direct_load_ram` and sets `image_loaded = 0` (`src/core.c:520-544,1128-1136`).
`vs_instance_load_direct` also calls `clear_execution_state` and then copies the
image and sets the PC (`src/core.c:1226-1251`). The wrapper must therefore keep
`g_image` to reload after reset.

```c
/* retro_reset */
if (g_instance != NULL && g_image_size > 0U) {
    (void)vs_instance_reset(g_instance); /* clears fault, SCSP, image_loaded */
    if (vs_instance_load_direct(g_instance, g_image, g_image_size,
                                VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                VS_DIRECT_LOAD_DEFAULT_ADDRESS) != VS_OK) {
        send_message("VirtuaSaturn: reset reload refused");
        (void)memset(g_frame, 0, sizeof g_frame);
        g_faulted = 1;
    } else {
        (void)memset(g_frame, 0, sizeof g_frame);
        g_faulted = 0;
    }
}
```
*Source: `src/core.c:520-544,1128-1136,1226-1251`.*

### Pattern 5: Guest-fault stop, keep-last and report-once

**What:** On `VS_ADVANCE_STOP_GUEST_FAULT`, set a sticky fault flag, break the
run, send one `SET_MESSAGE`, and keep presenting `g_frame` on this and later
runs.
**When to use:** Any `vs_instance_advance` result with that stop reason (or any
non-OK status).
**Why:** A recorded fault persists in `instance->fault.kind` until reset/load, so
later advances immediately return `GUEST_FAULT` with zero consumed ticks; the
wrapper must not loop or re-report. A zero-filled 2-byte image decodes as
`VS_SH2_FORM_INVALID` and records `VS_GUEST_FAULT_UNKNOWN_OPCODE`
(`src/sh2_decode.c:454`; `src/sh2.c:544-546`), which is the negative control.

```c
if (result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) {
    if (!g_faulted) {
        char text[96];
        (void)snprintf(text, sizeof text,
                       "VirtuaSaturn: guest fault %u at pc=%08x; stopped",
                       (unsigned)result.fault_kind, (unsigned)result.fault_pc);
        send_message(text); /* static buffer if the frontend defers the copy */
        g_faulted = 1;
    }
    break;
}
```
*Source: `src/core.c:2602-2607` (fault copied to result), `src/sh2.c:544-546`.*

### Anti-Patterns to Avoid

- **Advancing 269,312 ticks in one call:** `vs_instance_advance` returns
  `VS_LIMIT_EXCEEDED` above 4,096 (`src/core.c:2493-2494`).
- **Draining only after the full run:** the FIFO fills after 32 x 4,096 ticks and
  the 33rd chunk returns `VS_NOT_READY` before mutation.
- **Presenting the RGB555 source buffer on `VS_NOT_READY`:** it is stale/garbage;
  present the previous RGB565 `g_frame`.
- **Letting `g_image` be optional on reset:** `vs_instance_reset` wipes it.
- **Re-reporting the fault every run:** guard with a sticky flag.
- **Changing `core.c`/`vdp2.c` to emit RGB565:** the RGB555_BE contract is public
  and covered by existing frame tests.
- **Calling the video callback zero or twice per run:** exactly one, including
  duplicate and fault runs.
- **Using `sleep()`/wall-clock in `retro_run`:** the frontend paces the core.
- **Loading the demo with `game.path = "program.bin"`:** the wrapper rejects a
  non-`.vsimg` suffix; pass a `.vsimg` path or name the committed file
  `demo.vsimg`.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Image admission | A new size/even/address parser | The Phase 43 checks (`src/libretro.c:200-227`) plus `vs_instance_load_direct` | The machine re-validates size, even length, load range and entry; duplicating risks divergence. |
| Frame pacing | A host timer or tick accumulator | `vs_instance_advance` in <=4,096 chunks | The machine caps the budget and reports stops; the wrapper must not fake ticks. |
| RGB conversion | A machine pixel-format change | Wrapper-local RGB555_BE->RGB565 | The machine contract is public and tested; the memo fixes the formula. |
| Audio FIFO | A custom queue | `vs_instance_audio_read` | The machine owns the 256-frame FIFO and the all-or-nothing drain. |
| Fault detection | A wrapper fault format | `vs_advance_result.stop_reason`/`fault_kind` | The machine reports typed faults and PCs. |
| Frame duplication | A new dupe capability path | Keep and re-present the previous buffer | The context chose it; simpler and deterministic. |

**Key insight:** Every hard part (guest execution, composition, FIFO, fault
typing) already exists in the deterministic machine. Phase 44 is a thin,
bounded host adapter; adding machine logic would violate the phase boundary and
the evidence model.

## Common Pitfalls

### Pitfall 1: One-call advance
**What goes wrong:** `retro_run` calls `vs_instance_advance(instance, 269312, ...)`
and gets `VS_LIMIT_EXCEEDED`.
**Why it happens:** The profile-5 advance cap is 4,096
(`VS_DIRECT_LOAD_TICKS_PER_CALL`).
**How to avoid:** Loop 65 x 4,096 + 3,072; assert the arithmetic statically.
**Warning signs:** `VS_LIMIT_EXCEEDED` or zero consumed ticks.

### Pitfall 2: FIFO overflow mid-run
**What goes wrong:** The 33rd 4,096-tick chunk returns `VS_NOT_READY` because
pending + 8 > 256.
**Why it happens:** One frame per 512 ticks fills the 256-frame FIFO after
131,072 ticks.
**How to avoid:** Drain after every chunk; retry once after a drain; break on a
second refusal.
**Warning signs:** `VS_NOT_READY` from `vs_instance_advance`; a run that consumes
fewer than 269,312 ticks.

### Pitfall 3: Reset loses the image
**What goes wrong:** After `retro_reset`, every run reports `NO_IMAGE` and
presents black.
**Why it happens:** `vs_instance_reset` -> `clear_execution_state` zeroes
`direct_load_ram` and sets `image_loaded = 0`.
**How to avoid:** Retain `g_image`/`g_image_size` and call `load_direct` after
reset.
**Warning signs:** `VS_ADVANCE_STOP_NO_IMAGE`; the post-reset demo never renders.

### Pitfall 4: Stale source buffer on duplication
**What goes wrong:** The wrapper converts the RGB555 source even when
`vs_instance_copy_video_frame` returns `VS_NOT_READY`, producing garbage.
**Why it happens:** The source buffer is only valid after `VS_OK`.
**How to avoid:** Convert only on `VS_OK`; otherwise keep `g_frame`.
**Warning signs:** Flicker/garbage before the first composition or between
compositions.

### Pitfall 5: Fault loop or repeated messages
**What goes wrong:** Every run after a fault calls `vs_instance_advance`, gets
`GUEST_FAULT` with zero consumed, and re-reports.
**Why it happens:** The machine's fault is sticky until reset/load.
**How to avoid:** Sticky `g_faulted`; report once; reset clears it.
**Warning signs:** Message spam; a run that makes no progress.

### Pitfall 6: Docker cannot see the demo
**What goes wrong:** The smoke test is asked to load the demo but the file is
absent in the image.
**Why it happens:** `.dockerignore` excludes `build*/`, and the pinned image has
no sh-elf toolchain; `program.bin` is a build-tree output.
**How to avoid:** Commit `demo.vsimg` and `COPY` it (recommended), or build the
pinned binutils toolchain and the `audio_game_fixture` target in the image.
**Warning signs:** `fopen` failure in the smoke test; `audio_game_fixture` build
error "tool not found".

### Pitfall 7: Timeout too tight under QEMU
**What goes wrong:** The smoke test times out on Apple Silicon because the
`linux/amd64` image runs under QEMU.
**Why it happens:** The Phase 43 timeout is 10 s and the Phase 44 test advances
~1.6M ticks across wrapper and reference instances.
**How to avoid:** Raise the `libretro_smoke` timeout (e.g., 60 s) and measure.
**Warning signs:** CTest timeout, not an assertion failure.

### Pitfall 8: Wrong fixture path suffix
**What goes wrong:** `retro_load_game` rejects the demo because `game.path` ends
in `.bin`.
**Why it happens:** The wrapper requires a case-insensitive `.vsimg` suffix when
`path` is non-NULL.
**How to avoid:** Name the committed file `demo.vsimg` or pass a synthetic
`.vsimg` path in the test.
**Warning signs:** `retro_load_game` false with "only .vsimg content is
supported".

## Code Examples

### Independent RGB565 reference from RGB555 bytes

The smallest independent reference is a second profile-5 instance advanced in
lockstep; the test parses its RGB555 bytes with its own formula (never the
wrapper's converter). This is pixel-for-pixel and can fail if the wrapper swaps
fields or mis-expands green.

```c
static void reference_rgb555be_to_rgb565(const uint8_t *src, uint16_t *dst, size_t n)
{
    size_t i;
    for (i = 0; i < n; ++i) {
        uint16_t w = (uint16_t)(((uint16_t)src[2U * i] << 8U) | src[2U * i + 1U]);
        uint16_t r5 = (uint16_t)(w & 0x1FU);
        uint16_t g5 = (uint16_t)((w >> 5U) & 0x1FU);
        uint16_t b5 = (uint16_t)((w >> 10U) & 0x1FU);
        dst[i] = (uint16_t)((r5 << 11U) | (((g5 << 1U) | (g5 >> 4U)) << 5U) | b5);
    }
}
```
*Source: bit fields from `core.h:260-264`; the independent formula from the
CONTEXT decision and memo section 2.2.*

### Deriving RGB565 from the headless PPM (RGB24) cross-check

The headless path writes RGB24 with bit replication
(`r8=(r5<<3)|(r5>>2)`, etc.; `src/headless.c:1173-1190`). Because the expansion
is lossless for the 5-bit fields, the expected RGB565 is recovered exactly:

```c
/* ppm[r],ppm[g],ppm[b] are the 8-bit channels */
uint16_t r5 = (uint16_t)(ppm_r >> 3U);   /* r8 >> 3 == r5 */
uint16_t g6 = (uint16_t)(ppm_g >> 2U);   /* g8 >> 2 == (g5<<1)|(g5>>4) */
uint16_t b5 = (uint16_t)(ppm_b >> 3U);   /* b8 >> 3 == b5 */
uint16_t expected = (uint16_t)((r5 << 11U) | (g6 << 5U) | b5);
```
*Source: `src/headless.c:1173-1190` and the bit-replication algebra; this is the
exact route if the plan builds the headless binary for the named PPM reference.*

### Manifest literal spot checks (independent of the emulator)

From `tests/fixtures/original-four-cell-graphics/manifest.json:133-154` and
`:248-303`, the initial frame's literal RGB555 colors and their RGB565 values
are: background `0 -> 0x0000`; lane `31744 (0x7C00) -> 0x001F`; player
`32767 (0x7FFF) -> 0xFFFF`; token `1023 (0x03FF) -> 0xFFE0`; inactive pip
`1057 (0x0421) -> 0x0841`; collected/win bar `992 (0x03E0) -> 0x07E0`. The
audio demo's video is the same authored graphics program (the audio hunks are
additive; the manifest strip rule proves the original lines intact,
`tests/fixtures/audio-four-cell-game/manifest.json:13-25`).

## State of the Art

| Old Approach | Current Approach | When Changed | Impact |
|--------------|------------------|--------------|--------|
| Static black frame; no machine run | Profile-5 instance + `load_direct` + per-run advance | Phase 44 | The authored demo renders. |
| One-call advance | 65 x 4,096 + 3,072 chunks with per-chunk drain | Phase 44 | Avoids the 4,096 cap and the 256-frame FIFO overflow. |
| No conversion | Wrapper-local RGB555_BE -> RGB565 | Phase 44 | The frontend gets native RGB565 at pitch 640. |
| No reset reload | Retain the image and reload on `retro_reset` | Phase 44 | Reset restarts the demo. |
| Crash/hang on a guest fault | Stop, keep the last frame, report once | Phase 44 | The frontend survives malformed content. |

**Deprecated/outdated:** the Phase 43 "black frame only" documentation and its
10 s smoke-test assumption; both are superseded by Phase 44.

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | The audio demo's first completed composition lands inside run 2 (ticks 269,312..538,624), inferred from the graphics baseline `first_changed = 499712` plus the audio `boot_ticks = 2389` | Summary, Validation | The smoke test would see black at run 2; make the test scan a few runs for the first non-black frame instead of hard-coding run 2. |
| A2 | Committing `demo.vsimg` (9,024 bytes, SHA-256 `0fad450b...`) is acceptable for the Docker smoke test and release | Summary, Environment | If the owner rejects a tracked generated binary, the Dockerfile must build the pinned sh-elf toolchain and `audio_game_fixture`. |
| A3 | A Docker-built sh-elf binutils from `binutils-2.47.tar.xz` reports `2.47.20260726` and passes `sh2_admission` | Environment, Open Questions | A version mismatch would fail fixture admission; the committed-fixture option avoids it. |
| A4 | The smoke test needs a longer timeout under QEMU amd64 | Pitfalls, Validation | A 10 s timeout may flake; use 60 s and measure. |
| A5 | A second in-test profile-5 instance is an acceptable independent reference for the conversion | Summary, Code Examples | The criterion names the headless PPM path; add the PPM cross-check if literal compliance is required. |
| A6 | The 2-byte zero image records `UNKNOWN_OPCODE` on tick 1 | Pattern 5, Validation | If it does not fault, use a different fault image; the code path is clear but was not executed this session. |
| A7 | The demo does not compose again without input after the initial frame | Validation | If it does, the duplication test would fail; the program's control flow (`r15 == 0` -> publish, no draw) supports the assumption. |

**If this table is empty:** it is not; the above are the claims that need
confirmation or empirical checks during execution.

## Open Questions (RESOLVED)

1. **Docker fixture availability: committed `demo.vsimg` vs toolchain build.** RESOLVED: commit `tests/fixtures/audio-four-cell-game/demo.vsimg` with a SHA-256 check; no Docker toolchain builder stage. Reversible default recorded in CONTEXT.md and carried by both plans.
   - What we know: `.dockerignore` excludes `build*/`; the image has no sh-elf
     toolchain; `program.bin` is a build-tree output; the pinned archive and
     version are recorded.
   - Recommendation adopted: commit `demo.vsimg` with a SHA-256 check (smallest,
     deterministic, release-needed); the toolchain builder stage remains a
     documented fallback only.

2. **Independent reference: second instance vs headless PPM.** RESOLVED: the smoke test advances a second in-test profile-5 instance and converts its RGB555 bytes with a test-local converter derived from the headless PPM algebra, plus manifest literal spot checks; never the wrapper converter. The literal headless binary in Docker is not required.
   - What we know: both are independent of the wrapper converter; the PPM
     derivation is exact (`r8>>3`, `g8>>2`, `b8>>3`).
   - Recommendation adopted: second instance as the primary full-frame
     reference and the manifest literal colors as spot checks.

3. **Exact first-composition tick for the audio demo.** RESOLVED: the smoke test scans a bounded run window for the first non-black frame instead of hard-coding a run; tighten only after an observed pass.
   - What we know: the graphics baseline publishes at ~499,712; the audio boot
     adds ~2,389 ticks; both fit run 2.
   - Recommendation adopted: scan runs for the first non-black frame and
     compare at that run.

4. **Real-time throughput on the Steam Deck.** RESOLVED: deferred to Phase 46's Deck release check or a follow-up; no real-time performance is claimed before measurement.
   - What we know: the memo flags ~16.1M ticks/s as unmeasured; the smoke test
     is not a real-time benchmark.
   - Recommendation adopted: measure in Phase 46 or a follow-up; do not claim
     real-time performance before measuring.

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| Docker + buildx | Pinned Linux build + smoke test | Yes | Docker 29.5.2 / buildx 0.34.0 | Native x86_64 CI runner |
| Python 3 | Fixture build/admission (if toolchain option) | Yes | 3.15.2 | — |
| CMake | Build | Yes | 4.4.3 | — |
| C compiler | Build | Yes | Apple clang 21.0.0 | — |
| GNU sh-elf binutils | Fixture build (if toolchain option) | Yes (local) | 2.47.20260726 | Commit `demo.vsimg`; or build in Docker |
| `program.bin` fixture | Smoke content test | Yes (local `build/headless`) | 9,024 B, SHA-256 `0fad450b...` | Commit `demo.vsimg` |

**Missing dependencies with no fallback:** none in the local environment. The
only structural gap is inside the pinned Docker image: it has neither the SH-2
toolchain nor the fixture, so the plan must add the committed `demo.vsimg` or a
toolchain builder stage.

**Missing dependencies with fallback:** Docker-built sh-elf toolchain (fallback:
committed fixture); headless PPM reference (fallback: second in-test instance).

## Validation Architecture

> `workflow.nyquist_validation` is `true` in `.planning/config.json`, so this
> section is included.

### Test Framework

| Property | Value |
|----------|-------|
| Framework | CTest 4.4.3 + the pinned Debian x86_64 Docker build; `tests/libretro_smoke.c` is a C `dlopen` harness |
| Config file | `CMakeLists.txt` (`VS_ENABLE_LIBRETRO`, smoke registration at `:1059-1067`), `Dockerfile.libretro` |
| Quick run command | `./scripts/check.sh --headless` (macOS gate, machine unchanged) |
| Full suite command | `./scripts/check.sh --headless` plus `docker buildx build --platform linux/amd64 -f Dockerfile.libretro .` |
| Libretro smoke command | `ctest --test-dir build-libretro -R '^libretro_smoke$' --output-on-failure` |

### Phase Requirements -> Test Map

| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|-------------|
| LIB-03 | Valid `.vsimg` creates/loads a profile-5 instance and renders the demo | integration (Docker smoke) | `ctest --test-dir build-libretro -R '^libretro_smoke$'` | Wave 0 (extend `tests/libretro_smoke.c`) |
| LIB-03 | 65,537-byte, odd, non-`.vsimg`, empty and NULL inputs are rejected with a message and no crash | unit (smoke) | same | Existing checks at `tests/libretro_smoke.c:181-214`; add message assertions |
| LIB-03 | 65,536-byte boundary is accepted; a 2-byte zero image faults without crashing | unit (smoke) | same | Wave 0 |
| LIB-04 | Each `retro_run` advances 269,312 ticks in <=4,096 chunks and drains the FIFO | integration (smoke + reference instance) | same | Wave 0 |
| LIB-04 | One `retro_video_refresh` per run at 320x224 pitch 640 | unit (smoke) | same | Existing checks at `:297-315`; extend to every run |
| LIB-04 | RGB555_BE -> RGB565 is pixel-exact vs an independent reference | integration (smoke) | same | Wave 0 |
| LIB-04 | No-new-composition runs duplicate the previous frame; before the first the frame is black | unit (smoke) | same | Wave 0 |
| LIB-04 | Reset reloads the image and restarts the demo | unit (smoke) | same | Wave 0 |
| LIB-04 | A guest fault stops advancing, keeps the last frame and reports once | unit (smoke) | same | Wave 0 |

### Negative Controls (required)

| Control | Expected observation |
|---------|----------------------|
| 65,537-byte image | `retro_load_game` false; message; no instance; no crash |
| Odd-length image (3 bytes) | `retro_load_game` false; message |
| Non-`.vsimg` path (`smoke.bin`) | `retro_load_game` false; message |
| Empty size / NULL data / NULL game | `retro_load_game` false; message |
| Frontend rejects RGB565 | `retro_load_game` false; message (closes Phase 43 IN-09) |
| 2-byte zero image | First run: one video callback, black frame, one fault message; second run: one callback, no new message; process exits 0 |
| No-new-composition run | Frame byte-identical to the previous run |
| Before-first run | Frame all zero |
| Reset after fault | Fault cleared; next run faults again with a new message |
| 32 chunks without draining (throwaway instance) | 33rd `vs_instance_advance` returns `VS_NOT_READY` (proves why per-chunk drain is required) |

### Sampling Rate

- **Per task commit:** `./scripts/check.sh --headless` for machine-unchanged
  wrapper/test edits; the Docker smoke for libretro changes.
- **Per wave merge:** both the macOS headless gate and the Docker smoke.
- **Phase gate:** both green before `/gsd-verify-work`; the real RetroArch/Deck
  load stays a deferred human check (Phase 43 carried it; Phase 46 re-covers it).

### Wave 0 Gaps

- [ ] Extend `tests/libretro_smoke.c` with the demo load, run, compare,
      duplication, reset and fault assertions.
- [ ] Add `tests/fixtures/audio-four-cell-game/demo.vsimg` (recommended) with a
      SHA-256 check, or add a Docker toolchain builder stage.
- [ ] Update `CMakeLists.txt` to pass the fixture path and raise the timeout.
- [ ] No `Dockerfile.libretro` change: the committed fixture is already inside the build context via `COPY . .`.
- [ ] Update `docs/libretro-core.md` for the Phase 44 behavior and limits.
- [ ] No new test framework: CTest and the existing Docker recipe cover it.

## Security Domain

`security_enforcement` is `true` (ASVS level 1). The phase's only untrusted
input is the frontend-supplied `.vsimg` bytes; the machine already bounds and
validates them.

### Applicable ASVS Categories

| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | No | No accounts or sessions. |
| V3 Session Management | No | No session state. |
| V4 Access Control | No | No principals or permissions. |
| V5 Input Validation | Yes | Bounded size (<=65,536), even length, `.vsimg` suffix, load/entry `0x06004000`; the machine re-validates; a guest fault stops execution instead of crashing. |
| V6 Cryptography | No | No cryptography in this phase. |

### Known Threat Patterns for the libretro wrapper stack

| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Oversized/malformed `.vsimg` | Tampering / DoS | Reject before copy; bounded `g_image`; the machine's loader re-validates. |
| Guest fault/illegal instruction | DoS | Stop advancing, keep the last frame, report once, never abort. |
| Unbounded loop / hang | DoS | Bounded 4,096-tick chunks and 269,312-tick runs; no wall-clock/sleep. |
| Buffer overrun in conversion | Tampering | Fixed 143,360-byte source/destination buffers; 71,680-pixel loop. |
| Untrusted path handling | Tampering | The wrapper consumes in-memory bytes; it never opens `game->path`. |
| FIFO overflow | DoS | Per-chunk drain and the machine's `VS_NOT_READY` preflight. |

## Sources

### Primary (HIGH confidence)

- `include/virtuasaturn/core.h:10-13,42-48,113-128,260-264,680-704,719-722` —
  constants, profiles, advance/copy/audio contracts.
- `src/core.c:520-544,879-914,1103-1125,1128-1136,1226-1251,1798-1803,2482-2613`
  — reset/load/audio/frame/advance/composition behavior.
- `src/scsp.c:180-245`, `src/scsp.h:75,94-97` — FIFO render, overflow, drain.
- `src/sh2.c:505-547`, `src/sh2_decode.c:454` — invalid-opcode fault path.
- `src/headless.c:1173-1190,1462-1777` — RGB555-to-RGB24 reference and the
  profile-5 chunk/drain loop.
- `src/libretro.c:200-260` — Phase 43 admission and lifecycle.
- `tests/libretro_smoke.c` — existing dlopen harness and assertions.
- `tests/fixtures/audio-four-cell-game/manifest.json:13-25,40-42,112-116,141-154`
  — image identity, strip rule, observations.
- `tests/fixtures/original-four-cell-graphics/manifest.json:133-154,248-303,329-340`
  — literal colors/raster contract and observed composition timing.
- `CMakeLists.txt:66-95,308-328,1059-1067` — libretro target, fixture target,
  smoke registration.
- `Dockerfile.libretro:1-51`, `.dockerignore` — pinned build and context filter.
- `scripts/build_sh2_tracer.py:69,825-848`, `scripts/sh2_admission.py:17,22-28`
  — tool root and pinned version.
- `third_party/libretro/libretro.h:7668-7691,9666-9684,10000-10012` — RGB565
  recommendation, video callback, `retro_run` input-poll rule.
- Local observation: `build/headless/fixtures/audio-four-cell-game/program.bin`
  is 9,024 bytes with SHA-256 `0fad450bc8dd9e90bd0aa6d5286a3db01edf69e2e4c2b76e58a460c36d05fa42`;
  the local sh-elf tools report `2.47.20260726`.

### Secondary (MEDIUM confidence)

- `.planning/research/libretro-core/RESEARCH.md` sections 2.1-2.4, 4.1, 5.4, 9.2
  — conversion formula, pacing, content rules, smoke-test shape, risks.
- `.planning/phases/43-libretro-api-and-build-skeleton/43-PATTERNS.md`,
  `43-VALIDATION.md`, `43-VERIFICATION.md` — established wrapper/test patterns
  and the deferred real-frontend check.

### Tertiary (LOW confidence)

- None newly fetched. The libretro API facts are grounded in the vendored
  header and the memo's cited docs; the Docker toolchain version is an inference
  from the pinned archive.

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — the vendored header, in-repo machine and Phase 43
  build are read directly.
- Architecture: HIGH — the advance/copy/reset/fault mechanics are read in
  `src/core.c`; the only inference is the audio demo's exact publish tick.
- Pitfalls: HIGH for the FIFO/4,096 cap/reset/fault; MEDIUM for the Docker
  fixture path and QEMU timeout.
- Conversion reference: HIGH for the bit fields and the PPM derivation algebra;
  MEDIUM for which reference the plan will adopt.

**Research date:** 2026-12-10
**Valid until:** 2027-01-09 (30 days; the machine and Phase 43 wrapper are
stable, the libretro header is pinned, and the Docker recipe is digest-pinned).
