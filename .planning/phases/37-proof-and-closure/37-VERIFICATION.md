---
phase: 37-proof-and-closure
verified: 2026-12-10T13:42:27Z
status: passed
score: 10/10 must-haves verified
covered_files: [".planning/phases/37-proof-and-closure/37-01-PLAN.md", ".planning/phases/37-proof-and-closure/37-01-SUMMARY.md", ".planning/phases/37-proof-and-closure/37-02-PLAN.md", ".planning/phases/37-proof-and-closure/37-02-SUMMARY.md", "CMakeLists.txt", "docs/qualification.md", "scripts/check.py", "scripts/indexed_frame_ppm.py", "tests/indexed_mutant_contract.py", "tests/qualification_evidence_contract.py"]
covered_digest: "v4:sha256:21bfaac85152c5b100cd2a944f6bc870f3a86e4464f912d4e33890906a72a741"
behavior_unverified: 0
overrides_applied: 0
---

# Phase 37: Proof and closure Verification Report

**Phase Goal:** The frozen source passes the mutant ladder and the final headless/sanitizer gates, records preservation digests and installed fit-or-de-scope, produces a final indexed-frame PPM, and states the unobserved boundary.
**Verified:** 2026-12-10T13:42:27Z
**Status:** passed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
| --- | ----- | ------ | -------- |
| 1 | A copy-tree mutant ladder applies exactly one literal replacement per named rule, recompiles the copied contract and six sources under `-Werror`, requires the unpatched baseline to pass first, and requires the owning TAP case to fail. | ✓ VERIFIED | `tests/indexed_mutant_contract.py` copies contract+sources+headers, applies one replacement per row, and checks `^not ok N - <owning>$`. Focused CTest passed 1/1 in 10.96 s. |
| 2 | All eleven named indexed/priority/clipping rules are falsified by sixteen mutant rows. | ✓ VERIFIED | `MUTANTS` has 16 rows covering all 11 rules (CMDPMOD, CMDCOLR, nibble order, code-0 opacity, end code ×2, ECD/SPD ×2, CRAM stride, priority zero/tie, PRINA admission/latch, clipping, tile marker ×2). The passing ladder requires every row's owning case to fail. |
| 3 | A compile failure or child timeout is a ladder failure, never a passing mutant; the compile-failure control is rejected. | ✓ VERIFIED | `compile_contract` raises `<name>:compile_failed`; `run` raises `child_timeout`; the control applies an uncompilable `return (` and raises `compile_control:compiled` if it ever compiles. The ladder prints `PASS compile-failure control` and passed. |
| 4 | The final headless gate passes on the frozen source at 61 tests with no time/size/tick bound raised. | ✓ VERIFIED | `./scripts/check.sh --headless` → pass, 61/61 tests `run`, 0 failed (build 1.09 s, CTest 24.85 s). `git diff f6e8f4f..HEAD -- src include` is empty; no bound literal changed in the phase diff. |
| 5 | The final focused sanitizer gate passes on the frozen source. | ✓ VERIFIED | `./scripts/check.sh --headless --sanitize` → pass, 61/61 tests `run`, 0 failed (build 1.11 s, CTest 50.35 s); `indexed_mutant_contract`, `sprite_profile_contract`, `original_indexed_game_contract`, `indexed_oracle_self_check` all passed. |
| 6 | The profiles 1-7 preservation digest is `0x13d34bad` and unchanged. | ✓ VERIFIED | `sprite_profile_contract#preservation_digest` computes an FNV digest over profiles 1-7 (not a literal return), asserts `0x13d34bad` and a second equal computation; the case passed in both gates. |
| 7 | Installed evidence records an exact measured de-scope against the unchanged 262,144 B cap and 40,000 B guard. | ✓ VERIFIED | Independent `installed_consumer.py --inventory-only` on both trees: actual 221,037 of 262,144 B, free 41,107, guard slack 1,107; fixture 1,612 B → projected 222,649, projected free 39,495, shortfall 505. Disposition de-scope; cap/guard unchanged. |
| 8 | The final indexed-frame PPM is 215,055 bytes, derived from the original guest capture, build-local and presentation-only. | ✓ VERIFIED | `build/headless/evidence/indexed-frame.ppm` is 215,055 B with header `P6\n320 224\n255\n`; independently regenerated from `indexed-frame-capture/frame1.rgb555` to the same SHA-256 `66bc543f…b272b8`. Capture hashes equal the original indexed guest contract's evidence (`0e16da3b…`). `git check-ignore` succeeds. |
| 9 | The live milestone-wide bookkeeping ratio is measured from `3d67d1c` and recorded against the 45% rule. | ✓ VERIFIED | `scripts/bookkeeping_ratio.py --since 3d67d1c` → total 130, bookkeeping 54, ratio 41.54%, limit 45, pass. The qualification record carries the plan-time measurement (128/53 = 41.41%, pass). |
| 10 | The qualification record states the unobserved boundary and the measured post-change headless time and test count. | ✓ VERIFIED | `docs/qualification.md` "Phase 37 proof and closure delta" records count 61, build/CTest times, and the unobserved boundary (native/AppKit, Saturn hardware timing, retail/firmware/disc boot, other hosts/loads). |

