---
phase: 43
review: 43-REVIEW.md
titles: json
findings:
  - id: IN-01
    severity: info
    disposition: open
    title: "Phase-43 state is written but never read"
  - id: IN-02
    severity: info
    disposition: open
    title: "`retro_set_controller_port_device` is an empty no-op with a pointless branch"
  - id: IN-03
    severity: info
    disposition: open
    title: "`retro_deinit` clears callbacks that the frontend may not re-register"
  - id: IN-04
    severity: info
    disposition: open
    title: "`-O2` is overridden by the `-O3` from `Release`"
  - id: IN-05
    severity: info
    disposition: open
    title: "Docs claim the headless gate forces `VS_ENABLE_LIBRETRO` off, but the gate relies on the default"
  - id: IN-06
    severity: info
    disposition: open
    title: "Docs content-policy and intro wording are imprecise"
  - id: IN-07
    severity: info
    disposition: open
    title: "Smoke-test coverage gaps and an unused include"
  - id: IN-08
    severity: info
    disposition: open
    title: "`has_vsimg_suffix(NULL)` returning true is intentional but undocumented"
  - id: IN-09
    severity: info
    disposition: open
    title: "The RGB565-rejection branch added by the WR-04 fix has no automated test"
  - id: CR-01
    severity: critical
    disposition: fixed
    title: "`.dockerignore` omitted the documented `build-libretro/` tree"
  - id: WR-01
    severity: warning
    disposition: fixed
    title: "Manual install put the `.info` in the `cores/` directory"
  - id: WR-02
    severity: warning
    disposition: fixed
    title: "Docker smoke step could pass without running the smoke test"
  - id: WR-03
    severity: warning
    disposition: fixed
    title: "macOS build skipped the version script and exported `vs_*` symbols"
  - id: WR-04
    severity: warning
    disposition: fixed
    title: "`SET_PIXEL_FORMAT` result was ignored"
  - id: WR-05
    severity: warning
    disposition: fixed
    title: "`.info` description overstated Phase 43 capability"
  - id: WR-06
    severity: warning
    disposition: fixed
    title: "Docker apt packages were unpinned"
open: 9
total: 16
recorded: 2026-12-11T01:03:14.694Z
---

# Phase 43: Code Review Disposition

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
| CR-01 | critical | fixed | 43-REVIEW-FIX.iter2.md (not in the current review) |
| WR-01 | warning | fixed | 43-REVIEW-FIX.iter2.md (not in the current review) |
| WR-02 | warning | fixed | 43-REVIEW-FIX.iter2.md (not in the current review) |
| WR-03 | warning | fixed | 43-REVIEW-FIX.iter2.md (not in the current review) |
| WR-04 | warning | fixed | 43-REVIEW-FIX.iter2.md (not in the current review) |
| WR-05 | warning | fixed | 43-REVIEW-FIX.iter2.md (not in the current review) |
| WR-06 | warning | fixed | 43-REVIEW-FIX.iter2.md (not in the current review) |

Dispositions: `open` (recorded, not yet triaged), `fixed`, `skipped`, `deferred`.
Set `deferred` by hand and put the reason in the Source cell; both are preserved. A `|` in the reason is kept as prose and escaped on the next run.
Re-running the gate keeps every row it can. A row the current review no longer reports is kept and its Source cell flagged, so a finding does not leave this record silently. ONE exception: when a finding id is REUSED by a different finding, the earlier decision cannot keep a row — the id is taken — and it is dropped. A RECORDED decision (anything but `open`) is named on the console when that happens; a row still at `open` is replaced silently, because `open` records no decision to lose.
