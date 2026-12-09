# Phase 28: Boundary, research gate and CRAM seam - Research

**Researched:** 2026-12-09
**Domain:** Sega Saturn VDP2 colour RAM, profile-7 tile capability contract, and the v1.5 debt disposition (headless C core)
**Confidence:** HIGH for the pinned register/cycle/PNT/CRAM contract (primary scan re-read this session); MEDIUM for the exact code-seam shape; HIGH for the debt and CMake/check.py changes.

## Summary

The research gate closes: the contested values are now cited from the archived primary scan ST-058-R2-060194 (extracted text, re-read this session), not merely inherited from the earlier HTML conversion. The 16-colour cell cycle tuple is **CYCA0L 04EF / CYCA0U FFFF** (T0 = NBG0 pattern-name read, T1 = NBG0 character-pattern read, T2 = CPU, T3-T7 = no access), and **CYCB0L/U FFFF**; 44EF is explicitly wrong for tile mode (two CG reads, no PN read). The PNT form is **one word, PNCN0 = 0x8000** (bit 15 = 1 selects one word; bit 14 = 0 is auxiliary mode 0). The earlier INTEGRATION note "PNCN0 0000 (2-word)" is wrong for the intended form and is corrected here. CRAM is 2048 x 16-bit, mode 0 mirrors a first-half write into the second half at write time, and entries decode as CC/B/G/R.

The code seam is small and bounded: append profile enum 7, append two fault kinds, add the tile query, add a private `src/vdp2.c/.h` that owns the CRAM array and pure decode helpers, and route the CRAM window through `core.c` with typed refusals. Profiles 1-6 never enter the new branches because every one is gated on `is_tile_profile`. The only deliberate profile-6 change is the `profile6_contract` unknown-id update (7 is now supported).

**Primary recommendation:** Treat the pinned table below as the frozen Phase 28 contract, record it in a repo doc (`docs/tile-profile.md`) before implementation, and implement only the CRAM seam, profile-7 identity/query, and the two debt items. Do not admit the tile register tuple or render pixels in this phase (Phase 29 owns both).

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions
- `vs_vdp2_tile_profile_info` carries capability + geometry + unavailable mask, mirroring `vs_graphics_profile_info`/`vs_audio_profile_info`: tile-plane and colour-RAM availability, 8x8 cell geometry, 4 bits per dot, 16 colours, 2048 CRAM entries, 7-bit palette / 4-bit dot, 64x64-cell plane, integer scroll, under-sprites priority, `unavailable_features` mask, `hardware_timing_qualified = 0`.
- Query is `vs_vdp2_tile_profile_get(vs_profile_id, vs_vdp2_tile_profile_info *)`; it refuses (output unchanged) for profiles 1-6 and any unknown id, matching the existing `*_profile_get` refusal order (NULL output first, then profile check).
- No existing struct, enum or function signature changes.
- Public enum `VS_PROFILE_DIRECT_LOAD_SH2_TILE = 7`; one-way name `direct-load-sh2-tile-provisional`.
- Profile 7 is built on profile 6: same CPU, interrupts, raster and graphics bitmap path, plus the tile plane. The profile predicates extend; profile 6 keeps its name and behavior except the deliberate `tests/profile6_contract.c` update.
- New `src/vdp2.c`/`.h` owns CRAM state (2048 x 16-bit), the latched tile configuration, admission helpers and a pure tile sampler. `core.c` keeps the memory windows, register storage, register admission and composition.
- CRAM at `0x05F00000`/`0x25F00000`, word/long only; byte or misaligned access is a typed fault that changes no state. Mode-0 first-half writes are mirrored into the second half at write time, so the mirror is visible on read-back.
- CRAM reads zero after reset and direct load; `clear_execution_state` zeroes it.
- Typed faults append `VS_GUEST_FAULT_CRAM_ACCESS_WIDTH` and `VS_GUEST_FAULT_CRAM_UNSUPPORTED` after the SCU kinds (values 21-22), following the audio/SCU precedent; no existing fault value renumbers.
- Re-read the archived ST-058-R2-060194 scan text for the contested items and cite page/section. Where the scan is silent, label the value as model policy and use 04EF/FFFF as the labelled cycle-tuple fallback. 44EF is never a tile-mode fallback. Record the result before any oracle or requirement freezes.
- WARNING-2 closes with a headless negative-control class over the installed interrupt validator's seven expected fields, in the existing negative-control test style.
- WARNING-1 is mitigated by registering the new tests without UNIX/TARGET guards and explicitly left open, not closed.

