# Phase 34 Research Gate — Frozen Record

**Run ID:** `gate-34-7f3a9c2b1d4e`
**Frozen commit SHA:** `861a82c2c685360f1f58c2a8e23cee86be718c30`
**Date:** 2026-12-10
**Status:** FROZEN

This record freezes the seven indexed-sprite gate items before any oracle,
requirement or implementation contract is fixed. The settled values come from
[`34-RESEARCH.md`](34-RESEARCH.md); this record does not re-research them and
must not change a chosen value. Each row carries its primary-source citation
`[S]`, repo observation `[O]`, or inference/model-policy label `[I]`.

## Gate items

| # | Gate item | Frozen value | Label / citation |
|---|-----------|--------------|------------------|
| 1 | Surface encoding | The drawing surface holds the raw 16-bit colour-bank word; composition decodes it through CRAM to RGB555 | [S] VDP1 `p02_11`, `p06_40`; VDP2 `p09_10`, `p10_10`. [O] profiles 1–7 surface is RGB555 (`docs/graphics-profile.md:46-50`) |
| 2 | Opacity / priority source | Sprite opacity is `code != 0` in the raw word; the tile plane's internal bit-15 marker is masked before publication; NBG0 priority comes from the per-layer `PRINA` register | [S] transparent code 0 (`p06_35`). [O] `src/vdp2.c:170-178`, compositor `src/core.c:1457-1464` |
| 3 | Priority tie order | Sprite > RBG0 > NBG0 > NBG1 > EXBG > NBG2 > NBG3; a sprite wins a tie with NBG0; priority 0 is transparent | [S] Table 11.1 `p11_10`; `p09_21`/`p11_10` |
| 4 | `CMDCOLR` bank subset | Admit palette bits 10–4 (0–127); require PR bits 15–14 = 0, CC bits 13–11 = 0, low 4 bits = 0; index = `palette*16+code` | [S] `p06_40`, `p09_10`, `p10_10`; mode-0 mirror `docs/tile-profile.md:108-112`, `src/vdp2.c:50-54` |
| 5 | `SPCTL` / `SPCLMD` / `SPTYPE` | `SPCTL=0x0000` (`SPCLMD=0` all-palette, `SPTYPE=0` 16-bit/dot); PR bits 15–14; PR=0 selects sprite register 0 (`PRISA`) | [S] `p09_10`, `p09_20`, `p09_21` |
| 6 | CRAM write-effective point | Indexed sprite pixels decode CRAM live at each composition unit; a same-timestamp CPU store is visible to that pixel; already composed pixels keep the old value; tile pixels stay trigger-latched | [S] `p10_10`. [O] `docs/graphics-profile.md:317-321`. [I] tile/sprite asymmetry is model policy |
| 7 | Raster sample point | The tile plane is trigger-latched at `FBCR=3`; the bitmap path is live per composition unit; profile 8 declares the tile plane latched | [O] `src/core.c:1395-1406`, `docs/graphics-profile.md:317-321`. [I] model policy |

## Boundary — cannot be verified headlessly

Exact VDP1/VDP2 bus and scanout timing, the physical CRAM read point, hardware
clipping registers, per-pixel PR behaviour under mixed mode, 8bpp sprite-to-CRAM
mapping, and retail/firmware boot are not observable in this repository's
headless evidence. No item above claims them.