**Score:** 10/10 truths verified (0 present, behavior-unverified)

### Required Artifacts

| Artifact | Expected | Status | Details |
| -------- | -------- | ------ | ------- |
| `tests/indexed_mutant_contract.py` | Copy-tree ladder, compile-failure control, owning-case check | ✓ VERIFIED | 365 lines; exists, substantive, registered and executed. |
| `CMakeLists.txt` | `indexed_mutant_contract` registration with measured timeout | ✓ VERIFIED | Registers CTest with `TIMEOUT 65` and `RESOURCE_LOCK vs_build_tree`; adds harness to the launch-guard file list. |
| `scripts/check.py` | Test in `REQUIRED`, `HEADLESS` and identity sets | ✓ VERIFIED | Present in all three; headless count is 61. |
| `tests/qualification_evidence_contract.py` | Deliberate 60 → 61 count and lock-group membership | ✓ VERIFIED | `len(HEADLESS),61`; `indexed_mutant_contract` in `vs_build_tree` and the real-set subset. |
| `scripts/indexed_frame_ppm.py` | Bounded RGB555 → P6 converter confined to `build/` | ✓ VERIFIED | Standard-library converter; rejects symlinks/outside paths, bounds the capture to 143,360 B, validates bit-15 clear, writes atomically. Used to produce the artifact. |
| `build/headless/evidence/indexed-frame.ppm` | Final PPM artifact | ✓ VERIFIED | 215,055 B, `P6`, build-local, git-ignored, untracked. |
| `docs/qualification.md` | Phase 37 delta with measured evidence and boundary | ✓ VERIFIED | Delta present with all required acceptance strings (count 61, 0x13d34bad, 222,649, 39,495, 505 B shortfall, PPM, ratio, boundary). |
| `build/headless/evidence/phase37-gates.json` | Measured gate/inventory evidence | ✓ VERIFIED | Present, consistent with independently re-measured values. |

### Key Link Verification

| From | To | Via | Status | Details |
| ---- | -- | --- | ------ | ------- |
| `tests/indexed_mutant_contract.py` | `tests/sprite_profile_contract.c` | owning TAP case names | WIRED | Matches `not ok N - <owning>`; all 16 rows resolved. |
| `tests/indexed_mutant_contract.py` | `src/core.c` | indexed/priority/clipping anchors | WIRED | `vdp1_command` anchors matched exactly; ladder passed. |
| `tests/indexed_mutant_contract.py` | `src/vdp2.c` | comparator/marker anchors | WIRED | `priority_sprite_wins`/marker anchors matched; ladder passed. |
| `CMakeLists.txt` | `tests/indexed_mutant_contract.py` | registered CTest against the confined build tree | WIRED | Test #60 runs and passes. |
| `scripts/indexed_frame_ppm.py` | `tests/original_indexed_game_contract.c` | `frame1.rgb555` capture input | WIRED | Capture SHA matches the guest contract's recorded frame1 hash. |
| `docs/qualification.md` | `scripts/bookkeeping_ratio.py` | 45% milestone-close rule | WIRED | Recorded 41.41% (live 41.54%), both pass. |
| `docs/qualification.md` | `tests/sprite_profile_contract.c` | `0x13d34bad` preservation digest | WIRED | Digest recorded and asserted by the passing case. |
| `docs/qualification.md` | `tests/installed_consumer.py` | 40,000 B guard / measured de-scope | WIRED | Exact measured numbers recorded and independently reproduced. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
| -------- | ------------- | ------ | ------------------ | ------ |
| `build/headless/evidence/indexed-frame.ppm` | RGB555 pixels | `indexed-frame-capture/frame1.rgb555` (143,360 B from the original indexed guest) | Yes — independently re-converted to the identical SHA-256 | ✓ FLOWING |
| `build/headless/evidence/phase37-gates.json` | gate/inventory metrics | live `check.sh` runs and `installed_consumer.py` | Yes — re-measured and matched | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| Headless gate, 61 tests | `./scripts/check.sh --headless` | pass; 61/61 run, 0 failed; CTest 24.85 s | ✓ PASS |
| Focused mutant ladder | `ctest --test-dir build/headless -R '^indexed_mutant_contract$'` | 1/1 passed in 10.96 s | ✓ PASS |
| Sanitizer gate, 61 tests | `./scripts/check.sh --headless --sanitize` | pass; 61/61 run, 0 failed; CTest 50.35 s | ✓ PASS |
| Independent PPM reproduction | `python3 -I scripts/indexed_frame_ppm.py --capture …/frame1.rgb555 --out …` | 215,055 B, SHA-256 `66bc543f…b272b8` equals artifact | ✓ PASS |
| Installed inventory | `python3 -B tests/installed_consumer.py --build-dir build/headless --no-native --inventory-only` | 221,037 / 262,144 B | ✓ PASS |
| Bookkeeping ratio | `python3 -B scripts/bookkeeping_ratio.py --since 3d67d1c` | 130 total, 54 bookkeeping, 41.54% < 45% | ✓ PASS |

