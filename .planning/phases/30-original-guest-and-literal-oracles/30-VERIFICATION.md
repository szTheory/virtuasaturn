---
phase: 30-original-guest-and-literal-oracles
verified: 2026-12-10T00:13:30Z
status: passed
score: 10/10 must-haves verified
covered_files:
  - ".planning/phases/30-original-guest-and-literal-oracles/30-01-PLAN.md"
  - ".planning/phases/30-original-guest-and-literal-oracles/30-01-SUMMARY.md"
  - ".planning/phases/30-original-guest-and-literal-oracles/30-02-PLAN.md"
  - ".planning/phases/30-original-guest-and-literal-oracles/30-02-SUMMARY.md"
  - "CMakeLists.txt"
  - "README.md"
  - "docs/qualification.md"
  - "docs/tile-profile.md"
  - "scripts/build_sh2_kernels.py"
  - "scripts/check.py"
  - "tests/bounded_process.py"
  - "tests/fixtures/original-tile-game/expected-vectors.json"
  - "tests/fixtures/original-tile-game/expected.json"
  - "tests/fixtures/original-tile-game/manifest.json"
  - "tests/fixtures/original-tile-game/oracle.py"
  - "tests/fixtures/original-tile-game/program.s"
  - "tests/original_tile_game_contract.c"
  - "tests/original_tile_game_runner.py"
  - "tests/qualification_evidence_contract.py"
  - "tests/tile_oracle_self_check.py"
covered_digest: "v4:sha256:11f90aca48e874140c024fcd3daa2109a8366c309f54759edc1dd3a31a7e3e55"
behavior_unverified: 0
overrides_applied: 0
---

# Phase 30: Original guest and literal oracles Verification Report

