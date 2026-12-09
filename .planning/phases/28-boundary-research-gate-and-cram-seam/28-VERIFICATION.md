---
phase: 28-boundary-research-gate-and-cram-seam
verified: 2026-12-09T19:05:00Z
status: passed
score: 7/7 must-haves verified
covered_files: [".planning/phases/28-boundary-research-gate-and-cram-seam/28-01-PLAN.md", ".planning/phases/28-boundary-research-gate-and-cram-seam/28-01-SUMMARY.md", ".planning/phases/28-boundary-research-gate-and-cram-seam/28-02-PLAN.md", ".planning/phases/28-boundary-research-gate-and-cram-seam/28-02-SUMMARY.md", "CMakeLists.txt", "README.md", "docs/qualification.md", "docs/tile-profile.md", "include/virtuasaturn/core.h", "scripts/check.py", "src/core.c", "src/headless.c", "src/vdp2.c", "src/vdp2.h", "tests/installed_consumer.py", "tests/profile6_contract.c", "tests/qualification_evidence_contract.py", "tests/tile_profile_cram_contract.c"]
covered_digest: "v4:sha256:b1b0c89b5b726987497e0396a50d5db07cfd03af703493ccee98d7259583b910"
behavior_unverified: 0
overrides_applied: 0
---

# Phase 28: Boundary, research gate and CRAM seam Verification Report

**Phase Goal:** Establish profile 7 and a typed colour-RAM window behind a pinned, cited-or-labelled register and cycle contract, while profiles 1–6 keep their exact behavior and the v1.5 debt is dispositioned.
**Verified:** 2026-12-09T19:05:00Z
**Status:** passed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| #   | Truth   | Status     | Evidence       |
| --- | ------- | ---------- | -------------- |
| 1 | Profile 7 exists as a public enum (`VS_PROFILE_DIRECT_LOAD_SH2_TILE = 7`) with the one-way name `direct-load-sh2-tile-provisional`, and `vs_vdp2_tile_profile_info`/`vs_vdp2_tile_profile_get` reports its tile features and unavailable mask without changing any existing struct/enum/function. | ✓ VERIFIED | `include/virtuasaturn/core.h:181`, struct/query at `:362-382`; `src/core.c:577-583` name triple, `:817-840` query; `tests/tile_profile_cram_contract.c:143-172` asserts every pinned field and both refusals; test passed. |
| 2 | A profile-7 word/long access to the colour-RAM window at `0x05F00000`/`0x25F00000` succeeds; a byte or misaligned access raises a typed fault (CRAM_ACCESS_WIDTH / DATA_ALIGNMENT) and leaves state unchanged. | ✓ VERIFIED | `src/vdp2.c:56-103` gates (size, alignment, mode, full-span); `src/core.c:1523-1534`/`:1670-1685` guest routing; `tests/tile_profile_cram_contract.c:215-277` byte, misaligned, CRMD, and seam state-unchanged controls; test passed. |
| 3 | CRAM reads zero after reset and direct load, and in mode 0 a first-half write is mirrored into the second half and visible on read-back (word and reconstructed longword). | ✓ VERIFIED | `src/vdp2.c:37-40` reset memset, `:48-54` mirror store, `:81-103` reconstructing read; `src/core.c:497` reset zeroing; `tests/tile_profile_cram_contract.c:189-211,280-319` mirror/zero/longword cases; test passed. |
| 4 | A CRAM entry decodes as CC(15)/B(14-10)/G(9-5)/R(4-0), palette index is `palette * 16 + dot` (7-bit palette, 4-bit dot), and dot 0 transparency at `N0TPON=0` is recorded. | ✓ VERIFIED | `src/vdp2.c:105-117`; `tests/tile_profile_cram_contract.c:321-344` decode/palette checks; `docs/tile-profile.md` and `docs/qualification.md` record the transparency policy; test passed. |
| 5 | Profiles 1–6 refuse the colour-RAM window and preserve behavior; the `profile6_contract` 7→8 update is the only profile-6 change; WARNING-2 closes via a headless negative-control class over all expected fields; WARNING-1 is registered without UNIX/TARGET guards and explicitly left open. | ✓ VERIFIED | Every CRAM branch gated on `is_tile_profile` (`src/core.c:122-125,1437,1523,1670`); `tests/profile6_contract.c:84` unknown ids `{8,99}`; `tests/tile_profile_cram_contract.c:348-380` refusal for 1-6+99 and DATA_RANGE for 3-6; `Profile6InterruptState` at `tests/qualification_evidence_contract.py:1465-1526`; `CMakeLists.txt:778-784` unguarded registration; `docs/qualification.md:2185-2192` records WARNING-1 open; all three tests passed. |
| 6 | The fault enum appends CRAM kinds 21-22 with no renumbering, every profile-7 branch is gated on `is_tile_profile`, and `vs_instance_get_cpu_state` accepts profile 7 via `!is_sh2_profile`. | ✓ VERIFIED | `include/virtuasaturn/core.h:142-143`; `tile_profile_cram_contract.c:134-140` pins 20/21/22 literals; `src/core.c:114-118,896-902`; test passed. |
| 7 | The wave-1 headless gate is green: `tile_profile_cram_contract` is in `REQUIRED`/`HEADLESS`, `len(HEADLESS)==47`, the eight white-box tests textual-include `../src/vdp2.c`, and the pinned contract and identity lists are recorded. | ✓ VERIFIED | `scripts/check.py:38,62`; `tests/qualification_evidence_contract.py:856`; `README.md:23`; 8 files include `../src/vdp2.c`; `docs/tile-profile.md` cycle tuple/PNT/CRAM; `scripts/check.py:439,468` identity list; `./scripts/check.sh --headless` passes. |

