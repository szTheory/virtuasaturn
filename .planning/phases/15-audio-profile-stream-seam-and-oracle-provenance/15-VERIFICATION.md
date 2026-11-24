---
phase: 15-audio-profile-stream-seam-and-oracle-provenance
verified: 2026-11-24T01:06:36Z
status: human_needed
score: 16/16 must-haves verified
# Requirement level: AUD-01, AUD-02 and AUD-03 are satisfied. AUD-15 is satisfied except for its
# scanned-figure clause, which is NOT MET (the scan was observed not consulted). That clause needs
# an owner decision; see human_verification.
covered_files:
  - .planning/phases/15-audio-profile-stream-seam-and-oracle-provenance/15-01-PLAN.md
  - .planning/phases/15-audio-profile-stream-seam-and-oracle-provenance/15-01-SUMMARY.md
  - .planning/phases/15-audio-profile-stream-seam-and-oracle-provenance/15-02-PLAN.md
  - .planning/phases/15-audio-profile-stream-seam-and-oracle-provenance/15-02-SUMMARY.md
  - .planning/phases/15-audio-profile-stream-seam-and-oracle-provenance/15-03-PLAN.md
  - .planning/phases/15-audio-profile-stream-seam-and-oracle-provenance/15-03-SUMMARY.md
  - .planning/phases/15-audio-profile-stream-seam-and-oracle-provenance/15-04-PLAN.md
  - .planning/phases/15-audio-profile-stream-seam-and-oracle-provenance/15-04-SUMMARY.md
  - .planning/phases/15-audio-profile-stream-seam-and-oracle-provenance/15-05-PLAN.md
  - .planning/phases/15-audio-profile-stream-seam-and-oracle-provenance/15-05-SUMMARY.md
  - CMakeLists.txt
  - docs/api-contract.md
  - docs/audio-profile.md
  - docs/libfuturo-fit.md
  - docs/qualification.md
  - include/virtuasaturn/core.h
  - scripts/build_sh2_tracer.py
  - scripts/check.py
  - scripts/sh2_audio_admission.py
  - src/core.c
  - src/scsp.c
  - src/scsp.h
  - tests/audio_profile_contract.c
  - tests/audio_profile_contract_runner.py
  - tests/execution_overflow.c
  - tests/fixtures/audio-diagnostic/expected-vectors.json
  - tests/fixtures/audio-diagnostic/manifest.json
  - tests/fixtures/audio-diagnostic/oracle.py
  - tests/fixtures/audio-diagnostic/program.s
  - tests/graphics_profile_contract.c
  - tests/graphics_work_overflow.c
  - tests/installed_consumer.py
  - tests/profile_contract.c
  - tests/smpc_contract.c
covered_digest: "v4:sha256:837b8ec50322a58ea35d1139759f74b04d77992c8689deeb433a5ba79ef49070"
behavior_unverified: 0
overrides_applied: 0
decision_coverage:
  honored: 0
  total: 0
  not_honored: []
human_verification:
  - test: "Owner decision on the AUD-15 scanned-figure clause. REQUIREMENTS.md AUD-15 asks for 'the scanned primary figures consulted where the HTML text omits them'. The scanned ST-077-R2-052594 manual was not consulted: one source site blocked automated fetch and no archived copy was found. docs/audio-profile.md says so and lists the clause as an open item. Choose one: (a) accept an override (suggested block in the report body), (b) amend the AUD-15 wording in REQUIREMENTS.md, or (c) supply a rights-reviewable local copy of the scan, so that a later research step can re-check the Unknowns list and the 1997 HTML figures against it."
    expected: "A recorded owner disposition. Under (a) or (b), re-verification counts AUD-15 as satisfied. Under (c), Phase 16 research re-checks the Unknowns list against the scan before any vector uses those behaviors. If the owner keeps the literal wording and supplies no scan, AUD-15 becomes a gap."
    why_human: "The clause is observed not met, not uncertain. No automated plan can close it: getting past a site's anti-bot block is not an acceptable route, and changing a requirement's meaning or accepting a deviation is an owner decision under AUTONOMY.md. The roadmap contract (SC4: 'citing the primary text or scanned figure consulted') is met, and no behavior the slice uses depends on the missing scan. Every figure-only value is recorded as unknown and is avoided or faulted."
