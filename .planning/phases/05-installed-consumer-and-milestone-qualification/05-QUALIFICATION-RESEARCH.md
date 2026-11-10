# Phase 5 Qualification and Playable-Route Research

**Researched:** 2026-11-10  
**Domain:** Native diagnostic qualification and next-milestone route research  
**Confidence:** MEDIUM

## Summary

Phase 5 should qualify only the installed public-consumer proof and the named native diagnostic profiles below. The milestone demonstrates bounded, repeatable guest semantics and synthetic scheduling; it does not demonstrate a bootable or playable Saturn game, hardware timing, retail compatibility, or a stable binary ABI. [VERIFIED: .planning/ROADMAP.md:9-11; docs/api-contract.md:37-41; .planning/REQUIREMENTS.md:49-59] CMake package mechanics are covered in [05-PACKAGE-RESEARCH.md](05-PACKAGE-RESEARCH.md); this note focuses on the truthful qualification boundary and bounded future-route comparison. [VERIFIED: .planning/phases/05-installed-consumer-and-milestone-qualification/05-PACKAGE-RESEARCH.md:1-4]

**Primary recommendation:** Keep this milestone report profile- and host-scoped. Treat Jo Engine and a new authored Yaul game as conditional next-milestone candidates; adopt neither until rights, boot route, and actual guest requirements are reviewed.

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|---|---|---|
| PKG-01 | `DATA_A14CE082_START`“An independent consumer builds and runs against an installed/relocated core using only installed public headers and artifacts outside the source/build trees.”`DATA_A14CE082_END` [VERIFIED: .planning/REQUIREMENTS.md:44] | Package flow and relocation checks are specified separately in 05-PACKAGE-RESEARCH.md. |
| PKG-02 | `DATA_BE329F71_START`“That consumer exercises instance isolation, bounded advance, diagnostic semantics and refusal behavior through the public interface without internal headers or source-tree dependencies.”`DATA_BE329F71_END` [VERIFIED: .planning/REQUIREMENTS.md:45] | Installed consumer evidence is package usability, not Saturn accuracy; retain public behavior and refusal tests. |
| QUAL-01 | `DATA_C4E60A13_START`“A contributor can run the canonical fast check locally, with sanitizer checks where supported and a recorded compiler/host qualification matrix that marks unavailable environments untested.”`DATA_C4E60A13_END` [VERIFIED: .planning/REQUIREMENTS.md:46] | Report the one observed host/compiler/tool tuple below; other tuples remain untested. |
| QUAL-02 | `DATA_D903F624_START`“A maintainer can review a profile-scoped milestone evidence report, known gaps, measured local check critical path and next playable-route research, with publication, license and release authority still explicit.”`DATA_D903F624_END` [VERIFIED: .planning/REQUIREMENTS.md:47] | Use the profile map, limitations, measured local timings, route candidates, and owner stops in this note. |
</phase_requirements>

## Project Constraints (from AGENTS.md)

- Keep portable C as the default and justify dependencies by capability, maintenance, portability, security, and license cost. [VERIFIED: AGENTS.md:29-42]
- Distinguish area/firmware from NTSC/PAL timing; name the machine, boot, media, peripheral, build, and evidence profile behind each support claim. [VERIFIED: AGENTS.md:26-38]
- Keep host file/media parsing outside deterministic guest behavior where practical; bound malformed-media work and preserve refusal postconditions. [VERIFIED: AGENTS.md:35-43]
- Do not commit or redistribute protected firmware, retail content, saves, binaries, or SDK material without documented permission; keep project artifacts free of private paths and identifiers. [VERIFIED: AGENTS.md:43-55]

## Current Qualification Facts

| Profile | Current evidence and exact boundary |
|---|---|
| Direct diagnostic | The source names it `direct-diagnostic`; machine text is `Sega Saturn target; bounded SH-2 diagnostic subset only; hardware unqualified`; revision, area, video timing, and peripherals are each `unqualified`; boot is `direct diagnostic injection (copied images and bounded SH-2 subset; retail IPL/firmware/disc boot unavailable)`; media is `no media support implemented`; boot availability flags are zero. [VERIFIED: src/core.c:50-61] Literal source values: `DATA_65AC190E_START`"direct-diagnostic"; "Sega Saturn target; bounded SH-2 diagnostic subset only; hardware unqualified"; "unqualified"; "unqualified"; "unqualified"; "unqualified"; "direct diagnostic injection (copied images and bounded SH-2 subset; retail IPL/firmware/disc boot unavailable)"; "no media support implemented"; `UINT32_C(0)`; `UINT32_C(0)`; `UINT32_C(0)`.`DATA_65AC190E_END` |
| Shared-machine diagnostic | The source names it `shared-machine-diagnostic`; it adds a bounded dual-SH-2/SCU subset and logical pad latch. Its media is `bounded copied authored blocks through native API; no guest CD device or disc boot`; physical peripherals and hardware remain unqualified. [VERIFIED: src/core.c:347-353] Literal source values: `DATA_7BD041C6_START`"shared-machine-diagnostic"; "Sega Saturn target; bounded dual SH-2 and SCU diagnostic subset; hardware unqualified"; "diagnostic logical pad latch; physical peripherals unqualified"; "bounded copied authored blocks through native API; no guest CD device or disc boot".`DATA_7BD041C6_END` |

