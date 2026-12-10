---
phase: 34-research-gate-profile-8-and-4bpp-indexed-draw
verified: 2026-12-10T09:18:00Z
status: passed
score: 9/9 must-haves verified
covered_files: [".planning/phases/34-research-gate-profile-8-and-4bpp-indexed-draw/34-01-PLAN.md", ".planning/phases/34-research-gate-profile-8-and-4bpp-indexed-draw/34-01-SUMMARY.md", ".planning/phases/34-research-gate-profile-8-and-4bpp-indexed-draw/34-02-PLAN.md", ".planning/phases/34-research-gate-profile-8-and-4bpp-indexed-draw/34-02-SUMMARY.md", ".planning/phases/34-research-gate-profile-8-and-4bpp-indexed-draw/34-03-PLAN.md", ".planning/phases/34-research-gate-profile-8-and-4bpp-indexed-draw/34-03-SUMMARY.md", "CMakeLists.txt", "docs/api-contract.md", "docs/graphics-profile.md", "docs/qualification.md", "docs/tile-profile.md", "include/virtuasaturn/core.h", "scripts/check.py", "src/core.c", "src/vdp2.c", "src/vdp2.h", "tests/process_brakes_contract.py", "tests/profile6_contract.c", "tests/profile_contract.c", "tests/qualification_evidence_contract.py", "tests/sprite_profile_contract.c"]
covered_digest: "v4:sha256:5e63943bb959173c5de6c5adda72180e0e0684e1c31e5c004562ada0f0ad2b45"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 9/9
  gaps_closed: []
  gaps_remaining: []
  regressions: []
---

# Phase 34: Research gate, profile 8 and 4bpp indexed draw — Verification Report

