# Direct-load graphics profile

Profile 4 (`VS_PROFILE_DIRECT_LOAD_GRAPHICS`), named
`direct-load-vdp1-graphics`, is a synthetic, firmware-free model. Its current
implementation stage is **composition**: copied guest execution, logical
input, byte SMPC INTBACK, canonical VDP2 memory helpers and bounded VDP1
normal RGB drawing, erase/change and raw drawing-buffer reads work.
Bounded composition and completed copied video are implemented. No periodic
profile-3 rendering is performed by profile 4.

`vs_graphics_profile_get` copies typed stage, ordering, register and memory
policies plus the exact bounds below. Drawing and composition are implemented;
audio, retail IPL, firmware/disc boot, interrupts and hardware timing are
unavailable. `vs_video_capability(4)` reports available RGB555 at 320x224. The
metadata and copied output use the same geometry. This remains a source API with no stable ABI.

## Public execution and observation

Creation, reset and destroy follow the common lifecycle. The direct loader
copies 1–65536 bytes (nonempty, even size), with aligned load/entry in canonical
WorkRAM-H `[06000000,060F0000)`, entry containing a complete image instruction.
The top 64 KiB of the 1 MiB RAM is reserved for the stack; initial R15 is
06100000. Fetch/data/public RAM reads share canonical 06000000 and cache-through
26000000 aliases. Load/reset clear execution, input, SMPC, counters and stale
output; load preserves reset generation. No fixture recognition is used.

The copied frame route validates instance/destination/info pointers, then
profile, 143360-byte capacity, then overlap of the first 143360 destination
bytes with the info object. Profile 4 returns NOT_READY until first complete composition; after that
it copies only the most recently published frame. Refusals leave both outputs
untouched. Old profiles retain their existing return precedence.
New graphics metadata/work queries require their pointers first; profiles
1–3 and unknown IDs are unsupported without writing caller storage.

`vs_instance_graphics_work_get` returns last accepted advance CPU attempts and
device units, and lifetime totals since load/reset, as uint64 integers. API
refusals preserve instance, advance result and previous work snapshot. An
accepted zero request records zero last-call work without changing totals.
The appended transaction fields report fetched words/complete records, source
reads, drawing writes, erase/composition pixels and their actual sum. Job stage,
front/drawing surface IDs, command/source addresses and EDSR are copied metadata;
they are observations, never a substitute for literal pixel checks. Initial
front/drawing IDs are 0/1. Composition counts actual completed visible pixels.

Public `read_memory` admits arbitrary bounded byte spans in canonical VDP1 VRAM
`[05C00000,05C80000)` and the current CPU drawing framebuffer
`[05C80000,05CC0000)`. A zero-length span at either endpoint succeeds; invalid
spans preserve caller bytes. These reads do not expose the display surface or
registers and do not publish a completed frame. Guest VRAM byte/word/long reads
and writes and drawing-framebuffer byte/word/long reads require natural CPU
alignment and the entire access in one window. No aliases or framebuffer writes
are admitted. Unsupported reads/directions/windows and misalignment fault on
the CPU instruction, preserving PC/opcode provenance. MMIO remains the separate
aligned-word contract below.
Only actual device units are counted; a checked reservation is not completed
work. Full requested budgets are preflighted against timestamp, CPU-attempt and
device-unit totals before no-image, waiting or sticky-fault handling, using
subtraction rather than potentially overflowing addition.

Each synthetic timestamp services due input, SMPC completion, at most one
runnable CPU attempt, then eligible device work. A CPU fault prevents that
timestamp's device work. Device reads sample live memory after CPU writes.
WAITING requires CPU sleep and no pending input, SMPC or resumable device jobs.
Profiles 1–3 keep their existing sleep/accounting behavior.

## Original diagnostic and evidence

The separate [original diagnostic](../tests/fixtures/vdp1-diagnostic/program.s)
is admitted by the closed offline fixture builder. Its single authoritative
[manifest](../tests/fixtures/vdp1-diagnostic/manifest.json) records source/linker
identities, the existing five GNU tools and recipe, ELF/raw identities, bounds,
local-use authority and Apache-2.0 licensing (see LICENSE and
NOTICE). The fixture target
builds twice and checks actual ELF/endian/map/range, literal/opcode observations
and identity/oracle mutation controls. No download or alternate tool is selected.

The [public consumer](../tests/vdp1_diagnostic_contract.c) copies and executes the
guest under chunks 1, 8, 4096 and 3/1/17/2/31. Independent C literals check markers
56534431/42415345, neutral SMPC F1/02/FF/FF with SR=CC/SF=0, VDP2 word 001F and
TVMD=0 readback. This preserved baseline entry takes exactly 75 synthetic CPU
attempts and zero device units; its output labels drawing as not executed by
that entry. Caller-image mutation,
loader sizes/alignment/ranges, zero/max/over-limit budgets, reset/reload and
untouched NOT_READY frame buffers are checked. The bounded
[runner](../tests/vdp1_diagnostic_contract_runner.py) observes an actual
wrong-marker failure with a dedicated mismatch signal and rejects missing,
malformed or altered vectors and fabricated active status.

