# Direct-load VDP1 breadth profile (provisional)

Profile 12 (`VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH`), named
`direct-load-sh2-vdp1-breadth-provisional`, is a synthetic, firmware-free model
built on profile 11. The identity is append-only: the profile enum appends `12`
after profile 11, profile 12 joins the shared SH-2, tile, indexed and command
predicates, and it inherits the profile-10 vector-9 address-error routing
(`VBR+0x24`). No existing struct or function signature changes to add it; the
profile enum appends one member, which is the identity itself.

This document pins the VDP1 breadth contract: the CMDCOLR colour-bank
composition, the admitted SPCTL types and their PR/CC splits, the JP 2/3/6/7
semantics, the one-level return slot and pinned return target, the two named
faults, the sprite-offset policy and the ECD/SPD end-code condition. The
contract is frozen before any decode oracle exists. Hardware timing is
unqualified and the hardware is unobserved.

## Label key

- **[S]** — explicit in the recorded primary scan, with the printed
  page/section cited. A row is carried from the recorded scan, and the row says
  which page/section it came from; an `[S]` fact is not an observation of Saturn
  hardware.
- **[I]** — inference or project model policy, settled for this project but not
  pinned by the recorded primary source.
- **[U]** — unknown or not observed; the model makes no claim.

The primary text is the *VDP1 User's Manual*, 1st ed./Rel.2, **ST-013-R3-061694**.
The sprite-data and palette-format facts below are drawn from the VDP2 User's
Manual **ST-058-R2-060194**, which is the VDP2 manual, not the VDP1 manual. Only
printed page/section references are reproduced here.

## CMDCTRL and JP control flow

| Fact | Value | Label | Citation |
|------|-------|-------|----------|
| JP bits 14-12 | `000` next, `001` assign, `010` call, `011` return, `100` skip next, `101` skip assign, `110` skip call, `111` skip return | [S] | §6.1 CMDCTRL, p06_10 |
| Nesting depth | "Nesting by jump call is 1st level." | [S] | §6.1 p06_10 |
| Restriction | "Jump calls in subroutines are prohibited." | [S] | §6.1 p06_10 |
| CMDLINK on call | the call target; the call enters "the CMDLINK table as a subroutine" | [S] | §6.1 p06_10 |
| CMDLINK on return | ignored: "return to the main routine (CMDLINK is ignored)." | [S] | §6.1 p06_10 |
| Return-slot depth | one slot, depth 1 | [I] | derived from "1st level"; the manual prints no register or depth |
| Return target | call-site + `0x20H` | [I] | model policy; the manual never prints it. `0x20` is the 32-byte record size |
| Skip-call resume (JP 6) | call-site + `0x20H`, the same as JP 2 | [I] | model policy; the manual never prints the return target. JP 4's pinned behaviour places END at `0x05c00020` and expects two records, so skip skips the record's drawing, never the following record |
| Nested call fault | `VS_GUEST_FAULT_GRAPHICS_CALL_NESTED` (27) | [I] | model policy; "prohibited" is a programming prohibition, not a defined hardware fault |
| Empty-stack return fault | `VS_GUEST_FAULT_GRAPHICS_RETURN_EMPTY` (28) | [I] | model policy |
| List bound | the 4,096-word fetched cap remains the sole list bound | [I] | existing model policy; no second bound is introduced |

JP 2 (call) and JP 6 (skip call) both push the call-site + `0x20H` resume address
into the single return slot and jump to the validated `CMDLINK` target. JP 3
(return) and JP 7 (skip return) pop it and resume there, ignoring `CMDLINK`. All
four short-circuit before the draw path, so a call, return or skip record never
draws. A call while the slot is full reports
`VS_GUEST_FAULT_GRAPHICS_CALL_NESTED` (27); a return while the slot is empty
reports `VS_GUEST_FAULT_GRAPHICS_RETURN_EMPTY` (28). Both are append-only fault
kinds pinned here; the 4,096-word fetched cap stays the only bound on how far
the list may run.

## Colour mode and CMDCOLR bank composition

