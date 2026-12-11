---
phase: 45
review: 45-REVIEW.md
titles: json
findings:
  - id: WR-01
    severity: warning
    disposition: open
    title: "Batch audio callback's return value is discarded, silently dropping partially consumed frames"
  - id: WR-02
    severity: warning
    disposition: open
    title: "The per-sample audio fallback is only count-checked; its PCM values are never verified"
  - id: WR-03
    severity: warning
    disposition: open
    title: "The no-wall-clock scan's token list is narrower than its stated guarantee"
  - id: IN-01
    severity: info
    disposition: open
    title: "Write-only static state in the wrapper and the smoke test"
  - id: IN-02
    severity: info
    disposition: open
    title: "`g_pad_map[].label` is unused and the descriptor table is a second source of the mapping"
  - id: IN-03
    severity: info
    disposition: open
    title: "No static assertion ties the 526-frame run buffer to the machine's tick/frame cadence"
  - id: IN-04
    severity: info
    disposition: open
    title: "The \"Never read result after NOT_READY\" comment is misleading"
  - id: IN-05
    severity: info
    disposition: open
    title: "Machine advance refusals end the run silently, unlike the other error paths"
  - id: IN-06
    severity: info
    disposition: open
    title: "The WAV byte comparison assumes a little-endian host while the build guard only checks \"Linux\""
open: 9
total: 9
recorded: 2026-12-11T05:22:08.984Z
---

# Phase 45: Code Review Disposition

| Finding | Severity | Disposition | Source |
|---------|----------|-------------|--------|
| WR-01 | warning | open | - |
| WR-02 | warning | open | - |
| WR-03 | warning | open | - |
| IN-01 | info | open | - |
| IN-02 | info | open | - |
| IN-03 | info | open | - |
| IN-04 | info | open | - |
| IN-05 | info | open | - |
| IN-06 | info | open | - |

Dispositions: `open` (recorded, not yet triaged), `fixed`, `skipped`, `deferred`.
Set `deferred` by hand and put the reason in the Source cell; both are preserved. A `|` in the reason is kept as prose and escaped on the next run.
Re-running the gate keeps every row it can. A row the current review no longer reports is kept and its Source cell flagged, so a finding does not leave this record silently. ONE exception: when a finding id is REUSED by a different finding, the earlier decision cannot keep a row — the id is taken — and it is dropped. A RECORDED decision (anything but `open`) is named on the console when that happens; a row still at `open` is replaced silently, because `open` records no decision to lose.
