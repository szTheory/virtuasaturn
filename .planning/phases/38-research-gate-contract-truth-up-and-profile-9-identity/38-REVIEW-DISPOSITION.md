---
phase: 38
review: 38-REVIEW.md
titles: json
findings:
  - id: IN-01
    severity: info
    disposition: open
    title: "Same-cycle ordering record cites the wrong `src/core.c` line range"
  - id: IN-02
    severity: info
    disposition: open
    title: "Sprite-vs-sprite blocker is attributed to `38-GATE.md` but lives in `38-RESEARCH.md`"
  - id: IN-03
    severity: info
    disposition: open
    title: "Internal `src/core.c` comments are stale for profiles 8 and 9"
  - id: IN-04
    severity: info
    disposition: open
    title: "`digest_append` writes into a fixed buffer without a bound check"
  - id: IN-05
    severity: info
    disposition: open
    title: "Unused `<stdlib.h>` include"
  - id: IN-06
    severity: info
    disposition: open
    title: "Inheritance coverage gaps in the new contract test"
  - id: IN-07
    severity: info
    disposition: open
    title: "New `38-GATE.md` link will break when the phase is archived"
  - id: IN-08
    severity: info
    disposition: open
    title: "API row omits the also-deferred skip-call/skip-return modes"
  - id: IN-09
    severity: info
    disposition: open
    title: "Same-cycle `[U]` assertion is not scoped to the section"
  - id: WR-01
    severity: warning
    disposition: fixed
    title: "Public profile-9 identity advertises unimplemented command-record capability"
  - id: WR-03
    severity: warning
    disposition: fixed
    title: "`vs_instance_copy_video_frame` row still names only profiles 4 and 5"
  - id: WR-04
    severity: warning
    disposition: fixed
    title: "Pointer-first refusal precedence is not actually exercised"
open: 9
total: 12
recorded: 2026-12-10T18:48:08.719Z
---

# Phase 38: Code Review Disposition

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
| WR-01 | warning | fixed | 38-REVIEW-FIX.md (not in the current review) |
| WR-03 | warning | fixed | 38-REVIEW-FIX.md (not in the current review) |
| WR-04 | warning | fixed | 38-REVIEW-FIX.md (not in the current review) |

Dispositions: `open` (recorded, not yet triaged), `fixed`, `skipped`, `deferred`.
Set `deferred` by hand and put the reason in the Source cell; both are preserved. A `|` in the reason is kept as prose and escaped on the next run.
Re-running the gate keeps every row it can. A row the current review no longer reports is kept and its Source cell flagged, so a finding does not leave this record silently. ONE exception: when a finding id is REUSED by a different finding, the earlier decision cannot keep a row — the id is taken — and it is dropped. A RECORDED decision (anything but `open`) is named on the console when that happens; a row still at `open` is replaced silently, because `open` records no decision to lose.
