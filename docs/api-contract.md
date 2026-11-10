# Native API contract

This document separates the source API implemented by the current library from
the requirements for future time, input, media, output, and persistence APIs.
The future rows are design constraints; they are not declarations or shipped
behavior.

## Implemented declarations

The exact public declarations are in [`include/virtuasaturn/core.h`](../include/virtuasaturn/core.h):

| Declaration | Status | Contract |
|---|---|---|
| `vs_instance_create` | Implemented | Creates one independent opaque lifecycle handle for `VS_PROFILE_DIRECT_DIAGNOSTIC`. `out_instance` must be writable and initially `NULL`. A null output pointer or occupied slot returns `VS_INVALID_ARGUMENT`; an unknown profile returns `VS_UNSUPPORTED`; allocation failure returns `VS_OUT_OF_MEMORY`. Every refusal leaves the output slot unchanged. Success publishes the handle only after initialization. |
| `vs_instance_reset` | Implemented | A live handle clears diagnostic memory, registers, PC, loaded-image state, wait/fault state and diagnostic ticks, then increments `reset_generation`. A null handle returns `VS_INVALID_ARGUMENT` and changes nothing. The unsigned generation counter wraps modulo 2^64; it is lifecycle metadata, not guest time. |
| `vs_instance_get_state` | Implemented | Copies lifecycle metadata to caller-owned writable storage. A null handle or output pointer returns `VS_INVALID_ARGUMENT`; the output is unchanged on refusal. |
| `vs_instance_load` | Implemented | Copies a nonempty, even-sized image of at most 4096 bytes into the 4096-byte diagnostic memory window. The caller keeps `bytes` readable for the call only; the core retains no caller pointer. The load address and entry must be even, and the entry must cover a full instruction inside the image. All bounds are checked before mutation. Success clears memory/registers/time/fault/wait, copies the image and starts at the entry while preserving `reset_generation`. Invalid arguments leave the prior runnable machine unchanged; an image over the named capacity returns `VS_LIMIT_EXCEEDED`. |
| `vs_instance_read_memory` | Implemented | Copies a valid byte range from private diagnostic memory. A null destination is allowed only for a valid zero-length read. Address/range and pointer errors return `VS_INVALID_ARGUMENT`; invalid requests write no caller bytes and change no machine state. Reads are byte-exact; guest longwords use big-endian layout. |
| `vs_instance_advance` | Implemented | Accepts a request of at most 4096 diagnostic-dispatch ticks per call. Every attempted instruction, including an unsupported opcode or memory fault, consumes one tick; this is synthetic work accounting, not SH-2 cycles or Saturn timing. Full-request cumulative overflow is checked before any state or result mutation and returns `VS_OVERFLOW`; oversized budgets return `VS_LIMIT_EXCEEDED`. Other preflight refusals return a `vs_status` and preserve the result. A valid request returns exact requested/consumed/total ticks and a stop reason: budget exhausted, no image, waiting for interrupt, or guest fault. Zero budget is a valid no-op; positive work without an image reports `NO_IMAGE` with zero consumption. Waiting and fault stops are sticky and consume zero on later calls. Guest faults return `VS_OK` with typed cause and explicit PC/opcode/address validity flags; earlier committed instructions remain observable. |
| `vs_instance_destroy` | Implemented | Requires a writable slot containing either `NULL` or a live handle owned by the caller. A null slot is invalid; a null handle is an idempotent success; a live handle is freed and its slot set to `NULL`. It cannot detect a forged, dangling, aliased, or concurrently used handle. |
| `vs_profile_get` | Implemented | Copies the direct-diagnostic profile fields. Text pointers refer to immutable static strings borrowed for the process lifetime. A null output returns `VS_INVALID_ARGUMENT`; an unknown profile returns `VS_UNSUPPORTED`; refusals preserve caller storage. |
| `vs_video_capability` | Implemented | Reports unavailable raw video: `available=0`, format `VS_VIDEO_FORMAT_NONE`, width and height zero. These zeros mean unknown or inapplicable metadata; there is no zero-sized Saturn frame or output buffer. Refusals preserve the descriptor. |
| `vs_audio_capability` | Implemented | Reports unavailable raw audio: `available=0`, format `VS_AUDIO_FORMAT_NONE`, channel count and cadence numerator/denominator zero. These zeros mean unknown or inapplicable metadata; no silence, samples, or timing are produced. Refusals preserve the descriptor. |

