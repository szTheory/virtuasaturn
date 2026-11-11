---
phase: "12"
slug: "bounded-vdp1-drawing-and-framebuffer-lifecycle"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-11-10"
---
# Phase 12 — Security

Trust boundaries are guest addresses/commands into canonical device state, fixture inputs/tools into guest bytes and child/JSON output into pass classification. The planned register existed before execution. L1 source-pattern classification finds all mitigations; the workflow's no-open-threat short circuit applies. This is not a separate deep security audit.

| Threat ID | Category | Component | Severity | Disposition | Mitigation/evidence | Status |
|---|---|---|---|---|---|---|
| T-12-01 | Tampering | VDP1 bus/registers | high | mitigate | graphics_data_pointer/register_write validate bounded spans, word-only controls and legal transitions; public bus_edges/transitions canaries | closed |
| T-12-02 | Information disclosure | Source/surface indexing | high | mitigate | Full source span, nonnegative fitting rectangles, safe subtraction/index bounds; malformed_commands/bus_edges/raw literal checks | closed |
| T-12-03 | Denial of service | Device work | high | mitigate | graphics_step charges one unit, finite cursors/categories and whole-budget preflight; reachable_limits and sleeping/partition/overflow controls | closed |
| T-12-04 | Spoofing | Fault/frame evidence | medium | mitigate | Typed GRAPHICS faults and fault_device attribution; independent raw words/END/ownership; unchanged NOT_READY frame canaries | closed |
| T-12-05 | Tampering | Canonical shared paths | medium | mitigate | Profile4 gates VDP1; unchanged profile1–3/original-game preservation owners pass | closed |
| T-12-06 | Tampering | Fixture admission | high | mitigate | Original source/product provenance, offline pinned tools, observed ELF/map/opcodes/ranges, repeated identical builds and admission controls | closed |
| T-12-07 | Denial of service | Child/JSON collection | high | mitigate | Bounded reads/output/deadlines/process reaping reused; strict JSON and actual timeout/output/launch/exit/signal controls | closed |
| T-12-08 | Spoofing | Diagnostic success | medium | mitigate | Guest framebuffer reports checked against independent C literals; actual wrong-pixel/marker failures and exact assertion-to-case mapping | closed |
| T-12-09 | Information disclosure | Provenance material | medium | mitigate | Repository-relative source/provenance, local original fixture, bounded records; no protected/private assets | closed |
| T-12-SC | Tampering | Dependencies | high | mitigate | No dependency/install/network introduced; existing offline tools only | closed |

## Accepted Risks Log

No accepted risks. No authority, rights, publication, hardware or paid-service stop changed. Source API caller-ownership/serialization limits remain explicit.

## Security Audit

All planned threats have implementation/test mitigation patterns and are closed; no blocking or below-threshold open row remains. Current headless selected route observes real guest drawing/lifecycle, finite work and strict failure controls. Source-backed addresses/control semantics remain distinct from synthetic scheduling; no hardware, complete composed output or native-host acceptance is claimed in12.
