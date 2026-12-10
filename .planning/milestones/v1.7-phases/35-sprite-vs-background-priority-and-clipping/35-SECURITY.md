---
phase: 35-sprite-vs-background-priority-and-clipping
status: secured
asvs_level: 1
block_on: high
threats_total: 11
threats_closed: 11
threats_open: 0
audited: 2026-12-10
---

# Phase 35 Security Audit

**Verdict:** SECURED. All 11 declared threats verified present (ASVS L1). Evidence: `src/vdp2.c:119-134`, `src/core.c:404-407,455-458,1387-1388,1469-1472,1547-1554,1578-1584,1611-1655,1697-1699,1737-1745`, `tests/sprite_profile_contract.c` (31/31), `./scripts/check.sh --headless` (58/58, non-canonical).

## Threat table

| Threat | Severity | Disposition | Status | Evidence |
|---|---|---|---|---|
| T-35-01 | high | mitigate | closed | `src/vdp2.c:119-134` pure comparator, priorities masked `& 7`; only call site in the indexed branch `src/core.c:1611-1639`; profiles 1-7 never enter |
| T-35-02 | medium | mitigate | closed | Marker read only for opacity (`src/core.c:1535-1540,1628`); publication masks `& 0x7fff` (`:1641,1655`); leak test |
| T-35-03 | medium | mitigate | closed | Sprite opacity = raw code nonzero (`:1621`); tile opacity = bit-15 marker (`:1628`); opaque black preserved; truth table/fall-through |
| T-35-04 | high | mitigate | closed | Whole-word `> 7` refusal in tile/bitmap tuples and in `graphics_composition_admitted` before the `bg==0` early return (`:1387-1388`); profile 7 keeps `0x0001`; trigger latch `:1469-1472`; admission/reserved/mid-composition tests |
| T-35-05 | medium | mitigate | closed | `PRISA==2` enforced at `src/core.c:1383`; `indexed_priority_prisa_fault`; see residual risk 1 |
| T-35-06 | medium | mitigate | closed | Comparator bit removed only after landing; mask `:1010-1014`; exact-mask test; docs row |
| T-35-SC | high | mitigate | closed | No manifest/build/dependency change; no shell/exec; no package install |
| T-35-07 | high | mitigate | closed | `indexed_surface_index` signed cast, 0..511/0..255, in-range index; guard before charge `:1578-1584`; store consumes the result `:1737-1745`; wrap sentinels and 8/4, 16/8 counts |
| T-35-08 | low | mitigate | closed | Source/transaction caps unchanged `:1585-1604`; skipped pixel advances via `finish_sprite_pixel`; no allocation |
| T-35-09 | medium | mitigate | closed | Rectangle-fit fault `!indexed` only `:1697-1699`; `profile7_clip_fault_preserved`; preservation digest `0x13d34bad` |
| T-35-10 | low | mitigate | closed | Clipping bit removed only after behavior landed; exact-mask test; docs state clipping available for profile 8, profiles 1-7 keep the fault |

## Independent re-verification

- `build/headless/sprite_profile_contract` — 31/31 cases pass, including `indexed_sprites_only_reserved_prina_fault`, `indexed_priority_midcomposition_prina`, `indexed_clip_negative/oversurface/vertical`, `profile7_clip_fault_preserved`.
- `./scripts/check.sh --headless` — pass; 58 tests, 0 failed, 0 skipped; non-canonical.
- No diff to `include/` or `CMakeLists.txt` (no product bound, ABI, or timeout change); `struct vs_instance` stays opaque, so the new `graphics_prina` field is not an ABI change.
- Docs: no private paths, credentials or protected assets; stale `clipping remains unavailable` absent.

## Unregistered flags

None. The WR-01/WR-02 review fixes (latched `graphics_prina`, redundant store bounds check) add no new attack surface.

## Residual risk (non-blocking)

1. **PRISA is read live, not latched** at `src/core.c:1619` while PRINA is latched. A mid-composition PRISA store that passes the `0x7777` mask (e.g. 3 or 7) changes remaining-pixel priority without revalidation. Fidelity/model-policy asymmetry (medium, below `block_on: high`), not a host boundary or memory-safety issue. Recommend latching PRISA at the trigger for symmetry.
2. **`TVMD=0000` early return** (`src/core.c:1380`) skips PRINA/PRISA validation and publishes a documented black frame. No layer priority is composed; the docs' "publishes no frame" wording is imprecise but not a security gap.
3. **Upper `y > 255` clip branch** is not directly asserted; it shares the single `indexed_surface_index` condition with the proven `x > 511` / `y < 0` branches.
4. **Unobserved boundary:** native/AppKit, Saturn hardware timing/scanout, physical CRAM read point, retail/firmware boot; evidence is headless and non-canonical.

**SECURITY VERIFIED** — status `secured`, `threats_open: 0`.
