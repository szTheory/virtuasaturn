# v1.6 scope: tile NBG0 + CRAM integration

**Researched:** 2026-12-09 | **Question:** smallest coherent 16-colour tile NBG0 plane with CRAM.
**Labels:** [S] source fact | [O] repo observation | [I] inference/recommendation | [U] unknown. Read-only; nothing built, run or committed.

## Verdict

[I] Feasible as **new profile 7 built on profile 4** (graphics, no audio, no interrupts), with a **new `src/vdp2.c` seam** that owns CRAM (4 KiB) and a pure tile sampler, and **no new caps**. [O] Profiles 1-6 stay byte-identical because every new register offset, the CRAM window and the tile composition branch are gated on `profile_id == 7`. [I] The weakest point is the 16-colour cycle tuple: it is not source-verified yet, and the project has already recorded one wrong tuple.

## Options and recommendations

| Choice | Option A | Option B (recommended) | Option C | Why B |
|---|---|---|---|---|
| Seam | Keep tile/CRAM in `core.c` | New `src/vdp2.c`/`.h`: CRAM, latched tile config, admission helpers, `vs_vdp2_tile_pixel()`; `core.c` keeps VRAM/registers/windows/composition | Move all VDP2 state (VRAM, registers, composition) into `src/vdp2.c` | [O] Matches `scu.c`/`scsp.c`; `core.c` is 1,929 lines. [I] C is cleanest long-term but touches tests that read `instance->vdp2_registers` and every profile 3-6 path. A is the minimal-diff fallback. |
| Profile | Extend profile 4 or 5 | New `VS_PROFILE_DIRECT_LOAD_NBG0_TILE = 7`, built on profile 4 | New profile 7 built on profile 6 | [O] Extending 4/5 changes pinned tuples and violates byte-identity. [I] Profile-4 base is the smallest slice; profile-6 base adds VBlank-paced scroll but doubles the preservation matrix. |
| CRAM state | 1,024 entries (2 KiB), mirror on access | 2,048 entries (4 KiB), mode-0 first-half write mirror | External/shared buffer | [I] 4 KiB is negligible and future-proof for mode 1; 2 KiB is also defensible. |
| Tile work | New `tile_pixels` category + cap | Fold map/char/CRAM lookups into the existing per-pixel `composition_pixels` unit | Charge 3 units/pixel | [O] A new category or 3 units/pixel would exceed `VS_GRAPHICS_UNITS_PER_TRANSACTION` (468,992) or force a cap raise, which the roadmap forbids. |
| Priority | Admit PRINA/PRISA 0-7 with tie rules | Keep the pinned PRISA=2, PRINA=1 tuple (sprite above tile) | Priority 0 only | [I] Smallest slice; equal/higher NBG0 priority is a follow-up. |
| Public query | Extend `vs_graphics_profile_info` | New `vs_vdp2_tile_profile_get` + `vs_vdp2_tile_profile_info` (unavailable-feature mask) | No new query; infer from profile name | [I] Existing struct layouts and installed consumers stay untouched; mirrors the audio/raster precedent. |

## File-level plan

| File | Change |
|---|---|
| `include/virtuasaturn/core.h` | Append enum 7; append `vs_vdp2_tile_profile_info` + `vs_vdp2_tile_profile_get`; no changes to existing structs/enums/functions. |
| `src/vdp2.h` / `src/vdp2.c` | New: CRAM array, mode-0 mirror, latched tile config, register admission/readability helpers, `vs_vdp2_reset`, `vs_vdp2_tile_pixel`, `vs_vdp2_cram_pointer`. |
| `src/core.c` | Add `vs_vdp2 vdp2` field; `is_tile_profile`; include 7 in `is_graphics_profile`/`is_direct_load_profile`/`profile_exists`; CRAM bus window; profile-7 register branches; tile latch at FBCR=3; tile branch in `graphics_step`; reset/load clear; metadata/work/query wrappers; `vdp2_register_readable` takes the instance. |
| `CMakeLists.txt` | Add `src/vdp2.c` to the static library. |
| 8 white-box tests (`tests/*.c` that include `../src/core.c`) | Add `#include "../src/vdp2.c"`; mechanical, no assertion changes. |
| `scripts/check.py`, `tests/qualification_evidence_contract.py` | New test name and test-count literal 46 → 47, deliberately. |
| New `tests/vdp2_tile_contract.c` | Tile pixel/priority/CRAM/mirror/scroll/refusal vectors; headless only. |

