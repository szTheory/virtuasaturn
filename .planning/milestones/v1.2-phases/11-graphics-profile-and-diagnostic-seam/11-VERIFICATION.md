---
phase: 11-graphics-profile-and-diagnostic-seam
verified: 2026-11-11T08:42:33Z
initial_verified: 2026-11-11T02:35:56Z
status: passed
score: 8/8 must-haves verified
covered_files: [".planning/milestones/v1.2-evidence/README.md",".planning/milestones/v1.2-evidence/native.json",".planning/milestones/v1.2-evidence/native/fault.png",".planning/milestones/v1.2-evidence/native/initial.png",".planning/milestones/v1.2-evidence/native/legacy-initial.png",".planning/milestones/v1.2-evidence/native/replay.png",".planning/milestones/v1.2-evidence/native/win.png",".planning/milestones/v1.2-evidence/sanitize.json",".planning/milestones/v1.2-evidence/sanitize/fault.png",".planning/milestones/v1.2-evidence/sanitize/initial.png",".planning/milestones/v1.2-evidence/sanitize/legacy-initial.png",".planning/milestones/v1.2-evidence/sanitize/replay.png",".planning/milestones/v1.2-evidence/sanitize/win.png",".planning/milestones/v1.2-phases/11-graphics-profile-and-diagnostic-seam/11-01-PLAN.md",".planning/milestones/v1.2-phases/11-graphics-profile-and-diagnostic-seam/11-01-SUMMARY.md",".planning/milestones/v1.2-phases/11-graphics-profile-and-diagnostic-seam/11-02-PLAN.md",".planning/milestones/v1.2-phases/11-graphics-profile-and-diagnostic-seam/11-02-SUMMARY.md",".planning/milestones/v1.2-phases/11-graphics-profile-and-diagnostic-seam/11-CONTEXT.md",".planning/milestones/v1.2-phases/11-graphics-profile-and-diagnostic-seam/11-RESEARCH.md",".planning/milestones/v1.2-phases/11-graphics-profile-and-diagnostic-seam/11-REVIEW-FIX.md",".planning/milestones/v1.2-phases/11-graphics-profile-and-diagnostic-seam/11-REVIEW.md",".planning/milestones/v1.2-phases/11-graphics-profile-and-diagnostic-seam/11-SECURITY.md",".planning/milestones/v1.2-phases/11-graphics-profile-and-diagnostic-seam/11-VALIDATION.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-01-PLAN.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-01-SUMMARY.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-02-PLAN.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-02-SUMMARY.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-03-PLAN.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-03-SUMMARY.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-ARCHIVE-FIX.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-BACKGROUND-PREFLIGHT.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-BACKGROUND-RESEARCH.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-CONTEXT.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-EFFICIENCY-FIX.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-INSTALLED-ADVERSARIAL.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-PATTERNS.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-PROVENANCE-FIX.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-RESEARCH.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-REVIEW-DISPOSITION.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-REVIEW-FIX.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-REVIEW.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-SECURITY.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-UI-REVIEW.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-UI-SPEC.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-VALIDATION.md","CMakeLists.txt","cmake/VirtuaSaturnConfig.cmake.in","docs/api-contract.md","docs/graphics-profile.md","docs/original-graphics-game.md","docs/qualification.md","include/virtuasaturn/core.h","scripts/build_sh2_tracer.py","scripts/check.py","scripts/check.sh","scripts/sh2_admission.py","src/core.c","src/headless.c","src/host/macos/appkit_host.h","src/host/macos/appkit_host.m","src/host/macos/main.m","tests/appkit_background_smoke.m","tests/appkit_host_runner.py","tests/direct_load_contract.c","tests/execution_contract.c","tests/execution_overflow.c","tests/fixtures/original-four-cell-graphics/manifest.json","tests/fixtures/original-four-cell-graphics/program.s","tests/fixtures/original-game/manifest.json","tests/fixtures/original-game/program.s","tests/fixtures/sh2-diagnostic/README.md","tests/fixtures/sh2-diagnostic/encode.py","tests/fixtures/sh2-diagnostic/manifest.json","tests/fixtures/sh2-diagnostic/program.s","tests/fixtures/sh2-tracer/README.md","tests/fixtures/sh2-tracer/manifest.json","tests/fixtures/sh2-tracer/program.s","tests/fixtures/sh2-tracer/workram-h.ld","tests/fixtures/shared-interaction/README.md","tests/fixtures/shared-interaction/encode.py","tests/fixtures/shared-interaction/manifest.json","tests/fixtures/shared-interaction/program.s","tests/fixtures/smpc-pad/manifest.json","tests/fixtures/smpc-pad/program.s","tests/fixtures/vdp1-diagnostic/expected-vectors.json","tests/fixtures/vdp1-diagnostic/manifest.json","tests/fixtures/vdp1-diagnostic/program.s","tests/fixtures/vdp2-frame/manifest.json","tests/fixtures/vdp2-frame/program.s","tests/graphics_profile_contract.c","tests/graphics_work_overflow.c","tests/headless_record.py","tests/installed/CMakeLists.txt","tests/installed/consumer.c","tests/installed/graphics_consumer.c","tests/installed_consumer.py","tests/installed_copy_contract.py","tests/interaction_record.py","tests/lifecycle_smoke.c","tests/media_contract.c","tests/original_game_contract.c","tests/original_game_record.py","tests/original_graphics_game_contract.c","tests/original_graphics_game_runner.py","tests/persistence_contract.c","tests/profile_contract.c","tests/qualification_evidence_contract.py","tests/shared_machine_contract.c","tests/smpc_contract.c","tests/tracer_record.py","tests/vdp1_diagnostic_contract.c","tests/vdp1_diagnostic_contract_runner.py","tests/vdp2_frame_contract.c","tests/vdp2_frame_contract_runner.py"]
covered_digest: "v4:sha256:6120edd437d79d54196cbe65efdda8b7f61b8e5a46a909433e49e218a25a0e1a"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 8/8
  gaps_closed: []
  gaps_remaining: []
  regressions: []