**Phase Goal:** The research gate settles the seven indexed-sprite facts, and profile 8 draws admitted 4bpp colour-bank sprites through a pinned CRAM lookup while profiles 1-7 keep their behavior and digests.
**Verified:** 2026-12-10T09:18:00Z (HEAD `5b4c182251fa753ff51696d0d0c5be91c07a3037`, clean working tree)
**Status:** passed
**Re-verification:** Yes — regenerated on the settled HEAD after the Nyquist audit strengthened `tests/sprite_profile_contract.c` to 17 cases.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | The gate record states all seven indexed-sprite items with an opaque run ID, the frozen commit SHA and a manual citation or model-policy label before any oracle freezes. | ✓ VERIFIED | `34-GATE.md` carries `run_id gate-34-7f3a9c2b1d4e`, frozen SHA `861a82c…` (an ancestor of HEAD), date 2026-12-10 and exactly seven rows each labelled `[S]`/`[O]`/`[I]`. Commit order: research `c9fcd60` (02:22) → gate/query `1ce8de3` (03:12); `c9fcd60` is an ancestor of `1ce8de3`. |
| 2 | Profile 8 (`direct-load-sh2-indexed-provisional`) is a public enum/name/query that inherits profile 7, and profiles 1-7 keep behavior/digests except the deliberate profile-6 8→9, identity lists and count literal. | ✓ VERIFIED | `VS_PROFILE_DIRECT_LOAD_SH2_INDEXED = 8` (`core.h:232`); `is_sh2_profile`/`is_tile_profile` include 8 (`core.c:118-131`); `vs_profile_get` exact name/machine (`core.c:690-704`); `vs_vdp1_sprite_profile_get` (`core.c:965-1003`). `tests/profile6_contract.c:84` unknown list is exactly `{(vs_profile_id)9, (vs_profile_id)99}`; `profile_contract` includes 8; count literal is 58; `preservation_digest` pins FNV-1a `0x13d34bad` and recomputes it twice. |
| 3 | A profile-8 draw admits only `CMDPMOD` mode 0; any other mode or `SPD=1` faults before publication. | ✓ VERIFIED | `core.c:1599-1601` requires `(c[2] & 0xFF7F) == 0` (only ECD bit 7 free) and `(c[4] & 3) == 0`. `indexed_spd_fault` (0x0040, 0x00C0) and `indexed_cmdmod_fault` (sweeps every bit 0-15 except ECD) each assert `GRAPHICS_COMMAND` at the command address, a `NOT_READY` frame copy and an untouched drawing surface. |
| 4 | 4bpp decodes two pixels per byte high-nibble-left; span is `width*height/2`; code 0 is transparent; end code `0xF` ends a row on its second occurrence; ECD=1 draws it; ECD/SPD are admitted only as pinned. | ✓ VERIFIED | `core.c:1607-1608` span `/2`; `core.c:1627-1640` byte decode and end-code rule. `indexed_literal_pixel` source `0x1234` → codes 1,2,3,4 left-to-right and `source_reads == 8`; `indexed_transparency` code 0 shows background; `indexed_end_code` draws 0,1,2,4 and skips 3,5,6,7, plus an 8×2 scene proving row-local end; `indexed_ecd` draws 0xF as `CRAM[15]`; `indexed_span_fault` proves a 128×128 `/2` span fits where `*2` would cross VRAM, and an unaligned `CMDSRCA` faults. |
| 5 | `CMDCOLR` supplies the pinned 7-bit bank (`bank*16+code`); the mask `0xF80F` admits palettes 0-127 including palette 16 and faults PR/CC-nonzero atomically; the surface encoding is documented. | ✓ VERIFIED | `core.c:1600` mask `0xF80F`; raw word `(c[3] & 0xFFF0) | code` (`core.c:1638`); composition `CRAM[((word>>4)&0x7F)*16 + (word&0xF)]` (`core.c:1553-1554`). `indexed_literal_pixel` proves bank 0→CRAM[1], bank 1→CRAM[17] and palette 16 (`CMDCOLR 0x0100`)→CRAM[257]; `indexed_cmdcolr_fault` sweeps every reserved bit (PR 15-14, CC 13-11, low 4). Surface contract documented in `docs/graphics-profile.md:283-315`. |
| 6 | The raw-word surface is read before the FBCR=3 trigger swap; the published pixel is RGB555 decoded through CRAM; opaque black is distinguishable from transparent; the tile bit-15 marker is masked and a leak test passes. | ✓ VERIFIED | `run_indexed_scene` reads `0x05c80000` at job `ERASED` before the trigger store and asserts raw `0x0001`/`0x0011`/`0x0101`; published pixels are CRAM RGB555. `indexed_transparency` publishes background `0x03FF` for code 0 and `0x0000` for code 1 with `CRAM[1]=0`; `tile_marker_leak` asserts marked `0x8000` for opaque black, `0x0000` for transparent, and no published word with bit 15. `core.c:1510-1515` masks the marker, `core.c:1571` publishes `& 0x7fff`. |
| 7 | Live-CRAM before/on/after and `raster_sample_split` pass. | ✓ VERIFIED | `indexed_cram_live` proves the trigger tick composes pixel 0 old (`0x001F`) and the next tick pixel 1 new (`0x03E0`), bracketed by store-before (both new) and store-after (both old). `raster_sample_split` proves a post-FBCR=3 VRAM/CRAM write leaves the tile pixel `0x041F` while the bitmap pixel changes `0x001F`→`0x03E0`. Both pass. |
| 8 | No product bound was raised, no native/AppKit work, no new dependency and no protected asset was added. | ✓ VERIFIED | Non-planning diff adds only the enum/mask/query, gated branches, one test target and docs. No `find_package`/`FetchContent`/`add_subdirectory`/AppKit target added; no binary/asset (`git diff --numstat` has no binary rows). Product caps (`VS_GRAPHICS_*`, deadlines, per-test timeouts) unchanged. The only limit change is the harness-only `LISTING_STREAM_LIMIT=128*1024` for the trusted selection listing; shared `STREAM_LIMIT=65536` is unchanged. |
| 9 | The plan deviations (CMDSIZE width bits 13:8; command word index 3) are truthful and do not weaken a claim. | ✓ VERIFIED | The 13:8 width field is the pre-existing profiles-1-7 contract (`core.c:1605`, present verbatim at base `861a82c:1488`; `docs/graphics-profile.md:254`), and is the only encoding consistent with the research's 1-63 range; profile 8 inherits it, bounded by the 65,536-pixel cap, the `width*height/2` VRAM span and the 512×256 rectangle fit. CMDCOLR at command-record index 3 (manual +06H) is admitted only for profile 8; profiles 1-7 still require it zero (`core.c:1588-1589`). Neither widens an unvalidated path. |

