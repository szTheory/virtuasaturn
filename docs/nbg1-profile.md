# Direct-load NBG1 profile (provisional)

Profile 11 (`VS_PROFILE_DIRECT_LOAD_SH2_NBG1`), named
`direct-load-sh2-nbg1-provisional`, is a synthetic, firmware-free model built on
profile 10. The identity is append-only: the profile enum appends `11` after
profile 10, profile 11 joins the shared SH-2, tile, indexed and command
predicates, and it inherits the profile-10 vector-9 address-error routing. No
existing struct or function signature changes to add it; the profile enum
appends one member, which is the identity itself.

This document pins the NBG1 16-colour cell-plane contract. The profile-11
renderer implements the 16-colour cell plane and the dual-plane admission
described here. The original dual-plane guest, the independent oracle and the
mutant ladder are recorded in the qualification report.
The contract covers the CHCTLA NBG1
fields, the PNCN1 pattern-name table, the MPABN1/MPCDN1/MPOFN map base, the
11.8 scroll and zoom registers, the PRINA field split, the BGON enable and
transparency bits, the cycle tuple, the tie order and the display conflicts.
Hardware timing remains unqualified and the hardware is unobserved.

## Label key

- **[S]** — explicit in the recorded primary scan, with the printed
  page/section cited. A row is either re-fetched from the primary source or
  carried from the same-day recorded scan, and the row says which; an `[S]` fact
  is not an observation of Saturn hardware.
- **[I]** — inference or project model policy, settled for this project but not
  pinned by the recorded primary source.
- **[U]** — unknown or not observed; the model makes no claim.

The primary text is the Sega VDP2 User's Manual ST-058-R2-060194. Only printed
page/section references are reproduced here.

## CHCTLA and the plane identity

| Fact | Value | Label | Citation |
|------|-------|-------|----------|
| NBG1 colour count | bits 13-12 `N1CHCN=00` (16 colours) | [S] | §4.5 p04_50 |
| NBG1 bitmap size | bits 11-10 `N1BMSZ=00` | [S] | §4.5 p04_50 |
| NBG1 bitmap enable | bit 9 `N1BMEN=0` (cell mode) | [S] | §4.5 p04_50 |
| NBG1 character size | bit 8 `N1CHSZ=0` (1x1) | [S] | §4.5 p04_50 |
| CHCTLB `0x02A` | not NBG1; it carries the NBG2/3 and RBG0 fields | [S] | §4.5 p04_50 |

Only the 16-colour cell form above is admitted. CHCTLB `0x02A` is not an NBG1
register and is never consulted for this plane.

## Display conflicts

| Fact | Value | Label | Citation |
|------|-------|-------|----------|
| 16.77M-colour NBG0 | makes NBG1/2/3 undisplayable | [S] | §4.5 p04_50 |
| NBG1 at 2048 or 32768 colours | blocks NBG3 | [S] | §4.5 p04_50 |
| NBG1 at 16 colours | the display conflict is inert | [S] | §4.5 p04_50 |
| NBG0 16.77M-colour CHCTLA encoding | not pinned in the repo | [U] | `docs/tile-profile.md:70` pins only the 16-colour cell form `0x0000`; the inherited RGB555 bitmap tuple `0x0032` also carries bits 5-4, so those bits cannot identify 16.77M colour. The model reports `graphics_nbg1_conflict` for a non-cell, non-bitmap NBG0 mode with `N1ON` set — an [I] policy, not a source fact; re-check §4.5 p04_50 before any hardware claim |

## Pattern-name table and map base

| Fact | Value | Label | Citation |
|------|-------|-------|----------|
| PNCN1 `0x032` PNT word size | bit 15 `N1PNB=1` one-word PNT | [S] | §4.6 p04_62 |
| PNCN1 aux mode | bit 14 aux mode 0 and supplements 0 | [S] | §4.6 p04_62 |
| PNCN1 layout | identical to PNCN0 bit-for-bit | [S] | §4.6 p04_62 |
| MPABN1 `0x044` | plane A bits 5-0, plane B bits 13-8 | [S] | §4.8 p04_83 |
| MPCDN1 `0x046` | planes C/D map base word | [S] | §4.8 p04_83 |
| MPOFN `0x03C` | NBG1 map offset in bits 6-4 | [S] | §4.8 p04_83 |
| Map unit | map number x `0x2000` for a 1x1 page with a one-word PNT and 1x1 cells | [S] | Table 4.8 p.82, as pinned in `docs/tile-profile.md:91-93` |
| Character base | character number x `0x20`, shared with NBG0, no per-plane base | [I] | project model policy; `docs/tile-profile.md:89` |

The map unit is 0x2000 for a 1x1 page with a one-word PNT and 1x1 cells; it is
not `0x4000`. The character base is shared with NBG0, so NBG1 has no per-plane
character base of its own.

## Scroll and zoom

| Fact | Value | Label | Citation |
|------|-------|-------|----------|
| Scroll registers | SCXIN1 `0x080`, SCXDN1 `0x082`, SCYIN1 `0x084`, SCYDN1 `0x086` | [S] | §5.1 p05_10 |
| Scroll format | 11-bit integer plus 8-bit fraction; the fraction is dropped and values past the plane repeat it | [S] | §5.1 p05_10 |
| Zoom registers | ZMXIN1 `0x088`, ZMXDN1 `0x08A`, ZMYIN1 `0x08C`, ZMYDN1 `0x08E` | [S] | §5.1 |
| Zoom pinned value | 1.0 (`0001`/`0000`) | [I] | model policy, as for NBG0 |

