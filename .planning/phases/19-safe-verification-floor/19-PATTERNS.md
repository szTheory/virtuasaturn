# Phase 19: Safe verification floor - Pattern Map

**Mapped:** 2026-12-01, source read only (nothing built or run). Line numbers are pre-edit; re-read after each edit.
**Files:** 29 (8 new, 21 modified). **Analogs:** all have one; five new constructs do not (end).

## File Classification

| File | Role | Data flow | Closest analog | Match |
|---|---|---|---|---|
| `tests/bounded_process.py` (new) | utility | process, file-I/O | `tests/interaction_record.py:73-149` | exact (move) |
| `scripts/sh2_vdp1_admission.py` (new) | admission module | transform, file-I/O | `scripts/sh2_audio_admission.py` | exact |
| `tests/sanitizer_halt_control.c` (new) | test binary | batch | `tests/lifecycle_smoke.c`; argv in `tests/smpc_contract.c:275-283` | role |
| `tests/sanitizer_halt_contract.py` (new) | test runner | child process | `tests/vdp2_frame_contract_runner.py` | exact |
| `.planning/milestones/v1.3-phases/{15..18 dirs}/NN-SECURITY.md` (4 new) | record | document | `.planning/milestones/v1.2-phases/13-vdp2-composition-and-original-graphics-play/13-SECURITY.md` | exact |
| `scripts/check.sh`, `scripts/check.py` | gate | batch | self | self |
| `tests/qualification_evidence_contract.py` | test | transform | self: `check_lock_groups` | self |
| `CMakeLists.txt`, `tests/installed/CMakeLists.txt` | config | batch | self | self |
| `tests/installed_consumer.py` | harness | batch, file-I/O | self: non-Darwin branches | self |
| `tests/interaction_record.py`, `original_game_record.py`, `appkit_host_runner.py` | harness | child process | self (imports, classification) | self |
| `scripts/build_sh2_tracer.py` | builder | transform | self: `audio_admission` | self |
| `tests/appkit_audio_runner.py`, `host_audio_sink_contract.c` | test | request-response | self | self |
| `tests/headless_record.py`, `smpc_contract_runner.py` | test runner | child process | `appkit_audio_runner.py:202-205` | role |
| `.planning/config.json:57` | config | - | self | self |
| `AGENTS.md:63-79`, `README.md:20-100`, `tests/fixtures/{sh2-diagnostic/README.md:23-24, sh2-tracer/README.md:10-14}` | docs | - | self | self |
| `docs/qualification.md`, `docs/api-contract.md:239-258` | docs | - | dated delta sections (`qualification.md:778-934`) | exact |

## Pattern Assignments

### `scripts/check.sh`, `scripts/check.py`
`check.sh:7-11` allows only `--sanitize`, then `exec python3 .../check.py "$@"`. Parser and side effect order at `check.py:94-99`; refusal goes before `mkdir`:
```python
    parser=argparse.ArgumentParser()
    parser.add_argument("--sanitize",action="store_true")
    args=parser.parse_args()
    mode="sanitize" if args.sanitize else "native"
    build=ROOT/"build"/mode
    build.mkdir(parents=True,exist_ok=True)
```
Set validation to reuse (`:86-91`); sets are literals at `:21-36`:
```python
def validate_required_tests(tests,required=REQUIRED):
    if len(tests)!=len(required) or {t.get("name") for t in tests}!=required:
        raise ValueError("required_tests_absent")
```
- Headless passes `required=HEADLESS`; the report name filter at `:172` also hardcodes `REQUIRED`.
- Reuse `run()` (`:110-124`), `load_average()` (`:45-49`, may return None), junit unlink and ctest argv (`:153-169`), and the failure code and exit shape (`:262-272`).
- The `58` literal occurs twice (`:111`, `:260`); `:266-267` hardcode the evidence filename. AppKit is forced at `:137-140`.
- Identity list `:229-247`: add the three new Python files (helper, VDP1 module, halt runner; the control `.c` is covered by the `tests/*.c` glob); move AppKit runner and sources out of the Darwin-only branch as research Pins A says.

