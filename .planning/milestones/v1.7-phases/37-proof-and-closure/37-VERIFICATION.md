---
phase: 37-proof-and-closure
verified: 2026-12-10T14:23:00Z
status: passed
score: 10/10 must-haves verified
covered_files: [".planning/phases/37-proof-and-closure/37-01-PLAN.md", ".planning/phases/37-proof-and-closure/37-01-SUMMARY.md", ".planning/phases/37-proof-and-closure/37-02-PLAN.md", ".planning/phases/37-proof-and-closure/37-02-SUMMARY.md", "CMakeLists.txt", "docs/qualification.md", "scripts/check.py", "scripts/indexed_frame_ppm.py", "tests/indexed_mutant_contract.py", "tests/qualification_evidence_contract.py", "tests/sprite_profile_contract.c"]
covered_digest: "v4:sha256:fc743abf1456cb7fffa49dcea004641fd61bd8284ce8ec36e5aaa3d67d16ef1a"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 10/10
  gaps_closed: []
  gaps_remaining: []
  regressions: []
advisory:
  - finding: "docs/qualification.md calls 720cf3c 'the final HEAD' in the bookkeeping paragraph; HEAD has advanced to c300c81 (IN-09 / U-37-02)."
    category: other
    reason: "Wording staleness only. The recorded 128/53/41.41% is truthful at the stated gate HEAD eba2cf7, and the live ratio still passes 45% (136/56/41.18%). Recorded in 37-VALIDATION.md (G-3) and 37-SECURITY.md (U-37-02)."
    evidence_status: "no failing test; deterministic observation is a stale label, not a bound or evidence failure"
  - finding: "The bounded-output fix writes child stdout/stderr temp files to the system temp dir rather than under the confined build tree (U-37-01 / IN-10)."
    category: security
    reason: "Accepted residual below block_on: high. The child is the repository's own compiled contract; the harness no longer buffers output and enforces the 1 MiB cap. Recorded in 37-SECURITY.md."
    evidence_status: "no failing test or reproducible defect; confinement is a hardening note"
---

# Phase 37: Proof and closure Verification Report

**Phase Goal:** The frozen source passes the mutant ladder and the final headless/sanitizer gates, records preservation digests and installed fit-or-de-scope, produces a final indexed-frame PPM, and states the unobserved boundary.
**Verified:** 2026-12-10T14:23:00Z
**Status:** passed
**Re-verification:** Yes — regenerated on the settled HEAD `c300c81` after the review-fix commits `511ffc4`..`d18b956` changed covered files. The prior report (2026-12-10T13:42:27Z) also passed 10/10 with no `gaps:` list; no gap closure was pending, and this pass re-verified every truth at full scope.

## Goal Achievement

### Observable Truths

The ten truths are the union of both plans' `must_haves.truths` (4 from 37-01, 6 from 37-02). They cover ROADMAP Success Criteria 1–4 and QUAL-03/QUAL-04.

