# Project Research Summary

**Project:** VirtuaSaturn  
**Domain:** Portable Sega Saturn emulator with a deterministic core and eventual player-facing path  
**Researched:** 2026-11-09  
**Confidence:** MEDIUM

## Executive Summary

VirtuaSaturn is a new emulator project with no implementation or qualified machine profile yet. Established Saturn emulators already provide broad boot, media, input, audio/video, save, and convenience features; a clean C core and evidence-first workflow are only candidate advantages until an independent consumer or adopter demonstrates their value. The research supports beginning with a deliberately narrow, rights-clean machine/API proof rather than promising retail compatibility. The proof should use an authored direct diagnostic, a bounded deterministic run, semantic assertions and an independently built installed consumer.

Keep one serialized machine instance as the authority for integer guest time, shared-bus transactions, device events, logical input sampling, and raw outputs. Keep host clocks, files, physical input, presentation and durable saves outside that machine boundary. ISO C17, CMake 3.21+, and CTest are reasonable starting recommendations, not yet owner decisions. The stack research favors Linux x86-64 with GCC and Clang for an early compiler comparison, while this project is being worked on in macOS; validate natively on macOS first, qualify Linux GCC/Clang when available, and do not assume hosted or public CI before publication authority and fixture rights are settled.

The main risks are a timing model that hides shared-bus ordering, confusing a synthetic diagnostic with retail boot, unbounded or nondeterministic media handling, and overstating evidence or fixture rights. The first milestone must stop at its stated diagnostic profile: it cannot claim retail boot, firmware qualification, or playability. The immediately following milestone should target one end-to-end rights-cleared playable route, with its firmware/boot path, media, machine profile, peripherals, and evidence explicitly named. No protected firmware, commercial content, owner-held files, or physical hardware is a prerequisite for the first proof.

## Key Findings

### Recommended Stack

Use ISO C17 in strict mode, CMake 3.21 or newer, CTest, and initially only the C runtime. This combination supports an explicit C language floor, a small dependency tree, repeatable native builds, and install/export checks through a separate consumer. A small C assertion harness is sufficient initially; compiler sanitizers are useful where supported. Add SDL3 only for a later host front end, and consider a parser fuzzer only after a bounded parser target exists. See [STACK.md](STACK.md).

**Core technologies:**
- ISO C17: portable deterministic machine and source-level API — conservative common baseline; keep to the C11-era feature set and avoid undefined or implementation-specific behavior.
- CMake 3.21+: build, test, install and export — enables a clean downstream consumer check; disable C extensions and require the selected standard.
- CTest: dependency-light test orchestration — pair with small C executables and negative controls; it organizes checks but does not establish Saturn correctness.
- GCC and Clang: compiler comparison — useful for finding portability assumptions; exact supported toolchains and hosts remain to be qualified.

The researched Linux x86-64 first runner is a proposed qualification target, not an existing support claim. Because the active workspace is macOS, make the first native build and installed-consumer validation on macOS. Add Linux GCC and Clang qualification when that environment is available. Hosted CI and public publication remain gated by the owner’s publication decision and rights-cleared fixtures. No license, repository visibility, release channel, or hosted service is selected.

### Expected Features

Broad retail playability eventually requires a named Saturn profile with coherent subsystem timing, user-provided or otherwise authorized firmware, correct track/sector delivery, logical controller input, raw audio/video, internal backup-memory persistence, and reproducible profile-scoped evidence. These features are interdependent and are not acceptance criteria for the first proof.

**Must have for a later playable profile:**
- Named machine, firmware/area admission, video timing, media, peripheral, build and evidence identity — support claims must say exactly what was tested.
- A usable boot/media/input path and raw A/V with stable guest timing — host pacing and presentation must not set guest progress.
- Guest backup memory with explicit host persistence and failure behavior — snapshots and durable saves are separate concerns.
- Bounded media admission and sector delivery — unsupported or malformed inputs must fail clearly without partial state changes.

**Should have as candidate differentiators:**
- A deterministic portable C core with a useful lifecycle, bounded-time, output, media and refusal contract.
- A first-class headless runner, installed consumer example and rights-clean machine-readable evidence.
- Deliberate LibFuturo fit, if a real Saturn consumer can be represented truthfully.

These are hypotheses, not proven market differentiation. Ymir already separates a platform-agnostic core, has headless/debugger work, and reports a compatibility list; Mednafen/Beetle is an established reusable core. Portability or a compiling adapter alone is not a reason to switch. Adopter interviews and independent consumer evidence are missing.

