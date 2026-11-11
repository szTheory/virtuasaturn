---
phase: 12-bounded-vdp1-drawing-and-framebuffer-lifecycle
verified: 2026-11-11T08:42:33Z
initial_verified: 2026-11-11T03:45:20Z
status: passed
score: 10/10 must-haves verified
covered_files: [".planning/milestones/v1.2-evidence/README.md",".planning/milestones/v1.2-evidence/native.json",".planning/milestones/v1.2-evidence/native/fault.png",".planning/milestones/v1.2-evidence/native/initial.png",".planning/milestones/v1.2-evidence/native/legacy-initial.png",".planning/milestones/v1.2-evidence/native/replay.png",".planning/milestones/v1.2-evidence/native/win.png",".planning/milestones/v1.2-evidence/sanitize.json",".planning/milestones/v1.2-evidence/sanitize/fault.png",".planning/milestones/v1.2-evidence/sanitize/initial.png",".planning/milestones/v1.2-evidence/sanitize/legacy-initial.png",".planning/milestones/v1.2-evidence/sanitize/replay.png",".planning/milestones/v1.2-evidence/sanitize/win.png",".planning/milestones/v1.2-phases/12-bounded-vdp1-drawing-and-framebuffer-lifecycle/12-01-PLAN.md",".planning/milestones/v1.2-phases/12-bounded-vdp1-drawing-and-framebuffer-lifecycle/12-01-SUMMARY.md",".planning/milestones/v1.2-phases/12-bounded-vdp1-drawing-and-framebuffer-lifecycle/12-02-PLAN.md",".planning/milestones/v1.2-phases/12-bounded-vdp1-drawing-and-framebuffer-lifecycle/12-02-SUMMARY.md",".planning/milestones/v1.2-phases/12-bounded-vdp1-drawing-and-framebuffer-lifecycle/12-CONTEXT.md",".planning/milestones/v1.2-phases/12-bounded-vdp1-drawing-and-framebuffer-lifecycle/12-ENGINE-RESEARCH.md",".planning/milestones/v1.2-phases/12-bounded-vdp1-drawing-and-framebuffer-lifecycle/12-RESEARCH.md",".planning/milestones/v1.2-phases/12-bounded-vdp1-drawing-and-framebuffer-lifecycle/12-REVIEW-DISPOSITION.md",".planning/milestones/v1.2-phases/12-bounded-vdp1-drawing-and-framebuffer-lifecycle/12-REVIEW-FIX.md",".planning/milestones/v1.2-phases/12-bounded-vdp1-drawing-and-framebuffer-lifecycle/12-REVIEW.md",".planning/milestones/v1.2-phases/12-bounded-vdp1-drawing-and-framebuffer-lifecycle/12-SECURITY.md",".planning/milestones/v1.2-phases/12-bounded-vdp1-drawing-and-framebuffer-lifecycle/12-VALIDATION.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-01-PLAN.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-01-SUMMARY.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-02-PLAN.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-02-SUMMARY.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-03-PLAN.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-03-SUMMARY.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-ARCHIVE-FIX.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-BACKGROUND-PREFLIGHT.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-BACKGROUND-RESEARCH.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-CONTEXT.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-EFFICIENCY-FIX.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-INSTALLED-ADVERSARIAL.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-PATTERNS.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-PROVENANCE-FIX.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-RESEARCH.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-REVIEW-DISPOSITION.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-REVIEW-FIX.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-REVIEW.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-SECURITY.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-UI-REVIEW.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-UI-SPEC.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-VALIDATION.md","AGENTS.md","CMakeLists.txt","cmake/VirtuaSaturnConfig.cmake.in","docs/graphics-profile.md","docs/original-graphics-game.md","docs/qualification.md","include/virtuasaturn/core.h","scripts/build_sh2_tracer.py","scripts/check.py","scripts/check.sh","scripts/sh2_admission.py","src/core.c","src/headless.c","src/host/macos/appkit_host.h","src/host/macos/appkit_host.m","src/host/macos/main.m","tests/appkit_background_smoke.m","tests/appkit_host_runner.py","tests/direct_load_contract.c","tests/execution_contract.c","tests/execution_overflow.c","tests/fixtures/original-four-cell-graphics/manifest.json","tests/fixtures/original-four-cell-graphics/program.s","tests/fixtures/original-game/manifest.json","tests/fixtures/original-game/program.s","tests/fixtures/sh2-diagnostic/README.md","tests/fixtures/sh2-diagnostic/encode.py","tests/fixtures/sh2-diagnostic/manifest.json","tests/fixtures/sh2-diagnostic/program.s","tests/fixtures/sh2-tracer/README.md","tests/fixtures/sh2-tracer/manifest.json","tests/fixtures/sh2-tracer/program.s","tests/fixtures/sh2-tracer/workram-h.ld","tests/fixtures/shared-interaction/README.md","tests/fixtures/shared-interaction/encode.py","tests/fixtures/shared-interaction/manifest.json","tests/fixtures/shared-interaction/program.s","tests/fixtures/smpc-pad/manifest.json","tests/fixtures/smpc-pad/program.s","tests/fixtures/vdp1-diagnostic/expected-vectors.json","tests/fixtures/vdp1-diagnostic/manifest.json","tests/fixtures/vdp1-diagnostic/program.s","tests/fixtures/vdp2-frame/manifest.json","tests/fixtures/vdp2-frame/program.s","tests/graphics_profile_contract.c","tests/graphics_work_overflow.c","tests/headless_record.py","tests/installed/CMakeLists.txt","tests/installed/consumer.c","tests/installed/graphics_consumer.c","tests/installed_consumer.py","tests/installed_copy_contract.py","tests/interaction_record.py","tests/lifecycle_smoke.c","tests/media_contract.c","tests/original_game_contract.c","tests/original_game_record.py","tests/original_graphics_game_contract.c","tests/original_graphics_game_runner.py","tests/persistence_contract.c","tests/profile_contract.c","tests/qualification_evidence_contract.py","tests/shared_machine_contract.c","tests/smpc_contract.c","tests/tracer_record.py","tests/vdp1_diagnostic_contract.c","tests/vdp1_diagnostic_contract_runner.py","tests/vdp2_frame_contract.c","tests/vdp2_frame_contract_runner.py"]
covered_digest: "v4:sha256:4d2064d03f30b9892318bd073c2f04ec181a23e9cb3ba138bb0ae9da212c0dce"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 10/10
  gaps_closed: []
  gaps_remaining: []
  regressions: []
