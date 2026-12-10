---
phase: 32-boundary-process-brakes-and-determinism-floor
status: partial
validated: 2026-12-10T00:28:00Z
head: 62f883e871142197f6d11bbd8293a8280f1d601d
score: "5/6 BOUND requirements COVERED, 1 PARTIAL; 4/5 ROADMAP criteria COVERED, 1 PARTIAL"
gaps:
  - id: G1
    severity: warning
    requirement: BOUND-05
    summary: "The live milestone-wide bookkeeping ratio is not asserted by any gate; the phase record measured 50.00% at a6119e2, above the 45% rule, and the current HEAD measures 39.39%."
  - id: G2
    severity: info
    requirement: BOUND-01, BOUND-04, BOUND-06
    summary: "Documentary requirements are guarded at keyword/structure level only; semantic correctness rests on the verification report's inspection."
  - id: G3
    severity: info
    requirement: BOUND-03
    summary: "determinism_replay is a determinism-only check (no independent expected digest) and its interrupt case is a 2-tick DATA_RANGE fault path, not interrupt acceptance (IN-04/IN-07)."
  - id: G4
    severity: info
    requirement: BOUND-02
    summary: "The builder recipe/tool-identity negative controls run at fixture-build time and are recorded in the admission JSON; the headless gate does not re-run them against a stale fixture."
tests_added: []
tests_modified:
  - tests/process_brakes_contract.py
implementation_changes: none
---

# Phase 32: Validation coverage audit

**Scope:** BOUND-01..06, the five ROADMAP success criteria, and the non-vacuity of the
five new Phase 32 tests (`determinism_replay`, `core_determinism_lint`,
`fault_history_contract`, `launch_guard_self_test`, `process_brakes_contract`).
**Baseline:** HEAD `62f883e`; headless gate passes 56 tests.
**Method:** Map each requirement to its automated owner or evidence, then mutate the
observed property in a throwaway copy (or a synthetic input) and confirm the test fails.
Implementation files were not modified.

## Requirement-to-evidence map

| Requirement | Observer / evidence | Classification |
|---|---|---|
| BOUND-01 — v1.6 security and Nyquist audits closed or re-dispositioned | `.planning/milestones/v1.6-AUDIT-CLOSURE.md` has `## Phase 28/29/30/31`, each with `security_audit:` and `nyquist:`; `docs/qualification.md:2369-2372` links it. `tests/process_brakes_contract.py::check_phase_evidence` now asserts the four sections and both fields. | COVERED (documentary, machine-guarded) |
| BOUND-02 — profile-7 contract rows and five cheap folds, no behavior change | `docs/api-contract.md:19,22,25,30,31` rows; `tests/tile_plane_contract.c:450-475` refuses all five offsets on profiles 3-6; `src/vdp2.h:24-27` PNCN0 `_Static_assert`, `src/core.c:416`, `src/vdp2.c:161,172-174` decode caller; `scripts/build_sh2_kernels.py:384-391,2501-2594` recipe/tool-identity controls with rejection asserts; `tests/original_tile_game_runner.py:22-30,156` requires all seven controls in the admission record. The 56-test gate preserves profiles 1-7 digests. | COVERED |
| BOUND-03 — two-process digests + mutation twin, no-mutable-globals lint, named/versioned time units | `tests/determinism_replay.py` (fresh-process byte equality, four digests, twin rejection); `tests/core_determinism_lint.py` (writable symbols + host tokens in 6 sources, 5 headers, public header); `tests/original_tile_game_contract.c` + runner regular/irregular partition equality; `VS_TIME_MODEL_VERSION` (`include/virtuasaturn/core.h:25`) asserted in `tests/profile_contract.c:265-286` and tabulated in `docs/api-contract.md:455-458`; `tests/fault_history_contract.c` and `tests/scu_raster_contract.c:1651-1672` ring. | COVERED |
| BOUND-04 — baseline HEAD/counts/payload recorded; no bound raised | `32-BASELINE.md` records `6591f07`/`5e0ae49`, 51/7/58, 221,037 of 262,144 B (41,107 free, 1,107 slack) and the unchanged 300/58/200,000/262,144/40,000 bounds. `check_phase_evidence` now asserts the baseline rows and the live literals in `scripts/check.py`, `tests/installed_consumer.py` and `src/sh2_run.c`; `git diff 5e0ae49..HEAD` shows no bound-literal change. | COVERED (record + literal guard) |
| BOUND-05 — process brakes observable | STATE 74 lines + archive link and all brake checks in `tests/process_brakes_contract.py`; `scripts/verification_fingerprint.py` covered/plan digest self-test; `scripts/check.py:373-401` `invocation_id`/`commit_sha`/`source_dirty`/`VS_CHECK_RUN_ID`; `.planning/AUTONOMY.md` diagnosis-bounded retry text; `scripts/bookkeeping_ratio.py` classifier self-test and `32-PROCESS-BRAKES.md` rule record. | PARTIAL — see G1 |
| BOUND-06 — LibFuturo fit refresh, no dependency/adapter | `docs/libfuturo-fit.md:5,13-20,31-46` cites `c5d5304` and records the RGB555 video, Saturn tick/time, richer input and multi-span/disc media requests; `CMakeLists.txt` has 0 `libfuturo` references. `check_phase_evidence` asserts the key facts and the absent dependency. | COVERED (documentary, machine-guarded) |