### `tests/qualification_evidence_contract.py`
Pure registry check plus exact-reason mutations. Use for HEADLESS/NATIVE invariants, FAIL-regex coverage and `require_canonical`. `:65-77`, `:599-605`:
```python
def check_lock_groups(registry):
    locks=registry_locks(registry)
    for name,values in sorted(locks.items()):
        unknown=sorted(values-set(LOCK_GROUPS))
        installed.require(not unknown,"lock_unknown:"+name+":"+",".join(unknown))
...
        for changed,reason in controls:
            with self.subTest(reason=reason),self.assertRaisesRegex(ValueError,reason):check_lock_groups(changed)
```
- Hermetic launch guard (`:515`): `with patch.object(installed,"collect",side_effect=AssertionError("inventory launched child")):`. For `check.main()` also patch `subprocess.Popen` and `Path.mkdir`.
- Repository-only test class, no build tree: `:535`. `ARGS` stays parsed only under `__main__` (`:29-32`).

### `tests/bounded_process.py` and the split
Move `STREAM_LIMIT` (`interaction_record.py:16`), `collect` (`:73-137`), `bounded_read` (`:140-149`) with a local `require`:
```python
def bounded_read(path, limit):
    with path.open("rb") as stream:
        data = stream.read(limit + 1)
    require(len(data) <= limit, "file_limit")
    return data
```
- `interaction_record.py` re-imports them (other importers unchanged); `excerpt` stays.
- Copied wrappers change `from interaction_record import bounded_read, collect` (`original_game_record.py:14`, `appkit_host_runner.py:14`).
- `installed_consumer.py`: `COPY_MANIFEST` `:33-39` swaps in the helper; `source_identities` extras `:283-293` gain `interaction_record.py`.
- The sanitizer detector belongs in `collect`, so in this copied file: split first, then add it.
- `classify_attempt` `:314-315` maps any `process["error"]` to `harness_failure`; the distinct sanitizer branch must precede it.

### `scripts/sh2_vdp1_admission.py` and builder
Module header, `sh2_audio_admission.py:17-25`:
```python
ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
# The running builder registers itself under this name before loading this module.
import scripts.build_sh2_tracer as builder
from scripts.sh2_admission import (
    AdmissionError, EXPECTED_VERSION, bounded_read, bounded_text, observed_tool_hashes,
    parse_manifest, require, sha256_bytes,
)
```
- Interface to mirror: `validate_*_manifest` (`:88`), `verify_*_product` (`:234`), `run_*_self_tests(...) -> list[str]` (`:248`), with parsers reached as `builder.X`.
- Loader, `build_sh2_tracer.py:539-543`: `sys.modules.setdefault("scripts.build_sh2_tracer", sys.modules[__name__])` then `import_module(...)`.
- Move `:430-536` and `:919-993`; dispatch sites `:546-563`, `:683-690`, `:1055-1064`; `builder_sources` `:1128-1133`. Keep control names and order.
- `CMakeLists.txt:235-237` DEPENDS must list the new module.

### `tests/sanitizer_halt_control.c`, `sanitizer_halt_contract.py`
C: `main` returns 0/1 and reports failures to stderr (`lifecycle_smoke.c:6-12` `CHECK` macro); optional argv flag as `smpc_contract.c:281` (`strcmp(argv[2],"--wrong-report")==0`).
Runner, `vdp2_frame_contract_runner.py:30-34` and `:48-53`:
```python
    process = collect(command, deadline=20)
    require(process["reaped"] and not process["timed_out"] and process["error"] is None,
            "child_process_failure", process)
...
    require(negative["return_code"] == 1 and
            b"not ok 2 - assembled bitmap fixture matches independent crop literals" in
            negative["stdout"], "wrong_pixel_negative_control_not_rejected", negative)
```
Copy its `require(condition, code, process)` (`:16-23`) and `--runner` argparse. Unlike it, the sanitize path expects `error == "sanitizer_report"`.

### `CMakeLists.txt`, `tests/installed/CMakeLists.txt`
- Compile flags: root `:18-24`, copied `:10-13` (add no-recover to the compile line).
- Registration (`:501-508`), for both new tests:
```cmake
    add_test(NAME audio_oracle_self_check COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/audio_oracle_self_check.py"
        ...
    set_tests_properties(audio_oracle_self_check PROPERTIES TIMEOUT 10
        PASS_REGULAR_EXPRESSION "audio oracle self-check passed")
```
- Mode argument from CMake: `:97-100`, `:549-552`. `--native` goes on `:101-108` under `APPLE AND VS_ENABLE_APPKIT`.
- Self-test registration sits outside the AppKit block `:533-563`. The FAIL-regex loop goes last, before `endif()` `:614`.
- Consumer gate: `if(APPLE)` `:39-54` becomes option-guarded; option form as root `:9-10` (default OFF here).