**Score:** 7/7 truths verified

### Deferred Items

None. All Phase 28 deliverables are in scope this phase; tile decode/render is Phase 29 by design and is not a Phase 28 gap.

### Required Artifacts

| Artifact | Expected    | Status | Details |
| -------- | ----------- | ------ | ------- |
| `include/virtuasaturn/core.h` | enum 7, faults 21-22, tile info struct + unavailable macros + query | ✓ VERIFIED | Lines 66-67, 142-143, 181, 362-382; no existing enumerator renumbered. |
| `src/vdp2.h` | private CRAM seam header | ✓ VERIFIED | 59 lines; window macros, struct, reset/window/write/read/decode/palette declarations. |
| `src/vdp2.c` | CRAM state, admission, mirror, decode | ✓ VERIFIED | 118 lines; size-aware window, typed gates, mode-0 mirror, reconstructing read. |
| `src/core.c` | predicates, wiring, clear-zero, passive-write CRAM kind | ✓ VERIFIED | `is_tile_profile`/`is_sh2_profile`, reset zero, guest read/write branches, `CORE_PASSIVE_WRITE_CRAM`. |
| `tests/tile_profile_cram_contract.c` | public-API + private-seam contract | ✓ VERIFIED | 12 cases, prints `tile_profile_cram_contract: PASS`; passed. |
| `tests/profile6_contract.c` | deliberate 7→8 update only | ✓ VERIFIED | `p6_unknown_ids` = `{8,99}`; test passed. |
| `docs/tile-profile.md` | pinned cited-or-labelled record | ✓ VERIFIED | Cycle tuple 04EF/FFFF/FFFF (44EF wrong), PNT 0x8000, CRAM facts, `[S]/[I]/[U]` citations. |
| `CMakeLists.txt` | library source + test executable | ✓ VERIFIED | `src/vdp2.c` in library (`:29`); unguarded test registration (`:780-784`). |
| `scripts/check.py` | test in REQUIRED/HEADLESS; identity list | ✓ VERIFIED | `:38`, `:62`, `:439`, `:468`. |
| `tests/qualification_evidence_contract.py` | len(HEADLESS)=47; Profile6InterruptState | ✓ VERIFIED | `:856`, `:1465-1526`. |
| `README.md` | headless count 47 | ✓ VERIFIED | `:23`. |
| eight white-box tests | one `#include "../src/vdp2.c"` each | ✓ VERIFIED | 8 files matched. |

### Key Link Verification

