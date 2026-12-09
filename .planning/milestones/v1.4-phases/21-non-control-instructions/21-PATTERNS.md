# Phase 21: Non-control instructions - Pattern Map

**Mapped:** 2026-12-04  
**Files analyzed:** 14 implementation, test, fixture, evidence, and registration targets (including one new vector file whose exact name is still open)  
**Analogs found:** 13 / 14 (the new manual-vector table has no semantic analog)

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|---|---|---|---|---|
| `src/sh2.h` | model | stateful execution | `src/sh2.h` | exact |
| `src/sh2.c` | controller / interpreter | decode-transform, request-response bus access | `src/sh2.c` | exact |
| `src/core.c` | service / reset integration | request-response | `src/core.c` | exact |
| `tests/execution_contract.c` | test | request-response, state/memory observation | `tests/execution_contract.c` | exact |
| `tests/kernels/arith_logic.c` | test kernel | batch transform | `tests/kernels/arith_logic.c` | exact |
| `tests/kernels/multiply_divide.c` | test kernel | batch transform | `tests/kernels/multiply_divide.c` | exact |
| `tests/kernels/narrow_memory.c` | test kernel | batch transform, guest memory I/O | `tests/kernels/narrow_memory.c` | exact |
| `tests/kernels/expected-vectors.json` | test data | batch comparison | `tests/kernels/expected-vectors.json` | exact |
| `tests/kernels/README.md` | test documentation | batch workflow | `tests/kernels/README.md` | exact |
| `scripts/build_sh2_kernels.py` | utility / oracle runner | batch build and compare | `scripts/build_sh2_kernels.py` | exact |
| `.planning/phases/20-cpu-seam-and-oracles/20-FIRST-FAILING-RUNS.json` | test evidence record | batch evidence metadata | same record | exact |
| `CMakeLists.txt` | config / test registration | batch registration | `CMakeLists.txt` | exact |
| `scripts/check.py` | utility / check policy | batch selection and identity hashing | `scripts/check.py` | exact |
| `tests/fixtures/<manual-derived-vectors>` (new; filename not locked) | test fixture | table-driven transform and refusal checks | `tests/sh2_decode_forms.py` is a nearby plain-data precedent, not a semantic-vector analog | partial |

The CONTEXT and RESEARCH identify `src/sh2_decode.h` and `src/sh2_decode.c` as the canonical decoder seam, but Phase 21 does not require new opcode forms: it executes already-decoded non-control forms. Keep decoder changes out unless inspection finds a specifically missing canonical decode. Existing decoder validity and form names are reusable inputs; execution admission belongs in `src/sh2.c`.

## Pattern Assignments

### `src/sh2.c` (interpreter, decode-transform and bus request-response)

**Analog:** `src/sh2.c` (self; current execution switch and profile gate)

**Imports pattern** (`src/sh2.c:1-2`):

```c
#include "sh2.h"
#include "sh2_decode.h"
```

Keep CPU execution dependent on the internal CPU seam and canonical decoder. Do not introduce a public API or another decoder.

**Profile gating and refusal pattern** (`src/sh2.c:28-65`, `108-155`):

```c
if (!sh2_form_enabled(insn.form, rules)) {
    vs_core_record_fault(instance, VS_GUEST_FAULT_UNKNOWN_OPCODE, pc, opcode, 1, 0, 0);
    return;
}
```

`vs_sh2_step` decodes first, handles delay-slot restrictions, checks profile-specific unsupported forms, then calls `sh2_form_enabled`; refusal records a typed fault and returns before dispatch. Add each new non-control form to the profile-6 admission cases and execution switch. Preserve the rule that profiles 1-5 keep their existing behavior. The switch helper around `src/sh2.c:28-65` is the direct analog for gating; the execution preamble at `src/sh2.c:108-155` is the direct analog for the order of validation and dispatch.

**Staging and errors** (`src/sh2.c:206-240`, `260-270`):

