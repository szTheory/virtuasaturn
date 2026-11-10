# Phase 8: Guest-visible SMPC Pad - Pattern Map

**Mapped:** 2026-11-10  
**Files analyzed:** 5 likely additions/changes from `08-SMPC-RESEARCH.md`; no `08-CONTEXT.md`. Phase 8 implementation has not started.  
**Analogs found:** 5 / 5 by API, core, test, fixture, and build role.

## File Classification

| Candidate file | Role | Data flow | Closest analog | Match |
|---|---|---|---|---|
| `include/virtuasaturn/core.h` | provider | request-response | same header, input and advance declarations (237-255) | role |
| `src/core.c` | provider | event-driven, request-response | input queue, bus access, advance loop (794-938, 1112-1170) | role |
| `tests/smpc_contract.c` (proposed) | test | request-response, event-driven | `tests/shared_machine_contract.c`; `tests/vdp2_frame_contract.c` | role |
| `tests/fixtures/smpc-pad/program.s` + manifest (proposed) | test fixture/config | event-driven, transform | `tests/fixtures/sh2-tracer/` | role |
| `CMakeLists.txt` | config | batch | existing fixture and contract registration | exact |

## Pattern Assignments

### Public input contract — `include/virtuasaturn/core.h`

`vs_input_event` carries an absolute `timestamp` and active-high `buttons` (lines 92-95); `vs_instance_schedule_input` documents copied admission and before-same-time-CPU order, while explicitly calling the current latch diagnostic policy (237-239). Extend the existing source-level API contract only for the named profile; button bits are already enumerated in the research.

### Input admission, reset, and ordering — `src/core.c`

**Analog:** `vs_instance_schedule_input` (898-915), `clear_execution_state` (415-440), and `vs_instance_advance` (1112-1170). Current scheduling accepts only `VS_PROFILE_SHARED_DIAGNOSTIC`; it validates the whole batch (capacity, mask, non-past/non-sentinel timestamps, unique timestamps) before appending. Reset/load clear the event queue and diagnostic pad latch. In the shared loop due input is applied before CPU work; direct-load currently has no input-event dispatch. Generalizing these are the concrete profile-3 seams.

**Ordering excerpt** (`src/core.c`, 1137-1169):
```c
/* shared: apply input and transfer at diagnostic_ticks */
for (uint32_t i = 0U; i < (shared ? 2U : 1U); ++i) step_cpu(instance, &instance->cpus[i]);
++instance->diagnostic_ticks;
```

### Guest byte MMIO and completion — `src/core.c`

There is no MMIO callback table or SMPC completion queue. Closest bus seam: `data_pointer` (794-813) handles guest reads and `write_guest_data` (832-894) handles stores; CPU loads/stores call these in `step_cpu`. Direct-load VDP2 writes validate the full access/masks before committing. Route stateful SMPC byte accesses through the same centralized guest-access seam, preserving width/alignment refusal and all-or-nothing mutation; ordinary RAM pointers are not a device callback.

For completion timing the closest seam is `vs_instance_advance` (1112-1170): one profile-3 CPU dispatch per synthetic tick, with VDP2 frame publication after tick increment. No command stage exists. Add a named deterministic completion point between guest dispatches; sampling-at-COMREG and completion cadence are phase policy from research, not Saturn timing or IRQ evidence.

### Public guest and pixel causality — tests / fixture

`tests/shared_machine_contract.c`: copy `prepare`/`causal_path` (19-48), uneven partitions (61-82), admission atomicity (139-210), reset/load cleanup (251-289), and same-time CPU ordering (291-335). These establish independent bytes, event copying, reset, refusal atomicity, and split/whole equivalence.

Current working-tree `tests/vdp2_frame_contract.c` (modified/in flight): `build_literal_guest` (28-98) constructs a guest that writes VDP2 registers and one red VRAM pixel; `check_capability_and_copy_contract` (100-164) observes it only through `vs_instance_copy_video_frame` and asserts literal RGB555 bytes. This is the closest pixel-causality analog, not a pad-driven press/hold/release test. For source-built assembly and provenance, use `tests/fixtures/sh2-tracer/program.s`, `manifest.json`, and `scripts/build_sh2_tracer.py`; there is no tracked `vdp2-frame` fixture directory.

`CMakeLists.txt` already registers `vdp2_frame_contract` (193-196). Follow the existing bounded contract-test and offline GNU SH-2 fixture wiring; add no assembler dependency.

## Shared Patterns / No Analog Found

- Keep expected `SR`/`OREG` bytes literal and separate from emulator output; test released, press, hold, release, reset/no-input, refusal, and fresh-instance split/whole advances through the public API.
- Keep VDP2 reads observational via `vs_instance_copy_video_frame`; independently assert guest-caused pixel changes alongside pad bytes. The current VDP2 test has only one red-pixel setup, no pad causality.
- No existing SMPC register model, byte MMIO callbacks, in-flight command model, or fixed command-completion stage exists. Implement only the researched tuple and label synthetic cadence as profile policy.
- All named analog paths are git-tracked sources; no install/runtime mirrors were used.

## Metadata

**Analog search scope:** `include/virtuasaturn`, `src`, `tests`, `tests/fixtures`, `scripts`, `CMakeLists.txt`.  
**Pattern extraction date:** 2026-11-10.
