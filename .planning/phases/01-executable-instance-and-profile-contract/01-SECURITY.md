---
phase: "01"
slug: executable-instance-and-profile-contract
status: verified
threats_open: 0
asvs_level: 1
created: "2026-11-09"
register_authored_at_plan_time: true
---

# Phase 1 — Security

## Trust Boundaries

The native caller supplies profile values and valid C storage/live owned handles. The API validates representable null/unsupported/occupied-slot requests; it cannot validate arbitrary pointer lifetimes or sandbox hostile in-process code. Per-instance allocations are the mutable lifecycle boundary. Profile/capability observations must not imply unimplemented support.

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-01-01 | Tampering | create/reset/query | high | mitigate | src/core.c validates pointers/profile/occupied output before mutation, publishes a handle only after malloc and initialization; lifecycle_smoke sentinel/refusal checks pass | closed |
| T-01-02 | Denial of service | ownership/destruction | high | mitigate | Instance-local malloc/free, nulling destroy, documented live-storage preconditions; repeated independent cleanup passes ASan/UBSan | closed |
| T-01-03 | Information disclosure | lifecycle core | medium | mitigate | Only per-instance lifecycle mutation and immutable static profile; no host files/clocks/callbacks or private paths in core; independent source review and two-instance checks | closed |
| T-01-04 | Tampering | capability/profile writes | high | mitigate | Query validation precedes complete descriptor assignment; immutable borrowed strings, profile_contract/output_capabilities sentinel refusal tests pass | closed |
| T-01-05 | Spoofing | profile/output/fit claims | medium | mitigate | Independent dimensions explicitly unqualified, raw outputs unavailable, docs separate future support; uncited historical fit details removed after review | closed |
| T-01-SC | Tampering | dependencies | high | mitigate | No acquired third-party package or LibFuturo dependency; C library and installed build tools only | closed |

## Accepted Risks Log

No accepted risks. Allocation failure is source-inspected but not dynamically forced; this is an evidence limit, not a fabricated test. No firmware, media parser, guest execution, web endpoints or network services exist in this phase.

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|------------|---------------|--------|------|--------|
| 2026-11-09 | 6 | 6 | 0 | Orchestrator L1 source/test classification, corroborated by independent code reviewer |

The planning-time register is present, all mitigations are observable, and ASVS level is 1. The secure-phase short-circuit therefore applies; no redundant deeper auditor was spawned. Web-only ASVS controls are inapplicable to this native in-process boundary.

## Sign-Off

- [x] Every planned threat has a disposition and mitigation evidence.
- [x] No accepted risks or open blocking threats.
- [x] threats_open is zero and status verified.

**Approval:** Verified 2026-11-09 for the scoped native lifecycle/query implementation.
