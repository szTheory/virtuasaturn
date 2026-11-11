# Phase 11 compatibility and graphics profile research

**Date:** 2026-11-10  
**Domain:** Source-level C core compatibility and bounded VDP1 diagnostic profile  
**Confidence:** HIGH for existing behavior; MEDIUM for proposed profile-4 policy

## Summary

Keep profiles 1–3 as compatibility baselines and add a named profile 4 sharing the direct-load CPU, SMPC, VDP2 and copied-frame implementation. Profile identity is a capability boundary; do not silently add VDP1 behavior to profile 3. The approved v1.2 synthesis selects an admitted start/erase/draw/swap lifecycle, bounded device work, an original diagnostic, and preservation of v1.1 behavior [CITED: `.planning/research/v1.2-scope/SUMMARY.md`].

**Recommendation:** Add profile-4 discovery and work-limit metadata, a finite resumable VDP1 micro-op step, and a new source-built diagnostic. Keep profile-3's existing frame cadence and all existing API refusal semantics unchanged.

## Compatibility invariants

Source declarations (verbatim): [VERIFIED: `include/virtuasaturn/core.h:7-17,86-90`]

```c
#define VS_DIAGNOSTIC_MEMORY_CAPACITY ((size_t)4096)
#define VS_DIAGNOSTIC_IMAGE_CAPACITY ((size_t)4096)
#define VS_DIAGNOSTIC_TICKS_PER_CALL UINT64_C(4096)
#define VS_DIRECT_LOAD_RAM_CAPACITY ((size_t)1048576)
#define VS_DIRECT_LOAD_IMAGE_CAPACITY ((size_t)65536)
#define VS_DIRECT_LOAD_TICKS_PER_CALL UINT64_C(4096)
#define VS_DIRECT_LOAD_DEFAULT_ADDRESS UINT32_C(0x06004000)
#define VS_DIRECT_LOAD_STACK_BASE UINT32_C(0x060F0000)
#define VS_DIRECT_LOAD_STACK_TOP UINT32_C(0x06100000)
#define VS_SHARED_INPUT_CAPACITY ((size_t)16)
#define VS_SHARED_BUTTON_MASK UINT32_C(0x1fff)
typedef enum {
    VS_PROFILE_DIRECT_DIAGNOSTIC = 1,
    VS_PROFILE_SHARED_DIAGNOSTIC = 2,
    VS_PROFILE_DIRECT_LOAD = 3
} vs_profile_id;
```

| Existing profile | Preserve exactly |
|---|---|
| 1 direct diagnostic | Copied image into bounded diagnostic memory; one SH-2 attempt per synthetic tick; instruction counters remain zero; no video/audio capability. Keep old opcode admission and faults. `[VERIFIED: include/virtuasaturn/core.h:7-9,76-84; src/core.c:648-680,1194-1273; tests/profile_contract.c:184-199]` |
| 2 shared diagnostic | Two CPU attempts per timestamp when runnable; due input and the one pending four-byte SCU copy precede same-time CPU work; preserve dual-CPU attribution, input latch, transfer counts and overflow preflight. Video/audio remain unavailable. `[VERIFIED: include/virtuasaturn/core.h:16-17,234-244,252-255; src/core.c:1217-1249; tests/profile_contract.c:170-208]` |
| 3 direct-load | Preserve copied 64 KiB image admission, WorkRAM-H/stack layout, one attempted dispatch per synthetic tick, input/SMPC ordering, VDP2 writes and copied RGB555 frame API. `[VERIFIED: include/virtuasaturn/core.h:10-15,221-239,252-272; src/core.c:682-708,1194-1273; tests/direct_load_contract.c; tests/vdp2_frame_contract.c]` |

Profile-3 frame publication is time-quantized today. Exact source anchor: [VERIFIED: `src/core.c:10-14,1250-1254`]

```c
#define VIDEO_FRAME_QUANTUM UINT64_C(1024)
            if (direct_load && instance->diagnostic_ticks % VIDEO_FRAME_QUANTUM == 0U) {
                publish_vdp2_frame(instance);
            }
```

The public copy contract is RGB555 big-endian, 320×224, latest available completed profile-3 frame; refused copies preserve caller outputs. Keep these profile-3 guarantees and its synthetic timing label unchanged [VERIFIED: `include/virtuasaturn/core.h:260-272`; `src/core.c:566-599`]. `publish_vdp2_frame` is called before the existing fault-stop check; do not alter that observable profile-3 ordering when adding profile 4 [VERIFIED: `src/core.c:1250-1273`].

