# Phase 1: Executable Instance and Profile Contract - Research

**Researched:** 2026-11-09  
**Domain:** Portable C lifecycle API, native build and truthful emulator profile contract  
**Confidence:** MEDIUM

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

### Profile honesty
- **D-01:** Use a named direct-diagnostic profile whose machine/revision assumptions, area, video timing, boot, media and peripheral dimensions remain separate. Unqualified dimensions are labeled unqualified. Retail IPL, firmware and disc boot are unavailable; do not claim a retail board or timing profile from lifecycle tests.

### Executable core boundary
- **D-02:** Portable C is owner direction. Validate C17, CMake and CTest recommendations against the available native macOS toolchain, keep runtime dependencies to the C library initially, and provide one canonical local check command.
- **D-03:** A static native core exposes opaque independent instances with create/reset/destroy and queryable state sufficient to verify reset/isolation. Host owns files, clocks, presentation, physical input and durable writes. No global mutable guest state or host callbacks during lifecycle operations.

### Truthful public contract
- **D-04:** Define lifecycle/profile, finite-time/input sampling, raw A/V, media/reset/eject/replace, backup/snapshot and typed-error/refusal behavior before public interface freeze. Distinguish implemented entry points from future contract descriptions. Unsupported operations must preserve specified guest state and caller outputs; unavailable A/V must never fabricate pixels or samples.

### LibFuturo evidence
- **D-05:** Record a field-level mapping for time, media/sector requests/swap, input, video, audio, backup and snapshots. Cite public current sources when accessible, label the bootstrap contract description dated and unverified for currentness, and leave adoption blocked if the current contract cannot be verified. No dependency or shared change is needed for native Phase 1.

### the agent's Discretion
- Concrete C names/layouts, allocation strategy, test mechanism, build script, error enumeration and documentation structure are reversible implementation choices.
- Select minimal observational state without exposing future CPU internals or inventing executed guest time. No published ABI promise.

### Deferred Ideas (OUT OF SCOPE)

SH-2 execution and bounded guest time (Phase 2), dual CPU/SCU/input evidence (Phase 3), media lifecycle/backup refusals (Phase 4), full relocated installed consumer (Phase 5), playable content (next milestone). No new scope was added.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| PROF-01 | “A developer can identify the initial diagnostic profile with separate machine/revision assumptions, area, video timing, boot route, media and peripheral fields; unsupported dimensions are explicit.” [VERIFIED: `.planning/REQUIREMENTS.md:12-12`] | Keep each profile dimension independently queryable and label unknown/unqualified values instead of inferring them from a lifecycle smoke. |
| PROF-02 | “A developer can distinguish direct diagnostic injection from retail IPL, firmware and disc boot in every result and support statement.” [VERIFIED: `.planning/REQUIREMENTS.md:13-13`] | Add an explicit boot-route field and repeat it in smoke output; report retail IPL/firmware/disc boot unavailable. |
| API-01 | “An integrator can inspect a documented instance/lifecycle, system/profile, media, input sampling, bounded time, raw output, reset/eject/replace and error contract with refusal postconditions before interface freeze.” [VERIFIED: `.planning/REQUIREMENTS.md:15-15`] | Document implemented lifecycle calls separately from deferred operation contracts and specify state/output preservation on refusal. |
| FIT-01 | “An integrator can read a field-by-field LibFuturo fit report covering currentness, time, media/sector delivery/swap, input, video, audio, backup and snapshots; unavailable current sources are explicitly blocking adoption, not native-core work.” [VERIFIED: `.planning/REQUIREMENTS.md:16-16`] | Provide a table for all fields; mark current mapping unknown where no current public source was located, and keep native work independent. |
| BUILD-01 | “A contributor can build and run the dependency-light C core and headless diagnostic with one documented local command on the available native host; language edition, tool versions and unqualified hosts are explicit.” [VERIFIED: `.planning/REQUIREMENTS.md:20-20`] | Use local Apple Clang/CMake/CTest and a single wrapper command; mark non-macOS hosts unqualified. |
| CORE-01 | “A caller can create two isolated machine instances, reset and destroy them without shared mutable guest state or host I/O in machine execution.” [VERIFIED: `.planning/REQUIREMENTS.md:21-21`] | Keep all mutable lifecycle state inside an opaque allocated instance; smoke-test independent reset observations, and state that no guest execution is in this phase. |
| OUT-01 | “A caller can inspect raw video geometry/format and audio cadence/format capabilities, with unimplemented outputs explicitly unavailable rather than fabricated as Saturn output.” [VERIFIED: `.planning/REQUIREMENTS.md:36-36`] | Report video and audio capability as unavailable with no sample/frame buffers or invented timing values. |
</phase_requirements>

