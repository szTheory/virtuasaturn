# Phase 20: CPU seam and oracles - Pattern Map

**Mapped:** 2026-12-01
**Files analyzed:** 28 (10 new source/test/script groups, 18 modified)
**Analogs found:** 25 exact or role-match / 28; 3 partial or none (see No Analog Found)
All analog paths below were checked with `git ls-files` (tracked). The pinned tools under `build/research-sh2-*` are ignored local tools, named as tools only, never as analogs. Excerpts are copy targets; line numbers are from the tree at HEAD 2674279.

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match |
|---|---|---|---|---|
| `scripts/check.py` (WR-01, REQUIRED/HEADLESS, `files` list) | script/gate | request-response | itself, `check_headless_selection` :201-226, cache assert :341-342 | exact |
| `tests/qualification_evidence_contract.py` (WR-01 mutations, `len(HEADLESS)` pin :853, skipped row) | test | transform | `test_selection_mutations` :893-935, `test_exact_required_set` :398-405 | exact |
| `src/sh2.h`, `src/sh2.c` (execution, `vs_cpu` typedef) | service | event-driven step | `step_cpu` core.c:1449-1616 + helpers :319-348, :430-453 | exact (move) |
| `src/sh2_decode.h`, `src/sh2_decode.c` (pure decoder, 142 forms) | utility | transform | `direct_control_instruction` core.c:430-453, `step_cpu` mask chain :1494-1597 | partial |
| `src/core.c` (bus fns, profile 6 wiring, tuple, remove CPU) | service | CRUD/bus | itself: predicates :112-132, `vs_profile_get` :583-596, `vdp2_configuration_admitted` :355-385 | exact |
| `include/virtuasaturn/core.h` (enum 6) | config/API | n/a | enum :138-144 | exact |
| `CMakeLists.txt` (library list :29, registrations, SKIP, mutant) | config | n/a | :29, :626-632, :643-647 | exact / mutant none |
| 4 textual-include tests (`execution_overflow.c`, `graphics_work_overflow.c`, `audio_fault_contract.c`, `smpc_contract.c`) | test | request-response | their own :1-2 includes; `audio_fault_contract.c` :1-12 `fc_` prefix | exact |
| `tests/installed_consumer.py` `source_identities` :293-297; `tests/audio_profile_contract_runner.py` :72-73 | script/test | transform | in place | exact |
| `tests/sh2_decode_dump.c` (dumper) | test | batch/file-I/O | `tests/sanitizer_halt_control.c`, `execution_overflow.c` :1-2 | role-match |
| `tests/sh2_decode_oracle.py` (objdump sweep + mutant control) | test | batch | `tests/sanitizer_halt_contract.py`, `scripts/sh2_admission.py` tool fns | role-match |
| `scripts/build_sh2_kernels.py` (+ `tests/kernels/*.c`, crt0, `expected-vectors.json`, provenance) | script | batch | `scripts/build_sh2_tracer.py` `build_once` :642-668, `main` :835-871 | role-match |
| `tests/kernel_runner.c` + Python kernel test | test | request-response | `tests/vdp2_frame_contract.c` + `vdp2_frame_contract_runner.py`; `tracer_record.py` | role-match |
| pre-change capture driver + white-box sweep TU | test | batch | `direct_load_contract.c` `expect_direct_fault` :440-463 | role-match |
| profile-6 contract C test (+ profile 6 rows in existing tests) | test | request-response | `profile_contract.c` :36-90, `graphics_profile_contract.c` :40-50, :246 | exact |
| `tests/host_audio_sink_contract.c` :1001-1002; `tests/installed/audio_consumer.c` :196 | test | data edit | in place | exact |
| `docs/api-contract.md`, `docs/qualification.md`, `README.md` | doc | n/a | api-contract.md :19, :125-142; qualification.md :1330-1392 | exact |
| `20-FIRST-FAILING-RUNS.md`, pre-change records (phase dir) | record | n/a | `19-LAUNCH-CHECK.md` | role-match |