[Independent vectors](../tests/fixtures/vdp1-diagnostic/expected-vectors.json)
retain exact surface words, lifecycle inputs, black/transparency, second-end-code,
second-source overlap and composed RGB555 literals, alongside their derivation.
They distinguish bit-15 VDP1 words from bit-15-cleared public pixels. GPROF-03
evidence in Phase 11 was the reproducible source build, public baseline and
retained-vector validation. Phase 12 activates source-built drawing/lifecycle:
the separate entry at 06004230 copies three commands plus END and three original
sources into VDP1 VRAM. Guest framebuffer loads report row-end red/transparent
words, overlapping green/red and opaque black; independent C literals check
those reports and the raw drawing-owner surface. The full erase and manual
change leave the CPU window reading the cleared former front. This is not a
read of the current display surface. The entry now sets up the admitted VDP2
tuple and background, then drains composition to complete public output. The original-game fixture is unchanged.

The current twice-built image is 3488 bytes; exact source/product digests and
bounds remain authoritative in the manifest. All four chunk patterns consume
197538 CPU attempts, 269196 synthetic ticks and 202844 device units: 64 command
words, 20 source reads, 8 drawing writes, 131072 erase pixels and 71680
composition pixels. Calls/ticks are bounded separately
from CPU work. A public variant observes the first next-start fetch with CEF=0,
BEF=1, before END can set CEF again, while the completed frame retains identity1.
The baseline entry continues to check unavailable output without drawing.

| Active vector | Assertion owner observed by the bounded runner |
|---|---|
| Black/transparency, overlap, second end code | Diagnostic `drawing_partition`: independent full row literals and guest reports |
| Idle, incomplete fetch, END without erase/change | Diagnostic `lifecycle_observations`: `idle_incomplete_END` |
| CEF-to-BEF start latch | Diagnostic `lifecycle_observations`: `start_latches` |
| Full front erase, ownership change, chunk/zero invariance | Diagnostic `drawing_partition`: `erase_change`, `work_partitions` |
| Live command/source before/after-read mutations | `graphics_profile_contract`: `live_sampling` |
| Sleep drainage, transition refusals and full erase | `graphics_profile_contract`: `transitions` |
| Reset/reload during fetch/write/erase, CPU fault ordering | `graphics_profile_contract`: `cancellation_and_cpu_fault` |
| Composed RGB black/transparency and row-end output | Diagnostic `composed_literals` |
| Last-good retention, cancellation and live controls | Public engine `composition_retention`, `composition_cancellation`, `composition_latch_live` |
| Numerical composition/transaction/identity limits | Private `composition_numerical_limits`; actual cap completion stays public |
| Reachable record/read exhaustion, full extent and derived bounds | `graphics_profile_contract`: `reachable_limits` |

The runner requires exact successful child records and each active vector's
named owner; literal-file status alone cannot establish execution. Real
wrong-marker and wrong-pixel children must return dedicated mismatch signals.
Missing/malformed/duplicate/altered vectors, false composition/owner/success
claims, missing observations, timeout, output overflow, child exit/crash, launch
failure and reap failure are separately rejected. Phase 13 composed literals
require the diagnostic composed assertion; retention/reset require public engine
assertions, and numerical exhaustion requires the separate overflow child. Diagnostic-source runtime loops
are bounded waits under model policy, not a hardware timing measurement.

Focused headless verification uses `vdp1_diagnostic_baseline` for the preserved
control, `vdp1_diagnostic_drawing` for source-built pixels/lifecycle, and
`vdp1_diagnostic_contract` for both entries, reused public engine predicates and
failure controls. Each real child has a five-second deadline; the combined
contract has a 30-second CTest deadline. Build/CTest
elapsed costs measure verification cost, not emulator throughput or hardware
timing. Existing native automation and qualification stops remain in force.

## Finite model work

All numbers here are reversible model policy, not Saturn timing or capacities.

| Quantity | Exact maximum |
|---|---:|
| Requested ticks per advance | 4096 |
| CPU attempts per timestamp | 1 |
| Device units per timestamp / advance | 1 / 4096 |
| Command records per list, including END | 256 (reported work info derived from the 4,096-word cap; not an independent enforced bound) |
| Fetched command words per list | 4096 |
| Source pixels per sprite | 65536 |
| Source reads per list | 131072 |
| Drawing writes per list | 131072 |
| Erase pixels per transaction | 131072 |
| Composition pixels per transaction | 71680 |
| Total units per transaction | 468992 |
| Drawing/display surface | 512 × 256 |
| Visible copied output | 320 × 224 |

