# Phase 22: Branches and exceptions - Pattern Map

**Mapped:** 2026-12-05  
**Files analyzed:** 12 implementation/test/verification paths identified  
**Analogs found:** 12 / 12

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|-------------------|------|-----------|----------------|---------------|
| `src/sh2.c` | model | transform | `src/sh2.c` existing branch and fault paths | exact for dispatch/branching; partial for exceptions |
| `src/sh2.h` | model | transform | `src/sh2.h` CPU state and private CPU/core seam | role-match |
| `src/core.c` (only if the injected waiting check needs a core-side seam) | model | request-response | `src/core.c` bounded bus, fault record, tick loop | role-match |
| `tests/sh2_noncontrol_contract.c` (extend or use as the test harness pattern) | test | transform | `tests/sh2_noncontrol_contract.c` | exact |
| `tests/fixtures/sh2-noncontrol/vectors.h` (extend or mirror in a control fixture) | test | transform | `tests/fixtures/sh2-noncontrol/vectors.h` | exact |
| `tests/kernels/<comparison-kernel>.c` (only if a new compiled comparison is needed) | test | batch | `tests/kernels/noncontrol_results.c` | role-match |
| `tests/kernels/expected-vectors.json` | config | batch | existing per-kernel host vectors | exact |
| `tests/kernels/provenance.json` | config | batch | existing per-kernel source/image records | exact |
| `tests/kernels/README.md` (if the comparison recipe or coverage description changes) | utility | batch | `tests/kernels/README.md` | role-match |
| `scripts/build_sh2_kernels.py` | utility | batch | `scripts/build_sh2_kernels.py` | exact |
| `CMakeLists.txt` (if adding a distinct contract target) | config | batch | existing headless contract registration | exact |
| `scripts/check.py` (if adding a distinct contract target) | utility | batch | literal headless test allowlist and source identities | exact |

The phase documents name these existing seams but leave whether the control vectors share the Phase 21 contract or use a new dedicated contract to implementation choice. The table preserves that choice. Existing candidate analogs were verified as git-tracked with `git ls-files`; no ignored runtime mirror is named.

## Pattern Assignments

### `src/sh2.c` (model, transform)

**Analog:** `src/sh2.c`

The dispatcher snapshots the current PC, next PC, and pending target before executing the decoded instruction. Preserve that local staging, add profile-6 forms without changing legacy profile admission, and keep branch target computation in one place.

**Profile gating and fault/refusal order** (lines 164-207, 392-407):

```c
/* The Phase 20 baseline enabled 23 forms across profiles 1-5. Keep that admission
 * unchanged; profile 6 adds new forms through its explicit rule below. Every
 * other form, valid or invalid, remains an unknown opcode. */
static int sh2_form_enabled(vs_sh2_form form, vs_sh2_rules rules)
{
    const int direct = rules == VS_SH2_RULES_DIRECT || rules == VS_SH2_RULES_PROFILE6;
    const int shared_or_direct = rules == VS_SH2_RULES_SHARED || direct;
    ...
    case VS_SH2_FORM_MOV_B_RM_AT_DEC_RN:
    case VS_SH2_FORM_MOV_W_RM_AT_DEC_RN:
    case VS_SH2_FORM_MOV_L_RM_AT_DEC_RN:
        return rules == VS_SH2_RULES_PROFILE6;
    ...
}
```

```c
if (in_delay_slot && sh2_is_direct_control(insn.form)) {
    vs_core_record_fault(instance, VS_GUEST_FAULT_ILLEGAL_DELAY_SLOT, pc, opcode, 1, 0, 0);
    return;
}
if (!sh2_form_enabled(insn.form, rules)) {
    vs_core_record_fault(instance, VS_GUEST_FAULT_UNKNOWN_OPCODE, pc, opcode, 1, 0, 0);
    return;
}
```

The current gate treats PC-relative `MOV.W`/`MOV.L` in a slot as unsupported (lines 396-402); D-06 supersedes that restriction for profile 6. Keep the slot legality check distinct from the acceptance no-accept latch.

**Branch latching and completion** (lines 862-887, 1110-1117):

