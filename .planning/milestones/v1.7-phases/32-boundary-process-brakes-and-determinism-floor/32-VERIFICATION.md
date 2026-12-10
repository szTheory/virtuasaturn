---
phase: 32-boundary-process-brakes-and-determinism-floor
verified: 2026-12-10T05:32:12Z
status: passed
score: 14/14 must-haves verified
covered_files: [".planning/phases/32-boundary-process-brakes-and-determinism-floor/32-01-PLAN.md", ".planning/phases/32-boundary-process-brakes-and-determinism-floor/32-01-SUMMARY.md", ".planning/phases/32-boundary-process-brakes-and-determinism-floor/32-02-PLAN.md", ".planning/phases/32-boundary-process-brakes-and-determinism-floor/32-02-SUMMARY.md", ".planning/phases/32-boundary-process-brakes-and-determinism-floor/32-03-PLAN.md", ".planning/phases/32-boundary-process-brakes-and-determinism-floor/32-03-SUMMARY.md", "CMakeLists.txt", "docs/api-contract.md", "docs/libfuturo-fit.md", "docs/qualification.md", "include/virtuasaturn/core.h", "scripts/bookkeeping_ratio.py", "scripts/build_sh2_kernels.py", "scripts/check.py", "scripts/verification_fingerprint.py", "src/core.c", "src/headless.c", "src/vdp2.c", "src/vdp2.h", "tests/core_determinism_lint.py", "tests/determinism_replay.py", "tests/execution_overflow.c", "tests/fault_history_contract.c", "tests/headless_record.py", "tests/original_tile_game_contract.c", "tests/original_tile_game_runner.py", "tests/process_brakes_contract.py", "tests/profile6_mutant_contract.py", "tests/profile_contract.c", "tests/qualification_evidence_contract.py", "tests/scu_raster_contract.c", "tests/tile_plane_contract.c", "tests/tracer_record.py"]
covered_digest: "v4:sha256:cc765bc7fdc0525e48b95fc06e660679a7bad93f35b06b4836ded2123cc0e032"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 14/14
  gaps_closed: []
  gaps_remaining: []
  regressions: []
  note: "Regenerated after the Nyquist audit added check_phase_evidence() to tests/process_brakes_contract.py at commit 3811129, which made the prior covered_digest stale. This report verifies HEAD 3811129; the new guard passes and is non-vacuous (four mutations fail, unmodified passes)."
deferred:
  - truth: "Milestone-wide bookkeeping stays below 45% of commits, enforced by a live gate"
    addressed_in: "Phase 37"
    evidence: "ROADMAP Phase 37 closure and 32-VALIDATION.md G1: run scripts/bookkeeping_ratio.py at milestone close; the 45% rule is milestone-wide, not per phase. Live measurement at HEAD 3811129 is 13/34 = 38.24%, status pass; no gate asserts it continuously."
---

# Phase 32: Boundary, process brakes and determinism floor Verification Report

