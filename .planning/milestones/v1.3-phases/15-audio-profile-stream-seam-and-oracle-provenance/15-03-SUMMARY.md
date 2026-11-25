---
phase: 15-audio-profile-stream-seam-and-oracle-provenance
plan: 03
subsystem: testing
tags: [sh2, scsp, audio, oracle, provenance, fixture, binutils, python-stdlib]

requires:
  - phase: 15-01
    provides: "profile 5 drain and the five pinned check_partitions partitions (32768 ticks, 64 frames at 512)"
  - phase: 15-02
    provides: "docs/audio-profile.md policy rows (keyon_frame, pcm8_expansion, tl_bit4_half, loop_end, loop_off_silence, mix_sum, unity_mapping)"
  - phase: 15-05
    provides: "audio_profile_contract_tests target and the settled build/audio-headless tree"
provides:
  - "tests/fixtures/audio-diagnostic/oracle.py: stdlib-only reference generator (square16/triangle8 integer formulas, keyon ordinal, (T-1)//cadence first frame, slot renderer, vectors and table-block emit/check, --print-scenario, TAP --self-check)"
  - "program.s: original SH-2 diagnostic, keyon_store at attempted dispatch 1224, oracle-generated table block inline"
  - "expected-vectors.json: 5 active stream cases plus diagnostic_keyon_mix (pending_phase_16, 2 idle frames, 260 sounding frames)"
  - "manifest.json and scripts/sh2_audio_admission.py: admitted provenance (664-byte image, reproducible double build, 38 negative controls)"
  - "CMake audio_diagnostic_fixture target; audio_profile_contract_tests depends on it"
affects: [15-04 runner, phase-16 slot engine]

actuals:
  tokens: 26690
  tasks: 2
  commits: 3
plan_head_before: c922aca8447b5fce932be435084e2053d46797fc
plan_head_after: 2f73f4c27dcac750a012f6b8a3d4b6b88d39d8e8

tech-stack:
  added: []
  patterns:
    - "Oracle renders from the packed sound-RAM bytes, and its self-check re-derives each frame from the formulas, so packing and policy are checked separately"
    - "Builder binds the manifest's recorded register writes to the product by decoding each mov.l/mov.w/mov.w store triple and its PC-relative literals"
    - "Per-fixture admission module loaded lazily by the builder (keeps the builder under its own 64 KiB evidence bound)"

key-files:
  created: [tests/fixtures/audio-diagnostic/oracle.py, tests/fixtures/audio-diagnostic/program.s, tests/fixtures/audio-diagnostic/expected-vectors.json, tests/fixtures/audio-diagnostic/manifest.json, scripts/sh2_audio_admission.py]
  modified: [scripts/build_sh2_tracer.py, CMakeLists.txt, scripts/check.py]

key-decisions:
  - "Audio admission lives in scripts/sh2_audio_admission.py, loaded only for --fixture audio-diagnostic; build evidence names it for that fixture only, so other fixtures' builder_sources and tracer_record stay unchanged"
  - "The builder decodes the 23 register stores from the product and requires them to equal manifest audio_scenario.writes, which equals the oracle SCENARIO the vectors are rendered from"
  - "Manifest audio_scenario == oracle.SCENARIO and waveform == oracle.waveform_record(); the runner can compare these directly"

patterns-established:
  - "Oracle CLI predicates: vectors_mismatch:<first differing case id, cases first, else top-level key or serialization>, program_table_mismatch"

requirements-completed: [AUD-03]

coverage:
  - id: D1
    description: "Core-independent oracle regenerates the committed vectors and table block exactly; cadence 513, a flipped sample and a changed .word are rejected"
    requirement: AUD-03
    verification:
      - kind: unit
        ref: "python3 -I tests/fixtures/audio-diagnostic/oracle.py --self-check (TAP 6/6)"
        status: pass
      - kind: other
        ref: "oracle --check-vectors (512 ok, 513 vectors_mismatch:partition_regular_4096, flipped vectors_mismatch:diagnostic_keyon_mix) and --check-program (changed word program_table_mismatch)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Original diagnostic admitted from recorded source, linker, tool, table and product digests with a byte-identical repeat build and exact-predicate rejection controls"
    requirement: AUD-03
    verification:
      - kind: integration
        ref: "python3 scripts/build_sh2_tracer.py --fixture audio-diagnostic --verify --self-test (admitted; 38 controls)"
        status: pass
      - kind: integration
        ref: "ctest --fixture-exclude-any '.*' -E '^(installed_.*|original_game_contract|appkit_.*)$' (26/26)"
        status: pass
    human_judgment: false

duration: 18min
completed: 2026-11-24
status: complete
---

# Phase 15 Plan 03: Audio Diagnostic, Oracle and Provenance Summary

**The original SH-2 audio diagnostic now builds reproducibly and is admitted from its manifest. It is a 664-byte image whose KYONEX store is attempted dispatch 1224. A stdlib-only oracle that never touches the core authors its expected frames: 2 idle frames, then 260 frames of square16 plus half-gain triangle8, starting at [-16384, -16384]. The oracle also regenerates the waveform table block inside program.s.**

## Performance

- **Duration:** 18 min (2026-11-23T23:56:10Z to 2026-11-24T00:14:01Z)
- **Tasks:** 2 | **Files:** 8 (5 created, 3 modified)
- **Builder (two assembles plus self-tests):** 0.15 s wall, within the 60 s budget. Headless wave gate: 26/26 in 8.03 s.