A transaction starts with one accepted list and includes its erase, change
and composition through publication. Category counts persist across advance
calls and cannot be reset between stages to evade the transaction ceiling.
The total is 4096 + 131072 + 131072 + 131072 + 71680. Each fetched command word,
source read, destination write, erase pixel and composition pixel costs one
unit, including work subsequently found invalid. Transparent pixels and
inactive paths cannot bypass traversal or pixel bounds. The public contract
checks real device counters/cursors and sleep drainage.
Completed records cost 16 words, while a partial record retains its fetched
word count. Writes cannot exceed reads; erase cannot exceed 512×256. Exact
65536 pixels cannot be encoded by nonzero width units≤63 and height≤255:
504×130=65520 is admitted and 504×131=66024 is refused. Two 65520-pixel sources
plus 32 pixels reach 131072 reads (and writes if opaque). Transparent sources
reach the read cap independently. These relationships and the category-sum
identity bound total work by 468992; an independent aggregate-overrun guest is
unreachable. The visible crop requires exactly 71680 charged composition units.

## Implemented VDP1 engine admission

The following source-backed controls are admitted. Canonical VDP1 VRAM spans 05C00000..05C7FFFF inclusive;
system registers use base 05D00000. Registers admit aligned 16-bit access only,
rejecting byte/long access and unlisted directions/values before effects.

| Register / offset | Direction | Admitted value or meaning |
|---|---|---|
| TVMR / 00 | Write | 0000: normal 16-bpp 512×256, VBE=0, unused bits zero |
| FBCR / 02 | Write | 0002: manual front erase; 0003: subsequent manual change |
| PTMR / 04 | Write | 0000 idle; 0001 explicit list start |
| EWDR / 06 | Write | 16-bit erase fill |
| EWLR / 08 | Write | X1 bits 14:9 in eight-pixel units, Y1 bits 8:0; bit 15 zero |
| EWRR / 0A | Write | X3 bits 15:9: right inclusive = field × 8 − 1; Y3 bits 8:0 |
| EDSR / 10 | Read | CEF bit 1, BEF bit 0 only |

Rectangles must be nonempty, ordered and within 512×256. Full erase uses
EWDR=0000, EWLR=0000, EWRR=80FF (X3 field 64, Y3=255).
The manual documents [normal mode](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p04_11.htm),
[manual framebuffer controls](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p04_12.htm),
[explicit start](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p04_13.htm),
[erase fields](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p04_14.htm)
and [CEF/BEF](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p08_10.htm).
These archival Sega documents are source evidence, not hardware observations or
content rights grants. They describe field transitions, not our timestamps.

Deterministic reset/load policy initializes both surfaces to transparent 0000,
registers to zero and fixed front/back ownership. This is synthetic policy:
several hardware register reset values are undefined. PTMR=1 accepts one
sequential list into the back surface; END completes drawing, sets CEF and
does not publish or swap. A new accepted start moves old CEF to BEF and clears
CEF. FBCR=2 after END erases the current front using the configured rectangle;
FBCR=3 only after that erase completes swaps the surfaces exactly once and
starts bounded composition. Only its final visible pixel establishes the terminal
changed state and publishes output. The next accepted start resets transaction categories while retaining
lifetime CPU/device totals. Idle PTMR=0 does not draw or cancel a pending job.
Early, duplicate, unsupported or
over-limit requests fault before new publication. Do not invent erase or
composition busy bits: guest waits use finite documented synthetic delays.

Frame bytes and identity publish together after the entire accepted transaction
completes, never on END alone. Private intermediate surfaces/composition are
unobservable as successful new output. A fault retains the last completed
frame and identity; reset/reload discard pending jobs and stale output.
This latch, reset, timestamp, quota and publication policy is model behavior.

The scheduler performs due input, due SMPC, at most one CPU attempt, then at most
one charged device unit per timestamp. CPU faults skip that timestamp's unit.
Fetch latches all 16 live command words before validation; source reads latch
the value for a later destination write. Earlier same-timestamp CPU writes are
visible to a read; writes after a read cannot replace its pending value. Each
row's second end code skips its remaining tail in constant work. Drawing/erase
drain while the CPU sleeps; WAITING requires input, SMPC and device quiescence.
Zero calls perform no unit. Reset/reload discard both surfaces, registers,
status, fault, cursors and counts; load preserves reset generation.

Appended typed faults distinguish command, configuration, range, transition and
limit failures. Invalid controls refuse before register/job/ownership effects.
Already performed fetch/read work remains charged. Asynchronous command/source
faults carry only known command/source addresses and clear CPU PC/opcode/CPU
validity; faults caused by guest stores retain instruction provenance. Faults
are sticky until reset/load. Raw partial drawing memory can remain observable,
but faults cannot create CEF, swap ownership or publish a successful frame.
The compositor consumes the displayed surface and retained
transaction categories, charges real composition pixels, then atomically publishes
bytes and identity, retaining the previous valid frame on a later fault.

