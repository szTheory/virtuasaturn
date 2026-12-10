---
phase: 39-command-list-control
verified: 2026-12-10T20:49:10Z
status: passed
score: 11/11 must-haves verified
covered_files:
  - ".planning/phases/39-command-list-control/39-01-PLAN.md"
  - ".planning/phases/39-command-list-control/39-01-SUMMARY.md"
  - ".planning/phases/39-command-list-control/39-02-PLAN.md"
  - ".planning/phases/39-command-list-control/39-02-SUMMARY.md"
  - "docs/api-contract.md"
  - "docs/graphics-profile.md"
  - "include/virtuasaturn/core.h"
  - "src/core.c"
  - "src/headless.c"
  - "tests/command_profile_contract.c"
covered_digest: "v4:sha256:c68b37128076167edf241ef37a7d83e118a24c97149862d5b438450c60e91e45"
behavior_unverified: 0
overrides_applied: 0
re_verification: false
---

# Phase 39: Command-list control Verification Report

**Phase Goal:** Profile 9 executes JP next/assign/skip-next/skip-assign from the command record, validates `CMDLINK` targets before any fetch, advances at decode time, and reports distinct typed faults within one enforced bound.
**Verified:** 2026-12-10T20:49:10Z
**Status:** passed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| #   | Truth   | Status     | Evidence       |
| --- | ------- | ---------- | -------------- |
| 1   | Profile-9 list executes JP next (000), assign (001), skip-next (100) and skip-assign (101) from `CMDCTRL` bits 14-12; call (010), return (011), skip-call (110) and skip-return (111) raise `GRAPHICS_COMMAND` | ✓ VERIFIED | `src/core.c:1786-1788` restricts `jp` to `{0,1,4,5}` else `command_fault`; tests `jump_assign`, `skip_next`, `skip_assign`, `jump_next_ignores_link` pass |
| 2   | `CMDLINK` is a VRAM address/8 on a 32-byte boundary; every jump target is validated at decode before any fetch (aligned, `<= 0x7FFE0`, full 16-word record fits) and an invalid target raises `LINK_TARGET` without reading VRAM | ✓ VERIFIED | `src/core.c:1793-1800` validates `target=c[1]*8` before any fetch; fetch-site guard at `src/core.c:1701-1707` re-checks before `read_u16_be`; `invalid_link` asserts `fault_address==0x05c00008`, `source_reads==0`, `command_words==16`; `max_target` proves inclusive `0x7FFE0`; `sequential_overflow` faults at `0x05c80000` with no fetch |
| 3   | The next command address is computed at record decode into the private `vdp1_next_command_address`; `finish_sprite_pixel` consumes it for profile 9 and keeps the flat `+= 32` advance for profiles 1-8 | ✓ VERIFIED | `src/core.c:1807` stores `m->vdp1_next_command_address=next`; `src/core.c:1640-1643` uses it for command profile, `+=32` otherwise; field is private (`include/virtuasaturn/core.h` has no `vdp1_next_command_address`) |
| 4   | Skip-next and skip-assign do not draw and do not fall through to sprite admission; END is checked before JP so an END bit with JP or payload bits raises `GRAPHICS_COMMAND` | ✓ VERIFIED | `src/core.c:1809-1812` skip branch sets address/word/job and returns before admission; `src/core.c:1780-1785` checks END first and requires exactly `0x8000` with zero payload; `skip_next`/`skip_assign` assert `drawing_writes==0` and `source_reads==0`; `end_jp_rejected` (`0x9000`) and `end_payload_rejected` fault `GRAPHICS_COMMAND` |
| 5   | Profiles 1-8 keep behavior: a JP bit or a nonzero `CMDLINK` raises `GRAPHICS_COMMAND`, and profiles 1-7 keep the `0x13d34bad` preservation digest | ✓ VERIFIED | Non-command decode `src/core.c:1813-1815` (`c[0] != 0 && c[0] != 0x8000` faults) and used-field loop excludes index 1 for non-command; `profile8_preservation` passes both sub-cases; `preservation_digest` asserts `0x13d34bad` and passes |
| 6   | The two appended fault kinds are values 23 and 24; both exhaustive `-Wswitch -Werror` switches name them and the build stays clean | ✓ VERIFIED | `include/virtuasaturn/core.h:165-168` appends `LINK_TARGET`=23, `LIST_EXHAUSTED`=24 after `CRAM_UNSUPPORTED`=22; `src/core.c:607-608` (`fault_stage_for_kind`) and `src/headless.c:421-424` (`fault_kind_name`) handle both; focused build succeeds with `-Wswitch -Werror` |
| 7   | The 4,096-fetched-word cap is the sole enforced list bound; a profile-9 FETCH at the cap raises `LIST_EXHAUSTED` with `command_records==256` and `command_words==4096` | ✓ VERIFIED | `src/core.c:1680-1689` splits the cap: command profile + FETCH → `LIST_EXHAUSTED`; `list_exhausted` self-loop asserts kind, `command_records==256`, `command_words==4096`, stage GRAPHICS |
| 8   | Profiles 1-8 and non-FETCH jobs keep `GRAPHICS_LIMIT` at their caps; the cap split is gated on `is_command_profile` and `job == FETCH` | ✓ VERIFIED | `src/core.c:1683` gate; `profile8_cap_preservation` asserts `GRAPHICS_LIMIT` at `0x05c02000` with 256/4096; `non_fetch_cap` asserts `GRAPHICS_LIMIT` for a profile-9 READ cap at `0x05c00300` |
| 9   | No `command_records` bound is added; the record counter remains reported work info derived from the 4,096-word cap | ✓ VERIFIED | No `command_records >= ...` check in `src/core.c`; `include/virtuasaturn/core.h:278-280` documents `command_records_per_list` as derived work info; plan's `no-command-records-bound` source assertion holds |
| 10  | `docs/graphics-profile.md` and `docs/api-contract.md` state command-list control is implemented in Phase 39, the 4,096-word cap is the sole enforced list bound, and the two appended fault kinds are 23/24 at stage GRAPHICS; per-sprite priority remains the Phase 40 target | ✓ VERIFIED | `docs/graphics-profile.md:152,249-251,413-421`; `docs/api-contract.md:33`; string assertion `docs-truth-up-ok` passes |
| 11  | The full headless gate passes with 62 tests, profiles 1-7 keep `0x13d34bad`, and the focused sanitizer run reports no memory error | ✓ VERIFIED | `./scripts/check.sh --headless`: pass, 62 tests, 0 failed (`build/headless/headless-evidence.json`); `./scripts/check.sh --headless --sanitize`: pass, 62 tests, 0 failed, 56.2 s, no ASan/UBSan; preservation digest asserted by test |

