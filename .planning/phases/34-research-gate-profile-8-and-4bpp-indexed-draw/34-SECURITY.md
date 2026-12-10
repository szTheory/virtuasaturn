---
phase: 34-research-gate-profile-8-and-4bpp-indexed-draw
status: secured
asvs_level: 1
block_on: high
threats_total: 9
threats_open: 0
audited: 2026-12-10
---

# Phase 34 — Security audit

ASVS L1 verification of every declared threat in 34-01/02/03-PLAN.md. No implementation file was modified by the audit. The focused `sprite_profile_contract` was independently rebuilt and run (16/16 PASS).

## Trust boundaries

- Gate record → public query: frozen manual citations and model-policy labels become the query's pinned values.
- Guest command words → VDP1 draw: `CMDPMOD`, `CMDCOLR`, `CMDSRCA`, `CMDSIZE` and the 4bpp source are untrusted guest input.
- Raw bank word → CRAM lookup: a guest-controlled word selects a CRAM entry during composition.
- Internal tile frame → published RGB555: the opacity marker must never cross the publication boundary.

## Threat table

| Threat | Category | Severity | Disposition | Status | Evidence |
|---|---|---|---|---|---|
| T-34-01 | Tampering | medium | mitigate | closed | `src/core.c:965-1003`; `tests/sprite_profile_contract.c:838-891` |
| T-34-02 | Repudiation | low | mitigate | closed | `34-GATE.md:1-31` (run ID `gate-34-7f3a9c2b1d4e`, frozen SHA `861a82c`, date, labels) |
| T-34-03 | Tampering | medium | mitigate | closed | `src/core.c:118-139,688-715`; `tests/sprite_profile_contract.c:896-966,993-1078` |
| T-34-04 | Spoofing | medium | mitigate | closed | `tests/profile6_contract.c:82-105`; `src/core.c:673-717` |
| T-34-SC | Tampering (supply chain) | high | mitigate | closed | `CMakeLists.txt:789-793`; `scripts/check.py:83,400`; no dependency/fetch/exec added |
| T-34-05 | Tampering | high | mitigate | closed | `src/core.c:1586-1614`; `tests/sprite_profile_contract.c:257-285,391-444` |
| T-34-06 | Information disclosure | medium | mitigate | closed | `src/core.c:1552-1554`; `src/vdp2.h:33-35`; `tests/sprite_profile_contract.c:485-542` |
| T-34-07 | Tampering | medium | mitigate | closed | `src/vdp2.c:143-201`; `src/core.c:1458-1469,1510-1515,1571`; `tests/sprite_profile_contract.c:635-677` |
| T-34-08 | Denial of service | low | mitigate | closed | `src/core.c:1607-1613`; `tests/sprite_profile_contract.c:418-444` |

## Unregistered threat flags

None. The new read-only `vs_vdp1_sprite_profile_get` maps to T-34-01; the private `vs_vdp2_tile_render_marked` maps to T-34-07.

## Residual risk

- The raw-word surface contract and the tile bit-15 marker are model-policy backed, not hardware-observed; they are documented and query-visible and proven only by the headless oracles.
- Sprite pixels sample CRAM live while tile pixels are trigger-latched; this is a labelled model simplification, not hardware truth.
- One charged source read per pixel overcharges 4bpp (four pixels share a word); this preserves the existing caps.
- PR/CC-nonzero banks and SPD=1 are refused, narrowing the real-game surface; this is the deliberate PRISB-D/SPD deferral.
- `LISTING_STREAM_LIMIT` (128 KiB, `scripts/check.py:83`) is a harness-only cap over the trusted filtered CTest listing; truncation still fails the run and the shared `STREAM_LIMIT` is unchanged. Accepted disposition, non-security.
- No accepted risks or transfers were declared; all dispositions are mitigate.

**Verdict:** SECURED — 9/9 threats closed at ASVS L1; `threats_open: 0`.