**Phase Goal:** Close v1.6's owed audits and contract drift and land the process and determinism floor, so every later phase rests on a repeatable headless baseline with no graphics behavior change.
**Verified:** 2026-12-10T05:32:12Z (HEAD `381112973cb401131f23956688b70ed4bd275a76`)
**Status:** passed
**Re-verification:** Yes — regenerated after the Nyquist audit's `check_phase_evidence()` guard landed; prior report verified `05d9d21`.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | Every owed v1.6 security and Nyquist audit for Phases 28-31 is closed or re-dispositioned with a stated reason | ✓ VERIFIED | `.planning/milestones/v1.6-AUDIT-CLOSURE.md` has `## Phase 28/29/30/31`, each with `security_audit:` and `nyquist:`; `tests/process_brakes_contract.py::check_phase_evidence` now asserts the four headings and both fields; `docs/qualification.md:2369` links the record. |
| 2 | Profile-7 public rows corrected, all five profile-7 offsets refused on profiles 3-6, PNCN0 admission/render coupled, orphan CRAM decode has a caller, tile fixture recipe validated, no graphics change | ✓ VERIFIED | `docs/api-contract.md`: `VS_PROFILE_DIRECT_LOAD_SH2_TILE` ×1, "direct-load profiles 3, 4, 5, 6 and 7" ×3, "profiles 6 and 7" ×1. `tests/tile_plane_contract.c:450-475` refuses `0x030,0x03a,0x040,0x042,0x0e4`; `src/vdp2.h:24-27` macros + `_Static_assert`; `src/core.c:416` uses `VS_VDP2_ADMITTED_PNCN0`; `src/vdp2.c:161,172-174` uses the supplement and `vs_vdp2_cram_decode`, recomposed as `((b&0x1f)<<10)|((g&0x1f)<<5)|(r&0x1f)` (byte-identical to `& 0x7fff`). `scripts/build_sh2_kernels.py:362-392,2325,2423-2427,2585-2593` recipe/identity controls; manifest recipe equals `ORIGINAL_TILE_GAME_RECIPE` (checked programmatically). |
| 3 | The v1.7 baseline HEAD, headless/native counts and installed payload are recorded, and no product time/size/tick bound is raised | ✓ VERIFIED | `32-BASELINE.md` records execution HEAD `6591f07`, pre-plan `5e0ae49`, 51/7/58, 221,037 of 262,144 B (41,107 free, 1,107 slack). Bounds unchanged: `scripts/check.py:71-72` (300/58), `src/sh2_run.c:39` (200,000), `tests/installed_consumer.py:26` (262,144). `check_phase_evidence` asserts the baseline rows and each live bound literal; `git diff 5e0ae49..HEAD` shows no bound-literal change. |
| 4 | Two fresh headless processes produce identical frame/PCM/CPU/interrupt digests; a one-byte mutation twin is rejected | ✓ VERIFIED | `tests/determinism_replay.py` runs tile/audio/interrupt contracts twice via fresh `collect()` children, requires byte-identical stdout and equal four digests, then rejects a one-byte-flipped twin (`:130-134`). `ctest -R '^determinism_replay$'` → Passed 0.13 s (behavioral). |
| 5 | The no-mutable-globals lint fails on writable file-scope data and on host clock/entropy/thread/float/atomic symbols in the core | ✓ VERIFIED | `tests/core_determinism_lint.py:29-66` `MUTABLE_TYPES = bBdDCGgVv` (+`Ss` off Darwin), narrow `GENERATED_SYMBOL_RE`, `CORE_HEADERS` + extended `HOST_TOKENS`; `self_test()` classifies `_source_global`, `_common_var`, `_weak_object` as mutable. Direct run against both archives: plain exit 0, sanitizer exit 0. |
| 6 | The tile+interrupt path is partition-invariant and the time units are named, versioned and tabulated per profile | ✓ VERIFIED | `tests/original_tile_game_contract.c` regular 4096-tick vs irregular 1/17/211/997/4096 chunks; runner requires identical frames/scroll/vblank. `include/virtuasaturn/core.h:25` `VS_TIME_MODEL_VERSION=1`, fields at `:253,298,385`; set in `src/core.c:761,799,913`; asserted in `tests/profile_contract.c:265-286`; table at `docs/api-contract.md:445-458`. `ctest -R '^original_tile_game_contract$'` → Passed 0.42 s. |
| 7 | A fixed-size fault stage/event ring is public, queryable and printed in the headless JSON; harness self-tests run in the headless gate | ✓ VERIFIED | `include/virtuasaturn/core.h:184-203,495` types + getter; `src/core.c:583-616` (8-entry oldest-overwritten append), `:1024-1038` (zero-init getter copy); `src/headless.c` prints `fault_history`. `tests/fault_history_contract.c:90-140` asserts zero copy, tail zeroing, CPU data fault `pc_valid=1`, device `GRAPHICS_COMMAND` `pc_valid=0`/`pc=0`/`stage=GRAPHICS`; `tests/scu_raster_contract.c:1653-1672` nine-appends keeps last eight. `launch_guard_self_test` registered in the headless set. `ctest` → fault_history_contract Passed, scu_raster_contract Passed. |
| 8 | Planning prose is excluded from the project verification digest, which keeps a separate plan digest | ✓ VERIFIED | `scripts/verification_fingerprint.py:20-90`; `--self-test` → `self-test: pass` (covered change moves only `covered_digest`; plan change moves only `plan_digest`; `.planning/` path refused). |
| 9 | Retries are diagnosis-bounded, gate records carry an opaque run ID plus commit SHA and measured elapsed, and STATE remains a short digest with history archived | ✓ VERIFIED | `.planning/AUTONOMY.md` ("diagnosis names the failure cause", "hard ceiling and never the stop rule"). `scripts/check.py:71-72,216-218,373-401,412-414` (`invocation_id`, `git -C ROOT rev-parse HEAD`, `source_dirty`, `source_status_sha256`, `VS_CHECK_RUN_ID`). `.planning/STATE.md` is 79 lines (<80) and links `milestones/state-archive-2026-12.md` at `:25,50,70`. Live headless record: `invocation_id=021114f8…`, `commit_sha=3811129`, `source_dirty=true` (planning docs only — see Deviations). |
| 10 | The milestone-wide bookkeeping ratio is measured and recorded with the 45% milestone-close rule stated | ✓ VERIFIED | `scripts/bookkeeping_ratio.py` classifier + `--self-test`; `32-PROCESS-BRAKES.md:28-41` records 9/18 = 50.00% at `a6119e2` and the phase-window 5/14 = 35.71%, with the 45% gate evaluated at milestone close. Live run at HEAD `3811129`: **13/34 = 38.24%**, `status: pass` (below 45%). Enforcement at milestone close is deferred to Phase 37 (see Deferred Items). |
| 11 | Stale build trees are pruned while the headless, sanitizer and SH toolchain trees are kept, with the before/after measured | ✓ VERIFIED | `32-PROCESS-BRAKES.md:43-91` records 2.5G → 2.2G and each removed directory. Keep-set present: `build/headless`, `build/headless-sanitize`, `build/research-sh2-gcc`, `build/research-sh2-toolchain`. |
| 12 | `docs/libfuturo-fit.md` reflects the current pinned header and records the four extension requests, with no dependency or adapter added | ✓ VERIFIED | `docs/libfuturo-fit.md:5-8,13-20,31-46` cites `c5d5304` and records RGB555 video, Saturn tick/time, richer input and multi-span/disc media as proposals. `CMakeLists.txt` has 0 `libfuturo` references; `check_phase_evidence` asserts the five fit tokens and the absent dependency. No package manifest changed. |
| 13 | Profiles 1-7 behavior and digests are preserved except deliberate identity/test-literal updates | ✓ VERIFIED | `git diff 5e0ae49..HEAD -- src tests` contains no changed 64-hex digest literal. The 56-test headless gate (including the preservation contracts) passes; no profile dispatch or `copy_fault_to_result` change in the fix range. |
| 14 | The phase is headless-only with no native/AppKit change | ✓ VERIFIED | `git diff --stat 5e0ae49..HEAD -- src/host tests/appkit_background_smoke.m tests/appkit_host_runner.py tests/appkit_audio_smoke.m` is empty. The gate record lists the 7 native tests as not run; no `--native` run was performed. |

