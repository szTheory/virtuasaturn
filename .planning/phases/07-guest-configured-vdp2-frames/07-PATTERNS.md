# Phase 7: Guest-configured VDP2 Frames - Pattern Map

**Mapped:** 2026-11-10

**Files analyzed:** 8 anticipated from the Phase 7 roadmap; exact plan names are TBD.

**Analogs found:** 8 / 8 by API/test/build role; no VDP2 scanout implementation exists.

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|---|---|---|---|---|
| `include/virtuasaturn/core.h` | provider | request-response | same public header, lines 119-132, 233-257 | role-match |
| `src/core.c` | provider | transform, request-response | same core, lines 419-438, 555-590, 827-901 | partial; no renderer |
| `tests/vdp2_frame_contract.c` | test | request-response | `tests/direct_load_contract.c` | exact public-profile test |
| `tests/fixtures/vdp2-frame/program.s` | test fixture | event-driven, transform | `tests/fixtures/sh2-tracer/program.s` | role-match |
| `tests/fixtures/vdp2-frame/manifest.json` | config | transform | `tests/fixtures/sh2-tracer/manifest.json` | role-match |
| `CMakeLists.txt` | config | batch | same file, lines 84-128, 188-207 | exact fixture/test wiring |
| `tests/installed/consumer.c` | test | request-response | same installed consumer | exact public-header path |
| `tests/installed_consumer.py` | test | batch | same harness, lines 64-112 | exact relocated-package path |

All named analog source paths were verified with `git ls-files`; they are tracked project sources.

## Pattern Assignments

### Public frame API — `include/virtuasaturn/core.h`

`vs_video_capability_info` (lines 119-132) and `vs_instance_read_memory` (lines 233-239) establish explicit format/geometry metadata and caller-owned copies. `vs_instance_media_read` (lines 184-187) documents output-size and destination storage disjointness. Keep the API source-level and caller-serialized (lines 25-30); do not promise ABI stability.

**Recommended contract shape:** add an RGB byte-order format and frame metadata with `width`, `height`, `row_stride_bytes`, and deterministic `frame_id`; expose a copy operation with required instance, destination, capacity, and metadata output. State channel order and stride units. Validate required pointers/profile/mode and checked required-size arithmetic before writing either output. A short buffer returns `VS_LIMIT_EXCEEDED`; invalid, unavailable, and unsupported requests leave metadata, destination, and machine unchanged. Publish pixels and metadata only after all checks pass; document that the two output ranges must not overlap. Keep diagnostics unavailable and admit the frame path only on its named profile.

### Frame state, bus writes, and cadence — `src/core.c`

`vs_video_capability` validates before publishing its zeroed unavailable record (lines 419-438); reset routes through `clear_execution_state` (lines 317-337, 462-470). The direct-load bus currently admits WorkRAM only (`data_pointer`/`write_data_pointer`, lines 555-590); SH-2 stores validate the complete operand before committing it (lines 753-764). Extend that shared bus seam for only the researched VDP2 register/VRAM accesses, profile-gated, preserving old-profile behavior.

`vs_instance_advance` preflights profile tick bounds and counters before mutation, then advances deterministic `diagnostic_ticks` within the guest loop (lines 827-901). Use this as the only guest-progress seam: frame identity/cadence must derive from documented deterministic profile state, begin from reset, and never depend on wall clock, frame-copy calls, or frontend polling. These ticks are model units, not Saturn cycles. Any synthetic frame quantum is project policy, not a VDP2 hardware fact.

### Public contract tests — `tests/direct_load_contract.c`, `tests/profile_contract.c`

Copy the `CHECK`/fresh-instance/public-loader shape (direct-load lines 182-216), refusal/output sentinels (lines 218-269), reset/no-image checks (lines 287-303), and whole-vs-split guest execution comparison (lines 378-431). Keep literal expected pixel bytes/colors independent of emulator output; a digest or VRAM read alone is insufficient.

Extend `profile_contract.c`'s output-capability checks (lines 108-164) to prove the selected profile's frame capability and that the legacy direct-diagnostic/shared profiles remain unavailable. The frame contract should cover supported guest configuration, representative pixels and byte order, row stride, blank/reset output, unsupported mode/profile, no image/not-ready, invalid pointers, and short-buffer sentinels. Unsupported mode must not be silently reported as a valid blank frame. Derive reset/blank and admitted register/address behavior from Phase 7 primary-source research; this map makes no hardware claim.

### Fixture/build wiring — `CMakeLists.txt`

Use the existing local GNU SH-2 toolchain and assembled-fixture pattern: `scripts/build_sh2_tracer.py`, `tests/fixtures/sh2-tracer/manifest.json`, and CMake's fixture dependency block (lines 84-128). The existing builder records provenance and repeat-build identity; reuse this toolchain/builder pattern without adding another assembler or dependency. Link the new contract executable to `virtuasaturn` and register a bounded CTest alongside `direct_load_contract` (lines 188-200). The original guest should write the admitted VDP2 state and pixels through SH-2 instructions; host code supplies no favorable display state.

### Installed/public coverage — `tests/installed/consumer.c`, `tests/installed_consumer.py`

Add Phase 7 frame checks now through the installed consumer's public header/library. Follow its expected guest bytes and whole/split advance pattern (consumer lines 33-85, 89-108), and its wrong-expectation failure control (harness lines 102-112). Keep the current relocation/isolation path (harness lines 58-103). Phase 10 adds the AppKit playable route; Phase 7's roadmap “UI hint” is raw caller-visible output, not frontend work.

## Shared Patterns

- Profile refusals validate arguments before capability support; output records are assigned only on success. Preserve this ordering and failure atomicity.
- Guest-owned effects are produced by source-built SH-2 code; tests assert independently specified semantics and pixels, including negative controls.
- Frame copy is observational: it must not execute guest work or advance synthetic guest time.
- Keep NTSC/PAL timing, area/firmware, renderer admission, and hardware accuracy claims separate. The Phase 7 research gate must resolve exact VDP2 masks, aliases, VRAM/bank rules, bitmap layout, pixel order, and reset/blank policy before implementation.
- Add installed public C coverage in this phase. Do not defer all new API proof to Phase 10.

## No Analog Found

There is no existing VDP2 register model, scanout, or raw-pixel copy path. Use the public-copy, profile-gating, bus, deterministic-advance, and guest-fixture patterns above; derive VDP2-specific behavior only from the pending source research.

## Metadata

**Analog search scope:** `include/virtuasaturn`, `src`, `tests`, `tests/fixtures`, `scripts`, and root CMake configuration.
**Pattern extraction date:** 2026-11-10.