### Claude's Discretion
- Profile 7 name: owner deferred; chose `direct-load-sh2-tile-provisional`.
- Exact `unavailable_features` bit assignment for the tile mask, following the audio mask convention.

### Deferred Ideas (OUT OF SCOPE)
- Tile plane decode, composition and scroll (Phase 29).
- Guest and Python oracle (Phase 30).
- Mutant ladder, installed tile branch and qualification (Phase 31).
- Per-dot priority, indexed sprites, other tile modes (v1.7+).
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| CRAM-01 | Profile 7 maps CRAM at `0x05F00000`/`0x25F00000`; word/long admitted; byte or misaligned access is a typed fault with no state change. | Pinned window/width rules; typed-fault vocabulary; `vs_core_read`/`write_guest_data` seam below. |
| CRAM-02 | CRAM 2048 x 16-bit, zero after reset/load; mode-0 first-half write mirrored to second half and visible on read-back. | Manual §3.4 p.45 mirror statement; `clear_execution_state` zeroing seam; pure write helper. |
| CRAM-03 | Entry decodes CC/B/G/R; palette index `palette * 16 + dot` with 7-bit palette and 4-bit dot; dot 0 transparent when `N0TPON=0`. | Figure 3.9 p.44, Figure 10.3 p.216, §4.1 p.48; pure decode/index helpers in `src/vdp2.c`. |
| PROF-01 | Profile 7 enum + one-way name; `vs_vdp2_tile_profile_info`/`get` reports tile features and unavailable mask without changing existing structs/enums/functions. | Enum/append-only rules and query refusal order; predicate extension seam. |
| PROF-02 | Profiles 1-6 keep behavior; CRAM window and every new register offset refused on them; the profile-6 test that asserts 7 is unsupported is deliberately updated. | `profile6_contract.c:84` update; `is_tile_profile` gates; `DATA_RANGE` fallthrough. |
| DEBT-01 | WARNING-2 closes through a headless negative-control class over all seven expected fields; WARNING-1 mitigated (new tests registered without UNIX/TARGET guards) and left open. | `profile6_interrupt_expected()` field list; `Profile6PublicEvidence` pattern; CMake guard locations. |
</phase_requirements>

## Research Gate: pinned contract

Label key: **[S]** = explicit in the primary scan (printed page/section cited); **[I]** = inference or project model policy; **[U]** = unknown/not observed. The scan text is machine-extracted; figure-derived facts are marked MEDIUM-HIGH.

### Cycle tuple (the contested item)

| Fact | Value | Label | Citation |
|------|-------|-------|----------|
| Required PN reads, 16-colour screen at 1x | 1 per cycle | [S] | Table 3.2, printed p.33 |
| Required CG reads, 16 colours at 1x | 1 per cycle | [S] | Table 3.3, printed p.34 |
| Access command codes | `0000` NBG0 PN, `0100` NBG0 CG, `1110` CPU, `1111` no access | [S] | Table 3.5, printed pp.39-40 |
| PN at T0 permits CG at T1 | T0 -> CG selectable T0~T2 | [S] | Table 3.4, printed p.34 |
| **Profile-7 tile tuple** | **CYCA0L `04EF`, CYCA0U `FFFF`, CYCB0L/U `FFFF`** | [S] counts/commands; [I] T0/T1 placement | Tables 3.2/3.3/3.4/3.5 |
| 44EF for tile | Wrong: T0 CG, T1 CG, T2 CPU, T3 NA = two CG reads, no PN read | [S]/[I] | Table 3.5 |
| Hardware behavior of the tuple / bank-B effect | Unknown | [U] | — |

### PNT form and register values