## Register admission (VDP2 base `05F80000`/`25F80000`)

| Offset | Register | Admitted profile-7 value | Read | Notes |
|---|---|---|---|---|
| `000` | TVMD | `8000` or `0000` | word | existing mask `81F7` |
| `00E` | RAMCTL | `0000` (CRAM mode 0, unsplit) | word | existing mask `B3FF` |
| `010`/`012` | CYCA0L/U | 16-colour tile tuple, TBD [U] | no | must not reuse `44EF/FFFF` or `4444/FFFF` |
| `018`/`01A` | CYCB0L/U | `FFFF` (bank B no access) | no | profile 7 only |
| `020` | BGON | `0101` (NBG0 + opaque) or `0000` | word | existing mask `1F3F` |
| `028` | CHCTLA | `0000` (cell, 16-colour, bitmap off) | word | vs pinned bitmap `0032` |
| `030` | PNCN0 | `0000` (2-word names) | word | mask TBD [U] |
| `038` | PLSZ | `0000` (1x1 plane) | no | mask TBD [U] |
| `03C` | MPOFN | `0000` (NBG0 map offset 0) | word | existing mask `7777` |
| `040`/`042` | MPABN0/MPCDN0 | 1x1-plane plane addresses | word | masks TBD [U] |
| `070`-`076` | SCX/SCY | integer scroll | word | existing |
| `078`-`07E` | ZMX/ZMY | `0001/0000/0001/0000` (1.0) | word | existing |
| `0E4` | CRAOFA | bits 2-0, `0000` or nonzero vector | word | mask TBD [U] |
| `0F8` | PRINA | `0001` | word | existing mask `7777` |
| `0E0`/`0EC`/`0F0` | SPCTL/CCCTL/PRISA | `0020`/`0000`/`0002` | no | existing tuple |

[I] Word/long only, natural alignment, every half admitted, atomic refusal. CRAM is word/long only, byte refused; mode-0 writes mirror the first half into the second. [I] Reuse `DATA_ALIGNMENT`/`DATA_RANGE` for bus admission (current VDP2 behavior), `GRAPHICS_CONFIGURATION` for an unsupported active tuple, `GRAPHICS_RANGE` for map/character/CRAM out-of-range, `GRAPHICS_LIMIT` for identity overflow. No new fault kinds; SCU-style `VDP2_*` kinds are the alternative if `src/vdp2.c` takes over admission.

## Guest path and composition

[O] The direct-load image cap stays 65,536 B. The guest already writes VDP2 VRAM at `05E00000`/`25E00000` (256 KiB) and registers at `05F80000`/`25F80000`. [I] **One new window is needed**: CRAM at `05F00000`/`25F00000` (4 KiB, word/long). Map and character data live in the existing VRAM window. A 32x32-cell map (4 KiB), 16 tiles of 32 B, and 256 CRAM entries fit in a small embedded/generated scene; no loader change.

[I] Composition keeps the existing transaction: FBCR=2 erase, FBCR=3 change + 71,680 visible pixels at one unit/pixel. At FBCR=3 latch display, NBG0-active and the tile tuple; sample map/character/CRAM live per pixel. Pixel: scroll-wrap to plane, 8x8 cell, 2-word name (character 14-0, palette 22-16, V-flip bit 31, H-flip bit 30), character address `number * 0x20`, 4bpp nibble high-to-low, colour index `palette * 16 + dot`, dot 0 transparent, CRAM RGB555 with bit 15 (CC) masked. [S] Facts from `v1.4-scope/GRAPHICS.md` section 3. [I] Keep PRISA=2 > PRINA=1 for the slice; TVMD=0 is black; BGON bit 0 clear makes the tile transparent; an unsupported active tuple faults before publication and retains the last good frame.

## State and budget impact

