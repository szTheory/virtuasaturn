# Phase 9 — UI Review

**Audited:** 2026-11-10  
**Baseline:** `09-UI-SPEC.md`; native implementation at frozen source `9f99e87`  
**Screenshots:** inspected all 8 current native production-view captures (2× backing); native evidence status is pass  
**Interaction captures:** native play/win/resize/fault states captured and inspected; generic browser interaction capture is off/not applicable

## Pillar Scores

| Pillar | Score | Key finding |
|---|---:|---|
| 1. Copywriting | 3/4 | Required copy is present, but fault view retains and clips the waiting message. |
| 2. Visuals | 3/4 | Play/win hierarchy is clear; the fault view presents stale, clipped content. |
| 3. Color | 3/4 | Semantic colors and accent limits match; secondary information surfaces are not visually distinct. |
| 4. Typography | 3/4 | Four sizes and two weights match; specified line heights are not set. |
| 5. Spacing | 2/4 | 24/8-point layout values follow the scale, but minimum-size empty copy clips in the raster area. |
| 6. Experience Design | 2/4 | Fault handling stops input/timer and gives relaunch guidance, while the view still renders its waiting state. |

**Overall: 16/24**

## Top 3 Priority Fixes

1. **Separate waiting and fault presentation; fit the full waiting copy at 480×400.** The fault capture shows “Waiting for guest frame” and truncates “completes.” after the guest has stopped. Update `drawRect` state selection and minimum-size layout (`appkit_host.m:81–96`).
2. **Make the secondary information surface visible as a group.** `controlBackgroundColor` is applied only to text-label bounds, so the captured window reads as one large background rather than distinct information/status surfaces (`appkit_host.m:138–146`).
3. **Set the contract’s line heights explicitly.** Use paragraph styles for the 12/16/20/24-point roles; current `NSTextField` labels rely on AppKit defaults (`appkit_host.m:140–142`).

## Detailed Findings

- **Copywriting — 3/4 (WARNING):** Objective, controls, scope, CTA, and relaunch wording match the contract (`appkit_host.m:134–137, 185–187`). The fault screenshot also retains the startup empty-state sentence, visibly cut off before its final word (`:93–96`; `fault-0.png`).
- **Visuals — 3/4 (WARNING):** Play/win captures establish the guest raster as the focal point with exterior instructions and a clear focus cue. In the fault capture, the stale waiting copy competes with the red status and is incomplete.
- **Color — 3/4 (WARNING):** Window, control, accent, and fault text use the declared AppKit semantic colors; accent appears on the focus outline and Start guidance, while game pixels remain guest-owned (`:88–101, 143–145, 187`). The captures do not show a distinct secondary information/status group surface.
- **Typography — 3/4 (WARNING):** System font uses the four contracted sizes (12, 16, 20, 24 px) and two weights (regular, semibold) (`:140–142`). Requested role-specific line heights are not configured, so conformance to 1.2/1.3/1.35 is unproven.
- **Spacing — 2/4 (WARNING):** Host insets/gaps use 24/8 points and raster geometry preserves 10:7 (`:67–83`). At minimum size, the raster shrinks to fit the exterior copy and the multi-line waiting sentence clips in the fault capture.
- **Experience Design — 2/4 (WARNING):** Focus loss clears held input; fault clears input, invalidates the timer, disables dispatch, and preserves relaunch guidance (`:171–188`; integration checks at `appkit_host_integration.m:183–201`). The fault view does not switch away from the waiting state. Focus-loss text is asserted by the integration test but has no production-view capture among these eight states.

## Capture Evidence

All paths are under `build/native/appkit-captures/`; hashes are SHA-256 from `appkit-evidence.json` (itself `5a73e177e0f344c3c8d4d34d4f4f1a0aac0448b180381adf6344355a1122439d`). The eight matching sanitizer captures have identical hashes.

| Captures | SHA-256 |
|---|---|
| `play-0.png`, `play-1.png` | `48c1e2992c601a70ae2fae2f9d3c153870210fa42f33b83a5005c8ba0a391ee2`; `87a0d381d6be8eac0d7206dc5440a3367ddbab3e697769b0fcb0f18e30148e6a` |
| `win-0.png`, `win-1.png` | `7f9d7a47d42c559272ca49fbb6548d23bb4e275d582c33d621df54567a8ae607`; `1dce36fb91b3011d91a7a311000bb7c5fabe435bad8bc79b542d25c0e66520e4` |
| `large-0.png`, `large-1.png` | `6ac335fdbed4d0e2cc123bc65644f4fbd8c3ed88a22b483eb2da2fa3497a1558` (identical) |
| `fault-0.png`, `fault-1.png` | `3e6843512cc38f440bfff3311ae766eaed704efe393dd13a7fa29310eedca067` (identical) |

## Files Audited

`09-UI-SPEC.md`, `09-CONTEXT.md`, `09-01/02-PLAN.md`, `09-01/02-SUMMARY.md`, `src/host/macos/appkit_host.m`, `tests/appkit_host_integration.m`, and `build/native/appkit-evidence.json`. Registry audit not applicable: no `components.json` or third-party registry.
