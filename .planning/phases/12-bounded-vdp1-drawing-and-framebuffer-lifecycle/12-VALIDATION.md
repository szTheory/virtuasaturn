---
phase: "12"
slug: "bounded-vdp1-drawing-and-framebuffer-lifecycle"
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-11-10"
---
# Phase 12 — Validation Strategy

C17 CMake/CTest and existing offline assembler, VS_ENABLE_APPKIT=OFF in build/graphics-headless. Create meaningful public contracts before or alongside their owning implementation task; no infrastructure/dependency installation or native application.

| Requirement | Observable acceptance | Validation owner |
|---|---|---|
| DRAW-01 | VRAM/register/read-framebuffer widths/ranges/directions and initialized reload state | New or extended public graphics contracts |
| DRAW-02 | Idle/start/END, front erase and subsequent change; sleeping device drains; no completed frame yet | Source-built diagnostic and public literal memory/state observations |
| DRAW-03 | Multiple normal sprites/source addresses, literal black/transparency/endcode/overlap | Activated independent surface vectors and sensitive wrong-pixel control |
| DRAW-04 | Zero/tiny/max partition work envelope, exact category/total limits, mutation order | Public counters/diagnostic; test-only near-limit state only where public workloads cannot isolate uint64 overflow |
| DRAW-05 | Unsupported/invalid/limit faults; no partial successful output; reset discards work | Actual fault-inducing guest programs, canary copy/refusal and reload checks |

No manual-only behavior planned. At each task run focused affected contracts; at wave end run selected headless profile/CPU/SMPC/VDP2/original-game regressions. Preserve useful distinct controls, no repeated historical audit. Plans fill exact commands, names, failing signals and source-grounded threat mitigations. Drawing/lifecycle active12, composition/video output pending13. Edge probe: DRAW01/02/03 unclassified must become explicit admission/lifecycle/pixel predicates; DRAW04 interruption resolves to persisted cursors/chunk equivalence; DRAW05 adjacency/empty/ordering resolve to exact bounds, END-only/empty sprite/missing END and sequential overlap/first-fault tests. No silent drops.