**Score:** 11/11 truths verified (0 present, behavior-unverified)

### Deferred Items

None. No unmet item requires a later phase.

### Required Artifacts

| Artifact | Expected    | Status | Details |
| -------- | ----------- | ------ | ------- |
| `include/virtuasaturn/core.h` | Fault values 23/24 appended after 22 | ✓ VERIFIED | Enum at lines 165-168; `vdp1_next_command_address` absent from the public header |
| `src/core.c` | `is_command_profile`, private next-address field with reset/FBCR init, profile-9 decode branch, fetch-site guard, decode-time advance, cap split | ✓ VERIFIED | Predicate 149-153; field 61; reset 552 and 1517; guard 1695-1707; decode 1772-1812; advance 1640-1643; cap split 1680-1689 |
| `src/headless.c` | `graphics_link_target` / `graphics_list_exhausted` name cases | ✓ VERIFIED | Lines 421-424 |
| `tests/command_profile_contract.c` | Guest harness plus jump/skip/validation/END/preservation/exhaustion cases | ✓ VERIFIED | 17 cases registered and passing; ordinal pins at 73-75 |
| `docs/graphics-profile.md` | Phase 39 behavior, sole-bound policy, appended-fault prose | ✓ VERIFIED | Lines 152, 249-251, 413-421 |
| `docs/api-contract.md` | Profile-9 query row and appended-fault truth-up | ✓ VERIFIED | Line 33 |

### Key Link Verification

| From | To  | Via | Status | Details |
| ---- | --- | --- | ------ | ------- |
| `include/virtuasaturn/core.h` | `src/core.c` | `fault_stage_for_kind` exhaustive switch handles both new kinds | ✓ WIRED | `src/core.c:607-608` returns `VS_FAULT_STAGE_GRAPHICS` for both |
| `include/virtuasaturn/core.h` | `src/headless.c` | `fault_kind_name` exhaustive switch handles both new kinds | ✓ WIRED | `src/headless.c:421-424` returns both name strings |
| `src/core.c` | `src/core.c` | Decode stores `vdp1_next_command_address`; `finish_sprite_pixel` consumes it for profile 9 | ✓ WIRED | Store at 1807, consume at 1640-1641 |
| `src/core.c` | `tests/command_profile_contract.c` | Fault kind, address and stage observed through the public advance result and fault history | ✓ WIRED | `check_invalid_link`/`check_sequential_overflow` assert `r.fault_kind`, `r.fault_address`, `h.events[0].stage` |
| `src/core.c` | `tests/command_profile_contract.c` | `LIST_EXHAUSTED` kind, address and `command_records`/`command_words` observed through the public result | ✓ WIRED | `check_list_exhausted` asserts all four |
| `docs/graphics-profile.md` | `include/virtuasaturn/core.h` | Documented fault values 23/24 match the appended enum | ✓ WIRED | Docs name values 23/24; enum appends 23/24 |

