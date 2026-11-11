---
phase: "11"
slug: "graphics-profile-and-diagnostic-seam"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-11-10"
---
# Phase 11 — Security

Caller/guest bytes and budgets cross the public core boundary; local source/tool/manifest bytes cross fixture admission; child output crosses the pass classifier. Planned threat models were authored before execution. L1 source-pattern classification found each mitigation, so the workflow's no-open-threat short circuit applies; this is not a deeper independent security audit.

| Threat ID | Category | Component | Severity | Disposition | Mitigation/evidence | Status |
|---|---|---|---|---|---|---|
| T-11-01 | Denial of service | Profile-4 accounting | high | mitigate | Typed caps; full budget preflight in src/core.c; graphics_work_overflow and max/over-limit public tests pass | closed |
| T-11-02 | Tampering | Refusals/frame storage | high | mitigate | Public pointer/span/preflight gates and sentinel checks; profile4 cannot publish at baseline stage | closed |
| T-11-03 | Elevation of privilege | Canonical direct-load gating | high | mitigate | Profile predicates retain IDs/ISA/bus gates; existing CPU/SMPC/VDP2 and original-game observations pass | closed |
| T-11-04 | Information disclosure | Copied descriptors | medium | mitigate | Designated initialized metadata and copied work snapshots; sentinel refusals; no host paths | closed |
| T-11-05 | Spoofing | Implementation stage | medium | mitigate | BASELINE stage with unavailable drawing/composition/video; exact public tests | closed |
| T-11-06 | Tampering | Fixture admission | high | mitigate | Dedicated manifest/source/linker/ELF/map/product and repeat-build checks with mutation controls in builder | closed |
| T-11-07 | Denial of service | Build/diagnostic processes | high | mitigate | Existing bounded file/subprocess collector and deadlines reused; 4096 baseline ceiling and copied boundaries | closed |
| T-11-08 | Spoofing | Success classification | high | mitigate | Independent C marker and vector literals; real wrong-marker child, strict output/classification and pending-stage controls | closed |
| T-11-09 | Information disclosure | Provenance output | medium | mitigate | Repository-relative fixture provenance; authored local source; bounded child output; no protected content | closed |
| T-11-10 | Repudiation | Expected-result source | medium | mitigate | Manifest authorship/recipe/identity and independent-vector derivation; committed task records | closed |
| T-11-SC | Tampering | Dependencies | high | mitigate | No installs or runtime dependency changes; existing offline GNU tooling only | closed |

## Accepted Risks Log

No accepted risks. No rights/publication/hardware/paid-service authority changed. Source-level C API ownership rules and software-only qualification limits remain explicit.

## Security Audit

Planned register: all rows closed by existing mitigation patterns and post-code tests; no blocking or below-threshold open row. Current selected headless CTest passed in 2.28 seconds. Any engine/bus/fixture/runner change requires its relevant follow-up review; future drawing safety is not claimed here.
