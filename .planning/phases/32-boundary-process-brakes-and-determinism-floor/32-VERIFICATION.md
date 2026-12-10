---
phase: 32-boundary-process-brakes-and-determinism-floor
verified: 2026-12-10T05:20:26Z
status: passed
score: 14/14 must-haves verified
covered_files: [".planning/phases/32-boundary-process-brakes-and-determinism-floor/32-01-PLAN.md", ".planning/phases/32-boundary-process-brakes-and-determinism-floor/32-01-SUMMARY.md", ".planning/phases/32-boundary-process-brakes-and-determinism-floor/32-02-PLAN.md", ".planning/phases/32-boundary-process-brakes-and-determinism-floor/32-02-SUMMARY.md", ".planning/phases/32-boundary-process-brakes-and-determinism-floor/32-03-PLAN.md", ".planning/phases/32-boundary-process-brakes-and-determinism-floor/32-03-SUMMARY.md", "CMakeLists.txt", "docs/api-contract.md", "docs/libfuturo-fit.md", "docs/qualification.md", "include/virtuasaturn/core.h", "scripts/bookkeeping_ratio.py", "scripts/build_sh2_kernels.py", "scripts/check.py", "scripts/verification_fingerprint.py", "src/core.c", "src/headless.c", "src/vdp2.c", "src/vdp2.h", "tests/core_determinism_lint.py", "tests/determinism_replay.py", "tests/execution_overflow.c", "tests/fault_history_contract.c", "tests/headless_record.py", "tests/original_tile_game_contract.c", "tests/original_tile_game_runner.py", "tests/process_brakes_contract.py", "tests/profile6_mutant_contract.py", "tests/profile_contract.c", "tests/qualification_evidence_contract.py", "tests/scu_raster_contract.c", "tests/tile_plane_contract.c", "tests/tracer_record.py"]
covered_digest: "v4:sha256:e66624913275d565c50661e255a82cd6094068035334b573314f02977ad3f950"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 14/14
  gaps_closed: []
  gaps_remaining: []
  regressions: []
  note: "Re-run because the covered source changed after the CR-01/WR-01..WR-07 code-review fixes; the prior report was written at dcb0a8c. This report verifies HEAD 05d9d21."
---

# Phase 32: Boundary, process brakes and determinism floor Verification Report