decision_coverage:
  honored: 0
  total: 0
  not_honored: []
---

# Phase 11: Graphics Profile and Diagnostic Seam Verification Report

**Phase Goal:** Public consumers can discover the admitted graphics contract and run a reproducible diagnostic baseline while prior profiles retain their established behavior.
**Initial behavioral evidence:** 2026-11-11T02:35:56Z
**Current-source re-verification:** 2026-11-11T08:02:51Z
**Shared-proof metadata re-verification:** 2026-11-11T08:09:48Z
**Status:** passed
**Re-verification:** Yes — narrowly scoped current-source stage/build refresh; no old-scope re-audit.

**Final comment/proof re-verification:** 2026-11-11T08:31:45Z

**Archive relocation re-verification:** 2026-11-11T08:42:33Z

## Archive relocation re-verification

The archived phase files differ from the pre-archive verified versions only in Markdown link destinations (19 files); plans, goals, historical dates and substantive evidence are preserved. All eighteen archived requirement descriptions are unchanged. Read-only validation confirms the same current source, seventeen preflight bindings, exact required/JUnit outcomes, stored owner/invocation/package/PNG records and portable observations; final native/sanitizer evidence remains 37.726056/50.373188 s, with 31 passing tests and no skips per mode. No software, test, app or review was run anew. The original goal score and evidence/authority limits remain upheld. The owning CLI regenerated the existing complete stable covered set at `.planning/milestones/v1.2-phases/`; every mapped input exists, with no volatile global or cross-report dependency. Requirements and closeout audit reside at `.planning/milestones/v1.2-REQUIREMENTS.md` and `.planning/milestones/v1.2-MILESTONE-AUDIT.md`.

## Final comment and proof re-verification

The only C-source delta clarifies the shared profile-3/4 SMPC comments in the public header and host; independently removing block comments leaves both files byte-identical to their preceding versions. No API, runtime path, oracle or limit changed. All 17 current preflight bindings match. Read-only revalidation confirms both final canonical records bind all 63 current source identities, exact required/JUnit outcomes, actual stored owner/invocation, installed package/artifacts and schema-3 PNG evidence. Each mode ran 31 tests without failures/skips: native 37.726056 s, sanitizer 50.373188 s; installed 15.532012/20.782804 s, payload 194471 bytes within the unchanged cap. These final observations supersede earlier numeric currentness claims below; earlier verification dates and measurements remain historical.

