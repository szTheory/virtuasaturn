---
schema_version: 1
open_count: 0
waived_count: 0
fixed_count: 1
total_count: 1
last_updated: 2026-11-10T04:46:34.682Z
---

# Broken Windows Ledger

> Cross-phase defect register. With `workflow.windows_enforce` enabled, `/gsd-ship` blocks while `open_count > 0`.
> Waive with `gsd-tools windows waive <id> "<reason>"` (reason required).
> Mark fixed with `gsd-tools windows fixed <id>`.

| id | phase | kind | file | line | description | status | reason | recorded_at | resolved_at |
|----|-------|------|------|------|-------------|--------|--------|-------------|-------------|
| 1 | 03 | deviation | tests/execution_contract.c |  | Extended the existing positional result initializer for appended shared-profile accounting fields; resolved and verified in the tracer commit. | fixed |  | 2026-11-10T04:45:46.041Z | 2026-11-10T04:46:34.682Z |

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
  }
]
````
