---
phase: 20
plan: 08
status: complete
completed: "2026-12-04"
---

# Plan 20-08 — First runs, budget decision, and security audit

## Outcome

Recorded the first gated runs and D-13 kernel failures, completed the measured
go/no-go, and obtained an independent read-only security audit. The measured
decision is **GO** against unchanged time and size limits. No source, test,
registration, selection, or launch code changed after the reviewed source
commit `7ef8ba1bd279a0dba9ea2141b984fc6b9862e05c`.

## Evidence

- Plain `scripts/check.sh --headless`: pass, 40 tests, no failures, 5.401462 s.
- Sanitized `scripts/check.sh --headless --sanitize`: pass, 40 tests, no
  failures, 13.583952 s.
- Both records list the same seven native and installed tests as not run. The
  headless records are non-canonical and do not establish native or hardware
  behavior.
- The five Phase 20 tests take 4.400 s in the sanitized run. Adding the full
  delay-slot mutation contract gives an incremental 5.067 s and a projected
  canonical sanitizer duration of 48.447 s against the unchanged 58 s limit.
- The seven focused Phase 20 tests passed in 3.91 s. The mutation contract
  removes `BT` from the slot rule and requires the precise `branch_in_slot`
  assertion. The existing first-failure record remains byte-identical and
  profile 6's 65,536-word classification matches profile 4.
- The independent security record covers all 31 threat IDs and the supply-chain
  row. It found no open high-severity threat. One medium privacy finding,
  T-20-27, remains open for a superseded tracked session handoff; see
  [20-SECURITY.md](20-SECURITY.md). The installed GSD resume workflow does not
  allow this session to remove another session's handoff without owner
  disposition.

## Records

- [First-failure and launch evidence](20-LAUNCH-CHECK.md)
- [Kernel first-failure record](20-FIRST-FAILING-RUNS.json)
- [Security audit](20-SECURITY.md)
- [Qualification go/no-go](../../../docs/qualification.md#cpu-seam-and-oracles-phase-20)

## Limits

The installed-consumer timings are historical and were not repeated in this
headless-only final recheck. No speed claim is made. Native behavior, canonical
sanitizer timing, Saturn hardware behavior, and performance under other host
loads remain unobserved. The comparison kernels' first failures are headless
observations. CPU-02 is established at decoder level against the pinned
`objdump` for all 65,536 words; execution through the decoder remains gated to
the 23 existing forms.

**launch or selection change: no**