| Fact | Value | Label | Citation |
|------|-------|-------|----------|
| Colour mode | `CMDPMOD` bits 5-3 | [S] | §6.1 "Color mode", p06_36 |
| Mode `100` | 256 colours, colour-bank mode, 8 bits/dot | [S] | §6.1 p06_36 |
| Bank bits | `CMDCOLR` bits 15-8 are the colour bank; "the lower 4 bits should be fixed to 0" | [S] | §6.4 CMD COLR, p06_40 |
| Dot bits | the dot supplies bits 7-0 | [S] | §6.4 p06_40 |
| Table 6.4, 256-colour row | bank `1230H` + dot `CDH` -> `12CDH` | [S] | §6.4 p06_40 |
| Table 6.4, 64-colour row | bank `1230H` + dot `CDH` -> `120DH` | [S] | §6.4 p06_40 |
| 8-bit write | "When it is 8bit / pixel, the lower 8bit is written." | [S] | §6.4 p06_40 |
| Colour calculation | "Since the drawing pixel data is a color bank code, color calculation is not possible." | [S] | §6.1 "Color mode", p06_36 |
| Transparent code | `00H` (8 bits) for modes 2-4 | [S] | §6.1 "Transparent pixel invalid", p06_35 |
| End code | `FFH` (8 bits) for modes 2-4 | [S] | §6.1 "End code invalid", p06_34 |
| ECD | bit 7; "When it is 0, the end code is valid, and when it is 1, the end code is invalid." | [S] | §6.1 p06_34 |
| SPD | "be sure to set SPD = 0 when ECD = 0" | [S] | §6.1 p06_34 |
| End of line | "The horizontal drawing ends when the end code is read twice"; drawing then moves to the next line | [S] | §6.1 p06_34 |
| CC non-zero | a typed refusal, because colour calculation is impossible in bank mode | [I] | derived from the colour-calculation fact |
| `FFH` under `ECD=1` or `SPD!=0` | an ordinary colour, not an end code | [I] | derived from the ECD/SPD rules |

The colour-mode row must be named: the same bank `1230H` and dot `CDH` compose
to `120DH` under the 64-colour row and `12CDH` only under the 256-colour row.
Profile 12 is mode `100` (256 colours), so `12CDH` is the pinned golden vector.
`FFH` is an end code only under `ECD=0` and `SPD=0`, and horizontal drawing ends
at the second end code per line.

## Sprite data, CRAM index and offset

| Fact | Value | Label | Citation |
|------|-------|-------|----------|
| Dot data | `DC10-0`, 11 bits | [S] | §9.1 Sprite data, p09_10 |
| Missing high bits | "the value of the missing high-order bit is considered to be 0" | [S] | §9.1 p09_10 |
| CRAM address | 11 bits, 2,048 entries | [S] | §10.1 Palette format dot color data, p10_10 |
| Sprite offset | `SPCAOS2-0` at `1800E6H`, bits 6-4, added to the high-order 3 bits (bits 10-8), i.e. `offset << 8` | [S] | §10.1 p10_10 |
| Model index | `(word & 0x7FF) + (offset << 8)` modulo 11 bits | [I] | model mapping from the [S] facts |
| Source stride | one 16-bit word per dot: the low 8 bits are the dot, bits 15-13 carry PR/CC per SPCTL type, and bits 12-8 are ignored (bits 12-11 come from `CMDCOLR` in the composed word; bits 10-8 are the missing high-order `DC` bits) | [I] | derived: Table 6.4 shows 8-bit drawing data at mode 4; `DC10-0` plus PR/CC needs 16 bits per dot, and one byte per dot cannot carry PR/CC |
| `CMDCOLR` bits 7-0, including bits 7-4 | refused (must be 0) | [I] | derived: the 8-bit dot supplies composed bits 7-0, so `CMDCOLR` bits 7-0 would collide with the dot; the manual pins only the lower 4 bits to 0 |
| Composed surface word | source PR/CC in bits 15-13, bank bits 12-8 (bits 10-8 are CRAM-relevant; bits 12-11 are carried but unused), dot in bits 7-0 | [I] | derived: the 11-bit CRAM address needs only bank bits 10-8, so bits 12-11 fall outside the index and bits 15-13 can carry the source priority |
| CRAM mode 0/2 | "If the color RAM mode is set to mode 0 or mode 2, the most significant bit of the color RAM address is ignored." | [S] | §10.1 p10_10 |
| Mode-0/2 alias | the repo mirrors CRAM 0-1023 into 1024-2047 at write time, so an `0x7FF` assertion alone is weak | [I] | model policy |

The model index is `(word & 0x7FF) + (offset << 8)` modulo 11 bits. The sprite
offset is added to the index's high-order 3 bits, so it is a shift of 8, not a
plain add to the low bits. Under CRAM mode 0 or 2 the address MSB is ignored;
because the repo mirrors CRAM 0-1023 into 1024-2047 at write time, a decode that
asserts only `0x7FF` would not catch an aliased index.

