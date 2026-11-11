---
phase: 11-graphics-profile-and-diagnostic-seam
verified: 2026-11-11T02:35:56Z
status: passed
score: 8/8 must-haves verified
covered_files: [".planning/phases/11-graphics-profile-and-diagnostic-seam/11-01-PLAN.md", ".planning/phases/11-graphics-profile-and-diagnostic-seam/11-01-SUMMARY.md", ".planning/phases/11-graphics-profile-and-diagnostic-seam/11-02-PLAN.md", ".planning/phases/11-graphics-profile-and-diagnostic-seam/11-02-SUMMARY.md", ".planning/phases/11-graphics-profile-and-diagnostic-seam/11-CONTEXT.md", ".planning/phases/11-graphics-profile-and-diagnostic-seam/11-RESEARCH.md", ".planning/phases/11-graphics-profile-and-diagnostic-seam/11-REVIEW-FIX.md", ".planning/phases/11-graphics-profile-and-diagnostic-seam/11-REVIEW.md", ".planning/phases/11-graphics-profile-and-diagnostic-seam/11-SECURITY.md", ".planning/phases/11-graphics-profile-and-diagnostic-seam/11-VALIDATION.md", "CMakeLists.txt", "docs/api-contract.md", "docs/graphics-profile.md", "include/virtuasaturn/core.h", "scripts/build_sh2_tracer.py", "src/core.c", "tests/direct_load_contract.c", "tests/execution_contract.c", "tests/execution_overflow.c", "tests/fixtures/original-game/manifest.json", "tests/fixtures/original-game/program.s", "tests/fixtures/sh2-tracer/workram-h.ld", "tests/fixtures/vdp1-diagnostic/expected-vectors.json", "tests/fixtures/vdp1-diagnostic/manifest.json", "tests/fixtures/vdp1-diagnostic/program.s", "tests/graphics_profile_contract.c", "tests/graphics_work_overflow.c", "tests/interaction_record.py", "tests/media_contract.c", "tests/original_game_contract.c", "tests/persistence_contract.c", "tests/profile_contract.c", "tests/shared_machine_contract.c", "tests/smpc_contract.c", "tests/vdp1_diagnostic_contract.c", "tests/vdp1_diagnostic_contract_runner.py", "tests/vdp2_frame_contract.c"]
covered_digest: "v4:sha256:de57af33866a6b09377168567cef39942926144d433b15336a8bf7e34aa221bc"
behavior_unverified: 0
overrides_applied: 0
decision_coverage:
  honored: 0
  total: 0
  not_honored: []
---

# Phase 11: Graphics Profile and Diagnostic Seam Verification Report

**Phase Goal:** Public consumers can discover the admitted graphics contract and run a reproducible diagnostic baseline while prior profiles retain their established behavior.
**Verified:** 2026-11-11T02:35:56Z
**Status:** passed
**Re-verification:** No — initial verification; no previous report existed.

## Goal Achievement

### Observable Truths

