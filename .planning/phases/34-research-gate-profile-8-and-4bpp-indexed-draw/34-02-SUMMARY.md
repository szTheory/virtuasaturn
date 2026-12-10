---
phase: 34-research-gate-profile-8-and-4bpp-indexed-draw
plan: 02
subsystem: graphics
tags: [profile-8, indexed-sprites, public-api, preservation-digest, headless-gate]
requires:
  - 34-01 (enum, sprite query, gate record)
  - profile-7 tile/CRAM seam
provides:
  - profile 8 admitted by is_sh2_profile and is_tile_profile
  - profile-8 one-way name and machine strings in vs_profile_get
  - profile-8 identity, inheritance and preservation-digest contract
  - 58-test headless registration
affects:
  - 34-03 (draw path, composition branch, API contract rows)
tech-stack:
  added: []
  patterns:
    - profile-gated identity inheritance through two predicates only
    - pinned 32-bit FNV-1a preservation digest over public metadata
key-files:
  created: []
  modified:
    - src/core.c
    - tests/profile6_contract.c
    - tests/profile_contract.c
    - tests/sprite_profile_contract.c
    - CMakeLists.txt
    - scripts/check.py
    - tests/qualification_evidence_contract.py
    - docs/qualification.md
    - docs/graphics-profile.md
decisions:
  - "Profile 8 inherits profile 7 by extending only is_sh2_profile and is_tile_profile; no separate implementation."
  - "The profile-8 name/machine branch precedes the is_tile_profile branch so 8 cannot fall into profile 7."
  - "The deliberate profile-6 unknown-id literal moves 8 -> 9; 9 and 99 stay unsupported with unchanged output."
  - "The profiles-1-7 preservation digest is pinned at 0x13d34bad and recomputed twice."
  - "The 58-test filtered ctest json listing gets a dedicated 128 KiB collector cap; the shared STREAM_LIMIT default is unchanged."
metrics:
  duration: "~20m"
  completed: "2026-12-10"
status: complete
actuals:
  tokens: 6214
  tasks: 3
  commits: 4
plan_head_before: 0866ee7d51711d92ffa91fefb3ce9b6dbaee334f
plan_head_after: dc0a2f4
---

# Phase 34 Plan 02: Profile-8 identity, inheritance and 58-test registration Summary

Make profile 8 a first-class public profile that inherits profile 7, move the
deliberate profile-6 and identity test literals, pin a preservation digest for
profiles 1-7, register the contract test and enumerate every call site.

## What changed

- `src/core.c`: `is_sh2_profile` now admits 8 (alongside 6 and 7) and
  `is_tile_profile` admits 7 and 8, so `is_graphics_profile`,
  `is_direct_load_profile`, `profile_exists`, `vs_raster_profile_get`,
  `vs_graphics_profile_get`, `vs_video_capability`, `vs_instance_reset` CRAM
  reset and `vs_vdp2_tile_profile_get` inherit profile 7 for 8 with no separate
  implementation. `vs_profile_get` gained a profile-8 name/machine branch
  *before* the `is_tile_profile` branch: name
  `direct-load-sh2-indexed-provisional`, machine
  `Sega Saturn target; provisional master SH-2 profile built on profile 7;
  graphics, no audio; interrupts available; colour RAM and the tile plane render
  available; 4bpp indexed colour-bank sprites; hardware timing unavailable;
  hardware unqualified`. Profile-6 and profile-7 strings are untouched.
- `tests/profile6_contract.c`: the unknown-id list is exactly
  `{(vs_profile_id)9, (vs_profile_id)99}`; both still expect `VS_UNSUPPORTED`
  and unchanged caller storage.
- `tests/profile_contract.c`: `check_time_model_version` includes profile 8 in
  `raster_profiles`, so 8 reports `VS_TIME_MODEL_VERSION`.
- `tests/sprite_profile_contract.c`: three TAP cases. `query_contract` is
  unchanged from 34-01. `identity` asserts the enum value, exact profile-8 name,
  the `built on profile 7` machine substring, zero retail/firmware/disc flags,
  every profile-7 tile field, the inherited raster policy, graphics interrupts,
  video 320x224 RGB555_BE, `vs_instance_create(8)`, CPU-state inheritance,
  `VS_NOT_READY` before composition, and the exact profile-6/profile-7 names and
  machines. `preservation_digest` builds a 0x00-separated canonical stream over
  profiles 1-7 metadata plus the profile-7 tile and profile-6/7 raster scalars
  and pins FNV-1a `0x13d34bad`, recomputed twice.
- `CMakeLists.txt`: registers `sprite_profile_contract` with `TIMEOUT 10` and
  `PASS_REGULAR_EXPRESSION "sprite_profile_contract: PASS"`, no UNIX/TARGET
  guard; the 57-test comment is now 58.