## ROADMAP success criteria

| # | Criterion | Status | Basis |
|---|---|---|---|
| 1 | v1.6 audits closed/re-dispositioned; profile-7 rows and cheap folds corrected with no behavior change | COVERED | BOUND-01 + BOUND-02 |
| 2 | Two fresh processes identical frame/PCM/CPU/interrupt digests; one-byte twin fails; lint passes; time units named/versioned/tabulated | COVERED | BOUND-03 |
| 3 | v1.7 baseline HEAD/counts/payload recorded; no bound raised | COVERED | BOUND-04 |
| 4 | Process brakes observable: STATE digest, `covered_digest`, diagnosis-bounded retries, run IDs, bookkeeping below 45% | PARTIAL | BOUND-05 / G1 |
| 5 | `docs/libfuturo-fit.md` current pinned header + four extension requests, no dependency/adapter | COVERED | BOUND-06 |

**Coverage score:** 5/6 BOUND requirements and 4/5 ROADMAP criteria COVERED; 1 PARTIAL
each. Clause-level score: 10/11 (91%).

## Non-vacuity controls

Each control deliberately violates the observed property in a throwaway copy or synthetic
input and requires the test to fail. The repository implementation was not edited.

| Test | Violation | Observed result |
|---|---|---|
| `determinism_replay` | Replace the tile producer with a script that prints a random value each run | exit 1, `determinism_replay: tile_stdout_differs` |
| `determinism_replay` | Unit-check the twin comparator: `flip_one_byte` changes the text; `digests_equal(run, run)` true, `digests_equal(twin, run)` false | `flip_changes_text True`, `same_run_equal True`, `twin_rejected True` |
| `core_determinism_lint` | Archive a `int leaked_global;` object (nm type `C`) | exit 1, `mutable_global:_leaked_global` |
| `core_determinism_lint` | Add `#include <time.h>` to a copied `src/vdp2.h` | exit 1, `host_symbol:vdp2.h:99:<time.h>` |
| `core_determinism_lint` | Run against the sanitizer archive `build/headless-sanitize/libvirtuasaturn.a` | PASS (CR-01 closure; generated symbols filtered) |
| `fault_history_contract` | In a worktree, make `graphics_fault` pass `pc_valid = 1` (revert WR-01) | test fails at `history.events[0].pc_valid == 0U` |
| `scu_raster_contract` (ring case) | In a worktree, remove the oldest-overwrite `memmove` | test fails at `history.events[i].pc == UINT32_C(0x1001) + i` |
| `launch_guard_self_test` | Scan a file containing `os.system('echo hi')`; scan a clean file | banned: exit 1 `launch_call`; clean: exit 0 `pass files=1` |
| `process_brakes_contract` | Grow `STATE.md` to 85 lines in a throwaway root | exit 1, `FAIL: STATE is under 80 lines` |
| `process_brakes_contract` | Remove `RGB555` from a copied `docs/libfuturo-fit.md` | exit 1, `FAIL: LibFuturo fit report records RGB555` |
| `process_brakes_contract` | Rename `## Phase 31` in a copied audit-closure record | exit 1, `FAIL: v1.6 audit closure records ## Phase 31` |

The builder's `reject_changed_recipe` and `reject_malformed_tool_identity` controls use
`expect_original_tile_game_control`, which raises unless the validator raises `Failure`;
the runner additionally requires all seven control names in the admission record, so a
silently skipped control fails the contract.

