---
phase: "24"
slug: "raster-and-scu-registers"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-12-09"
---

# Phase 24 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| guest tick loop -> `vs_scu_tick` | Untrusted guest-controlled tick arithmetic and TVMD.DISP cross into the device model. | 64-bit tick, DISP bit |
| guest store/load -> SCU register window | Untrusted width, address, alignment and value reach IMS/IST/T0C/T1MD admission. | 32-bit address, size, value |
| guest store/load -> `vdp2_registers[0x004]` | The TVSTAT shadow is written by the tick and read word-only by the guest. | 16-bit shadow word |
| host -> public query | Untrusted profile id and out pointers reach the copied query output. | profile id, output pointer |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-24-01 | Tampering | `vs_scu_tick` TVSTAT write | medium | mitigate | The TVSTAT word is computed from unsigned 32-bit `line`/`in_line` derived from a 64-bit modulo; `core.c` writes only the fixed 2-byte offset `0x004` within `VDP2_REGISTER_CAPACITY` (`0x100`). | closed |
| T-24-02 | Tampering | `vs_scu_tick` phase arithmetic | medium | mitigate | `phase = tick % 269312`; `line = phase / 1024` and `in_line = phase % 1024` stay in `0..262` and `0..1023`; no signed arithmetic. | closed |
| T-24-03 | Information Disclosure | `vs_scu` device state | low | mitigate | `vs_scu_reset` initializes `ims` to `0x0000BFFF` and zeroes every other field; the instance is calloc'd at create. | closed |
| T-24-04 | Tampering | `vs_scu_in_window`/`vs_scu_read`/`vs_scu_write` | high | mitigate | Exact four-register admission under a bounded `0x100` window; longword-only, 4-byte aligned; `vs_scu_read`/`vs_scu_write` now guard the window themselves; no guest-derived pointer beyond the bounded span. | closed |
| T-24-05 | Tampering | IMS write staging | high | mitigate | Width, alignment, address and the `0xBFF0` unimplemented-bit pattern (bits 4-31) are validated before any mutation; `pending_ims` is staged and `ims`/`ist` commit atomically at the next tick, so a refusal commits nothing. | closed |
| T-24-06 | Tampering / DoS | `vs_raster_profile_get` / `vs_instance_interrupt_work_get` | low | mitigate | Null-out and profile checks precede any write; small fixed-size copied structs; output unchanged on refusal. | closed |
| T-24-07 | Information Disclosure | fault address recording | low | mitigate | `set_data_fault` stores the guest address as a value; `vs_core_data_fault` returns it without dereferencing it. | closed |
| T-24-08 | Tampering | `vs_scu_accept` / staged IMS commit | medium | mitigate | `vs_scu_accept` guards `source_index < 4` and clears a single masked bit; `ist &= ims` applies atomically at the tick boundary; no source can clear another's pending bit. | closed |
| T-24-SC | Tampering | npm/pip/cargo installs | high | mitigate | None — this phase installs no package; it adds C source to the existing C17/CMake project. | closed |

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
| 2026-12-09 | 9 | 9 | 0 | GSD secure-phase (ASVS L1) + Phase 24 code review |

---

## Sign-Off

- [x] All threats have a disposition (mitigate / accept / transfer)
- [x] Accepted risks documented in Accepted Risks Log
- [x] `threats_open: 0` confirmed
- [x] `status: verified` set in frontmatter

**Approval:** verified 2026-12-09
