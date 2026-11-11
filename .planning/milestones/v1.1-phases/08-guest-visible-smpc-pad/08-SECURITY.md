---
phase: "08"
slug: "guest-visible-smpc-pad"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-11-10"
---

# Phase 8 — Security

The independent typed security auditor verified all six planned mitigations at
ASVS level 1 against the completed Phase 8 source delta. Manual source audit;
no tests rerun by the auditor. Current canonical observations remain in the
plan summary and qualification delta.

## Trust Boundaries

Copied host logical events enter a bounded queue; untrusted guest byte MMIO
reaches command state; immutable issue samples produce reports and guest-owned
memory/pixels; original fixture bytes and installed public execution enter
bounded host/process admission seams.

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|---|---|---|---|---|---|---|
| T-08-01 | Tampering | SMPC access | high | mitigate | `smpc_read`/`smpc_write` enforce exact byte/odd addresses, directions, values, armed/busy/tuple state before mutation; malformed/busy and fault-attribution probes | closed |
| T-08-02 | Denial of service | event/command scheduler | high | mitigate | Whole-batch capacity/bit/timestamp/collision checks before copy, overflow-safe completion, advance preflight, finite fixture and real process deadlines/reap | closed |
| T-08-03 | Tampering | pending work/lifecycle | medium | mitigate | Issue snapshot, atomic completion, input→completion→CPU ordering, reset/reload cancellation and refusal future-behavior probes | closed |
| T-08-04 | Information disclosure | reports/outputs | medium | mitigate | Initialized/reset storage, every exposed byte defined including unused button bits, register allowlist, host memory copy excludes MMIO, refusal sentinels | closed |
| T-08-05 | Spoofing | causal evidence | high | mitigate | Source-built guest performs report loads/stores/pixels; independent thirteen-button/full-frame/chunk vectors; real wrong-report/pixel/no-input controls in public and installed paths | closed |
| T-08-SC | Tampering | dependency/tools | high | mitigate | Existing closed fixture selector, offline pinned GNU paths/version checks and explicit missing-tool failure; no dependency installation/download | closed |

## Accepted Risks Log

No accepted risks. Hardware timing, IRQ and security isolation remain unqualified
scope limits rather than accepted missing mitigations.

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|---|---|---|---|---|
| 2026-11-10 | 6 | 6 | 0 | Independent typed security auditor |

SUMMARY declares no unregistered flags. Busy inter-instruction refusal probes
use the internal test seam; primary guest report/memory/pixel observations use
public operations, and installed checks use the public installed package.

CR-01 subsequently tightened terminal-time command admission so every accepted
command can reach its completion dispatch before counter exhaustion. The
independent [fix confirmation](08-REVIEW.md#independent-fix-confirmation)
verified the narrow guard and state-sensitive boundary probes; current canonical
checks are in [08-REVIEW-FIX.md](08-REVIEW-FIX.md). The fix strengthens the
planned counter/atomicity mitigation without adding a trust boundary or risk.

## Sign-Off

- [x] All planned mitigations verified; no accepted-risk substitution.
- [x] `threats_open: 0`; `status: verified`.

**Approval:** verified 2026-11-10; declared software/L1 scope only.
