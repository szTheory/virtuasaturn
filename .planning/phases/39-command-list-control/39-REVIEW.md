---
phase: 39-command-list-control
reviewed: 2026-12-10T20:27:00Z
depth: standard
files_reviewed: 6
files_reviewed_list:
  - docs/api-contract.md
  - docs/graphics-profile.md
  - include/virtuasaturn/core.h
  - src/core.c
  - src/headless.c
  - tests/command_profile_contract.c
findings:
  critical: 0
  warning: 1
  info: 4
  total: 5
  necessity: 0
status: issues_found
---

# Phase 39: Code Review Report

**Reviewed:** 2026-12-10T20:27:00Z
**Depth:** standard
**Files Reviewed:** 6
**Status:** issues_found

## Summary

Reviewed the Phase 39 profile-9 command-list control diff against the phase plans,
the frozen gate record, and the profile-8 implementation it inherits. No
structural findings block was provided, so this report contains narrative
findings only.

**Focus areas — no defects found:**

- **Out-of-bounds read from an unvalidated link.** Every writer of
  `w->command_address` / `m->vdp1_next_command_address` validates the target at
  decode (`src/core.c:1787-1803`): `CMDLINK*8` must be `0x20`-aligned and
  `<= 0x7FFE0`, and a sequential `+0x20` advance past `0x7FFE0` faults. The
  fetch-site guard (`src/core.c:1760-1765`) re-validates alignment and the
  `0x7FFE0` bound before the unguarded `read_u16_be`, and `0x7FFE0 + 16 words`
  ends exactly at the `0x80000` VRAM size. I traced every assignment to both
  fields and found no path that reaches the read with an invalid base.
- **Decode-time advance consumed.** Jump next/assign store `next` at decode
  (`src/core.c:1804`) and `finish_sprite_pixel` consumes it for profile 9
  (`src/core.c:1640-1641`); skip-next/skip-assign apply it immediately
  (`src/core.c:1805-1808`). The jump-assign, max-target and sequential-overflow
  cases exercise the consumption.
- **Profiles 1-8 preserved.** The `command` gate is exact-equality profile 9
  (`src/core.c:147-151`); the profile-8 decode branch, `used` mask and
  `+= 32` advance are behaviorally identical to before. The `0x13d34bad`
  preservation digest passes.
- **Exhaustive `-Wswitch -Werror` switches.** Both `fault_stage_for_kind`
  (`src/core.c:588-624`) and `fault_kind_name` (`src/headless.c:372-427`) cover
  values 23/24. The project builds with `-Wall -Wextra -Wpedantic -Werror`.
- **Cap split.** `LIST_EXHAUSTED` is raised only when
  `is_command_profile(...) && w->job == VS_GRAPHICS_JOB_FETCH`; every other
  cap/job keeps `GRAPHICS_LIMIT` (`src/core.c:1678-1691`).
- **Headless-only boundary.** No native/AppKit change and no bound raise; the
  4,096-word cap, `0x7FFE0` target and all per-category caps are unchanged.

Evidence run during review (non-canonical, local): `build/headless/command_profile_contract`
passes 15/15, `build/headless-sanitize/command_profile_contract` passes with no
ASan/UBSan report, and `graphics_profile_contract`, `sprite_profile_contract`,
`graphics_work_overflow` and `tile_plane_contract` all pass. This confirms the
reviewed paths only; it is not a hardware or full-gate claim.

The one Warning is a contract-truth gap: the public profile metadata and header
comments still describe the command-list as an unimplemented target contract,
contradicting the docs truth-up in this phase. The Info items are a latent
accounting ordering on an unreachable guard, one public-field/doc semantic
mismatch, two untested boundary cases, and two undocumented admission rules.

## Narrative Findings (AI reviewer)

### Critical Issues

No critical issues found. No OOB read, native/AppKit change, bound raise, or
headless-boundary violation was found.

### Warnings

### WR-01: Public profile-9 metadata still presents the command-list as an unimplemented target contract

**File:** `src/core.c:728-733`, `src/core.c:1043-1047`,
`include/virtuasaturn/core.h:243-245`, `include/virtuasaturn/core.h:505-512`,
`include/virtuasaturn/core.h:553-555`, `tests/command_profile_contract.c:6-7`,
`tests/command_profile_contract.c:161-163`