| Register | Offset | Admitted value | Label | Citation |
|----------|--------|----------------|-------|----------|
| TVMD | `0x000` | `0x8000` (display on) or `0x0000` (black) | [S] | §4.1 / current tuple |
| RAMCTL | `0x00E` | `0x0000` (CRMD=00 mode 0, undivided) | [S] | §3.4 pp.43/45 |
| CYCA0L/U | `0x010`/`0x012` | `0x04EF` / `0xFFFF` | [S]/[I] | tables above |
| CYCB0L/U | `0x018`/`0x01A` | `0xFFFF` / `0xFFFF` | [S]/[I] | p.32/p.45 rule |
| BGON | `0x020` | `0x0001` (N0ON=1, N0TPON=0) or `0x0000` | [S] | §4.1 p.48 |
| CHCTLA | `0x028` | `0x0000` (cell, 16 colours, 1x1) | [S] | §4.5 p.62 |
| PNCN0 | `0x030` | `0x8000` (bit15=1 **one word**, bit14=0 aux mode 0, supplements 0) | [S] | pp.76-78 |
| PLSZ | `0x03A` | `0x0000` (1x1 page) | [S] | §4.7 register table; p.271 summary conflicts on `10`, `00` is unambiguous |
| MPOFN | `0x03C` | `0x0000` (map offset 0) | [S] | §4.8 p.82 |
| MPABN0 | `0x040` | `0x0000` (plane A map 0) | [S] | §4.8 p.82 |
| MPCDN0 | `0x042` | `0x0000` (planes C/D) | [I] | minimal policy |
| CRAOFA | `0x0E4` | `0x0000` (offset 0) | [S] | §10.1 p.216 |
| SCX/SCY | `0x070`-`0x076` | `0` | [S]/[I] | §4.9 |
| ZMX/ZMY | `0x078`-`0x07E` | `0x0001/0x0000/0x0001/0x0000` | [I] | 1.0 policy |
| PRINA | `0x0F8` | `0x0001` | [S] | §11.1 |
| SPCTL/CCCTL/PRISA | `0x0E0`/`0x0EC`/`0x0F0` | `0x0020`/`0x0000`/`0x0002` | [O] | existing tuple |