**Phase Goal:** Close v1.6's owed audits and contract drift and land the process and determinism floor, so every later phase rests on a repeatable headless baseline with no graphics behavior change.
**Verified:** 2026-12-10T05:20:26Z (HEAD `05d9d21f5679c0464fb4bd11287943424c79bbf9`)
**Status:** passed
**Re-verification:** Yes — after the code-review fix commits `a3abacd`..`05d9d21`

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | Every owed v1.6 security and Nyquist audit for Phases 28-31 is closed or re-dispositioned with a stated reason | ✓ VERIFIED | `.planning/milestones/v1.6-AUDIT-CLOSURE.md` has `## Phase 28/29/30/31` at `:40,54,70,84`; each carries both `security_audit:` and `nyquist:` (`:42/49,56/63,72/79,86/94`). `docs/qualification.md:2369` links the record. |
| 2 | Profile-7 public rows corrected, all five profile-7 offsets refused on profiles 3-6, PNCN0 admission/render coupled, orphan CRAM decode has a caller, tile fixture recipe validated, no graphics change | ✓ VERIFIED | `docs/api-contract.md`: `VS_PROFILE_DIRECT_LOAD_SH2_TILE` ×1, "direct-load profiles 3, 4, 5, 6 and 7" ×3, "profiles 6 and 7" ×1. `tests/tile_plane_contract.c:112-123,384-389` refuse `0x030,0x03a,0x040,0x042,0x0e4`. `src/vdp2.h:24-27` macros + `_Static_assert`; `src/core.c:416` uses `VS_VDP2_ADMITTED_PNCN0`; `src/vdp2.c:161,172-174` uses the supplement and `vs_vdp2_cram_decode`, recomposed as `((b&0x1f)<<10)|((g&0x1f)<<5)|(r&0x1f)` (byte-identical to `& 0x7fff`). `scripts/build_sh2_kernels.py:362,2325,2423-2427` recipe/identity controls + `reject_changed_recipe`/`reject_malformed_tool_identity`. |
| 3 | The v1.7 baseline HEAD, headless/native counts and installed payload are recorded, and no product time/size/tick bound is raised | ✓ VERIFIED | `32-BASELINE.md:12,24,35-38,44-52` records execution HEAD `6591f07`, pre-plan `5e0ae49`, 51/7/58, 221,037 of 262,144 B (41,107 free, 1,107 slack). Bounds unchanged: `scripts/check.py:71-72` (300/58), `src/sh2_run.c:39` (200,000), `tests/installed_consumer.py:26` (262,144). `git diff 5e0ae49..HEAD` shows no change to those bound literals. |
| 4 | Two fresh headless processes produce identical frame/PCM/CPU/interrupt digests; a one-byte mutation twin is rejected | ✓ VERIFIED | `tests/determinism_replay.py` runs tile/audio/interrupt contracts twice via fresh `collect()` children, requires byte-identical stdout and equal four digests, then rejects a one-byte-flipped twin. `ctest -R '^determinism_replay$'` → Passed 0.19 s (behavioral). |
| 5 | The no-mutable-globals lint fails on writable file-scope data and on host clock/entropy/thread/float/atomic symbols in the core | ✓ VERIFIED | `tests/core_determinism_lint.py:40-66` `MUTABLE_TYPES = bBdDCGgVv` (+`Ss` off Darwin), `GENERATED_SYMBOL_RE` narrow, `CORE_HEADERS` + extended `HOST_TOKENS`; `self_test()` classifies `_source_global`, `_common_var`, `_weak_object` as mutable. Direct run against both archives: plain exit 0, sanitizer exit 0 (see Behavioral Spot-Checks). |
| 6 | The tile+interrupt path is partition-invariant and the time units are named, versioned and tabulated per profile | ✓ VERIFIED | `tests/original_tile_game_contract.c` regular 4096-tick vs irregular 1/17/211/997/4096 chunks; runner requires identical frames/scroll/vblank. `include/virtuasaturn/core.h:25` `VS_TIME_MODEL_VERSION=1`, fields at `:253,298,385`; set in `src/core.c:761,799,913`; table at `docs/api-contract.md:455-458`. `ctest -R '^original_tile_game_contract$'` → Passed (in the 56-test gate). |
| 7 | A fixed-size fault stage/event ring is public, queryable and printed in the headless JSON; harness self-tests run in the headless gate | ✓ VERIFIED | `include/virtuasaturn/core.h` types + getter; `src/core.c:583-616` (8-entry oldest-overwritten append), `:1024-1038` (zero-init getter copy); `src/headless.c` prints `fault_history`. `tests/fault_history_contract.c:90-140` asserts zero copy, tail zeroing, CPU data fault `pc_valid=1`, and device `GRAPHICS_COMMAND` `pc_valid=0`/`pc=0`/`stage=GRAPHICS`; `tests/scu_raster_contract.c:1653-1672` nine-appends keeps last eight. `launch_guard_self_test` registered in the headless set. |
| 8 | Planning prose is excluded from the project verification digest, which keeps a separate plan digest | ✓ VERIFIED | `scripts/verification_fingerprint.py:20-38,41-63,66-90`; `--self-test` → `self-test: pass` (covered change moves only `covered_digest`; plan change moves only `plan_digest`; `.planning/` path refused). |
| 9 | Retries are diagnosis-bounded, gate records carry an opaque run ID plus commit SHA and measured elapsed, and STATE remains a short digest with history archived | ✓ VERIFIED | `.planning/AUTONOMY.md:339-340` ("diagnosis names the failure cause", "hard ceiling and never the stop rule"). `scripts/check.py:373-387` (`invocation_id`, `git -C ROOT rev-parse HEAD`, `source_dirty`, `source_status_sha256`), `VS_CHECK_RUN_ID` in the headless children. `.planning/STATE.md` 74 lines; links `milestones/state-archive-2026-12.md` at `:21,46,66`. Live headless record: `invocation_id=60628e28…`, `commit_sha=05d9d21`, `source_dirty=false`. `ctest -R '^process_brakes_contract$'` → Passed. |
| 10 | The milestone-wide bookkeeping ratio is measured and recorded with the 45% milestone-close rule stated | ✓ VERIFIED | `scripts/bookkeeping_ratio.py` classifier + `--self-test`; `32-PROCESS-BRAKES.md:28-41` records 9/18 = 50.00% at `a6119e2` and the phase-window 5/14 = 35.71%, with the 45% gate evaluated at milestone close. Live run at HEAD `05d9d21`: **12/32 = 37.5%**, `status: pass` (below 45%). The recorded 50.00% remains truthful for its commit; current HEAD satisfies the rule. |
| 11 | Stale build trees are pruned while the headless, sanitizer and SH toolchain trees are kept, with the before/after measured | ✓ VERIFIED | `32-PROCESS-BRAKES.md:43-91` records 2.5G → 2.2G and each removed directory. Keep-set present: `build/headless`, `build/headless-sanitize`, `build/research-sh2-gcc`, `build/research-sh2-toolchain`; `du -sh build` → 2.2G. |
| 12 | `docs/libfuturo-fit.md` reflects the current pinned header and records the four extension requests, with no dependency or adapter added | ✓ VERIFIED | `docs/libfuturo-fit.md:5-8,13-20,31-46` cites `c5d5304` and records RGB555 video, Saturn tick/time, richer input and multi-span/disc media as proposals. `CMakeLists.txt` has 0 `libfuturo` references; no package manifest changed (`git diff 5e0ae49..HEAD` empty for package.json/pyproject/Cargo/go.mod). |
| 13 | Profiles 1-7 behavior and digests are preserved except deliberate identity/test-literal updates | ✓ VERIFIED | `git diff 5e0ae49..HEAD -- src tests` contains no changed 64-hex digest literal. The fix range `dcb0a8c..HEAD` touches only `src/core.c` (fault-ring validity, 9+/5-); no profile dispatch or `copy_fault_to_result` change. The 56-test headless gate (including the preservation contracts) passes. |
| 14 | The phase is headless-only with no native/AppKit change | ✓ VERIFIED | `git diff --stat 5e0ae49..HEAD -- src/host tests/appkit_background_smoke.m tests/appkit_host_runner.py tests/appkit_audio_smoke.m` is empty. The gate record lists the 7 native tests as not run; no `--native` run was performed. |

