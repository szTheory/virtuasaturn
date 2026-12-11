# Phase 44: Content and video - Pattern Map

**Mapped:** 2026-12-10
**Files analyzed:** 7 new/modified
**Analogs found:** 6 strong / 7 total (the committed binary fixture has no code analog)

All analog paths below were checked with `git ls-files -- <path>` and are tracked source. No gitignored mirror paths are named.

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|---|---|---|---|---|
| `src/libretro.c` (modify) | adapter (libretro core wrapper) | request-response / callback loop | itself (Phase 43) + `src/headless.c` profile-5 loop + `tests/original_audio_game_consumer.c` | exact (self) + role-match |
| `tests/libretro_smoke.c` (modify) | test harness (`dlopen`) | request-response / callback assertions | itself (Phase 43) + `tests/original_audio_game_consumer.c` | exact (self) + role-match |
| `tests/fixtures/audio-four-cell-game/demo.vsimg` (new) | data fixture (binary image) | file I/O (build-time copy) | `tests/fixtures/audio-four-cell-game/manifest.json` (identity record) | partial (data, not code) |
| `CMakeLists.txt` (modify) | build config | build-time | itself (smoke registration `:1055-1068`, fixture block `:308-328`) | exact (self) |
| `Dockerfile.libretro` (modify, only for Option B) | build config | build-time | itself (`:14-32`) | exact (self) |
| `.dockerignore` (verify; change only for Option B) | build config | build-time | itself (`:1-8`) | exact (self) |
| `docs/libretro-core.md` (modify) | docs | n/a | itself (`:1-12,86-110`) | exact (self) |

Scope note: do **not** modify the deterministic machine sources (`src/core.c`, `src/vdp2.c`, `src/scsp.c`, `src/sh2*.c`, `src/headless.c`) or `scripts/check.py`.

## Pattern Assignments

### `src/libretro.c` (adapter, request-response / callback loop)

**Analog:** itself (Phase 43) plus the already-tested profile-5 lifecycle in
`src/headless.c:1673-1777` and `tests/original_audio_game_consumer.c:532-560`.

**Imports and static state** (`src/libretro.c:10-37`) — keep this shape; add only
the machine handle and source buffer:
```c
#include "libretro.h"
#include "virtuasaturn/core.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define VS_LIBRETRO_WIDTH 320U
#define VS_LIBRETRO_HEIGHT 224U
#define VS_LIBRETRO_PITCH (VS_LIBRETRO_WIDTH * 2U)

static retro_environment_t g_environment;
static retro_video_refresh_t g_video_refresh;
static uint8_t g_image[VS_DIRECT_LOAD_IMAGE_CAPACITY];
static size_t g_image_size;
static int g_loaded;
static uint16_t g_frame[VS_LIBRETRO_WIDTH * VS_LIBRETRO_HEIGHT];
```
Add `static vs_instance *g_instance;`, `static uint8_t g_rgb555[320U * 224U * 2U];`
(143,360 bytes), and `static int g_faulted;` following the same static-buffer,
no-per-frame-allocation convention.

**Message pattern** (`src/libretro.c:70-80`) — reuse for load/reset/fault text:
```c
static void send_message(const char *text)
{
    struct retro_message message;
    if (g_environment == NULL) return;
    message.msg = text;
    message.frames = 180U;
    (void)g_environment(RETRO_ENVIRONMENT_SET_MESSAGE, &message);
}
```
Caution: the frontend may defer the copy, so for the snprintf-built fault text use
a static buffer (e.g. `static char g_message[96];`), not a stack array.

**Admission pattern to extend** (`src/libretro.c:200-227`) — Phase 43 checks stay
first; add create/load after `negotiate_environment()` and before `g_loaded = 1`:
```c
if (!negotiate_environment()) { ... return false; }
(void)memcpy(g_image, game->data, game->size);
g_image_size = game->size;
g_loaded = 1;
```
On create/load failure: destroy any partial instance, `send_message(...)`, clear
`g_image_size`/`g_loaded`, return `false`.

**Lifecycle create/load precedent** (`src/headless.c:1673-1686`):
```c
status = vs_instance_create((vs_profile_id)profile_id, &instance);
if (status != VS_OK || instance == NULL) { /* fail */ }
status = vs_instance_load_direct(instance, image, image_size,
                                 VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                                 VS_DIRECT_LOAD_DEFAULT_ADDRESS);
if (status != VS_OK) { /* fail */ }
```
`vs_instance_create` requires `out_instance` to point at storage initialized to
NULL (`core.h:618-620`); `vs_instance_load_direct` validates size/even/address
itself (`src/core.c:1226-1252`).

