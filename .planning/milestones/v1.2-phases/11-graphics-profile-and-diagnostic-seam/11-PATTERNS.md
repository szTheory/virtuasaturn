# Phase 11: Graphics profile and diagnostic seam - Pattern Map

**Mapped:** 2026-11-10  
**Files analyzed:** 8 proposed/inferred files  
**Analogs found:** 8 / 8

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|---|---|---|---|---|
| `include/virtuasaturn/core.h` | model/API | request-response | `include/virtuasaturn/core.h` | exact |
| `src/core.c` | service/core | request-response | `src/core.c` | exact |
| `tests/profile_contract.c` | test | request-response | `tests/profile_contract.c` | exact |
| `tests/vdp1_diagnostic_contract.c` (name inferred) | test | request-response | `tests/vdp2_frame_contract.c` | role-match |
| `tests/fixtures/vdp1-diagnostic/program.s` | test | transform | `tests/fixtures/vdp2-frame/program.s` | role-match |
| `tests/fixtures/vdp1-diagnostic/manifest.json` | config | transform | `tests/fixtures/vdp2-frame/manifest.json` | role-match |
| `scripts/build_sh2_tracer.py` | utility | batch/transform | `scripts/build_sh2_tracer.py` | exact |
| `CMakeLists.txt` | config | batch | `CMakeLists.txt` | exact |

Paths for the new contract and fixture are inferred from CONTEXT/RESEARCH; the phase notes do not lock exact names.

## Pattern Assignments

### Public profile metadata and core query (`core.h`, `src/core.c`)

Add profile 4 without renumbering 1–3. Extend `profile_exists`, then follow the existing copy-default/override style in `vs_profile_get`; initialize capability output to unavailable before profile-specific fields. Keep model policy and hardware qualification distinct.

**Analog:** `src/core.c` lines 95–100, 518–534, 554–563.

```c
return profile_id == VS_PROFILE_DIRECT_DIAGNOSTIC ||
       profile_id == VS_PROFILE_SHARED_DIAGNOSTIC ||
       profile_id == VS_PROFILE_DIRECT_LOAD;
/* query validates first, copies baseline, then overrides selected profile */
*out_capability = unavailable;
if (profile_id == VS_PROFILE_DIRECT_LOAD) { /* populate typed RGB555 fields */ }
```

`core.h` lines 86–90, 104–123, 260–282 define enum ordering, borrowed metadata strings, typed output fields, and the current source-level/no-stable-ABI boundary. Add finite graphics/work-limit fields alongside these public declarations and document synthetic bounds.

### Contracts and refused-call preservation

Extend `tests/profile_contract.c` for exact profile metadata, unavailable routes, and sentinel preservation; use `tests/vdp2_frame_contract.c` for public frame/canary assertions and literal pixel expectations. Refusal checks should establish that every output byte remains unchanged.

**Analogs:** `tests/profile_contract.c` lines 77–103, 136–166; `tests/vdp2_frame_contract.c` lines 219–246, 255–279.

```c
CHECK(vs_profile_get((vs_profile_id)99, &info) == VS_UNSUPPORTED);
CHECK(info.name == marker_name && info.machine == marker_machine);
CHECK(vs_instance_copy_video_frame(instance, pixels, FRAME_BYTES - 1U, &info) == VS_LIMIT_EXCEEDED);
CHECK(memcmp(&info, &sentinel_info, sizeof(info)) == 0 && pixels[0] == 0xa5U);
```

### Original diagnostic, fixture admission, and CMake

Use the VDP2 fixture layout as an organizational/provenance analog, not as VDP1 expected behavior. Keep source-built guest markers and literal lifecycle/pixel expectations independent; label drawing vectors inactive in this phase. Manifest precedent records authorship, source/tool identities, recipe, expected values, and evidence limits (`tests/fixtures/vdp2-frame/manifest.json` lines 3–13, 28–34, 73–92).

Extend the closed fixture registry and validation dispatch in `scripts/build_sh2_tracer.py` (lines 25–42, 628–639). Its build uses argument arrays and bounded outputs (764–790); `main` verifies two builds and compares ELF/raw digests (985–994). Do not add downloads or fallback tool selection.

**CMake analog:** `CMakeLists.txt` lines 154–185 declares generated outputs/byproducts, invokes the builder with `--verify --self-test`, tracks source/manifest/linker/tool dependencies, and creates the fixture target; lines 294–301 connect contract, fixture, runner, and bounded test timeout. Mirror the focused headless target pattern.

## Shared Patterns

- **Atomic output/refusal:** validate before publishing caller outputs; use initialized sentinels and canaries in public contracts.
- **Compatibility:** profile-specific behavior is gated by the selected ID; keep profile-3 frame cadence and old metadata unchanged.
- **Evidence:** describe authored fixture expectations as software-model checks, not hardware/timing qualification; retain no-redistribution and rights caveats.

## Metadata

**Analog search scope:** tracked public header/core, profile and VDP2 contracts, VDP2 fixture, GNU fixture builder, and CMake test wiring. All named analogs were verified with `git ls-files`; no install/runtime mirrors were used.
