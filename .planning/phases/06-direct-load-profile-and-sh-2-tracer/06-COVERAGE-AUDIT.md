# Phase 6 Coverage Audit

**Result:** Partial — 3/4 requirements have behavioral coverage; LOAD-01 has one observable initialization gap.
**Scope:** Frozen HEAD `d89e4c8`; read-only audit. No tests were rerun.

## Requirement Map

| Requirement | Behavioral evidence | Status |
|---|---|---|
| PROF-03 | `profile_contract`, `output_capabilities`, `direct_load_contract`: named subset/uncertainties, unsupported boot/media/peripheral and unavailable A/V metadata; legacy profile contracts remain covered. | FILLED |
| LOAD-01 | `direct_load_contract`, `direct_load_assembled`: copy, range/entry/size refusals, exact-cap boundaries, aliases, reset/reload, refusal preservation and instance isolation. | PARTIAL |
| CORE-05 | `direct_load_contract`, `direct_load_assembled`, `execution_overflow`, `headless_tracer_record`: literal and assembled instruction results, typed faults/slots, 14 words, 94 dispatches and split execution. | FILLED |
| CORE-06 | `direct_load_contract`, `execution_overflow`, `headless_tracer_record`: 0/1/4096/4097 work, exact totals, chunking, overflow preflight, sticky stops and failure-sensitive process controls. | FILLED |

### LOAD-01 gap

The API contract specifies that successful load clears all RAM and initializes
R0–R14/PR/T to zero and R15 to `0x06100000`. The tests do not observe these
postconditions through guest execution. The fixture overwrites registers before
using them, does not use R15, and the test's successful second load after guest
stores does not assert that old result words were cleared. Add a public-path
guest probe that dirties state, reloads, then checks representative documented
initial register/stack values and prior RAM through guest stores and public reads.

## Recorded Evidence

`build/native/check-evidence.json` and `build/sanitize/check-evidence.json` both
report all 16 required CTests run, with no failures or skips (9.113 s and
15.733 s). Their recorded source/test identities match the audited tree; the
scope HEAD matches current HEAD. The CTest XML digests match each report. Full
`LastTest.log` output confirms `headless_tracer_record` passed in both modes:
chunks 1/8/94, 14 expected words, 94 dispatches, wrong-result/fault/budget and
process-failure controls classified as expected, and 21 valid recoveries.
Native and sanitizer fixture images are both 296 bytes with SHA-256
`80482798a2680b99d02015267fb699be1138410a5f67f0ea7de148922a61b37c`; build
evidence shows repeat builds matched.

Manual review found the project-authored assembly, literal manifest, listing,
and linker map agree on the selected instruction/result trace and image/result/
stack ranges. The official Renesas manual confirms the documented signed
CMP/GE operand order. This checks source attribution and software expectations;
it is not machine-proven hardware behavior. The cited Sega SCU source carries
an explicit confidentiality restriction; repository records correctly leave
rights and redistribution unresolved and reproduce no manual excerpt. This
audit does not clear that stop. No hardware or user UAT is needed for the
observable software checks in this phase.

## Recommended Validation Map State

Mark 06-01 task 2 and 06-03 tasks 1–2 green; mark 06-01 task 1 and 06-02 task
1 warning until the LOAD-01 initialization probe passes. Keep
`nyquist_compliant: false` until then. Record the manual/provenance review as
manual evidence with rights unresolved; do not represent rights or hardware
qualification as automated or complete.

## Gap closure — orchestrator, 2026-11-10

The independent audit above is retained as observed. The added public-path `check_successful_load_clears_guest_state` first dirties all general registers/PR/T and RAM, reloads, stores R0–R14 through the initialized stack, observes R15, verifies cleared T and PR through branch/return behavior, checks prior RAM is zero and fresh counters/terminal/entry behavior. Current native and sanitizer canonical checks both pass all 16 required tests without skips. LOAD-01 is now FILLED; all four phase requirements have behavioral coverage. This adds software evidence only.