**Chunk-and-drain advance loop** (`src/headless.c:1708-1777`) — the reference for
`retro_run`; mirror the `min(remaining, 4096)` chunking and per-chunk drain:
```c
while (consumed_ticks < ticks) {
    const uint64_t remaining = ticks - consumed_ticks;
    const uint64_t request = remaining < VS_DIRECT_LOAD_TICKS_PER_CALL ?
        remaining : VS_DIRECT_LOAD_TICKS_PER_CALL;
    status = vs_instance_advance(instance, request, &last_result);
    if (status != VS_OK) { /* fail */ }
    consumed_ticks += last_result.consumed_ticks;
    if (last_result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) { /* stop */ }
    if (last_result.consumed_ticks == 0) { /* no_progress */ }
    /* drain: vs_instance_audio_read until frames == 0 */
}
```
Phase 44 drives exactly `269312U` ticks (`65 * 4096 + 3072`), retries once after
`VS_NOT_READY` following a drain, and discards drained samples
(`vs_instance_audio_read`, `core.h:705-722`).

**Copy-or-keep presentation** (`src/headless.c:1734-1746`):
```c
const vs_status copy_status =
    vs_instance_copy_video_frame(instance, rgb555, sizeof rgb555, &frame_info);
if (copy_status == VS_OK) {
    have_frame = 1;
} else if (copy_status != VS_NOT_READY) {
    /* hard failure */
}
```
In `retro_run`, convert only on `VS_OK`; on `VS_NOT_READY` keep `g_frame`.
Then call `g_video_refresh(g_frame, 320U, 224U, 640U)` exactly once.

**Conversion pattern** (`src/headless.c:1173-1190`) — same bit fields, RGB565
destination instead of RGB24:
```c
const unsigned word = ((unsigned)rgb555[pixel * 2U] << 8U) |
                      (unsigned)rgb555[pixel * 2U + 1U];
const unsigned r5 = word & 0x1fU;
const unsigned g5 = (word >> 5U) & 0x1fU;
const unsigned b5 = (word >> 10U) & 0x1fU;
/* RGB565: (r5 << 11) | (((g5 << 1) | (g5 >> 4)) << 5) | b5 */
```

