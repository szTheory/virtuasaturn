# Native API contract

This document separates the source API implemented by the current library from
the requirements for future time, input, media, output, and persistence APIs.
The future rows are design constraints; they are not declarations or shipped
behavior.

## Implemented declarations

The exact public declarations are in [`include/virtuasaturn/core.h`](../include/virtuasaturn/core.h):

The execution rows in this table describe the legacy direct profile. The shared
profile's additional operations and distinct timestamp accounting follow below;
create/reset/query/destroy support both profiles.

| Declaration | Status | Contract |
|---|---|---|
| `vs_instance_create` | Implemented | Creates one independent opaque lifecycle handle for either `VS_PROFILE_DIRECT_DIAGNOSTIC` or `VS_PROFILE_SHARED_DIAGNOSTIC`. `out_instance` must be writable and initially `NULL`. A null output pointer or occupied slot returns `VS_INVALID_ARGUMENT`; an unknown profile returns `VS_UNSUPPORTED`; allocation failure returns `VS_OUT_OF_MEMORY`. Every refusal leaves the output slot unchanged. Success publishes the handle only after initialization. |
| `vs_instance_reset` | Implemented | A live handle clears diagnostic memory, registers, PC, loaded-image state, wait/fault state and diagnostic ticks, then increments `reset_generation`. A null handle returns `VS_INVALID_ARGUMENT` and changes nothing. The unsigned generation counter wraps modulo 2^64; it is lifecycle metadata, not guest time. |
| `vs_instance_get_state` | Implemented | Copies lifecycle metadata to caller-owned writable storage. A null handle or output pointer returns `VS_INVALID_ARGUMENT`; the output is unchanged on refusal. |
| `vs_instance_load` | Implemented | Copies a nonempty, even-sized image of at most 4096 bytes into the 4096-byte diagnostic memory window. The caller keeps `bytes` readable for the call only; the core retains no caller pointer. The load address and entry must be even, and the entry must cover a full instruction inside the image. All bounds are checked before mutation. Success clears memory/registers/time/fault/wait, copies the image and starts at the entry while preserving `reset_generation`. Invalid arguments leave the prior runnable machine unchanged; an image over the named capacity returns `VS_LIMIT_EXCEEDED`. |
| `vs_instance_read_memory` | Implemented | Copies a valid byte range from private diagnostic memory. A null destination is allowed only for a valid zero-length read. Address/range and pointer errors return `VS_INVALID_ARGUMENT`; invalid requests write no caller bytes and change no machine state. Reads are byte-exact; guest longwords use big-endian layout. |
| `vs_instance_advance` | Implemented | Accepts a request of at most 4096 diagnostic-dispatch ticks per call. Every attempted instruction, including an unsupported opcode or memory fault, consumes one tick; this is synthetic work accounting, not SH-2 cycles or Saturn timing. Full-request cumulative overflow is checked before any state or result mutation and returns `VS_OVERFLOW`; oversized budgets return `VS_LIMIT_EXCEEDED`. Other preflight refusals return a `vs_status` and preserve the result. A valid request returns exact requested/consumed/total ticks and a stop reason: budget exhausted, no image, waiting for interrupt, or guest fault. Zero budget is a valid no-op; positive work without an image reports `NO_IMAGE` with zero consumption. Waiting and fault stops are sticky and consume zero on later calls. Guest faults return `VS_OK` with typed cause and explicit PC/opcode/address validity flags; earlier committed instructions remain observable. |
| `vs_instance_destroy` | Implemented | Requires a writable slot containing either `NULL` or a live handle owned by the caller. A null slot is invalid; a null handle is an idempotent success; a live handle is freed and its slot set to `NULL`. It cannot detect a forged, dangling, aliased, or concurrently used handle. |
| `vs_profile_get` | Implemented | Copies the requested named diagnostic profile fields. Text pointers refer to immutable static strings borrowed for the process lifetime. A null output returns `VS_INVALID_ARGUMENT`; an unknown profile returns `VS_UNSUPPORTED`; refusals preserve caller storage. |
| `vs_video_capability` | Implemented | Reports unavailable raw video: `available=0`, format `VS_VIDEO_FORMAT_NONE`, width and height zero. These zeros mean unknown or inapplicable metadata; there is no zero-sized Saturn frame or output buffer. Refusals preserve the descriptor. |
| `vs_audio_capability` | Implemented | Reports unavailable raw audio: `available=0`, format `VS_AUDIO_FORMAT_NONE`, channel count and cadence numerator/denominator zero. These zeros mean unknown or inapplicable metadata; no silence, samples, or timing are produced. Refusals preserve the descriptor. |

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

The direct-diagnostic executable subset is limited to `MOV #imm,Rn`, `MOV Rm,Rn`,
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
is per call. The added fields are all zero for the direct profile. A shared
fault identifies master 0 or slave 1 only when `fault_cpu_valid` is set.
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
to calculate expected bytes. Local test execution is authorized; project
license, redistribution and publication remain undecided. Passing these checks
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
operations plus the shared load and logical-input/SCU admission declarations.
The native authored-media and four explicit unsupported persistence functions
above are also declared. Future guest CD and positive backup/snapshot support
must define formats, device behavior and compatibility before claiming them.