**Score:** 14/14 truths verified (0 present, behavior-unverified)

### Deferred Items

None. Every Phase 32 success criterion is in scope for this phase.

### Advisory (New Scope, Unevidenced)

None. The re-run found no unevidenced new-scope concern.

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `.planning/milestones/v1.6-AUDIT-CLOSURE.md` | Per-phase v1.6 security/Nyquist closure | ✓ VERIFIED | Four `## Phase 2x` sections, each with both fields; linked from `docs/qualification.md:2369`. |
| `32-BASELINE.md` | Baseline HEAD, counts, payload | ✓ VERIFIED | 6591f07 / 5e0ae49, 51/7/58, 221,037 of 262,144 B. |
| `docs/api-contract.md` | Corrected profile-7 rows + time table + fault-history contract | ✓ VERIFIED | Five rows corrected; tick-to-frame table `:455-458`; Typed fault history section `:243-262`. |
| `tests/tile_plane_contract.c` | Five-offset refusal loop | ✓ VERIFIED | `:112-123,384-389`; passes. |
| `src/vdp2.h` / `src/vdp2.c` / `src/core.c` | PNCN0 macros, decode caller, admission use | ✓ VERIFIED | `vdp2.h:24-27`, `vdp2.c:161,172-174`, `core.c:416`. |
| `scripts/build_sh2_kernels.py` | Recipe and tool-identity validation | ✓ VERIFIED | `ORIGINAL_TILE_GAME_RECIPE` + `reject_changed_recipe` / `reject_malformed_tool_identity`. |
| `tests/determinism_replay.py` | Two-process replay + twin | ✓ VERIFIED | Passes 0.19 s; twin rejected. |
| `tests/core_determinism_lint.py` | No-mutable-globals lint | ✓ VERIFIED | Passes on plain and sanitizer archives. |
| `tests/fault_history_contract.c` | Public fault ring contract | ✓ VERIFIED | Passes; device `pc_valid=0`, tail zeroing. |
| `include/virtuasaturn/core.h` | Versioned time model + fault types | ✓ VERIFIED | `VS_TIME_MODEL_VERSION`, ring types, getter. |
| `tests/original_tile_game_contract.c` | Regular/irregular partitions | ✓ VERIFIED | `--partition` mode; passes. |
| `scripts/verification_fingerprint.py` | covered_digest + plan_digest | ✓ VERIFIED | Self-test passes. |
| `scripts/bookkeeping_ratio.py` | 45% classifier | ✓ VERIFIED | Self-test passes; 37.5% at HEAD. |
| `tests/process_brakes_contract.py` | Observable brake contract | ✓ VERIFIED | Passes. |
| `32-PROCESS-BRAKES.md` | Recorded brakes + prune | ✓ VERIFIED | Contains 45%, measurement, before/after. |
| `docs/libfuturo-fit.md` | Pinned-header fit + four requests | ✓ VERIFIED | c5d5304, RGB555, Saturn tick, richer input, multi-span. |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `tests/tile_plane_contract.c` | `src/core.c` | public register window refuses five profile-7 offsets on profiles 3-6 | ✓ WIRED | Loop asserts `DATA_RANGE` at each offset; passes. |
| `scripts/build_sh2_kernels.py` | `tests/fixtures/original-tile-game/manifest.json` | builder validates `recipe` against `ORIGINAL_TILE_GAME_RECIPE` | ✓ WIRED | `:2325`; manifest equals the constant. |
| `src/vdp2.c` | `src/vdp2.h` | render uses admitted supplement + CRAM decode | ✓ WIRED | `:161,172-174`. |
| `tests/determinism_replay.py` | `src/core.c` | two fresh processes produce the four digests | ✓ WIRED | Passes. |
| `tests/core_determinism_lint.py` | core archive/headers | archive symbol table + source/header scan | ✓ WIRED | Passes both archives. |
| `tests/fault_history_contract.c` | `src/core.c` | `record_fault` appends; getter copies | ✓ WIRED | Passes; device/CPU validity agree. |
| `src/headless.c` | `include/virtuasaturn/core.h` | diagnostic/tracer JSON prints fault history | ✓ WIRED | `fault_history` printed; validators require it. |
| `scripts/verification_fingerprint.py` | phase VERIFICATION.md | emits `covered_digest`/`plan_digest` | ✓ WIRED | `covered_digest` written to this report. |
| `tests/process_brakes_contract.py` | `scripts/check.py` | asserts `invocation_id`/`commit_sha`/`VS_CHECK_RUN_ID` | ✓ WIRED | Passes. |
| `scripts/bookkeeping_ratio.py` | `32-PROCESS-BRAKES.md` | measured ratio recorded | ✓ WIRED | 50.00% at a6119e2; 37.5% at HEAD. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| `src/headless.c` fault record | `fault_history` | `vs_instance_fault_history_get` → `instance->fault_events` written by `record_fault` | Yes — the tracer guest-fault control pins the exact history entry | ✓ FLOWING |
| `tests/determinism_replay.py` digests | frame/PCM/CPU/interrupt | two live child processes | Yes — byte-compared, twin rejected | ✓ FLOWING |
| `scripts/bookkeeping_ratio.py` | ratio | `git log --no-merges --name-only` | Yes — 12/32 at HEAD | ✓ FLOWING |
| `tests/core_determinism_lint.py` | data symbols | `nm` on the built core archive | Yes — zero non-generated writable symbols on both archives | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Full headless gate | `./scripts/check.sh --headless` | `pass`; 56 tests; `commit_sha=05d9d21`, `source_dirty=false`; ctest 13.80 s | ✓ PASS |
| Determinism replay | `ctest --test-dir build/headless -R '^determinism_replay$'` | Passed 0.19 s; twin rejected | ✓ PASS |
| No-mutable-globals lint (plain) | `python3 -B tests/core_determinism_lint.py --archive build/headless/libvirtuasaturn.a --source-dir .` | PASS (exit 0) | ✓ PASS |
| No-mutable-globals lint (sanitizer) | same against `build/headless-sanitize/libvirtuasaturn.a` | PASS (exit 0); only generated names filtered | ✓ PASS |
| Fault-history contract | `ctest --test-dir build/headless -R '^fault_history_contract$'` | Passed | ✓ PASS |
| Process brakes contract | `ctest --test-dir build/headless -R '^process_brakes_contract$'` | Passed 0.07 s | ✓ PASS |
| Focused sanitizer selection | `ctest --test-dir build/headless-sanitize -R '^(core_determinism_lint\|fault_history_contract\|headless_diagnostic_record\|headless_tracer_record\|process_brakes_contract\|scu_raster_contract\|graphics_profile_contract)$'` (inspected with `ctest -N` first) | 7/7 passed, 4.31 s | ✓ PASS |
| Fingerprint self-test | `python3 -B scripts/verification_fingerprint.py --self-test` | `self-test: pass` | ✓ PASS |
| Bookkeeping measurement | `python3 -B scripts/bookkeeping_ratio.py --since 3d67d1c --limit 45` | 12/32 = 37.5%, `status: pass` | ✓ PASS |