Existing memory instructions compute address/width and keep a read result in a local before updating the destination; a failed `vs_core_read` or `vs_core_write` branches to the typed range-fault path. Faulting instructions return without advancing the PC. For RMW, MAC, and auto-update forms, snapshot operands and stage all architectural results locally; commit CPU state only after every required access succeeds. Do not add a general bus transaction interface. See the nearby refused-store contract below for the observable memory/PC postcondition.

**CPU state** (`src/sh2.h:22-30`, `47-67`):

The internal `vs_cpu` model owns architectural registers and execution state; core bus read/write and typed fault recording are internal services declared at the same seam. Extend this state for SR, GBR, VBR, MACH, and MACL as required by the locked design. SR is canonical and T must be derived from SR; do not preserve an independently mutable T field. Keep the new profile's zero policy in reset/load integration rather than relying on `calloc` as an undocumented policy.

### `src/core.c` (reset/load integration and bounded guest bus)

**Analog:** `src/core.c`

The relevant existing sections are reset at `src/core.c:423-445`, direct-load initialization at `src/core.c:827-852`, mapping validation at `src/core.c:1220-1264`, and bus services at `src/core.c:1442-1485`. Use these as the reset and existing bounded read/write patterns. Reset/load currently initialize PC and R15; initialize newly modeled architectural fields explicitly to zero at the same lifecycle boundary, preserving the existing PC/R15 behavior. Keep guest memory/device access routed through `vs_core_read` and `vs_core_write`; a refusal must preserve the instruction's staged architectural effects.

### `tests/execution_contract.c` (CPU behavior and refusal postconditions)

**Analog:** `tests/execution_contract.c`

**Setup and cleanup pattern** (`tests/execution_contract.c:9-27`):

```c
static int create_instance(vs_instance **instance)
{
    return vs_instance_create(VS_PROFILE_DIRECT_DIAGNOSTIC, instance) == VS_OK;
}

static int destroy_instance(vs_instance **instance)
{
    return vs_instance_destroy(instance) == VS_OK && *instance == NULL;
}
```

Use the existing public contract style for a bounded program image, advance, and observable state. The refused MOV.L case at `tests/execution_contract.c:379-427` is the important atomicity analog: snapshot and assert guest memory, PC/fault outcome, and relevant CPU state after a failed write. Extend it with refused final writes, second reads for MAC, same-register post-increment/decrement cases, SR flags, and division-step sequences as appropriate. Keep expected values manual-derived and local to the contract or a dedicated vector table.

### `tests/fixtures/<manual-derived-vectors>` (new vector file; path/name open)

**Analog:** `tests/sh2_decode_forms.py` for a checked-in, plain-data table; no exact existing oracle of instruction-step semantics was identified.

`tests/sh2_decode_forms.py` keeps reference form data separate from runner/tool output. Follow that separation: store fixed opcode/operand inputs and manual-derived expected results as data, and have a contract test evaluate them. Include the relevant intermediate state for DIV1 step flags and multi-access refusals, not just the final quotient. Keep the table scoped to Phase 21 forms; Phase 22 owns the full per-form oracle inventory. The exact vector-file organization is explicitly left to planner discretion.

### `tests/kernels/arith_logic.c` and sibling original kernels (compiled coverage)

**Analogs:** `tests/kernels/arith_logic.c`, `tests/kernels/multiply_divide.c`, `tests/kernels/narrow_memory.c`

**Defined C arithmetic and operand table** (`tests/kernels/arith_logic.c:1-18`):

```c
/* Original kernel: add, subtract, negate, and, or, xor, not, shifts, byte
 * swap, sign and zero extension of 8- and 16-bit values, and signed and
 * unsigned compares over fixed operand tables. No undefined or
 * implementation-defined behavior: unsigned arithmetic only, shift counts
 * below 32, and widening conversions of signed table entries. */
#include "kernel.h"
static const uint32_t k_word[8] = {
    0x00000000u, 0x00000001u, 0x7fffffffu, 0x80000000u,
    0xffffffffu, 0x12345678u, 0x0000ff80u, 0xdeadbeefu
};
```