---

# Phase 15: Audio profile, stream seam and oracle provenance Verification Report

**Phase Goal:** Public consumers can discover the profile 5 audio contract and drain a deterministic, partition-invariant frame stream, and independently authored expected audio exists for an original diagnostic before any SCSP behavior is implemented.
**Verified:** 2026-11-24T01:06:36Z
**Status:** human_needed (one owner decision; all automated must-haves verified)
**Re-verification:** No (initial verification)

Every claim below comes from a fresh observation in this session, not from SUMMARY.md. I clean-rebuilt `build/audio-headless` and `build/audio-headless-san` (`--clean-first`; every binary was newer than the last source change). I inspected `ctest -N` before each run. I wrote my own public-API probe and mutation probes in the session scratchpad, so no repository file was modified.

## Goal Achievement

### Observable Truths

| # | Truth (roadmap SC first, then plan detail) | Status | Evidence |
|---|---|---|---|
| 1 | SC1: a public consumer gets profile 5 identity, S16 stereo, cadence 512/1 labeled synthetic, FIFO 256, per-call bound 256, per-advance worst case 8 and mask 0x3fff; an executable preservation table shows profiles 1-4 unchanged | ✓ VERIFIED | Read `core.h` and `core.c` (`vs_audio_capability`, `vs_audio_profile_get`, `AUDIO_UNAVAILABLE_FEATURES`). Contract TAP 2 `profile5_identity` and TAP 3 `preserved_profiles` pass. `profile_contract` and `output_capabilities` pass. The preservation map is in `docs/audio-profile.md` with named CTest owners. |
| 2 | SC2: floor(ticks/512) frames across regular, tiny and irregular partitions; null, overlap, short-capacity and would-overflow requests are refused with state and buffers unchanged; an overflowing advance is refused before it starts | ✓ VERIFIED | The binary prints 5 `partition=… ticks=32768 frames=64` lines; TAP 4-7 pass. My probe used seeded random partitions (0-4096-tick chunks, 40 seeds, 13.5 M ticks) under ASan/UBSan: 50 NOT_READY refusals at random points left the result sentinel untouched, every later drain matched the count from accepted calls only, and totals equaled floor(ticks/512). |
| 3 | SC3: the diagnostic builds from recorded source and manifest; tables regenerate from the stated formula; a generator that never imports the core emits the vectors Phase 16 turns on | ✓ VERIFIED | The fresh build admitted `audio-diagnostic` with 38 `reject_*` controls. Primary and repeat `program.bin` are byte-identical (`2e00e731…`, equal to the manifest `image_identity`). `oracle.py --check-vectors` and `--check-program` exit 0. Oracle imports are argparse, hashlib, json, pathlib and sys only, with 0 true-division nodes and 0 float literals. Slot cases are `pending_phase_16`. |
| 4 | SC4: one numeric-behavior record classifies every used behavior (pitch, level, pan, envelope, interpolation) as source-backed (citing the primary text or figure) or as explicit project policy; claims stay within relative gain, period, loop position and silence unless a source supports them | ✓ VERIFIED | `docs/audio-profile.md` has 51 rows, each with one class and a source. I traced each sampled source-backed row (tl_weights, disdl/dipan_steps, mvol, eg_*, pitch_formula, oct_range, common_register_fields, slot_register_stride, kyonex, write_only_reads, sound_memory_map) to a line in 15-DISCUSS-*.md. It has a Claim limit section. All 12 oracle `policy_rows` keys resolve to model-policy rows, except `loop_end`, which is tagged `inference` (also an explicit non-source class). The stricter REQUIREMENTS wording is handled under Requirements Coverage. |
| 5 | Reset, load_direct and every `clear_execution_state` path clear the carry and FIFO; reset semantics are unchanged | ✓ VERIFIED | `vs_scsp_reset` is the single site in `clear_execution_state` (core.c:502). The diff shows no hunk in `vs_instance_reset`. TAP 8 `lifecycle` passes. The mutation that removes `vs_scsp_reset` is caught by TAP 5, 6 and 8. |
| 6 | Profile 5 runs the composed profile-4 guest with identical results, graphics work, memory and a byte-identical copied frame | ✓ VERIFIED | TAP 9 `profile4_inheritance` passes. The mutation that restores the old video-copy equality (profile 5 copies the blank buffer) is caught at audio_profile_contract.c:509. |
| 7 | `vs_graphics_profile_get(5)` returns profile-4 content with `audio_available` 1; ids 1-3 and 99 refuse with outputs unchanged; profile 4 keeps 0 | ✓ VERIFIED | core.c:622/627. The `graphics_profile_contract` profile-5 block and TAP 9 tail pass. |
| 8 | `VS_PROFILE_DIRECT_LOAD_GRAPHICS` appears on exactly one core.c line, inside `is_graphics_profile`, which sits between `is_audio_profile` and `is_direct_load_profile` | ✓ VERIFIED | `grep -c` = 1 (core.c:119). The definitions are at lines 111, 117 and 122. |
| 9 | The record cites the opened HTML pages and GIFs, says the ST-077 scan was not consulted, keeps Unknowns open, lists the scanned-figure open item and never claims consultation | ✓ VERIFIED | Sources consulted, Unknowns (12 bullets) and Open items sections are present. A tampered copy claiming consultation is rejected `record_scan_claim`, and one without Open items is rejected `record_open_item_missing`. |
| 10 | 512 is synthetic, its equality with the SCSP clock / Fs ratio is a coincidence and not a derivation, `keyon_frame` is model policy "to be confirmed in Phase 16", and the per-tick order is stated only in api-contract.md | ✓ VERIFIED | audio-profile.md lines 11, 24 and 27. `grep -c 'CPU attempt' docs/audio-profile.md` = 0. The api-contract section has the order. |
| 11 | api-contract documents the drain, refusal order, video-copy difference, NOT_READY preflight and per-tick order; the libfuturo-fit Audio row stays Unknown; qualification records observed and unobserved scope | ✓ VERIFIED | Read the docs diff. The documented contract matches core.c as built (refusal order, overlap clamp, preflight formula and precedence). |
| 12 | The `audio_profile_contract` CTest runs the C contract, checks partition counts against the oracle cadence, and fails if a wrong-expectation control passes | ✓ VERIFIED | The CTest runs the runner (no FIXTURES property). With a fake binary printing `frames=65`, the runner fails `cadence_cross_check:tiny_1`. With a fake binary whose `--wrong-cadence` passes, it fails `negative_control_accepted:--wrong-cadence`. |
| 13 | The same CTest lints the oracle (import allow-list and more), regenerates vectors and the table block, and rejects a flipped sample, a different cadence, a changed scenario or admission identity, and malformed JSON | ✓ VERIFIED | An oracle copy with `import os` is rejected `oracle_forbidden_import:os`. A flipped vectors copy is rejected `vectors_mismatch:diagnostic_keyon_mix`. Cadence 513 is rejected `vectors_mismatch:partition_regular_4096`. The runner's internal controls pass. Limit: this is a static AST lint, not a sandbox, and the runner says so. |
| 14 | The same CTest validates the AUD-15 record structure, with mutation controls | ✓ VERIFIED | Reclassifying `cadence` as source-backed is rejected `record_policy_class:cadence`; see also truth 9. |
| 15 | Full headless suite, registry sync and one sanitizer pass are green with no bound raised; the sanitizer ctest stage is at most 45 s | ✓ VERIFIED | Headless 26/26 in 8.73 s. Registry sync `[]` (31 = 31). Sanitizer 26/26 in 25.59 s, with 0 `***Failed`, 0 `ERROR: AddressSanitizer` and 0 `runtime error:` lines. The check.py diff adds list entries only; the 58 s deadline is unchanged. |
| 16 | 15-04-SUMMARY's final self-check lists the AUD-15 open item and claims no consultation | ✓ VERIFIED | 15-04-SUMMARY.md lines 159-162. `git diff 413106b..HEAD -- .planning/REQUIREMENTS.md` is empty. |