**Phase Goal:** An original assembly guest and an independent Python oracle reach the same literal tile frames through the public contract, including a VBlank-paced scroll step.
**Verified:** 2026-12-10T00:13:30Z
**Status:** passed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | Original assembly guest writes the pinned tile tuple (incl. ZMXIN0/ZMXDN0/ZMYIN0/ZMYDN0 before FBCR), one CRAM palette, two 4bpp cells at characters 0x100/0x101, and PNT words at PNT cell 16 with the first 16 zero, triggers FBCR 1->2->3, and reaches the literal SCX=0 frame through the public C contract in chunks of at most 4096 ticks. | ✓ VERIFIED | `tests/fixtures/original-tile-game/program.s` writes the full tuple (lines 67-95), CRAM[1]/CRAM[2] (97-100), cells 0x100/0x101 (102-123), PNT cells 16..63 (125-137), FBCR 1->2->3 (139-173). `tests/original_tile_game_contract.c` uses `CHUNK_TICKS 4096` and the public `vs_instance_*` API; contract run returned `{"status":"pass",...}` exit 0. |
| 2 | The VBlank-IN handler advances SCXIN0 once per accepted VBlank-IN; two consecutive frames satisfy frame1(x) == frame0(x+1) for x in 0..318 (one-dot LEFT), corroborated by `vs_instance_interrupt_work_get` accepted[0] > 0. | ✓ VERIFIED | Handler at `_vblank_in_handler` increments `0x05f80070` (program.s:229-242); contract `check_shift_relation` asserts x 0..318 (contract.c:321-337) and requires `work.accepted[0] != 0` (418-421). Run reported `"vblank_in":1` and `"scroll":{"scx":0,"next_scx":1,"shift":"left","wrap":512}`. |
| 3 | The 512-dot wrap is proven separately at SCX=511 (frame511(x) == frame0((511+x)&511) on the full plane row), not by the 320-wide pair. | ✓ VERIFIED | `oracle.py` `check_wrap` asserts the plane relation and windowed consequence (oracle.py:321-330); `tile_oracle_self_check.py` cross-checks it (112-119). Self-check TAP point 3 `wrap` passed. |
| 4 | The builder assembles the guest twice byte-identically, validates the expected.json symbol/vector layout including the vector-0x40 handler, runs the contract, runs five negative admission controls, and publishes an admitted original-four-cell-shaped build-evidence.json. | ✓ VERIFIED | `mode_original_tile_game` (build_sh2_kernels.py:2465-2568) builds twice (`build_original_tile_game_assembly_twice`), checks layout+vectors (`check_original_tile_game_layout`:2345-2368), validates the contract record (2422-2445), runs 5 controls (2509-2539), publishes `status:"admitted"` evidence with `primary`/`repeat`/`negative_admission_tests`. Built `build-evidence.json` matches: status admitted, all 5 control names, primary/repeat digests equal. |
| 5 | The Python runner re-validates the same one-line contract schema, admission digests, both captures, the literal rows/shift relation, and fails closed on mutated record/capture/manifest/admission. | ✓ VERIFIED | `tests/original_tile_game_runner.py` validates record (92-108), captures/digests/shift/literals (111-127), admission (135-155), and negative controls (165-243). Runner run exited 0 with "two literal frames, the one-dot left relation, admission and bounded controls verified." |
| 6 | An independent Python cell-plane oracle computes the 320x224 frames for SCX=0, SCX=1 and SCX=511 from the pinned register/CRAM/cell/PNT data with its own address arithmetic, stdlib only, no C-seam import. | ✓ VERIFIED | `oracle.py` imports only argparse/hashlib/json/pathlib/sys (21-25); own `plane_pixel`/`compute_frame` arithmetic (129-167). `--self-check` TAP 1..7 all ok, exit 0. Review independently transliterated the C and runner models and found zero differences across all 320x224 pixels for SCX 0/1/511. |
| 7 | The oracle self-check mutates one PNT table row and one cell row and requires the recomputed frame to disagree; a stale or copied committed expectation fails. | ✓ VERIFIED | `check_mutation` (oracle.py:356-367) mutates `pnt.row0[16]` and `cells[0].words[0]` and requires disagreement plus literal pixel flips. `tile_oracle_self_check.py` `mutation_controls` adds a stale-vector control (128-147); run reported `controls=3`. |
| 8 | The oracle frame equals the guest capture through the one contract CLI/schema, including the SCX=511 wrap. | ✓ VERIFIED | `tile_oracle_self_check.py` `cross_check` (96-120) invokes `<contract> --fixture ... --capture-dir ...`, validates the one JSON line, and requires `frame_bytes(frames[0]) == captures[0]`, `frames[1] == captures[1]`, plus the wrap. Run passed. |
| 9 | Both new tests register in CMake with no UNIX/TARGET guard; the headless selection runs 50 tests including both; `len(HEADLESS) == 50` and the README/docs count literals agree at 50. | ✓ VERIFIED | CMake `add_test(original_tile_game_contract)` and `add_test(tile_oracle_self_check)` (CMakeLists.txt:827-842) inside `BUILD_TESTING` with no guard. `scripts/check.py` REQUIRED/HEADLESS include both; `tests/qualification_evidence_contract.py:867` asserts 50; README.md:23 "50 tests"; docs/qualification.md "50 entries" and "48 -> 50". `headless-evidence.json` has 50 tests, both names present, neither failed/skipped. |
| 10 | No struct/enum/signature change, profiles 1-6 untouched, and no emulator time/size/tick-cap/native-set bound raised. | ✓ VERIFIED | `git diff e432789aa..HEAD -- src/ include/` is empty; no `src/` file changed. Contract caps each advance at 4096 ticks and uses a fixed `TICK_LIMIT`; measured final tick 615,318. The only bound touched is a test-harness raw collector cap in `tests/bounded_process.py` (see Info note), not a qualification/emulator bound. |

