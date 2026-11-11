---
phase: 13-vdp2-composition-and-original-graphics-play
verified: 2026-11-11T08:42:33Z
initial_verified: 2026-11-11T05:13:00Z
status: passed
score: 13/13 must-haves verified
covered_files: [".planning/milestones/v1.2-evidence/README.md",".planning/milestones/v1.2-evidence/native.json",".planning/milestones/v1.2-evidence/native/fault.png",".planning/milestones/v1.2-evidence/native/initial.png",".planning/milestones/v1.2-evidence/native/legacy-initial.png",".planning/milestones/v1.2-evidence/native/replay.png",".planning/milestones/v1.2-evidence/native/win.png",".planning/milestones/v1.2-evidence/sanitize.json",".planning/milestones/v1.2-evidence/sanitize/fault.png",".planning/milestones/v1.2-evidence/sanitize/initial.png",".planning/milestones/v1.2-evidence/sanitize/legacy-initial.png",".planning/milestones/v1.2-evidence/sanitize/replay.png",".planning/milestones/v1.2-evidence/sanitize/win.png",".planning/milestones/v1.2-phases/13-vdp2-composition-and-original-graphics-play/13-01-PLAN.md",".planning/milestones/v1.2-phases/13-vdp2-composition-and-original-graphics-play/13-01-SUMMARY.md",".planning/milestones/v1.2-phases/13-vdp2-composition-and-original-graphics-play/13-02-PLAN.md",".planning/milestones/v1.2-phases/13-vdp2-composition-and-original-graphics-play/13-02-SUMMARY.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-01-PLAN.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-01-SUMMARY.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-02-PLAN.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-02-SUMMARY.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-03-PLAN.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-03-SUMMARY.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-ARCHIVE-FIX.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-BACKGROUND-PREFLIGHT.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-BACKGROUND-RESEARCH.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-CONTEXT.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-EFFICIENCY-FIX.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-INSTALLED-ADVERSARIAL.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-PATTERNS.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-PROVENANCE-FIX.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-RESEARCH.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-REVIEW-DISPOSITION.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-REVIEW-FIX.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-REVIEW.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-SECURITY.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-UI-REVIEW.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-UI-SPEC.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-VALIDATION.md","CMakeLists.txt","cmake/VirtuaSaturnConfig.cmake.in","docs/graphics-profile.md","docs/original-graphics-game.md","docs/qualification.md","include/virtuasaturn/core.h","scripts/build_sh2_tracer.py","scripts/check.py","scripts/check.sh","scripts/sh2_admission.py","src/core.c","src/headless.c","src/host/macos/appkit_host.h","src/host/macos/appkit_host.m","src/host/macos/main.m","tests/appkit_background_smoke.m","tests/appkit_host_runner.py","tests/direct_load_contract.c","tests/execution_contract.c","tests/execution_overflow.c","tests/fixtures/original-four-cell-graphics/manifest.json","tests/fixtures/original-four-cell-graphics/program.s","tests/fixtures/original-game/manifest.json","tests/fixtures/original-game/program.s","tests/fixtures/sh2-diagnostic/README.md","tests/fixtures/sh2-diagnostic/encode.py","tests/fixtures/sh2-diagnostic/manifest.json","tests/fixtures/sh2-diagnostic/program.s","tests/fixtures/sh2-tracer/README.md","tests/fixtures/sh2-tracer/manifest.json","tests/fixtures/sh2-tracer/program.s","tests/fixtures/sh2-tracer/workram-h.ld","tests/fixtures/shared-interaction/README.md","tests/fixtures/shared-interaction/encode.py","tests/fixtures/shared-interaction/manifest.json","tests/fixtures/shared-interaction/program.s","tests/fixtures/smpc-pad/manifest.json","tests/fixtures/smpc-pad/program.s","tests/fixtures/vdp1-diagnostic/expected-vectors.json","tests/fixtures/vdp1-diagnostic/manifest.json","tests/fixtures/vdp1-diagnostic/program.s","tests/fixtures/vdp2-frame/manifest.json","tests/fixtures/vdp2-frame/program.s","tests/graphics_profile_contract.c","tests/graphics_work_overflow.c","tests/headless_record.py","tests/installed/CMakeLists.txt","tests/installed/consumer.c","tests/installed/graphics_consumer.c","tests/installed_consumer.py","tests/installed_copy_contract.py","tests/interaction_record.py","tests/lifecycle_smoke.c","tests/media_contract.c","tests/original_game_contract.c","tests/original_game_record.py","tests/original_graphics_game_contract.c","tests/original_graphics_game_runner.py","tests/persistence_contract.c","tests/profile_contract.c","tests/qualification_evidence_contract.py","tests/shared_machine_contract.c","tests/smpc_contract.c","tests/tracer_record.py","tests/vdp1_diagnostic_contract.c","tests/vdp1_diagnostic_contract_runner.py","tests/vdp2_frame_contract.c","tests/vdp2_frame_contract_runner.py"]
covered_digest: "v4:sha256:a975444fe9e6788fc657553b7cdc553c80269b6ae7cb1d5abf77b68b0bfd0d4a"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 13/13
  gaps_closed: []
  gaps_remaining: []
  regressions: []
