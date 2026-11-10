---
schema_version: 1
open_count: 0
waived_count: 0
fixed_count: 4
total_count: 4
last_updated: 2026-11-10T05:05:26.851Z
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
  }
]
````