## Pattern Assignments

### `src/sh2.c` / `src/sh2.h` (service, step function) - analog `src/core.c` step_cpu

Move verbatim, change only the bus calls. Keep type name `vs_cpu` and its seven field names (tests read `cpus[0].pc/.registers/.waiting_for_interrupt/.delay_*`). core.c:32-40:
```c
typedef struct {
    uint32_t registers[16];
    uint32_t pc, pr, t, delay_pending, delay_target, waiting_for_interrupt;
} vs_cpu;   /* real source has one field per line */
```
Prologue to preserve (core.c:1461-1492): rules flags, alignment fault first, fetch, then slot gating.
```c
int shared = instance->profile_id == VS_PROFILE_SHARED_DIAGNOSTIC;
int direct_load = is_direct_load_profile(instance->profile_id);
int in_delay_slot = direct_load && cpu->delay_pending != 0U;
if (pc & UINT32_C(1)) { record_fault(instance, VS_GUEST_FAULT_FETCH_ALIGNMENT, pc, 0, 0, 0, 0); return; }
source = direct_load ? direct_load_ram_pointer(instance, pc, 2U) :
         (memory_range_valid(pc, 2U) ? instance->memory + pc : NULL);
if (source == NULL) { record_fault(instance, VS_GUEST_FAULT_FETCH_RANGE, pc, 0, 0, pc, 1); return; }
```
Tail/fault labels to preserve (core.c:1599-1615), including the sticky side channel (Pitfall 7):
```c
alignment_fault: record_fault(instance, VS_GUEST_FAULT_DATA_ALIGNMENT, pc, opcode, 1, address, 1); return;
range_fault:
    if (instance->data_access_fault != VS_GUEST_FAULT_NONE)
        record_fault(instance, instance->data_access_fault, pc, opcode, 1, instance->data_fault_address, 1);
    else record_fault(instance, VS_GUEST_FAULT_DATA_RANGE, pc, opcode, 1, address, 1);
```
Bus the CPU needs (all stay in core.c, become non-static `vs_core_*`, declared in `sh2.h`, absent from `core.h`): fetch via `direct_load_ram_pointer` :976-984; reads via `data_pointer` :1245-1271 plus the SCSP window special case :1569-1581 (`vs_scsp_read16` then `set_data_fault`); writes via `write_guest_data` :1290-1311 (also does SCSP and SNDON refusal); `record_fault` :508-522; `set_data_fault` :525-529. Predicates read inside the CPU (`is_audio_profile` :1569) must arrive as a bus-side call or a rules argument so `sh2.c` needs no core.c statics.

Static-name rule (Pitfall 1): four tests include core.c and scsp.c in one TU under `-Wall -Wextra -Wpedantic -Werror`. Copy the prefix discipline from `tests/audio_fault_contract.c:1-12` ("every helper is fc_-prefixed so it cannot collide with a core.c or scsp.c static"): use `sh2_`-prefixed statics in `sh2.c`/`sh2_decode.c`; do not re-declare `read_u16_be`, `sign_extend_imm8` (:319), `sign_extend_disp12` (:337), `signed_ge_u32` (:344) under the same names in a TU that also includes core.c. `terminal_waiting` :1618-1627, the tick loop :1629-1728, `clear_execution_state` :455 stay in core.c; the only call site becomes `vs_sh2_step(instance, &instance->cpus[i])` at :1688.

### `src/sh2_decode.c` / `.h` (utility, pure transform) - partial analog `direct_control_instruction`