decision_coverage: {honored: 0, total: 0, not_honored: []}
human_verification: []
---

# Phase 13: VDP2 composition and original graphics play Verification Report

**Phase Goal:** Consumers can view complete RGB555 sprite/background composition and reproduce a distinct original guest's input-driven interaction, ending and replay.
**Initial behavioral evidence:** 2026-11-11T05:13:00Z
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

The shared Phase 14 validation proof changed only its owner-required frontmatter status from `complete` to `validated`; task/evidence coverage, green Nyquist/wave-0 fields and all substantive content are unchanged. This verification action confirms unchanged software since the tested implementation point and revalidates both current actual canonical records against source hashes and stored owner/invocation/artifact/PNG identities. The earlier current-source analysis and original 13/13 goal verdict below remain upheld. No new test, app or broad review ran. The owning CLI regenerated the entire existing covered set without adding report dependencies; global PROJECT/STATE/ROADMAP/REQUIREMENTS are not covered inputs. Historical evidence dates remain unchanged.

## Current-source re-verification

The stored current canonical observations were independently revalidated read-only in this verification action. Both records match all 63 recorded source identities, their actual CTest owner/invocation, exact required test set, installed source/header/archive/config/target/resource/tool identities, capture bytes and bounded PNG validation. Native and ASan/UBSan records each contain 31 running tests, no failures or skips; final wall times are 37.726056 and 50.373188 seconds, with installed routes at 15.532012 and 20.782804 seconds. Source is unchanged since the tested implementation point; subsequent edits are documentation only. These are reused actual behavioral runs under AUTONOMY's current-evidence policy, not new test executions or SUMMARY assertions. No native application, fixture setup or canonical command was launched by this refresh.