Roadmap success criteria are rows 1–3. Remaining rows merge the additional PLAN truths; repeated discovery, preservation, boundary and vector statements retain their full predicates in the evidence below. SUMMARY claims were used to locate artifacts, not establish success.

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | A public consumer obtains the implemented graphics profile identity, synthetic time policy, unavailable features and finite CPU/device work limits through discoverable public behavior. | VERIFIED | `core.h:23–142`, `core.c:573` expose typed copied metadata. `graphics_profile_contract:metadata` passed exact numeric policy/quota/stage assertions, unavailable output and refusal sentinels. |
| 2 | Executable baseline observations reproduce existing profile IDs, v1.1 guest/frame semantics and refusal/accounting policies against an explicit preservation table. | VERIFIED | `docs/graphics-profile.md` preservation map has executable owners. Fresh profile/output, direct-load/assembled, execution/overflow, shared-machine, SMPC, VDP2, original-game, media and persistence checks passed. `profile_contract.c:34` checks old ordinals/metadata; original-game source/manifest have no phase diff. |
| 3 | A developer builds the original command diagnostic from recorded source/provenance and exercises its admitted baseline through public load/advance/read calls; independently authored lifecycle and literal pixel vectors are available for drawing assertions activated in Phase 12. | VERIFIED | Fresh offline `--verify --self-test` built identical raw/ELF products twice and passed admission controls. `vdp1_diagnostic_contract.c:31` executes the built image through public calls. `expected-vectors.json` and its runner retain literal surface/lifecycle expectations for Phase 12 and composition for Phase 13. |
| 4 | Profile 4 executes copied guest code through canonical direct-load, CPU, SMPC and VDP2 memory helpers; drawing/composition remain explicitly unimplemented. | VERIFIED | `core.c:is_direct_load_profile` gates loader/RAM/CPU/SMPC/VDP2 paths; profile-3 publication remains separately gated. Public `graphics_profile_contract:bus_baseline` passed literal report/readback and VDP1 DATA_RANGE fault. Diagnostic passed copied-image mutation, zero device counters and untouched NOT_READY frame storage. |
| 5 | Zero/max/over-limit requests, loader size/alignment/range limits and uint64 counter overflow have executable atomicity assertions. | VERIFIED | `graphics_profile_contract:bounds_and_outputs`, diagnostic `boundaries`, and `graphics_work_overflow:overflow_states` passed. Whole-instance/result snapshots cover overflow before no-image/runnable/sleep/fault; exact maxima, zero work, reset/reload and pending input/SMPC drainage are exercised. |
| 6 | Discovery/preservation assumptions stay flagged until exact metadata and preservation rows have matching passing observations. | VERIFIED | Validation disposition records the enumerated predicates and engine/composition change triggers. Fresh exact-metadata and preservation observations above support the current RESOLVED disposition; future device behavior remains pending. |
| 7 | Independent literal RAM markers and SMPC/VDP2 baseline observations pass under regular and irregular bounded advances. | VERIFIED | `vdp1_diagnostic_contract:partition` passed chunks 1, 8, 4096 and 3/1/17/2/31 against independent C result bytes, exact 75 attempts/ticks, no fault, terminal WAITING and zero device work. Expected values are not loaded from the manifest or generated by the core. |
| 8 | Wrong expected marker and mutated fixture/vector admission controls fail for their intended predicates; unchanged original-game content remains separate. | VERIFIED | Fresh fixture admission passed source/marker/ELF/map/range/tool, malformed-object and duplicate-key controls. Named runner passed real wrong-marker exit 42 with exact mismatch text, missing/malformed/altered vector and false-active-status rejection. `graphics_legacy_game` passed unchanged guest semantics/pixels/replay. |

**Score:** 8/8 truths verified; 0 present but behavior-unverified. No overrides or prohibition entries were declared.

### Required Artifacts

Owner queries passed all nine declared artifacts; manual reads additionally established substance and wiring.

| Artifact | Expected | Status | Details |
|---|---|---|---|
| `include/virtuasaturn/core.h` | Named profile, typed metadata/work queries, finite constants | VERIFIED | Implemented by canonical core; called by public consumers. |
| `tests/graphics_profile_contract.c` | Public discovery, guest effects and refusals | VERIFIED | Linked against core, registered in CTest, executed successfully. |
| `tests/graphics_work_overflow.c` | Near-limit preflight and pending-work controls | VERIFIED | Private test-only include; separately registered and executed. No public mutator. |
| `docs/graphics-profile.md` | Authoritative model/lifecycle/preservation contract | VERIFIED | Linked from API docs; matches typed metadata, executable owners and staged availability. |
| `tests/fixtures/vdp1-diagnostic/program.s` | Original baseline and inert future data | VERIFIED | Offline builder input; 75 admitted instructions execute; future data is explicitly inactive. |
| `tests/fixtures/vdp1-diagnostic/manifest.json` | Source/tool/recipe/product/bounds provenance | VERIFIED | Actual source/linker/tool/product admission and repeat-build check succeeded. Rights and identity limits remain explicit. |
| `tests/fixtures/vdp1-diagnostic/expected-vectors.json` | Independent lifecycle/surface/composition expectations | VERIFIED | Runner checks exact cases, derivation, ownership and activation; no drawing success claimed. |
| `tests/vdp1_diagnostic_contract.c` | Public baseline and wrong-marker control | VERIFIED | Public header only, canonical library link, built-fixture dependency and direct/runner tests. |
| `tests/vdp1_diagnostic_contract_runner.py` | Bounded classifier and retained-vector validation | VERIFIED | CTest invokes actual consumer and vector path; deadlines, output caps, reaping and strict classifications inspected. |

