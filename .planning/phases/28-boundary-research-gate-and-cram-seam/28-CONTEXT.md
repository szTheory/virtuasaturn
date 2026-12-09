# Phase 28: Boundary, research gate and CRAM seam - Context

**Gathered:** 2026-12-09
**Status:** Ready for planning

<domain>
## Phase Boundary

Establish profile 7 and a typed colour-RAM window behind a pinned, cited-or-labelled register and cycle contract, while profiles 1-6 keep their exact behavior and the v1.5 debt is dispositioned. This phase adds the public profile-7 enum and tile capability query, the colour-RAM window/state/admission with refusal on profiles 1-6, the pinned research record, and the WARNING-1/WARNING-2 debt disposition. It does not render the tile plane (Phase 29), add the guest/oracle (Phase 30) or run the proof ladder (Phase 31).

</domain>

<decisions>
## Implementation Decisions

### Public tile capability contract
- `vs_vdp2_tile_profile_info` carries capability + geometry + unavailable mask, mirroring `vs_graphics_profile_info`/`vs_audio_profile_info`: tile-plane and colour-RAM availability, 8x8 cell geometry, 4 bits per dot, 16 colours, 2048 CRAM entries, 7-bit palette / 4-bit dot, 64x64-cell plane, integer scroll, under-sprites priority, `unavailable_features` mask, `hardware_timing_qualified = 0`. — **Reversibility:** costly — a published struct and query contract; later field or semantic changes touch every caller, test and doc.
- Query is `vs_vdp2_tile_profile_get(vs_profile_id, vs_vdp2_tile_profile_info *)`; it refuses (output unchanged) for profiles 1-6 and any unknown id, matching the existing `*_profile_get` refusal order (NULL output first, then profile check).
- No existing struct, enum or function signature changes.

### Profile 7 identity
- Public enum `VS_PROFILE_DIRECT_LOAD_SH2_TILE = 7`; one-way name `direct-load-sh2-tile-provisional`, extending the profile-6 `-provisional` suffix and signalling the tile plane. — **Reversibility:** one-way — the name is public API output and appears in tests and docs.
- Profile 7 is built on profile 6: same CPU, interrupts, raster and graphics bitmap path, plus the tile plane. The profile predicates extend; profile 6 keeps its name and behavior except the deliberate `tests/profile6_contract.c` update.

### Colour-RAM seam
- New `src/vdp2.c`/`.h` owns CRAM state (2048 x 16-bit), the latched tile configuration, admission helpers and a pure tile sampler. `core.c` keeps the memory windows, register storage, register admission and composition. CMake and the white-box test includes change mechanically.
- CRAM at `0x05F00000`/`0x25F00000`, word/long only; byte or misaligned access is a typed fault that changes no state. Mode-0 first-half writes are mirrored into the second half at write time, so the mirror is visible on read-back.
- CRAM reads zero after reset and direct load; `clear_execution_state` zeroes it.
- Typed faults append `VS_GUEST_FAULT_CRAM_ACCESS_WIDTH` and `VS_GUEST_FAULT_CRAM_UNSUPPORTED` after the SCU kinds (values 21-22), following the audio/SCU precedent; no existing fault value renumbers.

### Research gate
- Re-read the archived ST-058-R2-060194 scan text for the contested items (cell packing, PLSZ, PNCN0 polarity, cycle tuple, CRAM mirror) and cite page/section. Where the scan is silent, label the value as model policy and use 04EF/FFFF as the labelled cycle-tuple fallback. 44EF is never a tile-mode fallback. Record the result before any oracle or requirement freezes.

### Debt disposition
- WARNING-2 closes with a headless negative-control class over the installed interrupt validator's seven expected fields, in the existing negative-control test style.
- WARNING-1 is mitigated by registering the new tests without UNIX/TARGET guards and explicitly left open, not closed.

### Decided autonomously
- [Seam] Q: "Where does CRAM state and the tile sampler live?" → Selected: "New src/vdp2.c/.h; core.c keeps windows, registers and composition" — internal file layout, no public surface.
- [Faults] Q: "Which typed fault for byte/misaligned CRAM access?" → Selected: "Append CRAM-specific kinds after the SCU kinds" — append-only enum, no value renumbered, no stable ABI.
- [CRAM mirror] Q: "When is the mode-0 mirror applied?" → Selected: "On write, into the second half" — local to CRAM state.
- [Research gate] Q: "How are the tuple, PNT form and register values pinned?" → Selected: "Re-read the archived scan and cite; label model policy where silent" — evidence record, can be re-read.
- [Debt] Q: "WARNING-2 closure shape?" → Selected: "Headless negative-control class over the seven fields" — test-only.
- [Debt] Q: "WARNING-1 mitigation?" → Selected: "Register new tests without UNIX/TARGET guards" — build-file only.

### Claude's Discretion
- Profile 7 name: owner deferred; chose `direct-load-sh2-tile-provisional`.
- Exact `unavailable_features` bit assignment for the tile mask, following the audio mask convention.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `src/core.c` profile predicates: `is_sh2_profile`, `is_graphics_profile`, `is_direct_load_profile`, `profile_exists`.
- `vdp2_configuration_admitted` and the per-profile exact tuple list; `vdp2_register_write_mask` for register admission.
- `vdp2_vram_offset` / `vdp2_register_offset` / `window_valid` window helpers; `data_pointer` / `prepare_passive_guest_write` guest access paths.
- `publish_vdp2_frame` (bitmap path) and `clear_execution_state`.
- `vs_graphics_profile_get`, `vs_raster_profile_get`, `vs_audio_profile_get` as struct/query precedents.
- `tests/profile6_contract.c` `p6_unknown_ids` currently asserts `(vs_profile_id)7` is unsupported.

### Established Patterns
- Per-profile exact admission tuples with byte-identical preserved behavior.
- Append-only fault enums with typed fault + no-state-change guarantees.
- Output-unchanged-on-refusal with NULL-pointer checks before profile checks.
- Negative-control test classes with a positive control and a wrong-value control.

### Integration Points
- `include/virtuasaturn/core.h`: new enum value, struct, mask macros, query prototype.
- `src/core.c`: predicates, `profile_exists`, `vs_profile_get` name/machine ternaries, window admission, `clear_execution_state`, guest access paths.
- `CMakeLists.txt`: new `src/vdp2.c` in the library; new test executables.
- `scripts/check.py`: headless test-count literal 46 -> 50 and any new required names.
- `tests/profile6_contract.c`: deliberate profile-7 update.

</code_context>

<specifics>
## Specific Ideas

- Keep the CRAM mirror and palette decode pure and timing-independent so they survive any later timing model.
- Cite the scan by printed page/section, not by reproducing manual text beyond short phrases.

</specifics>

<deferred>
## Deferred Ideas

- Tile plane decode, composition and scroll (Phase 29).
- Guest and Python oracle (Phase 30).
- Mutant ladder, installed tile branch and qualification (Phase 31).
- Per-dot priority, indexed sprites, other tile modes (v1.7+).

</deferred>
