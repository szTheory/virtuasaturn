---
phase: "14"
slug: installed-and-background-host-qualification
status: verified
threats_open: 0
asvs_level: 1
register_authored_at_plan_time: true
created: "2026-11-11"
---
# Phase 14 — Security

ASVS1 source-pattern closure applies: all three plans authored threat registers before execution, and every planned mitigation is present. Independent source review examined the changed entry/collector/package/oracle paths; its stale-currentness and malformed-PNG findings are addressed by final evidence and bounded decoding. This is software observation/source review, not security isolation or a hardware claim.

Trust boundaries: CLI/image→host/core; native automation→shared desktop; copied package→external build; bounded child/report→qualification; project-only bitmap/counters→retained evidence.

| Threat | Category | Component | Severity | Concrete mitigation/evidence | Status |
|---|---|---|---|---|---|
| T-14-01 | Elevation | Automated entry | high | Actual Prohibited before launch; no automation window/activation; old integration quarantined | closed |
| T-14-02 | Denial of service | Timer/image/capture | medium | Image cap, stopAtTick, finite bitmap, original deadlines and group reap | closed |
| T-14-03 | Disclosure | Native evidence | medium | Own-process counters/project raster only; no external app identities/private child text | closed |
| T-14-04 | Tampering | Relocated package | high | No-follow bounded copy; exact installed-only source/header/archive/link closure and disappearance controls | closed |
| T-14-05 | Spoofing | Evidence acceptance | high | Current schema3/run/mode/source/target/resource/capture ownership; full PNG structure and dimensions; real mutations | closed |
| T-14-06 | Denial of service | Copied files/children | medium | Original 65536/196608 copy bounds, deadlines/output collectors/reap remain | closed |
| T-14-07 | Tampering | Graphics oracle | high | Independent literal states/pixels/full-frame partitions and real wrong-result children | closed |
| T-14-08 | Elevation | Native qualification | high | Current root source preflight then actual windowless zero-event smoke before pair | closed |
| T-14-09 | Repudiation | Currentness/qualification | medium | Final current-source pair/digests, exact ownership and historical versus current reports/costs | closed |
| T-14-10 | Disclosure | Retained evidence | medium | Bounded project-only captures/counters; private raw streams omitted | closed |
| T-14-SC | Tampering | Dependencies | high | No new package/dependency/service install; original external authority stops retained | closed |

No accepted risks or open threats. No new authentication/network surface, dependency, protected input or external authority was introduced.

Evidence owners: `src/host/macos/{main,appkit_host}.m`, `tests/appkit_background_smoke.m`, `tests/{appkit_host_runner,installed_consumer,qualification_evidence_contract}.py`, `tests/installed/graphics_consumer.c`; current native/sanitizer canonical records and [qualification final acceptance](../../../../docs/qualification.md#final-schema-3-acceptance). See [preflight](14-BACKGROUND-PREFLIGHT.md), [independent review](14-REVIEW.md), [fix evidence](14-REVIEW-FIX.md) and [validation](14-VALIDATION.md). Final focused re-review follows without replacing these actual observations.

## Security Audit

| Threats found | Closed | Open | Method |
|---:|---:|---:|---|
| 11 | 11 | 0 | Planned-register ASVS 1 source closure plus actual bounded controls |

All threats have mitigations; no owner risk acceptance was requested. Approval: verified locally 2026-11-11.