| # | Truth | Status | Evidence |
| --- | ----- | ------ | -------- |
| 1 | A copy-tree mutant ladder applies exactly one literal replacement per named indexed/priority/clipping rule, recompiles the copied contract and sources under `-Werror`, and requires the owning TAP case to fail; the unpatched baseline must pass first. | ✓ VERIFIED | `tests/indexed_mutant_contract.py` copies `tests/sprite_profile_contract.c`, the six `src/*.c`, their private headers and `include/` into a scratch tree under `build/`; `apply_mutant` enforces the declared occurrence count; `compile_contract` compiles with `-std=c17 -O2 -Wall -Wextra -Wpedantic -Werror`; `owning_case_failed` requires `^not ok N - <owning>$`; the baseline must print `sprite_profile_contract: PASS` (printed only when all 32 cases pass). Focused CTest passed 1/1 in 11.03 s; direct run printed `PASS baseline, 16 mutants and compile-failure control`. |
| 2 | All eleven named rules are falsified: CMDPMOD mode-0 admission, CMDCOLR 0xF80F mask, 4bpp high-nibble order, code-0 transparency/opaque black, end code 0xF second occurrence, ECD/SPD admission, raw-word surface/CRAM lookup, priority comparator tie/zero-priority, PRINA 0-7 admission/latch, profile-8 clipping and the tile bit-15 marker. | ✓ VERIFIED | `MUTANTS` has 16 rows (grep count 16, guarded by `if len(MUTANTS) != 16`), mapping all 11 named rules; the passing ladder requires every row's owning case to fail. 37-VALIDATION.md independently re-applied all 16/16 and observed 11/11 named rules with a falsifying owning row. Partial sub-coverage of the compound "raw-word surface/CRAM lookup" rule is recorded as a warning (G-1) — the owning `indexed_literal_pixel` case asserts both halves and is still killed. |
| 3 | A compile failure or child timeout is a ladder failure, never a passing mutant; a compile-failure control proves a non-compiling replacement is rejected. | ✓ VERIFIED | `compile_contract` raises `<name>:compile_failed` on a nonzero compile; `run` raises `child_timeout` on `TimeoutExpired` after `killpg`; the control replaces a `src/vdp2.c` literal with `return (` and raises `compile_control:compiled` if it ever compiles. The ladder printed `PASS compile-failure control` in both the headless and sanitizer selections; 37-VALIDATION.md independently observed `:compile_failed` and a `child_timeout` probe. |
| 4 | The final headless gate passes on the frozen source at 61 tests; no time, size or tick bound is raised; profiles 1-7 behavior is untouched. | ✓ VERIFIED | `./scripts/check.sh --headless` → pass at HEAD `c300c81`; 61/61 tests `run`, 0 failed (build 1.08 s, CTest 25.10 s). `git diff f6e8f4f..HEAD -- src include` is empty; `git diff 720cf3c..HEAD -- src include` is empty. `CANONICAL_DEADLINE=58`, `HEADLESS_DEADLINE=300`, `CTEST_PARALLEL=4`, `TOTAL_CAP=262144` and the 40,000 B guard are unchanged; the `scripts/check.py` phase diff is only the three registration additions. The only count movement is the deliberate 60 → 61. |
| 5 | The final focused sanitizer gate passes on the frozen source. | ✓ VERIFIED | `./scripts/check.sh --headless --sanitize` → pass at HEAD `c300c81`; 61/61 tests `run`, 0 failed (build 1.09 s, CTest 50.87 s), first attempt, no retry. `indexed_mutant_contract` (20.78 s), `sprite_profile_contract`, `original_indexed_game_contract` and `indexed_oracle_self_check` all passed. |
| 6 | The profiles 1-7 preservation digest is `0x13d34bad` and unchanged; profile-8 behavior is unchanged (the digest covers profiles 1-7 only). | ✓ VERIFIED | `preservation_digest()` iterates the seven profile ids `DIRECT_DIAGNOSTIC` … `DIRECT_LOAD_SH2_TILE`, hashes their metadata plus the profile-7 tile and profile-6/7 raster scalars with FNV-1a, and `check_preservation_digest` asserts `first == 0x13d34bad` and `second == first`. The case passed in both gates. |
| 7 | Installed evidence either fits the 40,000 B guard or records an exact measured de-scope; the 262,144 B cap and the 40,000 B guard are unchanged. | ✓ VERIFIED | Independent `python3 -B tests/installed_consumer.py --build-dir build/headless --no-native --inventory-only` (and the sanitize tree) → actual 221,037 of 262,144 B, free 41,107, guard slack 1,107. Fixture `build/headless/fixtures/original-indexed-game/program.bin` is 1,612 B → projected total 222,649, projected free 39,495, 505 B shortfall. Disposition de-scope. `TOTAL_CAP = 262144` unchanged; the 40,000 B guard is `TOTAL_CAP - 40000` in `tests/qualification_evidence_contract.py:623`, unchanged. |
| 8 | The final indexed-frame PPM is produced from the original indexed guest fixture's captured frame through the pinned RGB555-to-RGB24 rule; it is 215,055 bytes, build-local, git-ignored and presentation-only. | ✓ VERIFIED | `build/headless/evidence/indexed-frame.ppm` is 215,055 B with header `P6\n320 224\n255\n` and SHA-256 `66bc543f…b272b8`. Independently regenerated with `python3 -I scripts/indexed_frame_ppm.py --capture …/frame1.rgb555 --out build/verify37/indexed-frame.ppm` to the identical 215,055 B / SHA-256. Capture SHA-256 `0e16da3b…63fa` equals the guest contract's `tests/fixtures/original-indexed-game/expected-vectors.json` frame1 hash, and the capture dir is byte-identical to the registered `original_indexed_game_contract` output. `git check-ignore` succeeds and the file is untracked. Refusal paths re-exercised: `out_outside_build`, `capture_symlink`, `capture_size`, each exit 1 with no partial file. |
| 9 | The live milestone-wide bookkeeping ratio is measured from `3d67d1c` and recorded against the 45% milestone-close rule. | ✓ VERIFIED | `python3 -B scripts/bookkeeping_ratio.py --since 3d67d1c` → total 136, bookkeeping 56, ratio 41.18%, limit 45, pass. The record carries the gate-HEAD measurement 128/53/41.41% (truthful at `eba2cf7`) and the 45% rule; both pass. |
| 10 | The qualification record states the unobserved boundary and the measured post-change headless time and test count. | ✓ VERIFIED | `docs/qualification.md` "Phase 37 proof and closure delta" (lines 2602–2718) records `Headless count: 61`, build/CTest times (1.29 s / 31.31 s headless; 1.04 s / 52.96 s sanitizer), and the boundary: "The unobserved boundary is native/AppKit behavior, Saturn hardware timing, retail/firmware/disc boot and other hosts and host loads." |

