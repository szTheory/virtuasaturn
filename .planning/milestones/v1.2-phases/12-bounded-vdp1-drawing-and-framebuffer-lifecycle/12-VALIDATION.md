---
phase: "12"
slug: "bounded-vdp1-drawing-and-framebuffer-lifecycle"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-11-10"
---
# Phase 12 — Validation Strategy

C17 CMake/CTest and the existing offline assembler run only in `build/graphics-headless` with `VS_ENABLE_APPKIT=OFF`. Existing targets/runner provide Wave-0 infrastructure; task-owned assertions and drawing-mode wiring are created before or alongside implementation. Compliance means every planned behavior has an automated owner, not that unimplemented drawing has passed. Implementation is now observed by the executed contracts listed below.

## Task validation map

Run the exact root-relative `<automated>` command in each linked plan; every command has its adjacent `fail_when`. Focused checks should complete under 60 seconds; all guest programs also have explicit tick/call ceilings. No canonical/AppKit/installed command is included.

| Task | Requirements | Exact CTest/public owner | Required failure signal | State |
|---|---|---|---|---|
| [12-01.1](12-01-PLAN.md) | DRAW-01/02/03/04/05 | `graphics_profile_contract`, existing `vdp1_diagnostic_baseline/contract` | Literal/ownership/work assertion or preserved baseline failure | Green |
| 12-01.2 | DRAW-02/03/04/05 | `graphics_profile_contract`, `graphics_work_overflow` | Partition, latch, sleep, fault-order or reset mismatch | Green |
| 12-01.3 | DRAW-01/02/04/05 | Same two targets plus preservation selection in plan | Boundary/refusal/first-fault/category or legacy regression | Green |
| [12-02.1](12-02-PLAN.md) | DRAW-01/02/03/04 | `vdp1_diagnostic_contract --drawing`, `vdp1_diagnostic_baseline`; fixture build admission | Actual pixel/report/work mismatch or source/product admission failure | Green |
| 12-02.2 | DRAW-01..05 | `vdp1_diagnostic_drawing`, `vdp1_diagnostic_contract`, preservation selection | `literal_pixel_mismatch`, retained marker classification, JSON/process/false-claim rejection | Green |

At execution, record actual assertion names and observations in the owning concise SUMMARY and graphics-profile preservation map. Use public guest paths for pixels, controls, faults and mutation. Existing private near-uint64 setup isolates integer-overflow preflight only. A query/status/counter/digest alone never proves a pixel or complete frame.

## Edge-probe disposition (seven retained rows)

| Source predicate | Planning disposition | Visible predicate and owner |
|---|---|---|
| DRAW-01 admission — unclassified | Resolved by passing public observations | Each admitted byte/word/long data width, word-only register direction/value, last valid/misaligned/crossing/zero-size span, read-only drawing owner and reset defaults; 12-01.1/3 |
| DRAW-02 lifecycle — unclassified | Resolved by passing public observations | Idle/start, CEF→BEF, END without erase/swap, completed front erase, one change, early/duplicate faults, ownership by raw literals; 12-01.1/3 and 12-02 |
| DRAW-03 literal semantics — unclassified | Resolved by passing public observations | Black vs transparency, second row end code, row restart, two source addresses/instances and overwrite, real wrong-pixel mismatch; 12-01.2 and 12-02 |
| DRAW-04 interruption/concurrency | Resolved by passing execution observations | Serialized handle caller, persisted word/read/write/erase cursors, zero/tiny/irregular/max chunk equality, sleep and same-time live write/latch; 12-01.2 |
| DRAW-05 adjacency | Resolved by passing execution observations | Last valid/crossing VRAM/framebuffer/source rectangle; no unsafe access or partial refused store; 12-01.3 |
| DRAW-05 empty | Resolved by passing execution observations | END-only accepted, zero dimensions refused, missing END reaches finite fault, zero ticks inert; 12-01.2/3 |
| DRAW-05 ordering | Resolved by passing execution observations | Later opaque overlap, transparency retention, first invalid command/access wins, CPU fault skips device, sticky fault retains no-success state; 12-01.2/3 |

Raw diagnostics observe current drawing memory only. Phase12 never publishes a complete frame: frame-copy remains NOT_READY and preserves bytes/info throughout partial work, fault and change. After swap the read window names the cleared former front. Hardware scanout/arbitration and complete video are not inferred.

## Reachable-limit proof obligations

Keep Phase11 policy values unchanged. Observe actual 256 records including END/4096 fetched words and a prohibited next record; exact list reads 131072 and next-read fault; coincident opaque write cap and transparent read-only exhaustion; exact 131072-pixel erase and invalid outside rectangle; full-request integer overflow refusal. For sprite extent use 504×130=65520 and 504×131=66024: exact 65536 cannot be encoded under width units≤63 and height≤255. Completed records have 16 fetched words; partially fetched records remain charged. Writes≤reads, erase≤surface and total=sum categories prevent independently unreachable redundant overrun controls. Composition stays zero with 71680 reserved and total cap468992 retained for Phase13. Counters persist through draw/erase/change. JSON/runner wording must express these observations and proofs rather than demand impossible independent max+1 workloads.

## Multi-source coverage audit