Style to copy (core.c:430-443): `UINT16_C` literals, mask-and-compare on a `uint16_t`, no machine state:
```c
(opcode & UINT16_C(0xf0ff)) == UINT16_C(0x400b) || /* JSR @Rn */
(opcode & UINT16_C(0xf0ff)) == UINT16_C(0x402b) || /* JMP @Rn */
opcode == UINT16_C(0x000b) ||                      /* RTS */
```
Field extraction to copy (core.c:1478-1479): `n = (opcode >> 8) & 15U; m = (opcode >> 4) & 15U;`, imm via `sign_extend_imm8`, disp12 via `sign_extend_disp12` :337-342. Decision-locked: `switch` on the decoded form in `sh2.c`, no computed goto, no table copied from tool output; decoder includes only `<stdint.h>` and its own header; returns `vs_sh2_insn {form,n,m,imm,disp}` by value; form enum covers all 142 forms now (execution of the existing 23 only). Row-per-form comments name the manual section, never objdump output. Nothing indexes an array by opcode bits (security table: oob index).

### `src/core.c` + `core.h` profile 6 wiring (config) - analog: itself

core.h:138-144, append (additive, one-way):
```c
    VS_PROFILE_DIRECT_LOAD_GRAPHICS = 4,
    VS_PROFILE_DIRECT_LOAD_AUDIO = 5,
    VS_PROFILE_DIRECT_LOAD_SH2 = 6
```
core.c:112-132 predicates: add `is_sh2_profile`, and extend `is_graphics_profile` (not `is_audio_profile`):
```c
/* Profile 5 is profile 4 plus the SCSP stream seam, so it shares every graphics path. */
static int is_graphics_profile(vs_profile_id p)
{ return p == VS_PROFILE_DIRECT_LOAD_GRAPHICS || is_audio_profile(p) || is_sh2_profile(p); }
```
That one edit carries profile 6 through `data_pointer` :1249, `write_guest_data` :1313, `terminal_waiting` :1621, advance :1645/:1653/:1694/:1722, `vs_video_capability` :618, `vs_graphics_profile_get` :632, `vs_instance_graphics_work_get` :665. Do not touch :1700 (`profile_id == VS_PROFILE_DIRECT_LOAD` frame timer, profile 3 only).

`vs_profile_get` core.c:583-589 (name chain to extend; add the machine string saying provisional, graphics, no audio, interrupts and timing unavailable):
```c
out_info->name = profile_id == VS_PROFILE_DIRECT_LOAD ? "direct-load-sh2-tracer" :
    is_audio_profile(profile_id) ? "direct-load-scsp-audio" : "direct-load-vdp1-graphics";
```
`vs_graphics_profile_get` :633-637 already zeroes `interrupts_available`/`hardware_timing_qualified` (fields in `vs_graphics_profile_info`, core.h:171) and sets `.audio_available = (uint32_t)is_audio_profile(profile_id)`, so profile 6 reports 0 with no struct change.

Tuple (C2): `vdp2_configuration_admitted` :355-385 hard-codes `{0x010U, UINT16_C(0x44ef)}`, `{0x012U, UINT16_C(0xffff)}` in a static table, used by `graphics_composition_admitted` :1054-1062 and `publish_vdp2_frame` :398. Make only the CYCA0L/U expectation depend on `instance->profile_id` (profile 6 gets the new pair, still `GRAPHICS_CONFIGURATION` refusal otherwise via :1120); profiles 3-5 keep 44EF/FFFF. The new pair is decided by a recorded primary re-read, written beside the Phase 19 recheck in `docs/qualification.md` :1330-1358 before any test pins it.

### Profile-6 contract test (test) - analog `tests/profile_contract.c`, `tests/graphics_profile_contract.c`

Copy `CHECK` macro and `same_text` helper (profile_contract.c:8-20), the per-profile name/machine tables (:36-60) and the sentinel-preserving refusal checks (`memset(&graphics,0xa5,...)`; `memcpy(&sentinel,...)`; `== VS_UNSUPPORTED && memcmp(...)==0`, :55-68). Copy graphics assertions from graphics_profile_contract.c:44-47 (`!info.audio_available && ... && !info.interrupts_available && !info.hardware_timing_qualified`). Tuple pin is a data array (graphics_profile_contract.c:246): `const uint16_t values[]={0x8000,0x44ef,0xffff,0x0101,0x32,1,1,0x20,2,1};` - the profile-6 test supplies the new CYCA values and proves 44EF/FFFF is refused there while profiles 3-5 still admit it. Existing 44ef pins that must stay unchanged: `audio_profile_contract.c:476`, `smpc_contract.c:25`, `vdp2_frame_contract.c:33`, `installed/consumer.c:325`.