**Score:** 10/10 truths verified (0 present, behavior-unverified)

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `tests/fixtures/original-tile-game/program.s` | Original SH-2 tile guest | ✓ VERIFIED | 242 lines; full tuple, cells, PNT, FBCR, VBlank handler. Not a stub. |
| `tests/fixtures/original-tile-game/manifest.json` | Provenance + image identity | ✓ VERIFIED | `program_sha256` and linker digest match on-disk files; concrete `image_identity` (8472 bytes). |
| `tests/fixtures/original-tile-game/expected.json` | Pinned symbol/vector layout | ✓ VERIFIED | `_start 0x06004000`, `__vector_base 0x06006000`, handler `0x06006100`, vector 0x40 mapped; enforced by builder. |
| `tests/fixtures/original-tile-game/oracle.py` | Independent oracle | ✓ VERIFIED | 443 lines; stdlib-only; own arithmetic; TAP self-check passes. |
| `tests/fixtures/original-tile-game/expected-vectors.json` | Literal vectors SCX 0/1/511 | ✓ VERIFIED | `--check-vectors` regenerates byte-identically (exit 0). |
| `tests/original_tile_game_contract.c` | Public-API contract | ✓ VERIFIED | Uses only public `vs_instance_*`; emits one JSON line; capture writes 143360 bytes/frame. |
| `tests/original_tile_game_runner.py` | Bounded validation runner | ✓ VERIFIED | 290 lines; admission/schema/capture/negative controls; exits 0. |
| `tests/tile_oracle_self_check.py` | Registered oracle test | ✓ VERIFIED | 176 lines; lint/self-check/vectors/cross-check/mutations; exits 0. |
| `scripts/build_sh2_kernels.py` | `--verify-original-tile-game` mode | ✓ VERIFIED | Mode, path admission, layout/vector checks, evidence publication present and exercised. |
| `CMakeLists.txt` | Executable + fixture + test wiring | ✓ VERIFIED | Fixture custom target, `virtuasaturn-headless` dependency, two `add_test`s, no guard. |
| `scripts/check.py`, `tests/qualification_evidence_contract.py`, `README.md`, `docs/qualification.md` | 50-test registration/counts | ✓ VERIFIED | All agree at 50; headless selection lists both new tests. |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `tests/fixtures/original-tile-game/program.s` | `scripts/build_sh2_kernels.py` | pinned sh-elf as/ld/objcopy, layout check vs expected.json | ✓ WIRED | Builder assembles program.s twice and validates symbols/vectors; build succeeded byte-identically. |
| program.s VBlank-IN handler (vector 0x40) | SCU VBlank path (`src/scu.c` tick/select) | SCXIN0 write at 0x05f80070 observed via accepted[0] | ✓ WIRED | `vblank_in:1` observed through `vs_instance_interrupt_work_get`; frame1 at SCX=1. |
| `tests/original_tile_game_contract.c` | `include/virtuasaturn/core.h` | `vs_instance_create/load_direct/advance/copy_video_frame/interrupt_work_get` | ✓ WIRED | All symbols declared in core.h; contract compiles and runs. |
| builder `--verify-original-tile-game` | contract executable | `<contract> --fixture <program.bin>` + schema validation | ✓ WIRED | `start_original_tile_game_contract` invokes it; `build-evidence.json` carries the contract record. |
| `tests/original_tile_game_runner.py` | contract executable | same `<contract> --fixture ... --capture-dir ...` CLI/schema | ✓ WIRED | Runner and oracle test both invoke the same CLI; no second protocol. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| `original_tile_game_contract.c` | `frame0`/`frame1` | `vs_instance_copy_video_frame` after emulated tile composition | Yes — frame digests equal the independent oracle's `frame_bytes` and committed vectors | ✓ FLOWING |
| `oracle.py` | `compute_frame(scx)` | pinned INPUT register/CRAM/cell/PNT record | Yes — recomputed independently, matches guest captures | ✓ FLOWING |
| `original_tile_game_runner.py` | `captures` | contract `--capture-dir` files | Yes — sha256 matches record, shift/literal checks pass | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Oracle TAP self-check (literals/shift/wrap/mutation) | `python3 -I -B tests/fixtures/original-tile-game/oracle.py --self-check` | `TAP version 13` … 7 ok, `# tile oracle self-check: PASS`, exit 0 | ✓ PASS |
| Committed vectors regenerate | `python3 -I -B oracle.py --check-vectors tests/fixtures/original-tile-game/expected-vectors.json` | exit 0 | ✓ PASS |
| Public contract two-frame record | `./build/headless/original_tile_game_contract --fixture build/headless/fixtures/original-tile-game/program.bin` | `{"status":"pass",…,"scroll":{"scx":0,"next_scx":1,"shift":"left","wrap":512},"vblank_in":1}`, exit 0 | ✓ PASS |
| Bounded runner re-validation | `python3 -B tests/original_tile_game_runner.py --runner … --fixture … --manifest … --admission … --capture-dir …` | "two literal frames, the one-dot left relation, admission and bounded controls verified", exit 0 | ✓ PASS |
| Registered oracle self-check test | `python3 -B tests/tile_oracle_self_check.py --oracle … --vectors … --runner … --fixture … --capture-dir …` | "self-check=pass; frame=320x224; wrap=512; controls=3; vblank_in=1", exit 0 | ✓ PASS |
| Headless gate (50 tests) | `./scripts/check.sh --headless` | `pass`; 50 selected; both new tests run, not failed | ✓ PASS |
| Headless sanitizer gate (50 tests) | `./scripts/check.sh --headless --sanitize` | `pass`; 50 selected | ✓ PASS |