Current build changes were traced, rather than merely re-fingerprinted: Apple archive indexing preserves exact installed bytes; all six fixture recipes depend on both bounded builder modules; the removed direct graphics positive is owned by the same C assertion binary through `original_graphics_game_contract`, whose wrapper still checks all 49 checkpoints, full 143360-byte frames, lifecycle and real controls. Stored current wrapper evidence has 50 observations, split invariance, lifecycle/pending-input assertions and matching capture hashes in both modes. The current Phase 14 source/security/UI reviews cover these deltas; retained earlier review and evidence dates remain historical. See [current qualification](../../../../docs/qualification.md#final-schema-3-acceptance) and [review disposition](../14-installed-and-background-host-qualification/14-REVIEW-DISPOSITION.md).

Owner artifact queries passed every declared artifact again. Phase 11 key-link queries passed; Phases 12–13 retain the known prose/symbol endpoint heuristic misses. Manual tracing establishes canonical public bus → persistent post-CPU device cursor → completed publication → public copy, and CMake → two-module builder → admitted guest → actual assertion binary/runner. Their recorded current tests exercise those links. No unresolved debt marker, stub, disabled in-scope proof, hollow data source, circular runtime oracle or new reliance flag was found. The Darwin-only PNG mutation test is enabled on this host; neither current suite skipped it. Decision gate: “No trackable decisions in CONTEXT.md.” No shell probe or deferred human-check block is declared. Advisory (new scope, unevidenced): none.

All mapped requirements remain satisfied against current source and these actual owners. No requirement is orphaned, no must-have is deferred, no override/prohibition/backstop item is introduced, and no human verification is required. Physical input/scanout, ordinary foreground responder observations, hardware accuracy, broader hosts and rights/publication authority retain their documented inherited or unobserved limits. This refresh renews none of those authorities.

**Current score:** 13/13 verified; behavior-unverified: 0. COMP-01 through COMP-03 and GPLAY-01 through GPLAY-03 remain SATISFIED. All thirteen observable truths below remain enabled by the unchanged canonical compositor, public consumer, guest and strict wrapper. Current `graphics_profile_contract`, `graphics_work_overflow`, diagnostic and game-wrapper observations cover publication/retention/cancellation/sampling/partition/game invariants. The direct positive test name below is historical; its current owner is the retained stronger `original_graphics_game_contract` wrapper, not a missing execution route.

## Goal Achievement

### Observable Truths

Roadmap success criteria 1–5 lead the table. Rows 6–13 retain additional PLAN detail; overlapping publication, fault, reset and guest-ownership statements are deduplicated. All runtime claims have passing behavioral owners run by this verifier, rather than symbol-presence evidence alone.

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | The admitted VDP2 configuration composes the displayed VDP1 RGB sprite surface with NBG0 using source-supported priority; literal pixels distinguish transparency, opaque RGB black, background visibility and sprite overlap, with explicit disabled/unsupported-active outcomes. | VERIFIED | `src/core.c:959` validates the fixed tuple; `graphics_step` chooses opacity before masking bit15. `graphics_profile_contract` exercises `composed_partitions`, `composition_retention`, crop adjacency and ordered overlap; `vdp1_diagnostic_contract` independently checks composed literals and second-source overlap. Both passed. TV-off is black; NBG0-off remains sprite-only; active invalid tuple/encoding faults. |
| 2 | Copied RGB555 output contains only completed frames with correct identity; host refusals leave caller storage unchanged and drawing faults retain the last valid frame and its identity. | VERIFIED | `src/core.c:642` validates before copying the published slot. Candidate writes are isolated; `src/core.c:1089` switches slot and increments ID only at final completion. `drawing_tracer`, `composition_retention` and numerical-limit tests passed, including valid-frame-first faults, capacity/overlap/pointer sentinels and frame-ID overflow. |
| 3 | A distinct original guest or named graphics variant owns sprite commands, input-driven interaction, an ending and replay without host-side rules or drawing. | VERIFIED | Separate `original-four-cell-graphics/program.s` contains SMPC sampling, edge history, rules, `.L_DRAW`, command and pattern tables. Public C consumer only supplies input and reads observations; its expected rules do not feed rendering. Generic core has no fixture/hash/name/semantic-record recognition. `original_graphics_game_contract` passed actual play through ending and replay. |
| 4 | Equal logical input schedules at equal guest boundaries reproduce equal semantic results and complete raw frames across regular and irregular advance partitions, within the admitted work envelope. | VERIFIED | `original_graphics_game_contract.c:run` compares all eight semantic words, all143360 frame bytes, ID and accumulated work at50 boundaries; regular4096 versus repeating1/17/997/4096/211. Runner validates49 fixed checkpoints and27787264 ticks per main run, call<=4096 and actual work. Passed. |
| 5 | Reset/reload discards in-flight device work and stale sprite state; an independently expected diagnostic command sequence absent from gameplay also succeeds, demonstrating behavior without fixture recognition. | VERIFIED | Public `composition_cancellation` tests reset and reload at pixel17 before/after an earlier publication. Game `lifecycle` cancels later composition and reproduces initial/ending bytes. Diagnostic uses separate second-source/row-end/overlap commands; literal provenance and composed vectors pass through the generic engine. |
| 6 | Profile4 publishes a complete320x224 RGB555 frame only after71680 charged composition pixels; partial work never changes published bytes or identity. | VERIFIED | `drawing_tracer` observes71679 -> NOT_READY, zero-work, then final-pixel completion; category/total accounting is literal. `graphics_step` performs one candidate pixel per invocation, including disabled output, with O(1) final slot publication. Passed public contract. |
| 7 | Accepted change validates/latches configuration before ownership effects; later registers apply next transaction and unread NBG0 samples live after CPU. | VERIFIED | `graphics_register_write` validates before swapping surfaces and latches display/background choices; the admitted active tuple is fixed. Scheduler invokes `graphics_step` after CPU. `composition_latch_live` changes SPCTL mid-composition and writes NBG0 at the pixel1 timestamp on either side of the cursor; distinct literal outputs passed. Invalid configurations retain prior surface ownership in `composition_retention`. |
| 8 | Serialized calls retain staging/cursors across interruptions; zero calls do no work and sleeping CPU permits device progress. | VERIFIED | Public one/eight/4096/irregular partitions compare complete outputs/counters; zero-call work checks pass. `drawing_tracer` sleeps while the pending device finishes. Work preflight and private overflow tests verify exact numerical refusal with unchanged machine/result. No concurrent-handle safety claim is made. |
| 9 | Existing profiles1–3 retain their cadence, refusals and original-game behavior; the source-built diagnostic completes through the generic engine. | VERIFIED | Profile gating keeps profile3 `publish_vdp2_frame` cadence separate at `src/core.c:1564`. Fresh `profile_contract`, `output_capabilities`, `graphics_legacy_game`, `smpc_contract`, `vdp2_frame_contract` and strict diagnostic passed. Git diff from the pre-phase base shows no original-game fixture changes. |
| 10 | Fixed first input2097152 and524288 intervals have independent initial, interaction, counts0/1/2/3, ending and replay semantic/pixel expectations. | VERIFIED | Independently authored C `schedule` and `pixels` literals plus Python `CASES` validate wrong-cell/held/release, bounds/opposing input, duplicate collection, movement before A, terminal lock, Start priority and ignored Up. Main run ends at27787264; observed maximum action publication151552 fits the interval. |
| 11 | Player remains present after completion; targets disappear individually, bounded pips encode count, win appears only at3, Start restores initial pixels and held Start does not repeat. | VERIFIED | Full plus/diamond masks and transparent corners are checked at every checkpoint. Pip/win literals and guest state cover counts0–3; ID and sample-counter assertions distinguish Start edge from held Start. Fresh runner validates replay bytes equal initial and win differs. |
| 12 | Art stays within four cells and320x224; shapes/color carry state without guest text, labels, glyphs or fonts. | VERIFIED | Source command tables have four bounded anchors,16x16 plus,8x8 diamonds/pips and64x16 bar; patterns contain procedural words only. Public geometry/masks/blank adjacency checks pass. Verifier inspected actual initial/win PNGs; white plus, gold targets and green ending match the UI contract. |
| 13 | A copyable public consumer and bounded wrong-state/pixel/frame/admission controls establish evidence without host game/rendering logic. | VERIFIED | C consumer includes only public core header; CMake links canonical library and supplies fixture path. Fresh strict runner passed seven actual expectation/API controls, timeout/crash/launch/output/JSON/reaping controls and measurement mutations. Fresh offline source build/repeat admission passed17 negative controls. |

**Score:** 13/13 truths verified (0 present, behavior-unverified). No overrides, backstop truths, explicit prohibition blocks or reliance flags apply. Initialization, serialization and source-build prerequisites are declared; production paths establish the states used by tests.

### Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| `src/core.c` | Bounded canonical compositor/publication | VERIFIED | Substantive admission, cursor, live reads, private slots and final commit; wired into public advance/copy. |
| `tests/graphics_profile_contract.c` | Independent public literals and publication/sampling assertions | VERIFIED | Active CTest and strict diagnostic child; assertions pass. |
| `tests/fixtures/vdp1-diagnostic/expected-vectors.json` | Active actual composition cases | VERIFIED | Closed vector map and successful assertion-owner set checked by strict runner; absent/fabricated owners fail. |
| `tests/fixtures/original-four-cell-graphics/program.s` | Separate guest-owned game | VERIFIED | Offline build -> image -> public load/advance -> composed output; no stub. |
| `tests/fixtures/original-four-cell-graphics/manifest.json` | Provenance, admission and finite measurements | VERIFIED | Source/linker/product/repeat identity and fixed execution contract validated by fresh builder/runner. Local-use limits remain explicit. |
| `tests/original_graphics_game_contract.c` | Public semantic/pixel/full-frame consumer | VERIFIED | CMake target/CTest/runner invoke actual public-only execution; literal and behavioral assertions pass. |
| `tests/original_graphics_game_runner.py` | Bounded failure-sensitive validation | VERIFIED | CMake invokes it with actual runner, fixture, manifest and admission; real controls and captures validated. |

Both `verify.artifacts` queries passed (3/3 and4/4). The CLI's key-link heuristic reported six unverified links because PLAN `from` fields include symbol/prose names and indirect CMake/executable connections. This is a declaration-format limitation, not proof of missing wiring; every connection was manually traced below and exercised. No unsupported heuristic result is presented as WIRED evidence.

### Key Link Verification

| From | To | Via | Status | Details |
|---|---|---|---|---|
| `graphics_register_write` | `graphics_step` | Validated latched config and retained work | WIRED | Change assigns COMPOSING after admission/swap; advance checks this pending job each post-CPU timestamp. |
| `graphics_step` | `vs_instance_copy_video_frame` | Published index/identity | WIRED | Candidate slot becomes published only after final pixel; copy selects exactly that slot. |
| Diagnostic Python runner | Diagnostic/public-engine/overflow C children | CMake executable arguments and actual assertion-owner records | WIRED | `CMakeLists.txt:257`; runner collects each child and validates active owner set and negative results. |
| Guest SMPC/rules | Guest VDP1 commands | Sampled edges -> registers -> `.L_DRAW` | WIRED | Movement/mask/count/win select coordinates, source patterns and bar; guest issues start/erase/change. |
| Offline builder | Public game consumer | CMake source/product/evidence dependencies | WIRED | `CMakeLists.txt:309` declares binary and admission outputs; target depends on both. Focused review-fix recovery is retained in13-REVIEW-FIX; this verifier freshly built/admitted source separately. |
| Fixed schedule | Copied frames/RAM | Two fresh instances/public APIs | WIRED | Absolute timestamp events supplied to both; independent expectations and full byte/state comparisons at each boundary. |

### Data-Flow Trace (Level4)

| Artifact | Data | Source | Produces Real Data | Status |
|---|---|---|---|---|
| Canonical compositor | Candidate RGB555 word | Guest-written displayed VDP1 surface, opacity and live unread VDP2 VRAM | Yes; literal/config/cursor cases pass | FLOWING |
| Public copy | Complete bytes/ID | Final-pixel committed graphics slot | Yes;143360 actual bytes/capture and retention controls | FLOWING |
| Original game visuals | Player/targets/pips/win | Guest SMPC edges/rules modify guest commands/pattern selections | Yes; host expectation tables are observation-only | FLOWING |
| PNG/metadata evidence | Initial/win/replay previews | Actual public copied RGB555 payloads and matching state/ID/tick | Yes; PNG conversion does not supply expected machine output | FLOWING |

### Behavioral Spot-Checks

Existing Debug cache confirms `VS_ENABLE_APPKIT=OFF`. Exact `ctest -N` selection was inspected before execution; it contained only the nine named headless tests below, without automatic fixtures or installed/native validators.

```sh
ctest --test-dir build/graphics-headless -N --fixture-exclude-any '.*' -R '^(graphics_profile_contract|graphics_work_overflow|original_graphics_game_contract|vdp1_diagnostic_contract|graphics_legacy_game|profile_contract|output_capabilities|smpc_contract|vdp2_frame_contract)$'
ctest --test-dir build/graphics-headless --output-on-failure --no-tests=error --fixture-exclude-any '.*' -R '^(graphics_profile_contract|graphics_work_overflow|original_graphics_game_contract|vdp1_diagnostic_contract|graphics_legacy_game|profile_contract|output_capabilities|smpc_contract|vdp2_frame_contract)$'
```

| Behavior/check | Command/owner | Current result | Status |
|---|---|---|---|
| Composition, last-good/refusal/reset/live sampling | `graphics_profile_contract` | Passed0.12s | PASS |
| Numerical overflow/category/identity limits | `graphics_work_overflow` | Passed0.01s | PASS |
| Independent source diagnostic and actual failure controls | `vdp1_diagnostic_contract` | Passed0.65s; includes real baseline/drawing/engine/overflow children | PASS |
| Original guest interaction/replay/partitions/cancellation/captures/process controls | `original_graphics_game_contract` | Passed2.28s | PASS |
| Prior-route preservation | `graphics_legacy_game`, `profile_contract`, `output_capabilities`, `smpc_contract`, `vdp2_frame_contract` | All passed | PASS |
| All headless targets | `cmake --build build/graphics-headless --parallel 2` | Exit0; all targets built | PASS |
| Fresh original source/repeat build/admission | `python3 scripts/build_sh2_tracer.py --fixture original-four-cell-graphics --output-dir build/graphics-headless/evidence/phase13-verifier-build --verify --self-test` | Exit0;7104-byte product;17 admission controls passed | PASS |
| Capture comparison | Read actual capture metadata/raw bytes | Each143360 bytes; initial/replay equal, win differs; IDs1/7/8 | PASS |
| Whitespace | `git diff --check` | Exit0 | PASS |

CTest reported **100% tests passed, 0 tests failed out of9**, total3.87s. Each selected check completed under10s. No full workspace/canonical command, server, native app, installed consumer, fixture setup or hardware observation ran. Generated admission/capture outputs are ignored build evidence, not source edits.

### Probe Execution

Not applicable: no phase-declared `probe-*.sh`, conventional probe scripts, or PASS/stage-marker shell probe contract exists. The declared CTest consumers and offline builder were independently executed; SUMMARY narration was not substituted for them.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|---|---|---|---|---|
| COMP-01 | 01 | Admitted source-supported sprite/NBG0 priority | SATISFIED | Truths1,6,7; fixed tuple/opacity/live composition and diagnostic literals. |
| COMP-02 | 01/02 | Transparency/black/background/overlap and disabled/unsupported outcomes | SATISFIED | Truths1,7,10–12; public literals, TV/NBG0 disable and active fault controls. |
| COMP-03 | 01/02 | Complete copied frames/ID, refusal storage and drawing-fault retention | SATISFIED | Truths2,6,8; valid-frame-first fault and public copy canaries; final-pixel commit. |
| GPLAY-01 | 02 | Separate original guest owns interaction/ending/replay | SATISFIED | Truths3,10–13; source review plus actual fixed guest path. |
| GPLAY-02 | 02 | Equal semantic/full raw frame outcomes across partitions | SATISFIED | Truth4; actual full byte/state/identity/work comparisons at50 fixed boundaries. |
| GPLAY-03 | 01/02 | Reset/reload cancellation and distinct generic diagnostic sequence | SATISFIED | Truth5; public and game lifecycle, second-source/row-end/overlap diagnostic. |

All six Phase13 requirement IDs appear in PLAN frontmatter; no Phase13 orphaned requirement. Later roadmap Phase14 explicitly owns packaged/relocated consumers, background-native launch and native/sanitizer acceptance. Those are unclaimed future qualification, not Phase13 gaps. Full roadmap checked; no failed current must-have was deferred away.

### Eight Requirement-Edge Rows

| Row | Actual verifier evidence | Status |
|---|---|---|
| COMP-01/unclassified | Fixed tuple, sprite priority and literal composed diagnostic/public pixels | VERIFIED |
| COMP-02/adjacency | `composed_partitions` crop318/319/next-row and diagnostic row-end vectors | VERIFIED |
| COMP-02/empty | Transparent0000, opaque8000, disabled TV/NBG0 and active-invalid tests | VERIFIED |
| COMP-02/ordering | Independent sequential second-source overlap plus fixed sprite/background priority | VERIFIED |
| COMP-03/concurrency | Serialized interruption/partial-output/counter/refusal/fault/cancellation tests | VERIFIED |
| GPLAY-01/unclassified | Guest commands/rules/SMPC source and actual original-game consumer | VERIFIED |
| GPLAY-02/unclassified | Fixed absolute schedule, complete frames/state and measured bounded work | VERIFIED |
| GPLAY-03/unclassified | Mid-composition reset/reload and distinct source diagnostic | VERIFIED |

### UI Predicate Coverage

All23 UI rows were individually mapped to their predicates; grouping here avoids repeating the full strategy table. The original `13-VALIDATION.md` contains the row names.

| UI rows | Count | Evidence | Status |
|---|---|---|---|
| Empty/player,targets,ending,frame | 4 | NOT_READY canaries; initial/player masks; count3 pips/targets/bar; bar absent before win | VERIFIED |
| Loading/player,targets,ending,frame | 4 | Public final-pixel/partial checks and game pending-frame complete byte/ID retention | VERIFIED |
| Error/player,targets,ending,frame | 4 | Public valid-frame-first configuration/encoded/CPU/command/limit/busy faults retain all bytes/ID; host refusal canaries | VERIFIED |
| Populated/player,targets,ending,frame | 4 | Independent plus/diamond masks and pip/bar literals; semantic/full-frame partition equality | VERIFIED |
| Overflow/player,targets,ending | 3 | Four source command anchors; movement bounds/count<=3; bounded shapes/bar; public mask/adjacency checks | VERIFIED |
| Long text/player,ending | 2 | Guest source/pattern review: procedural plus/bar, no text/font/glyph commands or assets | VERIFIED |
| Partial/targets | 1 | Per-target collection/mask disappearance and exact pip count at intermediate checkpoints | VERIFIED |
| Zero-one-many/targets | 1 | Independent counts0/1/2/3, target masks and win iff3 | VERIFIED |

Actual public-copy initial/win PNGs were visually inspected by this verifier. Initial has the specified white plus, three gold targets, blue lanes and inactive pips; win has the player at cell3, no targets, three green pips and the green bar. Replay raw bytes equal initial. Metadata binds320x224/stride640, ticks2097152/15204352/17301504 and IDs1/7/8. The earlier target-hue wording issue is corrected in `docs/original-graphics-game.md:21`; no raster deviation exists. Native window appearance/physical input/scanout are outside this phase's authored-raster contract.

### Test Quality Audit

| Test file | Linked requirements | Active/skipped | Circular | Assertion level | Verdict |
|---|---|---|---|---|---|
| `graphics_profile_contract.c` | COMP-01/02/03,GPLAY-03 | Active; no disabled cases | No; literal words and guest-written test scenes | Value/behavioral | PASS |
| `graphics_work_overflow.c` | COMP-03 | Active; no disabled cases | No; explicitly injected unreachable arithmetic states, separate real public completion | Value/behavioral | PASS |
| `vdp1_diagnostic_contract.c` + runner | COMP-01/02/03,GPLAY-03 | Active; owner map enforced | No; literal surfaces/composed vectors, actual corrupted guest controls | Value/behavioral | PASS |
| `original_graphics_game_contract.c` + runner | GPLAY-01/02/03,COMP-02/03 | Active49 checkpoints plus initial/lifecycle; no disabled cases | No; independent schedule/masks. Frame equality alone proves determinism, while literal oracles establish meaning | Value/behavioral | PASS |

Disabled requirement tests:0. Circular expected-output generators:0. Insufficient requirement assertions:0. Capture files/PNG generation consume actual machine output for inspection; they do not generate the expected literals. Recorded work measurements are separately validated observations, not independent correctness or hardware oracles. Python's exact PASS/owner records are backed by successfully executed C assertions; removing active owners or corrupting real results is rejected.

### Anti-Patterns Found

None blocking or warning in the changed implementation files. Scanned all17 reviewed files for unreferenced TBD/FIXME/XXX and cleanup/stub markers; no matches. No empty user-visible rendering path, host-side production rules, fixture-aware core, newly disabled requirement check or new dependency was found. CMake's missing-admission-output finding is fixed: both output files and target dependencies are explicit; clean focused re-review and retained removal/regeneration evidence are in13-REVIEW/REVIEW-FIX. No historical native audit was repeated.

Adversarial checks targeted three plausible false passes: early publication/candidate leakage, configuration/encoding failure after a good frame, and matching yet meaningless guest outputs. Final-pixel/retention tests, active failure controls, independent literal masks/rules and full-frame comparisons falsify those concerns within the admitted model. No partially fulfilled current requirement, misleading sole proof or uncovered required error path was identified. Broader hardware/native/package claims remain unproved and unclaimed.

### Decision Coverage

`check.decision-coverage-verify` returned: **No trackable decisions in CONTEXT.md.** Its heuristic gate skipped with0/0; it did not claim coverage of unnumbered prose. Manual trace verifies bounded composition/output decisions in truths1/2/6–8; separate original guest/evidence decisions in3–5/9–13; UI/headless/qualification boundaries in the UI coverage and behavioral selection above. No vanished locked decision identified.

### Human Verification Required

None for Phase13. All asserted state transitions, publication/cleanup/order invariants and guest interactions were exercised by current automated checks. Authored visual states also have actual copied-frame inspection. No deferred `<human-check>` block exists. Physical keyboard/scanout, hardware timing, native/background and installed-route qualification are not current success criteria; Phase14 and standing authority stops remain unchanged.

### Gaps Summary

No blocking gaps, uncertain must-haves or behavior-unverified truths remain within Phase13. Complete composed output and the distinct guest's input-driven interaction, ending and replay are observably achieved through the canonical public boundary. This report makes software-model claims only. Parent/orchestrator owns commit and phase transition; this verifier changed no source and committed nothing.

---

_Verified: 2026-11-11T05:13:00Z_
_Verifier: the agent (gsd-verifier)_