Stale-literal edits (data only): `tests/host_audio_sink_contract.c:1001-1002` `(vs_profile_id)6` becomes `(vs_profile_id)7` (`vs_host_scope_text`, `src/host/macos/audio_sink.h:328-332`, returns NULL for anything but 3/4/5 so it still passes, only intent goes stale). `tests/profile_contract.c:36-37` add `VS_PROFILE_DIRECT_LOAD_SH2==6`. `tests/installed/audio_consumer.c:196` loops `id <= 4`; extending to 6 edits a copied file (tiny, within 46,873 B headroom; confirm by `wc -c`).

### Pre-change capture + white-box sweep (test, batch) - analog `tests/direct_load_contract.c`

Per-word classification driver: copy the load/advance/compare shape of `expect_direct_fault` (:440-463):
```c
if (vs_instance_create(VS_PROFILE_DIRECT_LOAD, &instance) != VS_OK ||
    vs_instance_load_direct(instance, program, size, VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                            VS_DIRECT_LOAD_DEFAULT_ADDRESS) != VS_OK ||
    vs_instance_advance(instance, attempts, &result) != VS_OK) goto done;
... result.fault_kind == kind && result.fault_pc == fault_pc && result.fault_opcode == opcode ...
```
Profile loaders (drive per profile): 1 `vs_instance_load(i,img,n,0,0)` (core.c:821-853, cap 4,096); 2 `vs_instance_load_shared(i,img,n,0,64)` (:1366-1381, master only); 3-5 `vs_instance_load_direct(i,img,n,0x06004000,0x06004000)` (:855-881). Image per research: `[w,0x0009,0x0009,0x001B]`, budget 4. Public-API sweep (about 2.8 MB cleared per load via `clear_execution_state` :455-506) is a one-off, ungated, long deadline, run before and after the move. The gated sweep is a white-box TU that textually includes `../src/core.c`, `../src/scsp.c` (and `sh2.c`, `sh2_decode.c` after the move), pokes the word, resets `cpus[0]` and `fault`, calls `vs_instance_advance` (pattern: `tests/execution_overflow.c:1-50` sets `instance->diagnostic_ticks` and reads `instance->cpus[0].pc` directly). Capture both on the unmoved tree and require equality (Pitfall 8). Commit digest + histogram JSON only (RESEARCH section 2), not 65,536 lines.

### `tests/sh2_decode_dump.c` (test, file-I/O) - analog `tests/sanitizer_halt_control.c`

Same shape: `main` with strict argv handling, prints nothing unexpected, `return 2` on usage error:
```c
if (argc > 2 || (argc == 2 && !overflow)) {
    (void)fprintf(stderr, "sanitizer_halt_control: usage: [--overflow]\n"); return 2; }
```
Textual include of the unit under test, as `execution_overflow.c:1-2` does: `#include "../src/sh2_decode.c"`. **Caution (output caps):** the dump is 65,536 lines. `tests/bounded_process.py:11` `STREAM_LIMIT = 65536` truncates `collect()` stdout (sets `error="output_limit"`), and `scripts/sh2_admission.py:19` `SUBPROCESS_OUTPUT_LIMIT = 1 MiB` kills `run_bounded` on the objdump sweep (~3 MB, RESEARCH section 3). `run_bounded` (:93) has no limit parameter. So the dumper writes to a path argument under `build/`, and the oracle runs objdump with `subprocess.Popen(stdout=<file>)` in new test code (setsid group, timeout, kill-on-exit as in `run_bounded` :93-166) rather than editing `sh2_admission.py` or `bounded_process.py` (the latter is copied to the installed route; the former is a DEPENDS and builder hash input for every fixture).

