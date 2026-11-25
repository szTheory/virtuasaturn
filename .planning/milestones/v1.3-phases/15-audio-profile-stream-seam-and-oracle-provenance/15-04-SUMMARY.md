---
phase: 15-audio-profile-stream-seam-and-oracle-provenance
plan: 04
subsystem: testing
tags: [scsp, audio, profile-5, oracle, provenance, aud-15, ctest, python-stdlib, sanitizers]

requires:
  - phase: 15-01
    provides: "audio_profile_contract_tests: TAP 1-8, five partition lines, --wrong-cadence/--wrong-total"
  - phase: 15-05
    provides: "TAP 9 profile4_inheritance"
  - phase: 15-02
    provides: "docs/audio-profile.md AUD-15 record (51 rows, five cells, exact provenance labels)"
  - phase: 15-03
    provides: "oracle.py callable surface, expected-vectors.json, manifest.json, build-evidence.json"
provides:
  - "tests/audio_profile_contract_runner.py: one headless check over the C contract, oracle cadence, provenance, admission and the AUD-15 record, with 72 exact-predicate controls"
  - "audio_profile_contract CTest now invokes the runner (no fixtures); check.py hashes the runner"
  - "Phase 15 validation signed off; phase-end headless, registry and sanitizer evidence"
affects: [phase-16 slot engine, phase-18 canonical check]

actuals:
  tokens: 11265
  tasks: 2
  commits: 6
plan_head_before: a5a6d96547347bc6f8e21455976401a7ef275dfc
plan_head_after: 8b5237a2797d19655c45e74430c7d71ad7f74dda

tech-stack:
  added: []
  patterns:
    - "Oracle executed from its checked AST (compile of the scanned tree), so the code that runs is the code that passed the independence scan"
    - "Record checks tie the doc to the oracle: every SCENARIO policy_rows key must be a recorded model-policy or inference row"

key-files:
  created: [tests/audio_profile_contract_runner.py]
  modified: [CMakeLists.txt, scripts/check.py, docs/audio-profile.md, .planning/phases/15-audio-profile-stream-seam-and-oracle-provenance/15-VALIDATION.md]

key-decisions:
  - "The runner execs the AST it scanned (spec_from_file_location plus compile of the checked tree) rather than re-reading the file through exec_module"
  - "Non-source record rows must carry exactly 'project record', so a policy row cannot claim the carried-source label"

patterns-established:
  - "Static path (--vectors-only) runs every non-process check and control in about 0.1 s; the CTest adds the C binary and its two flag controls"

requirements-completed: [AUD-01, AUD-02, AUD-03, AUD-15]

coverage:
  - id: D1
    description: "C contract cross-check: exact TAP 1..9 + PASS; every partition frame count equals oracle frames_for_ticks and the committed stream case; both wrong-expectation flags must fail on frames_mismatch"
    requirement: AUD-02
    verification:
      - kind: integration
        ref: "ctest --fixture-exclude-any '.*' -R '^audio_profile_contract$' (0.13-0.17 s Debug, 0.48 s sanitizer)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Oracle independence, exact vectors and table-block regeneration, manifest scenario and admission identity bound to the oracle and image, with rejection controls"
    requirement: AUD-03
    verification:
      - kind: integration
        ref: "tests/audio_profile_contract_runner.py --vectors-only (static checks and controls, exit 0)"
        status: pass
    human_judgment: false
  - id: D3
    description: "AUD-15 record structure, pinned classes, provenance labels, Unknowns, Open items, no scan claim and the key-on policy across oracle, vectors and manifest"
    requirement: AUD-15
    verification:
      - kind: integration
        ref: "audio_profile_contract runner validate_record and check_keyon_policy, plus 20 record and 5 key-on controls"
        status: pass
    human_judgment: true
    rationale: "The AUD-15 scanned-figure clause is not met literally (scan not obtainable) and needs owner disposition at verification"
  - id: D4
    description: "Phase gates: headless 26/26, registry sync [], sanitizer 26/26 under 45 s, D-25 diff empty"
    requirement: AUD-01
    verification:
      - kind: integration
        ref: "ctest HX selection in build/audio-headless and build/audio-headless-san; registry sync command; git diff --quiet HEAD -- src/headless.c src/host"
        status: pass
    human_judgment: false

duration: 11min
completed: 2026-11-24
status: complete
---

# Phase 15 Plan 04: Audio Profile Contract Runner Summary