**Score:** 16/16 truths verified (0 present but behavior-unverified). Every behavior-dependent truth (2, 5, 6, 12) has a passing behavioral test, and a mutation probe showed that test detects its target.

### Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| `src/scsp.c`, `src/scsp.h` | frame clock, carry, FIFO, idle seam | ✓ VERIFIED | `verify.artifacts` 4/4 (plan 01). In the library target; the only `scsp_tick` caller is the preflighted advance loop. |
| `include/virtuasaturn/core.h` | profile 5, S16, constants, getter, drain | ✓ VERIFIED | Appended enums, no renumbering. The WR-04 cadence-unit comment is present. |
| `tests/audio_profile_contract.c` | public-API contract, TAP 1-9 | ✓ VERIFIED | Links only the public library. TAP 1-9 plus PASS observed. |
| `docs/audio-profile.md`, `docs/api-contract.md` | AUD-15 record; profile-5 contract | ✓ VERIFIED | 2/2 (plan 02). |
| `tests/fixtures/audio-diagnostic/{oracle.py,program.s,expected-vectors.json,manifest.json}`, `scripts/build_sh2_tracer.py` (+ `sh2_audio_admission.py`) | oracle, diagnostic, vectors, manifest, admission | ✓ VERIFIED | 5/5 (plan 03). The admission logic moved to `sh2_audio_admission.py` (documented deviation; loaded from the builder at line 538). |
| `tests/audio_profile_contract_runner.py` | runner with controls | ✓ VERIFIED | 1/1 (plan 04). |
| `src/core.c` predicate, `tests/graphics_profile_contract.c` | `is_graphics_profile`; `id<=3` loop plus profile-5 block | ✓ VERIFIED | 3/3 (plan 05). |

