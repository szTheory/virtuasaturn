---
phase: "06"
slug: direct-load-profile-and-sh-2-tracer
status: verified
threats_open: 0
asvs_level: 1
created: "2026-11-10"
---

# Phase 6 — Security

Trust boundaries are untrusted host image → runner admission; copied guest image → deterministic bounded machine; tool/source products → fixture admission; child process → bounded evidence collector. This is no security sandbox claim.

## Threat Register

| Threat | Category | Severity | Mitigation / evidence | Disposition | Status |
|---|---|---|---|---|---|
| T-06-01 | Tampering | high | Loader complete-image/entry/stack preflight; direct_load_contract | mitigate | closed |
| T-06-02 | Information disclosure | high | Complete copied spans and canonical/alias limits; direct_load_contract | mitigate | closed |
| T-06-03 | Tampering | high | Slot validation and latched delayed control transfer; direct_load_contract; execution_overflow | mitigate | closed |
| T-06-04 | Denial of service | high | Builder bounds, deadlines, kill/reap and product admission; sh2_tracer_fixture_contract | mitigate | closed |
| T-06-05 | Elevation of privilege | medium | Profile gates and full reset/isolation; direct_load_contract | mitigate | closed |
| T-06-06 | Spoofing | medium | Independent literal results and signed comparison operand review; fixture admission; signed extrema | mitigate | closed |
| T-06-07 | Denial of service | high | Finite runner work and bounded collector; review amendment: nonblocking descriptor admission rejects FIFO; headless_tracer_record including kept-open FIFO | mitigate | closed |
| T-06-08 | Spoofing | high | Require valid complete actual observations and semantic agreement; wrong result/fault/short budget and recoveries | mitigate | closed |
| T-06-09 | Tampering | medium | Source/generated identities, no stale or skipped evidence; check.py; tracer_record | mitigate | closed |
| T-06-10 | Information disclosure | medium | Controlled normalized reports without raw private streams; tracer_record; check.py | mitigate | closed |
| T-06-11 | Repudiation | medium | Original fixture/tool provenance and bounded software claims; manifest/README/manual semantic review | mitigate | closed |
| T-06-12 | Denial of service | high | 4096 request cap and overflow preflight before terminal states; direct_load_contract; execution_overflow | mitigate | closed |
| T-06-13 | Information disclosure | high | Aligned complete fetch/operand ranges before effects; direct_load_contract; execution_overflow | mitigate | closed |
| T-06-SC | Tampering | high | Existing pinned offline build tools; no recurring installs; CMake; builder; canonical checks | mitigate | closed |

## Audit Trail

Independent `gsd-security-auditor` reviewed the 15-file Phase6 closure at `d89e4c8`, deduplicated repeated supply-chain declarations and returned SECURED: 14/14 mitigations closed, no unregistered flags or accepted risks. It checked actual source/test/generated identities, JUnit digests and full CTest logs; no suites rerun. A separate code reviewer subsequently found a kept-open FIFO denial-of-service path that the threat review missed. The scoped fix adds nonblocking descriptor-based regular-file/size admission and an actual FIFO refusal/recovery control. Root inspected the delta; current native and sanitizer full checks passed after it and the loader coverage addition. The independent original audit is not represented as having reviewed later changes.

No accepted risks. All threats are mitigated and `threats_open: 0`. This verifies local declared controls, not hardware accuracy, normal boot, playability, content redistribution or publication permission.
