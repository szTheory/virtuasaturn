# Phase 1: Executable Instance and Profile Contract - Pattern Map

**Mapped:** 2026-11-09  
**Files analyzed:** 9 proposed files  
**Analogs found:** 0 / 9

This is a greenfield C project. The phase context says there is no implementation, test suite, or build configuration at kickoff. A narrow source/build/test file search found no `.c`, `.h`, CMake, shell-check, or test files. The research document offers proposed structure and design guidance, not existing code analogs; no code excerpts are available to copy.

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|---|---|---|---|---|
| `include/virtuasaturn/core.h` | component (public API) | request-response | None | no analog |
| `src/core.c` | component (lifecycle core) | request-response | None | no analog |
| `src/profile.c` | model (immutable profile data) | request-response | None | no analog |
| `src/headless.c` | component (headless executable) | batch | None | no analog |
| `tests/lifecycle_smoke.c` | test | request-response | None | no analog |
| `CMakeLists.txt` | config | batch | None | no analog |
| `scripts/check.sh` | utility | batch | None | no analog |
| `docs/api-contract.md` | documentation | transform | None | no analog |
| `docs/libfuturo-fit.md` | documentation | transform | None | no analog |

Paths are planning recommendations from `01-RESEARCH.md`, not files currently present.

## Pattern Assignments

### `include/virtuasaturn/core.h` (public API component, request-response)

**Analog:** None. No existing C API or header exists.

**Guidance:** Declare opaque per-instance handles, lifecycle functions, profile queries, and truthful unavailable A/V capability queries. Keep future time, input, media, persistence, and snapshot contracts in documentation rather than exposing stub functions. Do not promise a stable ABI.

### `src/core.c` (lifecycle component, request-response)

**Analog:** None. No existing implementation exists.

**Guidance:** Put mutable lifecycle observations inside each allocated instance. Create, reset, inspect, and destroy must operate on the passed instance only. Keep host clocks, files, presentation, input mapping, durable writes, and callbacks outside lifecycle operations. A reset observation is not guest time or proof of guest execution.

### `src/profile.c` (profile model, request-response)

**Analog:** None. No profile model exists.

**Guidance:** Keep machine/revision assumption, area, video timing, boot route, media, and peripherals as separate fields. Name the supported route as direct diagnostic injection. Mark unqualified dimensions explicitly, and report retail IPL, firmware boot, and disc boot unavailable.

### `src/headless.c` and `tests/lifecycle_smoke.c` (executable and test, batch / request-response)

**Analog:** None. No executable or tests exist.

**Guidance:** The headless proof should select/report the named profile, create two instances, inspect reset/isolation observations, reset one, verify the other observation is unchanged, and destroy both. State that no guest instruction executes. Keep A/V capability results unavailable and do not emit fake buffers or timing. CTest may register this smoke as a test.

### `CMakeLists.txt` and `scripts/check.sh` (config and utility, batch)

**Analog:** None. No build system or check script exists.

**Guidance:** Research recommends C17, a static core, CMake/CTest, and libc only. Require the selected C standard rather than silently falling back. The single check command should configure, build, and run CTest; the research proposes `./scripts/check.sh`.

### `docs/api-contract.md` and `docs/libfuturo-fit.md` (documentation, transform)

**Analog:** None. No project API or integration documentation exists.

**Guidance:** Separate implemented lifecycle/profile/A/V query entry points from future operation contracts. Specify refusal postconditions for state and caller outputs. Map LibFuturo field by field across time, media/sector delivery/swap, input, video, audio, backup, and snapshots. Mark unverifiable currentness as unknown and keep adoption blocked until a current public contract is verified.

## Shared Patterns

### Per-instance ownership and host boundary

**Source:** Phase decisions D-03 and D-04 in `01-CONTEXT.md`; architecture guidance in `01-RESEARCH.md`.

Apply across the header, core, and smoke: no global mutable machine state; host services remain outside deterministic lifecycle behavior; refusals preserve specified instance state and caller outputs.

### Truthful support claims

**Source:** Phase decision D-01 and requirements PROF-01, PROF-02, OUT-01 in `01-CONTEXT.md` and `01-RESEARCH.md`.

Apply across profile, capability queries, smoke output, and docs: keep area distinct from video timing, label unqualified dimensions, identify direct diagnostic injection, and represent unimplemented A/V as unavailable without fabricated output.

### Implemented versus future contracts

**Source:** Phase decision D-04 and `01-RESEARCH.md` architecture guidance.

Apply to the public header and API documentation: implement only the phase's lifecycle/profile/capability seam; document time, input, media, backup, and snapshot behavior as future contracts with explicit refusal postconditions.

## No Analog Found

| File | Role | Data Flow | Reason |
|---|---|---|---|
| `include/virtuasaturn/core.h` | component | request-response | Greenfield repository has no public C header/API. |
| `src/core.c` | component | request-response | No source implementation exists. |
| `src/profile.c` | model | request-response | No profile data model exists. |
| `src/headless.c` | component | batch | No executable exists. |
| `tests/lifecycle_smoke.c` | test | request-response | No tests exist. |
| `CMakeLists.txt` | config | batch | No build configuration exists. |
| `scripts/check.sh` | utility | batch | No check script exists. |
| `docs/api-contract.md` | documentation | transform | No API contract document exists. |
| `docs/libfuturo-fit.md` | documentation | transform | No integration-fit report exists. |

## Metadata

**Analog search scope:** Repository source, header, test, CMake, and shell-check paths.  
**Files scanned:** 0 matching implementation/build/test files.  
**Pattern extraction date:** 2026-11-09