### Key Link Verification

All 13 plan key links verified with `verify.key-links` (plans 01-05: 3/3, 2/2, 3/3, 3/3, 2/2). I traced these by hand:

| From | To | Via | Status |
|---|---|---|---|
| core.c `vs_instance_advance` | scsp.c | `vs_scsp_would_overflow` preflight (core.c:1605) before the first mutation; `vs_scsp_tick` after `++diagnostic_ticks` (core.c:1654), unconditional on fault | WIRED |
| core.c `clear_execution_state` | scsp.c | `vs_scsp_reset` (core.c:502) | WIRED |
| CMake `audio_profile_contract` | runner, C binary, oracle, record | `add_test … --runner $<TARGET_FILE:…> --record docs/audio-profile.md`; `add_dependencies(audio_profile_contract_tests audio_diagnostic_fixture)` | WIRED |
| runner | oracle.py | loads the AST it lint-checked; calls `frames_for_ticks`, `build_vectors`, `program_block`, `first_sounding_frame` | WIRED |

### Data-Flow Trace (Level 4)

| Artifact | Data | Source | Produces real data | Status |
|---|---|---|---|---|
| `vs_instance_audio_read` | frames, first_frame_id, samples | FIFO filled per consumed tick by `vs_scsp_tick` | Counts are real; samples are idle zeros by design (the Phase 15 seam, advertised through `VS_AUDIO_UNAVAILABLE_SLOT_PLAYBACK`) | ✓ FLOWING (idle by contract) |
| `expected-vectors.json` | stream and slot cases | `oracle.py build_vectors(512)` from integer formulas | Yes. I recomputed by hand: T = 6 + 192*6 + 66 = 1224, f0 = 2; frame f0 = -16384; k=127 → 256; k ≥ 128 → square only (-8192) | ✓ FLOWING |
| runner admission check | image digests | `build-evidence.json` from a fresh build | Yes, equal to `shasum` of the products | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|---|---|---|---|
| Contract binary | `build/audio-headless/audio_profile_contract_tests` | TAP 1-9 ok, 5 partition lines (64 frames each), PASS, exit 0 | ✓ PASS |
| Wrong-expectation controls | `… --wrong-cadence` / `--wrong-total` | exit 1; `frames_mismatch partition=regular_4096 expected=63` / `expected=65 actual=64`, no PASS | ✓ PASS |
| Random partitions and refusals | scratch `probe_rare` (public API, ASan/UBSan) | 40 seeds, 13,554,564 ticks, 50 refusals, frames == floor(ticks/512), refusals atomic, overlap edges exact, profiles 1-4 drain UNSUPPORTED | ✓ PASS |
| Mutation discrimination | scratch `mutate.py` (copies of core.c/scsp.c with the real contract test) | all 8 caught: no_scsp_reset, preflight_disabled, fault_gated_tick, overflow boundary `>=`, capacity_before_overlap, video_copy_site_missed, extra tick before CPU, drain_no_clear | ✓ PASS |
| Oracle | `oracle.py --check-vectors`, `--check-program`, `--cadence 513`, `--self-check`, flipped copy | exit 0, 0, 1, 0 (6/6), 1 | ✓ PASS |
| Runner full and static | `audio_profile_contract_runner.py` with and without `--vectors-only` | both pass (0.25 s full) | ✓ PASS |
| Exported symbols | `nm -g libvirtuasaturn.a` | every defined symbol has the `vs_` prefix (WR-01 fix holds) | ✓ PASS |

