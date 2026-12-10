---
phase: 30-original-guest-and-literal-oracles
reviewed: 2026-12-10T00:05:23Z
depth: standard
files_reviewed: 16
files_reviewed_list:
  - CMakeLists.txt
  - README.md
  - docs/qualification.md
  - docs/tile-profile.md
  - scripts/build_sh2_kernels.py
  - scripts/check.py
  - tests/bounded_process.py
  - tests/fixtures/original-tile-game/expected-vectors.json
  - tests/fixtures/original-tile-game/expected.json
  - tests/fixtures/original-tile-game/manifest.json
  - tests/fixtures/original-tile-game/oracle.py
  - tests/fixtures/original-tile-game/program.s
  - tests/original_tile_game_contract.c
  - tests/original_tile_game_runner.py
  - tests/qualification_evidence_contract.py
  - tests/tile_oracle_self_check.py
findings:
  critical: 0
  warning: 2
  info: 7
  total: 9
  necessity: 1
status: issues_found
---

# Phase 30: Code Review Report

**Reviewed:** 2026-12-10T00:05:23Z
**Depth:** standard
**Files Reviewed:** 16
**Status:** issues_found

## Summary

No BLOCKER-level defect was found. The phase's core claims hold under direct
re-execution and independent cross-checking:

- **Oracle independence.** `oracle.py` imports only `argparse`, `hashlib`,
  `json`, `pathlib`, `sys`; it never imports or invokes the C seam, contract or
  runner, and it recomputes the 320x224 frame with its own PNT index, cell byte
  offset, nibble shift, palette index and modulo scroll arithmetic. I
  independently transliterated both the C contract's `authored_pixel` and the
  runner's `literal_pixel` and compared them to the oracle across all
  320x224 pixels for SCX 0, 1 and 511: zero differences.
- **Mutating self-check strength.** `--self-check` and the registered
  `tile_oracle_self_check` mutate one PNT word (`0x0100 -> 0x0101`) and one
  cell row (`0x1111 -> 0x0000`) and require the recomputed frame to disagree,
  plus a stale-vector control that flips one committed literal. The committed
  `expected-vectors.json` regenerates byte-for-byte (`--check-vectors` exits 0),
  and the frame digests match the oracle.
- **4096-tick chunk bound.** The contract advances via
  `vs_instance_advance(m, 4096, ...)` in a loop bounded by `TICK_LIMIT`
  (2,097,152); the measured final frame is 615,318 ticks, so the bound is not
  approached. No emulator tick/frame-size bound is raised.
- **VBlank-IN determinism (frame0 SCX=0).** The SCU raises VBlank-IN once per
  frame (`src/scu.c:51-54`) and `vs_scu_accept` clears IST
  (`src/scu.c:143-148`), so a masked pending VBlank is delivered exactly once
  after unmask. The guest writes `SCXIN0=0` immediately before the frame0
  `FBCR=3` store while masked, so frame0 is latched at SCX=0 and frame1 at
  SCX=1. The literal-row and shift checks would fail on a double increment.
- **Contract/runner schema agreement.** The C contract emits one JSON object
  (`status`, `frames[]`, `scroll`, `vblank_in`); the builder, the Python
  runner and the oracle self-check all require exactly that set and the same
  `scroll` tuple. No second protocol exists.
- **`tests/bounded_process.py` deviation.** This is a test-harness collector
  cap only. `collect`'s default `limit=STREAM_LIMIT` (65,536) is unchanged;
  only `qualification_evidence_contract.listing("registry")` passes a dedicated
  128 KiB raw cap, while the path-normalized registry content bound stays
  60,000 bytes. No emulator time, frame-size, tick-cap, timeout or native-set
  bound is raised. (The docs phrase this as "no size bound was raised"; that is
  true for qualification bounds but the collector cap did double — see the
  Summary note, not counted as a finding.)
- **Profile 1-6 preservation.** No `src/` file changed. The new registrations
  live only under `if(BUILD_TESTING)` (CMakeLists.txt:104..849) with no UNIX or
  TARGET guard, and profile 7 is the only profile exercised.

The findings below are provenance accuracy, latent robustness, and dead-code
issues; none invalidates the current green run.

## Warnings

### WR-01: Fixture manifest recipe/toolchain provenance does not match the executed builder

**File:** `tests/fixtures/original-tile-game/manifest.json:38-71` (recipe), `:15-37` (toolchain_provenance); `scripts/build_sh2_kernels.py:2371-2407`
**Issue:** The committed manifest declares the build as `as-new --big --isa=sh2`, `ld-new -EB --build-id=none -T ... -Map=program.map`, `objcopy -O binary -S`, with `objdump -h -d`/`readelf` inspection, and records only binutils executable identities. The actual builder invokes the GCC driver `xgcc -B<root>/ -m2 -mb -c` for assembly, `ld-new -T ... -nostdlib --no-warn-rwx-segments --no-undefined` (no `-EB`, no `--build-id=none`, no `-Map`), and `objcopy -O binary` (no `-S`), and runs `objdump -f/-h/-t` only (no `readelf`). `validate_original_tile_game_manifest` (`scripts/build_sh2_kernels.py:2281-2316`) checks only the version and archive hash and never the `recipe` or executable identities, so the manifest's detailed provenance is neither accurate nor verified. The manifest's own `admission_policy` claims "declared source/recipe" admission, which the builder does not perform.
**Fix:** Either make the builder execute the declared recipe (as `build_sh2_tracer.py` does), or rewrite `recipe`/`toolchain_provenance` to the commands actually run, record the GCC driver/`cc1` identity, and add a builder check that the declared recipe matches the invocation. At minimum, state that `recipe` is descriptive, not admitted.