| From | To  | Via | Status | Details |
| ---- | --- | --- | ------ | ------- |
| `tests/tile_profile_cram_contract.c` | `src/core.c` | public query + hand-encoded guest MOV store/load to CRAM | ✓ WIRED | Mirror/longword/fault cases drive the guest path; passed. |
| `src/core.c` | `src/vdp2.c` | `vdp2.h` include, `vs_vdp2_cram_write`/`read` routed through `set_data_fault` | ✓ WIRED | `core.c:1437-1444,1489-1493,1523-1534,1670-1685`. |
| `src/vdp2.h` | `include/virtuasaturn/core.h` | `vs_guest_fault_kind` CRAM kinds 21-22 | ✓ WIRED | Header includes core.h; kinds declared at core.h:142-143. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
| -------- | ------------- | ------ | ------------------ | ------ |
| CRAM seam | `cram[index]` | guest stores / mirror write | Yes — guest round-trip reads stored literals | ✓ FLOWING |
| Tile query | `vs_vdp2_tile_profile_info` | pinned literal contract | N/A — static capability, no dynamic source expected | ✓ VERIFIED |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| Full headless gate | `./scripts/check.sh --headless` | pass (47 selected, non-canonical) | ✓ PASS |
| Contract + debt + profile6 tests | `ctest --test-dir build/headless -R '^(tile_profile_cram_contract|profile6_contract|qualification_evidence_contract)$'` | 3/3 passed | ✓ PASS |

### Probe Execution

No probes are declared by this phase and it is not a migration/tooling phase; no `scripts/*/tests/probe-*.sh` applies. Step 7c not applicable.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ---------- | ----------- | ------ | -------- |
| CRAM-01 | 28-01 | Word/long admitted; byte/misaligned typed fault, no state change | ✓ SATISFIED | `src/vdp2.c` gates; contract fault + seam cases pass. |
| CRAM-02 | 28-01 | 2048×16-bit, zero after reset/load, mode-0 mirror on read-back | ✓ SATISFIED | reset/mirror/read; zero + mirror + longword cases pass. |
| CRAM-03 | 28-01 | CC/B/G/R decode, `palette*16+dot` (7-bit/4-bit), dot 0 transparent | ✓ SATISFIED | decode/palette helpers + tests; transparency recorded in docs. |
| PROF-01 | 28-01 | Public enum + one-way name + tile query, no existing type changed | ✓ SATISFIED | core.h enum/struct/query; identity case passes. |
| PROF-02 | 28-01 | Profiles 1-6 preserved; CRAM/new offsets refused; profile-6 test updated | ✓ SATISFIED | `is_tile_profile` gating; profile6 7→8; refusal cases pass. |
| DEBT-01 | 28-02 | WARNING-2 closed via negative-control class over all fields; WARNING-1 registered unguarded and open | ✓ SATISFIED | `Profile6InterruptState` (11-key superset); unguarded CMake registration; docs record WARNING-1 open. |

All six phase requirement IDs are claimed by a plan and satisfied. No orphaned requirements.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
| ---- | ---- | ------- | -------- | ------ |
| — | — | None: no TBD/FIXME/XXX/placeholder markers in any modified file | — | — |

### Human Verification Required

None. All Phase 28 behaviors are headless software predicates exercised by passing tests. No native/AppKit, Saturn hardware timing, or visual render is claimed or required this phase.

### Gaps Summary

No gaps. The SUMMARY claims match the code: profile 7 is public and queryable, the typed CRAM window behaves as specified with validate-before-mutate refusals, profiles 1-6 are gated off the new branches (the `profile6_contract` 7→8 edit is the sole intentional change), the pinned cited-or-labelled contract is recorded, and WARNING-2 is closed while WARNING-1 is explicitly left open. The full headless gate and the three targeted contract tests pass. Three code-review warnings were addressed in commit e59a241 (odd-address seam guard, docs corrected for guest DATA_RANGE, guest read fault cases + profiles 3-6 coverage), and the reviewed code reflects those fixes.

---

_Verified: 2026-12-09T19:05:00Z_
_Verifier: Claude (gsd-verifier)_
