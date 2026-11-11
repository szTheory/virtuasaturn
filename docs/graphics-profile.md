# Direct-load graphics profile

Profile 4 (`VS_PROFILE_DIRECT_LOAD_GRAPHICS`), named
`direct-load-vdp1-graphics`, is a synthetic, firmware-free model. Its current
implementation stage is **baseline only**: copied guest execution, logical
input, byte SMPC INTBACK and the canonical VDP2 memory helpers work. VDP1 VRAM,
registers, drawing, erase/change and composition execution arrive in Phases
12–13. VDP1 guest accesses currently fault as data-range faults. No periodic
profile-3 rendering is performed by profile 4.

`vs_graphics_profile_get` copies typed stage, ordering, register and memory
policies plus the exact bounds below. Drawing/composition flags are false;
audio, retail IPL, firmware/disc boot, interrupts and hardware timing are
unavailable. `vs_video_capability(4)` is unavailable/NONE/zero geometry. The
metadata's eventual RGB555 format and dimensions describe the admitted future
layout, not available output. This remains a source API with no stable ABI.

## Current public baseline

Creation, reset and destroy follow the common lifecycle. The direct loader
copies 1–65536 bytes (nonempty, even size), with aligned load/entry in canonical
WorkRAM-H `[06000000,060F0000)`, entry containing a complete image instruction.
The top 64 KiB of the 1 MiB RAM is reserved for the stack; initial R15 is
06100000. Fetch/data/public RAM reads share canonical 06000000 and cache-through
26000000 aliases. Load/reset clear execution, input, SMPC, counters and stale
output; load preserves reset generation. No fixture recognition is used.

The copied frame route validates instance/destination/info pointers, then
profile, 143360-byte capacity, then overlap of the first 143360 destination
bytes with the info object. Profile 4 then returns NOT_READY. Both outputs
remain untouched. Old profiles retain their existing return precedence.
New graphics metadata/work queries require their pointers first; profiles
1–3 and unknown IDs are unsupported without writing caller storage.

`vs_instance_graphics_work_get` returns last accepted advance CPU attempts and
device units, and lifetime totals since load/reset, as uint64 integers. API
refusals preserve instance, advance result and previous work snapshot. An
accepted zero request records zero last-call work without changing totals.
Device work stays zero in this stage; a checked reservation is not completed
work. Full requested budgets are preflighted against timestamp, CPU-attempt and
device-unit totals before no-image, waiting or sticky-fault handling, using
subtraction rather than potentially overflowing addition.

Each synthetic timestamp services due input, SMPC completion, at most one
runnable CPU attempt, then eligible device work. A CPU fault prevents that
timestamp's device work. Device reads will sample live memory after CPU writes.
WAITING requires CPU sleep and no pending input/SMPC; Phase 12 adds actual
resumable device jobs to this predicate. No fake job exists in the baseline.
Profiles 1–3 keep their existing sleep/accounting behavior.

## Original diagnostic and evidence

The separate [original diagnostic](../tests/fixtures/vdp1-diagnostic/program.s)
is admitted by the closed offline fixture builder. Its single authoritative
[manifest](../tests/fixtures/vdp1-diagnostic/manifest.json) records source/linker
identities, the existing five GNU tools and recipe, ELF/raw identities, bounds,
local-use authority and undecided public redistribution. The fixture target
builds twice and checks actual ELF/endian/map/range, literal/opcode observations
and identity/oracle mutation controls. No download or alternate tool is selected.

The [public consumer](../tests/vdp1_diagnostic_contract.c) copies and executes the
guest under chunks 1, 8, 4096 and 3/1/17/2/31. Independent C literals check markers
56534431/42415345, neutral SMPC F1/02/FF/FF with SR=CC/SF=0, VDP2 word 001F and
TVMD=0 readback. Source-reviewed execution takes exactly 75 synthetic CPU
attempts; no device work or displayed frame is claimed. Caller-image mutation,
loader sizes/alignment/ranges, zero/max/over-limit budgets, reset/reload and
untouched NOT_READY frame buffers are checked. The bounded
[runner](../tests/vdp1_diagnostic_contract_runner.py) observes an actual
wrong-marker failure with a dedicated mismatch signal and rejects missing,
malformed or altered vectors and fabricated active status.

