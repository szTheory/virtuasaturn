---
phase: 19-safe-verification-floor
plan: 07
subsystem: audits-and-phase-end-qualification
status: complete
tags: [security-audit, phase-end-headless, vdp2-recheck, qualification-delta, ver-06, ver-07]
requires:
  - phase: 19-06
    provides: no-native installed route, final launch and selection code (addc747)
provides:
  - "four independent SECURITY.md records for Phases 15-18 (19, 28, 28 and 36 register rows, all closed, threats_open 0), written by the orchestrator in df8daaa"
  - "docs/qualification.md section 'Phase 19 safe verification floor delta' with 'VDP2 cycle-pattern recheck' and 'Headless verification floor'"
  - "the wrong Phase 7 current-claim sentence replaced in place, quoted once in the dated delta"
  - "docs/api-contract.md 'Phase 19 recheck' note linking the recheck"
affects: [phase-19-verify, 20]
tech-stack:
  added: []
  patterns: [independent auditor per phase, record check by script, phase-end runs once each on final code]
key-files:
  created: []
  modified:
    - docs/qualification.md
    - docs/api-contract.md
key-decisions:
  - "19-07: the four records were accepted unchanged; no status or severity was edited to pass the gate and no auditor finding was rewritten"
  - "19-07: the corrected Phase 7 statement says manual review does not support the chosen tuple for this format; only that one sentence (two lines) was replaced"
requirements-completed: [VER-06, VER-07]
duration: "about 25 min for the continuation (Task 1 was resolved earlier by the orchestrator)"
completed: 2026-12-01
actuals:
  tokens: 9000
  tasks: 3
  commits: 1
commits: 1
plan_head_before: df8daaa7e288b51c630b63bdc93678f8438cef46
plan_head_after: a39319fb248b974b9e23b7151d5854a7387476c0
---

# Phase 19 Plan 07: Audits, phase-end headless evidence and the VDP2 recheck Summary

**Four independent audits of Phases 15-18 verify with no open high threat; both headless modes pass once each on the final code (21.54 s and 53.18 s); the VDP2 recheck is recorded with its limits, and the one wrong current-claim sentence in docs/qualification.md is corrected in place.**

## Tasks

| Task | Name | Commit | Files |
| ---- | ---- | ------ | ----- |
| 1 | Independent security audits of Phases 15-18 (checkpoint:decision) | df8daaa (records, by the orchestrator; option `audits-recorded`, audited commit c25f87d) | 15-SECURITY.md, 16-SECURITY.md, 17-SECURITY.md, 18-SECURITY.md |
| 2 | Check the four records, fix open high threats | none (no defect, no open high threat, nothing to change) | none |
| 3 | Phase-end headless runs, VDP2 recheck and closing qualification delta | a39319f | docs/qualification.md, docs/api-contract.md |

## Task 2 results

- The plan's record check printed OK: 19, 28, 28 and 36 unique plan IDs all present as register rows, every row has seven columns, a valid severity and status closed or open, no plan-rated high or critical row is open, and every record has exactly one `threats_open: 0`.
- Extra checks of mine: per ID, no record severity is below the highest plan rating; rows are in ascending ID order with no duplicates; every record names `gsd-security-auditor` and the audited commit c25f87d; no private path (`/Users/`, `/home/`, `/private/`) and no personal name appears.
- Only the four SECURITY.md files changed under `.planning/milestones/v1.3-phases` since 7c80d5c.
- Citation sampling, one high threat per phase, each confirmed in source: T-15-02 (src/core.c:783-785 clamp before the multiply), T-16-02 (src/scsp.c:38-44 range and parity validators, :131-138 KYONEX validation pass), T-17-03 (tests/original_audio_game_consumer.c:513 directory open with O_RDONLY, O_DIRECTORY, O_NOFOLLOW; :170 and :172 openat with O_NOFOLLOW, S_ISREG, ftruncate) and T-18-03 (src/host/macos/audio_sink.h:174 and :216 scratch refusal with VS_LIMIT_EXCEEDED). Also read: T-18-08's scripts/check.py:195 and the ORACLE_IMPORTS module list of the Phase 15 oracle (tests/fixtures/audio-diagnostic/oracle.py:18-22). The sampled auditor wording for the citations is accurate; the records name the consumer by its role, and the file is tests/original_audio_game_consumer.c.

## Task 3 observations

- Precondition: `git diff addc747 -- scripts tests CMakeLists.txt src include` was empty, so no launch or selection change since the approved commit. The no-native installed commands were not rerun; the 19-06 observations are cited (plain 5.463 s, sanitize 15.539 s, not registered in CTest).
- `./scripts/check.sh --headless`: pass, 35 tests, 7 native names not run, canonical false, 21.54 s total, ctest stage 19.35 s, load 24.33 then 23.70 on 18 CPUs, CTest parallel level 1.
- `./scripts/check.sh --headless --sanitize`: pass, 35 tests, same 7 not run, canonical false, 53.18 s total, ctest stage 51.10 s, load 25.65 then 25.18, parallel level 1.
- The phase-end record check (status pass, canonical false, test names equal to the HEADLESS set, at least 35 tests) passed for both records.
- The diff gate passed: the removed lines of docs/qualification.md are exactly the old two-line sentence, it appears once, after the delta heading, no other live document makes the claim, docs/api-contract.md only gains lines, and src, include, tests/fixtures and `.planning/milestones` are unchanged against the base df8daaa.
- Headroom measured with the read-only `--inventory-only` form: copied payload 215,271 of 262,144 bytes (46,873 free), builder 51,459 of 65,536 bytes (14,077 free).
- The document's `Phase 7` sentence sat at lines 306-307 rather than 302-303 (earlier plans' text moved it); the same sentence was replaced.

## Deviations from Plan

None - plan executed as written. Notes: Task 2 needed no fix; the pointer to lines 302-303 was stale and the sentence was found by its text. The carried plan-check warnings in 19-CONTEXT.md concern plans 19-02 and 19-03, so none applied to this plan's files.

## Unobserved (stated limits, D-21)

- Behavior and timing margins under real host load: no real load was generated. Both runs happened to start with host load above the CPU count and selected the serial argv, but that is incidental and two samples; the margin under heavier or varying load is unmeasured.
- Every native and AppKit path, including the `VS_ENABLE_NATIVE_TESTS` registration with AppKit ON and the tightened host-record checks; the installed validators (including installed_copy_contract's native-only controls); Linux and LeakSanitizer; canonical evidence, still bound to the v1.3 sources.
- Hardware behavior for the VDP2 tuple and for the unused bank B timing; manual pages beyond those listed in the recheck.
- The four audits rest on retained records for native, focus and process-hygiene rows; none of those paths was re-observed.
- Each headless mode ran once; run-to-run variance is unknown.

## Next

Phase 19's own security audit (19-SECURITY.md from an independent gsd-security-auditor with every T-19 ID, no open high threat and `threats_open: 0`) and the verifier's phase-gate command are the orchestrator's verify-time steps. This plan does not claim them, and Phase 19 is not verified until they pass.

## Known Stubs

None.

## Threat Flags

None. T-19-22 to T-19-25 are mitigated as written: independent auditors with file:line evidence and citation sampling, a read-only brief with an archived-file diff gate, a threats_open gate with no open high threat, and records with repository-relative paths only. T-19-18: the recheck cites references and register values only and states read and unread limits. T-19-28 is for the orchestrator's verify-time step. T-19-SC: no package-manager install ran.

## Self-Check: PASSED

- docs/qualification.md, docs/api-contract.md and the four SECURITY.md records exist.
- Commits df8daaa and a39319f are ancestors of HEAD.