The first rebuilt sanitizer attempt reached its existing deadline without a recorded test failure; diagnosis, reaped process group and one passing same-source bounded retry are retained in qualification. Integration audit independently closes the comment finding and reports all three boundaries, five flows and eighteen requirement paths connected. Portable normalized observations retain the exact final report hashes and ten byte-identical project-only PNGs; relevant observations were compared against originals here, with process/run IDs and private paths absent. They are extracted evidence, not validator inputs or a new runtime run. See [final qualification](../../../../docs/qualification.md#final-schema-3-acceptance) and [portable evidence](../../v1.2-evidence/README.md).

The original goal score and all software-versus-physical/authority boundaries remain upheld. This verifier launched no test or application and repeated no broad review. The owning CLI regenerated the complete stable covered set, including both builder modules and portable proof, without adding cross-report dependencies.

## Documentation-only shared-proof re-verification

The shared Phase 14 validation proof changed only its owner-required frontmatter status from `complete` to `validated`; task/evidence coverage, green Nyquist/wave-0 fields and all substantive content are unchanged. This verification action confirms unchanged software since the tested implementation point and revalidates both current actual canonical records against source hashes and stored owner/invocation/artifact/PNG identities. The earlier current-source analysis and original 8/8 goal verdict below remain upheld. No new test, app or broad review ran. The owning CLI regenerated the entire existing covered set without adding report dependencies; global PROJECT/STATE/ROADMAP/REQUIREMENTS are not covered inputs. Historical evidence dates remain unchanged.

## Current-source re-verification

The stored current canonical observations were independently revalidated read-only in this verification action. Both records match all 63 recorded source identities, their actual CTest owner/invocation, exact required test set, installed source/header/archive/config/target/resource/tool identities, capture bytes and bounded PNG validation. Native and ASan/UBSan records each contain 31 running tests, no failures or skips; final wall times are 37.726056 and 50.373188 seconds, with installed routes at 15.532012 and 20.782804 seconds. Source is unchanged since the tested implementation point; subsequent edits are documentation only. These are reused actual behavioral runs under AUTONOMY's current-evidence policy, not new test executions or SUMMARY assertions. No native application, fixture setup or canonical command was launched by this refresh.

Current build changes were traced, rather than merely re-fingerprinted: Apple archive indexing preserves exact installed bytes; all six fixture recipes depend on both bounded builder modules; the removed direct graphics positive is owned by the same C assertion binary through `original_graphics_game_contract`, whose wrapper still checks all 49 checkpoints, full 143360-byte frames, lifecycle and real controls. Stored current wrapper evidence has 50 observations, split invariance, lifecycle/pending-input assertions and matching capture hashes in both modes. The current Phase 14 source/security/UI reviews cover these deltas; retained earlier review and evidence dates remain historical. See [current qualification](../../../../docs/qualification.md#final-schema-3-acceptance) and [review disposition](../14-installed-and-background-host-qualification/14-REVIEW-DISPOSITION.md).

Owner artifact queries passed every declared artifact again. Phase 11 key-link queries passed; Phases 12–13 retain the known prose/symbol endpoint heuristic misses. Manual tracing establishes canonical public bus → persistent post-CPU device cursor → completed publication → public copy, and CMake → two-module builder → admitted guest → actual assertion binary/runner. Their recorded current tests exercise those links. No unresolved debt marker, stub, disabled in-scope proof, hollow data source, circular runtime oracle or new reliance flag was found. The Darwin-only PNG mutation test is enabled on this host; neither current suite skipped it. Decision gate: “No trackable decisions in CONTEXT.md.” No shell probe or deferred human-check block is declared. Advisory (new scope, unevidenced): none.

All mapped requirements remain satisfied against current source and these actual owners. No requirement is orphaned, no must-have is deferred, no override/prohibition/backstop item is introduced, and no human verification is required. Physical input/scanout, ordinary foreground responder observations, hardware accuracy, broader hosts and rights/publication authority retain their documented inherited or unobserved limits. This refresh renews none of those authorities.

### Current observable truths

| # | Truth retained or progressed | Status | Current evidence |
|---|---|---|---|
| 1 | Public consumers discover the admitted graphics identity, synthetic policy, unavailable features and finite limits. | VERIFIED | `core.h`, `vs_graphics_profile_get`, current `graphics_profile_contract:metadata`: implemented composition stage, preserved synthetic ordering, 4096-call and 468992-transaction limits; audio/boot/timing remain unavailable. |
| 2 | Prior IDs, v1.1 semantics and refusal/accounting behavior are preserved. | VERIFIED | Preservation table plus current profile/output, execution/overflow, direct-load, shared-machine, SMPC, VDP2, legacy-game, media and persistence named tests pass in both canonical records. |
| 3 | The original source-built diagnostic uses public load/advance/read calls with independent lifecycle/pixel expectations. | VERIFIED | Actual twice-built admission records bind source/linker/tools/products; current baseline, drawing and strict diagnostic tests pass. Drawing/composition vectors are now active as planned in Phases 12–13. |
| 4 | Profile 4 uses the canonical copied direct-load CPU/SMPC/VDP2 paths; the preserved baseline entry remains independently executable. | VERIFIED | Current baseline still yields its literal RAM report in 75 attempts/ticks and zero device work. Baseline-only availability was a Phase 11 prerequisite, deliberately advanced to drawing/composition by Phases 12–13; it is not asserted as current unimplemented behavior. |
| 5 | Loader/call bounds and integer-overflow refusals are atomic. | VERIFIED | Current `bounds_and_outputs`, diagnostic `boundaries` and `graphics_work_overflow` observe result/storage/full-instance sentinels, reset/reload and pending work. |
| 6 | Discoverability and preservation claims match implemented behavior. | VERIFIED | Current metadata declares drawing/composition implemented and RGB555 available; authoritative graphics contract and literal metadata tests agree, while unavailable features stay explicit. |
| 7 | Independent RAM/SMPC/VDP2 baseline results remain invariant across bounded partitions. | VERIFIED | Current diagnostic `partition` uses the unchanged baseline entry and literal report, exact 75 attempts/ticks and no device job across regular/irregular partitions. |
| 8 | Wrong expectations and malformed fixture/vector controls reject intended failures; legacy content stays separate. | VERIFIED | Current strict diagnostic and source admission tests plus `graphics_legacy_game` pass; literal oracles are authored outside the core/manifest, and the generic core does not identify fixtures. |

**Current score:** 8/8 verified; behavior-unverified: 0. GPROF-01, GPROF-02 and GPROF-03 remain SATISFIED. The current staged implementation strengthens the original goal; it does not turn a historical “unimplemented” prerequisite into a permanent prohibition.

## Historical initial verification

The following original truth table, stage-specific artifact descriptions and command results retain their original evidence date. Current stage availability, assertion owners and continued requirement coverage are established above; historical unavailable/pending statements are not current-source claims.

### Goal Achievement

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