Phase 39 appends two profile-9 command-list fault kinds, both mapped to stage
`GRAPHICS` with `pc_valid` 0 and an attempted VRAM address:
`VS_GUEST_FAULT_GRAPHICS_LINK_TARGET` (value 23) for a misaligned or
out-of-range next command address, and
`VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED` (value 24) when a profile-9 FETCH
reaches the 4,096-fetched-word cap. Profiles 1-8 keep
`VS_GUEST_FAULT_GRAPHICS_LIMIT` for their caps; the cap split is gated on
profile 9 and the FETCH job.

### Sequential normal RGB commands

Admit normal sprite CMDCTRL=0000 and END=8000, sequential JP=0, CMDPMOD=0028
(mode 5, ECD=0, SPD=0, other features zero). No link/branch, flip, shrink,
palette, blending or color calculation is admitted. Validate unused command
fields as zero: CMDLINK, CMDCOLR, B/C/D coordinates, CMDGRDA and reserved word;
END has no nonzero payload. Source address = CMDSRCA × 8 in canonical VRAM;
width = CMDSIZE bits 13:8 × 8, height = bits 7:0, unused bits 15:14 zero.
Require nonzero dimensions, the sprite pixel cap, full source span in VRAM,
and nonnegative signed X/Y coordinates whose complete rectangle fits the
512×256 surface. Reject unsupported coordinates rather than silently clipping.
Command tables begin at VRAM offset zero, advance by 32 bytes and include END
inside the record/word limits. `graphics_profile_contract` owns executable admission assertions.

Mode 5 uses 0000 transparency and 8000..FFFF RGB, with 8000 opaque black.
0001..7FFE are prohibited. 7FFF is a transparent pattern end code; its second
occurrence in a horizontal row terminates that row before subsequent pixels.
This differs from CMDCTRL END. See the [command layout](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p06_10.htm),
[end-code rule](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p06_34.htm)
and [RGB mode](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p06_36.htm).
Later commands overwrite earlier sprite pixels on the same surface. Literal
black/transparency, red/green, overlap and row-end controls run in `graphics_profile_contract`.

### Phase 13 composition tuple

Admit SPCTL at 05F800E0 = 0020 (SPCLMD=1, SPTYPE=0, SPCCCS=0, SPCCN=0,
SPWINEN=0); PRISA at 05F800F0 = 0002; PRINA at 05F800F8 = 0001;
CCCTL at 05F800EC = 0000. Other layers and color calculation are inactive.
RGB selects sprite priority register zero; sprite priority 2 is above NBG0
priority 1. Sources: [sprite format](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p09_10.htm),
[priority selection](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p09_20.htm),
[register fields](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p15_30.htm).
Unsupported active tuples fault before publication; disabled output is explicit.
The public contract asserts literal composed pixels, exact final-pixel publication,
frame identity and last-good retention. Neither graphics phase qualifies physical scanout or hardware time.

## Profile 8 indexed surface contract

Profile 8 (`VS_PROFILE_DIRECT_LOAD_SH2_INDEXED = 8`) is provisional and built on
profile 7. Its public drawing surface `[0x05C80000,0x05CC0000)` holds raw 16-bit colour-bank words rather than RGB555. Each word carries the colour bank in bits
15-4 and the 4-bit pattern code in bits 3-0; the bank's PR bits 15-14 and CC bits
13-11 must be zero and the low 4 bits of the bank field are fixed zero, so the
admitted palette is 7 bits (0-127). Composition treats code 0 as transparent and
decodes every other code as
`CRAM[(bank_word >> 4 & 0x7F) * 16 + (bank_word & 0x0F)]` live at each
composition unit. The published video frame is RGB555 with bit 15 clear.
Profiles 1-7 keep RGB555 drawing surfaces and are unchanged.

The pinned values are frozen in
[`34-GATE.md`](../.planning/phases/34-research-gate-profile-8-and-4bpp-indexed-draw/34-GATE.md)
and reported by `vs_vdp1_sprite_profile_get`, including the surface encoding,
palette/code widths, transparent and end codes, CRAM write policy, raster sample
policy and unavailable-feature mask.

### Profile-8 draw contract

