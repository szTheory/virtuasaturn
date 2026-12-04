---
phase: 20
plan: 08
status: complete
completed: "2026-12-04"
---

# Plan 20-08 — First runs, budget decision, and security audit

## Outcome

Recorded the first gated runs and D-13 kernel failures, completed the measured
go/no-go, and closed the review findings with independent code and security
follow-ups. The final source at `edc86ac` retains a **GO** against unchanged
time and size limits. There were no launch, registration, CTest selection,
timeout, or native-test changes.

## Final source recheck

- `scripts/check.sh --headless`: pass, 40/40 tests, no failures or skips;
  8.465 s total and 5.049 s in CTest.
- `scripts/check.sh --headless --sanitize`: pass, 40/40 tests, no failures or
  skips; 20.611 s total and 16.662 s in CTest.
- Both records are non-canonical and list the same seven native or installed
  checks as not run. AppKit and native tests remained OFF; CTest excluded all
  fixture setup.
- QUAL-01 matched all five guest records at `edc86ac` against the unchanged
  baseline. The machine-readable comparison is
  [20-QUAL01-RECHECK.json](20-QUAL01-RECHECK.json).
- The final five sanitized CPU checks total 6.544 s, or 7.577 s with the
  wrapped direct-load contract. The unchanged canonical projection is 50.957 s
  against the 58 s limit.
- The independent security follow-up found zero open threats across all 32
  rows. T-20-27 remains closed after the approved handoff deletion and
  checkpoint redaction; see [20-SECURITY.md](20-SECURITY.md).

## Review fixes and bounded failure

The code review found two warnings. `de73f02` made the first-failure reader
validate the recorded profile classification against the pinned baseline.
`8fa9f4b` removed implementation-defined signed conversion from the decoder.
The first portable decoder form narrowly exceeded the graphics runner's
internal 10-second child deadline (10.14 s); a pre-fix comparison passed in
9.92 s. `edc86ac` replaced it with branchless bounded subtraction, without
changing any timeout. The final full sanitizer gate passed, including the
graphics contract. The independent review is clean at
[`20-REVIEW.md`](20-REVIEW.md), and the completed fix record is
[`20-REVIEW-FIX.md`](20-REVIEW-FIX.md).

## Initial gate evidence

The initial final-source check at `7ef8ba1` also passed both 40-test headless
gates (plain 5.401 s, sanitized 13.584 s). The later commits changed only
classification-record validation and SH-2 sign extension; they did not change
test selection or launch behavior. The final recheck above supersedes those
records for the current source. The original GO calculation was 48.447 s; the
updated projection remains below the same 58 s limit.

## Records

- [First-failure and launch evidence](20-LAUNCH-CHECK.md)
- [Kernel first-failure record](20-FIRST-FAILING-RUNS.json)
- [Security audit](20-SECURITY.md)
- [Final qualification recheck](../../../docs/qualification.md#final-post-review-source-recheck-2026-12-04)

## Limits

The installed-consumer timings are historical and were not repeated. Headless
records are non-canonical. No speed claim is made; native behavior, canonical
sanitizer timing, Saturn hardware behavior, and performance under other host
loads remain unobserved. The comparison kernels' first failures are headless
observations. CPU-02 is established at decoder level against pinned `objdump`
for all 65,536 words; execution through the decoder remains gated to the 23
existing forms.

**launch or selection change: no**
