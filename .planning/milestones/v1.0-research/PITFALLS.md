# Domain Pitfalls

**Domain:** Sega Saturn emulation and deterministic core integration  
**Researched:** 2026-11-09  
**Overall confidence:** MEDIUM

Sega developer manuals and bulletins are primary evidence, but the copies linked below are archival mirrors and can vary by revision. Ymir release notes are useful implementation history, not independent hardware measurements. Recommendations that go beyond these sources are labeled as engineering inferences. Recheck a cited manual section and revision before encoding it as a hardware requirement.

## Critical Pitfalls

### 1. Treating the Saturn as two CPU interpreters plus loosely timed devices

**What goes wrong:** The two SH-2s, SCU DMA/DSP, VDPs, sound hardware, SMPC and CD subsystem are advanced independently or synchronized only at frame boundaries. Programs that depend on shared memory visibility, bus waits, interrupt order or a screen-timed event then fail intermittently or appear to work only in synthetic tests.

**Why it happens:** “Two CPUs at 28 MHz” is an attractive simplification. Sega's dual-CPU guide says both SH-2s share external devices and one waits when their external accesses conflict. The SCU mediates CPU, A-bus and B-bus traffic, runs DMA/DSP, and routes interrupts; its documentation describes screen-synchronized events that can occur at a selected dot. These facts make bus and device timing part of the machine behavior, not a presentation detail. [Sega dual-CPU guide](https://www.infochunk.com/saturn/segahtml_en/info/hon/stn28_1.htm), [Sega Overview Manual: SCU](https://www.infochunk.com/saturn/segahtml_en/hard/intr/hon/p03_20.htm).

**Consequences:** CPU-only success can hide ordering bugs that later surface as broken DMA, sound, video, controller or disc behavior. A throughput shortcut may become a scheduler rewrite.

**Prevention:** Start with one canonical guest-time model and explicit scheduling boundaries. Model the two CPUs and relevant device events against shared resources; write down any approximation as an unqualified assumption. Add synchronization, contention, DMA and interrupt diagnostics before broad game testing.

**Detection:** Tests pass only when one SH-2 is disabled; behavior changes with instruction batching or host frame rate; a device interrupt is observed a frame late; CPU count correlates with regressions. Compare traces at named guest-time boundaries, not just end-of-frame screenshots.

**Confidence:** MEDIUM — directly supported by the cited Sega documents; the failure modes are engineering inference.

### 2. Conflating area/firmware admission with NTSC/PAL machine timing

**What goes wrong:** One `region` setting implicitly selects both disc/firmware acceptance and video timing, or a project reports “PAL support” based only on accepting an E-area image.