```c
case VS_SH2_FORM_BRA_DISP:
case VS_SH2_FORM_BSR_DISP: {
    const uint32_t target = pc + UINT32_C(4) + (uint32_t)insn.disp * UINT32_C(2);
    if (insn.form == VS_SH2_FORM_BSR_DISP) cpu->pr = pc + UINT32_C(4);
    cpu->delay_target = target;
    cpu->delay_pending = UINT32_C(1);
    cpu->pc = next_pc;
    return;
}
...
if (in_delay_slot) {
    cpu->pc = latched_target;
    cpu->delay_pending = UINT32_C(0);
    cpu->delay_target = UINT32_C(0);
} else {
    cpu->pc = next_pc;
}
```

`MOV.W`/`MOV.L` slot operands should use the target-relative base selected by D-06. Existing `MOVA` demonstrates the target-plus-two alignment convention (lines 1093-1098):

```c
const uint32_t pc_base = in_delay_slot ?
                         ((latched_target + UINT32_C(2)) & ~UINT32_C(3)) :
                         ((pc + UINT32_C(4)) & ~UINT32_C(3));
cpu->registers[0] = pc_base + (uint32_t)insn.disp * UINT32_C(4);
```

**Operand refusal and state commit** (lines 898-909, 1119-1129):

```c
const uint32_t old_base = cpu->registers[n];
const uint32_t old_source = cpu->registers[m];
address = old_base - (uint32_t)width;
if (address & (uint32_t)(width - 1U)) goto alignment_fault;
if (!vs_core_write(instance, address, width, old_source)) goto range_fault;
cpu->registers[n] = address;
```

Only commit the pre-decrement after the write succeeds. Use the same fault label path to report the bus's typed refusal at its refused address. For exception entry, apply the same CPU commit discipline but stage both frame writes and the vector read before making either stack write visible.

### `src/sh2.h` (model, transform)

**Analog:** `src/sh2.h`

This is an internal-only CPU/core seam; it is deliberately not the installed public API. Add the acceptance-window state beside the architectural branch-delay state and keep internal test injection private. Do not add public interrupt availability or delivery APIs.

**State and internal bus contract** (lines 22-34, 53-78):

```c
typedef struct {
    uint32_t registers[16];
    uint32_t pc;
    uint32_t pr;
    uint32_t sr;
    uint32_t gbr;
    uint32_t vbr;
    uint32_t mach;
    uint32_t macl;
    uint32_t delay_pending;
    uint32_t delay_target;
    uint32_t waiting_for_interrupt;
} vs_cpu;
```

```c
int vs_core_read(vs_instance *instance, uint32_t address, size_t width, uint32_t *out_value);
int vs_core_write(vs_instance *instance, uint32_t address, size_t width, uint32_t value);
void vs_core_record_fault(vs_instance *instance, vs_guest_fault_kind kind, uint32_t pc,
                          uint32_t opcode, uint32_t opcode_valid, uint32_t address,
                          uint32_t address_valid);
void vs_sh2_step(vs_instance *instance, vs_cpu *cpu);
```

The `vs_core_*` declarations exist for cross-translation-unit calls and remain private. Use them for exception frame/vector accesses; keep architectural transitions in `vs_sh2_step` helpers.

### `src/core.c` (conditional internal integration, model, request-response)

**Analog:** `src/core.c`

The CPU consumes a bounded read/write result and reports the refused address as a typed fault. The core counts one attempted dispatch tick even when the dispatch faults. For D-04/D-09, keep any injected pending-source value internal and feed it only to the waiting/acceptance check.

**Bounded reads and writes** (`src/core.c`, lines 1443-1473):

```c
int vs_core_read(vs_instance *instance, uint32_t address, size_t width, uint32_t *out_value)
{
    ...
    source = data_pointer(instance, address, width, 0);
    if (source == NULL) return 0;
    if (width == 1U) *out_value = (uint32_t)source[0];
    else if (width == 2U) *out_value = (uint32_t)read_u16_be(source);
    else *out_value = read_u32_be(source);
    return 1;
}

int vs_core_write(vs_instance *instance, uint32_t address, size_t width, uint32_t value)
{
    return write_guest_data(instance, address, width, value);
}
```

