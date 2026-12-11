---
phase: 43
review: 43-REVIEW.md
titles: json
findings:
  - id: CR-01
    severity: critical
    disposition: open
    title: "`.dockerignore` omits the documented `build-libretro/` tree, so the documented Docker build hard-fails after a local build"
  - id: WR-01
    severity: warning
    disposition: open
    title: "Manual install puts the `.info` in the `cores/` directory instead of the Core Info directory"
  - id: WR-02
    severity: warning
    disposition: open
    title: "Docker smoke step can report success without running the smoke test"
  - id: WR-03
    severity: warning
    disposition: open
    title: "macOS build skips the version script, exporting the static library's `vs_*` symbols"
  - id: WR-04
    severity: warning
    disposition: open
    title: "`SET_PIXEL_FORMAT` result is ignored; RGB565 is presented even if rejected"
  - id: WR-05
    severity: warning
    disposition: open
    title: "`.info` description overstates Phase 43 capability"
  - id: WR-06
    severity: warning
    disposition: open
    title: "Docker apt packages are unpinned, so the build is not reproducible across rebuilds"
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
open: 15
total: 15
recorded: 2026-12-11T00:50:43.726Z
---

# Phase 43: Code Review Disposition

| Finding | Severity | Disposition | Source |
|---------|----------|-------------|--------|
| CR-01 | critical | open | - |
| WR-01 | warning | open | - |
| WR-02 | warning | open | - |
| WR-03 | warning | open | - |
| WR-04 | warning | open | - |
| WR-05 | warning | open | - |
| WR-06 | warning | open | - |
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