### Key Link Verification

Both owner key-link queries passed all six declared links; call sites and CMake commands were read rather than relying solely on matching patterns.

| From | To | Via | Status |
|---|---|---|---|
| `src/core.c` | `include/virtuasaturn/core.h` | Profile 4 discovery, direct-load predicate and work queries | WIRED |
| `tests/graphics_profile_contract.c` | `src/core.c` | Public create/load/advance/read/copy and metadata calls; canonical library link | WIRED |
| `CMakeLists.txt` | `tests/graphics_work_overflow.c` | Explicit executable/test with timeout and success marker | WIRED |
| `CMakeLists.txt` | `scripts/build_sh2_tracer.py` | Closed diagnostic target, source/tool dependencies, offline verify/self-test | WIRED |
| `tests/vdp1_diagnostic_contract.c` | Public API | Copied guest load, bounded execution, memory/work/frame observations | WIRED |
| `tests/vdp1_diagnostic_contract_runner.py` | `expected-vectors.json` | CMake vector argument, bounded strict JSON reader, literal/phase validation | WIRED |

### Data-Flow Trace (Level 4)

| Observation | Source and flow | Status |
|---|---|---|
| Diagnostic result bytes | Original assembly → offline raw image → copied private RAM → canonical guest instruction/SMPC/VDP2 effects → public RAM copy → independent C literals | FLOWING |
| Work counters | Actual consumed instruction attempts → per-call/lifetime integer snapshot → public work query → exact consumer assertions | FLOWING |
| Old frame/game observations | Unchanged guest inputs → profile-3 CPU/VDP2/public frame copy → existing independent semantic/pixel/identity assertions | FLOWING |
| Graphics metadata | Deliberate finite model constants and baseline availability → copied public descriptor → exact public assertions | VERIFIED policy data |

No dynamic observation terminates in fabricated host success. Profile 4 has no rendered-frame data flow in this phase; unavailable video and NOT_READY are asserted behavior.

### Behavioral Spot-Checks

Checks ran in the background with `VS_ENABLE_APPKIT:BOOL=OFF` confirmed in the CMake cache. No server, native app, canonical script or installed route was started.

```sh
cmake --build build/graphics-headless --target graphics_profile_contract graphics_work_overflow profile_contract_tests direct_load_contract smpc_contract vdp2_frame_contract original_game_contract execution_contract execution_overflow shared_machine_contract media_contract persistence_contract vdp1_diagnostic_contract --parallel 2
ctest --test-dir build/graphics-headless --output-on-failure --no-tests=error -R '^(vdp1_diagnostic_baseline|vdp1_diagnostic_contract|graphics_profile_contract|graphics_work_overflow|graphics_legacy_game|profile_contract|output_capabilities|direct_load_contract|direct_load_assembled|smpc_contract|vdp2_frame_contract|execution_contract|execution_overflow|shared_machine_contract|media_contract|persistence_contract)$'
python3 scripts/build_sh2_tracer.py --fixture vdp1-diagnostic --output-dir build/graphics-headless/fixtures/vdp1-diagnostic --verify --self-test
ctest --test-dir build/graphics-headless --output-on-failure --no-tests=error -R '^vdp1_diagnostic_contract$'
```

| Behavior | Result | Status |
|---|---|---|
| Current source builds through public and preservation target dependencies | Build exit 0 | PASS |
| Discovery, guest effects, bounds, overflow and prior-profile preservation | All 16 selected tests passed; 2.56 seconds total | PASS |
| Independent offline fixture reproduction/admission | Exit 0; repeated ELF/raw identity; 512-byte image; 15 named admission/tool controls passed | PASS |
| Diagnostic success, real wrong marker, parser/vector controls after fixture build | Named test exit 0; 0.75 seconds; strict success/pending markers required | PASS |

