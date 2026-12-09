# VDP2 tile/character background — primary-source facts (v1.6 scope)

**Researched:** 2026-12-09 | **Scope:** 16-colour cell NBG0 backed by CRAM, for the proposed v1.6 tile plane. Read-only: no build, test or hardware. Labels: [S] source fact, [O] repo observation, [I] inference, [U] unknown. Confidence HIGH for facts corroborated by the project's Phase 19/20 PDF recheck or multiple manual pages; MEDIUM for the archived English HTML conversion; LOW/U for absence of evidence. No manual text is reproduced beyond short phrases.

**Method.** Read the archived English HTML conversion of Sega VDP2 User's Manual ST-58-R2-060194 (infochunk mirror, the archive the project already cites) at §§1.2, 2.1, 3.3, 4.1–4.9, 5.1–5.2, 10.1, 11.1, 13.1, 15.2–15.3. The project's Phase 19/20 PDF recheck (`docs/qualification.md`) supplies the cycle-table and register-offset facts read from the scan; I did not re-fetch the PDF. Page indicators are the HTML's `<n/86>`; PDF printed pages are noted where the project recorded them. Other emulators were not used.

## Facts table

| Topic | Fact | Source citation | Label |
|---|---|---|---|
| NBG0 depth select | CHCTLA (180028H) `N0CHCN` bits 6–4: `000`=16 colours (palette, 4bpp), `001`=256 (8bpp), `010`=2048 (16bpp palette), `011`=32768 (16bpp RGB), `100`=16.77M (32bpp RGB); `101`–`111` prohibited. | §4.5 p04_50 (`<23/86>`); §15.3 | [S] HIGH |
| Cell vs bitmap | CHCTLA `N0BMEN` bit 1: `0`=cell format, `1`=bitmap format. | §4.5 | [S] HIGH |
| Character size | CHCTLA `N0CHSZ` bit 0: `0`=1×1 cell (8×8 dots), `1`=2×2 cells (16×16 dots). A cell is always 8×8 dots. | §4.2 p04_20 (`<20/86>`); §4.5 | [S] HIGH |
| 4bpp cell format | 16-colour palette cell = 4 bits/dot, 32 bytes/cell, 20H boundary. 64 pixels = 16 16-bit words at +00H..+1EH, row-major, high nibble = leftmost pixel. | §4.3 Tables 4.1–4.2 p04_30 (`<21/86>`); Fig. 4.5 p04_31 | [S] MEDIUM (packing from a converted figure) |
| CRAM base/size | CRAM at relative 100000H–100FFFH, 4KB = 2048 × 16-bit words; SH-2-visible 0x05F00000. | §1.2 p01_20 (`<2/86>`); §3.4 p03_40 (`<18/86>`); absolute base [O] project convention | [S]/[O] |
| CRAM mode | RAMCTL (18000EH) `CRMD` bits 13–12: `00`=1024 colours RGB555+CC, 16-bit; `01`=2048; `10`=1024 RGB888+CC, 32-bit; `11` prohibited. Mode 0 mirrors the first half into the second half. | §3.4 | [S] HIGH |
| CRAM entry layout | 16-bit: bit 15=CC, bits 14–10=B, 9–5=G, 4–0=R. | §3.4 | [S] HIGH |
| 4bpp → CRAM index | Palette dot data = 7-bit palette number (bits 10–4) + 4-bit dot code (bits 3–0) = 11-bit CRAM address. Palette number = PNT `P[3:0]` + PNCN0 `P[6:4]`. CRAOFA (1800E4H) `N0CAOS` bits 2–0 adds a 3-bit offset ×200H in modes 0/1; MSB ignored in modes 0/2. | §10.1 p10_10 (`<60/86>`); §4.6 p04_61 (`<25/86>`); §15.2 p15_20 (`<75/86>`) | [S] HIGH |
| Transparency | Palette format: dot code 0 is transparent; palette entry 0 is the transparent code. BGON `N0TPON` bit 8: `0`=enable transparent code, `1`=disable. | §4.3 p04_30; §4.1 p04_10 (`<19/86>`) | [S] HIGH |
| PNT size | 64×64 cells/page; 1-word 1×1 cell = 8192 bytes, 2000H boundary; 2-word = 16384 bytes, 4000H. | §4.6 p04_60 (`<24/86>`) | [S] HIGH |
| PNT word (16-colour, 1-word, mode 0) | bits 15–12=`P[3:0]`, bit 11=V flip, bit 10=H flip, bits 9–0=`C[9:0]`. Aux (PNCN0 bits 9–0): bit 9=PR, bit 8=CC, bits 7–5=`P[6:4]`, bits 4–0=`C[14:10]`. 2-word form differs. | §4.6 p04_61; Table 4.6 | [S] HIGH |
| Character number | 15-bit; specifies character-pattern start address; boundary always 20H; bit 14 unused with 4Mbit VRAM. Address = character number × 20H [I]. No separate NBG0 character-base register found. | §4.6 p04_61; §15.2 | [S] + [I] |
| Plane size | PLSZ (18003AH) `N0PLSZ` bits 1–0: `00`=1×1 page (64×64 cells), `01`=2×1 (128×64), `10` prohibited, `11`=2×2 (128×128). | §4.7 p04_70 (`<27/86>`) | [S] HIGH; p15_30's `10`=2×2 conflicts, use §4.7 |
| Map/PNT base | MPOFN (18003CH) `N0MP` bits 2–0 = 3-bit map offset; MPABN0 (180040H) plane A bits 5–0 = 6-bit map register; the combined 9-bit value selects the PNT start per §4.8's table. Minimal: MPOFN=0, MPABN0=0 → PNT at VRAM 0. | §4.8 p04_80 (`<28/86>`), p04_82 (`<30/86>`), p04_83 (`<31/86>`) | [S] HIGH for fields; [I] for formula application |
| Minimal register set | TVMD=8000H, RAMCTL=0000H, BGON=0001H (N0ON=1, N0TPON=0), CHCTLA=0000H, PLSZ=0000H, MPOFN=0000H, MPABN0=0000H, PNCN0=8000H, PRINA=0001H, scroll=0, increments=00010000H, CLOFEN=0, CRAOFA=0. | Derived from rows above | [I] policy |
| Priority | PRINA (1800F8H) `N0PRIN` bits 2–0; 0 = transparent; larger wins. | §11.1 p11_10 (`<63/86>`) | [S] HIGH |
| Colour offset | CLOFEN 180110H, CLOFSL 180112H, COAR/COAG/COAB 180114/116/118H; 9-bit signed per channel, add-and-clamp after colour calculation; NBG0 = bit 0. Optional; leave disabled. | §13.1 p13_10 (`<72/86>`) | [S] HIGH |
| Display enable | TVMD (180000H) bit 15 `DISP`: 0=off, 1=on. Enabling during V blank is advised. | §15.3 p15_30 (`<76/86>`); §2 | [S] HIGH |
| CPU widths/addresses | VRAM: byte/word/long; CRAM: word/long only; registers: word/long only. Relative map: VRAM 000000H–0FFFFFH, CRAM 100000H–17FFFFH, registers 180000H–1BFFFFH. Project maps VRAM 0x05E00000 (256KB) and registers 0x05F80000; CRAM 0x05F00000 is not yet mapped. | §1.2 p01_20; §3.3; [O] `src/core.c` | [S]/[O] |
| Cycle table | Table 3.3: 16 colours at 1× = 1 character/bitmap read; 32768 at 1× = 4. Table 3.2: pattern-name reads = 1 at 1×. Table 3.5: `0000`=N0 PN, `0100`=N0 CG, `1110`=CPU, `1111`=no access. | §3.3 p03_31 (`<13/86>`), p03_35 (`<17/86>`); PDF Table 3.3 printed p.34 per Phase 20 | [S] HIGH |
| Four-read dispute | The four-read rule is a function of 32,768-colour output, not of bitmap-vs-cell; it does not constrain 16-colour cell mode (1 read). But the admitted 44EF tuple has no PN read and 2 CG reads, so it is also non-compliant for tile. Candidate 04EF/FFFF (T0 PN, T1 CG, T2 CPU, T3 NA) meets the counts. | Row above; Phase 19/20 recheck | [S] + [I] candidate |
| Table 3.4 timing limits | Limits are keyed to the pattern-name read timing; a bitmap screen has no PN read, so no further limit; a tile screen does. Table 3.4 contents were not re-read here. | Phase 20 recheck (PDF p.33); not in the HTML pages read | [U]/[I] |

