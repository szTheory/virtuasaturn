# Phase 6: Direct-load Profile and SH-2 Tracer - Pattern Map

**Mapped:** 2026-11-10
**Files analyzed:** 12 planned or likely touch points
**Analogs found:** 12 / 12 (partial matches noted)

New test/fixture filenames are not fixed by the phase inputs. `tests/direct_load_contract.c` and `tests/fixtures/sh2-tracer/` are descriptive candidates; hardware and tool choices remain research decisions.

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|---|---|---|---|---|
| `include/virtuasaturn/core.h` | model | request-response | same | exact |
| `src/core.c` | service | transform, request-response | same | extension point |
| `tests/profile_contract.c` | test | request-response | same | exact |
| `tests/execution_contract.c` or `tests/direct_load_contract.c` | test | request-response | `tests/execution_contract.c` | exact |
| `tests/execution_overflow.c` | test | request-response | same | exact; private-state coupling |
| `tests/fixtures/sh2-tracer/program.s` | test | transform | `tests/fixtures/sh2-diagnostic/program.s` | partial |
| `tests/fixtures/sh2-tracer/manifest.json` | test | batch | `tests/fixtures/sh2-diagnostic/manifest.json` | partial |
| `tests/fixtures/sh2-tracer/README.md` | test | batch | `tests/fixtures/sh2-diagnostic/README.md` | partial |
| `CMakeLists.txt` | config | batch | same | exact integration seam |
| `scripts/check.py` | utility | batch | same | exact |
| `docs/api-contract.md` | model | request-response | same | exact |
| `docs/qualification.md` | test | batch | same | exact |

## Pattern Assignments

### Public API and private machine

**Analogs:** `include/virtuasaturn/core.h` (19-25, 77-80, 190-227); `src/core.c` (18-48)

The public handle is opaque, source-level, and profile-scoped. Add a distinct profile ID and load contract; keep the current direct-diagnostic API and semantics separate. Keep CPU/T/delay state private in `vs_instance`; `vs_cpu` currently contains registers, PC, and wait state only (`src/core.c` 18-22). `clear_execution_state` clears machine, CPU, counters, faults, image and pending work (267-284), so include new private state there.

```c
typedef enum {
    VS_PROFILE_DIRECT_DIAGNOSTIC = 1,
    VS_PROFILE_SHARED_DIAGNOSTIC = 2
} vs_profile_id;
```

### Load, bus, decoder, and advance

**Analog:** `src/core.c`

`vs_instance_load` (424-455) is the pointer-first, atomic-load pattern: check pointers/profile/cap/range/alignment/entry before clearing state, copying bytes, and publishing PC/image-loaded state. `vs_instance_reset` (400-408) is the reset-generation seam. Preserve validation-before-mutation and caller-buffer copy behavior.

`window_valid` / `data_pointer` (458-477) are the bus mapping boundary. Current WorkRAM-H is a 256-byte window (`vs_instance` 27-31), not the Phase 6 target-sized mapping. Add researched mapping through profile-scoped logic; do not widen shared-diagnostic behavior implicitly.

```c
static int window_valid(uint32_t address, size_t size, uint32_t base, size_t capacity)
{
    return address >= base && (uint64_t)address - base <= capacity &&
           size <= capacity - (size_t)(address - base);
}
```

`step_cpu` (552-617) is the generic decoder used by both old profiles/CPU contexts: fetch and opcode dispatch, bus checks, typed fault, then PC commit. Extend it for generic instructions, not tracer-specific execution. `vs_instance_advance` (627-697) preflights the full request before mutation and publishes a local result at return; preserve that refusal shape with researched new-profile bounds/stops.

### Tests: preserve old semantics and independent results

**Analogs:** `tests/profile_contract.c`, `tests/execution_contract.c`, `tests/execution_overflow.c`

`profile_contract.c` 33-85 protects old direct semantics: caller-image copy, literal expected stores, 19 ticks, waiting stop, and profile/output metadata. Add a distinct new-profile expectation; do not repurpose this fixture.