**Score:** 10/10 truths verified (0 present, behavior-unverified)

### Roadmap Success Criteria

| Criterion | Status | Truths |
| --------- | ------ | ------ |
| SC-1: copy-tree mutant ladder falsifies each named rule with an owning assertion; compile failures/timeouts never count | ✓ MET | 1, 2, 3 |
| SC-2: final headless and focused sanitizer gates pass on the frozen source with preservation digests recorded and no bound raised | ✓ MET | 4, 5, 6 |
| SC-3: installed evidence fits or records an exact measured de-scope, and a final indexed-frame PPM is produced | ✓ MET | 7, 8 |
| SC-4: qualification record states the unobserved boundary and the measured post-change headless time and test count | ✓ MET | 10 |

### Deferred Items

None. Phase 37 is the final phase of v1.7; no later phase exists to address any item.

### Advisory (New Scope, Unevidenced)

| # | Finding | Category | Why Advisory |
|---|---------|----------|--------------|
| 1 | `docs/qualification.md` calls `720cf3c` "the final HEAD" in the bookkeeping paragraph (IN-09 / U-37-02). | other | Stale label only; the recorded numbers are truthful at the stated gate HEAD and the live ratio passes. No failing test or bound failure. |
| 2 | Child output temp files live in the system temp dir, not under `build/` (U-37-01 / IN-10). | security | Accepted residual below `block_on: high`; the child is repo-owned and output is read back bounded. No reproducible defect. |

### Required Artifacts

| Artifact | Expected | Status | Details |
| -------- | -------- | ------ | ------- |
| `tests/indexed_mutant_contract.py` | Copy-tree ladder, compile-failure control, owning-case check | ✓ VERIFIED | 378 lines; `verify.artifacts` passed; registered and executed in both gates. |
| `CMakeLists.txt` | `indexed_mutant_contract` registration with measured timeout | ✓ VERIFIED | `add_test` at line 938, `TIMEOUT 65`, `RESOURCE_LOCK vs_build_tree`; added to `launch_guard_self_test`. |
| `scripts/check.py` | Test in `REQUIRED`, `HEADLESS` and identity sets | ✓ VERIFIED | Present in all three (lines 40, 70, 496); headless count is 61. |
| `tests/qualification_evidence_contract.py` | Deliberate 60 → 61 count and lock-group membership | ✓ VERIFIED | `len(HEADLESS),61`; `indexed_mutant_contract` in `vs_build_tree` and the real-set subset; contract passed. |
| `scripts/indexed_frame_ppm.py` | Bounded RGB555 → P6 converter confined to `build/` output | ✓ VERIFIED | Standard-library converter; rejects symlinks/outside output, bounds the capture to 143,360 B, validates bit-15 clear, writes atomically, re-reads the written file for the reported size/digest. Used to produce and independently reproduce the artifact. |
| `build/headless/evidence/indexed-frame.ppm` | Final PPM artifact | ✓ VERIFIED | 215,055 B, `P6`, build-local, git-ignored, untracked. |
| `docs/qualification.md` | Phase 37 delta with measured evidence and boundary | ✓ VERIFIED | Delta present with all acceptance strings (count 61, `0x13d34bad`, 222,649, 39,495, 505 B shortfall, PPM, ratio, boundary). |

