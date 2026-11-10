---
phase: "07"
slug: "guest-configured-vdp2-frames"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-11-10"
---

# Phase 7 — Security

Independent typed security audit verified all nine unique planned threats at
ASVS level 1 against the frozen Phase 7 source delta. This is manual source
review; no tests were rerun by the auditor. Native/sanitizer observations remain
in the two plan summaries and qualification delta.

## Trust Boundaries

Untrusted guest addresses/register values reach bounded machine storage;
frame copies publish to caller storage; original fixture bytes/tools and the
relocated installed consumer cross bounded host/process admission seams.

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|---|---|---|---|---|---|---|
| T-07-01 | Tampering | device writes | high | mitigate | `write_guest_data` validates complete operands and both register halves before commit; invalid-second-half public probe | closed |
| T-07-02 | Elevation of privilege | widened bus/fetch | high | mitigate | RAM-only fetch accessor; JSR probes of VRAM/register fetch faults; prior JMP refusal preserved | closed |
| T-07-03 | Information disclosure | frame copy | high | mitigate | Owned initialized backing/output, bounded crop/bit mask, pointer/capacity/overlap/availability admission before publication; sentinels | closed |
| T-07-04 | Denial of service | guest/tools | medium | mitigate | 4096-attempt call limit/overflow preflight, finite fixture budget, bounded/reaped tools and closed fixture selector | closed |
| T-07-05 | Tampering | frame evidence | medium | mitigate | Exact source-reviewed tuple, cumulative dispatch publication, literal pixels, wrong-pixel control and boundary/chunk comparisons | closed |
| T-07-06 | Tampering | installed fixture/package | medium | mitigate | Length/digest admission, relocation and actual installed header/archive/link-input checks outside source/build roots | closed |
| T-07-07 | Denial of service | installed process/input | medium | mitigate | Capped reads/attempts, child/overall deadlines and collection health; missing/truncated/oversized/malformed and wrong-expectation controls | closed |
| T-07-08 | Repudiation | qualification | medium | mitigate | Additive current observations, canonical provenance/source links and explicit hardware/profile limits | closed |
| T-07-SC | Tampering | dependency/tool supply | high | mitigate | No dependency acquisition; existing offline pinned tools, fixed paths/version admission and argument arrays | closed |

## Accepted Risks Log

No accepted risks. All planned dispositions remain mitigation; missing hardware,
rights and publication authority are unchanged scope limits, not accepted risks.

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|---|---|---|---|---|
| 2026-11-10 | 9 | 9 | 0 | Independent typed security auditor |

The auditor observed no unregistered trust-boundary gap. Its final read preceded
the executor's explicit `Threat Flags: None` addition in 07-02; the orchestrator
confirmed that heading afterward. 07-01 has no explicit flag heading, but its
described boundaries map to the register above. No implementation changed during
this reporting reconciliation.

Subsequent CR-01 corrected three source-defined register masks. The independent
code reviewer confirmed the narrow fix and sensitive valid/reserved-bit probes
in [07-REVIEW.md](07-REVIEW.md). Complete operand preflight and exact renderer
admission remain in place; no new trust boundary, dependency or accepted risk
was introduced. Current native/sanitizer observations are linked from
[07-REVIEW-FIX.md](07-REVIEW-FIX.md).

## Sign-Off

- [x] All threats have a mitigation disposition and verified source evidence.
- [x] No accepted risk substitutes for a missing mitigation.
- [x] `threats_open: 0`; `status: verified`.

**Approval:** verified 2026-11-10; software source scope only.
