---
schema_version: 1
open_count: 5
waived_count: 0
fixed_count: 11
total_count: 16
last_updated: 2026-12-11T12:20:31.455Z
---

# Broken Windows Ledger

> Cross-phase defect register. With `workflow.windows_enforce` enabled, `/gsd-ship` blocks while `open_count > 0`.
> Waive with `gsd-tools windows waive <id> "<reason>"` (reason required).
> Mark fixed with `gsd-tools windows fixed <id>`.

| id | phase | kind | file | line | description | status | reason | recorded_at | resolved_at |
|----|-------|------|------|------|-------------|--------|--------|-------------|-------------|
| 1 | 03 | deviation | tests/execution_contract.c |  | Extended the existing positional result initializer for appended shared-profile accounting fields; resolved and verified in the tracer commit. | fixed |  | 2026-11-10T04:45:46.041Z | 2026-11-10T04:46:34.682Z |
| 2 | 03 | deviation | tests/fixtures/shared-interaction/encode.py |  | Review exposed source/output alias truncation; alias refusals and atomic distinct-output replacement now preserve source. | fixed |  | 2026-11-10T05:04:30.963Z | 2026-11-10T05:05:26.669Z |
| 3 | 03 | deviation | src/headless.c |  | Review exposed matching preloaded words marked pass during a guest fault; one complete-success predicate now controls JSON pass and exit. | fixed |  | 2026-11-10T05:04:31.065Z | 2026-11-10T05:05:26.762Z |
| 4 | 03 | deviation | docs/api-contract.md |  | Review exposed direct-only create row; contract now names both implemented diagnostic profiles. | fixed |  | 2026-11-10T05:04:31.169Z | 2026-11-10T05:05:26.851Z |
| 5 | 03 | deviation | tests/interaction_record.py |  | Final review exposed private fragments in raw excerpts; reports now omit raw child text and reject whole path-bearing structured strings. | fixed |  | 2026-11-10T05:13:49.772Z | 2026-11-10T05:14:10.234Z |
| 6 | 03 | deviation | tests/interaction_record.py |  | Final review exposed evidence loss after a late host exception; owned incremental reports now preserve observed runs and controls. | fixed |  | 2026-11-10T05:13:49.858Z | 2026-11-10T05:14:10.329Z |
| 7 | 04 | deviation | include/virtuasaturn/core.h |  | Clarified media_read output-size and destination disjoint storage precondition; resolved in header/docs. | fixed |  | 2026-11-10T06:15:21.368Z | 2026-11-10T06:15:38.298Z |
| 8 | 07 | deviation | tests/vdp2_frame_contract.c |  | Resolved: use existing JSR instead of extending JMP to observe device fetch refusal. | fixed |  | 2026-11-10T20:37:39.997Z | 2026-11-10T20:38:06.402Z |
| 9 | 08 | deviation | .planning/milestones/v1.1-phases/08-guest-visible-smpc-pad/08-01-SUMMARY.md |  | Expansion tasks 2 and 3 have final passed coverage; separate pre-implementation RED records were not retained. | open |  | 2026-11-10T21:19:36.435Z |  |
| 10 | 09 | deviation | src/host/macos/appkit_host.m |  | Closed during native policy verification: avoid side effects in AppKit MIN macro operands to prevent uneven-budget underflow. | fixed |  | 2026-11-10T22:30:01.851Z | 2026-11-10T22:31:01.916Z |
| 11 | 09 | deviation | tests/appkit_host_runner.py |  | Resolved: repeated AppKit process startup exhausted wrapper deadline; group compatible native failures without removing checks. | fixed |  | 2026-11-10T22:31:17.073Z | 2026-11-10T22:31:26.004Z |
| 12 | 11 | deviation | .planning/STATE.md |  | Resolved pre-execution STATE plan position parsing by adding numeric plan position before SDK advancement | fixed |  | 2026-11-11T02:03:57.319Z | 2026-11-11T02:04:34.564Z |
| 13 | 15 | stub | src/scsp.c |  | Planned Phase-15 idle-only render seam: scsp_push_idle emits [0,0] frames and scsp_busy returns 0 until Phase 16 slot playback replaces them | open |  | 2026-11-23T23:28:04.950Z |  |
| 14 | 22 | deviation | tests/original_graphics_game_runner.py |  | Full headless sanitizer CTest exceeded the existing 10-second child bound under parallel load; its isolated headless rerun passed. | open |  | 2026-12-05T18:32:23.724Z |  |
| 15 | 46 | stub | docs/release-notes-v0.1.0.md |  | TARBALL_SHA256 placeholder, substituted by scripts/release.sh in Plan 46-03 | open |  | 2026-12-11T12:20:31.374Z |  |
| 16 | 46 | stub | release/CHECKLIST.md |  | Owner Deck check result pending, resolved by the Plan 46-04 owner gate | open |  | 2026-12-11T12:20:31.455Z |  |