`verify.artifacts` passed 4/4 for 37-01 and 3/3 for 37-02.

### Key Link Verification

| From | To | Via | Status | Details |
| ---- | -- | --- | ------ | ------- |
| `tests/indexed_mutant_contract.py` | `tests/sprite_profile_contract.c` | owning TAP case names | WIRED | `not ok N - <owning>` matched; all 16 rows resolved. |
| `tests/indexed_mutant_contract.py` | `src/core.c` | indexed/priority/clipping anchors | WIRED | `vdp1_command` anchors matched exactly; ladder passed. |
| `tests/indexed_mutant_contract.py` | `src/vdp2.c` | comparator/marker anchors | WIRED | `vs_vdp2_priority_sprite_wins` / marker anchors matched; ladder passed. |
| `CMakeLists.txt` | `tests/indexed_mutant_contract.py` | registered CTest against the confined build tree | WIRED | Test #60 runs and passes. |
| `scripts/indexed_frame_ppm.py` | `tests/original_indexed_game_contract.c` | `frame1.rgb555` capture input | WIRED (declaration imprecise) | The tool's literal-pattern check looks for `frame1.rgb555` in the `.c` and converter; the filename is actually read in `tests/original_indexed_game_runner.py:188`, which registers the `original_indexed_game_contract` CTest with `--capture-dir`. Manual trace confirms the wiring: the capture dir is byte-identical to the guest contract output and its SHA matches `expected-vectors.json`; the converter reproduces the artifact byte-identically. The plan's `to`/pattern should have named the runner. |
| `docs/qualification.md` | `scripts/bookkeeping_ratio.py` | 45% milestone-close rule | WIRED | Recorded 41.41% (live 41.18%), both pass. |
| `docs/qualification.md` | `tests/sprite_profile_contract.c` | `0x13d34bad` preservation digest | WIRED | Digest recorded and asserted by the passing case. |
| `docs/qualification.md` | `tests/installed_consumer.py` | 40,000 B guard / measured de-scope | WIRED | Exact measured numbers recorded and independently reproduced. |