### `tests/sh2_decode_oracle.py` (test, batch) - analogs `tests/sanitizer_halt_contract.py`, `scripts/sh2_admission.py`

Runner skeleton (sanitizer_halt_contract.py:25-46): `require(condition, code, process=None)` prints `"<name>: " + code` to stderr and raises `SystemExit(1)`; success prints one line (CTest failure patterns apply to success text too, so no sanitizer-like words in it); `sys.dont_write_bytecode = True`; `ROOT = Path(__file__).resolve().parents[1]`.
Must-fail control (sanitizer_halt_contract.py:70-76): run the mutant dumper, require nonzero exit AND the exact expected mismatch code, fail if the mutant passes (mirrors `overflow_run`: halt not observed, report missing, wrong failure checked in order).
Tool use (copy, never from PATH): `DEFAULT_TOOL_ROOT = ROOT / "build/research-sh2-toolchain/work/sh-elf"` (`build_sh2_tracer.py:70`), `tool_paths` (`sh2_admission.py:169`), `tool_file_identity` :196-219, `validate_tool_version` :174-181 with `EXPECTED_VERSION = "2.47.20260726"`, `bounded_read` :44. Version probe uses `run_bounded([str(path), "--version"])` (:236) which is within the 1 MiB cap. Missing or wrong-version tool becomes `INCOMPLETE:<reason>` and exit 77 (see Shared Patterns).
Independence: the Python mnemonic/operand table is written from the manual and never imports `src/` or reads dumper-derived expectations. Scan list to extend: `audio_profile_contract_runner.py:72-73` `ORACLE_REFERENCES = ("libvirtuasaturn", ..., "src/", "core.h", "core.c", "scsp.c", "scsp.h", "headless.c", "audio_slot_player")` (add `sh2.c`, `sh2.h`, `sh2_decode`), and mirror the lint idea (:12-25 docstring: allow-listed imports, no `open`, no dynamic code) for the new oracle's own expected-data module. objdump parse lines per RESEARCH section 3 (strict regex, reject every non-matching line, assert exact line count).

### Mutant control build (config) - NO ANALOG in CMakeLists (no `file(READ`, `string(REPLACE`, `configure_file` anywhere). Closest idiom: `sanitizer_halt_control` target + runner (CMakeLists.txt:626-632). Plan from RESEARCH section 3: configure-time read, replace exactly one site, `message(FATAL_ERROR ...)` when the count is not 1, write only into `${CMAKE_CURRENT_BINARY_DIR}`.

### `scripts/build_sh2_kernels.py` + `tests/kernels/` (script, batch) - analog `scripts/build_sh2_tracer.py`