**Score:** 9/9 truths verified (0 present, behavior-unverified)

### Deferred Items

None. All roadmap success criteria for Phase 34 are met; per-sprite priority/clipping and the `PRIORITY_COMPARATOR` bit are Phase 35 by design and are not claimed here.

### Advisory (New Scope, Unevidenced)

None.

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `.planning/phases/34-…/34-GATE.md` | Frozen seven-item gate record | ✓ VERIFIED | Run ID, frozen commit, date, seven labelled rows, headless boundary. |
| `include/virtuasaturn/core.h` | Profile-8 enum, masks, policy enums, struct, query | ✓ VERIFIED | Lines 76-82, 216-233, 439-489; append-only. |
| `src/core.c` | Query, predicates, admission, 4bpp decode, raw-word surface, live CRAM, marker mask | ✓ VERIFIED | `vs_vdp1_sprite_profile_get` 965-1003; predicates 118-139; admission 1595-1614; read 1627-1640; composition 1548-1560; marker 1510-1515; publication 1571. |
| `src/vdp2.c` / `src/vdp2.h` | Marked tile render with internal opacity bit | ✓ VERIFIED | `vdp2_tile_render_internal` 147-187; marked wrapper 196-201; unmarked output byte-identical. |
| `tests/sprite_profile_contract.c` | Query/identity/preservation + indexed draw oracles and controls | ✓ VERIFIED | 17 TAP cases; `sprite_profile_contract: PASS`. |
| `CMakeLists.txt`, `scripts/check.py`, `tests/qualification_evidence_contract.py` | 58-test registration | ✓ VERIFIED | CTest #53, `TIMEOUT 10`, PASS regex; literal REQUIRED/HEADLESS sets; count 58. |
| `docs/graphics-profile.md`, `docs/qualification.md`, `docs/api-contract.md`, `docs/tile-profile.md` | Surface/draw/API contract and Phase 34 delta | ✓ VERIFIED | Raw-word contract, draw rules, call sites, query row, headless count 58, profile-8 tile inheritance. |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `include/virtuasaturn/core.h` | `src/core.c` | Declared query implemented and returns the pinned struct | ✓ WIRED | `vs_vdp1_sprite_profile_get` defined at `core.c:965`; contract case asserts every field. |
| `src/core.c` | `src/vdp2.h` / `src/vdp2.c` | Profile-8 trigger pre-render calls the marked render; compositor masks bit 15 | ✓ WIRED | `core.c:1459-1464` → `vdp2.c:196-201`; leak test passes. |
| `src/core.c` | `m->vdp2.cram` | Sprite code resolves through the pinned CRAM array | ✓ WIRED | `core.c:1553-1554`; palette-16 oracle reaches index 257. |
| `tests/sprite_profile_contract.c` | `34-GATE.md` | Test asserts each pinned query field and literal | ✓ WIRED | `query_contract` mirrors the seven frozen items; `preservation_digest` guards profiles 1-7. |
| `scripts/check.py` | `CMakeLists.txt` | Registered CTest name is in the literal HEADLESS and REQUIRED sets | ✓ WIRED | `sprite_profile_contract` in both; selection listing 58; qualification check passes. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| Profile-8 compositor | `sprite` raw bank word | `vdp1_surfaces[front]` written by the 4bpp READ/WRITE path | Yes — `CRAM[bank*16+code]` | ✓ FLOWING |
| 4bpp source decode | `packed` byte | `vdp1_vram[source + pixel/2]` from guest-written VRAM | Yes — codes drive the raw surface word | ✓ FLOWING |
| Tile background | `word` marked frame | `vs_vdp2_tile_render_marked` pre-render at FBCR=3 | Yes — RGB555 with internal opacity marker | ✓ FLOWING |
| Bitmap background | `read_u16_be(vdp2_vram + offset)` | Live VDP2 VRAM per composition unit | Yes — post-trigger store observed at pixel 100 | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Canonical headless gate | `./scripts/check.sh --headless` | `pass`; 58 tests, 0 failed, 0 skipped; `build/headless/headless-evidence.json` status `pass` | ✓ PASS |
| Profile-8 contract | `build/headless/sprite_profile_contract` | `1..17`, all `ok`, `sprite_profile_contract: PASS`, exit 0 | ✓ PASS |
| CTest selection | `ctest --test-dir build/headless -N` | 63 registered; `sprite_profile_contract` is #53; headless selection 58 | ✓ PASS |
| Evidence integrity | `build/headless/headless-evidence.json` | 58 tests, `failed: null`, `skipped: null`, `source_dirty: false` | ✓ PASS |
| No debt markers | `grep -nE "TBD|FIXME|XXX|PLACEHOLDER|not implemented"` over changed source/docs | no matches | ✓ PASS |
| No dependency/native/bound drift | `git diff 861a82c..HEAD` over CMake/source | no `find_package`/`FetchContent`/`add_subdirectory`/AppKit; no `VS_GRAPHICS_*` bound change; no binary rows | ✓ PASS |
| Review fixes landed | greps for `RESULT` macro, stale `(34-03)` wording, `docs/tile-profile.md` profile 8 | `RESULT` gone; no stale wording; tile-profile states profile-8 inheritance | ✓ PASS |

