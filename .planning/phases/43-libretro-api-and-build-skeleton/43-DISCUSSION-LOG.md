# Phase 43: Libretro API and build skeleton - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-10
**Phase:** 43-libretro-api-and-build-skeleton
**Areas discussed:** Six reversible technical choices decided autonomously; no hard-to-reverse or preference question.

---

## Claude's Discretion

Exact file layout under `src/`, the version-script contents, the CMake option placement and the smoke-test harness were delegated to Claude.

## Decided autonomously

[auto] [ABI] — Q: "Which symbols and how are optional ones handled?" → Selected: "All 25 exports; optional behavior trivial and honest (serialize 0, memory NULL, cheats no-op)" (reversible technical — new wrapper)
[auto] [Metadata] — Q: "What system/AV info?" → Selected: "VirtuaSaturn 0.1.0, vsimg, need_fullpath, 320x224 RGB565, model frame rate" (reversible technical — metadata)
[auto] [Vendoring] — Q: "How is libretro.h handled?" → Selected: "Vendor third_party/libretro/libretro.h with MIT text; extend NOTICE" (reversible technical — notice)
[auto] [Build] — Q: "How is the core built?" → Selected: "Optional VS_ENABLE_LIBRETRO=ON shared target with PIC, version script, no SOVERSION; default OFF; existing targets unchanged" (reversible technical — build option)
[auto] [Docker] — Q: "How is the Linux build/smoke test done?" → Selected: "Pinned Debian x86_64 Docker build plus a dlopen/25-symbol/trivial-image/two-frame smoke test" (reversible technical — recipe)
[auto] [Info] — Q: "What does the .info declare?" → Selected: "Apache-2.0, vsimg, savestate/cheats/memory_descriptors false" (reversible technical — metadata file)

## Deferred Ideas

Content/video (Phase 44), input/audio (Phase 45), packaging/release (Phase 46), retail disc/BIOS/firmware, profile-9 graphics in the core, save states, 44.1 kHz resampler, PAL, multitap/analog, cheats, and commercial compatibility.
