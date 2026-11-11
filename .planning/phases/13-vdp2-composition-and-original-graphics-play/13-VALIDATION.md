---
phase: "13"
slug: "vdp2-composition-and-original-graphics-play"
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-11-10"
---
# Phase 13 — Validation Strategy

Use existing CMake/CTest and offline assembler in build/graphics-headless, VS_ENABLE_APPKIT=OFF. Every selection excludes automatic fixtures and installed validators and is inspected with -N before execution. No application/native launch or new dependency.

| Requirement | Actual observation |
|---|---|
| COMP01/02 | Source-backed tuple, independent black/transparency/background/overlap/crop literals; disabled vs unsupported active controls |
| COMP03 | Only completed bytes/id published; partial/last-good fault/refusal/reset sentinels and real composition counters/cursors |
| GPLAY01 | Separate source-built guest owns commands/input/interaction/win/replay, independent semantic and UI pixel samples |
| GPLAY02 | Equal absolute schedules, regular/irregular calls, full semantic/raw frame equality and finite whole-run/per-call envelope |
| GPLAY03 | Reset/reload cancellation and stale-state discard; independent diagnostic-only sequence runs without fixture recognition |

Task-owned checks run at earliest public seam. Reuse existing old-profile/SMPC/VDP2/direct legacy-game regression coverage and strict process/provenance controls; avoid duplicate fixtures or setup. Source-build and run measurements remain separate from correctness/rights claims. Plans fill exact commands/failure signals and threat mitigations. No manual-only predicate planned; native/installed observations remain14.