### Probe Execution

No probe scripts are declared or implied by the plans, SUMMARYs or success criteria for this phase. Step 7c: not applicable (no `scripts/*/tests/probe-*.sh` and no probe reference in the phase records).

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| SPR-01 | 34-02 | Profile 8 public enum/name/query, inherits profile 7, profiles 1-7 preserved | ✓ SATISFIED | Enum/name/predicates/query; identity and preservation-digest cases; existing 58-test gate. |
| SPR-02 | 34-03 | `CMDPMOD` mode 0 only; other modes fault before publication | ✓ SATISFIED | Mask `0xFF7F`; `indexed_cmdmod_fault` bit sweep / `indexed_spd_fault` prove atomic refusal. |
| SPR-03 | 34-03 | `CMDCOLR` bank; `bank*16+code`; reserved bits fault atomically | ✓ SATISFIED | Mask `0xF80F`; literal bank/palette-16 oracles; `indexed_cmdcolr_fault` bit sweep. |
| SPR-04 | 34-03 | 4bpp 2 px/byte high-nibble-left; address/span rules; one read per pixel | ✓ SATISFIED | Source `0x1234` order oracle; `/2` span; `indexed_span_fault`; `source_reads == 8`. |
| SPR-05 | 34-03 | Code 0 transparent; end code 0xF second occurrence; ECD/SPD pinned | ✓ SATISFIED | `indexed_transparency`, `indexed_end_code` (8×2 row-local), `indexed_ecd`, SPD fault cases. |
| SPR-06 | 34-01, 34-03 | Surface encoding pinned/documented; indexed pixels reach RGB555 through CRAM; raw-surface contract profile-8-specific | ✓ SATISFIED | Gate item 1, `docs/graphics-profile.md` surface/draw sections, query `surface_encoding`, literal CRAM pixels and pre-trigger raw reads. |

No orphaned requirements: all six SPR IDs mapped to Phase 34 appear in a plan (`34-01: SPR-06`, `34-02: SPR-01`, `34-03: SPR-02..05`). REQUIREMENTS.md still lists SPR-01..06 as `Pending`; that is closeout bookkeeping, not an implementation gap.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| — | — | None | — | No debt markers, empty implementations, hardcoded-empty rendering values or orphaned artifacts in the changed source. |

### Nyquist validation coverage