Imports/argv (build_sh2_tracer.py:16-28): `sys.dont_write_bytecode = True`; `ROOT` from `__file__`; `sys.path.insert(0, str(ROOT))`; `from scripts.sh2_admission import (AdmissionError, EXPECTED_VERSION, TEXT_LIMIT, TOOL_EXECUTABLE_LIMIT, bounded_read, inspect_tools, require, run_bounded, sha256_bytes, tool_paths, ...)`. Build step (argv arrays, no shell, :649-660):
```python
run_bounded([str(paths["assembler"]), "--big", "--isa=sh2", "-o", str(directory / "program.o"), str(source)])
run_bounded([str(paths["linker"]), "-EB", "--build-id=none", "-T", str(linker),
             "-Map=" + str(directory / "program.map"), "-o", str(directory / "program.elf"), str(directory / "program.o")])
run_bounded([str(paths["objcopy"]), "-O", "binary", "-S", str(directory / "program.elf"), str(directory / "program.bin")])
```
Kernels add one compile step with the pinned `xgcc` (`-B<gcc>/ -m2 -mb -O2 -ffreestanding -fno-builtin -fno-pic -fno-asynchronous-unwind-tables -fno-ident -c`) and link `crt0.o k.o libgcc.a` with `ld-new` using the existing `tests/fixtures/sh2-tracer/workram-h.ld` (cited by every manifest as `linker_script`; `ASSERT(_start == ORIGIN)` so crt0 first; only `.text`/`.rodata*` placed, no `.data`/`.bss`, Pitfall 5; results at `__result_base 0x06020000`, 17 words). Reproducibility: build twice into `output/` and `output/repeat/` and require equal digests (main :864-871, `raw_image_not_reproducible`). Output dir guard (:845-846): reject project root or ancestor. Cap reads with `bounded_read` (`IMAGE_CAPACITY` :72, `INPUT_LIMIT = 64 * 1024` :79). Tool digests as local measurements only (`TOOL_ADMISSION_POLICY` :80-85 wording). Do not edit `build_sh2_tracer.py` (51,459 of 65,536 B; hashed as `builder_sources` evidence) or `sh2_admission.py`.
Committed record shape: copy `tests/fixtures/vdp2-frame/manifest.json` (keys `schema_version`, `source_identity` with `program_sha256`/`linker_script_sha256`/`rights_status`, `toolchain_provenance` with archive URL/SHA-256) and add compiler fields (gcc-16.2.0.tar.xz SHA-256 and key from `.planning/research/v1.4-scope/COMPILER-TRIAL.md`, GMP/MPFR/MPC provenance recorded as unknown). Commit source, recipe, toolchain digests, image digests; never `.elf`/`.bin`/`libgcc.a`.

### `tests/kernel_runner.c` + kernel Python test (test) - analogs `tests/vdp2_frame_contract.c`, `vdp2_frame_contract_runner.py`

C side: `CHECK` macro with `__LINE__` (vdp2_frame_contract.c:13-20), `--fixture <path>` argument, plus profile argument; load with `vs_instance_load_direct(i, bin, n, 0x06004000, 0x06004000)`; loop `vs_instance_advance(i, 4096, &r)` to `VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT` or fault or a hard total (200,000); read `vs_instance_read_memory(i, 0x06020000, buf, 0x44)`. Emit one JSON line (status, stop reason, fault kind/pc/opcode, ticks, result words), short enough for the 64 KiB `collect` cap.
Python side (vdp2_frame_contract_runner.py:24-56): `collect(command, deadline=20)`, require `reaped and not timed_out and error is None`, `not stdout_truncated`, assert exact stdout line, then a negative control with an injected wrong expectation (`--wrong-pixel` analog) that must fail on the literal assertion. Host expectations: same C source built with the host compiler and `-fsanitize=address,undefined -fno-sanitize-recover=all` (CMakeLists.txt:20-24 flags), children env scrubbed of `ASAN_OPTIONS/UBSAN_OPTIONS/LSAN_OPTIONS` (check.py:65-74). Committed `expected-vectors.json` per kernel, re-derived and compared by the test (precedent: `tests/fixtures/audio-slot-cases/expected-vectors.json`, vdp1/audio-four-cell-game `expected-vectors.json`). UB probe kernel must halt, copy `sanitizer_halt_contract.py` `overflow_run`.

### `scripts/check.py` WR-01 fix + registry edits (gate script) - analog itself