## Project Constraints (from AGENTS.md)

- Keep the exact project name: “The owner selected **VirtuaSaturn** as the working name for a Sega Saturn emulator. Keep this spelling. It is not trademark clearance.” [VERIFIED: `AGENTS.md:12-13`]
- Preserve broad portability, but choose the C edition/toolchain from evidence: “Prefer portable C for the emulator/core. The owner values broad architecture portability; choose the C edition and toolchain from evidence, and revisit Rust or C++ only if a concrete project requirement shows C is inadequate.” [VERIFIED: `AGENTS.md:38-40`]
- Treat LibFuturo as a design input and do not make adoption a prerequisite: “do not assume adoption, stable ABI, security isolation, or make it a required dependency before a real consumer demonstrates fit.” [VERIFIED: `AGENTS.md:23-26`]
- Keep machine behavior separate from host services: “Keep one canonical deterministic machine separate from host clocks, files, physical input mapping, presentation devices, and durable storage.” [VERIFIED: `AGENTS.md:27-31`]
- Keep area and timing distinct: “Saturn regions and firmware/area-code behavior are not the same thing as NTSC/PAL video timing.” [VERIFIED: `AGENTS.md:32-34`]
- Keep the initial dependency tree small and account for rights: “Prefer a small dependency tree.” and “Do not commit or redistribute protected content or use it in public CI without documented permission.” [VERIFIED: `AGENTS.md:41-47`]
- Keep this repo self-contained and public docs usable without private context: “Public docs must cite public sources directly and work without private context.” [VERIFIED: `AGENTS.md:64-67`]

## Summary

Phase 1 should deliver a small static C library, a headless lifecycle smoke executable, a public profile query and unavailable A/V capability queries. Keep machine state opaque and per-instance. A named profile should expose machine/revision assumptions, area, video timing, boot route, media and peripheral status as separate facts. The only supported route is a direct diagnostic profile; its lifecycle smoke does not execute guest instructions or qualify retail boot. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:10-24`; `.planning/ROADMAP.md:27-31`]

The available host satisfies the proposed C17/CMake/CTest setup: Apple Clang accepts strict C17 syntax, and CMake/CTest are installed at 4.4.3. Official CMake docs support C17 target mode from 3.21 and explain how to avoid silent standard fallback. Use `include(CTest)`/`add_test()` and a single local wrapper that configures, builds, and invokes CTest. [VERIFIED: local tool probe; CMake [`C_STANDARD`](https://cmake.org/cmake/help/v4.4/prop_tgt/C_STANDARD.html), [`C_STANDARD_REQUIRED`](https://cmake.org/cmake/help/v4.4/prop_tgt/C_STANDARD_REQUIRED.html), and [`CTest`](https://cmake.org/cmake/help/v4.4/module/CTest.html) docs]

**Primary recommendation:** Start with C17, CMake, CTest, a static core, and libc only. Keep implemented lifecycle and capability-query entry points small. Document time/input/media/persistence/snapshot semantics as future contract only, with explicit refusal postconditions. Leave LibFuturo adoption blocked until a current public contract can be inspected. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:20-31`; CMake and Kitware docs above; public LibFuturo currentness remains unknown]

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Profile and instance lifecycle | API / Backend | — | The C core owns profile truth, independent mutable instance state, reset and destruction; no frontend exists in this phase. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:19-24`] |
| A/V availability reporting | API / Backend | Browser / Client (future host) | The core reports raw capability; a later host may present output only after it exists. [VERIFIED: `.planning/REQUIREMENTS.md:36-36`] |
| Files, clocks, physical input, presentation and durable storage | Browser / Client (host adapter) | API / Backend | The host owns these services; lifecycle operations must not call into them. [VERIFIED: `AGENTS.md:27-31`] |
| LibFuturo fit | API / Backend | — | The report maps external contract fields to the core boundary; it does not introduce a dependency. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:26-27`] |