- `scripts/check.py`: adds `sprite_profile_contract` to the literal `REQUIRED`
  and `HEADLESS` sets and reads the filtered selection listing under a dedicated
  `LISTING_STREAM_LIMIT` (128 KiB).
- `tests/qualification_evidence_contract.py`: asserts `len(HEADLESS) == 58`.
- `docs/qualification.md`: the Phase 34 delta records `Headless count: 58` and
  names `sprite_profile_contract` as the 58th test. The historical Phase 33
  `Headless count: 57` snapshot is retained.
- `docs/graphics-profile.md`: adds the "Profile-8 call sites" table and the
  one-way identity/inheritance paragraph, and states that profiles 1-7 paths are
  unchanged and the draw-path/API rows finalize in 34-03.

## Tasks

| Task | Name | Commit |
| ---- | ---- | ------ |
| 1 | Profile 8 create, name and inherit profile 7 end-to-end | `f3152d2` |
| 2 | Register the contract test and move the headless count 57 -> 58 | `b643690` |
| 3 | Add the profile-8 call-site enumeration and identity documentation | `10c438e` |
| — | Rule 3: dedicated 128 KiB selection-listing cap | `dc0a2f4` |

## Verification evidence

- Task 1 automated verify: configure + build `sprite_profile_contract`,
  `profile6_contract`, `profile_contract_tests`; `sprite_profile_contract` PASS,
  `profile6_contract: ok`, `profile_contract_tests profile` exit 0.
- Task 2 automated verify: build + literal-set assertion
  (`sprite_profile_contract` in both sets, `len(HEADLESS)==58`) and
  `python3 -B tests/qualification_evidence_contract.py --build-dir build/headless`
  → 65 tests OK.
- Task 3 verify: greps for `Profile-8 call sites`,
  `direct-load-sh2-indexed-provisional` and
  `profiles 1-7 paths are unchanged` all match.
- Exact-pair gate: `{(vs_profile_id)9, (vs_profile_id)99}` is 0 at base
  `0866ee7` and 1 at HEAD.
- `ctest -N` inspection: `sprite_profile_contract` is Test #53 with the required
  properties.
- `./scripts/check.sh --headless`: **pass**, 58/58 headless tests,
  `build/headless/headless-evidence.json` status `pass`, failure `None`.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] The 58-test selection listing crossed the shared collector cap**
- **Found during:** final `./scripts/check.sh --headless`
- **Issue:** The filtered `ctest --show-only=json-v1` selection listing grew
  from 65,434 bytes at 57 tests to 66,426 bytes at 58, above the shared
  `bounded_process.STREAM_LIMIT` of 65,536, so the `selection` stage failed with
  `selection_collection`.
- **Fix:** Added `LISTING_STREAM_LIMIT = 128*1024` and an optional `limit`
  argument to the local `run` helper, used only for the trusted selection
  listing. This mirrors the Phase 30-02 qualification-listing fix. The shared
  `STREAM_LIMIT` default and every emulator/product bound are unchanged.
- **Files modified:** `scripts/check.py`
- **Commit:** `dc0a2f4`
- **Bound impact:** No product time, size, tick, timeout or native-set bound was
  raised; only the harness raw cap for one trusted listing changed.

### Interpretation

- `docs/qualification.md` keeps the Phase 33 historical `Headless count: 57`
  snapshot and records `Headless count: 58` in the Phase 34 delta, matching the
  per-phase snapshot convention (Phase 32 keeps 56, Phase 33 keeps 57).

## Known Stubs

None. Profile-8 draw behavior is deliberately not claimed; it is a 34-03 item,
and the call-site table marks those rows as 34-03.

## Threat Flags

None. The changes are identity predicates, read-only metadata/query branches and
test/doc registrations; no new network, auth, file-access or trust-boundary
surface was introduced.

## Deferred / out of scope

- Profile-8 draw path, composition branch, `CMDPMOD`/`CMDCOLR` admission and the
  public API-contract/process-brakes rows land in 34-03.
- STATE.md and ROADMAP.md are orchestrator-owned and were not modified by this
  plan.

## Residual risk

- The preservation digest is a regression guard over profiles 1-7, not an
  independent oracle; the exact string/field assertions in the identity case are
  the primary anchors.
- The profile-8 machine string is a model-policy claim; its behavioral proof is
  Phase 34-03.

## Self-Check: PASSED

- Created files exist: `tests/sprite_profile_contract.c` (from 34-01) and the
  modified files listed above.
- Commits exist: `f3152d2`, `b643690`, `10c438e`, `dc0a2f4` are ancestors of
  HEAD.
- Task verifies passed; the headless gate passes 58/58.
