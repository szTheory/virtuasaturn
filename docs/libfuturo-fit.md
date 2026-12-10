# LibFuturo fit assessment

## Current evidence and decision

Current LibFuturo source was inspected read-only at public revision **c5d5304**
(2026-12-09): the pinned header, contract and source are the current evidence. The
private checkout path is not recorded. VirtuaSaturn has no LibFuturo dependency, and
this refresh adds no dependency, adapter, vendoring or shared-API change. Adoption
remains owner-gated; this report classifies fit and records proposed extensions only.

## Field mapping

| Field | VirtuaSaturn semantics | Pinned-header evidence (`c5d5304`) | Fit |
|---|---|---|---|
| Currentness | Source-level public contract; no stable binary ABI; profiles selected at build time | Pinned public revision inspected; source-level contract explicitly not a stable binary ABI | Source-level fit; adoption still owner-gated |
| Video | `VS_VIDEO_FORMAT_RGB555_BE` at 320x224: Saturn `B[14:10]`/`G[9:5]`/`R[4:0]`, bit 15 clear | Video enum is `GRAY8`, `RGB24` and `INDEX8`; RGB555 is absent | Gap: RGB555 needs an extension request |
| Audio | S16 stereo with a synthetic 512/1 tick cadence (ticks per frame, not hardware timing) | `LF_AUDIO_S16_NATIVE` interleaved with a rational frame cadence and complete channel groups | Format satisfied; cadence differs |
| Time | Finite guest-time budget in Saturn ticks, exact consumption and deterministic same-tick ordering | `LF_TIME_SYNTHETIC_STEP`, `LF_TIME_FRAME` and `LF_TIME_NES_HALF_MASTER_TICK` exist; no Saturn tick or clock unit | Gap: a Saturn tick/time unit is needed |
| Input | Timestamped `vs_input_event { timestamp, buttons }` batched through `schedule_input` | One `uint32_t` button mask sampled at advance start (`LF_INPUT_AT_ADVANCE_START`); no event timestamps, ports or analog axes | Gap: richer input is absent |
| Media | Bounded tracks and 2048-byte sectors: 1..4 tracks, bounded request/supply/read with identity and guest-visible errors | One `content_data`/size content span per `lf_load_request`; no multi-span, track or sector request/supply API | Gap: multi-span/disc media is absent |
| Profiles | Compiled-in profile enum and static profile table | Static profile IDs and `#if`-selected cores | Satisfied |
| ABI | No stable binary ABI; source-level rebuild | Contract states no stable binary ABI | Satisfied/agree |
| Snapshots | Four persistence calls return `VS_UNSUPPORTED` | Size/capture/restore declared; ordinary validity is the same live instance/profile/build/session, with narrow qualified fresh-process exceptions | LibFuturo present; VirtuaSaturn gap, not a LibFuturo gap |
| Backup | Durable bytes with explicit size, version, profile and save identity, separate from snapshots | Not separately classified by this pinned-header lens | No claim; inspect before any adoption decision |

## Extension requests (proposed, not adopted)

These are proposals to the LibFuturo contract. None is adopted here, and none changes
VirtuaSaturn's dependency, adapter, vendoring or shared-API surface.

1. **RGB555 video.** Add `LF_VIDEO_RGB555_BE` with the documented bit layout (Saturn
   `B[14:10]`/`G[9:5]`/`R[4:0]`, bit 15 clear), bpp, stride and extent; optionally
   RGBA8888 and YUYV. Evidence: the LibFuturo video enum and VirtuaSaturn's
   `VS_VIDEO_FORMAT_RGB555_BE`.
2. **Saturn tick/time unit.** Add a Saturn tick (or generic source-tick) unit with a
   declared rate/ratio, per-call budget, exact consumed/overshoot accounting and
   same-tick ordering. Evidence: the LibFuturo time enum and the VirtuaSaturn advance
   contract.
3. **Richer input.** Extend `lf_input` or add a timestamped `lf_input_event` with a
   device/port id, buttons and analog axes; declare the sampling boundary, multi-device
   ordering and refusal postconditions. Evidence: the LibFuturo input surface and
   VirtuaSaturn's `vs_input_event`.
4. **Multi-span/disc media.** Add a multi-span load (BIOS + ROM + disc), track layout,
   and a bounded sector request/supply/read with identity and guest-visible errors, plus
   atomic insert/eject/replace. Evidence: the LibFuturo load/copy media surface and the
   VirtuaSaturn track/sector contract.

No new snapshot-format request is raised: LibFuturo already declares size/capture/restore
with same-instance identity. The remaining snapshot work is on the VirtuaSaturn side,
where the four persistence calls still return `VS_UNSUPPORTED`.

## Observed native evidence

The project-owned [public C contract](api-contract.md) has local native and ASan/UBSan
evidence for two isolated lifecycle handles, copied diagnostic images, finite direct
dispatch and shared timestamps, guest memory results, copied logical input and one
guest-data SCU transfer. The shared native media channel copies authored metadata and
response bytes, correlates bounded requests and invalidates pending/ready work across
documented lifecycle operations. Distinct backup and snapshot calls return typed
unsupported refusals without modifying caller storage or the tested guest/media
continuation.

The [installed consumer](../tests/installed/consumer.c) exercises those native
operations through a relocated installed header/archive from outside the source and
core build directories. Missing config/archive/header and wrong literal guest
expectation controls fail. [Qualification](qualification.md) records the actual host,
artifact identities, coverage and limits. This proves the tested native integration
path only. It adds no Saturn hardware timing, SCU MMIO, SMPC, guest CD,
firmware/disc boot, raw A/V, durable backup/snapshot format, stable ABI or
untested-host evidence.

The classifications above are current pinned-header evidence, not an adoption decision.
Native package success establishes neither compatibility nor incompatibility, and the
four extension requests remain proposals until a real consumer and an owner decision
justify them.