These are local verification costs, not emulator performance or hardware timing measurements. Each behavioral check completed within ten seconds.

Documentation-only follow-up: inspected both plans' two-line `execution_context` changes from private absolute runtime locations to portable `@$HOME/.codex/` references. No requirement, command, implementation or test behavior changed. The execution evidence above remains applicable; no tests or whole review were repeated. The owner CLI recomputed the covered-input fingerprint for the updated plans, and its status query accepted the refreshed report as `passed`.

### Probe Execution

No shell probe is declared or present under the conventional scripts test paths. The phase's runnable fixture admission and diagnostic checks were independently executed above; SUMMARY pass claims were not substituted.

### Requirements Coverage

| Requirement | Source Plan | Status | Evidence |
|---|---|---|---|
| GPROF-01 — public identity, synthetic time, unavailable features and finite work | 11-01 | SATISFIED | Truths 1, 4–6; exact metadata, atomic bounds and overflow tests. |
| GPROF-02 — compatibility table and executable preservation | 11-01 | SATISFIED | Truths 2, 6, 8; preservation map and current old-profile checks. |
| GPROF-03 — source-built original public diagnostic with provenance/independent expectations | 11-02 | SATISFIED | Truths 3, 5, 7, 8; repeated offline build, actual public execution and sensitive independent controls. |

All three roadmap/REQUIREMENTS mappings occur in plan frontmatter; no orphaned phase requirement.

### Decision Coverage

Owner gate result: **No trackable decisions in CONTEXT.md.** The context uses unnumbered decisions. Manual trace through both plans, the authoritative graphics contract and retained vectors confirms baseline identity/preservation, bounded ordering, staged lifecycle and separate diagnostic evidence. Later engine effects remain assigned to Phases 12/13.

### Test Quality Audit

| Test owners | Linked requirement | Active | Skipped | Circular | Assertion level | Verdict |
|---|---|---|---|---|---|---|
| Graphics profile / work overflow | GPROF-01/02 | Yes | None | No | Exact values, sentinels, whole-state snapshots and transitions | PASS |
| Profile/output and prior CPU/SMPC/VDP2/game/media/persistence contracts | GPROF-02 | Yes | None | No | Independent literals and behavioral/public output checks | PASS |
| Offline fixture admission and repeated build | GPROF-03 | Yes | None | No | Actual products, independent identity/admission predicates and mutations | PASS |
| Diagnostic C consumer / Python classifier | GPROF-03 | Yes | None | No | Public end-to-end effects, independent literal bytes, exact failure classification | PASS |

No requirement depends only on existence/status assertions. Retained pixel vectors prove expectation integrity and scheduling, not current drawing behavior. Their pending cases are not disabled in-phase requirements. Test-only near-limit state supplies boundary input; production preflight enforces the asserted ordering. No specific undeclared precondition or incidental ordering was found.

### Anti-Patterns Found

None blocking or warning in the changed implementation. No unresolved debt markers, empty user-visible implementations, disabled requirement tests, fixture recognition in the core, or circular emulator-generated oracle was found. Python `SystemExit` matches from the broad disabled-test regex are ordinary entry points. Inert future fixture data and zero device counters are intentional baseline behavior.

The clean independent code review and security register were checked against current parser/core mitigation code; both review fixes have active malformed-shape and duplicate-key controls in the independently rerun admission/runner paths.

### Human Verification Required

None. This phase's core-library/build/public-consumer claims are programmatically observable and have current behavioral evidence. No visual, physical, external-service or performance-feel acceptance claim is made.

### Gaps Summary

No in-phase gaps. Roadmap inspection confirms actual drawing/lifecycle execution belongs to Phase 12; composition, publication and graphics play belong to Phase 13; installed/background-host qualification belongs to Phase 14. These are explicit subsequent deliverables, not failed Phase 11 truths or passing drawing evidence. No runtime dependency, stable ABI, hardware accuracy or normal-boot qualification is established.

---

_Verified: 2026-11-11T02:35:56Z_
_Verifier: the agent (gsd-verifier)_
