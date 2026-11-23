# LibFuturo fit assessment

## Current evidence and decision

Current LibFuturo source and revision are **not verified** from this project
checkout. No current public source URL or revision is present in the project
materials, so this report does not invent one or treat an earlier checkout
description as current fact.

No LibFuturo capability claim is made here without an inspected public source
and pinned revision. Historical internal observations are excluded from this
public-facing report; a failed source lookup does not establish that an API
feature exists or is absent.

The consequence is an **adoption blocker only**. The native VirtuaSaturn library
and executable have no LibFuturo dependency. Revisit adoption only after current
project-owned source and revision are inspected and a real Saturn consumer can
exercise the mapping. No extension or shared change is proposed here.

## Field mapping

| Field | Saturn core semantics needed | Current public source/revision status | Unknown mapping and adoption consequence |
|---|---|---|---|
| Currentness | Pinned source revision, API lifecycle, and compatibility policy | Unknown; no current public URL or revision recorded | Exact current declarations and revision must be inspected before adoption; adoption remains blocked. |
| Time | Finite guest-time budget in a named Saturn unit, exact consumption, stop reason, and deterministic same-tick ordering | Unknown | Saturn clock mapping, device scheduling, same-time ordering, and stop semantics are unknown; adoption remains blocked. |
| Sector delivery | Host-owned bounded track/sector requests, explicit request/result errors, and exact media identity | Unknown | Whether track metadata and sector requests can be supplied without copying or unbounded work is unknown; adoption remains blocked. |
| Media swap | Explicit insert/eject/replace, atomic candidate validation, and refusal postconditions | Unknown | Current replacement and guest-visible transition semantics are unknown; adoption remains blocked. |
| Input | Logical device state sampled at deterministic guest-time boundaries, independent of physical mapping | Unknown | Supported device topology, event ordering, analog ranges, and sampling boundaries are unknown; adoption remains blocked. |
| Video | Raw format, geometry, visible area, fields/interlace, stride, and caller capacity | Unknown | Current geometry, field representation, palette semantics, capacity/refusal behavior, and Saturn mode fit are unknown; adoption remains blocked. |
| Audio | Raw format, channels, exact cadence, frame counts, and caller capacity | Unknown | VirtuaSaturn profile 5 now exposes S16 stereo, a synthetic 512/1 cadence, a 256-frame FIFO and an all-or-nothing consuming drain, with idle frames until Phase 16 ([audio profile](audio-profile.md)). LibFuturo's current sample formats, cadence, buffering, and refusal/consumption behavior are unknown; adoption remains blocked. |
| Backup | Durable bytes with explicit size, version, profile and save identity, separate from machine snapshots | Unknown | Current persistence format, identity, ownership, and compatibility semantics are unknown; adoption remains blocked. |
| Snapshots | Opaque complete machine-state capture with profile/media identity and transactional restore | Unknown | Current snapshot scope, versioning, restore validation and preservation guarantees are unknown; adoption remains blocked. |

All rows require current source inspection plus a real-consumer test before an
adoption decision. No current capability or incompatibility is established by this report.

## Observed native evidence

The project-owned [public C contract](api-contract.md) now has local native and
ASan/UBSan evidence for two isolated lifecycle handles, copied diagnostic images,
finite direct dispatch and shared timestamps, guest memory results, copied
logical input and one guest-data SCU transfer. The shared native media channel
copies authored metadata and response bytes, correlates bounded requests and
invalidates pending/ready work across documented lifecycle operations. Distinct
backup and snapshot calls return typed unsupported refusals without modifying
caller storage or the tested guest/media continuation.

The [installed consumer](../tests/installed/consumer.c) exercises those native
operations through a relocated installed header/archive from outside the source
and core build directories. Missing config/archive/header and wrong literal
guest expectation controls fail. [Qualification](qualification.md) records the
actual host, artifact identities, coverage and limits. This proves the tested
native integration path only. It adds no Saturn hardware timing, SCU MMIO,
SMPC, guest CD, firmware/disc boot, raw A/V, durable backup/snapshot format,
stable ABI or untested-host evidence.

Every LibFuturo field above remains unknown. Native package success establishes
neither compatibility nor incompatibility and proposes no shared API extension.
Adoption still requires inspected current public source/revision and an actual
consumer mapping.
