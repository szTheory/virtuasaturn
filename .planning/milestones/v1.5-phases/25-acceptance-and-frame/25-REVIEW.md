---
phase: 25-acceptance-and-frame
reviewed: 2026-12-09T08:45:40Z
depth: standard
files_reviewed: 6
files_reviewed_list:
  - src/scu.c
  - src/scu.h
  - src/core.c
  - tests/scu_raster_contract.c
  - docs/api-contract.md
  - docs/qualification.md
findings:
  critical: 0
  warning: 1
  info: 2
  total: 3
  necessity: 1
status: issues_found
---

# Phase 25: Code Review Report

**Reviewed:** 2026-12-09T08:45:40Z
**Depth:** standard
**Files Reviewed:** 6
**Status:** issues_found

## Summary

I reviewed the Phase 25 acceptance/frame implementation end to end against the
stated contract: `vs_scu_select_source` (highest-level pending unmasked source
above SR I3-I0), `deliver_profile6_interrupt` (entry then `vs_scu_accept` only
on `VS_SH2_INTERRUPT_ENTERED`), the tick-loop CPU-step skip, and the new
white-box contract cases. I also traced the reused primitives
(`vs_sh2_enter_interrupt`, `sh2_enter_exception`, `vs_core_exception_frame`,
RTE, `vs_core_interrupt_request_eligible`) and the profile-1..5 gating.

The production logic is consistent with the documented model:

- Selection order (`i = 0..3`, level `15 - i`, vector `0x40 + i`) returns the
  highest level first; the pending/unmasked/level gate matches the docs.
- Acceptance is called once per consumed tick after `vs_scu_tick` and before
  the CPU step; the accepted or entry-faulted tick skips the CPU step and the
  instruction counters, while `diagnostic_ticks`/`consumed_ticks` still advance
  (`src/core.c:1834-1862`).
- The frame layout, `I = level`, `VBR + 4n`, no delay slot, and RTE resume are
  produced by the existing frame/RTE primitives, which the new tests pin.
- Inhibit/slot behavior is honored because every profile-6 delayed branch
  (including RTE) sets `interrupt_inhibit_next` via `sh2_latch_delayed_branch`,
  and the eight LDC/STC/LDS/STS families plus not-taken BT/S/BF/S set it at
  end of step (`src/sh2.c:401-408, 1277-1278`).
- Profiles 1-5 are behaviorally unchanged: the only loop change is
  `if (!accepted_tick && fault == NONE)` around the CPU step, and
  `accepted_tick` is always 0 for non-profile-6 (the loop is only entered with
  `fault == NONE` and breaks on the first fault), so the added guard is a no-op
  for them. No bound, CMake, or `check.py` change was made; the new cases live
  inside the existing `scu_raster_contract` CTest, so the headless count stays
  44.

The defects found are documentation-consistency issues (one present-tense claim
is now false and a required Wave-0 doc edit was missed) plus two minor
maintainability notes. No BLOCKER-level correctness or security defect was
proven.

## Warnings

### WR-01: Phase 24 "Unobserved" block still declares Phase 25 behavior unobserved and calls the seam test-only

**File:** `docs/qualification.md:1803-1817`
**Issue:** The Phase 24 delta's `### Unobserved` block still says, in present
tense, that "production guest interrupt acceptance, vector selection, stacked
exception frames, inhibit/slot delivery rules, RTE resume and SLEEP wake
(Phases 25-26)" remain unobserved (lines 1808-1809), and closes with "The seam
remains test-injected" (lines 1816-1817). After this phase, the first five are
implemented and observed through the production tick loop, and
`vs_sh2_enter_interrupt` is called by `deliver_profile6_interrupt`
(`src/core.c:1765`), so the seam is no longer test-only. These are now-false
present-tense claims. This is also a missed Wave-0 item: `25-VALIDATION.md:56`
explicitly requires updating "the Phase 24 'Unobserved' bullet and the closing
seam sentence". Plan 25-03 narrowed only the earlier (Phase 23) Unobserved
block at `docs/qualification.md:1702-1710`; the Phase 24 block was left stale.
The Phase 25 delta immediately below (`docs/qualification.md:1819-1877`)
contradicts it.
**Fix:** Narrow the bullet to the still-unobserved item and reword the seam
sentence, for example:
```markdown
- guest SLEEP wake and installed qualification (Phases 26-27);
...
The public `interrupts_available` 1 is a capability statement for the modeled
synthetic sources; it is not evidence of hardware interrupt behavior. The
direct entry seam is still exercised by tests, and the production tick loop now
calls it for pending profile-6 sources.
```

## Info

### IN-01: Already-defended-elsewhere — waiting-CPU early return in `deliver_profile6_interrupt`

**File:** `src/core.c:1762`
**Category:** necessity
**Issue:** The `if (instance->cpus[0].waiting_for_interrupt != 0U) return 0;`
guard duplicates a check already performed by `vs_sh2_enter_interrupt`, which
returns `VS_SH2_INTERRUPT_REFUSED` when `cpu->waiting_for_interrupt != 0U`
(`src/sh2.c:445-448`). With the guard removed, `vs_scu_select_source` would
still be consulted, `vs_sh2_enter_interrupt` would refuse a waiting CPU, and
`deliver_profile6_interrupt` would return 0 exactly as today; the waiting CPU is
also skipped by the CPU-step loop. The guarded state (a waiting CPU accepting)
therefore cannot occur. Keeping the line is a reasonable Phase-26 boundary
marker, so removal is optional — this is surfaced as a redundancy, not a
required fix.
**Fix:** Either keep it as intentional documentation (optionally note it
mirrors `vs_sh2_enter_interrupt`'s refusal) or drop it and let the entry
primitive own the wait gate.

### IN-02: Stale/ambiguous comment on `vs_scu_accept`

**File:** `src/scu.h:58`
**Issue:** The comment "Clears only the taken source bit and counts it;
production acceptance is Phase 25" was written before the production caller
existed. Now that Phase 25 wires `vs_scu_accept` into the tick loop, the phrase
"production acceptance is Phase 25" reads as a future-work note rather than a
description of the current caller, which can mislead a reader into thinking the
function is still seam-only.
**Fix:** Reword to state the current wiring, e.g. "Clears only the taken source
bit and counts it; `deliver_profile6_interrupt` calls this on a successful entry
(Phase 25)."

---

_Reviewed: 2026-12-09T08:45:40Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
