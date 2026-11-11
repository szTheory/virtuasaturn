---
phase: 14-installed-and-background-host-qualification
verified: 2026-11-11T08:42:33Z
initial_verified: 2026-11-11T08:02:51Z
status: passed
score: 9/9 must-haves verified
covered_files: [".planning/milestones/v1.2-evidence/README.md",".planning/milestones/v1.2-evidence/native.json",".planning/milestones/v1.2-evidence/native/fault.png",".planning/milestones/v1.2-evidence/native/initial.png",".planning/milestones/v1.2-evidence/native/legacy-initial.png",".planning/milestones/v1.2-evidence/native/replay.png",".planning/milestones/v1.2-evidence/native/win.png",".planning/milestones/v1.2-evidence/sanitize.json",".planning/milestones/v1.2-evidence/sanitize/fault.png",".planning/milestones/v1.2-evidence/sanitize/initial.png",".planning/milestones/v1.2-evidence/sanitize/legacy-initial.png",".planning/milestones/v1.2-evidence/sanitize/replay.png",".planning/milestones/v1.2-evidence/sanitize/win.png",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-01-PLAN.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-01-SUMMARY.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-02-PLAN.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-02-SUMMARY.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-03-PLAN.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-03-SUMMARY.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-ARCHIVE-FIX.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-BACKGROUND-PREFLIGHT.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-BACKGROUND-RESEARCH.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-CONTEXT.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-EFFICIENCY-FIX.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-INSTALLED-ADVERSARIAL.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-PATTERNS.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-PROVENANCE-FIX.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-RESEARCH.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-REVIEW-DISPOSITION.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-REVIEW-FIX.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-REVIEW.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-SECURITY.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-UI-REVIEW.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-UI-SPEC.md",".planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-VALIDATION.md","CMakeLists.txt","cmake/VirtuaSaturnConfig.cmake.in","docs/graphics-profile.md","docs/original-graphics-game.md","docs/qualification.md","include/virtuasaturn/core.h","scripts/build_sh2_tracer.py","scripts/check.py","scripts/check.sh","scripts/sh2_admission.py","src/core.c","src/headless.c","src/host/macos/appkit_host.h","src/host/macos/appkit_host.m","src/host/macos/main.m","tests/appkit_background_smoke.m","tests/appkit_host_runner.py","tests/direct_load_contract.c","tests/execution_contract.c","tests/execution_overflow.c","tests/fixtures/original-four-cell-graphics/manifest.json","tests/fixtures/original-four-cell-graphics/program.s","tests/fixtures/original-game/manifest.json","tests/fixtures/original-game/program.s","tests/fixtures/sh2-diagnostic/README.md","tests/fixtures/sh2-diagnostic/encode.py","tests/fixtures/sh2-diagnostic/manifest.json","tests/fixtures/sh2-diagnostic/program.s","tests/fixtures/sh2-tracer/README.md","tests/fixtures/sh2-tracer/manifest.json","tests/fixtures/sh2-tracer/program.s","tests/fixtures/sh2-tracer/workram-h.ld","tests/fixtures/shared-interaction/README.md","tests/fixtures/shared-interaction/encode.py","tests/fixtures/shared-interaction/manifest.json","tests/fixtures/shared-interaction/program.s","tests/fixtures/smpc-pad/manifest.json","tests/fixtures/smpc-pad/program.s","tests/fixtures/vdp1-diagnostic/expected-vectors.json","tests/fixtures/vdp1-diagnostic/manifest.json","tests/fixtures/vdp1-diagnostic/program.s","tests/fixtures/vdp2-frame/manifest.json","tests/fixtures/vdp2-frame/program.s","tests/graphics_profile_contract.c","tests/graphics_work_overflow.c","tests/headless_record.py","tests/installed/CMakeLists.txt","tests/installed/consumer.c","tests/installed/graphics_consumer.c","tests/installed_consumer.py","tests/installed_copy_contract.py","tests/interaction_record.py","tests/lifecycle_smoke.c","tests/media_contract.c","tests/original_game_contract.c","tests/original_game_record.py","tests/original_graphics_game_contract.c","tests/original_graphics_game_runner.py","tests/persistence_contract.c","tests/profile_contract.c","tests/qualification_evidence_contract.py","tests/shared_machine_contract.c","tests/smpc_contract.c","tests/tracer_record.py","tests/vdp1_diagnostic_contract.c","tests/vdp1_diagnostic_contract_runner.py","tests/vdp2_frame_contract.c","tests/vdp2_frame_contract_runner.py"]
covered_digest: "v4:sha256:5327d04f08fa2f7e4e4ece6a498ea370de6279783db0e306d278a168953508ea"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 9/9
  gaps_closed: []
  gaps_remaining: []
  regressions: []
decision_coverage: {honored: 0, total: 0, not_honored: []}
human_verification: []
---

# Phase 14: Installed and Background Host Qualification Verification Report

**Phase Goal:** Independent packaged consumers reproduce diagnostic and graphics-play behavior, and necessary native host observations run without taking focus under measured acceptance checks.
**Initial goal verification:** 2026-11-11T08:02:51Z
**Current metadata re-verification:** 2026-11-11T08:08:00Z
**Status:** passed
**Re-verification:** Yes — documentation-only validation lifecycle correction.

**Final comment/proof re-verification:** 2026-11-11T08:31:45Z

**Archive relocation re-verification:** 2026-11-11T08:42:33Z

## Archive relocation re-verification

The archived phase files differ from the pre-archive verified versions only in Markdown link destinations (19 files); plans, goals, historical dates and substantive evidence are preserved. All eighteen archived requirement descriptions are unchanged. Read-only validation confirms the same current source, seventeen preflight bindings, exact required/JUnit outcomes, stored owner/invocation/package/PNG records and portable observations; final native/sanitizer evidence remains 37.726056/50.373188 s, with 31 passing tests and no skips per mode. No software, test, app or review was run anew. The original goal score and evidence/authority limits remain upheld. The owning CLI regenerated the existing complete stable covered set at `.planning/milestones/v1.2-phases/`; every mapped input exists, with no volatile global or cross-report dependency. Requirements and closeout audit reside at `.planning/milestones/v1.2-REQUIREMENTS.md` and `.planning/milestones/v1.2-MILESTONE-AUDIT.md`.

## Final comment and proof re-verification

The only C-source delta clarifies the shared profile-3/4 SMPC comments in the public header and host; independently removing block comments leaves both files byte-identical to their preceding versions. No API, runtime path, oracle or limit changed. All 17 current preflight bindings match. Read-only revalidation confirms both final canonical records bind all 63 current source identities, exact required/JUnit outcomes, actual stored owner/invocation, installed package/artifacts and schema-3 PNG evidence. Each mode ran 31 tests without failures/skips: native 37.726056 s, sanitizer 50.373188 s; installed 15.532012/20.782804 s, payload 194471 bytes within the unchanged cap. These final observations supersede earlier numeric currentness claims below; earlier verification dates and measurements remain historical.

The first rebuilt sanitizer attempt reached its existing deadline without a recorded test failure; diagnosis, reaped process group and one passing same-source bounded retry are retained in qualification. Integration audit independently closes the comment finding and reports all three boundaries, five flows and eighteen requirement paths connected. Portable normalized observations retain the exact final report hashes and ten byte-identical project-only PNGs; relevant observations were compared against originals here, with process/run IDs and private paths absent. They are extracted evidence, not validator inputs or a new runtime run. See [final qualification](../../../../docs/qualification.md#final-schema-3-acceptance) and [portable evidence](../../v1.2-evidence/README.md).

The original goal score and all software-versus-physical/authority boundaries remain upheld. This verifier launched no test or application and repeated no broad review. The owning CLI regenerated the complete stable covered set, including both builder modules and portable proof, without adding cross-report dependencies.

## Documentation-only re-verification

The validation owner requires `status: validated`. The only change to `14-VALIDATION.md` since goal verification is `complete` → `validated`; its task/evidence map, `nyquist_compliant: true` and `wave_0_complete: true` are byte-for-byte preserved. This metadata now agrees with its recorded current passing coverage. Both canonical records were revalidated read-only against unchanged source and actual stored owner/invocation/artifact/PNG identities: 31 running tests per mode, no failures/skips, and the same 25.302024/55.041404-second observations. The 9/9 goal verdict and all evidence limits below remain unchanged. No new test or application was launched. The owning CLI regenerated the full existing covered-input set; global STATE/ROADMAP transitions are not covered inputs.

## Goal Achievement

The four roadmap success criteria are rows 1–4. Rows 5–9 add distinct PLAN predicates; other PLAN truths restate these criteria and are merged without reducing scope. SUMMARY narration located evidence but did not establish success.

### Observable Truths

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | One installed/relocated public consumer route reproduces independent diagnostic and graphics-play expectations against the packaged canonical core. | VERIFIED | Actual native and ASan/UBSan installed reports pass. Public-only `graphics_consumer.c` executes both admitted images against the relocated imported archive: baseline marker, raw overlap/composed border, independent game state/patterns, 11 boundaries, all 143360 frame bytes and identities across regular/irregular advances, ending/replay and reset. Exact installed header/archive identities and isolation are revalidated. |
| 2 | Wrong-pixel/semantic and malformed/limit/fault controls detect the intended failures; existing package/process controls retain distinct coverage without duplicate setup. | VERIFIED | Installed records contain actual wrong diagnostic marker/pixel, game semantic/pixel and withheld-input children with exact intended predicates. Current diagnostic/graphics/overflow and wrapper tests cover invalid commands/ranges/configuration, limits, retention and cancellation. Existing package disappearance/recovery, hostile copy, malformed output, crash, timeout/group reaping and cleanup-refusal coverage remains. Each mode records one primary install/relocation/external setup. |
| 3 | Automated host/test launch defaults to background operation, ordinary interactive use remains usable, and the production-view smoke observes the new route without taking focus. | VERIFIED | `main.m` parses automation/close intent before AppKit launch and requires actual Prohibited policy; `openBackground` creates only the shared production view/timer. Actual schema-3 smoke and both installed native records have 12 independent raw/state/bitmap/shell observations, 111 callbacks, zero own activation/window/key/order/responder/policy/notification counters, inactive/windowless safety samples and bounded cleanup. Interactive `open`, layout, mappings, repeat suppression and focus-loss handling are source-preserved. No new foreground/physical-input claim is made. |
| 4 | Relevant native/sanitizer canonical checks establish prior-route regression and new-route acceptance, with measured stage costs, coverage dispositions and concrete revisit triggers retained. | VERIFIED | Both current exact 31-test records pass without failures/skips; 25.302024/55.041404 seconds total, installed 13.389492/23.323185. Debug/source, relocated Release/NDEBUG and instrumented observations are distinct. Qualification/VALIDATION retain nested costs, failed-versus-current history, inherited input/layout evidence and source/platform/schema change triggers. |
| 5 | Explicit profile 4 preserves transaction frame identity and treats NOT_READY as waiting. | VERIFIED | Host capability/copy selects its explicit profile; profile 3 retains tick-derived checks while profile 4 requires completed nonzero transaction IDs. `refreshFrame` preserves waiting/last complete output on NOT_READY. Actual initial/reset waiting, completed IDs 1–6, fault retention, legacy frame 384 and ready/shell predicates pass. |
| 6 | Ordinary interactive startup retains its window, input mapping and presentation. | VERIFIED | Diff against the pre-Phase-14 host retains interactive NSWindow geometry/key/responder/activation path, unchanged shared draw/layout/text/key/repeat/focus-loss methods and original initializer defaulting to profile 3. The background-only ready status does not change interactive status. Existing foreground/input evidence is explicitly inherited; no exhausted diagnostic was replayed. |
| 7 | One copied relocated Release consumer setup retains package/process/copy/isolation controls and existing bounds. | VERIFIED | Copied CMake uses `find_package(... NO_DEFAULT_PATH)` and the installed imported target. Actual reports verify old prefix absent, roots isolated, complete compile/link/target closure, NDEBUG and mode instrumentation. Payload 194471 bytes, largest 49491, remains below 196608/65536; installed/setup and child deadlines remain unchanged. |
| 8 | Canonical required-test and evidence identities include current graphics/native routes and reject stale, missing or malformed reports. | VERIFIED | Fresh read-only validation compares exact required names/JUnit outcomes, all 63 recorded source hashes, original owner/run/invocation, generated admissions/tools/images, package artifacts/resources, schema 3, capture hashes and PNG bounds/chunks/CRCs/format/exact zlib dimensions. Current `qualification_evidence_contract` passed in both stored suites; source inspection confirms real stale/source/schema/missing/corrupt controls, including recomputed matching digests. |
| 9 | Current-source orchestrator preflight passes before bounded native launch. | VERIFIED | Parent preflight records reviewed exact smoke/production/installed/canonical invocations, compile-before-launch and renewed source review for each material repair. All 17 authoritative JSON source bindings independently recomputed equal current bytes. Standalone schema-3 smoke passes in 2.619959 seconds; both canonical records bind the final reviewed implementation. No source changed after the final tested point; later diffs are documentation only. |

**Score:** 9/9 truths verified; 0 present but behavior-unverified. No overrides, prohibitions or backstop items are declared. Production establishes initialization, awaited sequence and admitted inputs; no specific undeclared precondition, incidental ordering or fixture-only reliance was found.

### Required Artifacts

All three owner artifact queries pass (2/2 each); manual reads establish behavior and wiring beyond existence.

| Artifact | Expected | Status | Details |
|---|---|---|---|
| `tests/appkit_background_smoke.m` | Production timer/view and own-process safety observation | VERIFIED | Real host/core linkage; independent state/raw/rendered literals; counters refuse and record unsafe requests; actual lifecycle and controls pass. |
| `src/host/macos/appkit_host.m` | Shared view/timer and separate interactive/background opens | VERIFIED | Canonical public API drives the production view; explicit route, waiting/ready/fault and cleanup paths are exercised. |
| `tests/installed/graphics_consumer.c` | Independent public diagnostic/game consumer | VERIFIED | Public header only; copied Release links the relocated installed core; actual positive/negative observations and complete partition frames. |
| `tests/qualification_evidence_contract.py` | Sensitive evidence/required-set controls | VERIFIED | Valid synthetic baseline is explicitly validator input; changed schema/ownership/source/instrumentation/PNG inputs fail intended predicates and recover. It cannot qualify native execution. |
| `docs/qualification.md` | Current evidence delta, costs and limits | VERIFIED | Final canonical digests exactly equal disk; historical pairs labeled; authoritative nested measurements and boundary/change triggers retained. |
| `14-VALIDATION.md` | Edge/UI/threat dispositions and actual results | VERIFIED | Five edge/nine UI rows have explicit current or inherited evidence; failed attempts remain distinct from final acceptance. |
| Build/helper/launch closure | Bounded reproducible products and safe invocations | VERIFIED | Both builder modules fit unchanged source caps and all six fixture recipes depend on them; Apple deterministic archive indexing preserves exact installed bytes; wrappers pass explicit background flags. |

### Key Link Verification

The owner heuristic confirms both 14-02 links. The other five are heuristic misses: implementation uses header/class methods, executable arguments and dynamically selected build paths rather than literal target filenames. Direct call-site/CMake tracing and actual current observations establish each connection:

| From | To | Via | Status | Details |
|---|---|---|---|---|
| Production main | Shared host | Explicit profile/background initializer and selected open | WIRED | Policy is verified before finishLaunching; background open never calls interactive open/fallback. |
| Native wrapper | Background smoke | Registered executable plus explicit graphics/background args | WIRED | Success/control branches and production close use bounded background commands; retired integration main is quarantined. |
| Copied CMake | Installed canonical target | Relocated imported include/archive/link | WIRED | Actual package removal/recovery and exact artifact/instrumentation checks pass. |
| Canonical checker | Installed validator | Actual owner/invocation and all component identities | WIRED | Final validation reads the same setup-owned reports, exact mode and source/artifact closure. |
| Smoke wrapper | Standalone background report | Real timer/view capture and sensitive controls | WIRED | Actual schema-3 record, five capture files and success/control classifications inspected. |
| Canonical checker | Native canonical record | Exact generated test set, JUnit and stored component results | WIRED | Native report digest and all source/outcome/installed bindings independently match. |
| Canonical checker | Sanitizer canonical record | Instrumented core/source and copied Release consumers | WIRED | Sanitizer report and actual core flags/package identities match; no skipped result counts. |

### Data-Flow Trace (Level 4)

| Artifact | Data | Source and path | Produces Real Data | Status |
|---|---|---|---|---|
| Public diagnostic | Marker, raw surface and composed pixels | Original assembly → twice-built image → public copied load → canonical CPU/MMIO/device/compositor → public memory/frame copy → independent C literals | Yes | FLOWING |
| Public game | State, input-driven pixels, complete partition frames | Guest SMPC/rules/commands/patterns → canonical memory/device/composition → public RAM/frame reads; host supplies logical input only | Yes | FLOWING |
| Production view | RGB raster, shell and ready/fault states | Same public copied completed frame → production RGB555 conversion/layout/drawRect → actual detached AppKit cache bitmap → independent samples and retained PNG | Yes | FLOWING |
| Qualification | Outcomes, identities and costs | Actual bounded children/JUnit/setup owner/invocation → fail-closed parent validators → canonical records | Yes | FLOWING |

No user-visible dynamic value terminates in a fake static success, empty prop or mock. Deliberate policy constants and test oracle literals are not runtime data sources.

### Behavioral Spot-Checks

This verifier performed read-only checks in its own process, using current actual persisted runs as permitted by AUTONOMY for unchanged source. No new app, server, native diagnostic, fixture setup or full suite was launched. The two final canonical runs are behavioral evidence, not executions repeated by this verifier.

| Behavior/check | Command or observation | Result | Status |
|---|---|---|---|
| Current native and sanitizer evidence | Python imports `installed_consumer.validate_evidence`; actual stored owner and canonical invocation; independently checks exact REQUIRED/JUnit/source/archive/report hashes | Both pass; current canonical SHA-256 matches the final qualification table | PASS |
| Preflight freshness | Parse authoritative JSON and recompute SHA-256 for every path | All 17 bindings match | PASS |
| Current graphics wrapper owner | Read both retained game evidence files and verify raw capture hashes | 49 completed checkpoints, 50 observations, split invariance, lifecycle/pending-input and current work measurements; initial/replay bytes agree | PASS |
| Actual background acceptance | Read standalone and both canonical setup-owned schema-3 native reports | Standalone 2.619959 s; 12 checkpoints, 111 callbacks, zero unsafe events, complete cleanup/control evidence | PASS |
| Current raster/full shell | Independent stdlib PNG chunk/inflate/filter decoding of initial/win; separately run bounded production PNG validator for all retained installed captures | 1600×1120 RGBA; title rows 0–197 and controls rows 800–1019 byte-identical; nonempty opaque light label pixels; no raster-only artifact defect | PASS |
| Source delta/currentness | `git diff 2dc1191 --stat`, current source hashes and pre-14 host diff | Only documentation changed after the tested source; ordinary mapping/layout/foreground methods remain inherited | PASS |
| Required artifact/key-link/decision owners | `query verify.artifacts`, `verify.key-links`, `check.decision-coverage-verify` | Six artifacts pass; heuristic link misses manually resolved; no trackable decision IDs | PASS |
| Whitespace and debt/test-quality scan | `git diff --check`; targeted marker/disabled-test scan | No whitespace/debt/stub blocker; Darwin-only mutation test is enabled and neither actual suite skips | PASS |

Each read-only spot-check finishes within ten seconds. Native/sanitizer wall costs above are actual prior bounded canonical costs, not emulator performance measurements.

### Probe Execution

No declared or conventional `scripts/*/tests/probe-*.sh` exists. This phase's smoke and canonical routes are the actual evidence inspected above; SUMMARY PASS narration was not used as a substitute. No new probe launch is required for documentation-only verification.

### Requirements Coverage

| Requirement | Source plans | Description | Status | Evidence |
|---|---|---|---|---|
| GQUAL-01 | 14-02, 14-03 | Independent installed diagnostic/game | SATISFIED | Truths 1/7; actual relocated Release route in both modes and complete independent frames/state. |
| GQUAL-02 | 14-02, 14-03 | Sensitive controls with reused setup | SATISFIED | Truths 2/7/8; actual wrong-result, malformed/limit/fault, package/copy/process and current evidence mutation owners. |
| GQUAL-03 | 14-01, 14-03 | Background automation and usable interactive route | SATISFIED | Truths 3/5/6/9; actual prohibited/windowless production rendering, zero own unsafe events and preserved interactive source/evidence limits. |
| GQUAL-04 | 14-02, 14-03 | Current regression/acceptance, costs and dispositions | SATISFIED | Truths 4/8/9; exact final native/sanitizer records, measured nested stages/counts and explicit revisit triggers. |

All four mapped requirements occur in PLAN frontmatter. No orphaned Phase 14 requirement; no later milestone phase is defined and no failed must-have is deferred.

### Decision Coverage

No trackable decisions in CONTEXT.md. The context has unnumbered decisions; manual trace confirms background-first preflight, no fallback/private desktop capture, preserved interactive behavior, compact one-setup installed route, unchanged limits, independent literal oracle and honest evidence boundaries in shipped source and current records. The owner decision-coverage gate is nonblocking and reports zero trackable IDs.

### Test Quality and Security

Public C assertions check exact authored state/pixel values and behavioral transitions, complete frames and identities; expected results are not generated by the core or read as oracle from manifests. Build manifests/digests bind provenance only. Offline synthetic PNG/native records explicitly test rejection and cannot count as runtime acceptance; actual wrong-result children reject intended failures. The platform-conditional native validator test is enabled on this Darwin host, and both complete records show no skipped tests.

Source review and the security register map all planned mitigations to fail-closed policy, bounded files/images/children, no-follow package copying, exact current artifacts and meaningful controls. The independent source review is clean after fixing stale-currentness reporting and malformed-PNG acceptance. UI review is 24/24 after the background ready status fix; the preview-only raster warning was withdrawn after independent decoding. These findings are resolved, not accepted risks or silent overrides.

### Anti-Patterns Found

None blocking or warning. No unresolved TBD/FIXME/XXX, visible stub, unwired artifact, disabled sole proof or circular runtime oracle was found in the covered implementation. Source-level interactive activation exists only in the preserved interactive path and is unreachable from the reviewed automation path.

### Human Verification Required

None. Current software predicates are automatically observed or explicitly source-preserved with retained prior evidence and concrete revisit triggers. No automatable predicate is routed to owner UAT. Physical keyboard/scanout/console, fresh foreground responder observation, broader hosts, normal firmware/CD/retail boot and audio remain outside this acceptance; existing rights/access/budget/publication stops are unchanged.

### Gaps Summary

No in-phase gaps. The goal is achieved for the named current macOS software/build/fixture profile: packaged canonical diagnostic/play plus bounded production-view background acceptance. Current measured safety proves own-process policy/window/request behavior and software capture, not physical scanout or an external user's frontmost-app state. No new milestone, hardware access, protected input, paid service, hosted CI, publication or release authority is implied.

---

_Verified: 2026-11-11T08:02:51Z_
_Verifier: the agent (gsd-verifier)_