Extend original C kernels only where the compiler emits useful instruction coverage. Preserve defined host C behavior: unsigned wrap, guarded shift counts, and a quotient domain excluding zero divisors and `INT32_MIN / -1`. Use manual vectors for instruction forms the compiler does not reliably emit. `tests/kernels/README.md:1-21` defines the host-sanitized expectation source and 17 result-word contract; update `expected-vectors.json` and the README only with corresponding reproducible source changes.

### `scripts/build_sh2_kernels.py` (kernel evidence and Phase 20 record)

**Analog:** `scripts/build_sh2_kernels.py`

The header policy at `scripts/build_sh2_kernels.py:12-22` requires the first Phase 21 instruction-enabling commit to set only `outcome_pinned=false` in the Phase 20 first-failure record, preserving its body and all digests. Keep its compiler admission, host-sanitized expectations, runner checks, and bounds intact. Kernel verification can become incomplete when its pinned local toolchain is absent; that is not a pass.

**Record target:** `.planning/phases/20-cpu-seam-and-oracles/20-FIRST-FAILING-RUNS.json`

This is a one-key metadata update in the same commit that first enables an instruction form: set `outcome_pinned` to `false`; preserve the record body, commit identity, per-kernel source/image digests, and all other keys.

### `CMakeLists.txt` and `scripts/check.py` (headless registration)

**Analogs:** `CMakeLists.txt:384-391`, `CMakeLists.txt:698-718`, `scripts/check.py:21-58`, `scripts/check.py:434-460`

**Contract registration** (`CMakeLists.txt:384-391`):

```cmake
add_executable(execution_contract tests/execution_contract.c)
target_link_libraries(execution_contract PRIVATE virtuasaturn)
add_test(NAME execution_contract COMMAND execution_contract)
set_tests_properties(execution_contract PROPERTIES TIMEOUT 10)
```

Register new contract/vector checks in the existing headless test block, with a bounded timeout justified by the existing budget. `scripts/check.py` maintains literal required/headless test sets and an explicit source-identity list; update all applicable lists when adding files or tests. Keep checks under `scripts/check.sh --headless` (and `--sanitize` when applicable). Do not change native-test authority, the global deadline, image cap, or CTest fixture behavior. For the kernel oracle, preserve `SKIP_RETURN_CODE 77` as the existing “toolchain incomplete” convention (`CMakeLists.txt:713-718`).

## Shared Patterns

### Instruction admission and profile isolation

**Source:** `src/sh2.c:28-65`, `108-155`  
**Apply to:** all newly executable forms

Admission remains an explicit form switch keyed by profile rules. Unknown forms remain typed unknown-opcode refusals. Preserve the current check order for fetch, delay-slot/control policy, unsupported forms, and admission.

### Atomic CPU updates and bounded bus access

**Source:** `src/sh2.c:206-240`, `src/sh2.h:47-67`, `src/core.c:1442-1485`  
**Apply to:** loads/stores, RMW, MAC, and any instruction whose result follows a guest access

Take source snapshots, use only existing core bus methods, stage changes, and commit architectural state after all required accesses succeed. Retain typed fault details and the instruction PC on refusal. For writes that can be refused, verify that guest memory is also unchanged.

### Headless test identity and evidence

**Source:** `CMakeLists.txt:384-391`, `698-718`; `scripts/check.py:21-58`, `434-460`; `tests/kernels/README.md:58-77`  
**Apply to:** every new contract test, fixture, or kernel

Keep test registration and headless classification synchronized, add tracked sources/fixtures to the source identity list, and use the current original-kernel recipe. Do not run or register native tests as part of this phase.

## No Analog Found

| File | Role | Data Flow | Reason |
|---|---|---|---|
| `tests/fixtures/<manual-derived-vectors>` (new; exact filename not locked) | test fixture | batch / table-driven transform | Existing decoder form data is plain data, but the repository has no independent manual-derived execution-vector table for all these instruction semantics. |

## Metadata

**Analog search scope:** `src/`, `tests/`, `tests/kernels/`, `tests/fixtures/`, `scripts/`, root `CMakeLists.txt`  
**Files scanned:** 13 tracked analog/source targets plus the new-vector location search  
**Pattern extraction date:** 2026-12-04