Note: `gsd_run query verify.key-links` reports `verified: false` for these links with detail "Target not referenced in source". That is a tool false-negative for C sources: the checker looks for a literal reference to the target file path inside the `from` file, which does not apply to header↔source and file↔file semantic links. Each link was manually verified against the cited lines above.

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
| -------- | ------------- | ------ | ------------------ | ------ |
| `src/core.c` decode branch | `next` / `m->vdp1_next_command_address` | Guest-written `CMDLINK` word `c[1]` in `vdp1_vram` (via `read_u16_be`) | Yes — `target=c[1]*8`, validated, then used as the next fetch address | ✓ FLOWING |
| `src/core.c` fetch guard | `offset = w->command_address - 0x05c00000` | Guest-derived command address | Yes — checked against `0x7FFE0`/alignment before `read_u16_be` | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| Focused profile-9 contract (17 cases) | `./build/headless/command_profile_contract` | `1..17` all `ok`, `command_profile_contract: PASS` | ✓ PASS |
| Full headless gate (62 tests) | `./scripts/check.sh --headless` | `pass`, ctest rc 0, 62 tests, 0 failed | ✓ PASS |
| Focused sanitizer gate (62 tests) | `./scripts/check.sh --headless --sanitize` | `pass`, 62 tests, 0 failed, 56.2 s, no ASan/UBSan | ✓ PASS |
| Preservation digest `0x13d34bad` | within focused test `preservation_digest` | `CHECK(first == 0x13d34bad)` passes | ✓ PASS |

### Probe Execution

No probes are declared or conventionally present for this phase; the command_profile_contract CTest is the phase's behavioral driver and was run above.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ---------- | ----------- | ------ | -------- |
| CMD-02 | 39-01 | JP next/assign/skip-next/skip-assign from `CMDCTRL` bits 14-12; `CMDLINK` = VRAM address/8 on 32-byte boundary | ✓ SATISFIED | Decode branch `src/core.c:1772-1812`; tests `jump_assign`, `jump_next_ignores_link`, `skip_next`, `skip_assign` |
| CMD-03 | 39-01, 39-02 | Jump target validated before any fetch; invalid target and list exhaustion are distinct typed faults | ✓ SATISFIED | `LINK_TARGET` at decode and fetch site; `LIST_EXHAUSTED` cap split; `invalid_link`, `sequential_overflow`, `list_exhausted` pass; both carry `pc_valid=0`, `address_valid=1` at stage GRAPHICS |
| CMD-04 | 39-01, 39-02 | 4,096-word cap is the sole enforced list bound (model policy); next address computed at record decode | ✓ SATISFIED | Cap split `src/core.c:1680-1689`; no `command_records` bound; decode-time store `src/core.c:1807`; docs truth-up |

No orphaned requirements: REQUIREMENTS.md maps only CMD-02/03/04 to Phase 39, and all three appear in the plans' `requirements` fields.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
| ---- | ---- | ------- | -------- | ------ |
| — | — | None (no `TBD`/`FIXME`/`XXX`/`TODO`/`HACK`/`PLACEHOLDER`, no empty-implementation or hardcoded-empty stubs in the phase-modified files) | — | — |

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
|-----------|-----------|--------|---------|----------|-----------------|---------|
| `tests/command_profile_contract.c` | CMD-02, CMD-03, CMD-04 | 17 | 0 | No | Behavioral (guest-driven end-to-end through the public API; exact fault kind/address/stage/counters) | ✓ SOUND |

**Disabled tests on requirements:** 0. **Circular patterns detected:** 0. **Insufficient assertions:** 0. The test remains the sole registered owner (`CMakeLists.txt` unchanged; `HEADLESS` count stays 62).

### Decision Coverage

No trackable decisions in CONTEXT.md (`check.decision-coverage-verify` returned `skipped: true`, `reason: "no trackable decisions"`). Non-blocking; no counts to report.

### Human Verification Required

N/A — headless-only emulator core phase with no user-facing elements. Every Phase 39 behavior is observable through CTest, the public advance result, work info and the fault ring. No ⚠️ PRESENT_BEHAVIOR_UNVERIFIED or abstained non-inferable truth remains.

### Gaps Summary

None. All 11 must-have truths are verified against the code and by passing behavioral tests; all artifacts exist and are substantive and wired; all key links are connected; the two appended fault kinds are values 23/24 at stage GRAPHICS; the 4,096-word cap is the sole enforced list bound with no record-count bound; profiles 1-8 keep the flat list behavior and profiles 1-7 keep the `0x13d34bad` preservation digest; the full headless gate passes at 62 tests and the focused sanitizer run reports no memory error.

---

_Verified: 2026-12-10T20:49:10Z_
_Verifier: Claude (gsd-verifier)_