**The `audio_profile_contract` CTest is now one Python runner. It runs the public C contract and requires every printed partition frame count to equal the core-independent oracle's `frames_for_ticks` and the committed vectors. It also checks oracle independence by AST, exact regeneration of the vectors and the program.s table block, manifest and admission identity, and the AUD-15 record. Each rule has its own rejection control, 72 in all. Headless (26/26), registry sync and sanitizer (26/26, ctest stage 26.15 s) gates are green.**

## Performance

- **Duration:** 11 min (2026-11-24T00:19:25Z to 2026-11-24T00:30:22Z)
- **Tasks:** 2 | **Files:** 5 (1 created, 4 modified)

## Accomplishments
- Runner (stdlib; reuses `collect`/`excerpt` and vdp1 `Rejected`/`require`/`load_json_record`/`expect_rejected`/`validate_process`/`validate_exit`):
  - **Contract:** requires exact TAP output and the five partition lines at their positions. Each `frames=M` must equal both the oracle's count and the committed stream case. `--wrong-cadence` and `--wrong-total` must exit 1 with `frames_mismatch`, and the reported actual count must equal the oracle's.
  - **Oracle independence:** imports must be on the allow-list. No `__import__`/`exec`/`eval`/`compile` name and no build or core string constants are allowed. The module runs from the checked tree.
  - **Provenance:** vectors must equal `build_vectors(512)` and its serialization byte for byte, and the table block must match. Manifest `audio_scenario`, `waveform` and oracle cadence must match the oracle. Admission requires status, fixture, primary/repeat image digest, size, table digest and key-on ordinal, plus 21 builder `reject_audio_*` controls. program.s and program.bin digests must match.
  - **AUD-15:** `validate_record` and `check_keyon_policy` cover every rule in the Task 2 behavior block. They also check the cadence value and every oracle `policy_rows` key.
- CMake: the test is the runner, with `TIMEOUT 15`, `PASS_REGULAR_EXPRESSION "audio profile contract passed"` and no FIXTURES property (json-v1 shows only PASS_REGULAR_EXPRESSION, TIMEOUT, WORKING_DIRECTORY). check.py hashes the runner.

## Task Commits

1. **Task 1: Runner, C contract cross-check, oracle and provenance controls; switch the CTest** - `3a85d1c` (test, RED), `add2540` (feat, GREEN)
2. **Task 2: AUD-15 record controls, phase gates, VALIDATION sign-off** - `db1f619` (test, RED), `68291d0` (feat, GREEN), `4d7eb73` (docs, preservation-map row), `8b5237a` (docs, VALIDATION)

## TDD Record
- **Task 1 RED (`3a85d1c`):** the control harness with permissive stub validators. The runner exited 1 with `audio profile contract failed: mutation_accepted:oracle_forbidden_import:ctypes`, and ctest reported "Required regular expression not found". The runner had loaded every input, executed the oracle and matched the vectors serialization, then failed on the first planned control. That is the target behavior missing, not a load or syntax fault. No classifier was run: the output is not TAP, and `tdd_mode` is off.
- **Task 1 GREEN (`add2540`):** 47 controls pass with exact predicates. Every Task 1 behavior predicate was observed by counting `expect_rejected` from a scratch wrapper.
- **Task 2 RED (`db1f619`):** with all Task 1 controls passing, the runner exited 1 on `mutation_accepted:record_row_unclassified:pitch_formula`.
- **Task 2 GREEN (`68291d0`):** 72 controls pass. They include all eight planned record predicates and five `keyon_policy_mismatch` controls. The real record parses as 51 rows (19/2/15/6/6/3 by class) with 12 Unknowns.

## Phase-end gates (observed)

| Gate | Command scope | Result | Wall |
|---|---|---|---|
| Headless (native Debug) | `-N` inspected (26 names, no installed_*/original_game_contract/appkit_*), then `HX` run in `build/audio-headless` | 26/26 | 8.22 s |
| Registry sync | `ctest -N` names vs `check.REQUIRED - {appkit_background_smoke}` | `[]`, exit 0 | — |
| Sanitizer configure | `cmake -S . -B build/audio-headless-san ... -DVS_ENABLE_SANITIZERS=ON` (fresh tree) | exit 0 | 0.55 s |
| Sanitizer build | `cmake --build build/audio-headless-san` | exit 0, 0 warnings | 4.94 s |
| Sanitizer `-N` | same `HX` selection, inspected (same 26 names) | exit 0 | 0.00 s |
| Sanitizer ctest | `HX` run | 26/26; 0 `***Failed`, 0 `ERROR: AddressSanitizer`, 0 `runtime error:` | 26.15 s (at most 45 s) |
| D-25 | `git diff --quiet HEAD -- src/headless.c src/host` | exit 0 | — |