**Defer:**
- Broad retail compatibility, every region/media/peripheral, ST-V, V-Saturn/Hi-Saturn, MPEG/VCD, and extensive format support.
- Save states, rewind, netplay, cloud sync, achievements, cheats, renderer enhancements, JITs, and broad desktop/mobile UI.
- Stable public ABI or mandatory LibFuturo dependency before a real independent consumer proves the contract.
- Protected fixtures in public CI absent documented permission.

### Architecture Approach

Build a canonical single-owner machine with an integer guest-time scheduler and explicit serialized shared-bus transactions. Device code should advance through that scheduler; host work crosses the API as explicit input, sector, or configuration at a defined machine boundary. Parse media outside machine execution, validate candidates before activation, and return typed progress/errors with state-preserving refusal guarantees. Keep semantic guest progress, raw video, raw audio, host presentation and durable backup storage as separate evidence and ownership layers. See [ARCHITECTURE.md](ARCHITECTURE.md).

**Major components:**
1. Public instance/profile API — lifecycle, bounded advance, logical input, caller-owned outputs, media handoff, backup bytes, and typed refusal behavior.
2. Scheduler, buses and machine devices — monotonic integer time, stable same-tick ordering, bus/memory semantics, two SH-2s, SCU, video/audio, SMPC and CD subsystems as explicitly qualified slices.
3. Host media and adapter layer — bounded image parsing and sector supply, physical input mapping, wall-clock pacing, presentation, and durable storage.
4. Headless runner and evidence pipeline — authored diagnostics, fixed inputs and time bounds, semantic assertions, raw-output capture, provenance, negative controls, and a separately installed consumer.

Treat the hybrid event scheduler plus explicit bus transactions as the leading design recommendation, not a settled hardware timing model. The manuals establish that timing and resource interactions matter; exact arbitration, clock ratios, cache behavior and same-tick ordering still require focused research and diagnostics.

### Critical Pitfalls

1. **Independent CPU/device timing or frame-only synchronization** — use one guest-time authority and explicit bus transaction points; test shared memory, contention, DMA and interrupt ordering before broad claims.
2. **Conflating area/firmware admission, video timing and boot route** — name each profile dimension independently. A direct-loaded diagnostic must say what IPL, security, media and area checks it bypasses.
3. **Treating disc media as trusted flat bytes** — parse and bound-check outside the core, preserve supported track semantics, validate before state changes, and define deterministic sector, eject, replacement and refusal behavior.
4. **Mistaking repeatability for correctness** — pair hashes with semantic assertions, profile/build/input/time metadata, independent expected-result rationale, and negative controls. Another emulator is a debugging reference, not hardware truth.
5. **Assuming fixture rights or LibFuturo fit from a license, digest or successful build** — record source and generated-artifact provenance and permission separately; map the current API against actual Saturn timing, output, media, save and failure semantics before adoption.

## Implications for Roadmap

The roadmap should preserve the ambitious emulator goal while making the first milestone bounded and the next milestone product-facing. The first milestone does not require owner-held hardware or protected firmware. It should validate a direct diagnostic machine slice, the host/core boundary, installed consumption, and an early truthful LibFuturo gap review. The next milestone should target a playable route backed by rights-cleared firmware/boot and media; it must not terminate at synthetic diagnostics or API polish.

### Phase 1: Deterministic diagnostic and consumer proof
**Rationale:** The API, evidence harness, and installed consumer are foundational dependencies; a small authored proof can validate their shape without waiting for retail firmware or hardware.  
**Delivers:** One explicitly named direct-diagnostic profile; a narrow interaction slice (for example, SH-2/shared-memory visibility and one SCU interrupt or DMA event); bounded guest-time advancement; typed errors and refusal postconditions; semantic success checks; separate raw outputs where implemented; native macOS build and independently installed consumer. Add a truthful LibFuturo fit table early, rechecking its accessible current contract and recording gaps without requiring a dependency or claiming qualification.  
**Addresses:** Deterministic core contract, authored diagnostic, headless evidence and installed consumer candidates from FEATURES.md.  
**Avoids:** Per-device host threads, frame-only timing, self-validating expected results, unstable API freezing, and synthetic/retail boot confusion. Explicitly report that this phase does not qualify retail IPL, firmware, CD boot, or game playability.

