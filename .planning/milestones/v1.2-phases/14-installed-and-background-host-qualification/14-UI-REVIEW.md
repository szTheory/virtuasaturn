# Phase 14 — UI Review

**Audited:** 2026-11-11  
**Baseline:** Approved [14-UI-SPEC.md](14-UI-SPEC.md); inherited native AppKit and guest-raster contracts.  
**Screenshots:** Inspected and decoded the five current saved PNGs under `build/native/appkit-captures/`; no new captures made.  
**Interaction captures:** Existing background production-view states only. Ordinary keyboard behavior is inherited; physical input and display scanout remain outside this scope.

## Pillar Scores

| Pillar | Score | Finding |
|---|---:|---|
| Copywriting | 4/4 | Current ready status follows the first guest frame; fault guidance is readable and bounded. |
| Visuals | 4/4 | Full host shell is present in captured states; all seven shell labels pass across 12 checkpoints. |
| Color | 4/4 | Semantic host colors and the guest RGB555 palette match the contract. |
| Typography | 4/4 | AppKit system font uses the contracted four sizes, two weights, and line heights. |
| Spacing | 4/4 | The inherited 4-point scale and 10:7 raster layout remain unchanged and visible in current captures. |
| Experience Design | 4/4 | Background lifecycle, ready/fault states, and production rendering pass; input/layout boundaries are inherited. |

**Overall: 24/24**

No material UI fixes identified for the Phase 14 delta.

## Detailed Findings

### Copywriting — 4/4

`initial.png` now says “Guest frame ready” beside the populated frame. `fault.png` retains the contracted readable close/relaunch guidance. The empty-state message and labels remain source-defined in [appkit_host.m](../../../../src/host/macos/appkit_host.m#L176); the first-frame status transition is in [appkit_host.m](../../../../src/host/macos/appkit_host.m#L317).

### Visuals — 4/4

The current initial, win, replay, fault, and legacy captures retain the production view. The schema-3 native record marks `shell_pass` for all 12 profile-4 observations, checking visible ink in each of the seven labels. Independent PNG decoding confirms the full-view shell regions in initial and win are byte-identical; the earlier raster-only preview finding is withdrawn.

### Color — 4/4

The host uses AppKit semantic background, accent, and fault colors ([appkit_host.m](../../../../src/host/macos/appkit_host.m#L104)); the detached frame is tagged sRGB after RGB555 conversion ([appkit_host.m](../../../../src/host/macos/appkit_host.m#L308)). Native evidence checks independent raw and bitmap pixel samples, including win colors.

### Typography — 4/4

The renderer uses AppKit system font roles at 12/16-point regular and 20/24-point semibold, with the contracted line heights and wrapping ([appkit_host.m](../../../../src/host/macos/appkit_host.m#L66)). The seven-label shell checks pass in every recorded profile-4 checkpoint.

### Spacing — 4/4

Shared production layout remains inherited and unchanged in Phase 14. Current captures show the 10:7 raster and exterior copy/status grouping at 2× backing; no new minimum-size layout claim is made.

### Experience Design — 4/4

The schema-3 background smoke record covers 12 production-view checkpoints, bounded timer progress, safe Prohibited/windowless operation, and fault/reset/close lifecycle. The ready status follows first-frame installation while fault status is retained. Keyboard mapping and focus-loss behavior remain inherited; physical input and scanout are explicit accepted evidence boundaries, not Phase 14 claims.

## Nine UI Predicate Dispositions

| Predicate | Disposition |
|---|---|
| Empty / frame | **Observed/source verified:** waiting message before a frame; no fabricated frame or identity. |
| Loading / frame | **Observed:** bounded timer progress and NOT_READY/complete-frame handling. |
| Loading / controls | **Inherited:** key mapping and repeat suppression unchanged; physical input is outside scope. |
| Error / frame | **Observed:** last completed frame remains available and matches independent bitmap samples. |
| Error / controls | **Observed:** readable fault guidance, input clearing, timer stop, and bounded close/release. |
| Populated / frame | **Observed:** 12 profile-4 checkpoints match raw and production bitmap samples; shell labels pass at every checkpoint. |
| Long text / controls | **Inherited:** objective/control/scope copy and wrapping unchanged. |
| Long text / status | **Observed/inherited:** bounded ready and fault status; existing wrapping retained. |
| Overflow / status | **Inherited:** existing view bounds and wrapping unchanged; no physical-display claim. |

## Evidence and Files Audited

- [14-UI-SPEC.md](14-UI-SPEC.md), [14-CONTEXT.md](14-CONTEXT.md), [14-03-SUMMARY.md](14-03-SUMMARY.md), [14-VALIDATION.md](14-VALIDATION.md), and inherited [13-UI-SPEC.md](../13-vdp2-composition-and-original-graphics-play/13-UI-SPEC.md).
- `src/host/macos/appkit_host.m`, `tests/appkit_background_smoke.m`, and `build/native/appkit-evidence.json`.
- `build/native/appkit-captures/{initial,win,replay,fault,legacy-initial}.png`; current capture identity and dimensions are recorded in the evidence JSON. No registry audit applies: the contract uses AppKit only.