**Why it happens:** Sales territory and television system often correlate, and older documentation changed area-symbol mappings. Sega STN-31 describes area symbols by shipping territory; the PAL conversion FAQ separately discusses 50 Hz versus 60 Hz cycles, V-blank workload and aspect ratio. Those are related configuration dimensions, not one interchangeable value. [Sega STN-31](https://www.infochunk.com/saturn/segahtml_en/info/hon/stn31.htm), [Sega PAL conversion FAQ](https://docs.exodusemulator.com/Archives/SSDDV25/segahtml/faq/prog/p07_10.htm).

**Consequences:** Wrong boot admission, clock and raster combinations can be bundled into one misleading profile. Video output can look plausible while guest timing and field behavior are wrong.

**Prevention:** Give area-code/firmware policy and video-standard/timing their own profile fields and evidence. Name the exact console/firmware and timing combination. Keep width, raster/field mode, clock relationships, V-blank and host presentation separate in raw output reports.

**Detection:** A test changes its result when only the firmware/area changes; 50/60 Hz is hard-coded from a region label; output dimensions are assumed to be a fixed 320x240; profile names cannot state area and timing independently.

**Confidence:** MEDIUM — Sega primary references establish the separate concepts; the profile design is a recommendation.

### 3. Treating a disc image as a flat, trusted byte array

**What goes wrong:** A CUE/other descriptor and its files are accepted without bounds checks, track/index semantics are discarded, or the core is handed arbitrary offsets as if each sector had one fixed format. Malformed lengths, offsets, track ordering or sector requests can cause overflow, out-of-range reads, unbounded work, incorrect data, or host file I/O leaking into deterministic advancement.

**Why it happens:** A simple ISO boot path hides the Saturn's mixed media model. Sega's disc specification describes Mode 1, XA Mode 2 Form 1/Form 2 and CD-DA, with rules for data/audio areas, track order, gaps and sector ranges. [Sega ST-040 disc format specification](https://antime.kapsi.fi/sega/files/ST-040-R4-051795.pdf), [Sega Saturn disc layout](https://www.infochunk.com/saturn/segahtml_en/prgg/sofg/disc/hon/p02_10.htm).

**Consequences:** Bad metadata can become memory-safety or denial-of-service defects in the host-side parser. A narrow image can pass while ordinary mixed-mode media silently produces wrong boot data or missing audio.

**Prevention:** Keep parsing outside deterministic machine advancement where practical. First choose and document a supported image subset. Validate arithmetic, file extents, track/index ordering, sector mode and sector-range relationships before activating media. Use bounded reads and explicit errors; define eject/replace/failure postconditions and disc identity. Send sector requests across a host/core boundary with deterministic response ordering, not host wall-clock timing.

**Detection:** Integer wrap or allocation depends on descriptor values; a request beyond the final sector reads zero-filled or stale data; unsupported tracks are silently coerced; a failed replacement partly changes active media; repeated runs differ with storage latency.

**Confidence:** MEDIUM — cited Sega sources establish format variety and layout constraints; exploit and determinism risks are engineering inference.

### 4. Mistaking a repeatable result for a correct result

**What goes wrong:** A frame/audio hash, fixed boot screen, or agreement with another emulator is treated as a hardware-accuracy claim. A self-authored diagnostic passes because its expected value was derived from the same implementation or an unverified assumption.

**Why it happens:** Hashes and screenshots are easy to automate. They can establish repeatability or detect a regression, but do not explain what the expected behavior should be. Ymir's official release notes report fixes prompted by subsystem test ROMs, which is useful evidence that narrow tests find bugs, but a maintainer report or cross-emulator agreement is not an independent Saturn oracle. [Ymir releases](https://github.com/ymir-emu/Ymir/releases).

**Consequences:** Stable, internally consistent bugs get promoted into fixtures and support claims. A broad compatibility percentage can mask unsupported or untested profiles.

**Prevention:** Pair hashes with named profile/build/input/time identity and semantic guest-progress assertions. Record the expected-result source per case: a Sega specification invariant, independently reviewed authored expectation, or hardware capture when authorized. Keep host presentation out of raw guest video/audio evidence. Add negative controls for wrong expected results, missing/malformed output, timeout, guest failure and harness failure.

**Detection:** A test passes when output is absent or empty; changing the expected value fails to fail the test; only one emulator supplies both result and oracle; “accuracy” is reported from an image hash alone; skipped evidence is counted as passed.

**Confidence:** MEDIUM — evidence limitations are project policy and test-method reasoning; Ymir release notes are implementation reports, not independent measurements.

### 5. Assuming source license, repository license, or digest clears a fixture

**What goes wrong:** A test ROM, generated binary, screenshot, BIOS/CD Block ROM, sample data or expected output is placed in CI because its repository is public, has a license file, or the file has a known hash.

**Why it happens:** Source, generated artifact, embedded asset and expected result can have different origins and permissions. The official [240p Test Suite repository](https://github.com/ArtemioUrbina/240pTestSuite) says it focuses on 240p/upscaler/video-signal evaluation and identifies GPLv2; that makes it a possible narrow video reference, not a full Saturn conformance suite or automatic permission for every generated artifact in a derivative package. Ymir's notes report using community test ROMs, but do not by themselves establish each ROM's redistribution rights or independent oracle.

**Consequences:** Protected data enters source control or public CI, fixture removals disrupt tests, or the project makes unsupported legal and correctness claims.

**Prevention:** Prefer project-authored diagnostics and source-built fixtures with recorded source, revision, build recipe/toolchain, digest, notices, boot prerequisites, expected-result provenance and use/redistribution permission. Audit source and generated output separately. Keep firmware, commercial tracks, saves and SDK material out of public CI absent documented permission. A digest establishes identity, not authority.

**Detection:** Fixture manifest lacks generated-artifact rights or expected-result source; builds depend on an undocumented BIOS; the binary is downloaded from a release asset without matching its source/build; private or commercial content is checked into CI.

**Confidence:** MEDIUM — repository scope/license and Ymir usage are directly documented; project-specific fixture clearance must still be audited case by case.

## Moderate Pitfalls

### 6. Leaving synthetic boot and retail boot indistinguishable

**What goes wrong:** A direct-load/injected diagnostic or synthetic reset state is described as a retail Saturn boot profile, or a test-only loader silently bypasses firmware, area checks, CD Block authentication and boot-ROM state.

**Why it happens:** Direct loading is an efficient way to test a CPU or device. It answers a narrower question. As one concrete ecosystem example, Ymir's current project README says an IPL BIOS is required and separately describes the CD Block ROM prerequisite for low-level emulation; this implementation report does not define VirtuaSaturn's route, but shows boot prerequisites are a real profile choice. [Ymir README](https://github.com/ymir-emu/Ymir).

**Prevention:** Name each route: for example, synthetic subsystem test, authored diagnostic through a named loader, or retail IPL plus named media profile. State precisely what each bypasses. Use the synthetic route for early component/API proofs if useful, but do not count it as retail boot evidence. A retail boot path must keep the project’s protected-firmware stop in force unless documented rights are available.

**Detection:** Test reports omit loader/firmware identity; pass criteria say only “booted”; direct-loaded code is used to support a claim about cold start or area policy.

**Confidence:** MEDIUM — Ymir documents a BIOS prerequisite; VirtuaSaturn's route remains an unresolved product/profile choice.

### 7. Treating a LibFuturo adapter build as Saturn qualification

**What goes wrong:** A compiling adapter is used to claim a truthful, portable Saturn host contract even though it approximates guest time, drops interlace/color detail, maps disc tracks to a contiguous span, loses eject/swap behavior, or fails to define persistent media and refusal semantics.

**Why it happens:** The local project record describes the reviewed LibFuturo API as experimental and without a Saturn profile; it records bounded advancement and raw outputs but no general disc-track streaming/eject/swap operation. This is a dated project observation, not a current external contract verification. [Project contract notes](../PROJECT.md).

**Prevention:** Recheck the current public contract before implementation depends on it. Map Saturn time, sampling, raw video/audio, sector delivery, media replacement, backup identity, snapshots and failed-operation postconditions. Prove the adapter through a real Saturn core and an independently installed consumer. Keep an internal interface or a documented gap where a mapping is false; do not add a dependency or propose shared changes solely to make an adapter compile.

**Detection:** Adapter tests only call source-tree APIs; timing values are labeled as another machine's ticks; media replacement is impossible or silently resets; output buffers omit profile-relevant data; refused operations mutate state.

**Confidence:** MEDIUM for the dated local contract review; current contract details remain unknown until rechecked.

### 8. Letting the first milestone become either a full-console rewrite or a permanent toy

**What goes wrong:** The first milestone promises retail game compatibility across major subsystems, media formats, regions and peripherals before the scheduler and evidence harness exist; the opposite failure is shipping only synthetic CPU diagnostics with no roadmap to a legal playable path.

**Why it happens:** The Saturn's hardware graph is large, while the owner also wants useful consumer integration and long-term compatibility. Implementing every named device at once delays an end-to-end signal; stopping at synthetic tests abandons the product goal.

**Prevention:** Prefer a small, project-authored diagnostic proof with one named machine/video/area/boot route, bounded run, fixed logical input, semantic result, raw outputs and an independent installed consumer. Be explicit about whether its loader is synthetic or retail. Maintain a next playable, rights-cleared route in the rolling roadmap. Add subsystem diagnostics incrementally, then broaden one dependency slice at a time.

**Detection:** Phase acceptance says “runs games” with no media/firmware/device/build identity; a milestone includes full video, sound, CD, every controller and every region; the roadmap has no consumer-visible playable path after the test runner.

**Confidence:** MEDIUM — sequencing recommendation based on the project’s stated scope and verification dependencies.

### 9. Assuming portable C makes the machine portable

**What goes wrong:** The core depends on signed overflow, implementation-defined shifts, host endianness/alignment, floating-point rounding or host-sized integer widths, so different compilers or architectures produce different guest behavior.

**Why it happens:** C is the owner's preferred starting point for portability, but the language alone does not define every low-level behavior an emulator might accidentally rely on.

**Prevention:** Select the C edition and toolchain from actual supported hosts. Use fixed-width types where available, explicit endian loads/stores, unsigned bit operations with stated widths, and defined arithmetic. Keep compiler extensions and host-specific acceleration behind tested boundaries. Compare deterministic diagnostics across distinct compilers/architectures before calling the core portable.

**Detection:** Sanitizers or alternate compilers change results; struct casts are used for media bytes; shifts use signed values; core output differs by host while profile/input/time are identical.

**Confidence:** MEDIUM — general C portability risk and engineering recommendation; not Saturn-specific.

## Phase-Specific Warnings

| Phase topic | Likely pitfall | Mitigation |
|---|---|---|
| First profile and boot contract | Area, video timing and synthetic/retail boot are collapsed into one vague profile | Name each dimension and state boot prerequisites and bypasses before freezing acceptance criteria |
| Core scheduler and SH-2/SCU | Independent CPU/device loops hide bus waits, DMA and interrupt ordering | Define a shared guest-time model and subsystem diagnostics before broad workloads |
| Disc/media admission | Descriptor parsing or sector requests are unbounded, or mixed-mode details are dropped | Declare a supported subset; validate before activating media; test malformed metadata and refused-operation state preservation |
| Test harness and evidence | Hashes or another emulator become the only oracle; fixture rights are assumed | Use semantic outcomes, provenance per fixture, independent expected values and named negative controls |
| Host/API and LibFuturo fit | Adapter compiles but cannot preserve timing, outputs or disc lifecycle | Recheck contract; document exact mappings/gaps; qualify only through an installed consumer |
| Playable profile and compatibility growth | Scope jumps to broad retail coverage, or synthetic proof never grows into a playable route | Add vertical slices to the rolling roadmap and retain a rights-cleared path as an explicit target |
| Portable C and performance | Host-specific undefined behavior or premature optimization undermines determinism | Establish cross-toolchain correctness first; optimize named correct workloads only |

## Adversarial Review: First Proof Choices

| Route | What it can establish | Main limitation | Recommendation |
|---|---|---|---|
| Project-authored diagnostic with a synthetic/direct-load route | Deterministic component behavior, bounded advancement, semantic reporting and the core/consumer contract with controlled inputs | Bypasses retail IPL, firmware area admission and potentially CD boot/authentication. Its expected result can be self-confirming if not independently specified | Best narrow first proof when it is labeled synthetic and its assertions have independent rationale. Do not call it retail boot qualification |
| Authored diagnostic booted through named IPL and media | A more integrated boot/media path while keeping source and result provenance under project control | Needs a rights-cleared boot route and realistic media/sector delivery; creating the ROM does not automatically clear the boot image or toolchain | Strong next step once the required firmware/media authority and profile are decided |
| Community test ROMs | May cover hard-to-author subsystem edge cases; Ymir release notes report fixes driven by SH-2, CD Block and SMPC test ROMs | Per-ROM source, license, generated binary, prerequisites and oracle need separate audit; results under another emulator do not prove hardware truth | Add only after case-by-case provenance and rights review; keep as supplemental evidence |
| 240p Test Suite | Useful video-signal, display-mode and calibration cases | Its own README scopes it to video/upscaler evaluation and identifies GPLv2; it does not test the full Saturn machine | Optional display-specific reference after licensing and artifact audit, not the primary conformance fixture |
| Retail game smoke test | User-visible evidence that one real software/media path works | Requires protected content handling and has opaque expectations; success does not isolate causes or cover the system | Defer until an authorized, reproducible route exists; use as supplemental integration evidence |

The recommended first proof is intentionally small but not self-validating: keep one authored diagnostic and a synthetic/direct-load route if that is the least obstructed path, while stating what it bypasses and deriving expected semantics from documented behavior or an independent checker. A later retail path needs its own named firmware, area, media and rights evidence. No emulator comparison or digest alone fills that gap.

## Unresolved Owner Gates and Unknowns

- Select the first console/board, area/firmware and NTSC/PAL timing profile; these are not one decision.
- Decide whether the first diagnostic is synthetic/direct-loaded or booted through a rights-cleared firmware/media route. Any protected firmware or commercial fixture remains subject to the explicit owner stop.
- The project's current LibFuturo review is dated; its present contract, Saturn mapping and installed-consumer fit must be rechecked before qualification or dependency decisions.
- The exact first authored diagnostic, independently justified expected results, build toolchain provenance and redistributable output are not yet selected.
- Public repository visibility, license, first publication and release channel remain open owner decisions; research and local work do not resolve them.

## Sources

- Sega, [STN-28 dual-CPU guide](https://www.infochunk.com/saturn/segahtml_en/info/hon/stn28_1.htm) and [Overview Manual SCU section](https://www.infochunk.com/saturn/segahtml_en/hard/intr/hon/p03_20.htm) — primary technical documents in archival mirrors; bus sharing, contention, DMA, interrupts and event timing.
- Sega, [STN-31 area-symbol bulletin](https://www.infochunk.com/saturn/segahtml_en/info/hon/stn31.htm) and [PAL conversion FAQ](https://docs.exodusemulator.com/Archives/SSDDV25/segahtml/faq/prog/p07_10.htm) — primary developer documents in archival mirrors; shipping-area symbols and PAL/NTSC timing concerns.
- Sega, [ST-040 disc-format specification](https://antime.kapsi.fi/sega/files/ST-040-R4-051795.pdf) and [Saturn disc-layout section](https://www.infochunk.com/saturn/segahtml_en/prgg/sofg/disc/hon/p02_10.htm) — primary media-format documents in archival mirrors.
- Ymir, [project README](https://github.com/ymir-emu/Ymir) and [release history](https://github.com/ymir-emu/Ymir/releases) — first-party implementation documentation and maintainer-reported test-driven fixes; not an independent hardware oracle.
- Artemio Urbina, [240p Test Suite repository](https://github.com/ArtemioUrbina/240pTestSuite) — first-party project scope and GPLv2 statement; not full-machine conformance evidence.
- [VirtuaSaturn project record](../PROJECT.md) and [autonomy policy](../AUTONOMY.md) — owner direction, dated LibFuturo review and explicit rights/authority stops.