**Score:** 14/14 truths verified (0 present, behavior-unverified)

### ROADMAP Success Criteria

| # | ROADMAP criterion | Status | Truths / evidence |
|---|-------------------|--------|-------------------|
| 1 | v1.6 audits closed or re-dispositioned; profile-7 rows and cheap folds corrected with no behavior change | ✓ COVERED | Truths 1, 2, 13; security 15/15 closed; `check_phase_evidence()` guards the closure and contract rows. |
| 2 | Two fresh processes identical frame/PCM/CPU/interrupt digests; one-byte twin fails; lint passes; time units named/versioned/tabulated | ✓ COVERED | Truths 4, 5, 6; all behavioral tests pass; lint passes on plain and sanitizer archives. |
| 3 | v1.7 baseline HEAD/counts/payload recorded; no time/size/tick bound raised | ✓ COVERED | Truth 3; baseline rows and live bound literals machine-guarded; no bound-literal diff. |
| 4 | Process brakes observable: STATE digest, `covered_digest`, diagnosis-bounded retries, run IDs, bookkeeping below 45% | ✓ COVERED (milestone-close enforcement deferred) | Truths 8, 9, 10; all brakes observable; live ratio 38.24% at HEAD; continuous 45% enforcement is a Phase 37 deferred item. |
| 5 | `docs/libfuturo-fit.md` current pinned header + four extension requests, no dependency/adapter | ✓ COVERED | Truth 12; machine-guarded fit tokens and absent dependency. |