## What a minimal static 16-colour plane needs

1. **VRAM layout.** Character patterns at 0x0000 (or 0x2000); PNT at 0x2000 (or 0x0000), 1-word/1×1-cell, 8192 bytes, 2000H boundary. If PNT is at 0, character data at 0x2000 and character numbers start at 0x100.
2. **PNT.** 64×64 words; fill the visible 40×28 cells. Each 16-colour mode-0 word = `(palette<<12) | (V<<11) | (H<<10) | char_number`; for palette 0, no flips, char 0x100+n, word = 0x0100+n. PNCN0=0x8000 selects 1-word, 10-bit-character mode.
3. **CRAM.** Mode 0 (RAMCTL=0000); write 16 words at 0x05F00000. Entry 0 = 0 (transparent); entries 1–15 = `0b0BBBBBGGGGGRRRRR`.
4. **Registers.** TVMD=8000, RAMCTL=0000, BGON=0001, CHCTLA=0000, PLSZ=0000, MPOFN=0000, MPABN0=0000, PNCN0=8000, PRINA=0001, SCX/SCY=0, ZMX/ZMY=0001/0000.
5. **Cycle tuple.** Candidate CYCA0L=04EF, CYCA0U=FFFF; if the model follows Phase 20's bank-B rule, CYCB0L/U=FFFF (not currently writable for profiles 3–5).
6. **Transparency.** Dot code 0 / palette entry 0 is transparent because N0TPON=0.
7. **Repo gaps [O].** The core has no CRAM window/state; it does not admit PLSZ, PNCN0, MPABN0, CRAOFA, CLOFEN/COAR writes; and its NBG0 renderer is bitmap-only (admits CHCTLA=0032, BGON=0101).

