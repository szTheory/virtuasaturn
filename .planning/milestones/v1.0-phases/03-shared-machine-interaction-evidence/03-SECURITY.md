---
phase: "03"
slug: shared-machine-interaction-evidence
status: verified
threats_open: 0
asvs_level: 1
register_authored_at_plan_time: true
created: 2026-11-10
---
# Phase3 Security Verification

Trust boundaries: caller content/schedules to valid serialized core; guest accesses to bounded memory windows; child processes/records to host collector; public evidence to reports. Existing live-pointer preconditions are the supported C interface boundary, not new owner risk acceptance or a sandbox claim.

| Threat | Severity | Mitigation observed in current source/tests | Disposition | Status |
|---|---|---|---|---|
| T-03-01 | high | Copied load/schedule transaction validation before mutation; duplicate/past/capacity/range and continuation/sentinel cases in shared_machine_contract | mitigate | closed |
| T-03-02 | high | Fixed4096 timestamp cap,16 input entries,one4byte transfer,two CPU attempts/timestamp; private overflow and future-wait bounds tests | mitigate | closed |
| T-03-03 | high | Full-window checked memory translation and per-profile fetch/read/store permissions; native fault/boundary and sanitizer cases | mitigate | closed |
| T-03-04 | medium | SCU reads current guest-produced source; source/timestamp and input interventions change guest-stored observations | mitigate | closed |
| T-03-01-SC | high | No package install or copied dependency code; C17/libc plus existing host tools | mitigate | closed |
| T-03-06 | high | Selector collection caps both streams during reads,monotonic deadline,owned process-group kill/reap and descendant/overlimit controls | mitigate | closed |
| T-03-07 | high | Bounded source/manifest/image/runner reads,pinned independent listing/hashes,strict JSON/schema and optimized-host mutation controls | mitigate | closed |
| T-03-08 | high | One classifier sees real processes/records; actual bad guest/crash/timeout/launch/validator/missing/malformed controls; required skip/absence nonpassing | mitigate | closed |
| T-03-09 | medium | Raw child text omitted from report; byte counts/digests and normalized codes retained; conservative structured path rejection with exact public allowlists; eight real privacy controls | mitigate | closed |
| T-03-10 | medium | Three fresh enriched identity/recipe/rights/expectation/schedule records; late validation failure retains previous observations and nonzero harness failure | mitigate | closed |
| T-03-02-SC | high | No new runtime or tooling package/dependency; original fixture/source local authority only | mitigate | closed |

No accepted risks. All eleven authored plan-register mitigations are present, with fresh native/sanitizer/optimized-host checks after all review fixes. The installed secure-phase L1 authored-register/all-closed short-circuit applies; no L2/L3 or hardware qualification is implied. Independent code review found five defects and re-reviewed their committed repairs clean; privacy and partial-evidence controls are now retained. No blocking threat remains.
