# Phase 12: Engine Pattern Map

**Mapped:** 2026-11-10  
**Scope:** Exact implementation/test/fixture seams for bounded VDP1 drawing.

| Phase 12 file | Responsibility | Closest tracked analog | Reuse pattern |
|---|---|---|---|
| `include/virtuasaturn/core.h` | typed profile/work/fault and read-memory API | itself; `tests/profile_contract.c` | Append only; retain existing profile/status/fault ordinals and refusal output preservation. |
| `src/core.c` | VDP1 memory/MMIO, jobs, cursors, quotas and read mapping | profile-3 paths in itself; `tests/graphics_work_overflow.c` | Gate by profile 4; add reset clearing, post-CPU dispatch, persistent counters/cursors, pending-job sleep predicate. Leave profile-3 frame cadence intact. |
| `tests/vdp1_diagnostic_contract.c` | public-API contract assertions | `tests/vdp2_frame_contract.c`; current baseline in same file | Literal pixels and state/counter checks, canaries/refusal checks, chunk partitions; don't inspect private renderer state. |
| `tests/fixtures/vdp1-diagnostic/program.s` | authored guest MMIO/source sequence | `tests/fixtures/vdp2-frame/program.s` | Exercise guest-visible VRAM/register path; activate current `future_sequence_pending` entry; keep independent expected literals. |
| `tests/fixtures/vdp1-diagnostic/expected-vectors.json` | independent pixel/lifecycle/work oracles | same file's Phase 11 baseline cases | Promote pending Phase 12 cases only after assertions exist; leave composition cases pending for Phase 13. |
| `tests/fixtures/vdp1-diagnostic/manifest.json` and `scripts/build_sh2_tracer.py` | source-built fixture provenance/admission | `tests/fixtures/vdp2-frame/manifest.json`; same closed builder registry | Preserve fixed toolchain/recipe and rights limits; no downloads or fixture bypass. |
| `tests/vdp1_diagnostic_contract_runner.py`, `CMakeLists.txt` | bounded runner and test wiring | `tests/vdp2_frame_contract_runner.py`; existing VDP1 CTest entries | Keep mutation/missing-output controls and timeout; wire active vectors to existing contract target. |
| `docs/graphics-profile.md` | single policy/verification authority | itself | Correct the Phase 12/13 ownership-versus-composition wording once; retain frozen values and evidence limits. |

**Review anchor:** `11-PATTERNS.md` mapped the baseline/profile/fixture setup. This delta is engine-specific; no new architecture or dependency is needed. Tests were not run as part of this research task.