Site (check.py:216-226), today inspects only `command[0]` and one name:
```python
first=os.path.basename(command[0])
bases=[os.path.basename(a) for a in command]
_fail(first!="virtuasaturn-appkit" and not first.startswith("appkit_"),"selection_command")
_fail("appkit_host_runner.py" not in bases,"selection_command")
```
Fix per 19-REVIEW-DISPOSITION.md WR-01: apply the native-name test to every basename in `bases`, reject any argv element that is `--native`, and mirror the cache assertion at :341-342 for `VS_ENABLE_NATIVE_TESTS:BOOL=OFF` beside `headless_appkit_cache` (new code string, e.g. `headless_native_tests_cache`; failure strings must stay `isalnum` after underscore removal, see main's `report["failure"]` filter). Mutation tests copy `qualification_evidence_contract.py` `test_selection_mutations` :893-935: `command(name,value)` and `prop(name,value)` closures, `controls=[("selection_command",command("media_contract",[...])), ...]`, loop over `registry` and its reversed order with `self.assertEqual(self.code(check_headless_selection,order,HEADLESS),reason)`. Add rows for a native name in a non-first argv slot and for `--native` in any command. Registry edits: add names to `REQUIRED` (:21-34) and `HEADLESS` literal (:45-55), keep disjoint from `NATIVE`; update pin `self.assertEqual(len(HEADLESS),35)` (qualification_evidence_contract.py:853); add new source files to the `files` list at check.py:429-430 (`"src/core.c","src/scsp.c","src/scsp.h"`; the `tests/*.c` glob at :445 already covers new C tests, the `tests/fixtures/*/*` glob at :446 covers fixture dirs but not `tests/kernels/`: add a glob or explicit names). Add a skipped-row case at qualification_evidence_contract.py:398-405 (already has `ET.SubElement(rows[0],"skipped")`; needs a named oracle test row that asserts `required_tests_not_passed`).

## Shared Patterns

### Launch-review gate (D-02, Phase 19 rule)
**Source:** `.planning/phases/19-safe-verification-floor/19-01-PLAN.md:88`, record format `19-LAUNCH-CHECK.md` (reviewed commit hash, reviewer role, verdict, `git diff --exit-code <commit> -- scripts tests src include CMakeLists.txt` exit 0 before first run).
**Apply to:** WR-01 fix, every new `add_test`/`set_tests_properties`, HEADLESS/REQUIRED edits, check.py edits. Each plan states "made a launch/selection change: yes/no". Batch new registrations into one review (RESEARCH Pitfall 2). Run nothing registered after the last reviewed commit. Never `ctest` on `build/native` or `build/sanitize`; headless trees only; no `--native`.

### CTest registration block
**Source:** CMakeLists.txt:626-632 (Python runner of a built control) and :643-647 (must remain last statements):
```cmake
add_test(NAME sanitizer_halt_contract COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/sanitizer_halt_contract.py"
    --runner $<TARGET_FILE:sanitizer_halt_control> ${VS_INSTALLED_MODE_ARGUMENT})
set_tests_properties(sanitizer_halt_contract PROPERTIES TIMEOUT 10)
...
get_directory_property(VS_ALL_TESTS TESTS)
set_tests_properties(${VS_ALL_TESTS} PROPERTIES FAIL_REGULAR_EXPRESSION
    ":[0-9]+:[0-9]+: runtime error: ;==[0-9]+==ERROR: [A-Za-z]*Sanitizer;SUMMARY: [A-Za-z]*Sanitizer:")
```
**Apply to:** all new tests, registered above :643. Library: `add_library(virtuasaturn STATIC src/core.c src/scsp.c)` :29 gains `src/sh2.c src/sh2_decode.c`. Textual-include tests link nothing and only add `target_include_directories(... include)` (:395, :399, :403, :576); their includes gain the new `.c` files. Use `RESOURCE_LOCK` only where a shared build-tree directory is rewritten (:602, :607, :614 `vs_sh2_tracer`); per-test temp dirs under the build tree need none. Registry pin `LOCK_GROUPS` (qualification_evidence_contract.py:46) only changes if a lock is added. Unverified: whether `SKIP_RETURN_CODE 77` combines safely with `PASS_REGULAR_EXPRESSION` on one test; prefer exit-code-only registration for skip-capable tests (as `sh2_tracer_fixture_contract` :603-607 and `sanitizer_halt_contract` do), and verify in a headless tree once after review (RESEARCH A2).

### Incomplete is not pass
**Source:** `check.py:129-134` `validate_required_tests` rejects any `<skipped>` or non-`run` status with `required_tests_not_passed`; `check_registry` :184-190 requires every registered name classified. New skip-capable scripts print `INCOMPLETE:<reason>` and exit 77 on missing/wrong-version/changed-digest tools; real failures exit 1. No existing script returns 77 (see No Analog).

### Bounded process, bounded reads, no shell
**Source:** `tests/bounded_process.py:11,32-95` (`collect`: 64 KiB per stream, killpg TERM then KILL, sanitizer-report detection), `scripts/sh2_admission.py:44-55,93-166`. argv lists only, absolute tool paths from `ROOT`, `start_new_session`, `LC_ALL=C`, size caps before reads, write only under `build/` or temp dirs.
**Apply to:** every new Python script and runner.

### Provenance wording
**Source:** `docs/qualification.md:1330-1358` (recheck: source, scope read, not-read list, "no hardware or emulator observation", tuple unchanged) and `:1360-1392` (mode/result/selected/elapsed/ctest/load table, headroom sentence). Copy this register for the tuple decision record and the go/no-go table (headless and headless-sanitize rows, copy headroom `wc -c` baseline 215,271 of 262,144 B, builder 51,459 of 65,536 B, canonical bounds 58 s / 40 s / 36 s trigger unchanged).

## No Analog Found

| File / Need | Role | Data Flow | Reason |
|---|---|---|---|
| Configure-time decoder mutant (`file(READ)` + `string(REPLACE)` exactly-once) | config | transform | No CMake text rewriting exists; use RESEARCH section 3 design |
| Exit code 77 incomplete convention | script | request-response | Existing scripts return 0/1 (`build_sh2_tracer.py` `main`); introduce `INCOMPLETE:` line plus 77 |
| GCC (xgcc) compile + libgcc link step | script | batch | Existing builder only assembles; recipe from COMPILER-TRIAL.md and RESEARCH section 4 (throwaway-built, not yet in a script) |
| `src/sh2_decode.c` form table (142 forms) | utility | transform | Only 23 forms exist today as inline chains; write from the manual, not from objdump or a committed tool table |
| Profile-6 VDP2 cycle tuple value | config | n/a | Unknown until the primary re-read (RESEARCH C2/A4); Phase 19 decided only that 44EF/FFFF is non-compliant |

## Flags for the Planner (new, beyond RESEARCH C1-C4)
1. **Output caps break the naive sweep.** `collect` truncates at 65,536 B per stream and `run_bounded` at 1 MiB total; both the objdump sweep (~3 MB) and the dumper (65,536 lines) need file output. Do not raise the shared limits; handle in new code.
2. **Shared modules are inputs to existing gates.** `sh2_admission.py` is DEPENDS of every fixture command (CMakeLists.txt:185, :219, :242 and others) and a hashed `builder_sources` entry; `bounded_process.py` is copied into the installed route; `check.py`, `core.c`, `scsp.c` are in `source_identities`/`files`. Editing them alters evidence hashes and (for check.py) triggers the launch-review rule.
3. **`source_identities` and `files` are explicit lists.** New `src/sh2*.{c,h}` must be added at installed_consumer.py:296-297 and check.py:429-430, or evidence omits them silently (installed_consumer `copy_bounds` checks do not cover them).
4. **`tests/*.c` glob (check.py:445) picks up every new C test automatically**; `tests/kernels/` and any new `.py` under `tests/` or `scripts/` need explicit entries.

## Metadata

**Analog search scope:** `src/`, `include/`, `scripts/`, `tests/` (top level and `tests/fixtures/{sh2-tracer,vdp2-frame}`), `CMakeLists.txt`, `docs/{api-contract,qualification}.md`, `.planning/phases/19-safe-verification-floor/`, `.planning/research/v1.4-scope/`.
**Files scanned:** about 40 read or grep-targeted; core.c read in six non-overlapping ranges.
**Pattern extraction date:** 2026-12-01