The implemented status values are `VS_OK`, `VS_INVALID_ARGUMENT`,
`VS_UNSUPPORTED`, `VS_OUT_OF_MEMORY`, `VS_LIMIT_EXCEEDED`, and `VS_OVERFLOW`.
Querying profile or output capabilities takes no instance, advances no guest
time, and changes no lifecycle state. It does not allocate or call host
services.

Callers own successful handles, must pass live handles and valid writable
storage, and must serialize operations on each handle. The API is a source-level
interface with no stable ABI promise. It is not a security boundary or a
sandbox for hostile in-process code. The host owns clocks, files and media
parsing, physical input mapping, presentation devices, and durable writes. The
core does not invoke these host services during its implemented operations.

The executable diagnostic subset is limited to `MOV #imm,Rn`, `MOV Rm,Rn`,
`ADD #imm,Rn`, `MOV.L Rm,@Rn`, `MOV.L @Rm,Rn`, `NOP`, and `SLEEP`. Immediate
arithmetic sign-extends 8-bit values and wraps in unsigned 32-bit registers.
Instruction fetch and longword memory transfers are big-endian; invalid
alignment/range and unknown opcodes publish a sticky guest fault without
partially committing that instruction. `SLEEP` advances its PC and enters a
sticky waiting-for-interrupt stop because this profile has no interrupt source.
The current deterministic order is: validate the complete API request, make
one master instruction-dispatch attempt, charge its synthetic tick, commit its
effects or publish its fault, then evaluate the stop. There are no Phase 3
event sources in this scheduler yet.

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
| Raw video | Describe availability, pixel format, width, height, visible geometry, field/interlace structure, stride, and required byte capacity. Define caller ownership and buffer lifetimes. Check size arithmetic and all capacities before guest advancement or writes; unavailable output never fabricates a frame. |
| Raw audio | Describe availability, sample format, channel count, exact cadence/rate, frames requested or produced, and required byte capacity. Check arithmetic and buffers before advancement or writes; unavailable output never fabricates samples or silence. |
| Media identity and sectors | Keep file access and disc parsing in the host. Identify inserted media and track layout explicitly. Define bounded sector requests by track/address/count, request identity, result bytes and guest-visible errors. Reject malformed, unsupported, short, or out-of-range results without partial output or state mutation. |
| Future-profile reset | Define the reset state and treatment of media, sampled input, pending events, and output buffers for each future profile. The current direct-diagnostic reset behavior is listed in the implemented table above. |
| Eject | Define the absent-media identity and the guest-visible device transition at the current guest-time boundary. A refusal preserves the prior media identity and machine state. The host performs no implicit file operation through the core. |
| Replace media | Validate the full candidate identity/layout and all bounds before changing the current medium. Success replaces identity atomically at a defined guest-time boundary; refusal retains the old identity and all machine/input/output state. |
| Durable backup | Define owned byte format, exact size, version/profile identity, and media/save identity. The host owns durable reads and writes. Invalid import/export requests preserve guest state and caller buffers; a device-level guest failure is reported separately. |
| Opaque snapshots | Keep snapshots distinct from durable backup bytes. Define captured machine/profile/media identity and versioning, serialization ownership, and restore compatibility checks. Validate completely before restore; refusal preserves the current machine and caller buffers. |
| Typed errors and refusal | Distinguish host-request refusal during preflight from an emulated guest/device failure. Refusal consumes zero guest time and preserves machine, media, staged input, and caller buffers. A guest-visible failure may change machine state and reports exact guest time consumed. Validate pointers, sizes, overflow, capacities, profile and replacement candidates before mutation. |

The current header declares diagnostic `load`, `read_memory`, and `advance`
operations. No logical-input, media, sector, durable-backup, or snapshot
function is declared.
