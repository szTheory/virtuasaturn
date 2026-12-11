---
phase: 44
review: 44-REVIEW.md
titles: json
findings:
  - id: WR-01
    severity: warning
    disposition: open
    title: "Installed `.info` description still advertises the Phase 43 black-frame skeleton"
  - id: WR-02
    severity: warning
    disposition: open
    title: "Demo digest gate is configure-time only and is not a configure dependency"
  - id: WR-03
    severity: warning
    disposition: open
    title: "\"Advances exactly 269,312 ticks\" is unconditional in the docs and code comment"
  - id: WR-04
    severity: warning
    disposition: open
    title: "Smoke test no longer asserts that Phase 44 discards audio"
  - id: IN-01
    severity: info
    disposition: open
    title: "`g_loaded` is write-only dead state"
  - id: IN-02
    severity: info
    disposition: open
    title: "`g_last_video_data` is write-only dead state in the smoke test"
  - id: IN-03
    severity: info
    disposition: open
    title: "NULL path silently bypasses the documented `.vsimg` extension policy"
  - id: IN-04
    severity: info
    disposition: open
    title: "Guest-fault message ignores `fault_pc_valid`"
  - id: IN-05
    severity: info
    disposition: open
    title: "Impossible-state guard — `VS_NOT_READY` retry in `advance_frame`"
  - id: IN-06
    severity: info
    disposition: open
    title: "Impossible-state guard — video-copy failure reporting branch"
  - id: IN-07
    severity: info
    disposition: open
    title: "Pacing and per-chunk drain are proven on the reference mirror, not the loaded core"
  - id: IN-08
    severity: info
    disposition: open
    title: "Reference advance model diverges from the wrapper on `WAITING_FOR_INTERRUPT`"
open: 12
total: 12
recorded: 2026-12-11T02:53:16.712Z
---

# Phase 44: Code Review Disposition

| Finding | Severity | Disposition | Source |
|---------|----------|-------------|--------|
| WR-01 | warning | open | - |
| WR-02 | warning | open | - |
| WR-03 | warning | open | - |
| WR-04 | warning | open | - |
| IN-01 | info | open | - |
| IN-02 | info | open | - |
| IN-03 | info | open | - |
| IN-04 | info | open | - |
| IN-05 | info | open | - |
| IN-06 | info | open | - |
| IN-07 | info | open | - |
| IN-08 | info | open | - |

Dispositions: `open` (recorded, not yet triaged), `fixed`, `skipped`, `deferred`.
Set `deferred` by hand and put the reason in the Source cell; both are preserved. A `|` in the reason is kept as prose and escaped on the next run.
Re-running the gate keeps every row it can. A row the current review no longer reports is kept and its Source cell flagged, so a finding does not leave this record silently. ONE exception: when a finding id is REUSED by a different finding, the earlier decision cannot keep a row — the id is taken — and it is dropped. A RECORDED decision (anything but `open`) is named on the console when that happens; a row still at `open` is replaced silently, because `open` records no decision to lose.
