---
phase: "10"
slug: installed-playable-route-qualification
status: verified
threats_open: 0
asvs_level: 1
created: "2026-11-11"
---

# Phase 10 — Security

Independent typed security review verified all seven planned mitigations at ASVS level 1, blocking threshold high. No risk acceptance was used.

| Threat | Severity | Disposition | Verified mitigation | Status |
|---|---|---|---|---|
| T-10-01 | high | mitigate | Closed manifest, component/leaf checks, no-follow/nonblocking bounded descriptor reads, preflight and exclusive descriptor publication; real path/FIFO/change/destination controls | closed |
| T-10-02 | high | mitigate | 65536/196608-byte caps, special-file rejection, 40/45/58-second enclosing limits and existing capped process-group reap | closed |
| T-10-03 | high | mitigate | Registry/environment lookup disabled, relocated package only, actual source/include/compiler/link closure and real missing/restored package/source probes | closed |
| T-10-04 | high | mitigate | One fixture owner, fresh run/mode/owner identity, source/artifact/report/capture digests and actual predicates; mutation/skip controls | closed |
| T-10-05 | medium | mitigate | Relative labels, controlled failure vocabulary, bounded omitted child text and actual private-output omission probe | closed |
| T-10-06 | high | mitigate | Every copied C/Objective-C compilation/link instrumented in sanitizer mode; installed archive sanitizer symbols checked; Release/NDEBUG distinguished from Debug core | closed |
| T-10-SC | high | mitigate | Existing tools, local package and system AppKit only; no dependency install/fetch | closed |

Evidence: `tests/installed_consumer.py`, `tests/installed_copy_contract.py`, external/root CMake, `scripts/check.py`, existing bounded collector. The actual NSApplication superclass-dispatch receipt repair stays inside the declared native-evidence boundary; no guest/core/product hook was introduced.

The reviewer reconciled stable native/sanitizer records without rerunning tests or modifying implementation. The later scoped metadata identity fix additionally retains Config/Targets snapshots with bounded regular reads and validates actual template mutation/missing/corrupt metadata; [fix evidence](10-REVIEW-FIX.md) reports the final source-matching pair at 21.639879/33.792124 seconds. Independent goal verification checks this narrow delta before acceptance. No new threat boundary or acceptance of missing rights/hardware/publication authority follows.

No accepted risks or unregistered threat flags. All planned dispositions verified; threats_open zero.