Each call is individually bounded; two calls are not an atomic transaction. If frame atomicity needs a preflight/staging helper, keep it narrow and private. `write_guest_data` validates the destination before writing and stores big-endian bytes only after admission (lines 1332-1339).

**Typed fault and tick behavior** (`src/core.c`, lines 476-497, 1553-1577):

```c
static void record_fault(vs_instance *instance, vs_guest_fault_kind kind,
                         uint32_t pc, uint32_t opcode, uint32_t opcode_valid,
                         uint32_t address, uint32_t address_valid)
{
    instance->fault.kind = kind;
    instance->fault.pc = pc;
    instance->fault.opcode = opcode;
    instance->fault.address = address;
    instance->fault.opcode_valid = opcode_valid;
    instance->fault.address_valid = address_valid;
}
```

```c
vs_sh2_step(instance, &instance->cpus[i]);
if (instance->fault.kind != VS_GUEST_FAULT_NONE) {
    instance->fault_cpu = i;
    break;
}
...
++instance->diagnostic_ticks;
/* After the tick's CPU, SMPC and graphics work; a faulting tick still counts. */
++result.consumed_ticks;
```

No `include/virtuasaturn/core.h` change is indicated: Phase 22 keeps profile 6's public interrupt availability unchanged and does not add a guest-visible source or wake path.

### `tests/sh2_noncontrol_contract.c` (test, transform)

**Analog:** `tests/sh2_noncontrol_contract.c`

Use the existing white-box setup to run actual decoded words through `vs_instance_advance`, capture CPU/memory prestate, and compare the complete poststate and fault tuple. A branch/exception-specific contract can mirror this harness if the existing non-control test should remain focused.

**Harness and state snapshot** (lines 1-9, 18-30, 367-429):

```c
#include "../src/core.c"
#include "../src/scsp.c"
#include "../src/sh2_decode.c"
#include "../src/sh2.c"
#include "fixtures/sh2-noncontrol/vectors.h"
```

```c
sh2nc_capture_architecture(&instance->cpus[0], &before);
expected = before;
...
status = vs_instance_advance(instance, vector->requested_ticks, &result);
if (status != VS_OK || ... expected fault/tick fields ...) goto done;
if (!sh2nc_check_architecture(vector->name, &instance->cpus[0], &expected) ||
    !sh2nc_check_memory(instance, vector)) goto done;
```

Extend the snapshot comparison to cover any new internal acceptance latch. For refused exception entry and RTE reads, assert the specified unchanged PC/SR/SP/delay state and unchanged memory in addition to the typed terminal fault. Keep vectors manual-referenced; the contract checks CPU semantics, not Saturn hardware truth.

### `tests/fixtures/sh2-noncontrol/vectors.h` (test, transform)

**Analog:** `tests/fixtures/sh2-noncontrol/vectors.h`

Vectors are declarative records containing the guest word, expected decoded form, manual section, initial state, expected state, tick/fault outcome, and before/after memory spans (lines 10-64). Add branch and exception cases in this schema or copy its declarative style into a control-specific fixture.

**Manual citation and representative delayed-slot case** (lines 734-740, 1648-1666):

```c
/* Rev. 5 manual section references describe base SH-2 semantics, not hardware
 * measurements. Later instruction-family plans add their vectors beside the
 * implementation that makes each form executable. */
static const sh2nc_vector sh2nc_vectors[] = {
```

```c
{ .name = "MOVA uses the latched branch target in a delay slot",
  .guest_word = UINT16_C(0xa001), .expected_form = VS_SH2_FORM_BRA_DISP,
  .manual_section = "Renesas Rev. 5 sec. 6.1.37",
  ...
  .expected_destination = UINT32_C(0x06004010),
  .expected_consumed_ticks = UINT64_C(2),
  .expected_consumed_instructions = UINT64_C(2), ... },
```

For D-02/D-08 refusal cases, represent each affected memory span's `before` and `after` bytes identically. Record the vector number/address and saved-PC expectation next to the manual citation; avoid treating manual pipeline PC notation as the core's current PC.

### `tests/kernels/<comparison-kernel>.c` (conditional test, batch)

