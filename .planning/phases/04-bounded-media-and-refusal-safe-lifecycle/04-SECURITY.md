---
phase: "04"
slug: bounded-media-and-refusal-safe-lifecycle
status: verified
threats_open: 0
asvs_level: 1
register_authored_at_plan_time: true
created: 2026-11-10
---
# Phase4 Security Verification

Trust boundaries: host metadata/ranges into copied native state; host reply bytes into pending/ready storage; lifecycle invalidation; refused persistence into caller storage. Valid live serialized C handles/storage remain caller preconditions, not a sandbox or new risk acceptance.

| Threat | Severity | Current mitigation observed in source/tests | Disposition | Status |
|---|---|---|---|---|
| T-04-01 | high | Full copied descriptor/range/count/order/overflow preflight;48 active-peer public refusal cases and repaired later-track precedence | mitigate | closed |
| T-04-02 | high | Exact ticket field/size match,8192byte owned buffer,caller response mutation and all-or-nothing read/suffix checks; valid calls require disjoint payload/out_size storage | mitigate | closed |
| T-04-03 | medium | Initialized copied info/inactive entries,read only ready length,suffix guards andASan/UBSan | mitigate | closed |
| T-04-04 | medium | Fixed4track/4sector caps,constant bounded loops,nonrewinding checked counters;exact limit/exhaustion private coverage | mitigate | closed |
| T-04-05 | high | Separate execution/work/mount lifetimes,resetloadretainmount/countersclearwork,same-IDgenerationchange,failedreplacementretainsready+pending+guest/input/SCUcontinuation | mitigate | closed |
| T-04-06 | medium | Allfourbackup/snapshotfunctionsvalidatepointers thenunsupportedwithoutcontentread/output/statewrite;both-profileSIZE_MAX/null/sentinel/peer cases | mitigate | closed |
| T-04-SC | high | No packages,format parser,external binary orcopiedimplementation;originalauthoredsectors and existingC17/libctoolchain | mitigate | closed |

No accepted risks. All seven authored-register mitigations are present, fresh native/sanitizer checks pass and independent final code review is clean. Installed secure-phase authored-register/all-closed/ASVS1 short-circuit applies; no deeper isolation, hardware/CD, durable-storage, rights or publication qualification is implied. Tickets correlate deterministic instance-local work and authenticate neither content nor caller. The documented media_read disjoint-output precondition defines supported calls; no general pointer authenticity/overlap detection claim is made.