### Probe Execution

Step 7c: no `scripts/*/tests/probe-*.sh` exists and no plan declares one. Not applicable.

### Requirements Coverage

| Requirement | Source Plan | Description (abridged) | Status | Evidence |
|---|---|---|---|---|
| AUD-01 | 15-01, 15-02, 15-04, 15-05 | Profile 5 discoverable with format, synthetic cadence, FIFO, bounds, unavailable features; profiles 1-4 unchanged per an executable table | ✓ SATISFIED | Truths 1, 6-8; preservation map; 26/26 headless including every pre-existing profile 1-4 owner; no profile 1-4 fixture or expected value changed (only `tests/fixtures/audio-diagnostic` is new) |
| AUD-02 | 15-01, 15-02, 15-04 | floor(ticks/cadence) across any partition; atomic refusals; advance preflight-refuses | ✓ SATISFIED | Truths 2, 5, 12; random-partition probe; mutation probes |
| AUD-03 | 15-03, 15-04 | Original source-built diagnostic with manifest; script-generated tables; generator never imports the core, before the engine | ✓ SATISFIED | Truths 3, 13. The vectors were committed in `9c18613` while the core emits only idle frames. Not circular: no core output feeds any expectation (formula-derived provenance) |
| AUD-15 | 15-02, 15-04 | Every used numeric behavior is source-backed or explicit model policy, **with the scanned primary figures consulted where the HTML text omits them**; claim limit | ⚠️ NOT MET AS WRITTEN (one clause). Owner decision required | Classification, provenance labels, Unknowns and claim limit are verified (truths 4, 9, 10, 14). The HTML archive's own figure GIFs were consulted where the text omits a formula (pitch: i073_02, i074_01, i074_02). The **scanned** ST-077 figures were not consulted, as the record states. The remaining figure-only values (phase accumulator, EG rate tables, interpolation weights, MVOL 1h-Eh, saturation) are recorded `unknown` and avoided or faulted in the slice. REQUIREMENTS.md is unmodified. |

No orphaned requirements: REQUIREMENTS.md maps exactly AUD-01, AUD-02, AUD-03 and AUD-15 to Phase 15, and the plans claim all four.

**Suggested override, if the owner accepts the deviation** (option a; only the owner can fill `accepted_by`):

```yaml
overrides:
  - must_have: "AUD-15 scanned primary figures consulted where the HTML text omits them"
    reason: "The ST-077-R2-052594 scan was not obtainable (fetch blocked, no archived copy). The 1997 HTML archive's figure GIFs were consulted where its text omits a formula. Every remaining figure-only value is recorded unknown, and the slice avoids or faults it, so no used behavior depends on the scan. The roadmap SC4 wording ('primary text or scanned figure') is met."
    accepted_by: "<owner>"
    accepted_at: "<ISO timestamp>"
```

### Decision Coverage