### Deferred Items

Items not yet met but explicitly addressed in later milestone phases.

| # | Item | Addressed In | Evidence |
|---|------|-------------|----------|
| 1 | Live milestone-wide bookkeeping ratio (BOUND-05 Nyquist partial) is not asserted by a gate | Phase 37 | ROADMAP Phase 37 proof/closure; `32-VALIDATION.md` G1 asks Phase 37 to run `scripts/bookkeeping_ratio.py --since 3d67d1c --limit 45` at milestone close. Current HEAD measures 38.24% (pass). |

### Advisory (New Scope, Unevidenced)

None. This re-run found no unevidenced new-scope concern. The new guard is machine-checked and non-vacuous.

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `.planning/milestones/v1.6-AUDIT-CLOSURE.md` | Per-phase v1.6 security/Nyquist closure | ✓ VERIFIED | Four `## Phase 2x` sections, each with both fields; machine-guarded; linked from `docs/qualification.md:2369`. |
| `32-BASELINE.md` | Baseline HEAD, counts, payload | ✓ VERIFIED | 6591f07 / 5e0ae49, 51/7/58, 221,037 of 262,144 B; machine-guarded. |
| `docs/api-contract.md` | Corrected profile-7 rows + time table + fault-history contract | ✓ VERIFIED | Five rows corrected; tick-to-frame table `:445-458`; Typed fault history section `:242-262`; declaration row `:23`. |
| `tests/tile_plane_contract.c` | Five-offset refusal loop | ✓ VERIFIED | `:450-475`; passes. |
| `src/vdp2.h` / `src/vdp2.c` / `src/core.c` | PNCN0 macros, decode caller, admission use | ✓ VERIFIED | `vdp2.h:24-27`, `vdp2.c:161,172-174`, `core.c:416`. |
| `scripts/build_sh2_kernels.py` | Recipe and tool-identity validation | ✓ VERIFIED | `ORIGINAL_TILE_GAME_RECIPE` + `reject_changed_recipe` / `reject_malformed_tool_identity`; manifest equals the constant. |
| `tests/determinism_replay.py` | Two-process replay + twin | ✓ VERIFIED | Passes 0.13 s; twin rejected. |
| `tests/core_determinism_lint.py` | No-mutable-globals lint | ✓ VERIFIED | Passes on plain and sanitizer archives. |
| `tests/fault_history_contract.c` | Public fault ring contract | ✓ VERIFIED | Passes; device `pc_valid=0`, tail zeroing. |
| `include/virtuasaturn/core.h` | Versioned time model + fault types | ✓ VERIFIED | `VS_TIME_MODEL_VERSION`, ring types, getter. |
| `tests/original_tile_game_contract.c` | Regular/irregular partitions | ✓ VERIFIED | `--partition` mode; passes. |
| `scripts/verification_fingerprint.py` | covered_digest + plan_digest | ✓ VERIFIED | Self-test passes; digest written to this report. |
| `scripts/bookkeeping_ratio.py` | 45% classifier | ✓ VERIFIED | Self-test passes; 38.24% at HEAD. |
| `tests/process_brakes_contract.py` | Observable brake contract + Phase 32 documentary guard | ✓ VERIFIED | Passes; `check_phase_evidence()` non-vacuous. |
| `32-PROCESS-BRAKES.md` | Recorded brakes + prune | ✓ VERIFIED | Contains 45%, measurement, before/after. |
| `docs/libfuturo-fit.md` | Pinned-header fit + four requests | ✓ VERIFIED | c5d5304, RGB555, Saturn tick, richer input, multi-span. |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `tests/tile_plane_contract.c` | `src/core.c` | public register window refuses five profile-7 offsets on profiles 3-6 | ✓ WIRED | Loop asserts `DATA_RANGE` at each offset; passes. |
| `scripts/build_sh2_kernels.py` | `tests/fixtures/original-tile-game/manifest.json` | builder validates `recipe` against `ORIGINAL_TILE_GAME_RECIPE` | ✓ WIRED | `:2325`; manifest equals the constant (checked). |
| `src/vdp2.c` | `src/vdp2.h` | render uses admitted supplement + CRAM decode | ✓ WIRED | `:161,172-174`. |
| `tests/determinism_replay.py` | `src/core.c` | two fresh processes produce the four digests | ✓ WIRED | Passes. |
| `tests/core_determinism_lint.py` | core archive/headers | archive symbol table + source/header scan | ✓ WIRED | Passes both archives. |
| `tests/fault_history_contract.c` | `src/core.c` | `record_fault` appends; getter copies | ✓ WIRED | Passes; device/CPU validity agree. |
| `src/headless.c` | `include/virtuasaturn/core.h` | diagnostic/tracer JSON prints fault history | ✓ WIRED | `fault_history` printed; validators require it. |
| `tests/process_brakes_contract.py` | `scripts/check.py` | asserts `invocation_id`/`commit_sha`/`VS_CHECK_RUN_ID` | ✓ WIRED | Passes. |
| `tests/process_brakes_contract.py` | Phase 32 documentary records | `check_phase_evidence()` asserts closure, baseline, bounds, contract rows, fit | ✓ WIRED | Passes; four mutations fail. |
| `scripts/bookkeeping_ratio.py` | `32-PROCESS-BRAKES.md` | measured ratio recorded | ✓ WIRED | 50.00% at a6119e2; 38.24% at HEAD. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| `src/headless.c` fault record | `fault_history` | `vs_instance_fault_history_get` → `instance->fault_events` written by `record_fault` | Yes — the tracer guest-fault control pins the exact history entry | ✓ FLOWING |
| `tests/determinism_replay.py` digests | frame/PCM/CPU/interrupt | two live child processes | Yes — byte-compared, twin rejected | ✓ FLOWING |
| `scripts/bookkeeping_ratio.py` | ratio | `git log --no-merges --name-only` | Yes — 13/34 at HEAD | ✓ FLOWING |
| `tests/core_determinism_lint.py` | data symbols | `nm` on the built core archive | Yes — zero non-generated writable symbols on both archives | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Full headless gate | `./scripts/check.sh --headless` | `pass`; 56 tests; `commit_sha=3811129`; ctest 13.56 s | ✓ PASS |
| Process brakes contract (registered) | `ctest --test-dir build/headless -R '^process_brakes_contract$'` | Passed 0.06 s | ✓ PASS |
| Documentary guard direct | `python3 -B tests/process_brakes_contract.py` | 43 PASS lines, exit 0 | ✓ PASS |
| Guard non-vacuity: rename `## Phase 31` | same test in a `git archive HEAD` throwaway | exit 1, `FAIL: v1.6 audit closure records ## Phase 31` | ✓ PASS (fails as required) |
| Guard non-vacuity: raise tick cap 200000→200001 | same throwaway | exit 1, `FAIL: tick cap is unchanged at 200,000` | ✓ PASS (fails as required) |
| Guard non-vacuity: remove all `RGB555` | same throwaway | exit 1, `FAIL: LibFuturo fit report records RGB555` | ✓ PASS (fails as required) |
| Guard non-vacuity: baseline `Headless 51`→`52` | same throwaway | exit 1, `FAIL: baseline records \| Headless \| 51 \|` | ✓ PASS (fails as required) |
| Determinism replay | `ctest --test-dir build/headless -R '^determinism_replay$'` | Passed 0.13 s; twin rejected | ✓ PASS |
| Fault-history contract | `ctest --test-dir build/headless -R '^fault_history_contract$'` | Passed | ✓ PASS |
| Tile partition contract | `ctest --test-dir build/headless -R '^original_tile_game_contract$'` | Passed 0.42 s | ✓ PASS |
| Raster ring case | `ctest --test-dir build/headless -R '^scu_raster_contract$'` | Passed 0.05 s | ✓ PASS |
| No-mutable-globals lint (plain) | `python3 -B tests/core_determinism_lint.py --archive build/headless/libvirtuasaturn.a --source-dir .` | PASS (exit 0) | ✓ PASS |
| No-mutable-globals lint (sanitizer) | same against `build/headless-sanitize/libvirtuasaturn.a` | PASS (exit 0) | ✓ PASS |
| Fingerprint self-test | `python3 -B scripts/verification_fingerprint.py --self-test` | `self-test: pass` | ✓ PASS |
| Bookkeeping measurement | `python3 -B scripts/bookkeeping_ratio.py --since 3d67d1c --limit 45` | 13/34 = 38.24%, `status: pass` | ✓ PASS |