human_verification: []
decision_coverage: {honored: 0, total: 0, not_honored: []}
---

# Phase 12: Bounded VDP1 Drawing and Framebuffer Lifecycle Verification

**Phase Goal:** Guest code produces bounded normal RGB sprites through admitted VDP1 memory, controls and drawing/display buffers, with deterministic faults and no partial successful output.
**Initial behavioral evidence:** 2026-11-11T03:45:20Z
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

The shared Phase 14 validation proof changed only its owner-required frontmatter status from `complete` to `validated`; task/evidence coverage, green Nyquist/wave-0 fields and all substantive content are unchanged. This verification action confirms unchanged software since the tested implementation point and revalidates both current actual canonical records against source hashes and stored owner/invocation/artifact/PNG identities. The earlier current-source analysis and original 10/10 goal verdict below remain upheld. No new test, app or broad review ran. The owning CLI regenerated the entire existing covered set without adding report dependencies; global PROJECT/STATE/ROADMAP/REQUIREMENTS are not covered inputs. Historical evidence dates remain unchanged.

## Current-source re-verification

The stored current canonical observations were independently revalidated read-only in this verification action. Both records match all 63 recorded source identities, their actual CTest owner/invocation, exact required test set, installed source/header/archive/config/target/resource/tool identities, capture bytes and bounded PNG validation. Native and ASan/UBSan records each contain 31 running tests, no failures or skips; final wall times are 37.726056 and 50.373188 seconds, with installed routes at 15.532012 and 20.782804 seconds. Source is unchanged since the tested implementation point; subsequent edits are documentation only. These are reused actual behavioral runs under AUTONOMY's current-evidence policy, not new test executions or SUMMARY assertions. No native application, fixture setup or canonical command was launched by this refresh.