[Independent vectors](../tests/fixtures/vdp1-diagnostic/expected-vectors.json)
retain exact surface words, lifecycle inputs, black/transparency, second-end-code,
second-source overlap and composed RGB555 literals, alongside their derivation.
They distinguish bit-15 VDP1 words from bit-15-cleared public pixels. GPROF-03
evidence is the reproducible source build, public baseline and retained-vector
validation. Drawing/lifecycle execution remains **pending Phase 12**;
composition/publication remains **pending Phase 13**. Pending checks contribute
no passing drawing/composition coverage. The original-game fixture is unchanged.

Focused headless verification uses `vdp1_diagnostic_baseline` for early feedback
and `vdp1_diagnostic_contract` for baseline/control/vector validation. Build/CTest
elapsed costs measure verification cost, not emulator throughput or hardware
timing. Existing native automation and qualification stops remain in force.

## Finite model work

All numbers here are reversible model policy, not Saturn timing or capacities.

| Quantity | Exact maximum |
|---|---:|
| Requested ticks per advance | 4096 |
| CPU attempts per timestamp | 1 |
| Device units per timestamp / advance | 1 / 4096 |
| Command records per list, including END | 256 |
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
inactive paths cannot bypass traversal or pixel bounds. Phase 12 must validate
real device counters/cursors and sleep drainage; these quota declarations do
not establish that an absent engine meets them.

## Subsequent engine admission (execution pending)

The following source-backed controls constrain Phase 12; they are not currently
admitted guest accesses. Canonical VDP1 VRAM spans 05C00000..05C7FFFF inclusive;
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
FBCR=3 only after that erase completes swaps the surfaces and starts composed
publication. Idle PTMR=0 does not draw. Early, duplicate, unsupported or
over-limit requests fault before new publication. Do not invent erase or
composition busy bits: guest waits use finite documented synthetic delays.

Frame bytes and identity publish together after the entire accepted transaction
completes, never on END alone. Private intermediate surfaces/composition are
unobservable as successful new output. A fault retains the last completed
frame and identity; reset/reload discard pending jobs and stale output.
This latch, reset, timestamp, quota and publication policy is model behavior.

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
inside the record/word limits. Phase 12 owns executable admission assertions.

Mode 5 uses 0000 transparency and 8000..FFFF RGB, with 8000 opaque black.
0001..7FFE are prohibited. 7FFF is a transparent pattern end code; its second
occurrence in a horizontal row terminates that row before subsequent pixels.
This differs from CMDCTRL END. See the [command layout](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p06_10.htm),
[end-code rule](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p06_34.htm)
and [RGB mode](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p06_36.htm).
Later commands overwrite earlier sprite pixels on the same surface. Literal
black/transparency, red/green, overlap and row-end controls activate in Phase 12.

### Phase 13 composition tuple

Admit SPCTL at 05F800E0 = 0020 (SPCLMD=1, SPTYPE=0, SPCCCS=0, SPCCN=0,
SPWINEN=0); PRISA at 05F800F0 = 0002; PRINA at 05F800F8 = 0001;
CCCTL at 05F800EC = 0000. Other layers and color calculation are inactive.
RGB selects sprite priority register zero; sprite priority 2 is above NBG0
priority 1. Sources: [sprite format](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p09_10.htm),
[priority selection](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p09_20.htm),
[register fields](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p15_30.htm).
Unsupported active tuples fault before publication; disabled output is explicit.
Phase 13 must assert literal composed pixels and frame identity before claiming
composition. Neither graphics phase qualifies physical scanout or hardware time.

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