**Reset pattern** — current stub at `src/libretro.c:255-260` must change from
clearing the image to:
```c
if (g_instance != NULL && g_image_size > 0U) {
    (void)vs_instance_reset(g_instance);   /* clears fault, SCSP, image_loaded */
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
Rationale: `vs_instance_reset` -> `clear_execution_state` zeroes
`direct_load_ram` and `image_loaded` (`src/core.c:520-544,1226-1252`), so the
retained `g_image` must be reloaded.

**Fault pattern** — from `vs_advance_result` (`core.h:130-191`), sticky flag,
report once, break; later runs skip `vs_instance_advance` and still present:
```c
if (result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) {
    if (!g_faulted) {
        (void)snprintf(g_message, sizeof g_message,
                       "VirtuaSaturn: guest fault %u at pc=%08x; stopped",
                       (unsigned)result.fault_kind, (unsigned)result.fault_pc);
        send_message(g_message);
        g_faulted = 1;
    }
    break;
}
```

**Teardown** — `retro_unload_game` (`:238-243`) and `retro_deinit` (`:89-100`)
must call `vs_instance_destroy(&g_instance)` (null-safe per `core.h:723-724`),
clear `g_image_size`/`g_loaded`/`g_faulted`, and zero `g_frame`. Do not free the
static buffers.

---

### `tests/libretro_smoke.c` (test harness, request-response)

**Analog:** itself (Phase 43) plus the public-API lifecycle checks in
`tests/original_audio_game_consumer.c:532-560`.

**Harness shape** (`tests/libretro_smoke.c:10-63`) — keep the `CHECK` macro and
`RESOLVE`/`dlopen` structure:
```c
#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "libretro_smoke:%d: check failed: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)
```
```c
handle = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
RESOLVE(handle, p_retro_load_game, "retro_load_game");
```

**Callback counters to extend** (`tests/libretro_smoke.c:44-132`) — add
`g_last_video_data`, a message counter and a last-message capture in
`environment_callback`'s `RETRO_ENVIRONMENT_SET_MESSAGE` branch (`:91-93`),
and record pixel bytes in `video_refresh_callback` (`:97-104`). Existing shape
checks (`data == NULL || width != 320U || height != 224U || pitch != 640U`) are
the exact LIB-04 assertion; extend from one sample to every run.

**Admission negative controls** (`tests/libretro_smoke.c:181-214`) — keep and add
message assertions; the valid load moves to the demo fixture:
```c
CHECK(!p_retro_load_game(NULL));
/* NULL data, size 0, 65537, odd 3, .bin suffix */
CHECK(p_retro_load_game(valid_game));
```

**Fixture loading and argv** — the harness currently requires exactly one argv
(`:225-228`). Change to accept the fixture path (e.g. `argc != 3` usage
`<so> <demo.vsimg>`), `fopen`/`fread` the image bounded to
`VS_DIRECT_LOAD_IMAGE_CAPACITY`, and pass a `.vsimg` path in `game.path` (the
wrapper rejects `.bin`, `src/libretro.c:173-217`). Use the project's bounded-read
convention (cf. `src/headless.c:1464-1467` comment on `capacity + 1`).

**Independent RGB565 reference** (from RESEARCH Code Examples) — a test-local
formula, never the wrapper converter:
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
Primary reference: a second profile-5 instance advanced in lockstep, its RGB555
bytes converted by the formula above; spot-check literal colors from
`tests/fixtures/original-four-cell-graphics/manifest.json:133-154` (background
`0x0000`, lane `0x001F`, player `0xFFFF`, token `0xFFE0`, inactive pip `0x0841`,
win bar `0x07E0`).

**Assertion order** — follow the existing linear `main`: metadata/admission
(`:270-292`), then run/callback checks (`:297-315`), then serialization/teardown
(`:317-330`). New checks slot in after admission: first run frame, first
non-black frame (scan runs 2..4 per Assumption A1), duplication, pixel-exact
conversion, reset reload, fault keep-last + one message.

---

### `tests/fixtures/audio-four-cell-game/demo.vsimg` (data fixture)

**Analog:** `tests/fixtures/audio-four-cell-game/manifest.json` (tracked
identity record). There is no code analog; this is a byte-identical copy of the
image the fixture builder already produces from the tracked `program.s`.

**Identity to assert** (`manifest.json:112-116`):
```json
"image_identity": {
  "program_bin_bytes": 9024,
  "program_bin_sha256": "0fad450bc8dd9e90bd0aa6d5286a3db01edf69e2e4c2b76e58a460c36d05fa42",
  "program_elf_sha256": "c17b777acc7b54cb28a020d20ce9873bbffcadeca5560ac199ae77b8feef98e5"
}
```
Provenance: generated by `scripts/build_sh2_tracer.py --fixture
audio-four-cell-game` (CMake target block `:308-328`), pinned toolchain
`2.47.20260726` (`manifest.json:37-42`). CMake should `file(SHA256 ...)` the
committed file and compare against the manifest digest. Do not hand-edit.

---

### `CMakeLists.txt` (build config)

**Analog:** itself — smoke registration (`:1055-1068`) and the fixture custom
command (`:308-328`).

**Current registration** (`:1059-1068`):
```cmake
if(VS_ENABLE_LIBRETRO AND UNIX AND NOT APPLE)
    add_executable(libretro_smoke tests/libretro_smoke.c)
    target_include_directories(libretro_smoke SYSTEM PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/libretro")
    target_link_libraries(libretro_smoke PRIVATE ${CMAKE_DL_LIBS})
    add_dependencies(libretro_smoke virtuasaturn_libretro)
    add_test(NAME libretro_smoke COMMAND libretro_smoke
        $<TARGET_FILE:virtuasaturn_libretro>)
    set_tests_properties(libretro_smoke PROPERTIES TIMEOUT 10)
endif()
```
Changes: pass the committed fixture path as the second command argument, and
raise `TIMEOUT` to 60 (QEMU amd64, RESEARCH Pitfall 7):
```cmake
add_test(NAME libretro_smoke COMMAND libretro_smoke
    $<TARGET_FILE:virtuasaturn_libretro>
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-four-cell-game/demo.vsimg")
set_tests_properties(libretro_smoke PROPERTIES TIMEOUT 60)
```
For Option A, the fixture path is source-tree (committed), so no
`add_dependencies` on `audio_game_fixture` is needed. Add the `file(SHA256 ...)`
identity check near the registration. If Option B is chosen instead, depend on
the `audio_game_fixture` target (`:328`) and pass `${AUDIO_GAME_FIXTURE}`.

---

### `Dockerfile.libretro` (build config; Option B only)

**Analog:** itself (`:14-32`).

With the recommended Option A (committed `demo.vsimg`), **no Dockerfile change
is required**: `COPY . .` at `:20` already includes the tracked fixture because
`.dockerignore` excludes only `.git/`, `build*/`, `.planning/`, `.claude/` and
`**/.DS_Store`. Only if the owner rejects a tracked binary does Option B apply:
install `curl xz-utils` alongside the existing packages (`:14-17`), add a builder
stage that downloads the pinned `binutils-2.47.tar.xz`, verifies its SHA-256
(`manifest.json:40-42`), builds `sh-elf`, then builds `audio_game_fixture` and
passes `${AUDIO_GAME_FIXTURE}` to the smoke test.

---

### `.dockerignore` (verify; Option B only)

**Analog:** itself (`:1-8`).
```text
.git/
build*/
.planning/
.claude/
**/.DS_Store
```
Option A needs no change. Verify `tests/fixtures/audio-four-cell-game/demo.vsimg`
is not matched (it is not). Do not remove `build*/`: a host CMakeCache copied
into the context breaks the in-image configure (`:2-4` comment).

---

### `docs/libretro-core.md` (docs)

**Analog:** itself (`:1-12`, `:86-110`).

Update the Phase 43-only statements: "does not yet run the machine" (`:10-12`)
and the "Honest Phase 43 limits" black-frame bullet (`:94-98`). Keep the
existing structure and sections (Build, Docker, Install, Content policy,
Limits). State the Phase 44 facts: profile-5 instance + `load_direct` at
`0x06004000`, 269,312 synthetic ticks per run in <=4,096 chunks with FIFO
drain/discard, one 320x224 RGB565 frame per run at pitch 640 with last-frame
duplication, reset reload, fault survival. Keep the synthetic-time and
no-commercial-compatibility caveats; note audio submission is Phase 45.

## Shared Patterns

### Bounded untrusted content
**Source:** `src/libretro.c:200-227` (admission) + `src/core.c:1226-1252` (machine re-validation).
**Apply to:** `retro_load_game`, `retro_reset`, smoke fixture read.
Copy bytes only after size/even/suffix checks; never open `game->path`; the
machine re-validates the load range and entry.

### Bounded execution, no wall clock
**Source:** `src/headless.c:1708-1777`, `core.h:676-690`.
**Apply to:** `retro_run`.
Chunk at `VS_DIRECT_LOAD_TICKS_PER_CALL`, bound every loop by ticks, break on
zero `consumed_ticks`, never `sleep()`.

### Static buffers, no per-frame allocation
**Source:** `src/libretro.c:31-37`.
**Apply to:** `src/libretro.c`.
`g_image` (64 KiB), `g_rgb555` (143,360 B), `g_frame` (143,360 B), `g_message`
(96 B) are file-scope statics; no malloc in the wrapper.

### Diagnostics
**Source:** `src/libretro.c:70-80`.
**Apply to:** load, validation, reset, guest fault.
`RETRO_ENVIRONMENT_SET_MESSAGE` with `frames = 180`; fault text in a static
buffer; report the fault once via a sticky flag.

### Test assertion style
**Source:** `tests/libretro_smoke.c:10-16,181-214,297-315`.
**Apply to:** all new smoke assertions.
Linear `main`, `CHECK(...)`, stderr line-number diagnostics, callback counters
reset before each measured phase, `PASS` printed only at the end.

## No Analog Found

| File | Role | Data Flow | Reason |
|------|------|-----------|--------|
| `tests/fixtures/audio-four-cell-game/demo.vsimg` | data fixture | file I/O | Binary data artifact; copy from the tracked `program.s` build output and verify by SHA-256. No code pattern applies. |

## Metadata

**Analog search scope:** `src/`, `tests/`, `include/`, `CMakeLists.txt`, `Dockerfile.libretro`, `.dockerignore`, `docs/`, `tests/fixtures/`.
**Files scanned:** 15 (7 targets + 8 analog/context files).
**Tracked-source verification:** `git ls-files --` confirmed every named source analog is tracked; `build/` artifacts were deliberately not used as analog paths.
**Pattern extraction date:** 2026-12-10