### Probe Execution

N/A — no `scripts/*/tests/probe-*.sh` or phase-declared probes. The acceptance surface is the headless CTest gate.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| BOUND-01 | 32-01 | v1.6 security/Nyquist audits closed or re-dispositioned | ✓ SATISFIED | Truth 1; machine-guarded. |
| BOUND-02 | 32-01 | Profile-7 rows + cheap folds corrected, no behavior change | ✓ SATISFIED | Truths 2, 13. |
| BOUND-03 | 32-02 | Two-process digests + twin, lint, versioned time units | ✓ SATISFIED | Truths 4-6. |
| BOUND-04 | 32-01 | Baseline HEAD/counts/payload, no bound raised | ✓ SATISFIED | Truth 3; machine-guarded. |
| BOUND-05 | 32-03 | Process brakes observable | ✓ SATISFIED (Nyquist partial) | Truths 8-10. All brakes observable and recorded; the live ratio is 38.24% at HEAD but the milestone-close enforcement is deferred to Phase 37 (see Deferred Items). |
| BOUND-06 | 32-03 | LibFuturo fit refresh, no dependency/adapter | ✓ SATISFIED | Truth 12; machine-guarded. |

No ORPHANED requirements: all six BOUND IDs appear in the plans' `requirements` fields (`32-01:21`, `32-02:26`, `32-03:19`) and map to this phase in `REQUIREMENTS.md:89-94`.

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
|-----------|-----------|--------|---------|----------|-----------------|---------|
| `tests/determinism_replay.py` | BOUND-03 | Yes | 0 | No (fresh processes) | Behavioral (byte-identical + twin rejection) | ✓ |
| `tests/core_determinism_lint.py` | BOUND-03 | Yes | 0 | No | Behavioral (real archive + header scan, self-test) | ✓ |
| `tests/fault_history_contract.c` | BOUND-03 | Yes | 0 | No | Behavioral (ring order + refusal storage + device validity) | ✓ |
| `tests/original_tile_game_contract.c` | BOUND-03 | Yes | 0 | No (independent oracle) | Behavioral (partition equality) | ✓ |
| `tests/process_brakes_contract.py` | BOUND-01/04/05/06 | Yes | 0 | No | Value (document tokens + self-tests), non-vacuous | ✓ |
| `tests/tile_plane_contract.c` | BOUND-02 | Yes | 0 | No | Behavioral (typed fault at each offset) | ✓ |