CMDPMOD admits only 0x0000/0x0080: mode 0 (16-colour colour bank) with ECD=0
or ECD=1, SPD=0 and every other bit zero. Any other colour mode, SPD=1 or a
nonzero reserved bit faults `GRAPHICS_COMMAND` before a pixel is published.
`CMDCOLR` admits 0x0000-0x07F0 in steps of 0x10: palette bits 10-4 (palettes
0-127) are free, while PR bits 15-14, CC bits 13-11 and bits 3-0 are required
zero, so a reserved bit is refused rather than masked. `CMDSRCA` is 0x20-aligned
and `CMDSIZE` keeps bits 15-14 zero. The source span is `width*height/2` bytes
with one charged source read per pixel: two pixels share a byte, the high nibble
is the left pixel, code 0 is transparent, and end code 0xF is undrawn and ends
a row on its second occurrence unless ECD=1 (ECD=1 draws it as
`CRAM[bank*16+15]`). `EWDR` is pinned to 0x0000. A profile-8 sprite pixel writes
the raw colour-bank word `(CMDCOLR & 0xFFF0) | code` into the drawing surface;
composition decodes code!=0 live through
`CRAM[(word >> 4 & 0x7F) * 16 + (word & 0xF)]` to RGB555 and treats code 0 as
transparent. The trigger-latched tile frame carries an internal bit-15 opacity
marker so an opaque-black cell is distinguishable from a transparent cell; the
compositor masks the marker before publication and it never reaches a published
word. Profiles 1-7 keep their RGB555 draw, surface and tile behavior.

### Profile-8 per-pixel priority

Composition compares the sprite and NBG0 per pixel. A profile-8 sprite pixel is
opaque when its raw 4-bit code is nonzero; NBG0 tile opacity is the internal
bit-15 marker, and the inherited bitmap path is raw-opaque. `PRISA` (sprite
priority) is fixed at 2 by admission and `PRINA` is the NBG0 priority. A zero
3-bit priority is transparent even when its raw opacity holds, so `PRINA=0`
makes an opaque tile effectively transparent. The larger 3-bit priority wins,
an equal priority gives the sprite the tie (VDP2 Table 11.1: Sprite > RBG0 >
NBG0), and a transparent layer falls through. Opaque black is opaque, not
transparent. The compositor's fallback publishes the NBG0 colour only when the
raw marker is set and the NBG0 priority is nonzero, and it masks the internal
bit-15 marker before publication. Profiles 1-7 keep the fixed
sprite-over-background order and their published frames.

`PRINA` admits 0-7 for profile 8: the whole word is compared at the composition
trigger regardless of whether NBG0 is enabled, so a reserved higher nibble such
as `0x0010` passes the register write mask but is refused with
`GRAPHICS_CONFIGURATION` and publishes no frame. The admitted value is latched
at the trigger, so a PRINA write after the trigger cannot change the priority
of the remaining pixels of that frame. `PRISA` stays fixed at 2: an admitted
non-2 value (such as `3`) faults with `GRAPHICS_CONFIGURATION` at the trigger,
while a value with a reserved mask bit (such as `0x000A`) is refused at the
register store as a data fault. The profile-7 tile tuple keeps its exact
`PRINA=1` expectation, and the `vs_vdp2_tile_profile_get`
`priority_under_sprites` field remains the profile-7 default-tuple description;
profile 8 uses the trigger-latched per-pixel comparator instead.

Four literal frames at identical coordinates pin the order with sprite priority
2, an opaque-black NBG0 cell at x=0, a transparent cell at x=2 and sprite codes
1,0,1,1:

| `PRINA` | x=0 | x=1 | x=2 | x=3 | Rule |
|---|---|---|---|---|---|
| 0 | blue | 0x0000 | blue | blue | NBG0 transparent; the transparent sprite code over the opaque tile publishes 0x0000 |
| 1 | blue | red | blue | blue | sprite above NBG0 |
| 2 | blue | red | blue | blue | tie; the sprite wins |
| 3 | 0x0000 | red | blue | green | NBG0 above; opaque black wins at x=0 and the transparent tile falls through at x=2 |

Every published word has bit 15 clear. The same admission covers the inherited
bitmap tuple: `PRINA=0` makes the always-opaque bitmap NBG0 transparent, so the
sprite wins, and `PRINA=7` beats sprite priority 2, so the bitmap pixel wins.
The four rows and the bitmap case are executable in `sprite_profile_contract`.

### Profile-8 clipping

`CMDXA` and `CMDYA` are signed 16-bit coordinates for profile 8. The destination
rectangle is clipped to the 512x256 drawing surface (0..511 x 0..255): only
in-surface pixels are stored, and a negative or over-surface pixel is skipped
without wrapping to another row or writing past the surface. A clipped sprite
still publishes a frame, charges one source read per source pixel, and charges
one drawing write only per stored pixel. The `CMDCOLR`, source-span and
end-code rules are unchanged. Out-of-surface coordinates are admitted rather
than faulted, while profiles 1-7 keep the GRAPHICS_RANGE fault for a rectangle
that is not fully inside the surface; they do not clip.

### Profile-8 call sites

Profile 8 is the one-way public profile `direct-load-sh2-indexed-provisional`,
built on profile 7; it has no separate implementation of the inherited paths.

