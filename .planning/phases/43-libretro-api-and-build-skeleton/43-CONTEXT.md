# Phase 43: Libretro API and build skeleton - Context

**Gathered:** 2026-12-10
**Status:** Ready for planning

<domain>
## Phase Boundary

Produce a loadable Linux x86_64 `virtuasaturn_libretro.so` that exports all 25 libretro API symbols, reports the core's system and AV info, and loads a trivial `.vsimg`; vendor the MIT `libretro.h` with its notice; add an optional CMake shared-library target, a `.info` file, a pinned Debian x86_64 Docker build, and a dlopen smoke test. Content/video behavior is Phase 44; input/audio is Phase 45; packaging/release is Phase 46. This phase covers LIB-01, LIB-02 and LIB-08.

</domain>

<decisions>
## Implementation Decisions

### Core ABI and metadata
- Implement all 25 libretro exports; optional behavior is honest and trivial: `retro_serialize_size` returns 0, serialize/unserialize return false, memory data/size return NULL/0, cheats are no-ops. `retro_load_game` validates and stores a `.vsimg` (full profile-5 load lands in Phase 44). — **Reversibility:** reversible — new wrapper code.
- `retro_get_system_info` reports name `VirtuaSaturn`, version `0.1.0`, extension `vsimg`, `need_fullpath=false` (the frontend loads the small image into memory), `block_extract=false`; `retro_get_system_av_info` reports 320x224, RGB565, and the model-derived frame rate. — **Reversibility:** reversible — metadata.
- `retro_set_environment` negotiates `RETRO_ENVIRONMENT_SET_PIXEL_FORMAT` (RGB565) and `SET_INPUT_DESCRIPTORS` (one digital Saturn pad). — **Reversibility:** reversible — wrapper.

### Vendoring and build
- Vendor `libretro.h` under `third_party/libretro/` with its MIT text, and extend the root `NOTICE` to name it. — **Reversibility:** reversible — third-party notice.
- Add an optional `-DVS_ENABLE_LIBRETRO=ON` CMake target that builds `virtuasaturn_libretro.so` from the existing static core with PIC, a version script exposing only the 25 `retro_*` symbols, and no SOVERSION. The existing static library, CLI and macOS targets keep building and passing unchanged; the default is OFF. — **Reversibility:** reversible — build option.
- The libretro target is not part of the macOS headless CTest selection; its smoke test runs in the Linux Docker build. — **Reversibility:** reversible — test wiring.

### Docker and smoke test
- A pinned Debian x86_64 Docker recipe configures and builds with `VS_ENABLE_LIBRETRO=ON`; the smoke test dlopens the `.so`, resolves all 25 symbols, checks `retro_get_system_info`/`av_info`, loads a trivial `.vsimg`, and runs two frames. — **Reversibility:** reversible — build/test recipe.
- The `.info` file declares `display_name`, `corename`, `manufacturer`, `categories`, `license=Apache-2.0`, `supported_extensions=vsimg`, and `savestate=false`, `cheats=false`, `memory_descriptors=false`. — **Reversibility:** reversible — metadata file.

### Decided autonomously
- [ABI] Q: "Which symbols and how are optional ones handled?" → Selected: "All 25 exports; optional behavior trivial and honest (serialize 0, memory NULL, cheats no-op)" — new wrapper, reversible.
- [Metadata] Q: "What system/AV info?" → Selected: "VirtuaSaturn 0.1.0, vsimg, need_fullpath, 320x224 RGB565, model frame rate" — metadata.
- [Vendoring] Q: "How is libretro.h handled?" → Selected: "Vendor third_party/libretro/libretro.h with MIT text; extend NOTICE" — notice.
- [Build] Q: "How is the core built?" → Selected: "Optional VS_ENABLE_LIBRETRO=ON shared target with PIC, version script, no SOVERSION; default OFF; existing targets unchanged" — build option.
- [Docker] Q: "How is the Linux build/smoke test done?" → Selected: "Pinned Debian x86_64 Docker build plus a dlopen/25-symbol/trivial-image/two-frame smoke test" — recipe.
- [Info] Q: "What does the .info declare?" → Selected: "Apache-2.0, vsimg, savestate/cheats/memory_descriptors false" — metadata file.

### Claude's Discretion
Exact file layout under `src/`, the version-script contents, the CMake option placement, and the smoke-test harness are at Claude's discretion. Reuse the existing static library and the `src/headless.c` frame/audio seams; do not change the machine.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `src/headless.c` (public API usage, PPM/WAV paths), `src/host/macos/main.m` (host boundary), `include/virtuasaturn/core.h` (public machine API), `CMakeLists.txt` (static library and target patterns), `NOTICE`.
- `.planning/research/libretro-core/RESEARCH.md` (the implementation-ready memo).

### Established Patterns
- Additive, optional build targets; no machine change; headless gate unchanged; honest capability declarations; small dependency tree.

### Integration Points
- `CMakeLists.txt` (option + target + smoke test), `third_party/libretro/`, `src/libretro.c` (new), `virtuasaturn_libretro.info`, `NOTICE`, `docs/`.

</code_context>

<specifics>
## Specific Ideas

Use the memo's section 5 for the CMake/version-script/Docker recipe and section 8 for the honest limits. The first core is profile 5 (video + audio) with the `.vsimg` direct-load content; Phase 43 only needs the skeleton to load and present a black frame. Do not declare `cue|bin|chd` or `supports_no_game=true`.

</specifics>

<deferred>
## Deferred Ideas

Content/video (Phase 44), input/audio (Phase 45), packaging/release (Phase 46), retail disc/BIOS/firmware, profile-9 graphics in the core, save states, 44.1 kHz resampler, PAL, multitap/analog, cheats, and commercial compatibility.

</deferred>