**Analog:** `tests/kernels/noncontrol_results.c`

This is a freestanding C kernel compiled for both host expectations and SH-2 execution. Use opaque input tables and observable volatile/local results so the compiler emits meaningful instructions, then write result words through `KERNEL_RESULT(i)`. The existing 17-word result shape is fixed by `tests/kernels/kernel.h` and consumed by the runner. New control-flow coverage should remain bounded by the builder's image and guest tick limits.

**Source shape** (`tests/kernels/noncontrol_results.c`, lines 1-7, 16-28, 74-90):

```c
/* Original kernel: controlled indexed byte/word loads and stores ...
 * Every host expression is defined by C17 ... */
#include "kernel.h"

void kernel_main(void)
{
    ...
    uint32_t result[KERNEL_RESULT_COUNT] = {0u};
```

```c
KERNEL_RESULT(0u) = result[0];
...
KERNEL_RESULT(16u) = result[16];
```

Do not add guest images or toolchain artifacts to source control. The builder owns admission, host computation, image construction, and execution.

### `tests/kernels/expected-vectors.json` and `tests/kernels/provenance.json` (config, batch)

**Analogs:** same files, existing kernel entries.

Expected result words record a host-sanitized build of that exact source; provenance separately binds source/image digests and compiler evidence. The current vector entry shows the field shape (`tests/kernels/expected-vectors.json`, lines 147-169):

```json
"noncontrol_results": {
  "origin": "host build under halting address and undefined-behavior sanitizers",
  "source": "tests/kernels/noncontrol_results.c",
  "source_sha256": "...",
  "words": ["ffffff80", "ffffff80", "00000080", "00008000"]
}
```

If a new current comparison kernel is added, update its host vector and provenance through the existing recipe. Keep generated binaries out of the repository. Coverage reporting must distinguish host expectations from guest/profile-6 comparisons.

### `tests/kernels/README.md` (conditional utility, batch)

**Analog:** `tests/kernels/README.md`

Document what the checked-in recipe actually does and distinguish host expectation generation from profile-6 guest comparisons. The existing document keeps kernel files, expected vectors, provenance, runner, script modes, image limits, and uncommitted products explicit (lines 11-23, 46-64, 78-95). Update only if Phase 22 changes the recipe, coverage matrix, or negative controls.

### `scripts/build_sh2_kernels.py` (utility, batch)

**Analog:** `scripts/build_sh2_kernels.py`

The current architecture separates historical kernels from current comparison kernels (`KERNELS`, `CURRENT_KERNELS`, `ALL_KERNELS`, lines 68-71). Extend that explicit set model rather than assuming that a native expectation means a kernel ran in profile 6.

**Result validation** (lines 968-992):

```python
def check_current_result(name, outcome, runner_exit_status, expected_words):
    expected = validated_result_words(expected_words, "kernel_result_vector_malformed")
    ...
    if outcome["profile"] != RECORD_PROFILE: raise ValueError("kernel_profile_mismatch")
    if outcome["stop_reason"] == 3: raise ValueError("kernel_guest_fault")
    if outcome["stop_reason"] != 2: raise ValueError("kernel_incomplete_or_cap_stop")
    ...
    actual = validated_result_words(outcome["results"], "kernel_result_malformed")
    if actual != expected: raise ValueError("kernel_result_mismatch")
```

**Guest comparison loop and wrong-expectation control** (lines 1089-1097, 1385-1388):

```python
for kernel in CURRENT_KERNELS:
    entry = vector_kernels.get(kernel)
    ...
    status, line = start_runner(args.runner_path, Path(str(built[kernel]["image_path"])))
    check_current_result(kernel, line, status, entry.get("words"))
```

```python
changed = list(expected)
changed[0] = "ffffffff"
expect_code("kernel_result_mismatch", check_current_result,
            CURRENT_KERNELS[0], good, 0, changed)
```

ORC-04 explicitly also requires a withheld-kernel negative control; the current source exposes a wrong-vector control but no `withheld` control. Add that guard with the same fail-closed style, and make the profile-6 loop include every declared comparison kernel.

### `CMakeLists.txt` (conditional config, batch)

