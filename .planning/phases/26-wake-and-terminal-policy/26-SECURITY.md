---
phase: "26"
slug: "wake-and-terminal-policy"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-12-09"
---

# Phase 26 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| guest -> wake predicate | Untrusted raster phase and device state decide whether a sleeping CPU can see a future source. | 64-bit phase, IST/IMS/T0C/T1MD |
| sleeping CPU -> wake entry | A waiting CPU accepts the next eligible source through the wake-capable entry. | level, vector, SP, SR |
| guest -> sleep accounting | The waiting-tick counter is guest-visible through the work query. | `sleep_ticks`, `accepted[]` |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-26-01 | Information disclosure | `src/scu.c` `vs_scu_wakeable_level` | low | mitigate | The predicate is invoked only under `is_sh2_profile`; profiles 1-5 pass literal 0 to `terminal_waiting`, so their calloc-zeroed, never-reset SCU is never read. The function NULL-checks `s` and reads only fields initialized by `vs_scu_reset`. | closed |
| T-26-02 | Denial of service | `src/scu.c` `vs_scu_wakeable_level` | low | mitigate | A guest making the predicate return nonzero forever cannot loop unbounded: every `vs_instance_advance` call is capped at `VS_DIRECT_LOAD_TICKS_PER_CALL` (4096) and the predicate is a fixed four-iteration scan with no allocation. | closed |
| T-26-03 | Tampering | `src/sh2.c` `vs_sh2_wake_interrupt` | medium | mitigate | The wake entry reuses `vs_core_exception_frame`, which preflights the SR write, PC write and vector read and commits nothing on refusal; a failure records a typed fault and changes no memory. | closed |
| T-26-04 | Denial of service | `src/sh2.c` `vs_sh2_wake_interrupt` | medium | mitigate | `waiting_for_interrupt` is cleared only on `VS_SH2_INTERRUPT_ENTERED`, so a faulted or refused wake preserves the sleep state and the pending event (no lost interrupt, no stuck-running CPU). | closed |
| T-26-05 | Denial of service | `src/core.c` `sleep_ticks` | low | mitigate | `sleep_ticks` is `uint64_t` and the `diagnostic_ticks` overflow is preflighted before any mutation, so the counter cannot wrap reachably; the increment is gated on `is_sh2_profile`. | closed |
| T-26-06 | Tampering | `tests/scu_raster_contract.c` `scu_partition_case` | medium | mitigate | The case drives only the in-range WorkRAM guest and existing seams; the full headless gate re-verifies profiles 1-5 digests and profile-6 exception words stay byte-identical. | closed |
| T-26-SC | Tampering | npm/pip/cargo installs | high | mitigate | No package is installed and no dependency added this phase. | closed |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above `workflow.security_block_on` count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

---

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|

No accepted risks.

---

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|------------|---------------|--------|------|--------|
| 2026-12-09 | 7 | 7 | 0 | GSD secure-phase (ASVS L1) + Phase 26 code review |

---

## Sign-Off

- [x] All threats have a disposition (mitigate / accept / transfer)
- [x] Accepted risks documented in Accepted Risks Log
- [x] `threats_open: 0` confirmed
- [x] `status: verified` set in frontmatter

**Approval:** verified 2026-12-09
