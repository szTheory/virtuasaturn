# Phase 9: Original Game and AppKit Play - Pattern Map

**Mapped:** 2026-11-10  
**Files analyzed:** 9 inferred implementation paths  
**Analogs found:** 6 / 9; native AppKit has no analog

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match |
|---|---|---|---|---|
| `tests/fixtures/original-game/{program.s,manifest.json}` | fixture/config | event-driven, transform | `tests/fixtures/sh2-tracer/` | role |
| `scripts/build_sh2_tracer.py` (extend only if needed) | utility | batch | same builder | role |
| `tests/original_game_contract.c` | test | request-response, event-driven | `tests/vdp2_frame_contract.c`, `tests/shared_machine_contract.c` | close |
| `src/headless.c` (only if adding a JSON route) | utility | file-I/O, request-response | `interaction_main`, lines 681-747 | role |
| `src/core.c` (only if guest needs generic `TST`) | provider | transform | `step_cpu`, lines 956-1102; `tests/execution_contract.c:78-132` | conditional |
| `CMakeLists.txt` | config | batch | same file, lines 85-129, 227-250 | exact |
| `src/host/macos/appkit_host.h/.m`, `main.m` | provider/component | event-driven, request-response | **NO ANALOG** | none |
| `tests/appkit_host_integration.m` | test | event-driven, transform | **NO ANALOG** | none |
| AppKit test copy/build inputs for Phase 10 | test/config | batch | `tests/installed/consumer.c`, `tests/installed_consumer.py` | partial |

## Pattern Assignments

### Original guest, builder, and public game check

Use the authored assembly and provenance structure in `tests/fixtures/sh2-tracer/program.s` and `manifest.json` (source identity, toolchain, recipe, local-use and redistribution status, independent expected results). `scripts/build_sh2_tracer.py:147,479-500,641-704,783-860` bounds tool runs and records repeat-build evidence; CMake's fixture dependency block is `CMakeLists.txt:85-129`.

For the public contract, use `tests/vdp2_frame_contract.c:233-285` for fresh instances, independent memory/frame assertions, chunk invariance and refusal sentinels; use `tests/shared_machine_contract.c:139-210,251-335` for event admission, reset and ordering. Public read/advance/frame contracts are `include/virtuasaturn/core.h:234-269`; copy `CHECK` and bounded progress patterns from these tests. If a generic headless record is useful, `src/headless.c:681-747` shows bounded chunks, public memory reads and a machine-readable result; its current diagnostic input schedule is not the Phase 8 SMPC contract.

### Conditional core instruction change

Only admit `TST #imm,R0` if the original guest actually requires it. Follow the shared `step_cpu` decoder's direct-load gating and pre-commit fault structure (`src/core.c:956-1002,1042-1085`); add literal opcode, operand, T-bit and R0-preservation checks to `tests/execution_contract.c`. No fixture-specific game hook belongs in core.

### Native AppKit consumer and automation

There is no native view, responder, or AppKit test analog in this repository. Follow `09-APPKIT-RESEARCH.md`'s shared production/test host module paths: `src/host/macos/appkit_host.h/.m`, `src/host/macos/main.m`, and `tests/appkit_host_integration.m`. Keep the core C-only; follow `CMakeLists.txt:3-7` and the research contract for Apple-only Objective-C/AppKit enablement. Reuse the production view in automation; assert public guest state/raw frames separately from captured view pixels. Keep source/package-root-neutral inputs so Phase 10 can copy the consumer into the relocated installed-package harness (`tests/installed_consumer.py:58-124`); installed qualification itself is Phase 10.

## Shared Patterns

- Keep game state, input edges and all game pixels in the guest. Use only original source/data; preserve manifest provenance and local-use limits.
- Phase 8 guest-readable SMPC scheduling is a prerequisite. `vs_instance_schedule_input` in `include/virtuasaturn/core.h:234-238` and `src/core.c:898-915` is explicitly a diagnostic latch; do not use it for game controls.
- Keep host pacing, key mapping, RGB555 conversion, scaling, AppKit capture and window lifetime outside `src/core.c`. Add no SDL or mandatory dependency.
- Likely plan split: guest fixture + public C oracle first; AppKit consumer + production-responder automation second. Both depend on completed Phases 7-8.

## No Analog Found

`src/host/macos/*` and `tests/appkit_host_integration.m` have no existing native UI analog. Do not infer web/frontend patterns; use the UI-SPEC and Apple API research.

## Metadata

**Analog search scope:** `include/virtuasaturn`, `src`, `tests`, `tests/fixtures`, `scripts`, root CMake. All named analog source paths were verified by `git ls-files`.
