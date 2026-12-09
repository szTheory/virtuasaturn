---
phase: 23-proof-and-qualification
reviewed: 2026-12-09T01:38:20Z
scope: pre-execution launch-path review for Plan 23-03's profile-6 installed consumer
files_reviewed: 3
files_reviewed_list:
  - tests/installed/consumer.c
  - tests/installed_consumer.py
  - tests/qualification_evidence_contract.py
findings:
  critical: 0
  warning: 0
  info: 0
  total: 0
residuals_accepted: 2
status: clean
verdict: PASS / GO
reviewer: independent codex review lane (gsd_run review-lane dispatch-step, depth standard)
---

# Phase 23 Plan 23-03: Pre-execution launch review

## Summary

The changed launch path is the new exact `--profile6-state` mode of the copied
`installed-consumer`, launched only on the `--no-native` route by
`tests/installed_consumer.py`. It was reviewed independently through the GSD
codex review lane against base commit `4c7ac79` over sixteen review rounds.
Every round was read-only: no child, install, configure, CTest test or native
process was started, and no file was modified by the reviewer.

The first round found one High (the consumer record omitted `schema_version`)
and three Medium/Low issues; all were fixed. Later rounds found further
provenance and test-strength issues, all of which were fixed. The final round
returned no launch-blocking finding: one Medium about concurrent runs against
one build directory, which the phase's serial-execution rule excludes, and one
Low requesting a mocked-`main` route test beyond this plan's specified
validator coverage. Both are recorded as accepted residuals below.

**Verdict: PASS / GO** for one serial headless installed run of the exact
command in the plan:

```sh
python3 -B tests/installed_consumer.py --build-dir build/headless \
  --consumer-source tests/installed \
  --fixture build/headless/fixtures/vdp2-frame/program.bin \
  --original-image build/headless/fixtures/original-game/program.bin \
  --original-manifest tests/fixtures/original-game/manifest.json --no-native
```

No `--profile6-state` launch occurred before this review was written.

## Launch path

- The consumer accepts the new mode only when `argc==2` and `argv[1]` is exactly
  `--profile6-state`; otherwise it keeps every existing fixture/CLI outcome.
  The mode runs an original `MOV/BRA/slot/SLEEP` guest, reads the pending PC,
  R0, R1 and branch target through the installed public `vs_cpu_state` API,
  and prints one newline-terminated JSON record.
- The harness runs it only inside `if args.no_native:` and only after
  relocation, configure, build, compile/link closure and package-path checks.
  The launched argv is `command[:-1] + ["--profile6-state"]`, so the copied
  `installed-consumer` receives exactly one argument.
- `run()` keeps the shared zero-exit requirement; stderr must be empty and
  stdout must be exactly one newline-terminated record.
- The relocated header and archive are hashed from the configured
  `package-inputs.txt` before and after the build, compared with the source
  header and build archive, and re-read (with the retained executable) at
  publication. The record is staged and published only after the source,
  copy and artifact identities pass and the overall 40 s deadline holds.
- The record is validated against an independently authored expected tuple
  with exact types, so a missing field, wrong target, cleared-flag error,
  boolean in an integer field or float tick count is rejected.

## Selection and isolation findings

- No copied source or CTest registration was added. The live headless JSON
  registry contains no `--profile6-state` command and no new test.
- `build/headless/CMakeCache.txt` has exactly
  `VS_ENABLE_APPKIT:BOOL=OFF` and `VS_ENABLE_NATIVE_TESTS:BOOL=OFF`.
- The copied payload measures 219,609 B against the unchanged 262,144 B
  aggregate cap (42,535 B headroom); `consumer.c` is 26,814 B against the
  unchanged 65,536 B per-file cap.
- The 40 s installed overall limit, per-child deadlines, moved-prefix and
  missing-installed-header controls, stale record clearing and the no-native
  gating order are unchanged.
- `qualification_evidence_contract` remains the existing fixture-free test
  with a 10 s timeout; the new cases are synthetic and launch nothing.

## Verified source identity

| File | SHA-256 |
| --- | --- |
| `tests/installed/consumer.c` | `2b6b9bdea774209484c0414433b2caa04e6f56d83cd7f4019d97fe9033197dc8` |
| `tests/installed_consumer.py` | `0cfd506f315b5d39bb17e9e991bce04d14dca1d5d9bed374ec19adc6d066f9ba` |
| `tests/qualification_evidence_contract.py` | `ce773c622aea46b368af419315ae08681e7289317fc9f8abfae1a1f9ad063b10` |
| `tests/installed/CMakeLists.txt` (unchanged) | `dfcc46242f2e224d772dd111a691a95bcccd73dd2beb410ad5310348f805eb02` |

## Accepted residuals

1. **Concurrent runs against one build directory.** Two simultaneous headless
   invocations could replace the shared `installed-headless-artifacts` between
   the final digest check and report publication. This phase runs installed
   and build-tree work serially (23-VALIDATION, "Shared build-tree selections,
   installations and throughput measurements run serially"), and CTest
   serializes `installed_consumer` and `qualification_evidence_contract` with
   `RESOURCE_LOCK=vs_build_tree`. A concurrent manual invocation is outside
   that rule; no per-run artifact namespace was added because it would change
   the established evidence paths.
2. **No mocked-`main` route test.** The route contract is pinned by AST
   ancestry (one probe call in a `no_native` body, exact `command[:-1]` plus
   flag, no `success=False`, one guarded report write, staged local assigned
   only under the guard) plus a runtime requirement that a headless pass has a
   `profile6_public` record. A stubbed-`main` test that exercises both routes
   would add more coverage but is beyond this plan's specified synthetic
   validator pattern and the existing offline contract style.

Both residuals are recorded here so the phase-wide audit in 23-05 can revisit
them with the final-source evidence.