| Integration point | Disposition |
|---|---|
| `is_sh2_profile` / `is_tile_profile` | both predicates include 8, so profile 8 inherits the profile-7 CPU-state, CRAM-reset, tile, raster and direct-load paths |
| CRAM reset (`vs_instance_reset`) | uses `is_tile_profile`, so profile 8 resets the same colour-RAM state as profile 7 |
| VDP2 register masks | accept the profile-8 tuple and the tile-only offsets through the inherited profile-7 mask |
| composition tuple | admits `SPCTL=0x0000` for profile 8; profiles 1-7 keep `SPCTL=0x0020` |
| trigger latch | uses `is_tile_profile`, so the tile plane is trigger-latched at `FBCR=3` for profile 8 as for profile 7 |
| compositor | decodes the raw colour-bank word through CRAM, compares PRISA/PRINA per pixel and masks the internal tile marker (34-03; comparator landed in 35-01) |
| command admission | admits `CMDPMOD` mode 0 and `CMDCOLR` for profile 8, refusing other modes, SPD=1 and reserved bits (landed in 34-03) |
| read/write loop | decodes 4bpp source pixels for profile 8 with the `width*height/2` span; signed `CMDXA`/`CMDYA` clip to 0..511 x 0..255, storing only in-surface pixels and charging one write per stored pixel (decode landed in 34-03; clipping landed in 35-03) |

Every predicate above returns the same value for profiles 1-7 as before Plan
34-02, so profiles 1-7 paths are unchanged, and the profile-6 and profile-7 name
and machine strings are unchanged. The public API contract rows and the
process-brakes checks were finalized in Plan 34-03.

### Profile 9 command-record and priority contract

Profile 9 is the one-way public profile `direct-load-sh2-command-priority-provisional`
(`VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY = 9`), built on profile 8; it has
no separate implementation of the inherited paths. The command-list control is
implemented in Phase 39 (jump next, jump assign, skip-next and skip-assign;
the next record address is computed at decode; every `CMDLINK` target is
validated before any fetch). Bit 15 (END) is checked before JP, so only exactly
`0x8000` with a zero payload terminates and any END-bit word carrying JP or
payload bits faults `GRAPHICS_COMMAND`; skip-next ignores `CMDLINK`, skip-assign
reads `CMDLINK` only for its validated target, and the remaining record words
are not interpreted. Per-sprite priority is implemented in Phase 40; the
subsection below states the contract.
The 4,096-fetched-word cap is the sole enforced list bound and is model policy;
`command_records` is reported work info derived from that word cap, never an
independent bound. The frozen research gate in
[38-GATE.md](../.planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-GATE.md)
pins the JP and `CMDLINK` facts.

| Integration point | Disposition |
|---|---|
| `is_sh2_profile` / `is_tile_profile` / `is_indexed_profile` | all three predicates include 9, so profile 9 inherits the profile-8 CPU-state, CRAM-reset, tile, raster, indexed-sprite and direct-load paths |
| name / machine chain (`vs_profile_get`) | an exact-equality profile-9 branch precedes the profile-8 branch, publishing `direct-load-sh2-command-priority-provisional` and the profile-9 machine string |
| `vs_vdp1_command_profile_get` | exact-equality profiles 9 and 12 (profile 12 was appended later): required output pointer first, any other profile returns `VS_UNSUPPORTED`, and both refusals preserve caller storage |
| `vs_vdp1_sprite_profile_get` | exact-equality profiles 8 and 12 (profile 12 was appended later); profile 9 is not admitted by the sprite query |

### Profile-9 per-sprite priority

`SPTYPE` is the VDP2 `SPCTL` field at bits 3-0. Profile 9 admits type 0
(`SPCTL` `0x0000`) and type 1 (`SPCTL` `0x0001`) and refuses any other `SPCTL`
value with `GRAPHICS_CONFIGURATION` at the `FBCR=3` trigger. Type 0 carries
`PR1-PR0` in surface-word bits 15-14 and type 1 carries `PR2-PR0` in bits
15-13; a missing high-order bit reads 0. `PR2-PR0` select the eight
`PRISA`-`PRISD` fields frozen in gate row 5:

| `PR2-PR0` | Register | Field bits |
|---|---|---|
| `000` | `PRISA` | 2-0 |
| `001` | `PRISA` | 10-8 |
| `010` | `PRISB` | 2-0 |
| `011` | `PRISB` | 10-8 |
| `100` | `PRISC` | 2-0 |
| `101` | `PRISC` | 10-8 |
| `110` | `PRISD` | 2-0 |
| `111` | `PRISD` | 10-8 |

`PRISA`-`PRISD` are writable with mask `0x0707`, admitting the two 3-bit
fields at bits 2-0 and 10-8; a reserved bit faults at the register store. The
selected field is read live at each composition pixel, while `SPTYPE` is
latched at the `FBCR=3` trigger with the rest of the frame state. The larger
3-bit priority wins, an equal priority gives the sprite the tie, and priority
0 is transparent.