## Priority, enable and tie order

| Fact | Value | Label | Citation |
|------|-------|-------|----------|
| PRINA `0x0F8` | bits 10-8 carry the NBG1 priority, bits 2-0 carry the NBG0 priority | [S] | §11.1 p11_10 |
| PRINB `0x0FA` | NBG2/3 priority; not needed for this profile | [S] | §11.1 p11_10 |
| PRIR `0x0FC` | RBG0 priority; not needed for this profile | [S] | §11.1 p11_10 |
| Tie order | Sprite > RBG0 > NBG0 > NBG1 > NBG2 > NBG3; a larger 3-bit value wins and priority 0 is transparent | [S] | Table 11.1 p11_10 |
| BGON `0x020` enable | bit 1 `N1ON` | [S] | §4.1 p04_10 |
| BGON transparency | bit 9 `N1TPON=0` makes dot 0 transparent | [S] | §4.1 p04_10 |
| BGON off | `N1ON=0` suppresses the plane and its cycle access | [S] | §4.1 p04_10 |

N1ON is BGON bit 1. N1TPON is BGON bit 9.

## Cycle tuple

| Fact | Value | Label | Citation |
|------|-------|-------|----------|
| Access command codes | `0001` NBG1 PN, `0101` NBG1 CG; NBG0 `0000`/`0100`; CPU `1110`; no access `1111` | [S] | Tables 3.2-3.5 (carried; the table page was not re-fetched) |
| Cycle order | PN at T2 permits CG at T3 | [S] | Table 3.4 (carried; not re-fetched) |
| Candidate tuple | CYCA0L `0x0415`, CYCA0U `0xEFFF`: T0 NBG0 PN, T1 NBG0 CG, T2 NBG1 PN, T3 NBG1 CG, T4 CPU, T5-7 no access; CYCB0L/U `FFFF` | [S] codes; [I] placement | Tables 3.2-3.5; `src/core.c:469-473` current nibble order |
| Hardware behavior of the candidate tuple, and undivided-VRAM scheduling | unknown | [U] | — |

The `0x0415`/`0xEFFF` pair is a candidate. Its command codes are carried source
facts, but how the hardware behaves for that tuple and how undivided VRAM is
scheduled remain unobserved. Nothing below depends on that behaviour.

## Model policy summary

- N1ON is BGON bit 1 and N1TPON is BGON bit 9. Turning N1ON off suppresses the
  plane and its cycle access rather than rendering it transparently.
- PRINA bits 10-8 carry the NBG1 priority and bits 2-0 carry the NBG0 priority.
  The two planes are compared field by field; the whole word is never compared.
- The tie order is Sprite > RBG0 > NBG0 > NBG1 > NBG2 > NBG3; a larger 3-bit
  value wins and priority 0 is transparent.
- Zoom is pinned to 1.0 (`0001`/`0000`) and the character base is shared with
  NBG0 (character number x `0x20`), so NBG1 adds no zoom or character-base
  state of its own.
- The map unit is 0x2000 for a 1x1 page with a one-word PNT and 1x1 cells.
- An unsupported mode or a display conflict is a typed refusal, not a silent
  mask: the write or the composition reports a typed fault and retains the last
  good frame.
- The whole-word `PRINA > 7` refusal in `graphics_composition_admitted`
  (`src/core.c:1657`) is excepted only for an admitted dual-plane word on
  profile 11, where the admitted word satisfies `(word & ~0x0707U) == 0`.
  Profiles 8, 9 and 10 keep the whole-word rule. The implemented profile-11 dual-plane
  admission requires `N1ON=1` with the CYCA0L `0x0415`/CYCA0U `0xEFFF` tuple and
  `BGON` `0x0002`/`0x0003`. The unsupported NBG1 mode and the 16.77M-colour
  display conflict are typed refusals named
  `VS_GUEST_FAULT_GRAPHICS_NBG1_MODE` and
  `VS_GUEST_FAULT_GRAPHICS_NBG1_CONFLICT`, reported at the composition trigger
  with the last good frame retained.

## Unobserved

| Question | Label |
|----------|-------|
| Hardware behavior of the `0x0415`/`0xEFFF` cycle tuple | [U] |
| Undivided-VRAM scheduling of the two planes | [U] |
| Hardware timing of any NBG1 path | [U] |
| SH7095 versus SH7604 differences for NBG1 | [U] |

## Profile-11 identity boundary

Profile 11 is an append-only identity built on profile 10 and inherits profile
10 through the shared predicates. It inherits the profile-10 vector-9
address-error routing (`VBR+0x24`). Profile 11 is admitted to `--frame` and
selectable through the `virtuasaturn_profile` option, while profile 10 stays
`--frame`-only and out of the selector. Profiles 1-7 keep their recorded
preservation digest, profiles
8/9/10 keep their exact-field contract assertions (and profile 10 its recorded
PPM), and profiles 1-9 keep their terminal-fault behavior.

## Deferred to later work

- Hardware timing qualification and any observation of the candidate tuple.