### Phase 2: Rights-cleared playable profile (next milestone target)
**Rationale:** The diagnostic is useful only as a short evidence seam; the stated product goal requires an end-to-end user-visible path immediately afterward. Build along the dependency chain rather than adding unrelated parity features.  
**Delivers:** One named machine/firmware/area/video-timing profile and one rights-cleared playable homebrew/demo route, with an authorized boot path, bounded supported disc/sector profile, minimum required SH-2/SCU and video/audio behavior, deterministic digital-pad sampling, guest backup persistence, and evidence through both the headless runner and installed consumer. User-supplied assets must still be permitted; no protected asset may be published or placed in CI without documented rights. If no authorized firmware/boot route exists, keep that as the explicit owner gate and do not substitute a protected or private fixture or claim a playable profile.
**Uses:** The core contract and consumer boundary from Phase 1; CMake/CTest and native macOS validation, followed by Linux GCC/Clang qualification when available.
**Implements:** Minimum playable slices of scheduler/bus, VDP2 scanout (and VDP1 only as required), SMPC/digital pad, CD Block/SH-1 sector handling, sound, and backup ownership. Keep area admission and NTSC/PAL timing distinct.
**Avoids:** Silent media swaps, unbounded descriptor parsing, unsupported modes silently falling through, and screenshots or emulator comparisons as the sole pass condition.

### Phase 3: Accuracy and profile expansion
**Rationale:** Once there is a repeatable playable baseline, expand one subsystem or profile dimension at a time so new evidence has a stable comparison point.  
**Delivers:** Better SH-2/SCU contention and DMA/interrupt behavior, VDP modes and rendering, CD track/error semantics, sound and peripherals, additional firmware/area/timing combinations, and rights-reviewed diagnostics with explicit provenance. Broader compatibility status should include the tested denominator and known gaps.  
**Addresses:** Remaining table stakes and later machine/media/peripheral profiles.  
**Avoids:** Broad percentages without profile scope, hidden title-specific timing hacks, treating another emulator as a hardware oracle, and unsupported fixture redistribution.

### Phase 4: Host polish, performance and optional integration
**Rationale:** Optimize or add frontend conveniences only after a named correct workload and consumer need exist.  
**Delivers:** Optional SDL3 host front end, measured performance work, broader build targets, and a narrow LibFuturo adapter only if the real API mapping works for a Saturn consumer. Revisit ABI policy only after independent consumption and failure semantics are exercised.  
**Addresses:** Candidate integration value and later user-facing convenience.  
**Avoids:** Adding dependencies, enhancements, JITs, stable ABI promises, or shared API changes merely to make a demo or adapter compile. Hosted/public CI and first publication remain owner-gated.

### Phase Ordering Rationale

- Phase 1 proves the machine/API/evidence seam with authored content before firmware, disc rights or hardware could block local progress.
- Phase 2 must be the next milestone’s outcome: a rights-cleared playable route, not a longer diagnostic-only detour. Its implementation can be decomposed into scheduler, devices, media and boot slices, but the milestone acceptance remains end-to-end.
- Phase 3 depends on a stable named baseline and provenance model; otherwise each additional title or profile creates ambiguous correctness claims.
- Phase 4 depends on raw guest outputs, real consumer feedback and correctness-passing workloads; presentation and optimization stay outside guest-time authority.

### Research Flags

Phases likely needing deeper research during planning:
- **Phase 1:** Current LibFuturo contract and exact lifecycle/time/output/media/error mappings; the project’s review is dated and low confidence. Also select the first diagnostic’s independently justified expected results and precise machine slice.
- **Phase 2:** Exact machine/board, boot and firmware route, rights-cleared firmware/media availability, scheduler clock/arbitration rules, CD Block/SH-1 details, minimum video/audio behavior, and profile dimensions. This is niche hardware with unresolved timing and media details.
- **Phase 3:** Research each selected Saturn subsystem/profile slice against targeted Sega manuals and authorized diagnostics before acceptance criteria are frozen.
- **Phase 4:** Recheck current SDL3/LibFuturo versions and consumer demand when a frontend or adapter is actually scoped.

Phases with standard patterns (skip research-phase):
- **Phase 1 build/package mechanics:** CMake/CTest, sanitizer build configuration, install/export, and a clean consumer project are established patterns; still decide the local macOS commands and supported compiler versions.

## Confidence Assessment