## Explicit unknowns

- [U] Hardware behaviour for the candidate cycle tuple; Table 3.4 timing limits were not read.
- [U] Whether the character-number ×20H unit is exact; the manual states the 20H boundary but not the multiply.
- [U] Whether the PNT base formula (9-bit combined value, selected bits) applies as read; the minimal 0/0 choice sidesteps it.
- [U] Whether CRAM mode-0 mirroring and the ignored MSB behave as documented on hardware.
- [U] Whether VRAM-B cycle registers matter when VRAM is undivided/unused.
- [U] Saturn scanout/VBlank timing; the project's frame boundary is synthetic model policy.
- [U] Other manual revisions/errata; only ST-58-R2-060194 was read.

## What could make this wrong (adversarial)

- The HTML is a machine-assisted English translation; known inconsistencies exist (PLSZ `10`, PRINA width, CRMD bit range, MPOFR fields). Cross-check the PDF scan before locking register values.
- Figure 4.5's packing (high nibble leftmost, row-major) is from a converted figure; a misread flips tile pixels. Validate with a small authored pattern or a second edition.
- The character number may be relative to a character base rather than absolute. The "start address" wording and 0x20 boundary support absolute, but no explicit multiply was found; if relative, the minimal layout breaks.
- The four-read dispute is resolved only for the 16-colour vs 32,768-colour counts; it says nothing about whether the project's synthetic boundary or CPU-slot policy is hardware-faithful.
- The current 44EF tuple is wrong for both formats; do not carry it into tile mode.
- The manual's 4Mbit VRAM assumption (bit 14 unused) does not match the project's 256KB model; bound character numbers to the modelled VRAM.
- N0TPON semantics are clear in §4.1 (`0`=enable, `1`=disable), but the project's bitmap path uses N0TPON=1; copying that value into tile mode would make entry 0 opaque.
- A passing software test proves agreement with these transcribed facts, not hardware accuracy.

## Provenance

- **Sources read:** archived English HTML conversion of Sega VDP2 User's Manual ST-58-R2-060194, infochunk mirror: §§1.2, 2.1, 3.3, 4.1, 4.2, 4.3, 4.5, 4.6, 4.7, 4.8, 4.9, 5.1, 5.2, 10.1, 11.1, 13.1, 15.2, 15.3. Pages cited inline.
- **Project records:** `docs/qualification.md` Phase 19 VDP2 cycle-pattern recheck and Phase 20 profile 6 tuple decision (PDF scan ST-58-R2-060194, printed pp.31–40); `07-ADVERSARIAL.md`; `07-VDP2-RESEARCH.md`; `src/core.c`; `docs/api-contract.md`.
- **Not read:** the PDF scan directly (relied on the Phase 19/20 record); other chapters, editions, errata or bulletins; no hardware or emulator observation; other emulators not used.
- **Confidence:** HIGH for CHCTLA/CRAM/PNT/priority/offset facts corroborated by the project's PDF recheck or multiple HTML pages; MEDIUM for cell packing and the map formula (single converted figure/page); LOW/U for Table 3.4 and hardware behaviour.
- **Date:** 2026-12-09.
