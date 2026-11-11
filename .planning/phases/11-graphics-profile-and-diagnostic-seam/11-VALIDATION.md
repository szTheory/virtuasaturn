---
phase: "11"
slug: "graphics-profile-and-diagnostic-seam"
status: draft
nyquist_compliant: false
wave_0_complete: false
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

After each implementation task run the focused contract; after the wave run the selected headless regression route. Target feedback under 60 seconds. Commands must include a nonempty test selection and fail on nonzero exit or missing expected success. Fill concrete test names in plans. Wave 0 creates only the new fixture/contract; reuse infrastructure. No manual-only behavior is required. Preserve inactive drawing expectations honestly for Phase 12.