| Area | Confidence | Notes |
|-------|------------|-------|
| Stack | MEDIUM | Official compiler/build documentation supports the recommendations, but C17/toolchain/host choices remain recommendations. Linux-first qualification must be reconciled with the macOS workspace; hosted CI is not authorized by research alone. |
| Features | MEDIUM | Competitor documentation establishes broad current expectations; differentiators and adopter value remain hypotheses without interviews or independent consumer evidence. |
| Architecture | MEDIUM | Sega manuals support the component and timing interactions; exact scheduler, arbitration and profile behavior are inferred and need focused validation. LibFuturo current-fit confidence is LOW. |
| Pitfalls | MEDIUM | Timing, media, evidence and rights concerns are well motivated by primary historical documents and project constraints; fixture-specific rights and selected-profile facts remain open. |

**Overall confidence:** MEDIUM for sequencing and architectural boundaries; LOW for exact timing rules, current LibFuturo fit, legal playable-route availability, and market differentiation.

### Gaps to Address

- First console/board revision, area/firmware admission, video timing, and initial boot route have not been selected; keep these as separate fields and decisions.
- The exact master-time unit, bus arbitration, simultaneous access, cache behavior, and device event ordering need source-backed assumptions and focused diagnostics.
- The first diagnostic’s source build, output provenance, independent expected values, and raw output scope need to be defined.
- A rights-cleared firmware/boot plus playable media route is not yet identified. Carry it as the next milestone target and preserve the explicit owner stop until the route and use rights are documented.
- Recheck LibFuturo’s current public contract; the 2026-11-09 project review is dated, and a compile does not show semantic fit.
- C17 and CMake are research recommendations, not frozen owner decisions. Verify native macOS tooling first and add Linux GCC/Clang qualification when available.
- Public repository visibility, license, first publication and release channel remain open owner decisions. Do not select them in requirements or imply that public hosted CI is already authorized.
- Compatibility benefit versus established cores has not been validated with adopters.

## Sources

### Primary technical and tool documentation
- Sega Saturn Overview Manual: [system configuration](https://www.infochunk.com/saturn/segahtml_en/hard/intr/hon/p02_10.htm), [SCU](https://www.infochunk.com/saturn/segahtml_en/hard/intr/hon/p03_20.htm), [CPU](https://www.infochunk.com/saturn/segahtml_en/hard/intr/hon/p03_10.htm), and [CD-ROM subsystem](https://www.infochunk.com/saturn/segahtml_en/hard/intr/hon/p03_60.htm) — component boundaries and timing context in archival mirrors.
- Sega developer references: [STN-28 dual-CPU guide](https://www.infochunk.com/saturn/segahtml_en/info/hon/stn28_1.htm), [STN-31 area symbols](https://www.infochunk.com/saturn/segahtml_en/info/hon/stn31.htm), [PAL conversion FAQ](https://docs.exodusemulator.com/Archives/SSDDV25/segahtml/faq/prog/p07_10.htm), and [ST-040 disc format](https://antime.kapsi.fi/sega/files/ST-040-R4-051795.pdf).
- Official tool docs: [GCC C status](https://gcc.gnu.org/projects/c-status.html), [Clang C status](https://clang.llvm.org/c_status.html), [MSVC C standard options](https://learn.microsoft.com/en-us/cpp/build/reference/std-specify-language-standard-version), [CMake C_STANDARD](https://cmake.org/cmake/help/latest/prop_tgt/C_STANDARD.html), [CTest](https://cmake.org/cmake/help/latest/guide/tutorial/Testing%20and%20CTest.html), [Clang ASan](https://clang.llvm.org/docs/AddressSanitizer.html), and [LLVM libFuzzer](https://llvm.org/docs/LibFuzzer.html).

### Emulator and fixture documentation (implementation reports, not hardware oracles)
- [Beetle Saturn docs](https://docs.libretro.com/library/beetle_saturn/), [Kronos docs](https://docs.libretro.com/library/kronos/), and [Ymir README](https://github.com/ymir-emu/Ymir/blob/main/README.md), [architecture/contributing guide](https://github.com/ymir-emu/Ymir/blob/main/CONTRIBUTING.md), and [releases](https://github.com/ymir-emu/Ymir/releases) — feature and implementation observations.
- [240p Test Suite repository](https://github.com/ArtemioUrbina/240pTestSuite) — its stated video-test scope and project license; not complete Saturn conformance or automatic rights clearance for every generated artifact.

### Project-local constraints and detailed research
- [Project direction and open decisions](../PROJECT.md), [autonomy and owner stops](../AUTONOMY.md), and [configuration](../config.json).
- Detailed synthesis inputs: [STACK.md](STACK.md), [FEATURES.md](FEATURES.md), [ARCHITECTURE.md](ARCHITECTURE.md), and [PITFALLS.md](PITFALLS.md).

---
*Research completed: 2026-11-09*  
*Ready for roadmap: yes*