## Gap list and follow-ups

### G1 (WARNING) — BOUND-05 live bookkeeping ratio is not gated

- **Observation:** `tests/process_brakes_contract.py` runs `bookkeeping_ratio.py --self-test`
  only. No gate runs the live measurement. `32-PROCESS-BRAKES.md` records 9/18 = 50.00%
  at `a6119e2`, above the 45% rule, and states the gate is evaluated at milestone close.
  At HEAD `62f883e` the live measurement is 13/33 = 39.39%, `status: pass`.
- **Why it matters:** the requirement says bookkeeping "stays below 45% of milestone
  commits"; the phase record itself documents a period above it, and no automated check
  prevents a later regression.
- **Concrete follow-up:** Phase 37 must run
  `python3 -B scripts/bookkeeping_ratio.py --since 3d67d1c --limit 45` at milestone close
  and record the result. Optionally add a live-ratio assertion to
  `tests/process_brakes_contract.py`, with a documented shallow-clone skip, so the rule is
  enforced rather than only reported.

### G2 (INFO) — documentary guards are structural

- **Observation:** BOUND-01/04/06 are records, not runtime behavior. The added
  `check_phase_evidence` asserts section headings, recorded values and keyword presence,
  not the semantic correctness of the audit reasoning or the fit classification.
- **Follow-up:** none required; `32-VERIFICATION.md` truths 1, 3 and 12 carry the
  semantic inspection.

### G3 (INFO) — determinism replay is determinism-only and short-path

- **Observation:** the digest comparison proves the two runs agree, not that a digest
  matches an independent expected value (IN-04). The "interrupt" case is the two-byte
  `0xaffe` image that faults `DATA_RANGE` at tick 2, not interrupt acceptance or sleep
  (IN-07). Both are documented in the test docstring and the review disposition.
- **Follow-up:** Phase 37 (QUAL-04) can pin a digest and use an interrupt-accepting image;
  BOUND-03 only requires identical digests, so this is not a gap for Phase 32.

### G4 (INFO) — builder controls run at fixture-build time

- **Observation:** the recipe/tool-identity negative controls execute inside
  `mode_original_tile_game` when the fixture is built and are recorded in the admission
  JSON. A stale fixture would not re-run them in the headless gate.
- **Follow-up:** force a fixture rebuild in the final Phase 37 gate or invoke the builder's
  control mode directly as a registered test.

### G5 (INFO) — self-tests use bare `assert`

- **Observation:** `verification_fingerprint.py --self-test` and
  `bookkeeping_ratio.py --self-test` rely on `assert` (IN-03). The contract invokes them
  without `-O`, so they are effective today; `python -O` would strip them.
- **Follow-up:** convert the self-tests to explicit `raise SystemExit` checks.

## Tests added or modified

- **Modified** `tests/process_brakes_contract.py`: added `check_phase_evidence()` to guard
  BOUND-01, BOUND-02 (contract rows), BOUND-04 (baseline values and unchanged bound
  literals) and BOUND-06 (fit facts and no dependency). No new test registration, so the
  headless count remains 56.
- **No implementation file was changed.**

## Verification evidence

- `./scripts/check.sh --headless` → `pass`, 56 tests, non-canonical record
  `build/headless/headless-evidence.json`; `commit_sha=62f883e`, `source_dirty=true`
  because this validation edit was uncommitted at run time.
- `ctest --test-dir build/headless -R '^(determinism_replay|core_determinism_lint|fault_history_contract|launch_guard_self_test|process_brakes_contract)$'`
  → 5/5 passed (0.42 s).
- `python3 -B tests/core_determinism_lint.py --archive build/headless-sanitize/libvirtuasaturn.a --source-dir .`
  → PASS.
- `python3 -B scripts/bookkeeping_ratio.py --since 3d67d1c --limit 45`
  → 13/33 = 39.39%, `status: pass`.
- All negative controls in the table above produced the expected failure.

## Unobserved boundary

All evidence is headless and non-canonical. Native/AppKit behavior, Saturn hardware
timing, retail/firmware/disc boot, other hosts and other host loads remain unobserved.
The full sanitizer gate was not run end-to-end; the focused sanitizer selection and the
sanitizer-archive lint pass. A headless pass is not canonical evidence.