`check.decision-coverage-verify`: skipped, "No trackable decisions in CONTEXT.md" (the decisions are unnumbered bullets; total 0). Manual spot-check of the decisions the plans number D-01..D-27: D-12 label, D-18 textual includes, D-22 check lists, D-24 `audio_available`, D-25 (`git diff 413106b..HEAD -- src/headless.c src/host` empty), D-26 (no `VS_GUEST_FAULT_AUDIO_*` added) and D-27 tick order were all observed in code. Non-blocking.

### Anti-Patterns Found

No `TBD`/`FIXME`/`XXX`, `TODO`/`HACK`/`PLACEHOLDER` or placeholder text in any of the 24 changed files. No disabled tests.

| File | Line | Pattern | Severity | Impact |
|---|---|---|---|---|
| `src/scsp.c` | 12-21 | WR-05 refusing push (no `produced` advance when full) | ℹ️ Info | Unreachable: the only `vs_scsp_tick` caller is the preflighted advance loop (grep), and 50 random refusals never reached it. If it were reached it would drop a frame silently, which `check_partitions`/`check_stop_paths` would detect as frames != floor(ticks/512). No human action needed for Phase 15. **Change trigger:** if Phase 16 adds a second tick caller or a partial drain, replace the silent drop with a typed fault or assert. |
| `src/core.c` | 1577-1579 | `vs_scsp_busy` also evaluated for profile 4 (review IN-03) | ℹ️ Info | Constant 0 now, so profile 4 is unchanged. Change trigger: when Phase 16 gives it state, gate it with `is_audio_profile` or keep profile 4's zeroed state returning 0. |
| `tests/fixtures/audio-diagnostic/oracle.py` | 8-15 | Docstring drift (review IN-04): `--self-check` reads its own fixture files | ℹ️ Info | Wording only. |
| `scripts/build_sh2_tracer.py` | — | 63,088 of 65,536 bytes under its own bounded read (review IN-05) | ℹ️ Info | The next fixture branch should go into a per-fixture module. |
| `tests/__pycache__/audio_profile_contract_runner.cpython-314.pyc` | — | Untracked bytecode (19:42, from a review-fix scratch import) | ℹ️ Info | Not committed and not in any identity list. Remove before committing. |

### Human Verification Required

### 1. AUD-15 scanned-figure clause: owner disposition

**Test:** Decide between (a) accepting the override above, (b) amending the AUD-15 wording in REQUIREMENTS.md, or (c) supplying a rights-reviewable local copy of the ST-077 scan.
**Expected:** A recorded disposition. Under (a) or (b), re-verification passes AUD-15. Under (c), Phase 16 research re-checks the Unknowns list against the scan before any vector uses those behaviors.
**Why human:** The clause is observed not met, so it is not an automation gap. Closing it needs either a source the project cannot obtain without getting past a site's fetch block, or a change to a requirement's meaning or acceptance of a deviation. Both are owner decisions.

### Not observed (headless boundary, by design)

- I did not run the native `scripts/check.sh`/`check.py`, `installed_*`, `original_game_contract` or AppKit tests (AGENTS.md). The `installed_consumer.py` source-identity edit (two strings) was therefore not executed; Phase 18 owns installed and native qualification.
- No audible output, hardware timing or accuracy is claimed. Every check here observes software predicates only.

### Gaps Summary

There are no automated gaps. All 16 must-haves, every artifact and every key link were verified against fresh builds. Behavioral checks were independent of the executor's tests: a random-partition probe under sanitizers, 8 of 8 mutations caught, tampered-input runner rejections, and hand-recomputed vectors. Profiles 1-4 are preserved: the edits are additive except the deliberate id-5 refusal, which became a positive profile-5 block, and every pre-existing owner passes headless and under sanitizers. The oracle's independence limits (same author, static lint, not a sandbox) are stated honestly. No protected content or private paths were found, and the headless boundary was honored.

One item stays open, and it is not counted as satisfied: the AUD-15 scanned-figure clause is not met as written. This is an external constraint, not missing work, so it is escalated for an owner decision rather than reported as a plannable gap.

---

_Verified: 2026-11-24T01:06:36Z_
_Verifier: Claude (gsd-verifier)_
