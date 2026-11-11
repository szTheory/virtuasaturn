---
phase: "09"
slug: original-game-and-appkit-play
status: verified
threats_open: 0
asvs_level: 1
created: "2026-11-10"
---

# Phase 9 — Security

Independent typed security review verified all 11 planned register rows (10 distinct identifiers; the supply-chain row occurs in both plans). No risk acceptance was used.

## Trust Boundaries

Original source/tooling crosses into bounded guest bytes; public input crosses into the canonical machine; copied frames cross into AppKit bitmaps; native callbacks cross instance lifetime; child output crosses into qualification records. These are local software boundaries, not sandbox or rights guarantees.

## Threat Register

| Threat | Severity | Disposition | Evidence | Status |
|---|---|---|---|---|
| T-09-01 source/tool admission | high | mitigate | builder source/layout/ELF/opcode/repeat admission and selected tool hashes; final manifest | closed |
| T-09-02 guest evidence | high | mitigate | guest rules; independent literal public RAM/pixels; wrong oracle/no-input children | closed |
| T-09-03 bounded game/processes | high | mitigate | finite readiness/advance/image limits; shared capped collector/group reap; 15-second aggregate | closed |
| T-09-04 evidence privacy | medium | mitigate | controlled relative identities/failure vocabulary and selected fields; current records have no private paths | closed |
| T-09-05 input lifetime | high | mitigate | production responder/repeat rejection, focus release, fault disable, reload clearing; actual NSEvents | closed |
| T-09-06 frame access | high | mitigate | format/geometry/stride/capacity/identity admission; bounded allocated conversion and capture coordinates | closed |
| T-09-07 callback lifetime | high | mitigate | finite callbacks/requests, main-thread serialization, invalidation before idempotent destroy; production close | closed |
| T-09-08 native evidence | high | mitigate | production-view capture and independent semantic/raw/capture literals; real rejected controls | closed |
| T-09-09 consumer admission | medium | mitigate | public-only headers/library; explicit bounded regular image and complete-read checks | closed |
| T-09-SC (both plans) | high | mitigate | offline selected GNU tools; system AppKit/Foundation; no package installation | closed |

## Accepted Risks Log

No accepted risks. Tool hashes measure identity without authenticating origin. Existing rights, physical hardware, publication and license stops remain.

## Security Audit

| Date | Planned rows | Closed | Blocking open | Reviewer |
|---|---|---|---|---|
| 2026-11-10 | 11 | 11 | 0 | independent gsd-security-auditor |

The reviewer checked current source identities against passing native/sanitizer reports (16.675/31.505 seconds), reused those observations and did not modify implementation or rerun checks. No unregistered threat flag was reported. ASVS level 1, blocking threshold high.

## Sign-Off

All planned mitigations verified; status verified and threats_open zero. No owner action required.

Scoped post-audit changes retain these controls: explicit canonical AppKit configuration, waiting/fault label selection, per-observation temporary-object lifetime, actual-view raster cropping with independent backing-coordinate checks, and shared ready-host rejection observations. Existing process deadlines, all failure mechanisms and 100 success checkpoints remain. Final source-matching native/sanitizer runs passed in 18.951/39.727 seconds. The goal verifier independently assesses the changed observation/lifetime paths before acceptance.