**Disabled tests on requirements:** 0. **Circular patterns detected:** 0. **Insufficient assertions:** 0.

### Decision Coverage

No trackable decisions in CONTEXT.md (`check.decision-coverage-verify` → `skipped: true, reason: "no trackable decisions"`). The approved-scope bullets (headless-only, no bound raised, profiles 1-7 preserved, docs-only LibFuturo, process brakes) are reflected in the plans, summaries and the evidence above.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| — | — | None in Phase 32 code/tests | — | No `TBD`/`FIXME`/`XXX` and no `TODO`/`HACK`/`PLACEHOLDER` in any phase-changed non-planning file. `TBD` matches remain confined to `.planning/ROADMAP.md` future-phase plan placeholders (Phases 33-37), which is planning prose. |

### Deviations (documented, not silent)

1. **Bookkeeping ratio recorded as 50.00% at `a6119e2`.** `32-PROCESS-BRAKES.md:36-41` records the milestone-wide figure truthfully and states the 45% gate is evaluated at milestone close, not per phase. At the verified HEAD `3811129` the live measurement is **13/34 = 38.24%**, so the current tree satisfies the literal "below 45%" clause. The milestone-close re-check is a Phase 37 deferred item.
2. **Registry-listing content bound moved 60,000 → 65,536.** `tests/qualification_evidence_contract.py:783-785` documents the reason (four mandated Phase 32 tests; half the 128 KiB collector stream cap). This is a test-harness content bound, not a product time/size/tick bound; the 300 s headless, 58 s canonical, 200,000-tick and 262,144 B installed bounds are unchanged.
3. **Registry contract derives the headless selection from the unfiltered listing (IN-01).** `tests/qualification_evidence_contract.py:1043-1054` filters the 128 KiB unfiltered registry rather than re-decoding a second filtered `-R` listing that can exceed the shared 64 KiB collector cap. The gate itself still validates the real filtered selection (`scripts/check.py:394-396`); the re-review accepted this as a test-strength trade-off.
4. **Whole-instance snapshot test gained the new ring fields.** `tests/execution_overflow.c:408-409` records the single expected fault event at the fault tick because the ring is part of the production instance; no behavior assertion was weakened.
5. **`--interaction` schema-2 record key set unchanged.** `git diff 5e0ae49..HEAD -- tests/interaction_record.py` is empty; only the tracer exact-key set gained `fault_history`.
6. **Interrupt replay is a short fault path (IN-07).** The `0xaffe` image is a two-byte self-branch that faults `DATA_RANGE` at tick 2; `tests/determinism_replay.py:11-13` states this explicitly. The two-process equality claim is unaffected.
7. **Gate record `source_dirty=true` from uncommitted planning docs.** At gate time `.planning/PROJECT.md` (and later `.planning/STATE.md`, a phase-completion digest update) were modified in the working tree; `git status --porcelain` shows no non-planning change. The tracked source tree the 56 tests exercise is clean, so this does not weaken the source evidence.

