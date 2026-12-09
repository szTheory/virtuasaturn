---
phase: "25"
slug: "acceptance-and-frame"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-12-09"
---

# Phase 25 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| guest -> bus | A guest-controlled `vbr`, `registers[15]` (SP) and vector address cross into the frame/vector path; every read/write is bounds-checked before commit. | 32-bit VBR, SP, vector address |
| guest -> acceptance decision | The inhibit/slot model-policy state (`interrupt_inhibit_next`) decides whether delivery proceeds; it is CPU state, not guest-mutable memory. | CPU inhibit flag |
| guest -> SCU IST state | Acceptance clears one modeled pending source bit; a pending sibling source must survive the same acceptance. | IST word, source index |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-25-01 | Tampering | `vs_core_exception_frame` (VBR/SP/vector addresses) | high | mitigate | Reuses the existing preflight: `prepare_passive_guest_write` / `data_pointer` bounds-check the SR write, PC write and vector read before any commit; alignment checks refuse a misaligned SP/vector. No new address arithmetic beyond `15-i` / `0x40+i`. | closed |
| T-25-02 | Tampering | `deliver_profile6_interrupt` (IST clear ordering) | high | mitigate | `vs_scu_accept` is called only on `VS_SH2_INTERRUPT_ENTERED`; a `VS_SH2_INTERRUPT_FAULT` returns without clearing IST, so the event is not lost on a failed entry. | closed |
| T-25-03 | Tampering | `deliver_profile6_interrupt` / `vs_core_interrupt_request_eligible` (inhibit/slot) | high | mitigate | The existing eligibility gate refuses when `interrupt_inhibit_next != 0`; delivery runs before the CPU step so the previous instruction's flag is honored. Contract rows pin the delayed-branch slot, the eight special-form families, and not-taken BT/S/BF/S. | closed |
| T-25-04 | DoS / Tampering | `vs_scu_accept` (IST clear scope + handler re-entry) | high | mitigate | `vs_scu_accept` clears exactly `1u << source_index` and increments only that counter; the simultaneous-source row pins the sibling bit survives, and the re-entry row pins the accepted count does not double after RTE. | closed |
| T-25-05 | Tampering | `vs_instance_advance` (profile bleed) | medium | mitigate | `deliver_profile6_interrupt` and the CPU-step skip are gated on `is_sh2_profile`; profiles 1-5 keep `accepted_tick == 0` and the unchanged CPU-step loop, confirmed by the full headless digest checks. | closed |
| T-25-SC | Tampering | npm/pip/cargo installs | low | accept | No package is installed this phase; the legitimacy gate is not applicable. | closed |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above `workflow.security_block_on` count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

---

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|
| AR-25-01 | T-25-SC | No package install; C source only. | GSD secure-phase | 2026-12-09 |

---

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|------------|---------------|--------|------|--------|
| 2026-12-09 | 6 | 6 | 0 | GSD secure-phase (ASVS L1) + Phase 25 code review |

---

## Sign-Off

- [x] All threats have a disposition (mitigate / accept / transfer)
- [x] Accepted risks documented in Accepted Risks Log
- [x] `threats_open: 0` confirmed
- [x] `status: verified` set in frontmatter

**Approval:** verified 2026-12-09