**Issue:** Phase 39 implements the profile-9 command-list control and truth-ups
`docs/api-contract.md:33` and `docs/graphics-profile.md:413-420` to say so.
The public `vs_profile_get` machine string was not updated and still says the
profile "declares the Phase 39-40 VDP1 command-record control and per-sprite
priority target contract (not implemented in Phase 38)". The public-header
comments repeat the same framing ("target contract ... not behavior implemented
in this phase", "target marker"), so a caller reading the API metadata is told
the command-list is still a target, while the docs say it is implemented. The
test also locks the stale wording: `check_identity` asserts
`strstr(p9.machine, "not implemented in Phase 38")`, so fixing the string
without updating the test breaks the suite. Only per-sprite priority remains the
Phase 40 target.

**Fix:** Update the profile-9 machine string to state the command-list control
is implemented in Phase 39 and only per-sprite priority is the Phase 40 target;
update the three header comments; and change the test comment/assertion at
`tests/command_profile_contract.c:6-7,161-163` to assert the Phase 39 wording.
Example machine fragment:

```c
"sprites; implements the Phase 39 VDP1 command-list control (JP next/assign/"
"skip-next/skip-assign); per-sprite priority remains the Phase 40 target; "
"hardware timing unavailable; hardware unqualified"
```

### Info

### IN-01: Fetch-site bounds guard runs after the per-word charge

**File:** `src/core.c:1695`, `src/core.c:1755-1766`

**Issue:** The per-word accounting
(`++*category; ++w->transaction_units; ++w->total_device_units; ++w->last_device_units;`)
runs before the profile-9 fetch-site guard. If the guard fires, `command_words`
and the device/transaction counters have already been incremented for a word
that was never read, which contradicts the documented "each fetched command word
... costs one unit". The guard is currently unreachable because every writer of
`command_address`/`vdp1_next_command_address` validates the target at decode, so
this is latent rather than observable today; it matters only if a future change
makes the guard load-bearing.

**Fix:** Move the fetch-site guard above the charge (or perform the charge after
the guarded read) so an invalid target never bills an unfetched word. Keep the
guard's fault address as `w->command_address`.

### IN-02: `command_records_per_list` public quota vs. the new "not an independent bound" wording

**File:** `include/virtuasaturn/core.h:278`, `src/core.c:809`,
`docs/graphics-profile.md:152`

**Issue:** The docs now describe the 256-record count as "reported work info
derived from the 4,096-word cap; not an independent enforced bound", but
`vs_graphics_profile_info.command_records_per_list` is still a public field
reported beside the genuinely enforced caps (`command_words_per_list`,
`source_reads_per_list`, ...). A caller can reasonably read it as an independent
limit. The value (256) is still the effective maximum, so this is a
contract-clarity issue, not a behavior bug.

**Fix:** Document the field as derived from the word cap in `core.h`, or add a
one-line note to the `vs_graphics_profile_get` row; no value change is needed.

### IN-03: New cap-split negative case and END-payload rejection are untested

**File:** `tests/command_profile_contract.c:492-524`,
`tests/command_profile_contract.c:433-443`

**Issue:** The cap split is proven for profile-9 FETCH -> `LIST_EXHAUSTED` and
profile-8 FETCH -> `GRAPHICS_LIMIT`, but no case proves the documented "every
other cap and every non-FETCH job keeps `GRAPHICS_LIMIT`" for profile 9 (for
example, a profile-9 list that drives the source-read cap). The END branch's
nonzero-payload rejection (`src/core.c:1779`) is also untested:
`check_end_jp_rejected` covers only the END-bit-with-JP word `0x9000`, not
`0x8000` with a nonzero payload word.

**Fix:** Add a profile-9 case that reaches a non-FETCH category cap and asserts
`VS_GUEST_FAULT_GRAPHICS_LIMIT`, and an END record (`0x8000`) with one nonzero
payload word asserting `VS_GUEST_FAULT_GRAPHICS_COMMAND`.

### IN-04: Public docs omit the END-first and skip-record admission policy

**File:** `docs/graphics-profile.md:413-420`, `docs/api-contract.md:33`

**Issue:** The plans record two rules as "documented model policy", but the
public contract states neither: (1) bit 15 is checked before JP, so only exactly
`0x8000` with a zero payload terminates and any END-bit word with JP or payload
bits faults `GRAPHICS_COMMAND`; (2) a skip record validates only `CMDCTRL` — its
`CMDLINK` and other words are not read. A guest author reading only the public
docs cannot know these admission rules.

**Fix:** Add one sentence to the profile-9 section stating the END-first rule
and the skip-record validation policy (or point to the frozen gate record that
pins them).

---

_Reviewed: 2026-12-10T20:27:00Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
