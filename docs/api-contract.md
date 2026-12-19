# Native API contract

This document separates the source API implemented by the current library from
the requirements for future time, input, media, output, and persistence APIs.
The future rows are design constraints; they are not declarations or shipped
behavior.

## Implemented declarations

The exact public declarations are in [`include/virtuasaturn/core.h`](../include/virtuasaturn/core.h):

The execution rows in this table describe the legacy direct profile, except
where a row explicitly names another profile. The shared and direct-load
profiles' additional operations and accounting follow below; create/reset,
query and destroy support all profiles.

| Declaration | Status | Contract |
|---|---|---|
| `vs_instance_create` | Implemented | Creates one independent opaque lifecycle handle for `VS_PROFILE_DIRECT_DIAGNOSTIC`, `VS_PROFILE_SHARED_DIAGNOSTIC`, `VS_PROFILE_DIRECT_LOAD`, `VS_PROFILE_DIRECT_LOAD_GRAPHICS`, `VS_PROFILE_DIRECT_LOAD_AUDIO`, the provisional `VS_PROFILE_DIRECT_LOAD_SH2` (profile 6, see [Profile 6](#profile-6-provisional)), `VS_PROFILE_DIRECT_LOAD_SH2_TILE` (profile 7), `VS_PROFILE_DIRECT_LOAD_SH2_INDEXED` (profile 8), `VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY` (profile 9), or `VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR` (profile 10), or `VS_PROFILE_DIRECT_LOAD_SH2_NBG1` (profile 11), or `VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH` (profile 12). `out_instance` must be writable and initially `NULL`. A null output pointer or occupied slot returns `VS_INVALID_ARGUMENT`; an unknown profile returns `VS_UNSUPPORTED`; allocation failure returns `VS_OUT_OF_MEMORY`. Every refusal leaves the output slot unchanged. Success publishes the handle only after initialization. |
| `vs_instance_reset` | Implemented | A live handle clears the active profile's memory, registers, PC, loaded-image state, wait/fault/delay state and execution counters, then increments `reset_generation`. Profiles 3-5 reset with SR zero; profiles 6-12 reset with SR = 0x000000F0 (I=15, S=0, T=0), see [Profile 6 CPU model defaults](#profile-6-cpu-model-defaults). A null handle returns `VS_INVALID_ARGUMENT` and changes nothing. The unsigned generation counter wraps modulo 2^64; it is lifecycle metadata, not guest time. |
| `vs_instance_get_state` | Implemented | Copies lifecycle metadata to caller-owned writable storage. A null handle or output pointer returns `VS_INVALID_ARGUMENT`; the output is unchanged on refusal. |
| `vs_instance_get_cpu_state` | Implemented | Available on profiles 6-12 (profiles 1–5 unsupported): copies R0–R15, PC, PR, SR, GBR, VBR, MACH, MACL and the modeled pending delay flag/target for the master SH-2. Null arguments return `VS_INVALID_ARGUMENT` before profile admission; profiles 1–5 return `VS_UNSUPPORTED`. Refusal preserves the output; success advances no time and changes no machine state. Interrupt-inhibit and interrupt-wait bookkeeping remain private. |
| `vs_instance_fault_history_get` | Implemented | Copies the bounded typed-fault ring into caller storage. Every profile owns the ring; no allocation or pointer is returned. `count` is 0–`VS_FAULT_EVENT_RING_CAPACITY` (8), oldest overwritten when full. Each event carries `tick`, `kind`, a kind-derived `stage`, `pc` with `pc_valid`, and `address` with `address_valid`; a clear validity flag means the numeric field is not meaningful. The whole copy, including the unused event tail, is zeroed, and a null instance or output returns `VS_INVALID_ARGUMENT` and preserves the caller storage. See [Typed fault history](#typed-fault-history-phase-32). |
| `vs_instance_load` | Implemented | Copies a nonempty, even-sized image of at most 4096 bytes into the 4096-byte diagnostic memory window. The caller keeps `bytes` readable for the call only; the core retains no caller pointer. The load address and entry must be even, and the entry must cover a full instruction inside the image. All bounds are checked before mutation. Success clears memory/registers/time/fault/wait, copies the image and starts at the entry while preserving `reset_generation`. Invalid arguments leave the prior runnable machine unchanged; an image over the named capacity returns `VS_LIMIT_EXCEEDED`. |
| `vs_instance_load_direct` | Implemented | Available for direct-load profiles 3-12. Copies a nonempty, even-sized image of at most 65,536 bytes into canonical WorkRAM-H below the reserved stack. The entry must be even and contain a complete instruction in the image. Pointer checks precede profile admission, then size-cap refusal, image-span validation and entry validation. Refusals preserve the complete current machine, including a pending delay slot. Success clears the profile's 1 MiB RAM and execution state, copies caller bytes, sets PC to the entry and R15 to `0x06100000`; R0–R14, GBR, VBR, MACH, MACL, PR and delay state start at zero, SR starts at zero on profiles 3-5 while profiles 6-12 start with SR = 0x000000F0 (I=15, S=0, T=0), as described in [Profile 6 CPU model defaults](#profile-6-cpu-model-defaults), and `reset_generation` is preserved. |
| `vs_instance_read_memory` | Implemented | Copies a valid byte range from private profile memory. A null destination is allowed only for a valid zero-length read. Address/range and pointer errors return `VS_INVALID_ARGUMENT`; invalid requests write no caller bytes and change no machine state. Reads are byte-exact; guest longwords use big-endian layout. Direct-load zero-length reads accept a null destination at any mapped byte or the exact window endpoint. On profile 5 it also serves sound RAM and the guest view of the SCSP registers at any alignment and without the init gate; see [Profile 5 SCSP slot engine](#profile-5-scsp-slot-engine-phase-16). |
| `vs_instance_advance` | Implemented | Accepts at most 4096 synthetic dispatch attempts per call. Every attempted instruction, including a delay-slot instruction, fault, or `SLEEP`, consumes one tick; these are not SH-2 cycles or Saturn timing. Full-request tick and applicable instruction-counter overflow are checked before machine or result mutation and return `VS_OVERFLOW`; oversized budgets return `VS_LIMIT_EXCEEDED`. Other preflight refusals return a `vs_status` and preserve the result. A valid request returns exact requested/consumed/total ticks and an applicable profile stop reason: budget exhausted, no image, waiting for interrupt, or guest fault. Zero budget is a valid no-op; positive work without an image reports `NO_IMAGE` with zero consumption. Waiting and fault stops are sticky and consume zero on later calls. Guest faults return `VS_OK` with typed cause and explicit PC/opcode/address validity flags; earlier committed instructions remain observable. Profile 5 also returns `VS_NOT_READY` before any mutation when the audio FIFO could overflow; see [Profile 5 audio stream seam](#profile-5-audio-stream-seam-phase-15). From Phase 16, profile 5 reports waiting for interrupt only once no SCSP slot is PLAYING; see [Profile 5 SCSP slot engine](#profile-5-scsp-slot-engine-phase-16). From Phase 25, a profile-6 accepted interrupt consumes one synthetic tick without attempting an instruction (zero instructions on the accepted tick); see [Profile 6 interrupt acceptance (Phase 25)](#profile-6-interrupt-acceptance-phase-25). From Phase 26, a profile-6 sleeping CPU advances the synthetic raster and wakes at the next eligible source, while only a terminal wait stops as `WAITING_FOR_INTERRUPT`; see [Profile 6 SLEEP wake and terminal policy (Phase 26)](#profile-6-sleep-wake-and-terminal-policy-phase-26). |
| `vs_instance_destroy` | Implemented | Requires a writable slot containing either `NULL` or a live handle owned by the caller. A null slot is invalid; a null handle is an idempotent success; a live handle is freed and its slot set to `NULL`. It cannot detect a forged, dangling, aliased, or concurrently used handle. |
| `vs_profile_get` | Implemented | Copies the requested named diagnostic profile fields. Text pointers refer to immutable static strings borrowed for the process lifetime. A null output returns `VS_INVALID_ARGUMENT`; an unknown profile returns `VS_UNSUPPORTED`; refusals preserve caller storage. |
| `vs_video_capability` | Implemented | On direct-load profiles 3-12 report `available=1`, `VS_VIDEO_FORMAT_RGB555_BE`, 320×224. Profiles 1/2 retain unavailable video: `available=0`, `VS_VIDEO_FORMAT_NONE`, zero dimensions (unknown/inapplicable metadata). Null output precedes unknown-profile refusal; refusals preserve the descriptor. |
| `vs_instance_copy_video_frame` | Implemented | Copies the latest completed frame of direct-load profiles 3-12 and its metadata into disjoint caller storage. Profiles 4-12 validate pointers/capacity/overlap then return NOT_READY until a complete composition is published after reset or load. The exact format, validation order, timing and lifecycle contract follows under Guest-configured raw frames. |
| `vs_vdp1_sprite_profile_get` | Implemented | Profiles 8 and 12: copies the pinned indexed-sprite contract. The output pointer is required first (`VS_INVALID_ARGUMENT` when null), then any profile other than 8 or 12 returns `VS_UNSUPPORTED`; both refusals preserve caller storage. Profile 8 reports 4bpp/16-colour mode 0, a 7-bit palette and 4-bit code, transparent code 0, end code 0x0F, the 2048-entry CRAM, the raw colour-bank-word surface encoding, live CRAM decode, the tile-latched/bitmap-live raster sample point, the sprite-over-NBG0 priority tie, ECD available, SPD unavailable, the per-pixel priority comparator available (`PRINA` admits 0-7 and `PRISA` is fixed at 2), and an unavailable-feature mask; clipping is available for profile 8, where signed `CMDXA`/`CMDYA` clip to 0..511 x 0..255 while profiles 1-7 keep the `GRAPHICS_RANGE` fault. Profile 12 reports 8bpp/256-colour mode 4, an 8-bit palette and 8-bit code, transparent code 0, end code 0xFF, `cmdmod_mode0` 0 and `cmdcolr_palette_bits` 8, and an unavailable-feature mask that clears `VS_VDP1_SPRITE_UNAVAILABLE_8BPP`, `VS_VDP1_SPRITE_UNAVAILABLE_PER_SPRITE_PRIORITY` and `VS_VDP1_SPRITE_UNAVAILABLE_COMMAND_LIST` while keeping mixed mode and hardware timing unavailable. The drawing surface holds raw bank words while the published video is RGB555 320x224; hardware timing is unavailable. See [Profile 8 indexed surface contract](graphics-profile.md#profile-8-indexed-surface-contract). |
| `vs_vdp1_command_profile_get` | Implemented | Profiles 9 and 12: copies the pinned command-record and per-sprite priority contract. The output pointer is required first (`VS_INVALID_ARGUMENT` when null), then any profile other than 9 or 12 returns `VS_UNSUPPORTED`; both refusals preserve caller storage. Profile 9 reports the command-record control (JP next/assign/skip-next/skip-assign; call/return deferred), JP bits 14-12, CMDLINK = VRAM address/8 on a `0x20` boundary with a `0x7FFE0` maximum target, the 4,096-word fetched cap, SPTYPE types 0/1 with PR bits 15-14 and 15-13, PRISA-PRISD with two 3-bit fields, the larger-wins/tie-to-sprite/priority-0-transparent rule, the inherited indexed surface, and an unavailable-feature mask. The command-list control is implemented in Phase 39 (jump next/assign/skip-next/skip-assign, the next address computed at decode, and every `CMDLINK` target validated before any fetch; END bit 15 is checked before JP, so only exactly `0x8000` with a zero payload terminates; skip-next ignores `CMDLINK`, skip-assign reads `CMDLINK` only for its validated target, and the remaining record words are not interpreted); per-sprite priority is implemented in Phase 40, with SPTYPE types 0/1 reading PR bits 15-14 and 15-13 to select the PRISA-PRISD fields and comparing them per pixel against NBG0. Profile 12 reports `jp_call=1`, `jp_return=1`, `bits_per_pixel=8` and clears `VS_VDP1_COMMAND_UNAVAILABLE_CALL_RETURN` and `VS_VDP1_COMMAND_UNAVAILABLE_8BPP`, leaving only hardware timing unavailable. Profile 12 admits JP 2/3/6/7 with a one-level return slot: a call stores the call-site + `0x20H` resume and jumps to the validated `CMDLINK` target, and a return pops the resume and ignores `CMDLINK`. The two appended fault kinds are `VS_GUEST_FAULT_GRAPHICS_LINK_TARGET` (value 23) and `VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED` (value 24), both at stage GRAPHICS with `pc_valid` 0 and an attempted address. Profile 12 appends two more: `VS_GUEST_FAULT_GRAPHICS_CALL_NESTED` (value 27) for a call while the return slot is full and `VS_GUEST_FAULT_GRAPHICS_RETURN_EMPTY` (value 28) for a return while it is empty, both at stage GRAPHICS with `pc_valid` 0. See [Profile 9 command-record and priority contract](graphics-profile.md#profile-9-command-record-and-priority-contract). |
| `vs_audio_capability` | Implemented | Profile 5 reports `available=1`, `VS_AUDIO_FORMAT_S16`, 2 channels and cadence 512/1 (synthetic ticks per frame, not hardware timing). Profiles 1-4 keep unavailable raw audio: `available=0`, format `VS_AUDIO_FORMAT_NONE`, channel count and cadence numerator/denominator zero. These zeros mean unknown or inapplicable metadata; no silence, samples, or timing are produced. Refusals preserve the descriptor. |
| `vs_audio_profile_get` | Implemented | Profile 5 only: copies the synthetic stream policy and unavailable-feature mask. A null output precedes the profile check; every other profile returns `VS_UNSUPPORTED`; refusals preserve the output. See [Profile 5 audio stream seam](#profile-5-audio-stream-seam-phase-15). |
| `vs_instance_audio_read` | Implemented | Profile 5 consuming, all-or-nothing drain of interleaved S16 frames with a fixed refusal order; refusals preserve the FIFO, machine and both outputs. See [Profile 5 audio stream seam](#profile-5-audio-stream-seam-phase-15); frames carry the slot mix from Phase 16 ([Profile 5 SCSP slot engine](#profile-5-scsp-slot-engine-phase-16)). |

The implemented status values are `VS_OK`, `VS_INVALID_ARGUMENT`,
`VS_UNSUPPORTED`, `VS_OUT_OF_MEMORY`, `VS_LIMIT_EXCEEDED`, `VS_OVERFLOW`, and
`VS_NOT_READY` (appended without renumbering earlier statuses).
Querying profile or output capabilities takes no instance, advances no guest
time, and changes no lifecycle state. It does not allocate or call host
services.

Callers own successful handles, must pass live handles and valid writable
storage, and must serialize operations on each handle. The API is a source-level
interface with no stable ABI promise. It is not a security boundary or a
sandbox for hostile in-process code. The host owns clocks, files and media
parsing, physical input mapping, presentation devices, and durable writes. The
core does not invoke these host services during its implemented operations.

The legacy direct-diagnostic executable subset is limited to `MOV #imm,Rn`, `MOV Rm,Rn`,
`ADD #imm,Rn`, `MOV.L Rm,@Rn`, `MOV.L @Rm,Rn`, `NOP`, and `SLEEP`. Immediate
arithmetic sign-extends 8-bit values and wraps in unsigned 32-bit registers.
Instruction fetch and longword memory transfers are big-endian; invalid
alignment/range and unknown opcodes publish a sticky guest fault without
partially committing that instruction. `SLEEP` advances its PC and enters a
sticky waiting-for-interrupt stop because this profile has no interrupt source.
The current deterministic order is: validate the complete API request, make
one master instruction-dispatch attempt, charge its synthetic tick, commit its
effects or publish its fault, then evaluate the stop. Its memory map, tick
interpretation, fixture and admitted instruction subset remain unchanged.

## Direct-load graphics baseline

`VS_PROFILE_DIRECT_LOAD_GRAPHICS` (4), named `direct-load-vdp1-graphics`,
shares the canonical direct loader, RAM/aliases, CPU, SMPC and VDP2 memory
helpers. `vs_graphics_profile_get` reports baseline stage, exact finite model
limits and typed synthetic policies. `vs_instance_graphics_work_get` copies
last accepted advance and lifetime-since-load/reset CPU/device work. Both new
queries require output pointers first and refuse old profiles atomically.
Video is unavailable/NONE/zero geometry, device work is zero, and the frame
copy route returns NOT_READY after normal validation. Profile 3 retains its
1024-attempt publication; profile 4 never uses that timer. Its WAITING boundary
includes pending input and SMPC work, with full-request timestamp/CPU/device
overflow preflight before guest stops. See the authoritative [graphics
contract](graphics-profile.md) for exact quotas, refusal postconditions,
source-backed future lifecycle and executable preservation map. VDP1 drawing
and composition execution are pending Phases 12–13.

## Direct-load SH-2 tracer profile

`VS_PROFILE_DIRECT_LOAD` (3), named `direct-load-sh2-tracer`, is a distinct
software profile for an original bounded image injected into WorkRAM-H. Its
metadata names a master SH-2 instruction subset, says board revision, area and
NTSC/PAL timing are unqualified, and reports IPL, firmware, disc boot, media,
peripherals and audio as unavailable; its raw video capability is described below. This is direct diagnostic
injection; it does not claim normal Saturn boot, gameplay, hardware timing,
cache behavior, or general compatibility.

The modeled bus exposes one private 1 MiB backing through two selected
half-open software windows:

| Window | Guest fetch/load/store | Public byte read |
|---|---|---|
| Canonical `[0x06000000, 0x06100000)` | Yes | Yes |
| Cache-through `[0x26000000, 0x26100000)` | Yes | Yes |

These windows alias the same bytes. The profile does not implement the larger
32 MiB address windows, cache timing, or cache coherence. A complete fetch or
guest data access must fit one modeled window; accesses do not wrap or bridge
the endpoint. Byte accesses accept any address; word and longword accesses
require 2-byte and 4-byte alignment respectively. Guest words and longwords
are big-endian. Byte and word loads sign-extend to 32 bits; stores keep the
low 8 or 16 bits.

Public reads copy bytes from either alias and require the entire nonempty span
to fit one window. A zero-length read accepts a null destination at any mapped
byte or exactly at a window endpoint; an address outside both windows is
invalid. Any refused nonempty read leaves the complete destination unchanged.

`vs_instance_load_direct(instance, bytes, size, load_address, entry_address)`
accepts a 1..65,536-byte even-sized image whose load address is even and whose
complete span lies in canonical RAM below stack base `0x060f0000`. The span may
end exactly at stack base. The entry must be even and have a full two-byte
instruction inside that image; an entry at image end is invalid. Loading via
the cache-through alias is refused. A null instance or image pointer returns
`VS_INVALID_ARGUMENT`; a wrong profile returns `VS_UNSUPPORTED`; a size above
the image cap returns `VS_LIMIT_EXCEEDED`; malformed image and entry bounds
return `VS_INVALID_ARGUMENT` in the validation order stated in the declaration
table. No refusal changes RAM, CPU state, counters, pending branch state, or
caller bytes.

On successful load, all 1 MiB of modeled RAM is cleared before copying the
image. R0–R14, PR, T, pending delay state, waiting/fault state and both
execution counters are cleared; R15 is set to `0x06100000`, and PC to the
requested entry. `reset_generation` is preserved. Reset clears RAM and these
execution fields, drops the image, and increments `reset_generation`. The CPU
registers remain private and are not exposed through the public API. The
caller may reuse or free the image bytes after the call.

The admitted generic decoder supports these selected forms through the same
private CPU state and public loader/advance/read boundary used by the other
profiles:

- `MOV #imm8,Rn`, `MOV Rm,Rn`, `ADD #imm8,Rn`, and `ADD Rm,Rn`;
- register-indirect `MOV.B`, `MOV.W` and `MOV.L` loads and stores;
- PC-relative `MOV.W` and `MOV.L` literal loads;
- `CMP/EQ Rm,Rn`, signed `CMP/GE Rm,Rn`, `BT`, `BF`, `BRA`, `BSR`,
  `JSR @Rn`, `RTS`, `NOP`, and `SLEEP`.
- Profile 3 also admits exact `TST #imm8,R0` (`C800 | imm8`): zero-extend
  the immediate, set T iff its intersection with R0 is zero, and preserve R0.
  This game-required form follows Renesas §6.1.70 and §4.2; profiles 1/2
  remain unchanged, with literal opcode/operand checks in `execution_contract`.

Arithmetic uses unsigned 32-bit wraparound. `CMP/GE Rm,Rn` sets T exactly when
signed `Rn >= Rm`; the comparison implementation maps signed ordering to
unsigned ordering without signed overflow. The [Renesas SH-1/SH-2/SH-DSP
Software Manual, Rev. 5.00, §6.1.16](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054706)
defines the comparison operand order. Access sizes, alignment and big-endian
layout follow the manual's §§3.2, 4.1 and 6.1.33–34; the [Sega SCU User's
Manual, §1.2 and Figures 1.3/1.5](https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf)
identifies WorkRAM-H as 1 MiB in the larger cached and cache-through windows.
The two-window 1 MiB model and 64 KiB image/stack limits are this profile's
selected policy.

`BRA`/`BSR` target `P + 4 + sign_extend(disp12) * 2`; `BSR` writes `P + 4` to
PR. `JSR @Rn` captures its target and writes `P + 4` to PR before executing its
slot; `RTS` captures PR as its target. Each delayed branch sets PC to `P + 2`
and leaves one pending slot for the next instruction-dispatch attempt. The slot
executes once; after success, PC becomes the latched target. Pending state
survives calls that end between branch and slot. Immediate `BT`/`BF` use T and
target `P + 4 + sign_extend(disp8) * 2` without a delay slot.

A branch/control instruction in a pending slot reports the appended
`VS_GUEST_FAULT_ILLEGAL_DELAY_SLOT`. PC-relative `MOV.W`/`MOV.L` and `SLEEP`
in a slot report `VS_GUEST_FAULT_UNSUPPORTED_INSTRUCTION`: the profile makes no
claim about the special PC-relative slot rules and excludes sleeping from a
pending slot. `BT/S`, `BF/S`, `BRAF`, `BSRF`, `JMP @Rn` and `RTE` are also typed
unsupported forms. Other unrecognized words retain
`VS_GUEST_FAULT_UNKNOWN_OPCODE`; that result does not assert that every unknown
word is architecturally illegal. A fetch, alignment, range, unsupported, or
illegal-slot fault commits no effect from that failing instruction. A faulting
slot retains the previously completed branch/link effects and pending target;
completed earlier instructions remain observable. The profile has no
interrupt-resume or hardware exception model.

One requested tick authorizes at most one master instruction-dispatch attempt.
The attempt counter includes the branch, its slot, a faulting instruction and
`SLEEP` separately; the loop in the assembled tracer is only a finite software
path. A successful `SLEEP` advances PC once and enters a sticky waiting state;
later calls consume zero until load or reset. Positive advancement before load
returns `NO_IMAGE`; zero budget returns budget exhausted. Requests above 4096
return `VS_LIMIT_EXCEEDED` without changing the result. Before execution or
terminal-stop inspection, the core checks the entire requested tick total and
instruction total for uint64 overflow. `VS_OVERFLOW` preserves the entire
machine and caller result even when the instance has no image, is waiting,
faulted, or has a pending slot. The instruction counter counts dispatch
attempts, not hardware cycles, and `fault_cpu_valid`/`consumed_scu_transfers`
remain zero for this single-CPU profile.

The admitted 296-byte original assembled tracer is loaded at `0x06004000`; its
map ends at `0x06004128` and reserves stack `[0x060f0000,0x06100000)`. The
independent public test expects its 14 result words, cache-through readback,
branch/slot markers and terminal `SLEEP` after 94 attempts. It also runs a
partitioned path ending a call immediately after the branch at attempt 52 and
checks identical outputs and aggregate counts. These results establish this
software contract only; they do not establish a physical Saturn execution.

### Public headless tracer mode

`virtuasaturn-headless --tracer IMAGE` runs the supplied image through the
public direct-load API. `--budget N` sets a total synthetic dispatch bound
(default 4096, allowed 0–4096); `--chunk N` partitions that bound per API call
(default 8, allowed 1–4096); and the test-only
`--expect-override ADDRESS VALUE` changes one expected result so the harness can
prove that a real wrong value fails. Duplicate, missing, unknown, out-of-range
or overflowing options are rejected. The runner reads no more than the image
cap plus one byte and keeps file, process and wall-clock services outside the
core.

The executable's JSON separates build/profile fields, image byte length and
entry, manual/source-derived expected values, guest-observed values, synthetic
request/consumption/counts, terminal/fault fields and unavailable video/audio
outputs. The executable leaves the image SHA-256 null and identifies the
host-harness origin; the bounded Python process harness computes that digest
and binds it to the fixture manifest and generated build evidence. Success
requires all 14 literal values, exactly 94 dispatches, a waiting stop and no
guest fault. The expectation is independent of the guest result and image
digest. The process harness also requires a valid record and consistent exit
status; a child exit code alone is not proof of success. This record describes
one bounded local software observation, not hardware timing, firmware or disc
boot, playability, host performance, redistribution rights or release
qualification.

### Direct-load declaration-to-test map

This is the implementation coverage map for the direct-load API. The
`--tracer` row is a process interface and adds no exported C symbol.

| Surface | Definition | Observable success/refusal coverage |
|---|---|---|
| Profile ID, limits and metadata | `profile_exists`, `vs_profile_get` in [`src/core.c`](../src/core.c); constants in [`core.h`](../include/virtuasaturn/core.h) | `profile_contract`, `direct_load_contract`: metadata, named bounds and profile admission |
| Instance create/reset/state/destroy | [`src/core.c`](../src/core.c) | `lifecycle_contract`, `direct_load_contract`: lifecycle, replay and independent handles |
| `vs_instance_load_direct` | [`src/core.c`](../src/core.c) | `direct_load_contract`, `direct_load_assembled`, installed consumer: copied image execution, bounds, entry, stack and refusal preservation |
| `vs_instance_read_memory` | [`src/core.c`](../src/core.c) | `direct_load_contract`, `headless_tracer_record`: canonical/alias reads, literal results and invalid-range sentinel |
| `vs_instance_advance` and result counters | [`src/core.c`](../src/core.c) | `direct_load_contract`, `execution_overflow`, `headless_tracer_record`: exact work, chunking, terminal/fault behavior and overflow refusal |
| Appended delay-slot and unsupported fault kinds | [`src/core.c`](../src/core.c); enum in [`core.h`](../include/virtuasaturn/core.h) | `direct_load_contract`: enum values and typed slot/unsupported cases; `headless_tracer_record`: actual unknown-opcode guest fault |
| Video/audio capability | [`src/core.c`](../src/core.c) | `output_capabilities`, `direct_load_contract`, `vdp2_frame_contract`: profile-3 RGB555 capability; profiles 1/2 and audio retain unavailable descriptors |
| `vs_instance_copy_video_frame`, `vs_video_frame_info`, `VS_VIDEO_FORMAT_RGB555_BE` | [`core.h`](../include/virtuasaturn/core.h), [`src/core.c`](../src/core.c) | `vdp2_frame_contract`, `installed_consumer`: literal pixels, geometry, crop, lifecycle, atomic refusals, unsupported/blank state and cumulative chunk invariance |
| Internal CPU modules (not public API) | [`src/sh2.c`](../src/sh2.c), [`src/sh2.h`](../src/sh2.h), [`src/sh2_decode.c`](../src/sh2_decode.c), [`src/sh2_decode.h`](../src/sh2_decode.h): internal, no exported symbol | `profile6_contract`, `sh2_noncontrol_contract`, `direct_load_contract` and the white-box classification record: the decode and execute path behind `vs_instance_advance` |
| `--tracer` process mode | [`src/headless.c`](../src/headless.c) | `headless_tracer_record`: actual assembled image, wrong expectation, guest fault, budget/input and process-failure classifications |

## Typed fault history (Phase 32)

Every instance owns a fixed ring of the most recent typed guest faults. The ring
is model metadata, not a hardware pipeline observation, and carries numeric
machine state only (no host pointer, path or allocation).

- `VS_FAULT_EVENT_RING_CAPACITY` is 8. `vs_instance_fault_history_get` copies
  events in chronological order; once full, the oldest event is overwritten.
- `vs_fault_stage` is derived from the fault kind: `NONE`, `FETCH`, `DATA`,
  `GRAPHICS`, `AUDIO`, `SCU` or `CRAM`. `EXCEPTION` and `INTERRUPT` are reserved
  for fault kinds the model does not yet produce.
- Each `vs_fault_event` carries `tick` (the synthetic diagnostic tick at record
  time), `kind`, `stage`, `pc` with `pc_valid`, and `address` with
  `address_valid`. A clear validity flag means the numeric field is not
  meaningful; device-side graphics faults have no CPU program counter, so
  `pc_valid` is 0 and the ring agrees with the matching `vs_advance_result`.
- A successful copy zeroes the whole `vs_fault_history`, including events at and
  beyond `count`, so the caller never receives indeterminate stack bytes.
- A null instance or output returns `VS_INVALID_ARGUMENT` and preserves the
  caller storage. Reset and load clear the ring.

## Guest-configured raw frames

Only profile 3 adds this path; profiles 1/2 retain their prior bus and output
meanings. The exact admitted NBG0 tuple and source corrections are retained in
the [source disposition](../.planning/milestones/v1.1-phases/07-guest-configured-vdp2-frames/07-ADVERSARIAL.md).
The [original fixture manifest](../tests/fixtures/vdp2-frame/manifest.json)
is authoritative for source/tool/image identities, local-use provenance and
independent pixel literals. Recognizing a register word does not imply that
every configuration expressible by that word is renderable.

Phase 19 recheck: a reread of the manual's cycle-pattern section found that the
admitted NBG0 tuple selects two character reads where the manual lists four for
this format, so manual review does not support it. Behavior is unchanged; see
the [Phase 19 recheck](qualification.md#vdp2-cycle-pattern-recheck) for what
was read, what was not and what stays unknown.

The private 256 KiB VRAM window `[0x05e00000,0x05e40000)` aliases
`[0x25e00000,0x25e40000)`; the 256-byte register window starts at
`0x05f80000` and aliases `0x25f80000`. Guest data transfers support aligned
words/longwords only, a selected profile restriction rather than a claim that
Saturn VRAM forbids bytes. Whole spans and every register half/value are
validated before a store commits. Recognized writable offsets are TVMD,
RAMCTL, CYCA0L/U, BGON, CHCTLA, MPOFN, NBG0 scroll/increment words and PRINA;
reserved bits are refused. Reads admit TVMD, RAMCTL, scroll/increment words and
PRINA. Public `read_memory` and instruction fetch remain RAM-only; devices
cannot become executable through either alias. Other configurations/accesses
have explicit guest faults or unsupported completed output, without adding
instructions such as the existing unsupported `JMP` form.

`vs_instance_copy_video_frame(const vs_instance *, uint8_t *, size_t,
vs_video_frame_info *)` performs no advancement or allocation. On `VS_OK` it
copies exactly 143360 bytes: a packed top-left 320×224 crop from a 512×256
backing bitmap with 1024-byte source rows. Output rows are 640 bytes with no
padding. `VS_VIDEO_FORMAT_RGB555_BE` stores each word high byte first:
B[14:10], G[9:5], R[4:0], bit 15 cleared. For example red is `00 1f`, green
`03 e0`, and blue `7c 00`. No RGB888 conversion, interlace or host scaling is
performed. `vs_video_frame_info` supplies `width=320`, `height=224`,
`row_stride_bytes=640`, and `frame_id`; the format comes from the capability
query. Bytes after the required payload are untouched.

Validation precedence is null instance/destination/metadata →
`VS_INVALID_ARGUMENT`; wrong profile → `VS_UNSUPPORTED`; capacity below
143360 → `VS_LIMIT_EXCEEDED`; overlap between the first 143360 destination
bytes and the metadata object (including address-range overflow) →
`VS_INVALID_ARGUMENT`; no completed boundary → `VS_NOT_READY`; unsupported
active configuration at the latest boundary → `VS_UNSUPPORTED`; otherwise
copy both outputs. Every refusal preserves all caller bytes, metadata and
machine state. The caller provides valid writable, disjoint objects, owns
copied bytes indefinitely, and serializes operations on the live handle. No
internal pointer is borrowed. The added enum value/function and descriptor
are source-level additions; there is still no stable ABI promise.

At each 1024 cumulative attempted dispatches the core publishes after that
attempt's effects and before its terminal-stop evaluation. `frame_id` is the
attempt total divided by 1024 at that boundary, including blank and unsupported
boundaries. This quantum is synthetic model policy, independent of API chunks,
polling and host clocks; it is not Saturn cycles, V blank, NTSC/PAL timing or
physical scanout. Between boundaries, copies repeat the latest completed
output. Waiting/faulted/no-image calls do not generate additional time or
frames; a fault or sleep on a boundary still follows the stated publication
order. Display disabled (TVMD display bit clear) or NBG0 disabled (BGON bit 0
clear) publishes a supported all-zero black frame. Active display requires
the exact admitted tuple; a later unsupported boundary refuses copies rather
than exposing stale pixels. Reset and successful direct load clear VRAM,
registers and completed output to model zero state, so copies are not ready
until a boundary; this is not a hardware reset claim. Rejected loads preserve
the prior frame and pending execution state.

## Shared-machine diagnostic profile

`VS_PROFILE_SHARED_DIAGNOSTIC` (2), named `shared-machine-diagnostic`, uses the
same opaque instance, decoder and public byte-read/advance boundary with two
private SH-2 contexts: master 0 and slave 1. This is a source API extension;
appending result fields does not promise a stable binary ABI. Both profiles
report unavailable raw A/V with zero metadata. The VRAM bytes below are memory,
not video frames. Machine revision, area/firmware and video timing remain
unqualified separately. Retail IPL, firmware and disc boot remain unavailable.

| Window (half-open byte addresses) | Guest data loads / public byte reads | Guest stores | Instruction fetch |
|---|---|---|---|
| Diagnostic RAM `[0,4096)` | Yes | Yes | Yes |
| WorkRAM-H `[0x06000000,0x06000100)` | Yes | Yes | No |
| VDP1 VRAM `[0x05c00000,0x05c00100)` | Yes | No | No |
| Diagnostic pad latch `[0x01000000,0x01000004)` | Yes | No | No |

These small windows are selected model bounds. A complete access must fit one
window; it cannot span a hole. Big-endian longwords require four-byte guest
alignment; word loads require two-byte alignment. Public reads have byte
alignment and preserve the complete destination buffer on invalid pointer,
range or size. A zero-length read permits a null destination at an address
within a window or exactly its endpoint, but not in a hole.

`vs_instance_load_shared(instance, bytes, size, master_entry, slave_entry)`
copies one nonempty, even-sized image at zero, up to 4096 bytes. Both entries
must be even and contain a full instruction inside that image. Null arguments,
odd size/entries or out-of-image entries return `VS_INVALID_ARGUMENT`; oversized
images return `VS_LIMIT_EXCEEDED`. Success clears both CPU contexts, all four
memory windows, time/instruction counters, wait/fault state and pending events,
then copies the image and sets the entries. It preserves `reset_generation`.
The caller may reuse or free its bytes after the call. Refused loads preserve
the prior executable state and event queues. `vs_instance_load` refuses this
profile; shared load/input/SCU operations refuse the direct profile with
`VS_UNSUPPORTED`. Null required pointers remain `VS_INVALID_ARGUMENT`.

### Copied logical input and transfer admission

`vs_instance_schedule_input(instance, events, count)` copies an all-or-nothing
batch of `vs_input_event { uint64_t timestamp; uint32_t buttons; }`. There are
at most 16 pending records; exceeding remaining capacity returns
`VS_LIMIT_EXCEEDED` before reading the batch. Count zero is a no-op and permits
null events for the shared profile; null nonempty events are invalid. Entries
can arrive out of timestamp order. Duplicate timestamps within a batch or
across pending batches, past timestamps, `UINT64_MAX`, and unknown button bits
return `VS_INVALID_ARGUMENT` without admitting any record. Drained slots are
reusable. The initial latch is zero.

The active-high logical mask is `0x1fff`: Up0, Down1, Left2, Right3, Start4,
A5, B6, C7, X8, Y9, Z10, L11, R12. Every combination of those bits is allowed,
including opposing directions. This is a diagnostic logical mapping, not SMPC
or physical controller encoding. An event replaces the complete 32-bit latch.

`vs_instance_schedule_scu_transfer(instance, transfer)` copies one pending
`vs_scu_transfer { uint64_t timestamp; uint32_t source_address;
uint32_t destination_address; uint32_t byte_count; }`. Only an aligned
four-byte WorkRAM-H-to-VDP1-VRAM copy is supported. No expected data is an
argument: the scheduler reads current source bytes when the transfer executes.
Unsupported route/count returns `VS_UNSUPPORTED`; a malformed alignment,
window range/endpoint or timestamp returns `VS_INVALID_ARGUMENT`. A valid
request while one transfer is pending returns `VS_LIMIT_EXCEEDED`.
All admission refusals preserve pending configuration, memory, CPU state and
time. Validation precedes publication of any copied record.

### Timestamp phases, work and stops

`total_ticks` identifies the next synthetic timestamp, initially zero. Input
and transfer events may target that timestamp or any later value except
`UINT64_MAX`. Each executed timestamp applies these phases in order:

1. Apply the due input event to the latch.
2. Perform the due SCU copy atomically from current WorkRAM-H bytes.
3. Attempt one master instruction if the master is runnable.
4. Attempt one slave instruction if the slave is runnable and no master fault occurred.

Charge one timestamp for the iteration, even if its only work was an event or
waiting for a future event. At most two CPU attempts, one input update and one
four-byte copy occur per timestamp; queue scanning is bounded by 16 records.
Master stores are visible to a same-time slave load; input and transfer phases
are visible to both CPUs that timestamp. The transfer precedes same-time CPU
stores, so a producer must store before the chosen transfer timestamp.

The call cap remains 4096 timestamps. Preflight checks the complete requested
`total_ticks + budget` and conservative `total_instructions + 2*budget`
against `UINT64_MAX` before inspecting no-image, waiting or fault state.
Oversized budgets return `VS_LIMIT_EXCEEDED`; counter overflow returns
`VS_OVERFLOW`. Neither changes any machine byte or caller result byte.
Zero budget reports budget exhausted with zero consumption and no fault
metadata, even for a terminal machine, after preflight. Positive no-image and
sticky-fault calls consume zero.

`vs_advance_result` adds `consumed_instructions`, `total_instructions`,
`consumed_scu_transfers`, `fault_cpu` and `fault_cpu_valid`. Instructions count
attempts including faults, independently of elapsed timestamps. Transfer count
is per call. These fields are all zero for the legacy direct-diagnostic profile.
Direct-load populates instruction counts and leaves SCU transfer and CPU
attribution fields zero. A shared fault identifies master 0 or slave 1 only
when `fault_cpu_valid` is set.
The first CPU fault stops immediately after that attempt, retaining prior
input/SCU phases and earlier instruction commits; later CPU work that timestamp
is suppressed. Fault metadata keeps the existing validity flags and typed
alignment/range/opcode causes. No partial register, PC or store effect is
committed by a faulting instruction.

`SLEEP` marks only its CPU waiting and never wakes. Both CPUs waiting with no
pending events reports waiting; pending future events allow bounded timestamp
progression while CPUs remain asleep. The final timestamp's fault or terminal
waiting takes precedence over budget exhaustion. Otherwise exhaustion reports
budget exhausted. Uneven partitioned budgets yield the same state, aggregate
counters and final stop as the equivalent whole budget. Reset clears both
contexts, every window, pending event/transfer, counters and terminal state,
increments the lifecycle generation, and leaves no loaded image. Instances
share no mutable execution state.

### Versioned time model and tick-to-frame units

`VS_TIME_MODEL_VERSION` is 1. `vs_graphics_profile_info`,
`vs_raster_profile_info` and `vs_audio_profile_info` end with
`time_model_version`; every successful profile query reports it, and a refusal
leaves the caller storage unchanged. The synthetic tick-to-frame units are:

| Profile | Unit |
|---------|------|
| 1-2 | no video frame |
| 3 | `video_frame_id = total_ticks / 1024` (one per 1024 cumulative attempted dispatches) |
| 4-12 | one `video_frame_id` per completed composition |
| 5 | one audio frame per 512 synthetic ticks |
| 6-12 | 269312 synthetic ticks per raster frame |

These are synthetic model boundaries, not Saturn cycles, V blank or calibrated
display timing.

### Source rationale and evidence limits

The shared profile additionally admits register-indirect `MOV.W @Rm,Rn`
(`0x6nm1`) with 16-to-32-bit sign extension, and PC-relative `MOV.L`
(`0xDndd`). At current instruction address A, its effective address is
`((A + 4) & ~3) + 4*disp8`, with the complete load validated before register/PC
mutation. The [Renesas SH-1/SH-2/SH-DSP Software Manual, Rev. 5, §§6.1.33–34](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054696)
defines that instruction PC as the second instruction after the current one.
Independent tests use literal addresses for A modulo four of zero and two,
and positive/negative/zero word results.

The [Sega SCU manual, §2.1](https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf)
describes direct transfer; the [Sega developer FAQ](https://docs.exodusemulator.com/Archives/SSDDV25/segahtml/faq/prog/p07_10.htm)
names WorkRAM-H-to-VDP1 as a legal DMA route. The
[VDP1 manual, §2.1](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p02_10.htm)
documents the VRAM base/access, and [Sega technical bulletins](https://forum.jo-engine.org/upload/files/SEGA/ST-TECH-1-41.pdf)
constrain other SCU routes. These support the selected instruction semantics
and route, not this scheduler's timing. The ordering, atomic four-byte transfer,
bounded windows and dispatch rate are chosen diagnostic policy, not measured
Saturn arbitration, cache behavior or bus cycles.

The original straight-line public diagnostic observes five words at 512..528:
`7, 0x00007fff, 0xffff8001, 5, 7`, after 20 timestamps, 27 CPU attempts and one
transfer. Source and timestamp/input mutation controls change guest results;
the host does not supply semantic answers as transfer data. Matching runs
establish repeatability only. Actual SCU registers, rendering/audio, SMPC,
interrupt resume, hardware accuracy, retail software and LibFuturo adoption
remain unsupported or unqualified.

## Native authored media

Only profile 2 supports `vs_instance_media_replace/eject/get/request/supply/read`.
These serialized native calls consume no guest time, perform no host I/O, and
create neither a guest CD device nor CPU stalls. Profile 1 retains its previous
unsupported media behavior; neither profile can boot a disc.

A descriptor supplies kind `VS_MEDIA_AUTHORED_BLOCKS`, an opaque 16-byte ID,
and a borrowed array of 1..4 tracks. Admission copies the ID and layout; no
caller pointer survives. Each track has a nonzero uint64 sector count and a
representable exclusive end. Ordered nonoverlapping tracks may have gaps or
start above zero. Their total is at most 256 sectors. Requests contain 1..4
sectors, each 2048 bytes, wholly inside one track, including for adjacent
tracks. These limits and block size are chosen diagnostic policy, not a Saturn
format claim.

`media_get` copies a fixed record with mounted flag, ID, generation, track
count/total and four tracks; unused tracks are zero. An absent record has zero
identity/layout while retaining its generation. A successful request copies a
ticket with ID, mount generation, request ID, first sector and count. One
pending ticket and one ready result can coexist. Request preserves ready data;
supply matches every ticket field and exact length before copying at most 8192
bytes and replacing ready data. The host may overwrite its response immediately.
Repeated reads copy the complete ready result without consuming it; excess
destination capacity is untouched. No refusal writes partial data or out_size.
For a valid read, the out_size object and the entire destination buffer storage
must be disjoint. This storage precondition lets success publish both complete
payload and size; the in-process API does not validate arbitrary pointer aliasing.

Mount generation starts at zero and increments on successful replacement or
mounted eject; absent eject is an idempotent success. Same-ID replacement still
invalidates work. Requests issue monotonically increasing instance-local IDs.
Both counters may reach UINT64_MAX once, then refuse increments. Reset and
successful diagnostic load retain mount/layout and both counters but invalidate
pending and ready work. Their execution/input/SCU clearing policy remains as
documented above. Failed lifecycle admission preserves everything. The separate
wrapping reset_generation is never a media token. Equal-history independent
instances can issue equal tickets; tickets provide correlation, not caller
authentication, content truth, provenance or rights.

### Authored data and evidence

Validation order is part of the refusal contract. Required null pointers come
first, then unsupported profile on every media operation. A descriptor's track
pointer is required even when its count/kind is otherwise invalid. Nonempty
media supply/read buffers are never nullable, even for a zero supplied size or
capacity. Every refusal preserves guest state, input/SCU schedules, mount,
pending and ready data, all caller bytes and output-size/record sentinels.

| Operation | Ordered checks after pointer/profile admission | Recovery |
|---|---|---|
| Replace | Unknown kind: `UNSUPPORTED`; zero track count: `INVALID_ARGUMENT`; over 4: `LIMIT_EXCEEDED`; each zero count, end overflow, order/overlap: `INVALID_ARGUMENT`/`OVERFLOW`; checked sum then total over 256: `OVERFLOW`/`LIMIT_EXCEEDED`; generation exhausted: `OVERFLOW` | Correct the complete candidate; old mount and both work slots remain usable. |
| Request | Zero count: `INVALID_ARGUMENT`; over 4: `LIMIT_EXCEEDED`; end overflow: `OVERFLOW`; no mount: `NOT_READY`; unmapped/cross-track: `INVALID_ARGUMENT`; occupied pending slot: `LIMIT_EXCEEDED`; exhausted request ID: `OVERFLOW` | Mount or correct range; complete existing pending request. Exhausted IDs require a new instance. |
| Supply | No pending: `NOT_READY`; any ticket field mismatch: `INVALID_ARGUMENT`; nonexact length: `INVALID_ARGUMENT` | Supply exact current ticket and length; previous ready data is retained. |
| Read | No ready: `NOT_READY`; any ticket mismatch: `INVALID_ARGUMENT`; capacity too small: `LIMIT_EXCEEDED` | Supply data first or use ready ticket and enough capacity; no partial copy or size negotiation. |
| Get | Copy initialized fixed record | All identity/layout fields are zero when absent except generation. |
| Eject | Absent succeeds before counter check; mounted exhausted generation: `OVERFLOW` | Exhaustion preserves old mount; absent repeated eject remains a no-op. |

Statuses in this table use the `VS_` prefix in C. Full descriptor layout
validation precedes its total-capacity limit, including when an earlier track
already exceeds that limit. No ticket field comparison uses structure padding.

The public media test compares fresh equal-history peers after each refusal
family with sampled input, future input/SCU work, old ready data and a newer
pending request. It compares copied identity, ticket/range/data, guest memory,
time, instruction and transfer results, and unavailable A/V. Reset/load tests
separately exercise their intentional execution clearing. The existing private
`execution_overflow.c` seam injects unreachable counters to verify last issuance,
full-state exhaustion refusal with simultaneous pending/ready data, absent
eject, and retained counters plus legacy reset-generation wrap. This is private
boundary evidence, not a claim that billions of public calls were executed.

`tests/media_contract.c` contains an original C recipe:
`byte[i] = (sector*17 + i*3 + 0x5a) modulo 256`, using bounded unsigned operands.
The canonical CMake build compiles the test; it creates bytes in memory at run
time. No external, copied or protected content is used. Literal expectations
are authored separately: sector 0 offsets 0/1/2/255/256/2047 are
`5a/5d/60/57/5a/57`; sector 1 begins `6b/6e` and ends `68`; sector 2 begins
`7c`. They observe real copying and sector transitions without using core code
to calculate expected bytes. Local test execution is authorized; original
project-authored source and generated images are licensed under Apache-2.0 (see
LICENSE and NOTICE). Passing these checks
does not establish hardware, physical-media, rights or LibFuturo qualification.

## Explicit unsupported persistence

Four distinct real native entrypoints are declared and callable on both live
diagnostic profiles:

| Declaration | Semantic intent | Current result |
|---|---|---|
| `vs_instance_backup_import(instance, bytes, size)` | Import durable backup bytes | `VS_UNSUPPORTED` for valid pointers |
| `vs_instance_backup_export(instance, destination, capacity, out_size)` | Export durable backup bytes | `VS_UNSUPPORTED` for valid pointers |
| `vs_instance_snapshot_capture(instance, destination, capacity, out_size)` | Capture whole-machine state | `VS_UNSUPPORTED` for valid pointers |
| `vs_instance_snapshot_restore(instance, bytes, size)` | Restore whole-machine state | `VS_UNSUPPORTED` for valid pointers |

Required instance and output-size pointers must be nonnull. Data/destination may
be null only for zero size/capacity; a nonnull zero-length buffer is also valid.
These pointer checks return `VS_INVALID_ARGUMENT` before unsupported. All other
lengths, including SIZE_MAX, return unsupported without inspecting content,
reading/writing buffer bytes, changing out_size, or changing machine state.
There is no required-size negotiation, empty successful artifact, persistence
format, save capability, durable-write implementation or restore compatibility
promise. Host durable writes and their policy remain outside the core. Backup
bytes are semantically distinct from whole-machine snapshots. The public
contract test checks all four operations on both profiles, source/destination
and size sentinels, and fresh active shared-peer continuation with both old
ready data and a newer pending media request plus logical input/SCU work.

## Future contract requirements

The following behavior must be designed, implemented, and tested by the phases
that own each subsystem before those APIs are declared. A future declaration
must identify its request, result, ownership, errors, and refusal guarantees.

| Operation family | Required contract before implementation |
|---|---|
| Instance, system, and profile | Keep one canonical deterministic machine per instance. Identify system/profile independently from a handle and expose machine, revision, area, video timing, boot, media, and peripheral qualification separately. Profile data is immutable and its lifetime explicit. |
| Additional bounded guest time | When future devices/event sources are added, preserve the present per-call cap, full-request cumulative-overflow check, exact consumed amount, and preflight state/output preservation. Define any new time unit or event ordering explicitly; do not relabel diagnostic-dispatch ticks as hardware cycles. |
| Same-time ordering | Resolve events at the same guest tick with a fixed machine-defined priority and stable per-source order. Host wall-clock or callback arrival order must not decide guest behavior. Publish the concrete priority order and test ties before exposing timed subsystems. |
| Logical input | Accept logical guest input, separate from physical-device mapping. Define when staged values become visible at guest-time boundaries, how simultaneous changes are ordered, and what malformed or unsupported samples preserve. A refusal leaves the prior staged and sampled input unchanged. |
| Broader raw video | Preserve the implemented copied RGB555 contract above when adding other formats, geometry or field/interlace structure. Define new capacities and lifetimes before admission; unavailable output never fabricates a frame. |
| Raw audio | Describe availability, sample format, channel count, exact cadence/rate, frames requested or produced, and required byte capacity. Check arithmetic and buffers before advancement or writes; unavailable output never fabricates samples or silence. Profile 5 implements this for its synthetic stream; see [Profile 5 audio stream seam](#profile-5-audio-stream-seam-phase-15). |
| Media identity and sectors | Keep file access and disc parsing in the host. Identify inserted media and track layout explicitly. Define bounded sector requests by track/address/count, request identity, result bytes and guest-visible errors. Reject malformed, unsupported, short, or out-of-range results without partial output or state mutation. |
| Future-profile reset | Define the reset state and treatment of media, sampled input, pending events, and output buffers for each future profile. The current direct-diagnostic reset behavior is listed in the implemented table above. |
| Eject | Define the absent-media identity and the guest-visible device transition at the current guest-time boundary. A refusal preserves the prior media identity and machine state. The host performs no implicit file operation through the core. |
| Replace media | Validate the full candidate identity/layout and all bounds before changing the current medium. Success replaces identity atomically at a defined guest-time boundary; refusal retains the old identity and all machine/input/output state. |
| Durable backup | Define owned byte format, exact size, version/profile identity, and media/save identity. The host owns durable reads and writes. Invalid import/export requests preserve guest state and caller buffers; a device-level guest failure is reported separately. |
| Opaque snapshots | Keep snapshots distinct from durable backup bytes. Define captured machine/profile/media identity and versioning, serialization ownership, and restore compatibility checks. Validate completely before restore; refusal preserves the current machine and caller buffers. |
| Typed errors and refusal | Distinguish host-request refusal during preflight from an emulated guest/device failure. Refusal consumes zero guest time and preserves machine, media, staged input, and caller buffers. A guest-visible failure may change machine state and reports exact guest time consumed. Validate pointers, sizes, overflow, capacities, profile and replacement candidates before mutation. |

The current header declares diagnostic `load`, `read_memory`, and `advance`
operations plus the shared load and logical-input/SCU admission declarations.
The native authored-media and four explicit unsupported persistence functions
above are also declared. Future guest CD and positive backup/snapshot support
must define formats, device behavior and compatibility before claiming them.

## Phase 8 additive contract: profile-3 SMPC digital pad

Profile 3 accepts the existing copied, bounded absolute input queue through
`vs_instance_schedule_input`. Active-high bits 0..12 remain Up, Down, Left,
Right, Start, A, B, C, X, Y, Z, L, R. Profile 2 retains its diagnostic latch
and ordering; profile 1 refuses input scheduling. The capacity, unique-time,
non-past/non-sentinel timestamp and whole-batch validation rules are unchanged.
Rejected batches preserve queued work, logical state and caller storage.

The admitted guest SMPC view is **byte-only**, at these exact odd addresses:

| Register | Address | Access / admitted write |
|---|---|---|
| IREG0/1/2 | `20100001/03/05` | Write only, `00/CA/F0` respectively, while armed |
| COMREG | `2010001F` | Write only, `10`, while armed with the admitted tuple |
| OREG0..3 | `20100021/23/25/27` | Read only |
| SR | `20100061` | Read only |
| SF | `20100063` | Read; write `01` only while clear |

The command order is wait for SF bit 0 clear, write SF=01, write the IREG
tuple, then COMREG=10; poll SF for completion. Other SF read bits are modeled
zero, without claiming source-defined values. There is no physical
`001000xx` alias, OREG4+ admission, RTC/system-status command, continuation,
break, IRQ, multitap or port-2 report. Unknown/even addresses, unsupported
directions, widths, values or tuples, unarmed commands and busy mutations
produce typed guest data faults. Each offending operation preserves device
and pending state; earlier successful parameter writes remain earlier work.
Alignment faults retain their existing classification. Ordinary public memory
copy calls do not expose device registers.

COMREG also refuses issue at cumulative ticks `UINT64_MAX-1` and `UINT64_MAX`:
the issue and subsequent completion each require an executable dispatch tick.
This is model-counter admission policy, not Saturn behavior. The unsupported
issue follows the existing `VS_GUEST_FAULT_DATA_RANGE` path, preserving SF,
IREG, pending state, snapshot, due time, SR and OREG; earlier arm/parameter
writes remain committed. The last supported issue tick is `UINT64_MAX-2`,
whose report completes at `UINT64_MAX-1` before that tick's CPU dispatch.

At cumulative tick t the machine applies input, completes any due prior
command, then dispatches the CPU. COMREG snapshots logical buttons at issue
and completes at t+1 using that snapshot, after t+1 input and before its CPU.
Completion atomically publishes SR=`CC`, OREG=`F1 02 xx yy`, and clears SF.
The report remains stable until another completion or lifecycle clear. The
reset-switch-off, first/last-peripheral status, one-tick delay and absent IRQ
are deterministic profile policy, with no hardware timing qualification.
OREG2 bits 7..0 are Right, Left, Down, Up, Start, A, C, B; OREG3 bits 7..3
are R, X, Y, Z, L, with bits 2..0 always one. Pressed bits are active-low.

Reset and successful direct reload clear the queue, logical sample, armed/busy
state, report/status and pending completion. Rejected loads and advances
preserve machine and output state; guest faults report consumed ticks and the
offending PC/opcode/address separately from public API refusals. Existing
counter-overflow preflight and 4096-tick per-call limit remain in force.

Source facts: [SMPC manual ST-169-R1](https://antime.kapsi.fi/sega/files/ST-169-R1-072694.pdf),
§1.2, §2.2 Figure 2.4, §§3.1–3.3 and Table 3.18. This is a narrow model
contract, with no public interface freeze or broader SMPC accuracy claim.
The [original fixture manifest](../tests/fixtures/smpc-pad/manifest.json)
is the canonical source/tool/provenance and independent-oracle record.

## Profile 5 audio stream seam (Phase 15)

`VS_PROFILE_DIRECT_LOAD_AUDIO` (5), named `direct-load-scsp-audio`, is profile 4
plus a main-side SCSP PCM seam with the 68000 held in reset
(documented-capability-only). It inherits every profile-4 graphics path. All
numeric policy, source classes and unknowns are in the
[audio profile record](audio-profile.md); this section states the API contract.

`vs_audio_profile_get` fills eight `vs_audio_profile_info` fields: `format`
`VS_AUDIO_FORMAT_S16`, `channels` 2, `time_policy` `VS_AUDIO_TIME_SYNTHETIC`,
`unavailable_features`, `ticks_per_frame` 512, `fifo_capacity_frames` 256,
`read_frames_per_call` 256 and `frames_per_advance` 8. The counts are synthetic
policy. `unavailable_features` holds fourteen `VS_AUDIO_UNAVAILABLE_*` bits, mask
`0x3fff` in Phase 15, including `VS_AUDIO_UNAVAILABLE_ALTERNATE_LOOP` (0x2000) for
the LPCTL reverse and alternating loop modes. Phase 16 clears
`VS_AUDIO_UNAVAILABLE_SLOT_PLAYBACK`, so the mask is `0x3ffe` from Phase 16.

`vs_instance_audio_read` consumes the FIFO. Samples are interleaved native-endian
S16 left, right. They were idle zeros in Phase 15; from Phase 16 they carry the
slot mix, see [Profile 5 SCSP slot engine](#profile-5-scsp-slot-engine-phase-16). Success is
all-or-nothing: it removes every pending frame, writes `frames * 4` bytes and
`out_info`, whose `first_frame_id` counts frames since reset or load. An empty
FIFO returns `VS_OK` with `frames=0`, `first_frame_id` equal to the next frame id
and the destination untouched. Refusals, in this order, preserve the FIFO,
instance, destination and `out_info`:

1. NULL instance, destination (at every capacity) or `out_info`: `VS_INVALID_ARGUMENT`.
2. Any other profile: `VS_UNSUPPORTED`.
3. The destination's first `min(capacity_frames, 256) * 4` bytes overlap `out_info`: `VS_INVALID_ARGUMENT`.
4. `capacity_frames` below the pending count: `VS_LIMIT_EXCEEDED`.

`vs_instance_copy_video_frame` checks capacity before overlap. The drain reverses
that because its capacity requirement depends on machine state (pending frames),
so stateless argument validation (pointers, overlap) runs first; the video copy's
capacity is a fixed constant.

On profile 5, `vs_instance_advance` returns `VS_NOT_READY` before any state, tick,
input or result mutation when pending + floor((carry + budget) / 512) > 256;
drain, then retry. The check is conservative and request-based: it may refuse a
request that would stop early, and the FIFO never overflows. It ranks after
`VS_LIMIT_EXCEEDED` and every `VS_OVERFLOW` preflight, and `VS_LIMIT_EXCEEDED`
still means only a budget over the tick cap.

Per-tick order on profile 5: pending input delivery, SMPC command completion, the
CPU instruction attempt, the graphics device step (skipped when that instruction
faults), the diagnostic tick increment, then the audio frame clock, which emits
one frame each time the carried count reaches 512. A faulting tick is still
counted. The carry and FIFO are cleared by reset and every load.

## Profile 5 SCSP slot engine (Phase 16)

Phase 16 gives profile-5 guest code word access to the SCSP and a bounded PCM
slot engine that renders into the Phase 15 FIFO. Numeric policy, source classes
and the literal fault table are in the [audio profile record](audio-profile.md);
this section states the API contract. D-numbers here are the Phase 16 context
decisions (16-CONTEXT.md, in document order). Profiles 1-4 are unchanged.

**Guest access.** On profile 5 the SH-2 data path reaches sound RAM
`0x25A00000`-`0x25A7FFFF` and the SCSP registers `0x25B00000`-`0x25B00EE3`
with aligned 16-bit reads and writes only. After init the admitted set is sound
RAM words, slot words +00 to +16 of each of the 32 slots (0x20 stride), +400
reads and +400 writes of 0x0200 or 0x020F. Before init, after every reset and
load, only the 0x0200 write to +400 is admitted. A word store uses the low 16
bits of the source register.

**Faults (D-01 to D-03).** Every other access is a sticky typed guest fault
chosen by the first matching row of the
[fault table](audio-profile.md#fault-table-aud-04). Four kinds are appended
after `VS_GUEST_FAULT_GRAPHICS_LIMIT` (12) without renumbering:

| Kind | Value | Raised for |
|---|---:|---|
| `VS_GUEST_FAULT_AUDIO_ACCESS_WIDTH` | 13 | a byte or aligned long access starting inside a window |
| `VS_GUEST_FAULT_AUDIO_UNADMITTED` | 14 | a word at a slot hole (+18h, +1Ah, +1Ch or +1Eh) |
| `VS_GUEST_FAULT_AUDIO_UNINITIALIZED` | 15 | any other access before the post-reset 0x0200 write to +400 |
| `VS_GUEST_FAULT_AUDIO_UNSUPPORTED` | 16 | common, DSP, DMA, timer and interrupt words, other +400 values, a KYONEX whose slot fails validation, SNDON/SNDOFF |

Misaligned accesses keep `VS_GUEST_FAULT_DATA_ALIGNMENT` and accesses outside
the windows keep `VS_GUEST_FAULT_DATA_RANGE`. These faults use the same
data-path fault mechanism as the graphics refusals, whose reports are
unchanged. `fault_address` is the accessed address, except for a refused
KYONEX, where it names the offending slot register word and the PC is the
KYONEX store. The faulting instruction commits nothing, and a refused KYONEX
applies no key-on or key-off. The faulting tick still counts and completes its
frame from pre-fault state, so no partial frame is published; queued frames can
still be drained.

**SNDON/SNDOFF (D-04).** On profile 5 a byte store of 0x06 (SNDON) or 0x07
(SNDOFF) to SMPC COMREG `0x2010001F` faults `VS_GUEST_FAULT_AUDIO_UNSUPPORTED`
at `0x2010001F`, so the 68000 stays in reset. Profiles 3 and 4 keep
`VS_GUEST_FAULT_DATA_RANGE` for those stores.

**Reads (D-15, D-16).** Write-only fields read 0: KYONEX (+00 bit 12) and the
whole +400 word. Every other admitted slot word reads back raw, as written. On
profile 5 `vs_instance_read_memory` serves both windows in the same guest view,
at any alignment and without the init gate; slot holes, +400 and the common
words read 0. A span crossing a window end returns `VS_INVALID_ARGUMENT`, a
zero-length read at a window end is admitted, and a host read changes no
machine state. Reset and every load clear sound RAM, the register file, the
slot state, the init gate and the FIFO on profile 5 only.

**Slots.** Slot words are stored raw and validated at KYONEX. Every slot the
KYONEX would start is validated before any is applied (all or nothing). KYONEX
starts IDLE slots with KYONB=1 at sample index 0, leaves PLAYING and ENDED
keyed slots unchanged, and idles slots with KYONB=0. Slot fields are latched at
KYONEX, so later writes to a PLAYING slot change only the register file until
the next KYONEX; sample RAM and MVOL are read at frame time. Each frame sums
the 32 slots per channel in int32, applies the MVOL endpoint and clamps once to
S16. The renderer has no fault path.

**Store-to-frame rule (D-07).** A store at 1-based tick ordinal T since reset
or load is visible from frame `(T-1)//512`, because the frame clock runs after
the tick's CPU attempt. A key-on KYONEX first sounds in that frame at sample
index 0, and a key-off KYONEX silences the slot from that frame. Earlier frames
are unchanged.

**Counted zeros and the mask (D-12).** A frame with no PLAYING slot is a
counted zero frame: it is produced, numbered by `first_frame_id` and drained
like any other frame, with `available=1`. Profiles 1-4 report audio unavailable
(`available=0`) and produce no frames, which is not silence.
`unavailable_features` is `0x3ffe` from Phase 16 (`0x3fff` in Phase 15). Only
`VS_AUDIO_UNAVAILABLE_SLOT_PLAYBACK` is cleared; the other thirteen bits still
name features that do not exist.

**Stop reason (D-13).** `SLEEP` enters the waiting state as before, but while
any slot is PLAYING the advance keeps consuming ticks and producing frames.
`VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT` is reported only once no slot is
PLAYING, for example after a loop-off slot ends. A normal-loop slot never ends,
so a guest that sleeps with one playing never reports a waiting stop. This is
the accepted trade-off: hosts bound every advance by its tick budget, and the
4096-tick cap and the `VS_NOT_READY` FIFO preflight still apply.

The executable owner of each AUD-04 to AUD-08 observation is listed in the
audio profile record's executable preservation map, and all four
`audio_*_contract` CTests are in the canonical `scripts/check.py` REQUIRED set.
Only relative gain, period, loop position and silence are claimed. Audibility,
absolute level, hardware timing, DAC output and sound-CPU behavior are not.

## Profile 5 audible game consumer (Phase 17)

Phase 17 changes no public header, function or profile. Its test-only consumer,
`tests/original_audio_game_consumer.c`, uses only the calls above. It drains
after every advance, keeps its own tick counter because a refused advance
writes no result, and uses `vs_instance_reset` and `vs_instance_load_direct`
for its lifecycle cases. Its arguments, output files, `audio-digest.json`
fields and the WAV header-rate convention are documented once, in
[Original audible four-cell game](original-audio-game.md), which Phase 18 reuses.

## Profile 6 (provisional)

`VS_PROFILE_DIRECT_LOAD_SH2` (enum value 6, name `direct-load-sh2-provisional`)
is a provisional profile built on profile 4: the same direct-load image,
graphics, VDP1 and VDP2 composition paths, with no audio. `vs_profile_get` names
it and states in words that interrupts are available and hardware timing is
unavailable; the hardware is unqualified. `vs_graphics_profile_get` reports
`audio_available` 0, `interrupts_available` 1 and `hardware_timing_qualified` 0
for profile 6; profiles 4 and 5 keep `interrupts_available` 0. Audio entry
points refuse it exactly as they refuse profile 4, and `vs_audio_capability`
reports unavailable. The enum value and the name are one-way decisions accepted
by the owner (Phase 20 context D-01).

The Phase 20 qualification record documents a dated historical observation,
made before Phase 21 execution changes, in which profile 6 classified every
instruction word like profile 4 and matched its then-current 23 executable
forms. That observation describes the Phase 20 source state, not the current
instruction scope; see [the Phase 20 qualification](qualification.md#phase-20-budget-and-qualification).

### Profile 6 instruction scope (Phase 22)

The profile-6 decoder admits all 142 integer forms in `VS_SH2_FORM_LIST`
except `INVALID`. The headless contract executes every 16-bit word from a
fresh, bounded state through one `vs_instance_advance` tick: valid words must
dispatch without a guest fault, and invalid words must enter general-illegal
vector 4. Separate literal-state cases check each of the 129 non-control forms
and the 13 branch/control or trap forms. The full classification is also
compared with the independent pinned `objdump` oracle, while the retained
profiles 1–5 classification sweep remains part of the headless gate. This is
bounded software execution evidence; it does not qualify hardware timing,
retail compatibility, or instruction behavior outside the stated profile.

Profile 6 executes `BT`, `BF`, `BT/S`, `BF/S`, `BRA`, `BRAF`, `BSR`, `BSRF`,
`JMP @Rn`, `JSR @Rn`, `RTS`, `RTE` and `TRAPA`. Taken delayed branches latch a
target for the following instruction. The selected profile policy gives a
not-taken `BT/S` or `BF/S` no architectural delay slot, so the following
sequential instruction runs as ordinary flow. The documented interrupt
no-accept window after either delayed conditional branch remains independent
of that slot state and, from Phase 25, is observable through the production
tick loop as well as the private test-injected seam.

For `MOV.W` and `MOV.L` PC-relative loads in a delay slot, the base is the
latched branch target plus two bytes. Longword addressing aligns that base
down to four bytes before adding the scaled displacement. The behavior is
checked against the SH-2 instruction descriptions in the
[Hitachi SuperH RISC Engine Assembler User's Manual, Rev. 4.0, §3.2.2–3.2.3,
Table 3-11](https://antime.kapsi.fi/sega/files/e702090_superh.pdf). The manual
defines the processor operation; the contract's model state and scope remain
profile policy.

The instruction manual defines the branch operations, `RTE`, and `TRAPA` in
[Renesas SH-1/SH-2/SH-DSP Software Manual, Rev. 5.00, §§6.1.6–6.1.13,
6.1.25–6.1.26, 6.1.51–6.1.52 and 6.1.69](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054706).
For exception entry, the [Renesas SH-2 SH7047 Group Hardware Manual, Rev.
2.00, §5.1.3 Table 5.3 and §§5.5–5.6](https://www.renesas.com/en/document/mah/sh-2-sh7047-group-hardware-manual?r=1054726)
documents general-illegal vector 4, slot-illegal vector 6, and exception
saved-PC and stack behavior. These are CPU manual facts, not observations of
Saturn hardware. These are software-model rules, not Saturn timing or hardware
observations.

The profile maps the general-illegal exception to `VBR + 0x10`, slot-illegal
to `VBR + 0x18`, and `TRAPA #imm` to `VBR + 4*imm`. General illegal saves the
faulting instruction address, slot illegal saves the latched branch target,
and `TRAPA` saves the next sequential address. At the final stack pointer the
frame stores PC first and SR second; profile entry validates the vector and
both stack writes before publishing the frame, while performing the modeled
SR-then-PC write order. Successful `RTE` reads PC then SR and commits the
restored stack, status, and delay target only after both reads succeed. These
stopped-state guarantees are the selected profile's refusal policy.

The address-error contract is pinned in `address-error-contract.md`. Profiles 10
and 11 deliver the SH-2 address-error vector 9 at `VBR+0x24` for the four data and
fetch alignment and range kinds, so a handler can return with `RTE` and resume
the faulting instruction; profiles 1-9 keep the typed terminal fault, and
vector 10 (DMA address error) stays recorded and unrouted.

Each attempted instruction or exception entry consumes one synthetic
dispatch tick. This number is a project accounting unit, not an SH-2 cycle or
Saturn timing claim. A refused fetch, data access, alignment, exception-stack
or vector access is reported as one typed terminal guest fault; address-error
delivery to vector 9 applies on profiles 10 and 11, and profiles 1-9 keep that
terminal fault. The internal interrupt seam remains
the direct test path, while from Phase 25 the production tick loop delivers
pending profile-6 sources and from Phase 26 wakes a sleeping CPU at the next
eligible source; installed qualification is closed in Phase 27 (headless
`--no-native`, non-canonical).
Profile 6 reports `interrupts_available` 1 for the modeled synthetic sources.

### Profile 6 byte read-modify-write boundary

`AND.B`, `OR.B` and `XOR.B` at `@(R0,GBR)` form an unsigned 32-bit address by
adding R0 to GBR, read one byte, apply the zero-extended immediate and attempt
one byte write. `TST.B` reads that byte and changes only T. `TAS.B @Rn` reads
the old byte, sets T when it was zero, and writes the old byte with bit 7 set.
The instruction commits CPU effects only after every required bus access
succeeds. The behavior follows the logic and test descriptions in the
[Renesas SH-1/SH-2/SH-DSP Software Manual, Rev. 5.00, §§6.1.5, 6.1.16,
6.1.46, 6.1.68, 6.1.70 and 6.1.71](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054706);
the mapped device set and its write admission are this profile's model policy.

| Byte access class | Profile 6 behavior |
|---|---|
| WorkRAM-H canonical and cache-through aliases | Reads and writes use the same bounded 1 MiB backing. |
| VDP1 VRAM | Reads and writes are admitted within the mapped window. |
| VDP1 drawing surfaces | Reads are admitted; byte writes are refused. |
| SMPC SF/SR/OREG values | Reads are admitted for modeled bytes; SF writes still require the existing value/state admission, while SR and OREG are read-only here. |
| VDP2 byte accesses | Refused; VDP2 remains word/long-only in this profile. |
| SCSP and other unmapped bytes | Unavailable or refused. |

The vectors distinguish an unreadable address from a successful read followed
by a refused write. For example, OR.B can set a clear idle SF to `0x01`; a
subsequent TAS write of `0x81` is refused by the SMPC value policy. The refused
TAS preserves the incoming opposite T value, CPU state and SMPC fields, while
a separate `TST.B` control confirms the earlier byte read succeeded. An
attempted instruction still consumes its synthetic dispatch tick and records
its typed guest fault. The guarantees are per serialized instruction step;
they do not model concurrent host calls or Saturn-wide bus timing.

The Phase 22 CPU contract runs in both plain and sanitizer headless modes.
Those local, non-canonical reports exercise the selected headless test list
with AppKit and native tests disabled and automatic fixtures excluded. They do
not establish native behavior, hardware accuracy, timing, retail compatibility
or a complete Saturn instruction implementation.

### Profile 6 synthetic raster and SCU registers (Phase 24)

The profile-6 SCU window is cache-through only: `0x25FE0090` (T0C),
`0x25FE0098` (T1MD), `0x25FE00A0` (IMS) and `0x25FE00A4` (IST). Guest access is
longword-only and 4-byte aligned. IST is read-only; IMS is write-only and stages
its value until the next synthetic tick applies it as `ist &= ims`. T0C keeps
10 bits and T1MD stores the longword (bit 0 is TENB). A wrong width or
alignment, an unadmitted offset, an IST write and an IMS value that changes the
unimplemented bits (bits 4-31) return typed faults and commit nothing. The
`0x05FE....` alias is not admitted.

The synthetic raster is 263 lines of 1,024 ticks (269,312 ticks per frame) with
H-Blank at line tick 768, V-Blank-IN at line 224 and V-Blank-OUT at the boundary
after anchor line 262. Timer 0 clears at V-Blank-OUT, increments at each H-Blank
before the compare, and fires only at the literal T0C ticks. The TVSTAT shadow
at VDP2 offset `0x004` is guest word-readable (for example `0x25F80004`); a
longword read stays refused and a guest write stays refused.

Two public queries expose the model without advancing it. `vs_raster_profile_info`
reports the raster constants, the synthetic time policy, the `0x1F` not-modelled
mask and `hardware_timing_qualified` 0. `vs_interrupt_work_info` reports the four
modeled sources' raised and accepted counts, the sleep-tick counter and the last
line/tick. Both refuse profiles outside 6-12 with `VS_UNSUPPORTED` and a null
argument with `VS_INVALID_ARGUMENT`, leaving the output unchanged.

IMS resets to `0x0000BFFF` (the four modeled sources masked); IST resets to 0.
A masked source stays pending while masked, an IMS write clears newly enabled
sources' pending bits at the next tick, and acceptance clears exactly the taken
bit. These are software-model predicates for the four synthetic sources; they do
not establish Saturn interrupt timing or hardware delivery. Production
acceptance is modeled in Phase 25 and the SLEEP wake and terminal policy in
Phase 26. Installed qualification is closed in Phase 27 (headless `--no-native`,
non-canonical). A freshly created,
never-loaded profile-6 instance reports zeroed device state (`ims` 0, SR 0); the
reset defaults apply after `vs_instance_reset` or a successful direct load.

### Profile 6 interrupt acceptance (Phase 25)

The profile-6 tick loop checks for interrupt acceptance once per consumed tick,
after the synthetic raster step and before the CPU step. A pending source is
eligible only when its IMS bit is enabled (0) and its level exceeds SR I3-I0.
The modeled source table is VBlank-IN `0x40`/level 15, VBlank-OUT `0x41`/level
14, HBlank-IN `0x42`/level 13 and Timer 0 `0x43`/level 12, so the highest level
wins under the fixed tie order VBlank-IN, VBlank-OUT, HBlank-IN, Timer 0.
Acceptance is also suppressed while the previous instruction's inhibit flag is
set: the delay slot of a delayed branch, the instruction after `LDC`, `LDC.L`,
`STC`, `STC.L`, `LDS`, `LDS.L`, `STS` or `STS.L`, and the instruction after a
not-taken `BT/S` or `BF/S` (which has no architectural delay slot in this model
but still inhibits its successor).

On acceptance the exception frame pushes SR then PC, so PC is at SP and SR at
SP+4, and `SP` decreases by 8; the status register's I field is set to the
accepted level and the CPU jumps to `VBR + 4n` without a delay slot. `RTE`
reads PC then SR and resumes the exact saved PC after its own delay slot.
Acceptance costs one synthetic tick and zero instructions: the accepted tick
increments the tick counter but attempts no instruction, and instruction
counters advance only on non-accepted ticks. Acceptance clears exactly the taken
IST bit and increments that source's accepted count, so a simultaneously
pending source remains pending. These are software-model predicates for the
synthetic sources and this profile's policy (the IST clear-on-acceptance has no
primary source); they are not observations of Saturn hardware acceptance
timing, latency or priority.

### Profile 6 SLEEP wake and terminal policy (Phase 26)

A sleeping profile-6 CPU is terminal only when no modeled source can occur above
the mask before the current synthetic frame closes. The frame-scoped wake
predicate scans the four sources highest level first and returns the first
source that is unmasked, above SR I3-I0, and either pending now or reachable
later this frame: VBlank-IN while the last processed phase is before line 224,
VBlank-OUT always at the closing frame boundary, HBlank-IN while an HBlank tick
remains, and Timer 0 while `TENB` is set and `T0C` is zero or still reachable
from the counter within the remaining HBlanks. A masked source never wakes, a
source whose level is at or below SR I3-I0 never wakes, and SR mask 15 returns
zero so the sleep is terminal. "Later this frame" is relative to the last
processed tick phase (`last_line`/`last_tick_in_line`), not the diagnostic tick
count, so the start-of-advance and end-of-tick checks agree.

A waiting CPU accepts the next eligible source through the wake-capable entry:
one synthetic tick and zero instructions, with the saved PC equal to the
instruction after `SLEEP` and SR at SP+4. The tick that executes `SLEEP` and the
tick that enters the handler are not sleep ticks; `sleep_ticks` counts only the
ticks spent waiting, giving the disjoint accounting consumed ticks =
instruction ticks + accepted entry ticks + sleep ticks. The stop reason is
unchanged: a wakeable sleep advances the raster and reports budget-exhausted
when the budget ends before the next source, while only a wait with no reachable
source above the mask stops as `WAITING_FOR_INTERRUPT`. Chunked schedules of
1/17/211/997/4096 ticks with forced boundaries at the event, entry, `RTE`,
post-`LDC`, branch/slot and sleep ticks produce identical cumulative CPU,
WorkRAM, SCU and stop state.

These are software-model rules for the four synthetic sources and this
profile's frame-scoped policy. No hardware wake timing, wake latency or hardware
`SLEEP` behavior is observed or claimed; installed qualification is closed in
Phase 27 (headless `--no-native`, non-canonical).

### Profile 6 interrupt profile contract (Phase 27)

Profile 6's interrupt profile is now published as a closed contract. It keeps
the one-way name `direct-load-sh2-provisional`; the name is an owner decision
and does not change. The profile reports `interrupts_available` 1 and
`hardware_timing_qualified` 0. The provisional feature condition it was named
for — interrupts unavailable — is resolved: the four synthetic sources are
delivered through the production tick loop, a sleeping CPU wakes at the next
eligible source, and the installed headless consumer observes the interrupt
path through the installed public header. The `direct-load-sh2-provisional`
name and the "synthetic, hardware-unqualified" caveat are permanent; no
hardware timing, wake latency or Saturn accuracy is claimed.

`vs_raster_profile_info` names both policies: the raster time policy is
`VS_RASTER_TIME_SYNTHETIC` and the source-selection policy is
`VS_INTERRUPT_SOURCE_POLICY_HIGHEST_LEVEL_FIXED_ORDER` (the highest level wins;
equal levels fall back to V-Blank-IN, V-Blank-OUT, H-Blank-IN, Timer 0). The
not-modelled mask is `0x1F`, naming slave CPU, NMI, SMPC, SCU DMA and
sprite-end as outside the modeled raster. `vs_interrupt_work_info` publishes the
raised and accepted count per source, the sleep-tick counter and the last
line/tick. No new stop reason or status is added: the four existing values
(`BUDGET_EXHAUSTED`, `NO_IMAGE`, `WAITING_FOR_INTERRUPT`, `GUEST_FAULT`) are
unchanged.

The assembly guest and the twelve-mutant sensitivity ladder are headless
evidence: an original two-frame guest counts 526 HBlanks, 2 V-Blank-OUT and 2
Timer 0 events and completes with literal counters, and each named mutant fails
its owning contract assertion. The five-guest throughput comparison on the final
source reports identical image/video/PCM/WorkRAM digests and counts to the
retained baseline with no speed claim. These are software-model observations;
they do not establish Saturn hardware interrupt timing, priority or delivery.

### Profile 6 CPU model defaults

Profile 6's software CPU model initializes GBR, VBR, MACH, MACL and PR to zero
on reset and successful direct load, and sets SR to `0x000000F0` (I=15, S=0,
T=0) so the interrupt mask is fully set. Reset keeps its existing zero PC and
R15; direct load sets PC to the requested entry and R15 to `0x06100000`. These
defaults describe this provisional software model and do not claim reset values
measured from Saturn hardware.

**VDP2 cycle tuple.** Profiles 3-5 keep CYCA0L 44EF and CYCA0U FFFF, with the
corrected claim that manual review does not support that tuple for this format.
Profile 6 admits only the tuple recorded from a primary-table re-read before
any test pinned it: see [the profile 6 cycle tuple decision](qualification.md#profile-6-cycle-tuple-decision),
which states the result, its reading, scope and limits. A configuration with
any other cycle words is refused with the graphics-configuration fault kind, and
the 44EF/FFFF tuple is refused on profile 6. Profile 6 alone accepts guest
writes to the two bank B cycle registers the tuple needs; profiles 3-5 do not.
This is a provisional model policy, not hardware evidence.

### Profile 6 copied state and developer runner

`vs_instance_get_cpu_state` publishes a locally staged copy of the profile-6
master CPU. It is available on fresh, loaded, faulted and reset instances. The
query accepts caller-owned writable storage, does not advance the machine and
does not expose the private interrupt-inhibit or interrupt-wait fields. Pass a
live instance and serialize operations on it as for the rest of this
source-level API. A null instance or output is `VS_INVALID_ARGUMENT`; another
profile is `VS_UNSUPPORTED`; both refusals leave the output bytes unchanged.
The exact struct declaration is in the [public header](../include/virtuasaturn/core.h).

On POSIX hosts, CMake also builds `virtuasaturn-sh2-run`, a developer command
that uses only the public core API. Configure a headless tree and build the
target with AppKit and native tests disabled:

```sh
cmake -S . -B build/headless -DVS_ENABLE_APPKIT=OFF -DVS_ENABLE_NATIVE_TESTS=OFF
cmake --build build/headless --target virtuasaturn-sh2-run
```

The runner admits one raw, nonempty, even-sized image of at most 65,536 bytes.
Its load origin and entry are fixed at `0x06004000`; raw SH-2 words are
big-endian. The example bytes below execute `MOV #7,R0`, a taken `BRA`, then
its delay-slot `NOP`:

```text
e0 07  a0 00  00 09  00 1b
```

Save those bytes as `branch.bin`, then request two synthetic ticks and two
bytes from WorkRAM-H:

```sh
build/headless/virtuasaturn-sh2-run --image branch.bin --ticks 2 --memory 0x06004000:2
```

The completed request prints one JSON line and exits zero, including for a
typed guest fault. For this example it reports the stop before the delay slot,
R0 equal to 7, PC `0x06004004`, pending target `0x06004006`, and copied memory
bytes `e007`. The result has `schema_version`, `profile`, requested and
consumed ticks, total instruction attempts, a stable stop string, a typed
fault object, the copied CPU fields, and either `memory: null` or its address,
length and lowercase hex bytes. Fault PC, opcode and address are JSON numbers
only when their validity flags are set; otherwise they are `null`.

`--ticks` is an unsigned decimal integer from 1 through 200,000; the runner
splits execution into public calls of at most 4,096 ticks. Optional
`--memory 0xADDRESS:LENGTH` accepts one nonempty WorkRAM-H range of at most
4,096 bytes, entirely inside `[0x06000000, 0x06100000)`. File, argument and
memory validation finish before guest execution. The host opens the final path
component without following symlinks or blocking on special files, verifies a
regular-file descriptor and bounded extent, reads the complete file and checks
for extent changes. Recognizable ELF input is refused; unknown raw opcodes are
reported as guest faults. A refused request exits nonzero, writes one fixed
`refused:<identifier>` diagnostic to stderr, emits no result on stdout, and
does not echo the input path. This is a bounded developer route, not normal
firmware boot or a hardware-accuracy claim.

The automatic local verification route is
[`./scripts/check.sh --headless`](../scripts/check.sh). It uses the project's
fixture-free headless selection and reports non-canonical software evidence;
review the exact new launch and CTest selection before its first execution.

## Profile 11 NBG1 plane (Phase 59)

Profile 11 (`VS_PROFILE_DIRECT_LOAD_SH2_NBG1`) adds the NBG1 16-colour cell
plane on top of profile 10. The VDP2 register mask admits `PNCN1` (`0x032`),
`MPABN1` (`0x044`), `MPCDN1` (`0x046`) and the 11.8 scroll/zoom words
`SCXIN1`/`SCXDN1`/`SCYIN1`/`SCYDN1`/`ZMXIN1`/`ZMXDN1`/`ZMYIN1`/`ZMYDN1`
(`0x080`-`0x08E`) for store and read on exact profile 11 only; profiles 7-10
keep their store and read refusals. The NBG1 map base is
`((MPABN1 & 0x3F) + ((MPOFN >> 4) & 7)) * 0x2000`; the reset value
`MPABN1 = 0x0000` reads map 0 at `0x0000`, and a guest writes `0x0001` to
read map 1 at `0x2000`.

The dual-plane composition tuple requires `CYCA0L` `0x0415` and `CYCA0U` `0xEFFF`
with `BGON` `0x0002`/`0x0003` when `N1ON=1`; the inherited single-plane tuple is
unchanged. The admitted dual-plane `PRINA` word satisfies
`(word & ~0x0707U) == 0`, and the `Sprite > NBG0 > NBG1` pick compares the NBG1
priority in bits 10-8 against the NBG0 priority in bits 2-0. Profiles 8/9 keep
the two-layer helper and the whole-word `PRINA > 7` refusal.

Two fault kinds are appended after `VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED`
(24) without renumbering, both at stage `GRAPHICS`:

| Kind | Value | Raised for |
|---|---:|---|
| `VS_GUEST_FAULT_GRAPHICS_NBG1_MODE` | 25 | an unsupported NBG1 mode (`N1TPON=1` or a nonzero NBG1 CHCTLA field) at the composition trigger |
| `VS_GUEST_FAULT_GRAPHICS_NBG1_CONFLICT` | 26 | a 16.77M-colour NBG0 display conflict at the composition trigger |

Both are reported at the composition trigger with the last good frame retained;
the JSON consumer names them `graphics_nbg1_mode` and `graphics_nbg1_conflict`.

## Profile-12 call/return faults

Two fault kinds are appended after `VS_GUEST_FAULT_GRAPHICS_NBG1_CONFLICT` (26)
without renumbering, both at stage `GRAPHICS` with `pc_valid` 0 and
`address_valid` 1:

| Kind | Value | Raised for |
|---|---:|---|
| `VS_GUEST_FAULT_GRAPHICS_CALL_NESTED` | 27 | a JP 2/6 call while the one-level return slot is full |
| `VS_GUEST_FAULT_GRAPHICS_RETURN_EMPTY` | 28 | a JP 3/7 return while the slot is empty |

The JSON consumer names them `graphics_call_nested` and
`graphics_return_empty`.
