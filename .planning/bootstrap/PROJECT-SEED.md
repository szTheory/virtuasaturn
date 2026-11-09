# Project idea: VirtuaSaturn

## What to build

Build a high-quality, accurate, deterministic and useful Sega Saturn emulator
under the owner-selected working name **VirtuaSaturn**. Keep support claims
tied to explicit console, region, boot, media, accessory, build, and evidence
profiles. Aim for a clean public core API, portable host integrations, a
small justified dependency surface, and fast automated engineering feedback.
This is GSD kickoff input, not a final hardware specification, product
differentiator, compatibility promise, implementation design, API/ABI, license,
or first-milestone decision. The name is not trademark clearance.

Existing Saturn emulators are established. GSD should identify VirtuaSaturn's
concrete value beside current options instead of claiming an unserved market.
A clean deterministic API and deliberate LibFuturo fit are owner-requested
design priorities; whether they produce a distinct adopter benefit remains to
be demonstrated.

## North Star

- Emulate the Sega Saturn faithfully across explicitly named retail system,
  firmware/boot, area/region, video timing, media, and peripheral profiles.
- Make the two SH-2s, SCU, VDP1, VDP2, SCSP/audio CPU, CD subsystem, SMPC,
  memory, interrupts, and device interaction deterministic and observable at
  useful machine-time boundaries.
- Keep one canonical machine implementation separate from host clocks,
  filesystems, physical input mapping, presentation, and durable storage.
- Define and evolve a clear host/core API early. Consider the current
  LibFuturo contract from the start, but prove its Saturn fit with a real
  core and independent installed consumer before adoption or shared-contract
  changes.
- Make media loading, boot policy, test fixtures, recovery, security and
  integration repeatable and rights-aware.
- Aim for strong performance without changing correct results. Measure named
  workloads after establishing a repeatable correctness baseline.
- Keep the long-term system goal ambitious while sequencing accurate,
  independently verifiable slices. A narrow initial profile is not the
  feature ceiling.

## Product and machine questions for GSD

Keep the retail Sega Saturn as the baseline system. Explicitly distinguish
licensed V-Saturn/Hi-Saturn variants and the ST-V arcade platform; they are not
automatically in baseline scope. Research and decide:

- Console model and board/revision profile; whether retail firmware variants
  are configuration or separate qualification targets.
- Area/region symbols (including J, T, U and E), firmware/area-code admission,
  language, NTSC/PAL video timing, pixel modes, field behavior and exact clock
  relationships. Region locking and video timing are separate dimensions.
- Dual SH-2 behavior and shared memory; SCU DSP, DMA and interrupts; VDP1
  drawing and VDP2 backgrounds/scanout; SCSP, its sound CPU and sample
  behavior; SH-1/CD Block and SMPC operation; bus arbitration and device
  scheduling.
- Rights-clean, reproducible boot and diagnostic paths. Do not assume that a
  firmware image, a development target, or one region's boot ROM represents
  all production systems.
- Disc/container support and its semantic boundary: cue sheets and mixed-mode
  tracks, sector reads, subchannel needs, CD-DA/XA/audio behavior, playlists,
  eject/replace, and malformed or unsupported inputs. Decide which image
  formats to support rather than inheriting another emulator's list.
- Controller ports and SMPC device protocols: digital pads, analog 3D pad,
  multi-tap, mouse, keyboard, twin stick, racing controller, light gun and
  others. State what is in the first profile and what is deferred.
- Expansion and cartridge devices as distinct types: 1 MB/4 MB work-RAM
  cartridges, backup memory, game-ROM cartridges and optional MPEG/VCD
  hardware. Do not model these as one generic cartridge toggle.
- Guest saves versus snapshots; internal/external backup-memory identity and extents,
  import/export, recovery and refused-operation behavior.
- Language/build system: the owner prefers portable C for emulator/core
  code. Select the C edition and toolchain from evidence; revisit Rust or C++
  only if a concrete requirement shows C is inadequate.