## Profile-4 recommendation

- Add an explicit profile-4 enum and metadata name such as `direct-load-vdp1-graphics` (recommendation; no current source value). Reuse profile 3's direct-load, SMPC and VDP2 behavior through shared helpers; route VDP1 accesses only when profile 4 is selected.
- Extend discovery to report the profile's synthetic time unit, available RGB555 video, unavailable audio/retail IPL/firmware/disc boot, and finite limits. Add a small work-limit query (or equivalent fields) for max ticks/advance, device work/tick, command-list bound and per-command pixel bound; capability discovery must not imply hardware qualification.
- Use the existing per-call tick ceiling and charge at most one bounded device micro-op after each timestamp's CPU attempt. One unit is one command-word visit, pattern read, erase/pixel write or composition pixel. Thus device work per advance is at most consumed ticks and is zero for a zero-tick request. Expose consumed/total device-work counters; keep them zero in profiles 1–3. Keep explicit command/list and pixel limits so invalid links, loops and huge sprites fault deterministically.
- Order each synthetic timestamp: due input; profile-3-compatible SMPC completion; one CPU attempt (its register/VRAM writes are immediately visible); one resumable device micro-op; timestamp/counters. Device reads observe live VRAM after that timestamp's CPU write. If the CPU sleeps with device work pending, service the device until quiescent; report waiting only when CPU/input/device work is all idle. A CPU fault stops before device service for that tick. This is model policy, not Saturn timing.
- Implement only the source-backed register tuple and access widths; specify read/write side effects per register. Reject unsupported widths, misalignment, range and active modes deterministically. Start/erase/draw/swap are guest-controlled; idle does no draw. Never host-clear or implicitly swap at a timer boundary.
- Draw and compose into private candidate storage. Publish candidate bytes and frame ID together only after the admitted draw/end/swap/composition succeeds. A guest/device fault aborts in-flight work, discards the candidate and preserves the previous valid frame bytes and ID; reset/reload clears work and stale availability. Profile-4 copy uses the existing caller-owned copy/refusal contract; its frame ID advances per successful publication, not profile-3's tick quantum.

## Diagnostic and implementation seams

- Reuse `scripts/build_sh2_tracer.py`'s offline, twice-built fixture path and CMake custom-target pattern (`CMakeLists.txt:118-202,296-303`). Add an original assembly fixture under `tests/fixtures/vdp1-diagnostic/`, manifest, and independent literal lifecycle/pixel vectors; keep the v1.1 `original-game` untouched. Phase 11 can build/admit it and exercise the public profile/load/advance/read seam; activate device pixel assertions when Phase 12 implements the device. Record authorship, recipe/tool identity, source and output digests, expected-result basis, local-use authority and the existing no-redistribution caveat.
- A C contract/runner should call public create/profile discovery/capabilities, `vs_instance_load_direct`, `vs_instance_advance`, `vs_instance_read_memory` and `vs_instance_copy_video_frame`. Assert literal guest markers and RGB555 pixels, not only image hashes or another emulator. Reuse `tests/vdp2-frame` and `tests/installed` build patterns, not their fixture contents.
- Core seams: `vs_instance` and `clear_execution_state` for VRAM/work state; memory dispatch (`data_pointer`, `write_guest_data`) for profile-gated VDP1 bus accesses; profile/capability queries; `vs_instance_advance` for ordering/counters; separate profile-4 frame composition/publication to leave `publish_vdp2_frame` unchanged. `[VERIFIED: src/core.c:41-79,423-455,509-621,866-929,1194-1273]`
- Meaningful checks: unchanged profiles 1–3 metadata, refusal sentinels, fault counters and literal profile-3 pixels/frame IDs; profile-4 discoverability and finite limits; zero/tiny/maximum advance partitions yielding equal work and frames; erase/start/idle/end/swap behavior; command/list/pixel over-limit and bad-width/alignment/range faults; device progress while CPU sleeps; wrong-pixel negative control; fault after one valid frame retaining its ID and bytes; reset/reload discarding pending commands. Parent reports selected headless baseline passed in 12.18 s; this research did not rerun checks.

## Open implementation decisions for planning

Freeze the exact admitted register address/width/side-effect tuple and per-command/list/pixel caps from the retained VDP1 manual sources before coding. Add typed device-fault/result fields without changing old profiles' outputs. Keep any selected hardware-manual interpretation tagged as documented interface evidence, not measured hardware behavior.