Both profiles report unavailable raw A/V; shared-profile VRAM bytes are memory observations, not frames. Revision, area/firmware, and video timing are separate unqualified dimensions; retail IPL, firmware, and disc boot remain unavailable. [VERIFIED: docs/api-contract.md:57-63] `DATA_1E8A43F0_START`“Both profiles report unavailable raw A/V with zero metadata. The VRAM bytes below are memory, not video frames.”`DATA_1E8A43F0_END`

Direct-profile ticks are synthetic instruction-dispatch work, not SH-2 cycles or Saturn timing. The shared runner reports a synthetic tick unit and separate instruction/SCU counts. [VERIFIED: docs/api-contract.md:23; src/headless.c:663-677] `DATA_583CA12B_START`“this is synthetic work accounting, not SH-2 cycles or Saturn timing.”`DATA_583CA12B_END` `DATA_09A7B36D_START`"synthetic_shared_machine_tick"; "instructions"; "scu_transfers".`DATA_09A7B36D_END`

Four backup/snapshot entry points currently refuse valid operations with `VS_UNSUPPORTED`; there is no save capability, durable-write implementation, persistence format, or restore compatibility promise. [VERIFIED: docs/api-contract.md:281-302] `DATA_24E1AD80_START`"VS_UNSUPPORTED" for valid pointers. “There is no required-size negotiation, empty successful artifact, persistence format, save capability, durable-write implementation or restore compatibility promise.”`DATA_24E1AD80_END`

Only one development tuple is recorded: Darwin 25.6.0 arm64, Apple Clang 21.0.0.1, CMake/CTest 4.4.3, and Python 3.14.4. Other OS, architecture, compiler, and Python-version combinations are unqualified/untested. [VERIFIED: tests/fixtures/sh2-diagnostic/README.md:57-59] `DATA_87F2C651_START`“The recorded development host used Darwin 25.6.0 arm64, Apple Clang 21.0.0.1, CMake 4.4.3, CTest 4.4.3, and Python 3.14.4. Other operating systems, architectures, compilers, and Python versions are not qualified by this record.”`DATA_87F2C651_END`

The latest recorded warm canonical check measured 5.45 s native and 7.92 s ASan/UBSan; these are local check timings, not emulation performance. [VERIFIED: .planning/phases/04-bounded-media-and-refusal-safe-lifecycle/04-VALIDATION.md:28-30] `DATA_A0F4E18C_START`“Warm native/sanitizer checks took5.45/7.92seconds, not guest performance evidence.”`DATA_A0F4E18C_END`

Current LibFuturo source/revision remains unverified and no current capability is established. Preserve the field map as unknown and adoption-blocked only; refresh only if a public source and pinned revision become available. [VERIFIED: docs/libfuturo-fit.md:5-18] `DATA_09D3F2A5_START`“Current LibFuturo source and revision are not verified” and “No LibFuturo capability claim is made here without an inspected public source and pinned revision.”`DATA_09D3F2A5_END`

## Qualification Report and Efficiency Guidance

- Report the package’s exact install/relocation result and the independent consumer’s exercised public operations separately from the two profile descriptions above. A successful consumer proves the tested package/API path, not ABI stability, hardware behavior, or playability. [CITED: CMake approach documented in 05-PACKAGE-RESEARCH.md; VERIFIED: include/virtuasaturn/core.h:20-24]
- Keep the canonical `./scripts/check.sh` and supported `./scripts/check.sh --sanitize` paths. Add package-consumer evidence to the existing fast path once; record the new end-to-end time after implementation rather than duplicating build/test runs. [VERIFIED: scripts/check.sh:12-27; .planning/AUTONOMY.md:81-107]
- No hosted/public CI run is authorized by current project decisions. The local reports provide timing only; do not invent CI metrics, add a host matrix, cache, concurrency, or permanent job without a measured value and authority. [VERIFIED: .planning/ROADMAP.md:11,122; .planning/AUTONOMY.md:81-107]
- Automate observable installed-consumer behavior; no human UAT is needed for those paths. Keep hardware execution, firmware/content rights, and untested host qualification explicitly unresolved. [VERIFIED: .planning/phases/04-bounded-media-and-refusal-safe-lifecycle/04-VERIFICATION.md:117-125; .planning/AUTONOMY.md:74-79]

## Next Milestone: Playable-Route Candidates

These are research candidates only. Phase 5 remains current-milestone qualification; choosing a route is a separate next-milestone boundary.