### Probe Execution

N/A — no `scripts/*/tests/probe-*.sh` or phase-declared probes. The acceptance surface is the headless CTest gate.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| BOUND-01 | 32-01 | v1.6 security/Nyquist audits closed or re-dispositioned | ✓ SATISFIED | Truth 1. |
| BOUND-02 | 32-01 | Profile-7 rows + cheap folds corrected, no behavior change | ✓ SATISFIED | Truths 2, 13. |
| BOUND-03 | 32-02 | Two-process digests + twin, lint, versioned time units | ✓ SATISFIED | Truths 4-6. |
| BOUND-04 | 32-01 | Baseline HEAD/counts/payload, no bound raised | ✓ SATISFIED | Truth 3. |
| BOUND-05 | 32-03 | Process brakes observable | ✓ SATISFIED | Truths 8-10 (bookkeeping now 37.5% at HEAD). |
| BOUND-06 | 32-03 | LibFuturo fit refresh, no dependency/adapter | ✓ SATISFIED | Truth 12. |

No ORPHANED requirements: all six BOUND IDs appear in the plans' `requirements` fields (`32-01:21`, `32-02:26`, `32-03:19`) and map to this phase in `REQUIREMENTS.md:89-94`.

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
|-----------|-----------|--------|---------|----------|-----------------|---------|
| `tests/determinism_replay.py` | BOUND-03 | Yes | 0 | No (fresh processes) | Behavioral (byte-identical + twin rejection) | ✓ |
| `tests/core_determinism_lint.py` | BOUND-03 | Yes | 0 | No | Behavioral (real archive + header scan, self-test) | ✓ |
| `tests/fault_history_contract.c` | BOUND-03 | Yes | 0 | No | Behavioral (ring order + refusal storage + device validity) | ✓ |
| `tests/original_tile_game_contract.c` | BOUND-03 | Yes | 0 | No (independent oracle) | Behavioral (partition equality) | ✓ |
| `tests/process_brakes_contract.py` | BOUND-05 | Yes | 0 | No | Value (grep + self-tests) | ✓ |
| `tests/tile_plane_contract.c` | BOUND-02 | Yes | 0 | No | Behavioral (typed fault at each offset) | ✓ |

