# Phase 38 Research Gate — Frozen Record

**Run ID:** `22415e11-61e6-42da-bc41-44efe18f3045`
**Frozen commit SHA:** `732deb275751d6d7348c4cae291585a27cf04728`
**Date:** 2026-12-10
**Status:** FROZEN

This record freezes the BND-01 VDP1 command-record and VDP2 per-sprite priority
facts before any oracle or profile-9 query literal is fixed. It is a fact table,
not narrative: every row carries a frozen value, a label, an exact page/table
reference and a "what would falsify it" entry.

The cited pages were re-read this phase from the infochunk archive: VDP1
`p06_10`, `p06_20`, `p06_40`; VDP2 `p09_10`, `p09_20`, `p09_21`, `p11_10`. All
seven fetched successfully on 2026-12-10, so no recheck gap is recorded and no
row is downgraded. Labels: **[S]** explicit in a cited source, **[O]** repo
observation, **[I]** inference or model policy, **[U]** unknown. Project bounds
are labelled "model policy" in addition to their `[I]` marker.

## Gate items

| # | Gate item | Frozen value | Label | Exact page/table reference | What would falsify it |
|---|-----------|--------------|-------|----------------------------|-----------------------|
| 1 | SPTYPE type 0 priority bits | SPTYPE type 0 carries `PR1-PR0` in sprite-data bits 15-14; bits 13-11 are `CC2-CC0` and bits 10-0 are `DC10-0`. | [S] | VDP2 `p09_10`, Figure 9.1 (Type 0) | A re-read of `p09_10` Figure 9.1 placing type-0 PR bits anywhere other than 15-14, or a different type-0 field split. |
| 2 | SPTYPE type 1 priority bits | SPTYPE type 1 carries `PR2-PR0` in sprite-data bits 15-13; bits 12-11 are `CC1-CC0` and bits 10-0 are `DC10-0`. | [S] | VDP2 `p09_10`, Figure 9.1 (Type 1) | A re-read of `p09_10` Figure 9.1 placing type-1 PR bits anywhere other than 15-13, or a different type-1 field split. |
| 3 | SPTYPE type range | Types 0-7 are 16 bits/dot; types 8-F are 8 bits/dot. Missing high-order priority bits read as 0; a type with no priority bits reads all three as 0. | [S] | VDP2 `p09_10` (type range and missing-bit rule); `p09_21` (SPTYPE3-SPTYPE0 table) | A source stating a different 16-bit/8-bit type split, or a different missing-bit fill rule. |
| 4 | PRISA-PRISD registers and fields | `PRISA` = `1800F0H` (`S0PRIN` bits 2-0, `S1PRIN` bits 10-8); `PRISB` = `1800F2H` (`S2PRIN` bits 2-0, `S3PRIN` bits 10-8); `PRISC` = `1800F4H` (`S4PRIN` bits 2-0, `S5PRIN` bits 10-8); `PRISD` = `1800F6H` (`S6PRIN` bits 2-0, `S7PRIN` bits 10-8). Each register holds two 3-bit priority fields at bits 2-0 and bits 10-8. | [S] | VDP2 `p09_21`, priority number register map | A source placing a sprite priority register at a different address, a field at other bits, or a different field width. |
| 5 | Priority register selection | `PR2-PR0` select sprite registers 0-7: 000 -> register 0 (`1800F0H` bits 2-0), 001 -> register 1 (`1800F0H` bits 10-8), 010 -> register 2 (`1800F2H` bits 2-0), 011 -> register 3 (`1800F2H` bits 10-8), 100 -> register 4 (`1800F4H` bits 2-0), 101 -> register 5 (`1800F4H` bits 10-8), 110 -> register 6 (`1800F6H` bits 2-0), 111 -> register 7 (`1800F6H` bits 10-8). RGB-format sprite data selects register 0. | [S] | VDP2 `p09_20`, Table 9.2 (priority number register selection) | A source giving a different `PR2-PR0` to register mapping or a different RGB-format selection rule. |
| 6 | CMDCTRL JP encoding | The JP field is `CMDCTRL` bits 14-12 (END is bit 15). The eight codes are 000 jump next, 001 jump assign, 010 jump call, 011 jump return, 100 skip-next, 101 skip-assign, 110 skip-call, 111 skip-return. | [S] | VDP1 `p06_10`, jump format table | A source placing JP at other bits or assigning a different code to any of the eight jump modes. |
| 7 | jump next (000) semantics | jump next advances to the next table at current +0x20 after processing this table and ignores CMDLINK. | [S] | VDP1 `p06_10`, jump format table | A source stating jump next uses CMDLINK or advances by any step other than +0x20. |
| 8 | jump assign (001) semantics | jump assign moves to the CMDLINK table after processing this table; CMDLINK supplies the next table address. | [S] | VDP1 `p06_10`; `p06_20` (CMDLINK target rule) | A source stating jump assign ignores CMDLINK or derives its target another way. |
| 9 | skip next (100) semantics | skip next ends the command table read there, the table is not processed, the mode moves to the next table at +0x20, and it ignores CMDLINK. | [S] | VDP1 `p06_10`, jump format table (general skip rule plus mode 100) | A source stating skip next processes the table, uses CMDLINK, or advances by any step other than +0x20. |
| 10 | skip-assign (101) semantics | skip-assign migrates to the CMDLINK table without processing this table; CMDLINK supplies the next table address. | [S] | VDP1 `p06_10`, jump format table (mode 101) | A source stating skip-assign ignores CMDLINK or processes the skipped table. |
| 11 | skip return (111) semantics | skip return goes back to the main routine without processing this table and ignores CMDLINK. | [S] | VDP1 `p06_10`, jump format table (mode 111) | A source stating skip return uses CMDLINK or processes the skipped table. |
| 12 | CMDLINK rule and alignment | CMDLINK is a 16-bit field at command table start address + 02H. Its value is the VRAM address divided by 8 (address/8). The command table is stored on a 0x20 (32)-byte boundary, so the low 2 bits of CMDLINK are 00. CMDLINK is ignored for jump next and return modes. | [S] | VDP1 `p06_20`; `p06_10` (ignored-mode list) | A source stating a different divisor, a different field offset, a different alignment, or a different ignored-mode list. |
| 13 | Command record size | The command record is 32 bytes (0x20). CMDCTRL is at +00H, CMDLINK at +02H and CMDCOLR at +06H; jump next advances by 0x20. | [S] [O] | VDP1 `p06_10`, `p06_20`, `p06_40` (field offsets and 20H/32-byte boundary); [O] the existing model record advance is 32 bytes | A source stating a different record size or field offset, or a repo change that makes the model advance differently. |
| 14 | CMDLINK maximum target | `0x7FFE0` is the largest admitted CMDLINK target: with a 0x80000-byte VDP1 VRAM bound and a 0x20-byte table alignment, the largest aligned address below the bound is `0x80000 - 0x20 = 0x7FFE0`, whose CMDLINK value `0xFFFC` fits in 16 bits with low 2 bits 00. This is model policy, not a manual-stated maximum. | [I] model policy | Derived from VDP1 `p06_20` (/8 rule and 0x20 alignment) and the model's 0x80000 VDP1 VRAM bound. `p06_20` is not the source of the maximum itself. | A primary source stating a different VDP1 VRAM bound or a different maximum target; or a model change to the VRAM bound or alignment. |
| 15 | Fetched-word cap | The model fetches at most 4096 16-bit command words per list. This 4096-word cap is model policy and is the sole enforced list bound. | [I] model policy | Model policy; no manual page states this bound. Existing repo fetch bound is 4096 words. | A measurement or source showing 4096 words is not the sole enforced bound, or a second enforced list bound appearing in the implementation. |
| 16 | Priority comparison and tie | The higher priority number wins. On equal priority the sprite wins the tie (general order Sprite > RBG0 > NBG0 > NBG1 > NBG2 > NBG3). Priority number 0 is transparent. | [S] | VDP2 `p11_10`, Table 11.1 and priority-number text; `p09_21` (priority 0 transparent) | A source reversing larger-wins, placing the sprite below a screen on a tie, or treating priority 0 as opaque. |
| 17 | CMDCOLR carries no priority | CMDCOLR at +06H is the colour bank, colour lookup-table address or non-texture colour; it has no priority field. Sprite priority comes from the sprite-data PR bits. The profile-8 CMDCOLR mask (palette bits 10-4, PR/CC bits zero) stays unchanged. | [S] [O] | VDP1 `p06_40` (CMDCOLR fields); VDP2 `p09_10`, `p09_20` (priority is in sprite data); [O] `docs/graphics-profile.md`, `34-GATE.md` row 4 | A source showing a priority field inside CMDCOLR, or a repo change that alters the profile-8 CMDCOLR mask. |
| 18 | 8bpp/256-colour sprites | Out of profile 9. Blocker: the 16-bit colour-bank word to 2048-entry CRAM index mapping is [U] and is not stated on the fetched pages. | [U] | VDP1 `p06_40` (8bpp colour-bank write); VDP2 `p09_10`, `p09_21` (8bpp types and SPCLMD rule) | A cited page (for example the VDP2 CRAM address map) that pins the sprite-to-CRAM index mapping would remove the blocker. |
| 19 | call/return and skip-call/skip-return | Out of profile 9. Blocker: return-target storage and depth are [U]. The fetched page states only that nesting by jump call is first level and jump calls in subroutines are prohibited. | [U] | VDP1 `p06_10` (nesting limit); return-target storage is not stated on the fetched pages | A cited source pinning where the return address is stored and the admitted depth would remove the blocker. |

## Boundary — cannot be verified headlessly

Exact VDP1/VDP2 bus and scanout timing, the physical CRAM read point, return
address storage, the 8bpp sprite-to-CRAM index mapping, per-pixel PR behaviour
under mixed sprite modes, hardware clipping-register behaviour, and
retail/firmware/disc boot are not observable in this repository's headless
evidence. No row above claims them.

## Open questions

The five Open Questions in `38-RESEARCH.md` are disposed of as follows; none is
left unlabelled.

1. **Exact skip-assign semantics** — resolved here as [S] `p06_10`: skip-assign
   migrates to the CMDLINK table without processing this table. No `[I]` fallback
   is needed.
2. **Call/return return-target storage** — deferred to Phase 39/40/41; recorded
   out of v1.8 with the blocker "return-target storage and depth are [U]".
3. **8bpp sprite-to-CRAM mapping** — deferred to Phase 39/40/41; recorded out of
   v1.8 with the blocker "sprite-to-CRAM index mapping is [U]".
4. **Sanitizer isolation mechanism** — measured by Phase 38 plan 02 and recorded
   in the qualification delta; no bound is raised.
5. **Profile-9 query field set** — pinned by Phase 38 plan 03 from the values in
   this table; the exact field names and mask bits are implementation discretion.