| Candidate | Evidence and trade-off | Unresolved gates before it becomes a plan |
|---|---|---|
| Jo Engine FPS demo or a small original game using Jo Engine | Official site describes a C Saturn engine labeled MIT, documents a sample workflow that builds a CD image and launches an emulator, and identifies a procedural FPS demo whose source ships with samples. The site and repository were inspected; latest release metadata checked is `v2026.2`, commit `5e99944` (2026-11-07), but the demo source is not pinned to that tag here. [CITED: https://www.jo-engine.org/; https://github.com/johannes-fetz/joengine; https://github.com/johannes-fetz/joengine/releases/tag/v2026.2] | The engine’s MIT label does not establish rights for any bundled or separately sourced SGL/SDK code, IP.BIN, BIOS/firmware, individual sample files/assets, or generated binary redistribution. Establish the exact boot route and whether protected firmware is needed; do not treat repository visibility or an engine license as rights to every component. Exact game minimum CPU subset, memory/stack, VDP1/VDP2 operations, CD use, input/SMPC path, and A/V cadence are unmeasured until an exact source revision is reviewed. |
| New VirtuaSaturn-authored silent 2D game with Yaul/libyaul | The official Yaul repository describes an open-source C Saturn development kit with MIT metadata; its README path describes a toolchain and examples submodule. The repo page lists `develop`, while the README inspected was under `master`; no commit revision was pinned. [CITED: https://github.com/yaul-org/libyaul; https://github.com/yaul-org/libyaul/blob/master/README.md] | A silent 2D design is a content/scope option, not current playability or a settled product decision. Pin and audit every toolchain/submodule component, confirm image/IP.BIN/boot and firmware prerequisites, then inspect actual instruction and linker-map requirements, required RAM/devices, VDP path, digital input protocol, and raw video contract. A project-authored game does not settle project license or public-release authority. |

**Recommendation:** Evaluate the Jo Engine demo first in a later source-and-boot audit because it has a documented source/sample and CD-image/emulator path. Keep a new authored Yaul game as an alternate content/toolchain route if the selected candidate's exact component rights or boot path cannot be established. This is a conditional research priority, not a dependency choice, source adoption, or license decision. Change the recommendation only on a pinned source, component-level rights inventory, demonstrated boot route without unpermitted firmware, and a measured hardware/profile requirement map.

## Security and Evidence Limits

- Phase 5 adds no authentication, access control, or cryptography. For the installed boundary, constrain package lookup to the temporary relocated prefix and bound child-process time/output. [CITED: CMake `find_package()` docs at https://cmake.org/cmake/help/latest/command/find_package.html; VERIFIED: 05-PACKAGE-RESEARCH.md:87-90]
- For a future disc route, treat image parsing and metadata as untrusted input; validate bounds before machine mutation and keep host file access outside deterministic execution. [VERIFIED: AGENTS.md:35-43]
- Physical hardware, protected firmware/media/SDK material, and public publication remain owner stops. Do not claim independent hardware truth from another emulator or matching digests. [VERIFIED: .planning/AUTONOMY.md:92-123; .planning/bootstrap/EMULATOR-DNA.md]

| ASVS area | Applies | Phase control |
|---|---|---|
| V2 Authentication / V3 Session / V4 Access Control | No | No identity or session boundary is added. [INFERENCE from phase scope] |
| V5 Input Validation | Yes | Preserve public refusal/bounds tests; constrain package discovery and subprocess limits. [VERIFIED: 05-PACKAGE-RESEARCH.md:87-90] |
| V6 Cryptography | No | No cryptographic feature or secret boundary is added. [INFERENCE from phase scope] |

## Assumptions Log and Open Questions

| Item | Status / change trigger |
|---|---|
| Which next-milestone homebrew candidate is adopted? | Open; neither candidate is downloaded, built, copied, or adopted. Decide only after the source/rights/boot gates above. |
| Firmware and boot route | Unknown; no public candidate evidence reviewed here proves boot without protected firmware. Missing permission remains a stop, not a fallback. |
| Minimum CPU, RAM, device, VDP, input, and A/V needs | Unknown for both candidates until exact source and generated program are inspected. Require disassembly/map-derived needs and a named test profile before implementation scope is fixed. |
| Project license, visibility, publication, release channel, hosted CI | Owner-held and unresolved; this work selects none. [VERIFIED: .planning/AUTONOMY.md:114-125] |
| LibFuturo | Unknown current source/revision; adoption remains blocked only. No capability or mismatch should be inferred. |

## Sources

- Local primary evidence: `src/core.c`, `include/virtuasaturn/core.h`, `docs/api-contract.md`, `docs/libfuturo-fit.md`, phase 1–4 verification/learning/validation records, `README.md`, `.planning/REQUIREMENTS.md`, `.planning/ROADMAP.md`, `.planning/AUTONOMY.md`.
- Jo Engine primary sources: https://www.jo-engine.org/; https://github.com/johannes-fetz/joengine; https://github.com/johannes-fetz/joengine/releases/tag/v2026.2 (tag `v2026.2`, commit `5e99944`).
- Yaul primary sources: https://github.com/yaul-org/libyaul and https://github.com/yaul-org/libyaul/blob/master/README.md (no commit pinned).

**Confidence breakdown:** Current profile and local-check facts HIGH (read from implementation and verification records); installed-package mechanics HIGH in the separate package research; playable-route fit MEDIUM (official candidate sources, but no source audit, build, boot, rights, or hardware evaluation). No human UAT is needed for observable current local paths; hardware, rights, and playability remain unqualified.