**Disabled tests on requirements:** 0. **Circular patterns detected:** 0. **Insufficient assertions:** 0.

### Decision Coverage

No trackable decisions in CONTEXT.md (`check.decision-coverage-verify` → `skipped: true, reason: "no trackable decisions"`). The approved-scope bullets (headless-only, no bound raised, profiles 1-7 preserved, docs-only LibFuturo, process brakes) are all reflected in the plans, summaries and the evidence above.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| — | — | None in Phase 32 code/tests | — | No `TBD`/`FIXME`/`XXX` in any phase-changed non-planning file; no placeholder/TODO/stub in the new tests or scripts. `TBD` matches are confined to `.planning/ROADMAP.md` future-phase plan placeholders (Phases 33-37), which is planning prose. |

### Deviations (documented, not silent)

1. **Bookkeeping ratio recorded as 50.00% at `a6119e2`.** `32-PROCESS-BRAKES.md:36-41` records the milestone-wide figure truthfully and states the 45% gate is evaluated at milestone close, not per phase. At the verified HEAD `05d9d21` the live measurement is **12/32 = 37.5%**, so the current tree already satisfies the literal "below 45%" clause; the record's 50.00% is a truthful historical measurement, not a silent weakening. The milestone-close re-check (Phase 37) still applies.
2. **Registry-listing content bound moved 60,000 → 65,536.** `tests/qualification_evidence_contract.py:783-785` documents the reason (four mandated Phase 32 tests; half the 128 KiB collector stream cap). This is a test-harness content bound, not a product time/size/tick bound; the 300 s headless, 58 s canonical, 200,000-tick and 262,144 B installed bounds are unchanged.
3. **Registry contract derives the headless selection from the unfiltered listing (IN-01).** `tests/qualification_evidence_contract.py:1043-1054` filters the 128 KiB unfiltered registry rather than re-decoding a second filtered `-R` listing that can exceed the shared 64 KiB collector cap. The gate itself still validates the real filtered selection (`scripts/check.py:394-396`); the re-review accepted this as a test-strength trade-off, not a product defect.
4. **Whole-instance snapshot test gained the new ring fields.** `tests/execution_overflow.c:408-409` records the single expected fault event at the fault tick because the ring is part of the production instance; no behavior assertion was weakened.
5. **`--interaction` schema-2 record key set unchanged.** `git diff 5e0ae49..HEAD -- tests/interaction_record.py` is empty; only the tracer exact-key set gained `fault_history`.
6. **Interrupt replay is a short fault path (IN-07).** The `0xaffe` image is a two-byte self-branch that faults `DATA_RANGE` at tick 2; the `determinism_replay` docstring now states this explicitly (`tests/determinism_replay.py:11-13`). The two-process equality claim is unaffected.