### `tests/installed_consumer.py`
Platform sites to route through one `native` predicate: `:746`, `:795-798`, `:883-885`; `:488-495` and `:525` are in `validate_evidence` (leave).
```python
            if sys.platform=="darwin":
                expected.update(("src/host/macos/appkit_host.m","src/host/macos/main.m",
                                 "tests/appkit_background_smoke.m"))
                executables.extend(("virtuasaturn-appkit","appkit_background_smoke"))
```
Also: flags `:646-651`; unlink and marker `:685-687`; shared `configure()` `:737-744` (pass the option there); artifacts `:853-862`; mode rejection `:462-463`; compare identities `:125`, `:174` against independently computed values.

### `tests/appkit_audio_runner.py`, `host_audio_sink_contract.c`
Extend `safety_ok` `:237-238`; one mutation each in `main_mutations` `:456-479` (existing code only), probe mutation after `:540-542`:
```python
            record["engine"]["realtime_starts"] == 0 and record["engine"]["touched_before_enable"] == 0 and
...
        ("background_safety", edit(("engine", "realtime_starts"), 1)),
```
`safety_ok` also gates `validate_probe` (`:246`); `synthetic_probe` (`:399-402`) already has both zeros. LSB bound `:294-296`. C self-compare `:725`, shift control `:729`, short-capacity refusal `:732-734`.

### Stderr gates
`headless_record.py:60-61` uses `subprocess.run`; negatives `:264`, `:273`, `:319` accept any non-zero. `smpc_contract_runner.py` checks only return code. Existing bytes test (recorded flags), `appkit_audio_runner.py:204-205`: `address_sanitizer=b"AddressSanitizer" in err, ubsan_runtime_error=b"runtime error:" in err`.

### SECURITY.md (four)
Copy `13-SECURITY.md` shape: frontmatter `phase, slug, status, threats_open, asvs_level, created`; table `Threat ID | Category | Component | Severity | Disposition | Mitigation/evidence | Status`; then `Accepted Risks Log` and `Security Audit`. Do not copy its L1 short-circuit sentence: Phase 19 spawns the auditor anyway and records that.

### Docs
`docs/qualification.md`: append a `## Phase 19 ... delta` heading in the style of `## Phase 18 installed and host playback delta` (`:934`); it qualifies `:302-303` without rewriting that section. `api-contract.md`: short note near `:255`.

## Shared Patterns

- **Errors:** `require(condition, "snake_code")` raising `ValueError` (`AdmissionError` in builder modules); reports publish codes, never raw child text (`check.py:262-263`).
- **Children:** `collect`; assert `reaped`, not `timed_out`, no `error`, not truncated.
- **Negative controls:** each gate gets a mutation rejected with its exact code (`appkit_audio_runner.py:447-453` `rejects`).
- **Linked lists to update together:** CTest registration, `REQUIRED`, HEADLESS (one commit); `LOCK_GROUPS`; `check.py` identities; `source_identities`; `COPY_MANIFEST`; `builder_sources`; CMake DEPENDS.
- **Safety:** no new path runs before the review gate. Native-capable test names stay under `installed_`/`appkit_` while the name-based `test_command` is active.

## No Analog Found (use RESEARCH.md)

| Construct | Source |
|---|---|
| `FAIL_REGULAR_EXPRESSION` loop and `SANITIZER` bytes regex | Sanitizers section |
| Must-fail control expecting a sanitizer abort; env scrub of `*SAN_OPTIONS` | Sanitizers section |
| `allow_abbrev=False`, mutually exclusive mode group, pure `select_mode` (none in checked scripts/tests) | Pattern 1 |
| json-v1 selection equality, fixture-property rejection (nearest: `registry_locks`) | Pattern 1 |
| Load-based serial fallback and 300 s headless deadline | Deadline and load |

## Metadata
Scope: `scripts/`, `tests/`, both CMake files, `docs/`, `.planning` records. Named analogs are git-tracked (`git ls-files`); no mirror paths used.
