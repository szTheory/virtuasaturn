# Phase 35 Deferred Items

Out-of-scope discoveries during Phase 35 execution. Not fixed here.

| Item | Status | Discovered | Owner |
|------|--------|------------|-------|
| `process_brakes_contract` fails `STATE is under 80 lines`: `.planning/STATE.md` is exactly 80 lines at HEAD and the check requires `< 80`. The failure predates Plan 35-01 (STATE.md unmodified by the plan). | resolved 2026-12-10 — STATE trimmed to 79 lines and `process_brakes_contract` passes | 2026-12-10, Plan 35-01 | orchestrator (STATE.md writes) |
