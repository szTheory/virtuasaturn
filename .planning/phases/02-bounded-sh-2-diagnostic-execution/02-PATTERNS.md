# Phase 2: Bounded SH-2 Diagnostic Execution - Pattern Map

**Mapped:** 2026-11-09  
**Files analyzed:** 9 planned or likely implementation files  
**Analogs found:** 8 / 9 (role matches; no SH-2 execution or fixture analog exists)

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|---|---|---|---|---|
| `include/virtuasaturn/core.h` | utility (public API) | request-response | `include/virtuasaturn/core.h` | exact |
| `src/core.c` | service (core implementation) | request-response / transform | `src/core.c` | role-match |
| `src/headless.c` | controller (headless runner) | request-response | `src/headless.c` | role-match |
| `tests/diagnostic_contract.c` (or an equivalent extension to current contract tests) | test | request-response | `tests/profile_contract.c` | role-match |
| `tests/fixtures/sh2-diagnostic/` (source, reviewed encoding, and provenance record; exact names discretionary) | utility / fixture | transform | none | no analog |
| `CMakeLists.txt` | config | request-response (build/test registration) | `CMakeLists.txt` | exact |
| `scripts/check.sh` (only if check entry points need to change) | utility | batch | `scripts/check.sh` | exact |
| `docs/api-contract.md` (if implementation updates the future-contract table) | utility / documentation | request-response | `docs/api-contract.md` | exact |
| `tests/diagnostic_isolation.c` (or equivalent cases in the contract test) | test | request-response | `tests/lifecycle_smoke.c` | role-match |

Names for test and fixture files are inferred from the phase scope. The plan may consolidate test cases in an existing file. No separate SH-2 decoder, instruction model, scheduler, or fixture encoder currently exists.

## Pattern Assignments

### `include/virtuasaturn/core.h` (public API, request-response)

**Analog:** `include/virtuasaturn/core.h` (tracked)

**API and ownership pattern** (lines 6-20, 68-76):

```c
/* This is a source-level API; no stable binary ABI is promised. Callers own
 * successful handles, must pass live handles and valid writable storage, and
 * must serialize operations on each handle. */
typedef struct vs_instance vs_instance;

typedef enum {
    VS_OK = 0,
    VS_INVALID_ARGUMENT,
    VS_UNSUPPORTED,
    VS_OUT_OF_MEMORY
} vs_status;

vs_status vs_instance_create(vs_profile_id profile_id, vs_instance **out_instance);
vs_status vs_instance_reset(vs_instance *instance);
```

Extend the opaque instance surface with named, typed load/advance/read requests and results. Document caller ownership and refusal postconditions beside declarations. Keep decoder/register internals private; do not imply a stable ABI.

### `src/core.c` (core implementation, request-response / transform)

**Analog:** `src/core.c` (tracked)

**Validation and commit pattern** (lines 30-53):

```c
if (out_instance == NULL) {
    return VS_INVALID_ARGUMENT;
}
if (*out_instance != NULL) {
    return VS_INVALID_ARGUMENT;
}
if (!profile_exists(profile_id)) {
    return VS_UNSUPPORTED;
}

instance = malloc(sizeof(*instance));
if (instance == NULL) {
    return VS_OUT_OF_MEMORY;
}

instance->profile_id = profile_id;
instance->reset_generation = UINT64_C(0);
*out_instance = instance;
return VS_OK;
```

**Caller-owned observation pattern** (lines 121-131):

```c
if (instance == NULL || out_state == NULL) {
    return VS_INVALID_ARGUMENT;
}

state.reset_generation = instance->reset_generation;
*out_state = state;
return VS_OK;
```

Validate pointers, image/read ranges, capacities, alignment, and checked time arithmetic before changing machine state or caller buffers. Build results in locals and publish them only on success. Keep per-instance guest state in the opaque `struct vs_instance`; core must not perform file or console I/O. No instruction execution or typed guest-stop analog exists.

### `src/headless.c` (headless runner, request-response)

**Analog:** `src/headless.c` (tracked)

**Public-surface use** (lines 57-65; failure cleanup is at lines 126-134):

```c
status = vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &instance_a);
if (status != VS_OK || instance_a == NULL) {
    return fail("create instance A", status);
}

status = vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &instance_b);
if (status != VS_OK || instance_b == NULL || instance_a == instance_b) {
    (void)vs_instance_destroy(&instance_a);
    return fail("create independent instance B", status);
}
```

The runner should create a fresh instance, use only declarations in the public header, load the authored fixture, advance by finite chunks, read guest memory, and clean up on every failure path. Keep host file/report work in the runner. Emit the versioned machine-readable record specified by phase research; there is no JSON/report-format analog in the current runner, which prints lifecycle text only (lines 107-124).

### `tests/diagnostic_contract.c` or equivalent (test, request-response)

**Analog:** `tests/profile_contract.c` (tracked)

**Output-preservation and refusal checks** (lines 44-57, 89-101):

```c
vs_profile_info info = {
    marker_name, marker_machine, marker_revision, marker_area,
    marker_timing, marker_boot, marker_media, marker_peripherals,
    UINT32_C(0x11), UINT32_C(0x22), UINT32_C(0x33)
};

CHECK(vs_profile_get((vs_profile_id)99, &info) == VS_UNSUPPORTED);
CHECK(info.name == marker_name);
CHECK(info.machine == marker_machine);
```