The source is one 16-bit word per dot: the low 8 bits are the dot, bits 15-13
carry PR/CC per SPCTL type, and bits 12-8 are ignored. Bits 12-11 are taken from
`CMDCOLR` in the composed word, and bits 10-8 are the missing high-order `DC`
bits. The CC field is type-dependent: type 0 reads CC bits 13-11, so its CC
field runs to bit 11, while type 1 reads CC bits 12-11. The composed surface word carries the source PR/CC in bits 15-13 and
the bank in bits 12-8; the CRAM index still reads
`(word & 0x7FF) + (offset << 8)` modulo 11 bits, so the priority carrier does
not change the colour. The `[S]` Table 6.4 bank `1230H` has low byte bits 5-4
set, so it is the hardware example this model refuses under the bits 7-0 rule;
the admitted bank `1200H` (bank `0x12`, dot `0xCD`) reproduces the `12CDH`
composition. The profile-12 `CMDCOLR` admission mask is `0x00FF` (bits 7-0 must
be zero).

## SPCTL types and the PR/CC split

| Fact | Value | Label | Citation |
|------|-------|-------|----------|
| Type 0 | `PR1-0 / CC2-0 / DC10-0` | [S] | §9.1 p09_10 |
| Type 1 | `PR2-0 / CC1-0 / DC10-0` | [S] | §9.1 p09_10 |
| Admitted types | both type 0 and type 1 | [I] | the repo already admits both; the manual does not say 8bpp implies a type |
| Type-0 PR bits | 15-14 | [I] | derived from `PR1-0` after `DC10-0` |
| Type-0 CC bits | 13-11 | [I] | derived |
| Type-1 PR bits | 15-13 | [I] | derived from `PR2-0` |
| Type-1 CC bits | 12-11 | [I] | derived |
| "PR 15-14, CC 13-11" | true only under type 0 | [I] | the contract must name the admitted type |

Both types 0 and 1 are admitted. The PR and CC bit ranges are type-dependent:
type 0 reads PR bits 15-14 and CC bits 13-11, while type 1 reads PR bits 15-13
and CC bits 12-11. The common statement "PR 15-14, CC 13-11" is true only under
type 0.

## Framebuffer depth note

| Fact | Value | Label | Citation |
|------|-------|-------|----------|
| 8-bit framebuffer | a contract note, not a modelled mode | [I] | model policy |
| `TVMR` | pinned `0000` (normal 16-bpp 512x256) | [I] | model policy |

An 8-bit framebuffer is not a modelled display mode. The 8 bits/pixel fact above
describes the sprite colour-bank code width; the published framebuffer remains
16-bpp, and `TVMR` is pinned `0000` (normal 16-bpp 512x256).

## Capability query values

These two tables pin the exact struct values the public queries return for
profile 12, so the code and the contract cannot drift. Every row is model policy
derived from the labelled facts above.

`vs_vdp1_sprite_profile_get` (profile 8 or profile 12):

| Field | Profile 12 value | Label |
|-------|------------------|-------|
| `indexed_mode_available` | 1 | [I] |
| `color_mode` | 4 | [I] |
| `bits_per_pixel` | 8 | [I] |
| `colors` | 256 | [I] |
| `palette_bits` | 8 | [I] |
| `code_bits` | 8 | [I] |
| `transparent_code` | 0 | [I] |
| `end_code` | 0xFF | [I] |
| `cram_entries` | 2048 | [I] |
| `surface_encoding` | `INDEXED_BANK_WORD` | [I] |
| `cram_write_policy` | `LIVE` | [I] |
| `raster_sample_policy` | `TILE_LATCHED_BITMAP_LIVE` | [I] |
| `priority_tie_policy` | `SPRITE_OVER_NBG0` | [I] |
| `priority_min` / `priority_max` / `priority_transparent` | 0 / 7 / 0 | [I] |
| `ecd_available` | 1 | [I] |
| `spd_available` | 0 | [I] |
| `cmdmod_mode0` | 0 | [I] |
| `cmdcolr_palette_bits` | 8 | [I] |
| `cmdcolr_low_bits_zero` | 1 | [I] |
| `unavailable_features` | `MIXED_MODE \| HARDWARE_TIMING` (`8BPP`, `PER_SPRITE_PRIORITY` and `COMMAND_LIST` cleared; `CLIPPING` and `PRIORITY_COMPARATOR` were already clear) | [I] |
| `hardware_timing_qualified` | 0 | [I] |

`vs_vdp1_command_profile_get` (profile 9 or profile 12):

