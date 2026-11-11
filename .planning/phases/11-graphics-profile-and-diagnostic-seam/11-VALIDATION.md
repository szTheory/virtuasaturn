---
phase: "11"
slug: "graphics-profile-and-diagnostic-seam"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-11-10"
---
# Phase 11 — Validation Strategy

Use existing C17 CMake/CTest and offline GNU fixture tooling. Build with VS_ENABLE_APPKIT=OFF in build/graphics-headless. No native launch, hosted CI or added dependency.

| Boundary | Requirement | Verification | Expected signal |
|---|---|---|---|
| Public typed graphics discovery and old-profile metadata | GPROF-01/02 | New focused C contract plus existing profile/output contracts | Exact IDs, caps, unavailable features; refused storage unchanged |
| Preservation | GPROF-02 | Existing direct-load/SMPC/VDP2/public semantic checks | Prior literal pixels, frame identities and accounting unchanged |
| Source-built diagnostic | GPROF-03 | New offline fixture build/admission and public contract | Repeated build identity, independent marker, explicit pending drawing vectors |
| Host refusal and edge cases | GPROF-01/03 | Focused zero/max/over-limit, invalid profile and canary checks | No guest or output mutation on refusal |

New test scaffolds are created in their owning tracer tasks before implementation; no separate infrastructure wave is required. The planned scaffolds now exist and ran green. Every planned automated command has an immediately following `fails_when` signal. All commands run from the repository root, configure `VS_ENABLE_APPKIT=OFF`, select nonempty CTest names with `--no-tests=error`, and require bounded execution and positive success markers. No native/canonical/installed route runs in Phase 11. The retained selected headless baseline passed in 12.18 seconds; this planning-only change did not rerun it.

## Task validation map

| Plan/task | Requirement | Automated owner | Failure signal | Evidence boundary |
|---|---|---|---|---|
| 11-01/1 | GPROF-01 | `graphics_profile_contract` | Wrong exact metadata/marker, mutated sentinel, missing pass or nonzero exit | Public profile baseline; device counter zero |
| 11-01/2 | GPROF-01/02 | `graphics_work_overflow`, `profile_contract`, `output_capabilities`, selected existing CPU/SMPC/VDP2/media tests, `graphics_legacy_game` | Overflow or old literal/identity/accounting regression | Old IDs/enums/semantics and integer preflight |
| 11-02/1 | GPROF-03 | Offline fixture `--verify --self-test`, `vdp1_diagnostic_baseline` | Identity/ELF/map/control mismatch, wrong marker/report or copy/refusal mutation | Source-built public baseline, not drawing |
| 11-02/2 | GPROF-03 | `vdp1_diagnostic_contract` plus selected preservation tests | Wrong marker accepted, wrong failure classification, invalid vectors accepted or false active status | Independent vectors retained; draw/compose pending |

## Assumption disposition and change triggers

| Assumption | Planned concrete predicates | Disposition now | Resolution/change trigger |
|---|---|---|---|
| GPROF-01 discovery was unclassified by edge probe | ID/name/stage; exact typed category/transaction caps; synthetic ordering; all unavailable features; zero device work | RESOLVED by current passing observations | Resolve only after 11-01 exact field assertions pass; engine arrival requires active device counters/cursors/drain checks |
| GPROF-02 preservation was unclassified by edge probe | Explicit old ID/enum/metadata/admission/accounting/frame/game rows in `docs/graphics-profile.md`, each with executable owner | RESOLVED by current passing observations | Resolve only after 11-01 preservation observations pass; shared helper changes require relevant regressions |
| GPROF-03 boundary/precision | Copied-size/alignment/cap and zero/max/over-limit cases; uint64 counters and overflow preflight | RESOLVED by current passing boundary assertions | 11-01/02 actual assertions; no float or digest-only semantic oracle |
| Device/composition execution | Sleep drainage, live-memory order, incomplete/fault retention, lifecycle/pixel/limit vectors | PENDING PHASES 12/13 | Activate engine vectors in Phase 12, composed-frame vectors in Phase 13; pending never counts as passed |

## Dependency and ownership

Wave 1: 11-01. Wave 2: 11-02 depends on the new public contract and shares `CMakeLists.txt`/graphics docs, so cannot run concurrently. Each task modifies at most five files. No external service, package install, UI, AI or schema integration is involved. No manual observation is required. New tests are planned outputs, not existing checks claimed to have run.

## Multi-source coverage audit

Context uses unnumbered bullets; D-01–D-10 below are local aliases defined in 11-01, not added owner decisions. Contract choices for later engines are documented in this phase without implementing those later phases.

| Source | Item | Plan/task | Status |
|---|---|---|---|
| GOAL | Discoverable contract, reproducible baseline and prior-profile preservation | 11-01/1–2, 11-02/1–2 | COVERED |
| REQ | GPROF-01 typed identity/time/availability/finite work | 11-01/1–2 | COVERED |
| REQ | GPROF-02 preservation table and executable old routes | 11-01/2 | COVERED |
| REQ | GPROF-03 original source-built public diagnostic and independent vectors | 11-02/1–2 | COVERED |
| RESEARCH | New identity, canonical helpers, old frame/accounting invariants | 11-01/1–2 | COVERED |
| RESEARCH | Finite category/transaction caps, integer preflight, sleep/order/quiescence contract | 11-01/1–2 | COVERED |
| RESEARCH | Word-only manual lifecycle, source/manual separation, private publication and fault/reset policy | 11-01/2; 11-02/2 | COVERED as contract; engine execution Phase 12/13 |
| RESEARCH | Offline twice-build/provenance, independent baseline/control and literal vectors | 11-02/1–2 | COVERED |
| RESEARCH | Flagged discovery/preservation and resolved boundary/precision predicates | 11-01 must-haves and this disposition table | COVERED |
| CONTEXT | D-01 profile/canonical compatibility; D-02 truthful discovery; D-03 atomic refusal/reset/fault policy | 11-01/1–2 | COVERED |
| CONTEXT | D-04 word registers/manual lifecycle; D-05 surfaces/RGB/END; D-06 EDSR; D-07 composition tuple | 11-01/2; 11-02/2 | COVERED as contract/vectors; scheduled engine effects excluded |
| CONTEXT | D-08 bounded ordering/counters/sleep/private publication | 11-01/1–2; 11-02/2 | COVERED with explicit pending engine observations |
| CONTEXT | D-09 separate independent diagnostic/provenance; D-10 headless/no dependency/authority limits | 11-01/1–2; 11-02/1–2 | COVERED |

Deferred broader sprites, palette, blending, timing/interrupts, audio, normal boot, LibFuturo and extra hosts are excluded. Drawing engine (Phase 12) and composition/play (Phase 13) are excluded from Phase 11 implementation claims. No missing in-phase source item remains.

## Validation Audit

All four task owners exist, target observable public/boundary behavior and ran green after implementation. Current selected headless CTest passed in 2.28 seconds; positive baseline/graphics markers and original-game semantics/pixels/replay/partition checks are present. All GPROF requirements are COVERED; no validation gap or manual-only behavior is assigned to Phase 11. Drawing/composition remain explicitly scheduled for Phases 12/13. No extra test generation or repeated historical audit is needed.