### Residual Risks

- All evidence is headless and non-canonical. The full sanitizer gate was not run end-to-end; the focused changed-test sanitizer selection passes 7/7. The pre-existing load-sensitive `original_graphics_game_contract` 10 s child caveat from the v1.6 audit still applies.
- The CPU/interrupt replay exercises a 2-tick fault path, so it proves cross-process identity on a short path rather than a sustained interrupt workload.
- The fault ring keeps only the newest eight events by design; longer fault sequences are truncated.
- The milestone-wide bookkeeping ratio was 50.00% at `a6119e2`; it is 37.5% at the verified HEAD and must stay at or below 45% through milestone close.
- IN-R1 (re-review, non-blocking): the lint's `_.str`/`___const` regex alternatives do not match the real `l_`-prefixed Mach-O names; harmless today because Mach-O reports those read-only `__const` symbols as type `s`, which is excluded on Darwin.
- IN-R2 (re-review, non-blocking): `source_status_sha256` digests the status listing, not the built source content; `source_dirty` fully addresses the misattribution risk for a clean-tree gate.
- The build prune removed `build/native` and `build/sanitize`; rebuilding them costs time and loses no tracked source, evidence or toolchain.

### Unobserved Boundary

Native/AppKit behavior, Saturn hardware timing, retail/firmware/disc boot, other hosts and other host loads remain unobserved. Canonical mode and the full sanitizer gate were not re-run. No claim is made that the in-process C API is a security boundary or sandbox for hostile in-process code.

### Human Verification Required

N/A — infrastructure/foundation phase with no user-facing elements. All acceptance criteria are verifiable programmatically, every behavior-dependent truth has a passing behavioral test, and no truth is left behavior-unverified.

### Gaps Summary

None. All 14 must-have truths are verified, all artifacts are substantive and wired, the headless gate passes 56/56 at HEAD `05d9d21`, and the focused sanitizer selection passes 7/7 including `core_determinism_lint` on the sanitizer archive (CR-01 closed). WR-01..WR-07 are closed and observed in the current source. The only ROADMAP deviation is the bookkeeping ratio, which is explicitly recorded and now measures 37.5% at the verified HEAD.

---

_Verified: 2026-12-10T05:20:26Z_
_Verifier: Claude (gsd-verifier)_