`execution_contract.c` 30-71 is the public C pattern: copied load, mutate caller bytes, bounded advance, exact stop/consumption, literal big-endian readback. Cases 604-632 cover chunking, refusals, faults, bounds, reset, and isolation. Use the same independent assertions with a fresh tracer instance.

`execution_overflow.c` includes `../src/core.c` (line 1), writes private counters/CPU fields (29-48), and compares full private instances (131-159). A source split or struct change affects this white-box test; adjust only as required for new private state, without broad refactoring.

### Assembled fixture, build, and provenance

**Analogs:** `tests/fixtures/sh2-diagnostic/*`, `CMakeLists.txt` 69-82, `docs/qualification.md` 15-38

The current fixture organizes authored assembly, a manifest of opcode expectations, and a README. Its `encode.py` is a custom encoder, so there is no real-assembler precedent. Reuse the organization, not the binary-generation method.

```cmake
add_custom_command(
    OUTPUT "${SH2_DIAGNOSTIC_FIXTURE}"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sh2-diagnostic/encode.py"
        --output "${SH2_DIAGNOSTIC_FIXTURE}"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sh2-diagnostic/program.s"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sh2-diagnostic/encode.py"
    VERBATIM
)
```

The existing recipe generates only under the build tree and declares inputs. Follow that boundary; derive assembler command, revision, local validation, opcodes, linker map, image bounds, and generated-output rights from research. Keep downloads out of recurring checks. `qualification.md` separates tool/source provenance, literal results, local-use status, and redistribution rights.

### Test integration and public docs

**Analogs:** `CMakeLists.txt`, `scripts/check.py`, `docs/api-contract.md`, `docs/qualification.md`

Add a contract with the existing CMake `add_executable`/`add_test` pattern (116-145). CMake sets strict C17 and native/sanitizer flags (5-23). `scripts/check.py` maintains the required CTest names (18-21), runs build/CTest in either mode (55-93), and hashes fixture inputs by glob (100-106); register new tests in both places. Generated fixture output belongs in the build directory.

`api-contract.md` 16-27 describes declaration bounds/refusals; 43-53 records old direct behavior; 65-89 shows memory-map and atomic-load documentation. Document the new profile separately. `qualification.md` 15-38 is the evidence/provenance pattern. The installed consumer was inspected: it can extend external public-path coverage, but retain its current old-profile `direct_ticks == 19` expectation (`tests/installed_consumer.py` 102-107). `headless_record.py` is relevant only if the new test needs a subprocess harness; a direct C contract is the closer semantic analog.

## Shared Patterns

- **Validate, then mutate:** `src/core.c` 424-455; `tests/execution_contract.c` 30-71. Validate the complete request, then clear/copy/publish; refusals preserve machine and caller sentinels.
- **Keep profile state private and old behavior stable:** `src/core.c` 18-48, 267-284, 552-617; `tests/profile_contract.c` 33-85. Add the new path without changing old direct ticks/stops or shared scheduling.
- **Use independent guest expectations:** `tests/execution_contract.c` 30-71; `docs/qualification.md` 32-38. Assert literal bytes, work/stop, chunking, and failed-load preservation; a digest is not a semantic oracle.

## No Analog Found

| Behavior | Role | Data Flow | Gap |
|---|---|---|---|
| Direct-load profile with researched 1 MiB WorkRAM-H mapping | service | transform | Current WorkRAM-H is 256 bytes. |
| SH-2 T/delayed-branch state and semantics | model | transform | Existing CPU state and decoder have neither. |
| GNU SH-2 assembler/linker fixture flow | config | batch | Current fixture uses a custom Python encoder. |

## Metadata

**Analog search scope:** `include/`, `src/`, `tests/`, `tests/fixtures/`, root `CMakeLists.txt`, `scripts/`, and `docs/`.
**Tracked-source gate:** all named existing analogs verified by `git ls-files`; no ignored mirrors named.
**Date:** 2026-11-10