| Item | Current | Delta |
|---|---|---|
| `sizeof(vs_instance)` | ~3.3 MB [O] | +4,096 B CRAM + ~32 B latched config; **< 4.2 KiB (+0.13%)** |
| VDP2 VRAM / registers | 256 KiB / 256 B | unchanged (map/char/registers reuse them) |
| Composition units / transaction | 71,680 / 468,992 | unchanged (tile lookups folded into the per-pixel unit) |
| CPU image cap | 65,536 B | unchanged; tile scene data ~5 KiB |
| Tick cap / test tick caps | 4,096/call; 200,000 | unchanged |
| Headless test count | 46 | 47 (deliberate literal update) |
| Installed copy payload | 219,609 / 262,144 B | unchanged (`src/vdp2.c` is not in `COPY_MANIFEST`; no new copied fixture) |

## Preservation checks

- [O] All 46 existing headless tests pass unchanged; profiles 1-6 metadata, ordinals, frames and work counters stay byte-identical.
- [I] Add refusal assertions: profiles 1-6 still fault on CRAM `05F00000`/`25F00000` and on offsets `030`, `038`, `040`, `042`, `0E4`; profile 6 keeps `4444/FFFF`, its SCU window, raster and interrupt counts; profile 5 audio and profile 4/5 composition literals unchanged.
- [I] Gate every new branch on `is_tile_profile`; keep `vdp2_register_readable`'s existing set for profiles 1-6; run the full headless gate plus the sanitizer variant at phase end.
- [I] Update `scripts/check.py` REQUIRED/HEADLESS and the 46 literal only if the new test is added; no time, size or tick bound is raised.

## Risks

- [U] 16-colour cycle tuple unverified; repeating the `44EF/FFFF` error is the main correctness risk. Mitigate by re-reading Table 3.3/3.4 for 16-colour and recording the result before pinning tests.
- [U] CRAM mode-0 mirror, bit-15 CC, CHCTLA/PNCN0/PLSZ/MPABN0/MPCDN0/CRAOFA masks, and map address units come from machine-translated manual pages; use literal vectors and a nonzero CRAOFA vector.
- [O] Shared edits to `vdp2_register_readable`, `graphics_composition_admitted` and `graphics_step` can leak into profiles 4-6; the full gate is the control.
- [O] Adding `src/vdp2.c` requires CMake plus 8 white-box test includes; a missed include is a build break.
- [I] Profile-4 base means counted-delay pacing; scroll will not be VBlank-paced.

## Strongest case against

[I] The recommended design is a fourth synthetic graphics profile whose only beneficiary is a hand-written guest, and it deliberately ignores the interrupt/raster seam just delivered: the scrolling demo will pace on counted delays and likely be repaced. Building profile 7 on profile 6 costs a few predicate edits and tests and makes the tile plane's visible value real. [I] Counter: that base doubles the preservation matrix (SCU/raster/interrupt/reset-SR paths) for a milestone whose question is the tile plane, and the tile pixel rules survive any later pacing model; the profile-4 base is the smallest coherent step. If the owner values visible scroll over diff size, take profile 7 on profile 6; if the owner values the smallest diff over seam cleanliness, keep the logic in `core.c`.

## Provenance

[O] Read: `src/core.c`, `src/scu.c/h`, `src/scsp.c/h`, `include/virtuasaturn/core.h`, `tests/graphics_profile_contract.c`, `tests/profile_contract.c`, `CMakeLists.txt`, `scripts/check.py`, `tests/installed_consumer.py`, `docs/graphics-profile.md`, `docs/api-contract.md`, `docs/qualification.md`, `.planning/ROADMAP.md`, `.planning/wiki/rolling-priorities.md`.
[S] Sega VDP2 manual facts (CRAM modes, 2-word name fields, character address, map page, priority tie) are as recorded in `.planning/research/v1.4-scope/GRAPHICS.md` section 3 and `docs/qualification.md` "Profile 6 cycle tuple decision"; no manual was re-fetched.
[I] Recommendations and size/budget estimates. [U] 16-colour cycle tuple, exact register masks, mode-0 mirror/CC details, profile-7 name. No build, test or hardware observation was made.