`verify.key-links` returned 4/4 for 37-01 and 3/4 for 37-02 (the `frame1.rgb555` pattern-location issue above; manually traced as wired).

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
| -------- | ------------- | ------ | ------------------ | ------ |
| `build/headless/evidence/indexed-frame.ppm` | RGB555 pixels | `build/headless/evidence/indexed-frame-capture/frame1.rgb555` (143,360 B; SHA `0e16da3b…` equals the guest contract's expected frame1) | Yes — independently re-converted to the identical SHA-256 | ✓ FLOWING |
| `build/headless/evidence/phase37-gates.json` | gate/inventory metrics | live `check.sh` runs and `installed_consumer.py` | Yes — re-measured and matched (count, inventory, de-scope arithmetic) | ✓ FLOWING |
| `docs/qualification.md` Phase 37 delta | measured numbers | the gate/inventory/PPM evidence above | Yes — every number re-measured in this pass | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| Headless gate, 61 tests | `./scripts/check.sh --headless` | pass; 61/61 `run`, 0 failed; build 1.08 s, CTest 25.10 s | ✓ PASS |
| Focused mutant ladder | `ctest --test-dir build/headless -R '^indexed_mutant_contract$'` | 1/1 passed in 11.03 s | ✓ PASS |
| Ladder direct | `python3 tests/indexed_mutant_contract.py --work-dir build/headless --compiler /usr/bin/cc` | `PASS compile-failure control`; `PASS baseline, 16 mutants and compile-failure control` | ✓ PASS |
| Sanitizer gate, 61 tests | `./scripts/check.sh --headless --sanitize` | pass; 61/61 `run`, 0 failed; build 1.09 s, CTest 50.87 s, first attempt | ✓ PASS |
| Independent PPM reproduction | `python3 -I scripts/indexed_frame_ppm.py --capture …/frame1.rgb555 --out build/verify37/indexed-frame.ppm` | 215,055 B, SHA-256 `66bc543f…b272b8` equals artifact | ✓ PASS |
| Converter refusals | outside-build output, symlinked capture, short capture | `out_outside_build`, `capture_symlink`, `capture_size`; each exit 1, no partial file | ✓ PASS |
| Installed inventory | `python3 -B tests/installed_consumer.py --build-dir build/headless --no-native --inventory-only` (and sanitize tree) | 221,037 / 262,144 B on both | ✓ PASS |
| Bookkeeping ratio | `python3 -B scripts/bookkeeping_ratio.py --since 3d67d1c` | 136 total, 56 bookkeeping, 41.18% < 45%, pass | ✓ PASS |

### Probe Execution

SKIPPED — no probes are declared in the Phase 37 plans/context and this is not a migration/CLI-tooling phase.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ----------- | ----------- | ------ | -------- |
| QUAL-03 | 37-01 | Copy-tree mutant ladder falsifies each named rule with an owning assertion; compile failures and timeouts never count | ✓ SATISFIED | 16-row ladder over 11 rules, compile-failure control, passing focused CTest; independently re-applied 16/16 by 37-VALIDATION.md. |
| QUAL-04 | 37-02 | Final headless/sanitizer gates pass; preservation digests recorded; installed fit-or-de-scope; final PPM; unobserved boundary | ✓ SATISFIED | Both 61-test gates pass at `c300c81`; `0x13d34bad`; exact de-scope; 215,055 B PPM reproduced; qualification delta states the boundary. |

No orphaned requirements: both IDs map to Phase 37 and are claimed by the plans. `REQUIREMENTS.md` still shows QUAL-03/QUAL-04 as unchecked/Pending in the working tree; that status flip is orchestrator bookkeeping on phase completion, not a phase deliverable (see Deviations).

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
|-----------|-----------|--------|---------|----------|-----------------|---------|
| `tests/indexed_mutant_contract.py` | QUAL-03 | 1 (ladder) | 0 | No | Behavioral (compile + run + owning TAP failure + baseline) | Sufficient |
| `tests/sprite_profile_contract.c` | QUAL-03/04 | 32 cases | 0 | No | Value (`0x13d34bad`, literal pixels, fault kinds) | Sufficient |
| `tests/qualification_evidence_contract.py` | QUAL-04 | full | 0 linked | No | Value (`len(HEADLESS),61`, lock group, selection invariants) | Sufficient |
| `scripts/indexed_frame_ppm.py` | QUAL-04 | n/a | n/a | No | No registered automated test (IN-02) | ⚠️ WARNING (recorded residual) |

**Disabled tests on requirements:** 0. (The one `@unittest.skipUnless(sys.platform=="darwin", …)` in `qualification_evidence_contract.py` is a pre-existing Darwin-only native-report validator, not a Phase 37 requirement test.)
**Circular patterns detected:** 0. The PPM's expected value derives from the guest fixture's recorded capture hash and an independent re-conversion, not from the converter under test.
**Insufficient assertions:** 0. The converter has no automated coverage (IN-02, accepted residual), not an insufficient assertion.

### Decision Coverage

No trackable decisions in `37-CONTEXT.md` (`check.decision-coverage-verify` returned `skipped: true`, `total: 0`, `honored: 0`, `not_honored: []`). The context's decision bullets were translated into the two plans and are visible in the shipped artifacts.

### Anti-Patterns Found

None. No `TBD`/`FIXME`/`XXX`, `TODO`/`HACK`/`PLACEHOLDER`, empty implementations or hardcoded-empty data in the phase-modified files. The phase diff touches no `src/`/`include/` file, no native/AppKit file and no dependency manifest; no product bound literal changed.

### Human Verification Required

N/A — infrastructure/foundation verification phase with no user-facing elements. All ten truths were exercised by the gates and independent checks run in this pass; no truth is left ⚠️ PRESENT_BEHAVIOR_UNVERIFIED. The PPM's visual appearance is explicitly presentation-only and makes no correctness claim.

### Nyquist Validation

37-VALIDATION.md records `coverage: 6/6 requirement/criterion items covered (100%); 0 missing; 0 escalated`, `status: validated`, `implementation_touched: false`, with **3 warnings** and **2 accepted residuals**:

- G-1 — partial sub-coverage of the compound "raw-word surface/CRAM lookup" rule (only the CRAM half has a mutant row); still falsified through `indexed_literal_pixel`.
- G-2 — `scripts/indexed_frame_ppm.py` has no registered automated test (IN-02); accepted one-shot presentation tool.
- G-3 — the bookkeeping paragraph's "final HEAD `720cf3c`" label is stale (IN-09 / U-37-02); numbers truthful, ratio still passes.
- Accepted residuals: WR-01 canonical cache guard, WR-02 canonical sanitizer deadline (both outside the headless-only claim).

### Gaps Summary

No gaps. The frozen source (no `src/`/`include/` change since `f6e8f4f`) passes the 61-test headless and sanitizer gates at HEAD `c300c81`, the sixteen-row mutant ladder with its compile-failure control, the `0x13d34bad` profiles 1-7 preservation digest, the exact installed de-scope, and produces the independently reproducible 215,055-byte final PPM. The qualification record states the unobserved boundary and the measured post-change time/count.

### Deviations and Residual Risks

- **Bookkeeping ratio drift and stale endpoint label:** the record carries the gate-HEAD measurement (128/53/41.41% at `eba2cf7`); the live re-measure at verification HEAD is 136/56/41.18%. Both pass 45%. The paragraph's "at the final HEAD `720cf3c`" label is now stale (IN-09 / U-37-02); the numbers remain truthful for that SHA. Recorded, not blocking.
- **Canonical cache guard (WR-01):** `indexed_mutant_contract` is in `REQUIRED`/`HEADLESS` but requires an `APPKIT OFF`/`NATIVE_TESTS OFF` cache and exits `cache_not_headless` on the canonical configure. Accepted debt with the native-authority trigger; no canonical/native run is claimed. The same latent condition pre-exists for `tile_mutant_contract` and `profile6_mutant_contract`.
- **Canonical sanitizer deadline (WR-02):** the headless sanitizer CTest stage measured 50.87 s (52.96 s at plan time) against the unchanged 58 s `CANONICAL_DEADLINE`, leaving about 5 s for the canonical build and native tests. Recorded as measured risk; deadline unchanged, not raised.
- **Child-output temp location (U-37-01 / IN-10):** the bounded-output fix uses the system temp dir, not the confined build tree. Accepted residual below `block_on: high`.
- **Converter coverage (IN-02):** no registered automated test; the pinned rule is independently asserted by `frame_artifact_contract`, and this pass reproduced the artifact and refusal paths manually.
- **Ladder scope:** the ladder re-proves owning assertions against copied sources only; it does not exercise native/AppKit, Saturn hardware timing or retail boot.
- **Owning-case coupling:** a future contract case rename must update the row's `owning` field in lockstep; the harness fails loudly via `wrong_assertion`.
- **Capture provenance:** the PPM derives from a build-local guest capture; its SHA matches the guest contract's recorded frame1 hash, so provenance is reproducible while that evidence tree exists.
- **Sanitizer load sensitivity:** the known pre-existing `original_graphics_game_contract` 10 s child is unchanged; this pass passed all 61 tests on the first sanitizer attempt.
- **Headless evidence record flags `source_dirty: true`:** the only dirty tracked paths are the orchestrator's planning bookkeeping (`.planning/REQUIREMENTS.md`, `.planning/ROADMAP.md`, `.planning/STATE.md`); no implementation file is modified, so the frozen-source claim holds.
- **Task 2 has no tracked commit:** its only output is build-local, git-ignored evidence; force-adding it is prohibited. The evidence is present on disk and consistent with the record.
- **REQUIREMENTS.md status:** QUAL-03/QUAL-04 are still unchecked/Pending in the working tree; the orchestrator flips requirement status on phase completion.

**Unobserved boundary:** native/AppKit behavior, Saturn hardware timing, retail/firmware/disc boot, and other hosts/host loads. The headless evidence above is non-canonical and makes no claim for any of them.

---

_Verified: 2026-12-10T14:23:00Z_
_Verifier: Claude (gsd-verifier)_