````json
[
  {
    "id": 1,
    "kind": "deviation",
    "phase": "03",
    "file": "tests/execution_contract.c",
    "line": null,
    "description": "Extended the existing positional result initializer for appended shared-profile accounting fields; resolved and verified in the tracer commit.",
    "status": "fixed",
    "reason": "",
    "recorded_at": "2026-11-10T04:45:46.041Z",
    "resolved_at": "2026-11-10T04:46:34.682Z",
    "milestone": "v1.0"
  },
  {
    "id": 2,
    "kind": "deviation",
    "phase": "03",
    "file": "tests/fixtures/shared-interaction/encode.py",
    "line": null,
    "description": "Review exposed source/output alias truncation; alias refusals and atomic distinct-output replacement now preserve source.",
    "status": "fixed",
    "reason": "",
    "recorded_at": "2026-11-10T05:04:30.963Z",
    "resolved_at": "2026-11-10T05:05:26.669Z",
    "milestone": "v1.0"
  },
  {
    "id": 3,
    "kind": "deviation",
    "phase": "03",
    "file": "src/headless.c",
    "line": null,
    "description": "Review exposed matching preloaded words marked pass during a guest fault; one complete-success predicate now controls JSON pass and exit.",
    "status": "fixed",
    "reason": "",
    "recorded_at": "2026-11-10T05:04:31.065Z",
    "resolved_at": "2026-11-10T05:05:26.762Z",
    "milestone": "v1.0"
  },
  {
    "id": 4,
    "kind": "deviation",
    "phase": "03",
    "file": "docs/api-contract.md",
    "line": null,
    "description": "Review exposed direct-only create row; contract now names both implemented diagnostic profiles.",
    "status": "fixed",
    "reason": "",
    "recorded_at": "2026-11-10T05:04:31.169Z",
    "resolved_at": "2026-11-10T05:05:26.851Z",
    "milestone": "v1.0"
  },
  {
    "id": 5,
    "kind": "deviation",
    "phase": "03",
    "file": "tests/interaction_record.py",
    "line": null,
    "description": "Final review exposed private fragments in raw excerpts; reports now omit raw child text and reject whole path-bearing structured strings.",
    "status": "fixed",
    "reason": "",
    "recorded_at": "2026-11-10T05:13:49.772Z",
    "resolved_at": "2026-11-10T05:14:10.234Z",
    "milestone": "v1.0"
  },
  {
    "id": 6,
    "kind": "deviation",
    "phase": "03",
    "file": "tests/interaction_record.py",
    "line": null,
    "description": "Final review exposed evidence loss after a late host exception; owned incremental reports now preserve observed runs and controls.",
    "status": "fixed",
    "reason": "",
    "recorded_at": "2026-11-10T05:13:49.858Z",
    "resolved_at": "2026-11-10T05:14:10.329Z",
    "milestone": "v1.0"
  },
  {
    "id": 7,
    "kind": "deviation",
    "phase": "04",
    "file": "include/virtuasaturn/core.h",
    "line": null,
    "description": "Clarified media_read output-size and destination disjoint storage precondition; resolved in header/docs.",
    "status": "fixed",
    "reason": "",
    "recorded_at": "2026-11-10T06:15:21.368Z",
    "resolved_at": "2026-11-10T06:15:38.298Z",
    "milestone": "v1.0"
  },
  {
    "id": 8,
    "kind": "deviation",
    "phase": "07",
    "file": "tests/vdp2_frame_contract.c",
    "line": null,
    "description": "Resolved: use existing JSR instead of extending JMP to observe device fetch refusal.",
    "status": "fixed",
    "reason": "",
    "recorded_at": "2026-11-10T20:37:39.997Z",
    "resolved_at": "2026-11-10T20:38:06.402Z",
    "milestone": "v1.1"
  },
  {
    "id": 9,
    "kind": "deviation",
    "phase": "08",
    "file": ".planning/milestones/v1.1-phases/08-guest-visible-smpc-pad/08-01-SUMMARY.md",
    "line": null,
    "description": "Expansion tasks 2 and 3 have final passed coverage; separate pre-implementation RED records were not retained.",
    "status": "open",
    "reason": "",
    "recorded_at": "2026-11-10T21:19:36.435Z",
    "resolved_at": null,
    "milestone": "v1.1"
  },
  {
    "id": 10,
    "kind": "deviation",
    "phase": "09",
    "file": "src/host/macos/appkit_host.m",
    "line": null,
    "description": "Closed during native policy verification: avoid side effects in AppKit MIN macro operands to prevent uneven-budget underflow.",
    "status": "fixed",
    "reason": "",
    "recorded_at": "2026-11-10T22:30:01.851Z",
    "resolved_at": "2026-11-10T22:31:01.916Z",
    "milestone": "v1.1"
  },
  {
    "id": 11,
    "kind": "deviation",
    "phase": "09",
    "file": "tests/appkit_host_runner.py",
    "line": null,
    "description": "Resolved: repeated AppKit process startup exhausted wrapper deadline; group compatible native failures without removing checks.",
    "status": "fixed",
    "reason": "",
    "recorded_at": "2026-11-10T22:31:17.073Z",
    "resolved_at": "2026-11-10T22:31:26.004Z",
    "milestone": "v1.1"
  },
  {
    "id": 12,
    "kind": "deviation",
    "phase": "11",
    "file": ".planning/STATE.md",
    "line": null,
    "description": "Resolved pre-execution STATE plan position parsing by adding numeric plan position before SDK advancement",
    "status": "fixed",
    "reason": "",
    "recorded_at": "2026-11-11T02:03:57.319Z",
    "resolved_at": "2026-11-11T02:04:34.564Z",
    "milestone": "v1.2"
  },
  {
    "id": 13,
    "kind": "stub",
    "phase": "15",
    "file": "src/scsp.c",
    "line": null,
    "description": "Planned Phase-15 idle-only render seam: scsp_push_idle emits [0,0] frames and scsp_busy returns 0 until Phase 16 slot playback replaces them",
    "status": "open",
    "reason": "",
    "recorded_at": "2026-11-23T23:28:04.950Z",
    "resolved_at": null,
    "milestone": "v1.3"
  },
  {
    "id": 14,
    "kind": "deviation",
    "phase": "22",
    "file": "tests/original_graphics_game_runner.py",
    "line": null,
    "description": "Full headless sanitizer CTest exceeded the existing 10-second child bound under parallel load; its isolated headless rerun passed.",
    "status": "open",
    "reason": "",
    "recorded_at": "2026-12-05T18:32:23.724Z",
    "resolved_at": null,
    "milestone": "v1.4"
  },
  {
    "id": 15,
    "kind": "stub",
    "phase": "46",
    "file": "docs/release-notes-v0.1.0.md",
    "line": null,
    "description": "TARBALL_SHA256 placeholder, substituted by scripts/release.sh in Plan 46-03",
    "status": "open",
    "reason": "",
    "recorded_at": "2026-12-11T12:20:31.374Z",
    "resolved_at": null,
    "milestone": "v1.9"
  },
  {
    "id": 16,
    "kind": "stub",
    "phase": "46",
    "file": "release/CHECKLIST.md",
    "line": null,
    "description": "Owner Deck check result pending, resolved by the Plan 46-04 owner gate",
    "status": "open",
    "reason": "",
    "recorded_at": "2026-12-11T12:20:31.455Z",
    "resolved_at": null,
    "milestone": "v1.9"
  }
]
````