The model does not retain a separate sprite-data word, so profile 9 repurposes
the surface word's high bits as the priority carrier. The surface word remains
`(CMDCOLR & 0xFFF0) | code`, and profile 9 widens `CMDCOLR` admission to
`0x180F`, admitting bits 15-13 and refusing CC bits 12-11 and low bits 3-0.
This is model policy, not a claim that hardware `CMDCOLR` carries priority;
gate row 17 stands and profile 8's `0xF80F` mask is unchanged.

Literal frames use the same coordinates with `SPTYPE` 0 and 1 and different
priority fields. One frame places sprite A (PR index 3) above NBG0 and sprite B
(PR index 1) below it; another ties the sprite to NBG0, and a third shows
priority 0 as transparent.

| `SPTYPE` | PR index | NBG0 `PRINA` | Result | Rule |
|---|---|---|---|---|
| 1 | 3 (`0x6000`) | 2 | sprite above | larger priority wins |
| 1 | 1 (`0x2000`) | 2 | sprite below | NBG0 priority wins |
| 1 | 2 (`0x4000`) | 2 | sprite above | tie gives the sprite |
| 1 | 0 (`0x0000`) | 1 | NBG0 shows | priority 0 is transparent |
| 0 | 3 (`0xE010`) | 1 | sprite above | type 0 reads bits 15-14 (bit 13 ignored) |

The frames are executable in `command_profile_contract`.

The VDP1 breadth contract is pinned in
[docs/vdp1-breadth-profile.md](vdp1-breadth-profile.md): the sprite-to-CRAM index
mapping (`(word & 0x7FF) + (offset << 8)`) and the call/return semantics are
implemented. Profile 12 admits JP 2/3/6/7 with a one-level return slot: the call
stores the call-site + `0x20H` resume and jumps to the validated `CMDLINK`
target, the return pops the resume and ignores `CMDLINK`, and the two appended
fault kinds are `VS_GUEST_FAULT_GRAPHICS_CALL_NESTED` (27) and
`VS_GUEST_FAULT_GRAPHICS_RETURN_EMPTY` (28) with JSON names
`graphics_call_nested` and `graphics_return_empty`. Sprite-vs-sprite priority
remains unmodelled because it is not a hardware field.

### Profile-11 NBG1 dual-plane composition

Profile 11 (`VS_PROFILE_DIRECT_LOAD_SH2_NBG1 = 11`) is built on profile 10 and
adds an NBG1 16-colour cell plane. At the `FBCR=3` trigger the NBG1 plane is
pre-rendered into a fixed third marked buffer from its own PNT base
(`((MPABN1 & 0x3F) + ((MPOFN >> 4) & 7)) * 0x2000`, so map 1 reads `0x2000`),
with independent 11.8 scroll from `SCXIN1`/`SCYIN1` and the 511-dot wrap. The
pre-render reads the NBG1 scroll words, not `SCXIN0`/`SCYIN0`, so the two planes
scroll independently.

Composition picks `Sprite > NBG0 > NBG1`: the larger 3-bit priority wins, an
equal priority keeps the earlier plane, and priority 0 is transparent. The
`PRINA` field split is bits 10-8 for NBG1 and bits 2-0 for NBG0; the two fields
are compared individually and the whole word is never compared. The pick reduces
to the two-layer result when `N1ON` is off or the NBG1 priority is 0, so the
Phase 58 profile-11 frame stays equal to profile 10.

The profile-11 dual-plane admission requires `N1ON=1` with the CYCA0L
`0x0415`/CYCA0U `0xEFFF` tuple and `BGON` `0x0002`/`0x0003`. The admitted
dual-plane `PRINA` word satisfies `(word & ~0x0707U) == 0`; profiles 8/9 keep the
two-layer helper and the whole-word `PRINA > 7` refusal. Two fault kinds are
appended after value 24 without renumbering, both at stage `GRAPHICS`:
`VS_GUEST_FAULT_GRAPHICS_NBG1_MODE` (value 25) for an unsupported NBG1 mode and
`VS_GUEST_FAULT_GRAPHICS_NBG1_CONFLICT` (value 26) for the 16.77M-colour NBG0
display conflict. Both are reported at the composition trigger with the last
good frame retained, and the JSON consumer names them `graphics_nbg1_mode` and
`graphics_nbg1_conflict`. The literal dual-plane frame, the PRINA field split,
the independent scroll and the refusals are executable in
`sprite_profile_contract`; the CPU sweep keeps the third buffer in its big-state
skip list.

## Executable preservation map

Rows name actual headless CTest owners; no old fixture or independent oracle is
replaced. Discovery/preservation remain flagged until the selected tests pass.
Passing observations resolve these software predicates only.