| Field | Profile 12 value | Label |
|-------|------------------|-------|
| `command_list_available` | 1 | [I] |
| `jp_next` / `jp_assign` / `jp_skip_next` / `jp_skip_assign` | 1 / 1 / 1 / 1 | [I] |
| `jp_call` | 1 | [I] |
| `jp_return` | 1 | [I] |
| `cmdctrl_jp_first_bit` / `cmdctrl_jp_last_bit` | 12 / 14 | [I] |
| `cmdlink_vram_divisor` / `cmdlink_alignment` / `cmdlink_max_target` | 8 / `0x20` / `0x7FFE0` | [I] |
| `fetched_word_cap` | 4096 | [I] |
| `command_record_bytes` | 32 | [I] |
| `sptype_type0_available` / `sptype_type1_available` | 1 / 1 | [I] |
| `pr_type0_first_bit` / `pr_type0_last_bit` | 15 / 14 | [I] |
| `pr_type1_first_bit` / `pr_type1_last_bit` | 15 / 13 | [I] |
| `priority_registers` / `priority_fields_per_register` / `priority_bits` | 4 / 2 / 3 | [I] |
| `priority_min` / `priority_max` / `priority_transparent` | 0 / 7 / 0 | [I] |
| `priority_larger_wins` / `priority_tie_sprite` | 1 / 1 | [I] |
| `surface_encoding` / `cram_write_policy` / `raster_sample_policy` | `INDEXED_BANK_WORD` / `LIVE` / `TILE_LATCHED_BITMAP_LIVE` | [I] |
| `bits_per_pixel` | 8 | [I] |
| `cram_entries` | 2048 | [I] |
| `unavailable_features` | `HARDWARE_TIMING` (`8BPP` and `CALL_RETURN` cleared) | [I] |
| `hardware_timing_qualified` | 0 | [I] |

## Model policy summary

- The return slot is one deep, labelled `[I]` from "Nesting by jump call is 1st
  level."
- The return target is the call-site + `0x20H` for JP 2 and JP 6; the manual
  never prints it.
- A nested call reports `VS_GUEST_FAULT_GRAPHICS_CALL_NESTED` (27); an
  empty-stack return reports `VS_GUEST_FAULT_GRAPHICS_RETURN_EMPTY` (28). Both
  are append-only and defined here as model policy.
- The sprite CRAM index is `(word & 0x7FF) + (offset << 8)` modulo 11 bits.
- Both SPCTL types 0 and 1 are admitted, with the PR/CC split named per type.
- The 4,096-word fetched cap remains the sole command-list bound.
- An 8-bit framebuffer is a contract note only; `TVMR` is pinned `0000`.
- A non-zero CC in colour-bank mode is a typed refusal, not a silent mask.
- The source stride is one 16-bit word per dot: the dot is the low 8 bits,
  bits 15-13 carry PR/CC per SPCTL type, and bits 12-8 are ignored (bits 12-11
  come from `CMDCOLR`, bits 10-8 are the missing `DC` bits).
- The composed surface word carries the source PR/CC in bits 15-13; a non-zero
  CC is a typed refusal.
- `CMDCOLR` bits 7-0 are refused, including bits 7-4 that the manual's "lower 4
  bits" wording does not cover; the `[S]` `1230H` example is refused by this
  rule and `1200H` reproduces `12CDH`.

## Profile-12 identity boundary

Profile 12 is an append-only identity built on profile 11 and inherits profile
11 through the shared predicates. It inherits the profile-10 vector-9
address-error routing (`VBR+0x24`). Both capability queries answer for profile
12: the sprite query answers for profiles 8 and 12, and the command query
answers for profiles 9 and 12. Profiles 8, 9, 10 and 11 keep their exact current
answers and refusals; only profile 12 gains the new values above. Profiles 1-11
keep their recorded digests; profiles 1-9 keep their terminal-fault behavior,
while profiles 10, 11 and 12 route the four alignment and range kinds to the
vector-9 handler. Profile 12 is admitted to `--frame` (the usage set is
`5|6|7|9|10|11|12`) and is now selectable through the libretro selector as the
exact option value `12`, with the profile-5 fallback for an unset, unknown or
malformed value; profile 10 stays `--frame`-only and out of the selector.

## Unobserved

| Question | Label |
|----------|-------|
| Hardware timing of any VDP1 breadth path | [U] |
| The hardware return address and stack depth | [U] |
| Hardware nested-call and empty-stack behavior | [U] |
| The 8-bit framebuffer path | [U] |
| SH7095 versus SH7604 differences | [U] |