### WR-02: `run_to_two_frames` has no no-progress guard against a terminal-wait stop

**File:** `tests/original_tile_game_contract.c:285-306`
**Issue:** The loop exits only on `tick >= TICK_LIMIT` or a guest fault. When the guest is terminal-waiting (CPU `sleep` with no eligible interrupt), `vs_instance_advance` returns `VS_OK` with `VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT` and `total_ticks` unchanged (`src/core.c:2015-2016`, `:2096`), so `tick` never advances and the loop busy-spins until the 30 s CTest timeout instead of failing cleanly. This is latent, not reachable with the committed guest (which reaches its masked `SLEEP` only after frame1, and the loop returns as soon as frame1 is copied), but a fixture edit or an emulator regression that lets the guest sleep before frame1 turns a clean failure into a hang.
**Fix:** Track the previous `total_ticks` and return failure when an advance consumes no ticks, or treat `VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT` as a terminal failure before frame1:
```c
const uint64_t before = tick;
if (vs_instance_advance(m, CHUNK_TICKS, &result) != VS_OK) return 0;
tick = result.total_ticks;
if (tick == before || result.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT) return 0;
```

## Info

### IN-01: `program.s` header comment contradicts the implemented two-frame path

**File:** `tests/fixtures/original-tile-game/program.s:7-9`
**Issue:** The header says "Interrupts stay masked: this slice is the single-frame path only", but Task 2 added the VBlank-IN unmask, the `SCXIN0 0 -> 1` handler and the second composition. A reviewer reading the header would not expect interrupts to be enabled.
**Fix:** Replace with a description of the two-frame flow: masked through the frame0 composition, one accepted VBlank-IN advances SCX, then frame1 composes and the guest ends in a masked `SLEEP`.

### IN-02: Unused module constants `HERE` and `VECTORS` in the oracle

**File:** `tests/fixtures/original-tile-game/oracle.py:27,29`
**Issue:** `HERE = pathlib.Path(__file__).resolve().parent` and `VECTORS = "tests/fixtures/original-tile-game/expected-vectors.json"` are defined but never read (`VECTORS` is shadowed by the `--check-vectors` argument path). Dead code.
**Fix:** Delete both, or use `VECTORS` as the default for `--check-vectors`.

### IN-03: Unused `correct` parameter in the runner's `controls`

**File:** `tests/original_tile_game_runner.py:165` (definition), `:272` (call)
**Issue:** `controls(correct, r, captures, manifest, admission)` never reads `correct`; it operates only on `r`/`captures`/`manifest`/`admission`.
**Fix:** Drop the parameter and the call argument.

### IN-04: `check_oracle_source` lints the oracle twice per run

**File:** `tests/tile_oracle_self_check.py:158` and `:56`
**Issue:** `main` calls `check_oracle_source(args.oracle)` and then `load_oracle` calls it again. The AST lint is pure, so this is redundant work (and two reads of the source).
**Fix:** Have `main` pass the already-linted tree into `load_oracle`, or remove the standalone call.

### IN-05: Literal pixel models omit the renderer's bit-15 clear (latent)

**File:** `tests/original_tile_game_contract.c:203`; `tests/original_tile_game_runner.py:78-82`; renderer at `src/core.c:1383`
**Issue:** The renderer publishes `color & 0x7fff`, but the C `authored_pixel` and the runner's `literal_pixel` return the raw CRAM literal (the oracle does apply `& 0x7FFF`). This only agrees because the pinned CRAM entries (`0x001F`, `0x7C00`) have bit 15 clear; a future palette value with bit 15 set would diverge between the hand literals and the renderer.
**Fix:** Apply `& 0x7FFF` in both literal models to mirror the documented "bit 15 clear" capture format, keeping the hand literals faithful to the renderer's output contract.

### IN-06: `observed_measurements` are pinned literals, never re-observed (inherited pattern)

**File:** `tests/fixtures/original-tile-game/manifest.json:141-146`; `tests/original_tile_game_runner.py:107`; `scripts/build_sh2_kernels.py:2314-2316`
**Issue:** The manifest calls `readiness_tick`/`scroll_tick`/`final_tick` "observed", but the contract never emits the tick at which each frame was captured; the runner and builder only compare the manifest against a hardcoded constant. A timing/accounting regression that preserves frames would leave these "observed" values stale and undetected. This mirrors the existing original-graphics fixture, so it is inherited rather than new.
**Fix:** Have the contract report the first/second frame tick (or the builder re-derive them) and validate the manifest against the actual run, or relabel the field as pinned policy rather than observation.

### IN-07: Impossible-state guard (necessity) — the pending-identity placeholder branch is unreachable with the committed manifest

**File:** `scripts/build_sh2_kernels.py:2272-2278`, `:2306`, `:2506`
**Category:** necessity
**Issue:** `original_tile_game_identity_pending` tolerates a manifest whose `image_identity` is the Task 1 placeholder (`program_bin_bytes: 0`, `*_sha256: "pending-build"`). Commit `64bdb6f` filled the committed manifest with concrete digests (`tests/fixtures/original-tile-game/manifest.json:109-113`), and `mode_original_tile_game` always reads that committed file, so `identity_pending` is now always false and the skip-validation path cannot occur. It remains only as a re-bootstrap convenience for a future edit.
**Fix:** Remove the pending branch and require concrete digests, or document explicitly that it exists only for a manual re-bootstrap and is not exercised by the committed fixture.

---

_Reviewed: 2026-12-10T00:05:23Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