## Accomplishments
- **oracle.py:** imports only argparse, hashlib, json, pathlib and sys. It has no division operator, no float and no build-tree strings, checked by AST. It renders from the packed sound-RAM bytes under the recorded policy rows. Before rendering, it requires its slot parameters to encode exactly the 23 register writes it records.
- **expected-vectors.json** (22,569 bytes): has the five `partition_<name>` cases (32768 ticks, 64 frames, active) and `diagnostic_keyon_mix` (pending_phase_16). Its derived fields record the square period of 128, slot-1 silence from stream frame 130, the 1/2 gain under `tl_bit4_half` with its tolerance, peak 16384, and L == R.
- **sh2_audio_admission.py** checks the code region `_start..audio_code_end+4` for admitted forms and mnemonics, and requires listing and binary to agree. It also checks:
  - the copy loop and its r1/r2/r3 literals (0x25a00000, audio_tables, audio_tables_end);
  - the pre and post recount (6 + 192*6 + 66);
  - the keyon store and the `bra` self-loop;
  - the decoded store sequence, which must equal `audio_scenario.writes`;
  - the table digest (it equals the oracle's `table_sha256`) and the product identity.

## Task Commits

1. **Task 1: Reference oracle, generated waveform block and expected vectors** - `25bfe1f` (test, RED), `9c18613` (feat, GREEN)
2. **Task 2: Builder admission, provenance manifest and CMake fixture target** - `2f73f4c` (feat)

## TDD Record
- **RED:** `25bfe1f` holds the TAP self-check, with the generator functions as declared stubs. `--self-check` exited 1 with `not ok 1 - waveform_values` (square_values). The classifier returned `RED_EVIDENCE_OK` (tap, target_test_failed). Semantic assessment: the target ran and failed on the planned value assertion. Cases 5 and 6 also failed, because program.s and the vectors were not yet written; those files belong to GREEN.
- **GREEN:** `9c18613` implements the functions, adds program.s and emits the vectors. The self-check passed 6/6 and the plan's verify chain exited 0.

## Deviations from Plan

1. **[Rule 3 - Blocking] Audio admission moved into `scripts/sh2_audio_admission.py`.** Inline, the builder grew from 61,797 to 82,863 bytes. That is over the 64 KiB bounded read it applies to itself for `builder_sources`, and `tests/tracer_record.py` reads it with the same bound, so every fixture build would fail. The builder now sits at 63,088 bytes and loads the module only for this fixture. The CMake DEPENDS and check.py identity list name the module, and existing bounds are unchanged. Commit `2f73f4c`.
2. **[Rule 2 - Test strength] Admission checks beyond the plan's list:**
   - the decoded register-store sequence must equal the manifest (`audio_write_sequence_mismatch`);
   - copy-setup literals;
   - listing/binary agreement;
   - recipe equality (`audio_recipe_mismatch`);
   - waveform params (`audio_waveform_record_mismatch`);
   - a scenario/execution count cross-check;
   - the matching controls, including a consistent manifest that disagrees with the listing recount.

   Commit `2f73f4c`.
3. **[Rule 2] Oracle `--self-check` (TAP) added** as the RED/GREEN target. It also gives Plan 04 a callable regression. Commit `25bfe1f`.
4. **ISA allow-list scope:** it covers the code region only. Objdump shows the literal pools as arbitrary instructions (for example `mac.l`, `addv`). Commit `2f73f4c`.
5. **Not run: `requirements.mark-complete`**, the same as 15-02. This plan's orchestrator prompt authorized STATE/ROADMAP updates only.

**Total deviations:** 1 blocking fix, 3 test-strength or scope choices, 1 recorded skip. **Impact:** no behavior change to existing fixtures; stronger provenance binding.

## Issues Encountered
- My own acceptance probe loaded the modules with importlib without `dont_write_bytecode` and left `scripts/__pycache__`. I removed it, and I confirmed that a builder run writes none.

## Next Phase Readiness
- Plan 04 can load the oracle by path and call `frames_for_ticks`, `first_sounding_frame`, `build_vectors`, `program_block`, `table_sha256`, `SCENARIO`, `waveform_record` and `compare_vectors`. It can read `${AUDIO_DIAGNOSTIC_DIR}/build-evidence.json`; its `negative_admission_tests` names contain every `audio_` predicate.
- Phase 16 must confirm `keyon_frame` and `pcm8_expansion` against the diagnostic. The diagnostic does not run on the core yet.

## Self-Check: PASSED
- Files: all five created files were found. Commits 25bfe1f, 9c18613 and 2f73f4c are ancestors of HEAD; the evaluation scope resolved 3 plan commits, and the ledger count is 3.
- Task 1: verify chain exit 0, and all five acceptance criteria pass (imports 5 allowed, forbidden-word count 0, `float(` 0, Div nodes 0, BEGIN GENERATED 1, pending_phase_16 3, 22,569 bytes).
- Task 2: verify chain passed (admitted, 38 controls; 3/3 CTests). AC1 7, AC2 1, AC3 admitted with primary == repeat and no missing controls, AC4 identity == constant == measured, AC5 four authored or generated files. CMake reruns the builder when the manifest changes. The wave gate passed 26/26, with `ctest -N` inspected first.
