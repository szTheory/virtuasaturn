---
phase: 44
review: 44-REVIEW.md
titles: json
findings:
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
  - id: IN-09
    severity: info
    disposition: open
    title: "`.info` \"first frame is black\" is demo-specific, not a core property"
  - id: WR-01
    severity: warning
    disposition: fixed
    title: "Installed `.info` description still advertised the Phase 43 black-frame skeleton"
  - id: WR-02
    severity: warning
    disposition: fixed
    title: "Demo digest gate was configure-time only and not a configure dependency"
  - id: WR-03
    severity: warning
    disposition: fixed
    title: "\"Advances exactly 269,312 ticks\" was unconditional in docs and comments"
  - id: WR-04
    severity: warning
    disposition: fixed
    title: "Smoke test no longer asserted that Phase 44 discards audio"
open: 9
total: 13
recorded: 2026-12-11T03:04:49.291Z
---

# Phase 44: Code Review Disposition

| Finding | Severity | Disposition | Source |
|---------|----------|-------------|--------|
| IN-01 | info | open | - |
| IN-02 | info | open | - |
| IN-03 | info | open | - |
| IN-04 | info | open | - |
| IN-05 | info | open | - |
| IN-06 | info | open | - |
| IN-07 | info | open | - |
| IN-08 | info | open | - |
| IN-09 | info | open | - |
| WR-01 | warning | fixed | 44-REVIEW-FIX.iter2.md (not in the current review) |
| WR-02 | warning | fixed | 44-REVIEW-FIX.iter2.md (not in the current review) |
| WR-03 | warning | fixed | 44-REVIEW-FIX.iter2.md (not in the current review) |
| WR-04 | warning | fixed | 44-REVIEW-FIX.iter2.md (not in the current review) |

Dispositions: `open` (recorded, not yet triaged), `fixed`, `skipped`, `deferred`.
Set `deferred` by hand and put the reason in the Source cell; both are preserved. A `|` in the reason is kept as prose and escaped on the next run.
Re-running the gate keeps every row it can. A row the current review no longer reports is kept and its Source cell flagged, so a finding does not leave this record silently. ONE exception: when a finding id is REUSED by a different finding, the earlier decision cannot keep a row — the id is taken — and it is dropped. A RECORDED decision (anything but `open`) is named on the console when that happens; a row still at `open` is replaced silently, because `open` records no decision to lose.