### Probe Execution

SKIPPED — no probes are declared in the Phase 37 plans/context and this is not a migration/CLI-tooling phase.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ----------- | ----------- | ------ | -------- |
| QUAL-03 | 37-01 | Copy-tree mutant ladder falsifies each named rule with an owning assertion; compile failures/timeouts never count | ✓ SATISFIED | 16-row ladder over 11 rules, compile-failure control, passing focused CTest. |
| QUAL-04 | 37-02 | Final headless/sanitizer gates pass; preservation digests recorded; installed fit-or-de-scope; final PPM; unobserved boundary | ✓ SATISFIED | Both 61-test gates pass; `0x13d34bad`; exact de-scope; 215,055 B PPM; qualification delta. |

No orphaned requirements: both IDs map to Phase 37 and are claimed by the plans.

### Anti-Patterns Found

None. No `TBD`/`FIXME`/`XXX`, `TODO`/`HACK`/`PLACEHOLDER`, empty implementations or hardcoded-empty data in the phase-modified files. The phase diff touches no `src/`/`include/` file, no native/AppKit file and no dependency manifest; no product bound literal changed.

### Human Verification Required

None. All phase truths are behavioral and were exercised by the gates run in this verification. The visual appearance of the PPM is explicitly presentation-only and makes no correctness claim; native/AppKit, hardware timing and retail boot are stated as the unobserved boundary, not a phase deliverable.

### Gaps Summary

No gaps. The frozen source (no `src/`/`include/` change since `f6e8f4f`) passes the 61-test headless and sanitizer gates, the sixteen-row mutant ladder with its compile-failure control, the `0x13d34bad` profiles 1-7 preservation digest, the exact installed de-scope, and produces the independently reproducible 215,055-byte final PPM. The qualification record states the unobserved boundary and the measured post-change time/count.

### Deviations and Residual Risks

- **Bookkeeping ratio drift:** the record carries the plan-time measurement (128 total / 53 bookkeeping = 41.41%); the live re-measure after subsequent planning-only commits is 130/54 = 41.54%. Both are below the 45% limit.
- **Sanitizer flake at plan time:** the plan recorded one authorized retry after the known pre-existing load-sensitive `original_graphics_game_contract` timed out. The independent verification run passed all 61 tests on the first attempt.
- **Task 2 has no tracked commit:** its only output is build-local, git-ignored evidence; force-adding it is prohibited. The evidence is present on disk and consistent with the record.
- **Ladder scope:** the ladder re-proves owning assertions against copied sources only; it does not exercise native/AppKit, Saturn hardware timing or retail boot.
- **Owning-case coupling:** a future contract case rename must update the row's `owning` field in lockstep.
- **Capture provenance:** the PPM derives from a build-local guest capture; its SHA matches the original indexed guest contract's recorded frame1 hash, so the provenance is reproducible while that evidence tree exists.

**Unobserved boundary:** native/AppKit behavior, Saturn hardware timing, retail/firmware/disc boot, and other hosts/host loads. The headless evidence above is non-canonical and makes no claim for any of them.

---

_Verified: 2026-12-10T13:42:27Z_
_Verifier: Claude (gsd-verifier)_