| Preserved observation | Exact executable owner |
|---|---|
| IDs 1/2/3, all status/stop/fault/video/audio ordinals | `profile_contract`: `check_preserved_ordinals_and_metadata` |
| Exact old metadata fields and unavailable routes/audio | `profile_contract`: same assertion; `output_capabilities` |
| Profile-3 video format and geometry; old unavailable video | `output_capabilities`; `direct_load_contract`: `check_profile_metadata` |
| New metadata/work query refusals preserve old caller storage; pointer precedence | `profile_contract`: `check_preserved_ordinals_and_metadata` |
| Copied loader, old ISA admission, stack, aliases, size/entry/alignment/refusal preservation | `direct_load_contract`; `direct_load_assembled`; `profile_contract`: `check_shared_profile` |
| Profile-1 instruction counters remain zero | `profile_contract`: `check_shared_profile`; `execution_contract` |
| Shared two-attempt reservation, input/SCU/master/slave and fault attribution | `shared_machine_contract`; `execution_overflow` |
| Profile-3 input→SMPC→CPU order and issue snapshot | `smpc_contract` (literal and assembled guest, wrong-expectation controls) |
| Profile-3 fault-at-publication order, 1024-attempt cadence, literal crop/identity and split invariance | `vdp2_frame_contract` (existing literal, fault and wrong-pixel controls) |
| Original-game interaction, ending, replay and irregular partitions | `graphics_legacy_game`: unchanged `original_game_contract --fixture` |
| Old pointer/profile/size/overflow precedence and untouched outputs | `direct_load_contract`; `execution_overflow`; `vdp2_frame_contract`; `media_contract`; `persistence_contract` |
| New exact policy/marker, copied guest SMPC/VDP2, zero/max/over-limit and loader boundaries | `graphics_profile_contract` |
| Profile-4 full-request uint64 preflight, exact maxima, sleeping input/SMPC progress | `graphics_work_overflow` |

Shared helper changes require these relevant regressions. Device engine arrival
requires active device-drain/cursor/category/transaction limit observations;
composition arrival requires literal completed frame/identity and fault-retention
observations. Pending engine/composition coverage is not a skipped success.
No broader qualification, dependency, protected asset or new authority follows.


### Composition sampling and disabled subset

An accepted FBCR=3 validates the active tuple before changing either ownership
or the FBCR register. It latches TV display and NBG0 enable into the transaction;
all other admitted controls have one fixed value. Later register stores apply
to the next transaction. The tile plane is trigger-latched at `FBCR=3`: its
pre-render happens at the trigger, so a later VRAM or CRAM store does not change
the composed tile pixels. The inherited bitmap path remains live per composition
unit. Each post-CPU device unit samples one live unread NBG0 word and immutable
displayed-surface word, in visible row-major order. A CPU store at the same
timestamp is visible for that pixel; already composed pixels remain unchanged.
A sleeping CPU permits progress. Calls and copies serialize on a handle; no
thread synchronization is implied. Profile 8 declares the tile plane latched and
the bitmap path live through `vs_vdp1_sprite_profile_get`.

TVMD=0000 disables all display and composes complete black, ignoring inactive
controls and encoded surface words. With TVMD=8000, sprites require SPCTL=0020,
PRISA=0002 and CCCTL=0000. BGON=0000 disables NBG0 only and ignores its inactive
bitmap/priority controls; other active layers remain unsupported. BGON=0101
requires the full existing NBG0 tuple, including PRINA=0001. Every other active
tuple faults. A nonzero displayed sprite word without RGB bit15 faults;
0000 is transparent, while 8000 is opaque black. Priority is resolved before
bit15 is removed. NBG0 RGB555 words retain the existing bit15-mask policy.

Two private output slots retain complete publication independently of device
surfaces. Each charged unit writes one candidate pixel; the 71680th switches
the published slot and increments identity in constant work. Change, completion
and copy perform no hidden render/clear pass. Copy performs only the required
copy of published bytes. Composition, drawing, read, command and erase category
counts remain in the transaction sum until the next accepted start. Exhaustion
or identity overflow faults before publication without wrap. Reset/reload clear
both output slots, availability, cursors, controls and surfaces. Public tests
cover equal complete frames across one/eight/4096/irregular partitions, live
sampling, latch behavior, crop adjacency, overlap, disabled modes, last-good
faults and copy canaries. Private injection covers only unreachable arithmetic
limits. These observations establish synthetic model behavior, not scanout or
hardware timing.

### Separate graphics-play evidence

The [original graphics game](original-graphics-game.md) now exercises profile4
through a distinct source-built guest: procedural VDP1 plus/diamond/pip/bar
commands, guest-owned SMPC edges/rules/ending/replay, and fixed absolute input.
`original_graphics_game` checks literal states/pixels and complete frame/identity
equality across regular/irregular calls; `original_graphics_game_contract` binds
strict admission and measured work to that observation, checks real failure
controls and retains copied initial/win/replay frames. The separate diagnostic
continues to own opaque-black, row-end and overlap vectors absent from gameplay.
Legacy `graphics_legacy_game` remains unchanged. These are local headless software
observations; installed/background-native acceptance remains Phase14.