CONTEXT has no D-NN identifiers; section/bullet descriptions below provide traceability without inventing owner decisions. Each row is covered by task actions, not by this audit alone.

| Source | Item | Plan/tasks | Status |
|---|---|---|---|
| GOAL | Guest-driven bounded normal RGB sprites, controls, buffers and deterministic no-partial-success faults | 12-01 all; 12-02 all | COVERED |
| REQ | DRAW-01 bounded VRAM/registers/init | 12-01.1/3, 12-02.1/2 | COVERED |
| REQ | DRAW-02 start/erase/ownership/change, idle/incomplete | 12-01.1/2/3, 12-02 | COVERED |
| REQ | DRAW-03 sequential RGB, multiple sources/instances/END | 12-01.1/2, 12-02 | COVERED |
| REQ | DRAW-04 finite per-call/category/transaction envelope including future composition bound | 12-01 all, 12-02.2 | COVERED |
| REQ | DRAW-05 typed invalid/limit faults, no partial successful frame | 12-01 all, 12-02.2 | COVERED |
| RESEARCH | Resumable units, live latch and post-CPU scheduler/sleep | 12-01.1/2 | COVERED |
| RESEARCH | Source-backed drawing-only raw window, exact data widths, ownership | 12-01.1/3, 12-02.1 | COVERED |
| RESEARCH | Typed truthful device fault provenance; composition wholly Phase13 | 12-01.1/3, 12-02.2 | COVERED |
| RESEARCH | Reachable exhaustion plus redundant-bound proofs | 12-01.3, 12-02.2 | COVERED |
| RESEARCH | Offline reproducible authored diagnostic, independent actual words and sensitive control | 12-02 | COVERED |
| RESEARCH | Seven edge rows and existing policy limits | 12-01/02, edge table above | COVERED |
| CONTEXT | Reuse settled contract: canonical controls, quotas/order/init, profiles1–3/original-game | 12-01.1/3 | COVERED |
| CONTEXT | Reuse settled contract: TVMR/PTMR/FBCR/word-only control and transition refusal | 12-01.1/3 | COVERED |
| CONTEXT | Sequential normal/END fields, full ranges/dimensions, transparency/black/row end | 12-01.1/2/3, 12-02 | COVERED |
| CONTEXT | Persist phase/word/source/write/erase cursor; CPU fault skips unit; live ordering | 12-01.1/2 | COVERED |
| CONTEXT | Charge performed invalid work; separate CPU/device and persistent category/transaction totals | 12-01.1/3 | COVERED |
| CONTEXT | Sleep drainage/quiescence, zero work, atomic budget refusal, idle and reset/reload | 12-01 all, 12-02.2 | COVERED |
| CONTEXT | Append typed faults, truthful asynchronous attribution, sticky/no-success fault | 12-01.1/2/3 | COVERED |
| CONTEXT | Guest/public framebuffer READ only, no fixture recognition/mutator/private bypass | 12-01.1, 12-02 | COVERED |
| CONTEXT | Raw drawing-owner observation separate from complete frame | 12-01.1/3, 12-02 | COVERED |
| CONTEXT | Change only swaps; Phase13 consumes retained work and publishes atomically | 12-01.1/3, 12-02.2 | COVERED |
| CONTEXT | Truthful drawing stage, unavailable composition/video; no invented busy bits; finite waits | 12-01.1, 12-02 | COVERED |
| CONTEXT | Independent literal sequences absent gameplay and wrong-expectation sensitivity | 12-01.2, 12-02 | COVERED |
| CONTEXT | Malformed/boundary/max/partition/sleep/mutation/reset/illegal transition controls | 12-01.2/3, 12-02.2 | COVERED |
| CONTEXT | Existing offline builder/strict admission/runner, current provenance, no new deps/assets/native | 12-02 and both plan verification blocks | COVERED |
| CONTEXT | Discretion: internal layout/copied observation/slices; reversible local defaults | 12-01.1; two sequential plans | COVERED |

Exclusions are exactly the source-deferred Phase13 composition/gameplay and Phase14 installed/background-host acceptance, plus broader commands/clipping/palettes/blending/cycle timing/interrupts/audio/normal boot/extra hosts. No new scope, authority or bespoke prohibition is introduced. Research is fresh internal integration discovery; no new external dependency or unresolved data prevents planning.

## Dependency and estimate notes

12-01 creates canonical engine/public observations; 12-02 consumes them and touches shared consumer/docs, so waves1→2 are sequential with no same-wave file overlap. Within each plan task order is tracer then behavioral expansion. Calibration returned factor1/sample_count0/confidence low; estimates48000 and31000 are raw projections multiplied by1. All tasks modify at most five files. No manual-only validation or owner action is required.

## Validation Audit

All five task owners exist and run green after implementation. Current selected headless CTest covers active source-built drawing/runner, engine/public work/overflow and unchanged profile/CPU/SMPC/VDP2/original-game/media/persistence observations. No Phase12 validation gap or manual-only observation remains. Actual TAP case names and independent pixels are mapped by the runner; meaningful wrong-pixel/marker, malformed, false-active and bounded process controls pass. Composition/public video remains pending Phase13. The engine summary and diagnostic summary retain exact commands and measured costs; no duplicate tests are generated for already-covered behavior.