Current build changes were traced, rather than merely re-fingerprinted: Apple archive indexing preserves exact installed bytes; all six fixture recipes depend on both bounded builder modules; the removed direct graphics positive is owned by the same C assertion binary through `original_graphics_game_contract`, whose wrapper still checks all 49 checkpoints, full 143360-byte frames, lifecycle and real controls. Stored current wrapper evidence has 50 observations, split invariance, lifecycle/pending-input assertions and matching capture hashes in both modes. The current Phase 14 source/security/UI reviews cover these deltas; retained earlier review and evidence dates remain historical. See [current qualification](../../../../docs/qualification.md#final-schema-3-acceptance) and [review disposition](../14-installed-and-background-host-qualification/14-REVIEW-DISPOSITION.md).

Owner artifact queries passed every declared artifact again. Phase 11 key-link queries passed; Phases 12–13 retain the known prose/symbol endpoint heuristic misses. Manual tracing establishes canonical public bus → persistent post-CPU device cursor → completed publication → public copy, and CMake → two-module builder → admitted guest → actual assertion binary/runner. Their recorded current tests exercise those links. No unresolved debt marker, stub, disabled in-scope proof, hollow data source, circular runtime oracle or new reliance flag was found. The Darwin-only PNG mutation test is enabled on this host; neither current suite skipped it. Decision gate: “No trackable decisions in CONTEXT.md.” No shell probe or deferred human-check block is declared. Advisory (new scope, unevidenced): none.

All mapped requirements remain satisfied against current source and these actual owners. No requirement is orphaned, no must-have is deferred, no override/prohibition/backstop item is introduced, and no human verification is required. Physical input/scanout, ordinary foreground responder observations, hardware accuracy, broader hosts and rights/publication authority retain their documented inherited or unobserved limits. This refresh renews none of those authorities.

### Current observable truths

| # | Truth retained or progressed | Status | Current evidence |
|---|---|---|---|
| 1 | Guest VDP1 memory/register access has bounded spans, widths/alignment and reset/reload initialization. | VERIFIED | Current `graphics_memory`/`graphics_register_write` plus public bus/initialization and assembled diagnostic assertions pass. |
| 2 | Guest start, erase, owner/swap and idle/incomplete protection follow the admitted lifecycle. | VERIFIED | Current `drawing_tracer`, `transitions`, diagnostic lifecycle/partition assertions; change now begins bounded composition before completed publication. |
| 3 | Sequential normal RGB sprites and END produce independent multi-source/instance pattern pixels. | VERIFIED | Current literal row-end/overlap, diagnostic source-address observations and composed vectors pass through the canonical engine. |
| 4 | Zero/tiny/max requests obey finite CPU/device/category/transaction envelopes. | VERIFIED | Current partition, reachable-limit and overflow tests; composition now performs at most 71680 charged pixels within the same 468992 total bound. Historical “composition remains zero” applied only before Phase 13. |
| 5 | Unsupported/range/limit faults are deterministic and publish no partial successful frame. | VERIFIED | Current malformed-command/bus/transition/limit tests and `composition_retention` exercise typed sticky faults and last-frame/identity retention. |
| 6 | Persistent cursors preserve CPU-before-device sampling, sleep drainage, partition equivalence and reset/reload cancellation. | VERIFIED | Current `live_sampling`, `cancellation_and_cpu_fault`, `composition_latch_live` and `composition_cancellation` pass. |
| 7 | Raw reads follow drawing ownership; public copy exposes only completed output with atomic refusals. | VERIFIED | Current bus/owner and copy sentinels; NOT_READY holds before first completion, then the completed frame/identity is retained through partial work and faults. Phase 12's always-unavailable host copy was intentionally replaced by Phase 13 publication. |
| 8 | Profiles 1–3, enum ordinals and original-game behavior retain their contract. | VERIFIED | Current profile/output and legacy-game tests plus separate profile-3 periodic publication; no original-game fixture change. |
| 9 | Active vectors have real assertion owners and failure-sensitive bounded validation. | VERIFIED | Current strict diagnostic resolves drawing/lifecycle/composition owners and real mismatch/process/metadata controls; independent C literals remain the oracle. |
| 10 | Original diagnostic products are reproducible from complete bounded source/tool provenance. | VERIFIED | Current primary/repeat admissions match source/linker/product identities and negative-control lists; both builder and `sh2_admission.py` participate in dependencies and provenance. |

**Current score:** 10/10 verified; behavior-unverified: 0. DRAW-01 through DRAW-05 remain SATISFIED. Phase 13's completed publication/composition is the roadmap's planned next stage; all drawing, fault, atomicity and finite-work requirements still apply.

## Historical initial verification

The following original truth table, stage-specific artifact descriptions and command results retain their original evidence date. Current stage availability, assertion owners and continued requirement coverage are established above; historical unavailable/pending statements are not current-source claims.

### Goal Achievement

### Observable Truths

The five roadmap criteria are retained verbatim below. Additional distinct PLAN truths are merged into rows 6–10; repeated bus/lifecycle/pixel/limit claims map to rows 1–5. No declared prohibitions, backstop truths or overrides occur in either plan.

| # | Truth | Status | Code and executed evidence |
|---|---|---|---|
| 1 | Public diagnostic observations show guest access to bounded VDP1 VRAM and admitted registers with specified width/alignment and initialized reset/reload state. | VERIFIED | `src/core.c:943–1013,1091–1156,1256–1276` validates complete spans, directions and word controls; `clear_execution_state` clears device state. Passing `bus_edges`, `isolated_instances_and_initialization` and diagnostic guest reports exercise byte/word/long edges, alignment, refusal canaries and reset/load. |
| 2 | Guest controls determine source-backed drawing start, erase, drawing/display ownership and buffer switching; idle produces no drawing and incomplete work never becomes displayed. | VERIFIED | `graphics_register_write` gates start → DRAWN → ERASE → ERASED → CHANGED; END alone cannot swap. Passing `drawing_tracer`, `transitions`, diagnostic `lifecycle_observations` and `drawing_partition` observe raw owner words, idle/incomplete/END, CEF/BEF, completed front erase and rejected early/duplicate changes. |
| 3 | Sequential normal RGB sprite commands and an end marker produce independently expected pattern pixels for multiple source addresses and sprite instances. | VERIFIED | `graphics_step` fetches 16 words, validates normal/END and full source/rectangle, then applies transparent/RGB/row-end rules. Passing literal rows and guest framebuffer-load reports establish red/green/black, transparent retention, second-end-code termination/row restart and overlap. `observe_overlap` reads actual guest commands, source words and output at sources 05c00240/05c00220, position (3,3). |
| 4 | Zero-work, tiny-partition and maximum-work advance requests obey finite CPU/device envelopes covering command traversal, pattern reads, pixel writes and erase, with the composition budget explicitly bounded for Phase 13. | VERIFIED | `vs_instance_advance` preflights the whole budget and permits one `graphics_step` after CPU per timestamp. Passing `drawing_partitions`, `reachable_limits`, diagnostic four-partition observations and `graphics_work_overflow` establish actual categories, zero/1/8/4096/irregular partitions, 4097 refusal, exact record/read/full-erase bounds and atomic integer refusal. Composition remains zero; 71680/468992 composition/transaction caps are discoverable and documented. |
| 5 | Unsupported active commands/configurations, invalid ranges and exhausted limits produce the specified deterministic guest/device faults without exposing partial work as a new successful frame. | VERIFIED | Command/configuration/range/transition/limit faults are typed; `graphics_fault` clears CPU provenance, and the advance loop stops sticky faults. Passing malformed commands, bus/transition/limit cases and CPU-fault cancellation exercise first-fault behavior, retained charged work and unchanged frame-output canaries after partial drawing/change/fault. |
| 6 | Persisted fetch/read/write/erase cursors preserve CPU-before-device live sampling, sleeping-job drainage, partition equivalence and reset/reload cancellation. | VERIFIED | Instance holds command words, pending pixel and erase cursor; `terminal_waiting` includes device work. Passing `live_sampling` distinguishes before/after command/source reads and the latched pending write. `cancellation_and_cpu_fault` resets/reloads during fetch/write/erase, checks generation semantics and proves a CPU fault skips its device unit. |
| 7 | Raw framebuffer reads follow drawing ownership; host copying stays NOT_READY with untouched outputs, including after faults or change. | VERIFIED | `graphics_memory` selects `drawing_surface`; swap changes that index only. No profile-4 publication call exists. `vs_instance_copy_video_frame` refuses before copying; diagnostic `no_frame` and engine canaries exercise partial, changed and faulted states. |
| 8 | Profiles 1–3, existing enum ordinals and original-game behavior retain their established contract. | VERIFIED | Graphics bus/scheduler paths are profile-4 gated; periodic VDP2 publication remains profile 3 only. Passing `profile_contract` asserts old ordinals/metadata/refusal preservation, `output_capabilities` preserves outputs, and direct `graphics_legacy_game` exercises independent semantic/literal/full-frame/partition/replay assertions. Broader current preservation evidence is retained in `12-REVIEW-FIX.md`, not substituted for these fresh checks. |
| 9 | Active vectors have real public assertion owners, and bounded diagnostic validation rejects wrong pixels/markers, stale overlap/measurements, malformed/missing/false records and process failures. | VERIFIED | Runner `validate_active` requires successful diagnostic/engine observations, `validate_drawing` binds all four actual records to manifest measurements, and C literals remain independent of JSON. Passing runner executes real mismatch children plus changed guest source/position, metadata, per-partition count, JSON, timeout/reap/output/launch/exit/signal controls. Composition remains pending. |
| 10 | The original diagnostic is source-built twice with current provenance and fixed offline tools, independently of the pixel oracle, without a new dependency or rights claim. | VERIFIED | Fresh `build_sh2_tracer.py --fixture vdp1-diagnostic --verify --self-test` admits the current source, pinned five tools, ELF/map/opcodes/spans and measurement types; produces identical repeat ELF/raw identities and passes all 18 admission controls. Assembly itself programs VRAM/MMIO and loads framebuffer/EDSR reports. Manifest retains local-use and undecided redistribution limits. |

**Score:** 10/10 truths verified; 0 present-but-behavior-unverified. Behavioral statuses above depend on passing named contract tests, not symbol presence. No incidental-ordering, undeclared-precondition or fixture-only reliance was identified: production ordering is explicit, and public tests supply guest images through the actual loader.

### Required Artifacts

Both owner-CLI `verify.artifacts` calls returned all_passed (5/5 each). Substantive implementation and actual consumers were also read:

| Artifact | Expected / actual wiring | Status |
|---|---|---|
| `src/core.c` | Canonical VRAM/register bus, resumable graphics engine, reset and scheduler; public APIs call these paths | VERIFIED |
| `include/virtuasaturn/core.h` | Appended stage/fault/job/work declarations consumed by core, headless and public tests | VERIFIED |
| `tests/graphics_profile_contract.c` | Real guest stores/loads, independent raw literals and lifecycle/order/fault/limit assertions; linked to canonical library and CTest | VERIFIED |
| `tests/graphics_work_overflow.c` | Full-state integer preflight controls; private setup is limited to unreachable counter-boundary state, rendering uses guests | VERIFIED |
| `docs/graphics-profile.md` | Exact current bus/control/progress/finite-work policy and Phase 13 boundary; matches inspected code | VERIFIED |
| `tests/fixtures/vdp1-diagnostic/program.s` | Original baseline and active guest drawing/report/erase/change entries, built by registered fixture command | VERIFIED |
| `tests/fixtures/vdp1-diagnostic/manifest.json` | Current source/product/tool/recipe/bounds/measurement/authority record, consumed by builder and runner | VERIFIED |
| `tests/vdp1_diagnostic_contract.c` | Public loader/advance/read observations and independent literals, executed by baseline/drawing/runner tests | VERIFIED |
| `tests/vdp1_diagnostic_contract_runner.py` | Bounded real-child and active-vector/process validation, wired in CMake with manifest/fixture/engine arguments | VERIFIED |
| `tests/fixtures/vdp1-diagnostic/expected-vectors.json` | Active drawing/lifecycle/limits and explicitly pending composition; validated against actual assertion owners | VERIFIED |

### Key Link Verification

The CLI key-link heuristic returned negative results because PLAN `from`/`to` entries include symbol descriptions and composite endpoints rather than literal file paths/references. These are parser misses, not missing code. All six declared links were resolved by direct source tracing and runtime contracts:

| From | To / via | Status |
|---|---|---|
| `data_pointer` / `write_guest_data` | Profile-4 `graphics_memory` / `graphics_register_write`, complete-span admission before effects | WIRED |
| `vs_instance_advance` | Persistent `graphics_step`, only after successful CPU work; `graphics_pending` prevents premature WAITING | WIRED |
| `graphics_profile_contract` | Actual `vs_instance_load_direct`, `vs_instance_advance`, `vs_instance_read_memory` public calls | WIRED |
| Fixture builder / CMake | Registered diagnostic source and manifest, closed offline build, independent repeat products | WIRED |
| Diagnostic C consumer | Loaded authored guest → actual MMIO/VRAM/guest framebuffer loads → public memory reads | WIRED |
| Diagnostic Python runner | C child/engine observations → strict vectors and live manifest comparison → bounded failure classification | WIRED |

### Data-Flow Trace (Level 4)

| Observed value | Actual source and flow | Status |
|---|---|---|
| Literal VDP1 surface words | Authored source → assembled copied guest → CPU VRAM stores → charged device source reads/pending writes → canonical drawing surface → public reader | FLOWING |
| Guest framebuffer/status reports | Actual guest drawing-window/EDSR loads → WorkRAM stores → `read_memory` → independent C literals | FLOWING |
| Overlap provenance | Public read of guest-copied commands → calculated real source addresses → public source reads and framebuffer words → exact runner record | FLOWING |
| Work measurements | Actual CPU attempts and charged category increments → public results/work query → four child records → manifest comparison | FLOWING |
| Complete host frame | No profile-4 producer; unavailable by explicit Phase 12 contract, with untouched refusal outputs | N/A — Phase 13 |

No static success return, hollow data input or fixture-recognition render path was found.

### Behavioral Spot-Checks

Current `build/graphics-headless/CMakeCache.txt` has `VS_ENABLE_APPKIT:BOOL=OFF`. Before execution, exact CTest selections were inspected with `-N --fixture-exclude-any '.*'`; only the named tests appeared. Each test below ran separately with:

`ctest --test-dir build/graphics-headless --output-on-failure --no-tests=error --fixture-exclude-any '.*' -R '^NAME$'`

| Named test / command | Observed result | Status |
|---|---|---|
| `graphics_profile_contract` | All public bus/literal/order/cancellation/lifecycle/limit predicates passed; 0.05 s total | PASS |
| `graphics_work_overflow` | Atomic full-budget and sleeping pending-work checks; 0.02 s | PASS |
| `vdp1_diagnostic_baseline` | Preserved baseline public assertions; 0.01 s | PASS |
| `vdp1_diagnostic_drawing` | Actual source-built reports/overlap/work/ownership across four partitions; 0.04 s | PASS |
| `vdp1_diagnostic_contract` | Actual baseline/drawing/engine observations plus meaningful negative controls; 0.55 s | PASS |
| `graphics_legacy_game` | Direct old-game public semantic/pixel/full-frame regressions; 0.73 s | PASS |
| `profile_contract` | Existing IDs/ordinals/metadata/refusal outputs; 0.02 s | PASS |
| `output_capabilities` | Existing output availability/refusal contracts; 0.00 s | PASS |
| `cmake --build build/graphics-headless --target graphics_profile_contract graphics_work_overflow vdp1_diagnostic_contract` | Current canonical engine and consumers build | PASS |
| `cmake --build build/graphics-headless --target virtuasaturn-headless` | Current strict headless build, including all five graphics fault-name switch cases | PASS |
| `python3 scripts/build_sh2_tracer.py --fixture vdp1-diagnostic --output-dir build/graphics-headless/verifier-vdp1 --verify --self-test` | Fresh 2816-byte image; identical ELF/raw repeat products; 18 admission controls passed | PASS |
| `git diff --check` | No whitespace errors | PASS |

The first build invocation used a nonexistent underscore spelling of the headless target; the actual hyphenated target above then built successfully. No source fix or native attempt was involved. The full workspace suite was not repeated.

### Probe Execution

No documented/conventional `scripts/*/tests/probe-*.sh` exists for this phase. The actual declared offline fixture admission command was independently executed above; SUMMARY pass claims were not used as probe evidence.

### Requirements Coverage

| Requirement | Source plans | Description | Status | Actual evidence |
|---|---|---|---|---|
| DRAW-01 | 12-01, 12-02 | Bounded VDP1 memory/register width/alignment and initialization | SATISFIED | Truth 1; public bus edges, reset/load and assembled guest |
| DRAW-02 | 12-01, 12-02 | Guest start/erase/ownership/swap; idle/incomplete protection | SATISFIED | Truths 2, 6, 7; real lifecycle/owner/latch/cancellation predicates |
| DRAW-03 | 12-01, 12-02 | Sequential normal RGB sprites, END and multiple sources/instances | SATISFIED | Truth 3; independent literal rows, source provenance and real wrong-pixel failure |
| DRAW-04 | 12-01, 12-02 | Finite per-request/category/transaction work, zero/tiny requests and reserved composition envelope | SATISFIED | Truths 4, 6; reachable maxima/exhaustion, independent read-only exhaustion, full erase, integer preflight and explicit derived redundant bounds |
| DRAW-05 | 12-01, 12-02 | Deterministic invalid/limit faults with no new partial successful frame | SATISFIED | Truths 5, 7, 9; typed CPU/device attribution, sticky faults, output canaries and negative controls |

All five IDs mapped to Phase 12 in REQUIREMENTS are claimed by both plans; none is orphaned. No requirement was waived by a SUMMARY claim.

### Decision Coverage

Owner CLI: **No trackable decisions in CONTEXT.md.** The gate skipped with total=0, honored=0; no D-NN identifiers exist. Semantic section decisions were checked against actual implementation using the map in `12-VALIDATION.md`, especially live cursors, drawing-only observations, no fixture bypass and pending composition. No dropped decision was found.

### Test Quality Audit

| Test file | Linked requirements | Active / skipped | Oracle / strongest assertion | Verdict |
|---|---|---|---|---|
| `graphics_profile_contract.c` | DRAW-01..05 | Active; none disabled | Independent guest programs/literal raw words, multi-step state/refusal/cancellation/limit assertions | PASS |
| `graphics_work_overflow.c` | DRAW-04/05 | Active; none disabled | Entire instance/result preservation at integer boundary; real public pending-job setup | PASS |
| `vdp1_diagnostic_contract.c` | DRAW-01..05 | Active; none disabled | Independent C literals against assembled guest reports, source/table/position/owner and exact work records | PASS |
| `vdp1_diagnostic_contract_runner.py` | DRAW-01..05 | Active; none disabled | Actual successful children plus real wrong-pixel/marker/source/position and process controls; strict metadata mutations | PASS |

No circular pixel oracle or disabled requirement test was found. Builder product digests establish reproducibility/identity only; the independent literal and lifecycle assertions establish software behavior. Injected unreaped records test classification only; actual timeout controls separately observe owned-child reaping. No hardware-parity requirement is inferred from these model tests.

### Anti-Patterns Found

No unreferenced TBD/FIXME/XXX, TODO/HACK/PLACEHOLDER or disabled-test marker was found in the phase implementation files scanned. Zero initial state is populated by real guest/device paths; unavailable composition/frame output is deliberate scope rather than a rendered-data stub. No blocker or implementation warning remains. The clean independent review and fixes are recorded in `12-REVIEW.md` and `12-REVIEW-FIX.md`; the actual corrected provenance/measurement/fault-name code was inspected here.

### Human Verification Required

None. This phase delivers deterministic core behavior that the public software contracts observe automatically. No transition truth remains behavior-unverified. Hardware timing, physical scanout and native-host acceptance are outside this verdict.

### Gaps Summary and Evidence Limits

No Phase 12 goal gap remains. Phase 13 explicitly owns VDP2 composition, completed-frame bytes/identity/retention and separate graphics gameplay; Phase 14 owns installed/background-host acceptance. Those are roadmap boundaries, not waived Phase 12 failures. Raw partial VDP1 memory is intentionally readable and never represented as a new successful complete frame.

No native, canonical or installed test/app ran during this verification. The earlier failed installed/AppKit fixture attempt remains excluded evidence as recorded in `12-REVIEW-FIX.md`; its stop and closed allowances remain unchanged. These checks qualify only the admitted synthetic software profile, not Saturn timing, protected content, hardware, publication or release authority. Parent owns commit and transition; no owner action is needed.

---

_Verifier: the agent (gsd-verifier)_
