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
| `vs_instance_reset` | Implemented | A live non-null handle increments its lifecycle-only `reset_generation`. A null handle returns `VS_INVALID_ARGUMENT` and changes nothing. The unsigned counter wraps modulo 2^64. This is not guest time or a guest reset implementation. |
| `vs_instance_get_state` | Implemented | Copies lifecycle metadata to caller-owned writable storage. A null handle or output pointer returns `VS_INVALID_ARGUMENT`; the output is unchanged on refusal. |
| `vs_instance_destroy` | Implemented | Requires a writable slot containing either `NULL` or a live handle owned by the caller. A null slot is invalid; a null handle is an idempotent success; a live handle is freed and its slot set to `NULL`. It cannot detect a forged, dangling, aliased, or concurrently used handle. |
| `vs_profile_get` | Implemented | Copies the direct-diagnostic profile fields. Text pointers refer to immutable static strings borrowed for the process lifetime. A null output returns `VS_INVALID_ARGUMENT`; an unknown profile returns `VS_UNSUPPORTED`; refusals preserve caller storage. |
| `vs_video_capability` | Implemented | Reports unavailable raw video: `available=0`, format `VS_VIDEO_FORMAT_NONE`, width and height zero. These zeros mean unknown or inapplicable metadata; there is no zero-sized Saturn frame or output buffer. Refusals preserve the descriptor. |
| `vs_audio_capability` | Implemented | Reports unavailable raw audio: `available=0`, format `VS_AUDIO_FORMAT_NONE`, channel count and cadence numerator/denominator zero. These zeros mean unknown or inapplicable metadata; no silence, samples, or timing are produced. Refusals preserve the descriptor. |

`VS_OK`, `VS_INVALID_ARGUMENT`, `VS_UNSUPPORTED`, and `VS_OUT_OF_MEMORY` are the
only implemented status values. Querying profile or output capabilities takes
no instance, advances no guest time, and changes no lifecycle state. It does
not allocate or call host services.

Callers own successful handles, must pass live handles and valid writable
storage, and must serialize operations on each handle. The API is a source-level
interface with no stable ABI promise. It is not a security boundary or a
sandbox for hostile in-process code. The host owns clocks, files and media
parsing, physical input mapping, presentation devices, and durable writes. The
core does not invoke these host services during the implemented lifecycle
operations.

## Future contract requirements

The following behavior must be designed, implemented, and tested by the phases
that own each subsystem before those APIs are declared. A future declaration
must identify its request, result, ownership, errors, and refusal guarantees.

| Operation family | Required contract before implementation |
|---|---|
| Instance, system, and profile | Keep one canonical deterministic machine per instance. Identify system/profile independently from a handle and expose machine, revision, area, video timing, boot, media, and peripheral qualification separately. Profile data is immutable and its lifetime explicit. |
| Bounded guest time | Accept a finite integer guest-time budget in a named machine unit. Return the exact consumed amount and a stop reason (budget exhausted, guest/device stop, or refused request). Validate arithmetic before execution. A refused preflight consumes exactly zero guest time and preserves machine state and outputs. |
| Same-time ordering | Resolve events at the same guest tick with a fixed machine-defined priority and stable per-source order. Host wall-clock or callback arrival order must not decide guest behavior. Publish the concrete priority order and test ties before exposing timed subsystems. |
| Logical input | Accept logical guest input, separate from physical-device mapping. Define when staged values become visible at guest-time boundaries, how simultaneous changes are ordered, and what malformed or unsupported samples preserve. A refusal leaves the prior staged and sampled input unchanged. |
| Raw video | Describe availability, pixel format, width, height, visible geometry, field/interlace structure, stride, and required byte capacity. Define caller ownership and buffer lifetimes. Check size arithmetic and all capacities before guest advancement or writes; unavailable output never fabricates a frame. |
| Raw audio | Describe availability, sample format, channel count, exact cadence/rate, frames requested or produced, and required byte capacity. Check arithmetic and buffers before advancement or writes; unavailable output never fabricates samples or silence. |
| Media identity and sectors | Keep file access and disc parsing in the host. Identify inserted media and track layout explicitly. Define bounded sector requests by track/address/count, request identity, result bytes and guest-visible errors. Reject malformed, unsupported, short, or out-of-range results without partial output or state mutation. |
| Reset | Define the profile reset state and exact treatment of inserted media, sampled input, pending device events, and output buffers. A refused reset changes nothing; a successful reset is applied at a defined guest-time boundary. |
| Eject | Define the absent-media identity and the guest-visible device transition at the current guest-time boundary. A refusal preserves the prior media identity and machine state. The host performs no implicit file operation through the core. |
| Replace media | Validate the full candidate identity/layout and all bounds before changing the current medium. Success replaces identity atomically at a defined guest-time boundary; refusal retains the old identity and all machine/input/output state. |
| Durable backup | Define owned byte format, exact size, version/profile identity, and media/save identity. The host owns durable reads and writes. Invalid import/export requests preserve guest state and caller buffers; a device-level guest failure is reported separately. |
| Opaque snapshots | Keep snapshots distinct from durable backup bytes. Define captured machine/profile/media identity and versioning, serialization ownership, and restore compatibility checks. Validate completely before restore; refusal preserves the current machine and caller buffers. |
| Typed errors and refusal | Distinguish host-request refusal during preflight from an emulated guest/device failure. Refusal consumes zero guest time and preserves machine, media, staged input, and caller buffers. A guest-visible failure may change machine state and reports exact guest time consumed. Validate pointers, sizes, overflow, capacities, profile and replacement candidates before mutation. |

No future time, input, media, sector, backup, or snapshot function is declared
in the current header.