**PNT one-word layout (16 colours, 1x1, aux mode 0):** PNT word bits 15-12 = P[3:0], bit 11 = V flip, bit 10 = H flip, bits 9-0 = C[9:0]; PNCN0 supplement bit 9 = PR, bit 8 = CC, bits 7-5 = P[6:4], bits 4-0 = C[14:10]. Palette is 7 bits (P[6:0]); character is 15 bits (C[14:0]). [S] Figure 4.10 p.71 and pp.73-74. **PNCN0 polarity: bit 15 `0` = 2 words, `1` = 1 word** [S] p.76; therefore `0x8000` selects the one-word form (this corrects INTEGRATION.md's "PNCN0 0000 (2-word)").

**Cell decode:** 4 bpp = 32 bytes / 16 words, 20H boundary [S] Table 4.2 p.53; row-major with the high nibble leftmost (dot 0-0 at bits 15-12 of `+00H`, dot 0-3 at bits 3-0, row 1 at `+04H`) [S] Figure 4.5 p.54, MEDIUM-HIGH (machine-extracted figure). Character address = character number x `0x20`: boundary 20H is [S] p.73, the multiply is [I].

**CRAM:** 2048 x 16-bit at relative `100000H`-`100FFFH`, SH-2 `0x05F00000`/`0x25F00000` [S] §1.2/§3.4 + [O] project map; entry bit 15 = CC, 14-10 = B, 9-5 = G, 4-0 = R [S] Figure 3.9 p.44; mode 0 = CRMD `00`, 1024 colours, and "data written to the first half ... will be written to the second half at the same time" [S] §3.4 p.45; word/long only, byte not allowed [S] p.3; palette index is 11-bit (7-bit palette + 4-bit dot), mode 0/2 ignores the MSB [S] Figure 10.3 p.216; dot 0 is the transparent code and `N0TPON=0` validates it [S] §4.1 p.48/§4.3. Zero after reset/load is [I] project policy.

**Map base correction for Phase 29:** 1x1 plane + one-word PNT + 1x1 cell uses `(map selection bits 6~0) x 0x2000H` [S] Table 4.8 p.82. The VERIFICATION-DESIGN example "MPABN0=4 -> 4*0x4000" is wrong for this form; the unit is `0x2000`. Minimal MPOFN=0 + MPABN0=0 puts the PNT at VRAM 0.

## Exact code seams and offsets

- `include/virtuasaturn/core.h`: append `VS_PROFILE_DIRECT_LOAD_SH2_TILE = 7` after `VS_PROFILE_DIRECT_LOAD_SH2 = 6` [VERIFIED: include/virtuasaturn/core.h:159-169, which ends `VS_PROFILE_DIRECT_LOAD_SH2 = 6`]; append fault kinds after the SCU kinds [VERIFIED: include/virtuasaturn/core.h:130-134, which ends `VS_GUEST_FAULT_SCU_ACCESS_WIDTH, ... VS_GUEST_FAULT_SCU_UNIMPLEMENTED`] so CRAM kinds are 21-22; add `vs_vdp2_tile_profile_info`, `vs_vdp2_tile_profile_get`, and `VS_VDP2_TILE_UNAVAILABLE_*` macros. No existing declaration changes.
- `src/vdp2.h`/`src/vdp2.c` (new): `vs_vdp2` holds `uint16_t cram[2048]`; helpers `vs_vdp2_reset`, `vs_vdp2_cram_in_window`, `vs_vdp2_cram_write` (first-half mirror), `vs_vdp2_cram_read`, `vs_vdp2_cram_decode` (CC/B/G/R), `vs_vdp2_palette_index` (`palette * 16 + dot`). Pure, no registers or timing; the latched tile config and sampler can be added in Phase 29 without changing the private header's consumers.
- `src/core.c`: add `#include "vdp2.h"` and a `vs_vdp2 vdp2` field in `struct vs_instance`; add `is_tile_profile`; extend `is_sh2_profile` to include 7 (so raster, interrupts, CPU state and the graphics predicate inherit); add a profile-7 branch in `vs_profile_get`'s name/machine ternaries; replace the literal `instance->profile_id != VS_PROFILE_DIRECT_LOAD_SH2` in `vs_core_interrupt_request_eligible` with the predicate [VERIFIED: src/core.c:1717-1726]; zero CRAM in `clear_execution_state` [VERIFIED: src/core.c:425-441, which already zeroes `vdp2_vram`, `vdp2_registers` and `video_frame`]; add CRAM branches in `vs_core_read` and `write_guest_data`; add a `CORE_PASSIVE_WRITE_CRAM` kind for the exception-frame preflight.
- `vdp2_access_pointer` already refuses any size other than 2/4 and misalignment [VERIFIED: src/core.c:1003-1010: `if ((size != 2U && size != 4U) || (address & (uint32_t)(size - 1U)) != 0U) return 0;`], but returns no typed fault. The CRAM branch must call `set_data_fault` (as SCU/SCSP do) so `sh2.c`'s `range_fault` reports the CRAM kind instead of generic `DATA_RANGE`.
- Register admission today covers TVMD/RAMCTL/CYCA/CYCB/BGON/CHCTLA/MPOFN/scroll/zoom/PRINA plus graphics `0x0E0/0x0EC/0x0F0` [VERIFIED: src/core.c:965-995]. It does **not** admit `0x030` (PNCN0), `0x03A` (PLSZ), `0x040/0x042` (MPABN0/MPCDN0) or `0x0E4` (CRAOFA); those are Phase 29 (TILE-02). `vdp2_register_readable` covers only `0x000/0x00E/0x070-0x07E/0x0F8` [VERIFIED: src/core.c:997-1001].
- `vdp2_configuration_admitted` uses `const int profile6 = is_sh2_profile(...)` and expects CYCA0L `44EF` for profiles 3-5, `4444` for profile 6, plus CYCB `FFFF` [VERIFIED: src/core.c:336-379]. If `is_sh2_profile` includes 7, profile 7 temporarily inherits the profile-6 bitmap tuple; Phase 29 adds the `CHCTLA==0x0000` tile tuple branch.
- `vs_instance_read_memory` does not route VDP2 windows for direct-load profiles [VERIFIED: src/core.c:1534-1550: it uses `direct_load_ram_pointer`, then `graphics_memory`, then `vs_scsp_peek`]. CRAM read-back must therefore be proven through a guest store to WorkRAM, or the plan adds a CRAM host-read branch (new public behavior, not required).

## Admission/refusal design and typed-fault vocabulary

- **Window:** `vdp2_cram_offset(address, size, &offset)` with bases `{0x05F00000, 0x25F00000}` and capacity `0x1000`; gated on `is_tile_profile`. Reuse `window_valid` [VERIFIED: src/core.c:933-937].
- **Width/alignment:** admit only size 2 or 4 with natural alignment; otherwise `VS_GUEST_FAULT_CRAM_ACCESS_WIDTH` before any mutation. Because `sh2.c` pre-checks `address & (width-1)` for MOV.W/MOV.L, a misaligned word/long reports the existing `DATA_ALIGNMENT` first; the contract must assert both paths (MOV.B -> `CRAM_ACCESS_WIDTH`; misaligned MOV.W -> `DATA_ALIGNMENT`). Both are typed and change no state.
- **Second kind:** recommend `VS_GUEST_FAULT_CRAM_UNSUPPORTED` for a word/long CRAM access while `RAMCTL[13:12] != 00` (CRAM modes 1-3 are unmodelled). This gives the appended kind a reachable, testable meaning; if the planner prefers, it can instead be the misaligned-access kind, but that would not be reachable ahead of `sh2.c`'s alignment check.
- **No partial commit:** `prepare_passive_guest_write` validates the whole span before `commit_passive_guest_write` writes it; the CRAM kind carries the word index and commits through `vs_vdp2_cram_write`, so the mode-0 mirror is applied on every half-word and a refused access writes nothing.
- **Refusal on profiles 1-6:** every branch is behind `is_tile_profile`; profiles 1-6 fall through to the existing `DATA_RANGE` path unchanged. The CRAM window is not in their `vdp2_vram_offset`/`vdp2_register_offset` maps.
- **Mirror semantics:** `if (index < 1024) cram[index + 1024] = value; cram[index] = value;`. A second-half write is stored directly; a later first-half write overwrites the mirror. Reads return `cram[index]`, so the mirror is visible on read-back. Because the second half mirrors the first, the sampler can index `palette * 16 + dot` directly into the 2048-entry array; mode 0's ignored MSB needs no extra mask.
- **Query refusal order:** NULL `out_info` -> `VS_INVALID_ARGUMENT`; profile != 7 -> `VS_UNSUPPORTED`; output unchanged on refusal. Mirror `vs_raster_profile_get`/`vs_audio_profile_get`.

## WARNING-1 / WARNING-2 test design

- **WARNING-2 (close, headless):** add `class Profile6InterruptState(unittest.TestCase)` to `tests/qualification_evidence_contract.py` (it imports `installed_consumer` at line 29 and runs headless). The validator's expected record has 11 keys: `schema_version, component, status, accepted_hblank, handler_count, last_line, last_tick_in_line, sleep_ticks, expected_sleep_ticks, wake_tick, ticks` [VERIFIED: tests/installed_consumer.py:111-114]. Mirror `Profile6PublicEvidence` [VERIFIED: tests/qualification_evidence_contract.py:1344-1396]: a valid record binds the two identities; every expected key is individually mutated (int +1) and must raise `evidence_profile6_interrupt_state_<key>` (the validator loops every key [VERIFIED: tests/installed_consumer.py:127-128]); missing/extra keys -> `_shape`; bool/float values -> the key code; bad identities -> `_identity`. Iterating all 11 keys satisfies the "seven expected fields" wording under either reading. No new CTest name, no payload or time change.
- **WARNING-1 (mitigate, leave open):** register the new Phase 28 test inside `if(BUILD_TESTING)` with no `if(UNIX)` or `if(TARGET virtuasaturn-sh2-run)` guard. The v1.5 guards stay exactly as they are [VERIFIED: CMakeLists.txt:71-75 `if(UNIX)` and :719-740 `if(TARGET virtuasaturn-sh2-run)`]; record WARNING-1 as open with its trigger (non-UNIX host or changed registration guard). Do not claim closure.

## CMake and check.py changes

- `CMakeLists.txt:29` add `src/vdp2.c` to the static library [VERIFIED: `add_library(virtuasaturn STATIC src/core.c src/scsp.c src/scu.c src/sh2.c src/sh2_decode.c)`].
- Register the new test(s) above the final sanitizer `FAIL_REGULAR_EXPRESSION` block (line 779), inside `if(BUILD_TESTING)`, with no UNIX/TARGET guard. Recommended single new name: `tile_profile_cram_contract` (public-API: profile-7 enum/name/query, CRAM word/long success, byte/misaligned faults, reset/load zero, mirror read-back, entry decode/palette index, profiles 1-6 refusal). `profile6_contract` is updated in place (7 -> 8 in the unknown list) [VERIFIED: tests/profile6_contract.c:84 `const vs_profile_id ids[] = {(vs_profile_id)7, (vs_profile_id)99};`].
- `scripts/check.py`: add the new name to `REQUIRED` and `HEADLESS`; keep it out of `NATIVE`; update the qualification invariant [VERIFIED: tests/qualification_evidence_contract.py:856 `self.assertEqual(len(HEADLESS),46)`], the README prose [VERIFIED: README.md:23 "the 46 tests"] and the docs/qualification.md count paragraph (currently "46 entries"). Add `src/vdp2.c`, `src/vdp2.h` and `docs/tile-profile.md` to the `files` identity list [VERIFIED: scripts/check.py:437-467].
- Optional: add `src/vdp2.c`/`.h` to `tests/installed_consumer.py` `source_identities` so the installed evidence binds the new seam; it is not in `COPY_MANIFEST`, so the copy payload is unchanged [VERIFIED: tests/installed_consumer.py:28-45, 354-362].
- The eight white-box tests that textual-include `../src/core.c` must add `#include "../src/vdp2.c"` (or link the library): `execution_overflow.c`, `scu_raster_contract.c`, `cpu_classify_sweep.c`, `smpc_contract.c`, `audio_fault_contract.c`, `sh2_noncontrol_contract.c`, `kernel_runner.c`, `graphics_work_overflow.c`.

## Validation Architecture

`workflow.nyquist_validation` is true; include this section.

| Property | Value |
|----------|-------|
| Framework | CTest via CMake; `scripts/check.py` orchestrates the canonical/headless gates |
| Quick run | `ctest --test-dir build/headless -R '^(tile_profile_cram_contract|qualification_evidence_contract)$' --output-on-failure` |
| Full suite | `./scripts/check.sh --headless` then `./scripts/check.sh --headless --sanitize` |

| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|--------------|
| CRAM-01 | word/long success; byte `CRAM_ACCESS_WIDTH`; misaligned `DATA_ALIGNMENT`; no state change | unit/public | `ctest --test-dir build/headless -R '^tile_profile_cram_contract$'` | ❌ Wave 0 |
| CRAM-02 | zero after reset/load; first-half mirror visible on read-back | unit/public | same | ❌ Wave 0 |
| CRAM-03 | CC/B/G/R decode; `palette*16+dot`; dot 0 transparent at `N0TPON=0` | unit | same | ❌ Wave 0 |
| PROF-01 | enum 7, name, query fields/mask, NULL/refusal order, no existing struct change | unit/public | same | ❌ Wave 0 |
| PROF-02 | profiles 1-6 refuse CRAM and new offsets; profile 6 unchanged; profile-7 support | unit/public | same + `profile6_contract` | ✅ update |
| DEBT-01 | WARNING-2 negative controls; WARNING-1 no-guard registration | unit | `ctest --test-dir build/headless -R '^qualification_evidence_contract$'` | ✅ update |

**Sampling rate:** per task commit run the focused `ctest -R` line; per wave run `./scripts/check.sh --headless`; phase gate run both headless modes. **Wave 0 gaps:** create `tests/tile_profile_cram_contract.c`; register it; update the HEADLESS literal and prose counts.

## Security Domain

`security_enforcement` is true, ASVS level 1.

| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | no | — |
| V3 Session Management | no | — |
| V4 Access Control | no | — |
| V5 Input Validation | yes | width/alignment/range checks before mutation; typed faults; zero-initialized CRAM; bounded 2048-word array |
| V6 Cryptography | no | — |

| Pattern | STRIDE | Mitigation |
|---------|--------|------------|
| Out-of-bounds CRAM index / address wrap | Tampering | `window_valid` span check on the full access before indexing |
| Partial commit on a refused write | Tampering | prepare-then-commit; CRAM kind writes only after full validation |
| Uninitialized CRAM disclosure | Information disclosure | calloc + `clear_execution_state` zeroing on reset/load |
| Untrusted manual text reproduction | — | cite printed page/section only; no long manual quotes |

## Common Pitfalls

- **Reusing 44EF for tile mode:** it selects two CG reads and no PN read; use `04EF`/`FFFF`.
- **Reading PNCN0 polarity backwards:** `0` is two words, `1` is one word; `0x8000` is the one-word value.
- **Forgetting the second-half mirror on longword writes:** apply it per half-word in the commit helper, not by a raw `memcpy`.
- **Leaking profile-7 branches into profiles 1-6:** gate every new branch on `is_tile_profile`; `is_sh2_profile` is the inheritance predicate, not the tile gate.
- **Missing `#include "../src/vdp2.c"` in the eight white-box tests:** a link break that only appears at build time.
- **Counting the test literal wrong:** update `len(HEADLESS)` and both prose counts together.

## Assumptions Log / Open Questions

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | The Phase 28 test-count delta is 46 -> 47 (one new name), while the milestone condition says 46 -> 50 (four new tests in Phases 29-31). | CMake/check.py | The milestone end count and owner condition disagree; the planner must reconcile with the owner. |
| A2 | `CRAM_UNSUPPORTED` means a CRAM access while CRMD != 00. | Typed faults | If the owner intended a different meaning, the contract's fault rows change. |
| A3 | Profile 7 temporarily inherits the profile-6 bitmap tuple in Phase 28; Phase 29 replaces it with the tile tuple. | Code seams | If profile 7 must be tile-only from day one, Phase 28 needs a different `vdp2_configuration_admitted` branch. |
| A4 | Character address = character number x `0x20` (manual states only the 20H boundary). | Pinned contract | A wrong unit shifts every character read; Phase 30's Python oracle is the cross-check. |

**Open question:** PLSZ's `10` value is `invalid` in the register table but `2x2` in the printed p.271 summary. The minimal `00` is unambiguous, so this does not block Phase 28; record the conflict for Phase 29.

## Sources

- **Primary (HIGH):** Sega VDP2 User's Manual ST-058-R2-060194, extracted text `/private/tmp/vs-src-recheck-2026-12-08/ST-058-R2-060194.txt` (5,183,615-byte PDF fetched 2026-12-08, kept outside the repository). Re-read this session: §3.3 Tables 3.2/3.3/3.4/3.5 (pp.33-34, 39-40); §3.4 CRAM mode/mirror (pp.43-45); §4.1 BGON/N0TPON (p.48); §4.3 cell format (pp.53-54); §4.5 CHCTLA (p.62); §4.6 PNT/Table 4.6/Figure 4.10 (pp.69-74); PNCN0 (pp.76-78); §4.8 map/Table 4.8 (p.82); §10.1 palette/offset (pp.216-217); p.271 PLSZ summary.
- **Project records:** `docs/qualification.md` Phase 19/20 VDP2 recheck and profile-6 tuple decision (pp.31-40); `.planning/research/v1.6-scope/{VDP2-TILE-SOURCE,INTEGRATION,VERIFICATION-DESIGN,SUMMARY}.md`; `src/core.c`, `include/virtuasaturn/core.h`, `tests/profile6_contract.c`, `tests/installed_consumer.py`, `tests/qualification_evidence_contract.py`, `CMakeLists.txt`, `scripts/check.py`.
- **Not read:** other manual chapters/editions/errata; no hardware or emulator observation.

## Metadata

**Confidence breakdown:** Standard stack/contract HIGH (primary scan re-read); architecture MEDIUM (the exact seam shape is a design choice, but the offsets/predicates are verified in-repo); pitfalls HIGH (verified against the current code). **Research date:** 2026-12-09. **Valid until:** 2027-01-08 (30 days; stable manual facts, but recheck if the scan or profile contract changes).