**Analog:** existing `sh2_noncontrol_contract` and `sh2_kernel_oracle` registration.

**Test registration** (`CMakeLists.txt`, lines 698-723):

```cmake
add_executable(sh2_noncontrol_contract tests/sh2_noncontrol_contract.c)
target_include_directories(sh2_noncontrol_contract PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
add_test(NAME sh2_noncontrol_contract COMMAND sh2_noncontrol_contract)
set_tests_properties(sh2_noncontrol_contract PROPERTIES TIMEOUT 10)
```

```cmake
add_test(NAME sh2_kernel_oracle COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/build_sh2_kernels.py"
    --output-dir ${CMAKE_CURRENT_BINARY_DIR}/sh2-kernel-oracle
    --verify --runner $<TARGET_FILE:kernel_runner> --profile 6
    --host-cc ${CMAKE_C_COMPILER})
```

If a dedicated test is added, register it in the project’s existing headless test block.

### `scripts/check.py` (conditional utility, batch)

**Analog:** `scripts/check.py` literal `REQUIRED` and `HEADLESS` sets (lines 35-59) and source identities (lines 451-470).

Add a new test name to both literal sets as appropriate, preserving the disjoint native set and explicit headless selection. Keep source identities for any new contract/vector source. The phase must not authorize native work.

## Shared Patterns

### Canonical decoder and invalid words

**Source:** `src/sh2_decode.h` lines 2-7, 61-81; `src/sh2_decode.c` lines 405-406, 431-455. The decoder returns one canonical form or `VS_SH2_FORM_INVALID`, extracts fields, and does not own machine state or slot legality. Reuse it; do not add a second branch/exception decoder.

### Bounded access, typed fault, and commit discipline

**Sources:** `src/sh2.h` lines 58-74; `src/core.c` lines 1443-1487; `src/sh2.c` lines 898-909, 1122-1129.

Use `vs_core_read`/`vs_core_write`, retrieve the sticky typed data refusal with `vs_core_data_fault`, and mutate CPU state only once all required accesses have succeeded. Existing bounded calls are individually atomic; the exception frame's two writes need an explicit narrow preflight/staging solution to satisfy D-02. RTE should read both words before changing any architectural field.

### Profile and timing boundary

**Sources:** `src/sh2.c` lines 164-207; `include/virtuasaturn/core.h` lines 138-145; `src/core.c` lines 1553-1577.

Keep legacy profile gates untouched. Profile 6 remains provisional with interrupts unavailable publicly. One synthetic tick belongs to each attempted instruction dispatch, including one that enters an exception; it is not an SH-2/Saturn timing claim.

### Oracle evidence separation

**Sources:** `tests/kernels/README.md` lines 3-9, 49-64; `scripts/build_sh2_kernels.py` lines 1037-1065, 1089-1097.

Native expected words, guest/profile-6 outcomes, manual-derived semantic vectors, and coverage reporting are distinct evidence. Report per-form coverage for semantic vectors and compiled kernels; do not infer hardware correctness from host/guest agreement.

### Headless selection

**Sources:** `CMakeLists.txt` lines 681-723; `scripts/check.py` lines 35-59. Keep new CPU contracts in the existing headless selection. Follow the project instructions for AppKit-OFF builds and fixture exclusions; this pattern map does not authorize CTest on an AppKit-ON tree or native tests.

## No Analog Found

The codebase has no matching implementation for an atomic exception frame, RTE restoration, slot-illegal vector selection, or an interrupt-acceptance/no-accept latch. `src/sh2.c` and the bounded bus are the nearest structural analogs, but they do not establish those new semantics. Build those paths from the locked decisions and Renesas manuals, keep PC-coordinate conversion at a single boundary, and test refused accesses against full CPU/memory snapshots. There is no current withheld-kernel control; implement it explicitly instead of copying the existing wrong-vector check alone.

## Metadata

**Analog search scope:** `src/`, `include/virtuasaturn/`, `tests/`, `tests/fixtures/`, `tests/kernels/`, `scripts/`, and `CMakeLists.txt`  
**Tracked-source check:** all named existing analogs were non-empty under `git ls-files -- <path>`  
**Pattern extraction date:** 2026-12-05