### Residual Risks

- All evidence is headless and non-canonical. The full sanitizer gate was not run end-to-end; the focused changed-test sanitizer selection passes and the lint passes on the sanitizer archive. The pre-existing load-sensitive `original_graphics_game_contract` 10 s child caveat from the v1.6 audit still applies.
- The CPU/interrupt replay exercises a 2-tick fault path, so it proves cross-process identity on a short path rather than a sustained interrupt workload.
- The fault ring keeps only the newest eight events by design; longer fault sequences are truncated.
- The milestone-wide bookkeeping ratio was 50.00% at `a6119e2`; it is 38.24% at the verified HEAD and must stay at or below 45% through milestone close (Phase 37).
- IN-R1 (re-review, non-blocking): the lint's `_.str`/`___const` regex alternatives do not match the real `l_`-prefixed Mach-O names; harmless today because Mach-O reports those read-only `__const` symbols as type `s`, which is excluded on Darwin.
- IN-R2 (re-review, non-blocking): `source_status_sha256` digests the status listing, not the built source content; `source_dirty` fully addresses the misattribution risk for a clean-tree gate.
- The build prune removed `build/native` and `build/sanitize`; rebuilding them costs time and loses no tracked source, evidence or toolchain.

### Unobserved Boundary

Native/AppKit behavior, Saturn hardware timing, retail/firmware/disc boot, other hosts and other host loads remain unobserved. Canonical mode and the full sanitizer gate were not re-run. No claim is made that the in-process C API is a security boundary or sandbox for hostile in-process code.

### Human Verification Required

N/A — infrastructure/foundation phase with no user-facing elements. All acceptance criteria are verifiable programmatically, every behavior-dependent truth has a passing behavioral test, and no truth is left behavior-unverified.

### Gaps Summary

None. All 14 must-have truths are verified; all artifacts are substantive and wired; the headless gate passes 56/56 at HEAD `3811129`; the new `check_phase_evidence()` guard passes and is non-vacuous (four independent mutations fail, the unmodified archive passes). Security is 15/15 closed at ASVS L1 and the review re-run is PASS with CR-01 and WR-01..WR-07 closed. The one Nyquist partial — BOUND-05's live milestone bookkeeping ratio — is explicitly deferred to Phase 37; the current HEAD already measures 38.24%, below the 45% rule.

---

_Verified: 2026-12-10T05:32:12Z_
_Verifier: Claude (gsd-verifier)_