Use sentinel-filled observations/buffers to prove refusal does not partially write. Cover successful public API semantics, zero/exact budget behavior, unsupported-opcode stop details, overflow and bounds refusals, malformed-load preservation, and finite timeout. `tests/profile_contract.c` also shows the local `CHECK` macro and named test cases (lines 6-12, 161-175).

### `tests/fixtures/sh2-diagnostic/` (fixture, transform)

**Analog:** none. The repository has no guest instruction fixture, encoder, digest manifest, or rights/provenance record. Keep the authored source, reviewed encoding/listing, generation recipe, digest, source-backed semantic rationale, and rights record together. A tiny reviewed local encoder is permitted by context; do not introduce an assembler or dependency without separate qualification. Do not treat a generated-byte digest as proof of correctness or rights.

### `tests/diagnostic_isolation.c` or equivalent (test, request-response)

**Analog:** `tests/lifecycle_smoke.c` (tracked)

**Independent-instance checks** (lines 48-70):

```c
CHECK(vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &instance_a) == VS_OK);
CHECK(vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, &instance_b) == VS_OK);
CHECK(instance_a != instance_b);
CHECK(check_state(instance_a, UINT64_C(0)) == 0);
CHECK(check_state(instance_b, UINT64_C(0)) == 0);

CHECK(vs_instance_reset(instance_a) == VS_OK);
CHECK(check_state(instance_a, UINT64_C(1)) == 0);
CHECK(check_state(instance_b, UINT64_C(0)) == 0);
```

Reuse the two-instance structure to establish guest memory/CPU independence: load or advance one instance and assert the other instance's observations remain unchanged. Current tests establish lifecycle isolation only, not CPU/RAM isolation.

### `CMakeLists.txt` (config, build/test registration)

**Analog:** `CMakeLists.txt` (tracked)

**Strict language and test registration** (lines 5-7, 34-48):

```cmake
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(profile_contract_tests tests/profile_contract.c)
target_link_libraries(profile_contract_tests PRIVATE virtuasaturn)
add_test(NAME profile_contract COMMAND profile_contract_tests profile)
```

Keep the core dependency-free, add fixture/test sources to the existing library/executable targets as needed, register canonical checks with CTest, and preserve strict C17 warnings and test timeouts.

### `scripts/check.sh` (utility, batch)

**Analog:** `scripts/check.sh` (tracked)

The script already runs CMake configure, build, and CTest with `--no-tests=error` (lines 22-27), selecting a sanitizer build when passed `--sanitize` (lines 12-25). Prefer registering new canonical tests with CTest so this existing entry point includes them automatically; only change this script if the phase adds a required check outside CTest.

### `docs/api-contract.md` (documentation, request-response)

**Analog:** `docs/api-contract.md` (tracked)

If the implementation updates the contract document, move each delivered operation into “Implemented declarations” and spell out request ownership, integer time unit, stop/fault distinction, and exact refusal guarantees. The existing table's concrete declaration/status/contract layout is at lines 8-25; future time/refusal constraints are at lines 41-55.

## Shared Patterns

### Refusal and output preservation

**Sources:** `include/virtuasaturn/core.h:6-11`, `src/core.c:55-65,121-131`, `tests/profile_contract.c:76-101,135-155`  
**Apply to:** public load/read/advance APIs, core implementation, tests, runner checks.

Validate the full request before mutation. A refused preflight must consume zero guest ticks and preserve machine state and caller outputs. Copy observation results to caller-owned storage only after validation.

### C and dependency conventions

**Sources:** `CMakeLists.txt:5-14,25-33`  
**Apply to:** core, encoder/tooling, runner, tests.

Core stays strict C17 with extensions disabled and existing warning-as-error flags. Keep runtime dependencies to libc. Python standard library is an available host-tooling option per phase context, not a core dependency.

### Public boundary and unavailable outputs

**Sources:** `src/headless.c:1-5,13-23`, `include/virtuasaturn/core.h:6-11`  
**Apply to:** runner and tests.

Exercise execution through `include/virtuasaturn/core.h`; no public decoder internals. Report audio/video as unavailable and do not fabricate output artifacts.

## No Analog Found

| File/area | Role | Data Flow | Reason |
|---|---|---|---|
| SH-2 instruction semantics, scheduler and fault reporting inside `src/core.c` | service | transform / bounded execution | No CPU implementation or guest-time execution exists; follow the ISA research and phase contract. |
| Original diagnostic source and reviewed encoding under `tests/fixtures/sh2-diagnostic/` | fixture | transform | No fixture, encoder, or provenance pattern exists. |
| Machine-readable semantic run record in `src/headless.c` | controller | request-response / report | Current runner emits human-readable lifecycle text only; follow the phase's versioned output contract. |

## Metadata

**Analog search scope:** tracked public header, core, headless runner, tests, CMake/check entry point, and API contract.  
**Tracked analogs:** all named analog paths were confirmed by `git ls-files`.  
**Files scanned:** 8 tracked source/config/test/documentation files.  
**Pattern extraction date:** 2026-11-09