## Standard Stack

### Core

| Library / Tool | Version | Purpose | Why Standard |
|----------------|---------|---------|--------------|
| ISO C | C17 / ISO/IEC 9899:2018 | Portable native core and source-level API | Project stack research recommends C17; the WG14 project record lists C17 as ISO/IEC 9899:2018. Local Apple Clang passed a strict C17 syntax probe. [CITED: [WG14 project record](https://www9.open-std.org/JTC1/SC22/WG14/www/projects.html); VERIFIED: local tool probe; `.planning/research/STACK.md:10-24`] |
| CMake | Minimum 3.21; installed 4.4.3 | Build static core and smoke executable | CMake documents C17 support from 3.21; set the standard as required to prevent fallback. [CITED: [C_STANDARD](https://cmake.org/cmake/help/v4.4/prop_tgt/C_STANDARD.html), [C_STANDARD_REQUIRED](https://cmake.org/cmake/help/v4.4/prop_tgt/C_STANDARD_REQUIRED.html); VERIFIED: local tool probe] |
| CTest | Bundled with installed CMake 4.4.3 | Register and run lifecycle smoke | Kitware’s CTest module enables test discovery when included and supports named tests; `ctest --test-dir build --output-on-failure` is an appropriate local runner. [CITED: [CTest module](https://cmake.org/cmake/help/v4.4/module/CTest.html), [CTest tutorial](https://cmake.org/cmake/help/v4.4/guide/tutorial/Testing%20and%20CTest.html); VERIFIED: local tool probe] |
| C standard library | Host C runtime | Integer types, allocation and ordinary runtime | The phase decision says “keep runtime dependencies to the C library initially.” [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:20-20`] |

### Supporting

| Library / Tool | Version | Purpose | When to Use |
|----------------|---------|---------|-------------|
| Apple Clang (`cc`) | 21.0.0.1, observed locally | Native compiler | Use for this phase’s macOS-first build; other compilers/hosts remain unqualified. [VERIFIED: local tool probe; `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:63-67`] |

### Alternatives Considered

| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| C17 | C11 | C11 is a fallback if a later target toolchain lacks C17, but the available native compiler accepts C17 and CMake supports C17 from 3.21. [CITED: [C_STANDARD](https://cmake.org/cmake/help/v4.4/prop_tgt/C_STANDARD.html); VERIFIED: local tool probe] |
| CMake + CTest | Meson or a custom Makefile | Both can build a small C library; CMake/CTest are already available and match the project’s install/export direction without adding a runtime dependency. A custom Makefile would duplicate build/test orchestration. [VERIFIED: local tool probe; `.planning/research/STACK.md:82-92`] |
| Static library | Shared library | Static linking avoids making an early shared-library ABI promise; the phase explicitly says “No published ABI promise.” [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:29-31`; `.planning/research/STACK.md:92-92`] |

**Installation:** None. No external packages are needed; use the platform C runtime. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:20-21`]

## Package Legitimacy Audit

Not applicable: this phase does not install external packages. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:20-21`]

## Architecture Patterns

### System Architecture Diagram

```mermaid
flowchart LR
  Host[Headless smoke / caller] -->|profile ID| Query[Profile and capability queries]
  Host -->|create / reset / destroy| API[Opaque C lifecycle API]
  API --> State[Per-instance lifecycle state]
  State -->|state snapshot| Host
  Query -->|named profile; A/V unavailable| Host
  State -. no guest execution in Phase 1 .-> Future[Later guest-time machine]
```

This phase’s only data path is a caller selecting and inspecting a named profile, creating an instance, checking its lifecycle state, resetting it, and destroying it. No media parser, guest execution, host I/O, or A/V sample path belongs in the smoke. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:7-10,19-24`]

### Recommended Project Structure

Suggested minimal layout; these paths are planning recommendations, not files that currently exist. [ASSUMED]

```text
CMakeLists.txt
include/virtuasaturn/core.h     # opaque instance and public profile/capability types
src/core.c                     # per-instance lifecycle state
src/profile.c                  # immutable direct-diagnostic profile metadata
src/headless.c                 # lifecycle smoke entry point
tests/lifecycle_smoke.c        # instance isolation and reset assertions
docs/api-contract.md           # implemented vs future operation contracts
docs/libfuturo-fit.md          # field-by-field fit and unknowns
scripts/check.sh               # one configure/build/CTest command
```

### Pattern 1: Opaque instances and immutable profile metadata

**What:** Keep the instance struct private to the core. Expose a profile query returning immutable profile metadata and lifecycle functions that take an instance handle. Allocate mutable state per instance; keep no global mutable guest state. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:19-24`]

**When to use:** Every host integration and headless smoke. A later installed consumer should use this public header, but Phase 5 owns the full relocated package proof. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:59-60`; `.planning/ROADMAP.md:17,27-31`]

**Proposed source-level sketch:** names and values below are reversible design choices, not locked declarations. No stable ABI is claimed. [ASSUMED]

```c
typedef struct vs_instance vs_instance;

typedef enum {
    VS_OK = 0,
    VS_INVALID_ARGUMENT,
    VS_UNSUPPORTED,
    VS_OUT_OF_MEMORY
} vs_result;

typedef struct {
    const char *id;
    const char *machine_revision;
    const char *area;
    const char *video_timing;
    const char *boot_route;
    const char *media;
    const char *peripherals;
} vs_profile_info;

typedef struct {
    uint64_t reset_epoch; /* lifecycle observation; never guest time */
} vs_instance_state;

typedef struct {
    bool available;
    uint32_t format; /* NONE when unavailable */
} vs_output_capability;

vs_result vs_profile_get(uint32_t profile_id, const vs_profile_info **out);
vs_result vs_instance_create(uint32_t profile_id, vs_instance **out);
vs_result vs_instance_reset(vs_instance *instance);
vs_result vs_instance_get_state(const vs_instance *instance,
                                vs_instance_state *out);
void vs_instance_destroy(vs_instance *instance);
vs_result vs_video_capability(const vs_instance *instance,
                              vs_output_capability *out);
vs_result vs_audio_capability(const vs_instance *instance,
                              vs_output_capability *out);
```

**Contract details to specify alongside the header:** successful creation returns an independent opaque handle; failed creation leaves a valid `out` pointer set to `NULL`; reset restores the profile’s initial lifecycle state and increments an instance-local reset observation; destruction releases only that instance. A capability query may succeed with `available == false` and `format == NONE`; it must not return dimensions, cadence, samples, or pixels. Invalid/unsupported calls leave instance state and caller outputs unchanged. [ASSUMED]

The `reset_epoch` can show that resetting one current instance does not mutate another instance’s observable lifecycle state. It is not guest state, guest time, or proof of future CPU/memory isolation; there is no guest execution in this phase. Make that scope explicit in the smoke result. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:10,29-31`; recommendation assumed]

### Pattern 2: Profile dimensions stay separate

Expose separate profile fields for machine/revision assumption, area, video timing, boot route, media and peripherals. Use a named direct-diagnostic route; report dimensions without qualification as `unqualified` or an equivalent explicit state. Do not infer a retail board, region/video profile, firmware, or disc support from successful lifecycle calls. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:16-17`]

The profile should say diagnostic injection and explicitly say retail IPL, firmware boot and disc boot are unavailable. Keep that route in both the profile query and smoke output. [VERIFIED: `.planning/ROADMAP.md:27-28`; `.planning/REQUIREMENTS.md:12-13`]

### Pattern 3: Document future operations without exposing fake entry points

Keep only lifecycle/profile and capability-query functions implemented. In `api-contract.md`, label bounded advance, input, media attach/eject/replace, backup-memory and snapshot operations as future contracts; define their types, errors and refusal postconditions before future API freeze. Do not add no-op functions that look implemented. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:23-31`]

| Operation | Phase 1 status | Refusal / future contract postcondition |
|-----------|----------------|----------------------------------------|
| Create / profile lookup | Implement | Invalid profile: no instance; output handle null or unchanged according to the documented call precondition. |
| Reset / destroy | Implement | Invalid handle is rejected/no-op as specified; no other instance changes. |
| Query A/V capability | Implement | Query truthfully returns unavailable; no raw buffer is fabricated. |
| Advance bounded guest time | Future | Unsupported/invalid budget consumes no guest time and changes no state or outputs. |
| Stage input | Future | Unsupported or malformed sample leaves previous sample and machine state unchanged. |
| Attach/eject/replace media | Future | Refusal preserves the active/ejected identity and machine state; candidate validation happens before mutation. |
| Backup import/export and snapshot restore | Future | Unsupported or invalid request leaves guest bytes, state, and caller buffers unchanged. |

For future APIs, distinguish host-request refusal from guest-visible emulated device errors; only the latter may change emulated state. Preflight output-buffer sizes before any state advancement or buffer writes. [VERIFIED: `.planning/research/ARCHITECTURE.md:112-129`]

### Pattern 4: One canonical local check

Add a wrapper that configures, builds, runs CTest and reports the headless smoke result. CMake’s CTest module registers tests and the Kitware tutorial runs them from the build directory; CTest observes process return status, so explicit smoke assertions remain responsible for meaning. [CITED: [CTest module](https://cmake.org/cmake/help/v4.4/module/CTest.html), [CTest tutorial](https://cmake.org/cmake/help/v4.4/guide/tutorial/Testing%20and%20CTest.html)]

```sh
#!/bin/sh
set -eu
cmake -S . -B build/native -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build/native
ctest --test-dir build/native --output-on-failure
```

Suggested documented entry point: `./scripts/check.sh`. This command is a plan recommendation; it will exist only after implementation. [ASSUMED]

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Build/test orchestration | Custom test discovery and shell parsing | CMake and CTest | Already present on the host; official CTest support provides test registration and execution. [CITED: [CTest module](https://cmake.org/cmake/help/v4.4/module/CTest.html); VERIFIED: local tool probe] |
| Cross-instance sharing | Global singleton or static mutable machine state | One private state allocation per opaque instance | The phase explicitly requires independent instances and disallows global mutable guest state. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:19-21`] |
| A/V placeholder output | Black frame, silence, fake cadence or guessed geometry | Capability descriptor with unavailable/none status | A placeholder can be misreported as Saturn output; OUT-01 requires unavailable behavior to be explicit. [VERIFIED: `.planning/REQUIREMENTS.md:36-36`] |
| Stable ABI/versioning layer | Premature ABI compatibility mechanism | Small source-level API and static library | No independent installed consumer exists yet and the context makes no published ABI promise. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:29-31`] |

**Key insight:** Phase 1 proves a deterministic *lifecycle boundary*, not a working Saturn machine. No test result should imply guest execution, retail boot, media support, or hardware accuracy. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:7-10`; `.planning/ROADMAP.md:22-31`]

## Common Pitfalls

### Profile fields collapse independent dimensions

**What goes wrong:** A profile label such as “NTSC-U Saturn” can conflate area admission, video timing, board, firmware and media support. **Why:** These dimensions are often collapsed into one display name. **How to avoid:** Return separate fields and show unknown/unqualified status per field. **Warning signs:** A lifecycle smoke is described as having qualified a region or board. [VERIFIED: `AGENTS.md:32-34`; `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:16-17`]

### A/V unavailable is represented by plausible-looking defaults

**What goes wrong:** A zero-filled frame, silent audio buffer, or assumed geometry is mistaken for output support. **How to avoid:** Capability queries say unavailable; no frame/sample buffers or cadence are emitted. [VERIFIED: `.planning/REQUIREMENTS.md:36-36`; `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:23-24`]

### Reset/isolation smoke overclaims guest behavior

**What goes wrong:** Independent lifecycle counters are reported as proof that CPU, RAM or peripherals are isolated. **How to avoid:** Label any observable reset generation as lifecycle-only; Phase 1 has no guest execution, so defer guest-state isolation evidence. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:10,29-31`]

### Future API contracts appear implemented

**What goes wrong:** A no-op `advance`/media function or undocumented placeholder creates false support. **How to avoid:** Mark future contracts separately from implemented declarations and list refusal postconditions in documentation. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:23-24,29-31`]

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|-------------|-----------|---------|----------|
| `cc` / Apple Clang | Native C17 core | Yes | Apple clang 21.0.0.1; strict C17 syntax probe passed | None needed |
| CMake | Configure/build | Yes | 4.4.3 | None needed |
| CTest | Lifecycle smoke registration/run | Yes | 4.4.3 | None needed |
| Xcode developer tools | Native SDK/toolchain context | Yes | `/Applications/Xcode.app/Contents/Developer` | None needed |

Observed locally with `command -v`, version commands, `xcode-select -p`, and a `cc -std=c17 -pedantic-errors -fsyntax-only` probe. These observations qualify only this macOS environment; other hosts remain untested. [VERIFIED: local tool probe; `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:63-67`]

## Validation Architecture

Nyquist validation is enabled in `.planning/config.json`; use CTest with a small C lifecycle smoke and no third-party framework. The recommended CTest integration and invocation are documented by Kitware. [VERIFIED: `.planning/config.json:18-25`; CMake [CTest module](https://cmake.org/cmake/help/v4.4/module/CTest.html)]

### Test Framework

| Property | Value |
|----------|-------|
| Framework | CTest 4.4.3 with a small C assertion executable |
| Config file | `CMakeLists.txt` with `include(CTest)` and `add_test()` |
| Quick run command | `./scripts/check.sh` (proposed wrapper: configure, build, run CTest) |
| Full suite command | `./scripts/check.sh` for Phase 1; later expanded suites may split quick and full runs |

### Phase Requirements → Test Map

| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|-------------|
| PROF-01 | Profile query returns separate fields and explicit unqualified/unsupported values | unit/contract | `ctest --test-dir build/native -R profile_contract --output-on-failure` | No — create in phase |
| PROF-02 | Smoke output names direct-diagnostic route and does not claim IPL/firmware/disc boot | smoke | `ctest --test-dir build/native -R lifecycle_smoke --output-on-failure` | No — create in phase |
| API-01 | Contract docs distinguish implemented lifecycle calls from future time/input/media/output/persistence calls and specify refusals | manual contract review | `./scripts/check.sh` plus plan/phase review checklist | No — create `docs/api-contract.md` |
| FIT-01 | Mapping table includes currentness and every required field; unknown is not presented as fit | manual document review | `./scripts/check.sh` plus source-status review | No — create `docs/libfuturo-fit.md` |
| BUILD-01 | One local command configures, builds and runs headless CTest smoke | smoke/build | `./scripts/check.sh` | No — create wrapper/build targets |
| CORE-01 | Two instance handles have independent lifecycle observations; resetting one leaves the other unchanged | unit/smoke | `ctest --test-dir build/native -R lifecycle_smoke --output-on-failure` | No — create in phase |
| OUT-01 | Video/audio capability queries report unavailable and produce no fake raw output | unit/contract | `ctest --test-dir build/native -R output_capabilities --output-on-failure` | No — create in phase |

No guest-time budget or guest-state assertions belong in this phase. A CTest pass establishes that the smoke executable reported success, not that the profile is Saturn-accurate. The reset isolation check must describe its actual observable lifecycle state and avoid claiming future CPU/RAM isolation. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:10,29-31`; Kitware CTest tutorial]

### Wave 0 Gaps

- [ ] `CMakeLists.txt` — C17 static core, lifecycle executable and CTest registration.
- [ ] `include/virtuasaturn/core.h`, `src/` — public opaque API and per-instance implementation.
- [ ] `tests/lifecycle_smoke.c` — two-instance create/reset/destroy behavior.
- [ ] `tests/profile_contract.c` and `tests/output_capabilities.c` — truthful profile and unavailable A/V assertions.
- [ ] `docs/api-contract.md` and `docs/libfuturo-fit.md` — full operation contract and field table.
- [ ] `scripts/check.sh` — canonical local check command.

These names are suggested paths, not existing files. [ASSUMED]

## Security Domain

OWASP describes ASVS as a verification standard for modern web applications and services; Phase 1 is a native C library with no web endpoints, login, sessions, network protocol, or host-file/media parser. Apply relevant validation principles to the public C call boundary, and treat web-only controls as not applicable to this phase. [CITED: [OWASP ASVS overview](https://asvs.owasp.org/); VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:7-10`]

| ASVS concept | Applies | Phase 1 control |
|--------------|---------|-----------------|
| Input validation / malformed API arguments | Yes, conceptually | Validate profile IDs, handles, output pointers and lengths before state mutation; reject unsupported values with a typed status. |
| Authentication / session management | No | No identity, remote session, or user account exists in the native library. |
| Access control | No | No multi-user or privilege boundary; the in-process C API is not a sandbox. |
| Cryptography | No | No cryptographic data or key handling in this phase. |
| Output/error handling | Yes, API-contract scope | Use typed status returns; on refusal preserve instance state and caller output buffers. |

Known threat patterns: malformed or invalid caller parameters can trigger memory errors or partial state changes; guard pointer/length arguments and validate before mutation. Opaque handles hide structure but do not provide security isolation. Do not add filesystem access, host callbacks, firmware, disc images or other protected material to the lifecycle core. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:19-24`; `AGENTS.md:23-31,44-47`]

## LibFuturo Fit Report Guidance

The current public contract could not be verified in the bounded public search performed for this phase. This is an unknown, not evidence that a feature is absent. Keep adoption blocked and keep native Phase 1 independent, as required by the locked decision. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:26-27`; current-source observation is unverified]

| Field | Saturn core question | Current public source status | Phase disposition |
|-------|---------------------|-----------------------------|-------------------|
| Currentness | What source revision and compatibility policy define the current contract? | Unknown; no matching authoritative public contract located in bounded search. [ASSUMED] | No adoption decision. |
| Time | Does it represent finite guest cycles/ticks and exact consumed time/stops? | Unknown. [ASSUMED] | Must map before adapter use; no guest time in Phase 1. |
| Media / sector requests / swap | Can it request sectors, represent tracks/errors, eject and replace deterministically? | Unknown. [ASSUMED] | Must map before adapter use; no media implementation in Phase 1. |
| Input | What devices and sample boundary are represented? | Unknown. [ASSUMED] | Must map to named Saturn input sampling before use. |
| Video | Can raw geometry, fields and pixel format be expressed? | Unknown. [ASSUMED] | No video output implemented; no fabricated frame. |
| Audio | Can raw audio format and cadence be expressed? | Unknown. [ASSUMED] | No audio output implemented; no fabricated sample. |
| Backup | Are durable guest bytes and identity represented separately from snapshots? | Unknown. [ASSUMED] | Must map before persistence integration. |
| Snapshots | How are state/version/profile compatibility and failed restore handled? | Unknown. [ASSUMED] | Must map before snapshot support. |

Do not rely on the dated bootstrap description as a current API fact. When an authoritative public source becomes available, record its URL and revision and fill each field with evidence before adopting or extending the shared contract. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:26-27`]

## Adversarial Choices

- **A lifecycle counter is a weak isolation oracle.** It verifies only that current per-instance lifecycle state does not cross between handles; it cannot prove future CPU/RAM isolation. Keep the claim small and defer guest-state evidence until guest state exists. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:10,29-31`]
- **A direct-diagnostic profile can be misread as a qualified Saturn profile.** Keep boot route and unqualified machine/video/media fields in both query output and smoke output; never label it retail boot. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:16-17`]
- **A/V placeholders look like early support.** Return unavailable capability and emit no samples/frames. [VERIFIED: `.planning/REQUIREMENTS.md:36-36`]
- **A detailed future API contract can be mistaken for shipped behavior.** Mark future sections clearly and keep their functions out of the public header until implemented. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:23-24`]
- **Unknown LibFuturo mapping does not block the emulator core.** Block adoption only and proceed with native C work. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:26-27`]

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | Proposed `vs_*` names, result values, profile representation and output-capability shape are suitable reversible source-level API choices. | Architecture Patterns | Planner may over-specify names before the C header exists. |
| A2 | An instance-local reset epoch is enough observable lifecycle state for this smoke, provided it is not called guest state or guest time. | Architecture Patterns / Validation | A stronger isolation observable may be needed to satisfy the acceptance criterion. |
| A3 | A bounded search failed to locate a current public LibFuturo contract; its details remain unknown. | LibFuturo Fit | A current source may exist at a public location not indexed by the search. |
| A4 | The proposed source layout and `./scripts/check.sh` command are a useful minimal implementation shape. | Architecture / Validation | The planner may choose different paths or inline the command. |
| A5 | Web-oriented ASVS controls other than input validation and output/error handling are not relevant to this native-only phase. | Security Domain | A later API exposure or threat model may introduce additional applicable controls. |

## Open Questions

1. **RESOLVED for Phase 1 — What current public LibFuturo contract revision can be inspected?**
   - What we know: the locked decision requires field-level review and blocks adoption if current sources cannot be verified. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:26-27`]
   - What is unclear: source URL, revision, and all field semantics.
   - Resolution: record unknowns in this phase’s fit report; recheck only before adapter/dependency adoption. Native planning and implementation proceed without LibFuturo. Current semantics remain unknown; resolution is the phase disposition, not a fit claim.
2. **RESOLVED for Phase 1 — How much lifecycle state should the public API expose?**
   - What we know: it needs enough observation to check reset/isolation, but must not expose future CPU internals or invent guest time. [VERIFIED: `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md:29-31`]
   - What is unclear: whether a reset epoch alone is sufficient for the intended smoke.
   - Resolution: plans select an instance-local reset generation as the smallest lifecycle-only observable; tests and output must state that this does not prove CPU/RAM isolation.

## Sources

### Primary (HIGH/MEDIUM confidence)

- [CMake `C_STANDARD`](https://cmake.org/cmake/help/v4.4/prop_tgt/C_STANDARD.html) — C17 target property and supported version.
- [CMake `C_STANDARD_REQUIRED`](https://cmake.org/cmake/help/v4.4/prop_tgt/C_STANDARD_REQUIRED.html) — prevent language-standard fallback.
- [CMake CTest module](https://cmake.org/cmake/help/v4.4/module/CTest.html) and [CTest tutorial](https://cmake.org/cmake/help/v4.4/guide/tutorial/Testing%20and%20CTest.html) — test registration and invocation.
- [WG14 project list](https://www9.open-std.org/JTC1/SC22/WG14/www/projects.html) — C17 is ISO/IEC 9899:2018.
- [OWASP ASVS overview](https://asvs.owasp.org/) — ASVS scope and stable release page.

### Project sources

- `.planning/phases/01-executable-instance-and-profile-contract/01-CONTEXT.md` — phase boundary and locked design decisions.
- `.planning/REQUIREMENTS.md` — Phase 1 requirement wording.
- `.planning/ROADMAP.md` — Phase 1 goal and acceptance criteria.
- `.planning/research/STACK.md` — C17/CMake/CTest recommendation and existing stack sources.
- `.planning/research/ARCHITECTURE.md` — host/core split and refusal postconditions.
- `AGENTS.md` — project direction and privacy/rights constraints.

### Public-source gap

The bounded public web lookup did not surface a relevant current LibFuturo specification or source repository. This is reported as unknown, not as a verified absence; no private or sibling filesystem was inspected.

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH for local tool availability/C17 syntax probe; MEDIUM for recommendation, cross-checked with official CMake/WG14 docs.
- Architecture: MEDIUM; lifecycle/profile choices follow locked project context, while the proposed function names and minimal observation are assumed.
- Pitfalls: MEDIUM; drawn from locked scope and architecture refusal guidance.
- LibFuturo fit: LOW; no current public primary contract was located in the bounded lookup.

**Research date:** 2026-11-09  
**Valid until:** 2026-12-09 for stable CMake/C API guidance; recheck the LibFuturo source immediately before any adoption decision.