Slowest sanitizer tests: original_graphics_game_contract 8.48 s, headless_interaction_record 4.00 s, headless_tracer_record 3.05 s, graphics_legacy_game 2.91 s, vdp1_diagnostic_contract 2.23 s. audio_profile_contract took 0.48 s. No bound was raised.

**Not run (AGENTS.md headless boundary):** the canonical native `./scripts/check.sh` / `scripts/check.py`, the installed_* tests and AppKit. Phase 18 owns the canonical run. Its stop condition: the run must finish inside its 58 s deadline, or Phase 18 stops and investigates, using the stage costs above as its baseline.

## Deviations from Plan

1. **[Rule 2 - Test strength] Checks beyond the plan's list.**
   - **Oracle:** relative and `from os` import controls; an `exec` control; an absent-file control.
   - **Vectors:** schema controls (cadence label, stream and slot activation, owner); byte-exact serialization; an oversized control that is valid JSON padded to 65537 bytes; `1e9999`.
   - **Admission JSON:** controls with the `admission_` prefix.
   - **Admission identity:** size, table digest and key-on ordinal; program.s and program.bin digests; a removed-builder-control check.
   - **Record:** every oracle `policy_rows` key must be a policy row; the cadence value; non-source rows must carry `project record`; a broader scanned-and-consulted claim rule; a size bound.
   - **Key-on:** the ordinal must agree with the manifest's `execution_contract`.

   Commits `add2540`, `68291d0`.
2. **[Implementation choice] Oracle load.** The plan names `spec_from_file_location`. The runner uses it to create the module, then execs the compiled tree it already scanned, instead of re-reading the file. Commit `3a85d1c`.
3. **[Rule 1 - Bug, own code] A `Rejected` (a `ValueError` subclass) was caught by the parse guard.** It turned `oracle_missing` into `oracle_malformed`, and the absent-file control caught it before the GREEN commit. Commit `add2540`.
4. **[Rule 2 - Doc accuracy] Preservation-map row in docs/audio-profile.md.** The row said the runner was "added later in Phase 15". It now names the runner and what it checks. The quick CTest was rerun after the edit and passed. Commit `4d7eb73`.
5. **[Cleanup] The plan's registry-sync command left `scripts/__pycache__/check.cpython-314.pyc`.** It imports `check` without `-B`. This run created the file, git did not ignore it, and it was removed. The command text was left unchanged.
6. **Not run: `requirements.mark-complete`.** The orchestrator forbids editing REQUIREMENTS.md, and the AUD-15 clause stays open.

**Total deviations:** 1 own-code bug, 2 strengthening/accuracy fixes, 1 mechanism choice, 1 cleanup, 1 recorded skip. **Impact:** no scope change, and no bound was raised.

## Next Phase Readiness
- Phase 16 activates `diagnostic_keyon_mix`, which is still `pending_phase_16`. The runner already enforces its key-on ordinal and idle prefix. When slot cases go active, the runner's slot-case rule (`vectors_activation`) and the vectors' `execution_status` pin must change together.
- Phase 15 is complete. Verification must take the owner disposition for the AUD-15 open item.

## Self-Check: PASSED
- Requirement owners: AUD-01 is `audio_profile_contract` (TAP 1-3 and 9 under the runner's exact-output check). AUD-02 is the runner's partition cross-check plus `--wrong-cadence`/`--wrong-total`. AUD-03 is the runner's oracle independence, regeneration, manifest and admission checks, plus the builder `--self-test`. AUD-15 is the runner's `validate_record` and `check_keyon_policy`.
- Files: the runner, CMakeLists.txt, check.py, docs/audio-profile.md and 15-VALIDATION.md were all found. Commits 3a85d1c, add2540, db1f619, 68291d0, 4d7eb73 and 8b5237a are ancestors of HEAD, and the evaluation scope resolved the plan commits.
- Acceptance: runner reference in CMakeLists.txt 1; in check.py 1; FIXTURES 0 (a guard mutation on a scratch copy gives 1); `def validate_record` 1; `wave_0_complete: true` 1. The CTest took 0.13-0.17 s. `git diff --quiet HEAD -- .planning/REQUIREMENTS.md` exits 0.
- No scanned figure was consulted, and this summary claims none.

### Open items
- AUD-15 scanned-figure clause: scan not obtainable; clause not met literally; surfaced to owner at verification