- Core/API shape, host adapter, headless runner, package and installed
  consumer; supported hosts, dependencies and threat model; LibFuturo fit and
  any truthful API gap.
- Product value beside established emulators; performance targets; fixture
  admission and independent evidence.
- License, repository visibility, first public publication, release channel,
  and versioning.

Do not promise all regions, revisions, firmware, peripherals, expansion carts,
MPEG support, every disc format, every title, or ST-V in the initial release.
Record what is deferred and what evidence would promote it.

## Suggested first proof to evaluate

Consider a narrow retail Saturn profile with an explicit region/video/boot
configuration, a rights-cleared source-built or authored diagnostic, a
deterministic headless runner, fixed logical input, bounded guest work,
machine-readable semantic results, and separate raw video/audio capture. Prove
a public API through an independent consumer installed outside the source
tree. Include media admission/refusal and a realistic plan for disc-sector
access. Then evaluate an adapter against current LibFuturo and document exact
fit gaps.

This is a candidate sequence, not a selected first milestone. An early boot,
test-suite pass, frame hash, or agreement with another emulator does not prove
broad compatibility or hardware accuracy. Include a playable, rights-cleared
path in the rolling roadmap so verification work does not become the product's
only visible outcome.

## Core, media, host and LibFuturo

Keep a canonical deterministic Saturn machine. The host owns file selection,
disc-image parsing or media transport, wall-clock pacing, physical input
mapping, UI, A/V devices, and durable-save policy. Whether disc parsing lives
in a separate portable library or host utility is open. Define how the core
requests sectors and handles latency, errors, eject/replace, audio tracks and
media identity without allowing host time or file I/O to leak into deterministic
machine execution.

LibFuturo is experimental and currently has no Saturn profile. Its contract
provides opaque instances, profile/configuration lookup, logical input,
bounded advancement, caller-owned output buffers, profile-defined persistence
and optional snapshots, but its current media contract is a bounded contiguous
content span and it exposes no general disc-track streaming or swap operation.
Those are dated observations from the current contract review; recheck before
using them. Map Saturn time units, input sampling, display geometry/palette,
audio cadence, disc delivery, backup media and snapshot semantics against the
contract. Do not force a false mapping, silently discard Saturn behavior, or
assume that an adapter compile qualifies a product route. Any shared-contract
extension needs a concrete Saturn consumer and a narrowly stated reason.

The host/core boundary is not an ABI or security sandbox. Keep untrusted media
parsing bounded and validate content before mutating an active instance.
Specify the postconditions of failed load, eject, replacement, advance and
snapshot operations.

## Evidence and fixture handling

Prefer original authored diagnostics or per-case audited, pinned test sources.
The 240p Test Suite can help with display-mode/input smoke checks, but its
upstream identifies GPLv2 terms and its stated purpose is display evaluation;
it is not a complete Saturn conformance suite. Ymir release notes identify
community SH-2, CD Block, SMPC and VDP2 test ROMs; inspect their source,
license, generated binaries, boot prerequisites and expected-value provenance
before use. A repository license does not automatically clear generated
ROMs, screenshots, audio, fonts or embedded third-party assets. Keep BIOS,
CD Block ROM, commercial discs/tracks, saves and proprietary SDK files out of
the source tree and public CI unless documented permission applies.

## Still open

VirtuaSaturn's specific adopter value; first console/model and area/video
profile; boot/firmware route; CPU/device scheduling precision; VDP1/VDP2 and
audio behavior; disc format and sector API; CD-DA/XA treatment; input sampling
and device set; cartridge/backup profiles; fixture rights and result oracle;
language/build system; API/ABI evolution policy; LibFuturo adoption or changes;
host/package/platforms; security and performance targets; license, visibility,
publication, release channel, and first milestone remain open.

Keep owner direction, primary-document facts, community references,
implementation observations, historical reports, measured results, inference,
recommendation and unknowns distinct.