`34-VALIDATION.md` (audit HEAD `525ab59`) records 6/6 SPR requirements and 5/5 ROADMAP success criteria COVERED, with 24/24 behavioral mutants killed. Six coverage gaps (G1-G6) were closed test-only: the `CMDPMOD`/`CMDCOLR` bit sweeps, the 8×2 end-code scene, the observable first-`0xF`-undrawn assertion, the `source_reads == 8` pin, and the new `indexed_spctl_fault`. The strengthened 17-case suite is committed at HEAD and passes (verified above). Three recorded boundaries are not Phase 34 gaps: R1 (published-frame opaque-black collapse is Phase 35), R2 (the gate record is documentary), R3 (the preservation digest is a regression guard over metadata plus profile-7/6 scalars; full behavioral preservation for profiles 1-6 rests on the pre-existing suites, all green).

### Deviations and consistency notes

1. **CMDSIZE width bits 13:8 (not 13-9).** The implementation extracts `((c[5] >> 8) & 63) * 8`, i.e. six bits 13:8, matching the pre-existing profiles-1-7 contract documented at `docs/graphics-profile.md:254` and unchanged since base `861a82c`. The `34-CONTEXT.md` "13-9" label is internally inconsistent (five bits cannot encode 1-63). This is a documentation inconsistency in the phase context, not a widened implementation: profile 8 inherits the existing field, and width remains bounded by the 65,536-pixel cap, the `width*height/2` VRAM span and the 512×256 rectangle fit.
2. **Command word index 3 (CMDCOLR).** The fourth 16-bit command word (+06H) is admitted only for profile 8 and still required zero for profiles 1-7 (`core.c:1588-1589`). This matches the plan's "word 3" and the manual offset; it is truthful and opens no unvalidated path.
3. **Harness-only listing cap.** `scripts/check.py` adds `LISTING_STREAM_LIMIT=128*1024` for the trusted `ctest --show-only=json-v1` selection listing. The shared `STREAM_LIMIT=65536`, every product cap, deadline and per-test timeout are unchanged; the SUMMARY documents this as a Rule 3 harness fix, and truncation still fails the run.

### Unobserved boundary

The gate record and qualification delta state what this phase does **not** claim and cannot observe headlessly: exact VDP1/VDP2 bus and scanout timing, the physical CRAM read point, hardware clipping registers, per-pixel PR behaviour under mixed mode, 8bpp sprite-to-CRAM mapping, retail/firmware/disc boot, and native/AppKit behaviour. The evidence is headless and non-canonical. No success criterion depends on these.

### Residual risks

- One charged source read per pixel overcharges 4bpp (four pixels share a word); this is a labelled model policy that preserves the existing caps.
- Sprite pixels sample CRAM live while the tile plane is trigger-latched; hardware likely samples both per scanline. `raster_sample_split` pins the chosen model, not hardware truth.
- The raw-word surface, the internal tile marker and the profile-8 machine string are model-policy-backed; the headless oracles prove the chosen contract, not Saturn hardware.
- The preservation digest is a regression guard over profiles 1-7 metadata and tile/raster scalars; the exact string/field assertions are the independent anchors.
- Security (`34-SECURITY.md`): 9/9 declared threats closed at ASVS L1. The raw-word surface and bit-15 marker remain model-policy-backed; PR/CC-nonzero banks and SPD=1 are refused, narrowing the real-game surface by design; `LISTING_STREAM_LIMIT` is a non-security harness-only cap.
- Profile-8 `EWDR` fault precedence (value check before pending check) differs from profiles 1-7; documented in `core.c:1479-1482` and pinned on the idle path by `indexed_ewdr_fault`; the pending-path inconsistency is disclosed and untested by design (IN-04 disposition).

### Human Verification Required

None for the phase's declared headless contract. Every behavior-dependent truth is exercised by a passing headless test; the unobserved hardware/native boundary is explicitly out of scope and is not a phase claim.

### Gaps Summary

No gaps. All nine truths are verified, all required artifacts exist and are wired, the 58-test headless gate and the 17-case `sprite_profile_contract` pass on the settled HEAD, the review findings are closed, and requirements SPR-01..06 are satisfied. The phase goal is achieved.

---

_Verified: 2026-12-10T09:18:00Z_
_Verifier: Claude (gsd-verifier)_