### Probe Execution

No `probe-*.sh` files exist and the phase declares none. N/A.

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
|-----------|-----------|--------|---------|----------|-----------------|---------|
| `tests/original_tile_game_runner.py` | GUEST-01, GUEST-02 | Yes | 0 | No | Behavioral (exact pixels, frame equality, shift, negative controls) | PASS |
| `tests/tile_oracle_self_check.py` | QUAL-01 | Yes | 0 | No | Behavioral (independent recompute vs guest capture, mutation + stale-vector controls) | PASS |

- **Disabled tests on requirements:** 0.
- **Circular patterns detected:** 0. The oracle imports no emulator/contract/runner code; `expected-vectors.json` is the oracle's own artifact but correctness is anchored by hand-computed literals and the guest cross-check, and a mutated/stale vector fails.
- **Insufficient assertions:** 0.
- **Expected-value provenance:** VALID — independent oracle plus hand-computed literals; guest captures are cross-checked, not used to generate oracle expectations.
- **Coverage quantity:** 50 registered headless tests, matching the requirement's count literal.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| GUEST-01 | 30-01 | Original assembly guest writes CRAM, character data, PNT and register tuple, triggers FBCR 1->2->3, reaches the literal frame through the public C contract in <=4096-tick chunks. | ✓ SATISFIED | program.s + contract.c; contract run pass, CHUNK_TICKS=4096. |
| GUEST-02 | 30-01 | Guest advances scroll once per VBlank-IN through the production interrupt path; two consecutive frames show the literal scroll step. | ✓ SATISFIED | VBlank handler, `vblank_in:1`, shift relation pass. |
| QUAL-01 | 30-02 | Independent Python cell-plane oracle computes the frame with its own address arithmetic; self-check mutates one table row and requires disagreement. | ✓ SATISFIED | oracle.py + self-check + cross-check; TAP pass, controls=3. |

No orphaned requirements: REQUIREMENTS.md maps only GUEST-01, GUEST-02 and QUAL-01 to Phase 30, and all three are claimed and verified.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| — | — | None | — | No TBD/FIXME/XXX markers, no placeholder/TODO comments, no stub returns, no committed binaries under the fixture (only .s/.json/.py tracked), and no `src/` changes. |

### Decision Coverage

No trackable decisions in CONTEXT.md (`check.decision-coverage-verify` returned `skipped: true`, `reason: "no trackable decisions"`).

### Human Verification Required

N/A — infrastructure/testing phase with no user-facing elements. Every acceptance criterion is verified programmatically by the headless gates. This is a software-model observation only; it is not Saturn hardware, native/AppKit, or installed qualification evidence.

### Info Notes (non-blocking)

- The manifest `admission_policy` phrase "declared source/recipe" is slightly broader than the builder's checks: source and linker digests, tool version/archive hash, emitted identities and repeat-build are enforced, but the `recipe` array itself is descriptive (now aligned to the executed `xgcc`/`ld-new`/`objcopy`/`objdump` commands). This is a documentation nuance, not a goal failure.
- `oracle.py` retains unused `HERE`/`VECTORS` constants, `original_tile_game_runner.py` retains an unused `correct` parameter, and `tile_oracle_self_check.py` lints the oracle twice; all are Info-level dead code from the code review, none affects behavior.
- `tests/bounded_process.py` gained an optional raw-collector `limit` for the registry listing (128 KiB) while its default `STREAM_LIMIT` and the 60,000-byte path-normalized content bound are unchanged; this is a test-harness plumbing change, not a raised emulator time/size/tick-cap/native-set bound.

### Gaps Summary

No gaps. The original SH-2 guest and the independent Python oracle both reach the same literal 320x224 tile frames (SCX=0, SCX=1 one-dot-left scroll step, and the SCX=511 wrap) through the public profile-7 contract, the builder admits a reproducible image with five negative controls, and the 50-test headless and headless-sanitize gates pass. Evidence is headless and non-canonical; no native/AppKit or Saturn hardware claim is made.

---

_Verified: 2026-12-10T00:13:30Z_
_Verifier: Claude (gsd-verifier)_
