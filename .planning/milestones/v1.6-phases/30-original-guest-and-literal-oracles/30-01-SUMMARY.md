---
phase: 30-original-guest-and-literal-oracles
plan: 01
subsystem: testing
tags: [sh2, assembly, vdp2, tile-plane, vblank, fixture, cmake, python-runner]

# Dependency graph
requires:
  - phase: 29-cell-plane-decode-and-composition
    provides: profile-7 tile tuple admission, 4bpp cell/one-word PNT decode and the 320x224 tile composition
  - phase: 27-interrupts-and-raster
    provides: the profile-6 synthetic raster and VBlank-IN vector-0x40 path inherited by profile 7
provides:
  - Original SH-2 tile guest fixture under tests/fixtures/original-tile-game (never a committed binary)
  - Public-API single/two-frame contract tests/original_tile_game_contract.c
  - Bounded validation runner tests/original_tile_game_runner.py
  - --verify-original-tile-game builder mode with admitted build-evidence.json
  - CMake contract executable and default-build fixture wiring
affects: [30-02 independent oracle, phase 31 qualification]

# Actuals (#2632)
actuals:
  tokens: 20000
  tasks: 3
  commits: 3
plan_head_before: e432789af0d97142190af86d3c4baaf3052dae0f
plan_head_after: aa9739c8e2fb674e5005b8e3e0f4eea88aaf19df

# Tech tracking
tech-stack:
  added: []
  patterns:
    - Original assembly guest + committed manifest/expected layout + builder admission
    - Public-API contract emitting one fixed JSON line consumed by builder and runner
    - Build-twice byte-identical image plus negative admission controls

key-files:
  created:
    - tests/fixtures/original-tile-game/program.s
    - tests/fixtures/original-tile-game/manifest.json
    - tests/fixtures/original-tile-game/expected.json
    - tests/original_tile_game_contract.c
    - tests/original_tile_game_runner.py
  modified:
    - scripts/build_sh2_kernels.py
    - CMakeLists.txt
    - docs/tile-profile.md

key-decisions:
  - "VBR 0x06005f00 puts the vector-0x40 table at 0x06006000 and the handler at 0x06006100; the guest body exceeds the profile-6 0x200-byte vector window, so the same VBR+0x100 convention is placed later."
  - "Interrupts are masked during setup and both compositions; exactly one pending VBlank-IN is accepted between the two frames, making frame0 SCX=0 and frame1 SCX=1 deterministic."
  - "PNT cells 16..63 alternate character 0x100/0x101 and cells 0..15 stay zero, giving a 16-dot pattern in rows 0..7 and a transparent remainder."
  - "Erase fill is 0 (not the single-frame 0x83e0), so the second composition reads the tile plane instead of an opaque sprite fill."
  - "The contract carries a local SHA-256 implementation to keep the one-line schema dependency-free."

patterns-established:
  - "Fixture producer/consumer contract: the builder and the Python runner validate the same one-line JSON schema, never a second protocol."
  - "Two-frame scroll evidence: frame1(x) == frame0(x+1) for x 0..318 on sampled literal rows, with accepted[0] as interrupt corroboration."

requirements-completed: [GUEST-01, GUEST-02]

coverage:
  - id: D1
    description: "Original assembly guest writes the pinned tile tuple (incl. ZMX/ZMY), one CRAM palette, two 4bpp cells at 0x100/0x101 and PNT cells 16..63, and reaches the literal SCX=0 frame in <=4096-tick chunks."
    requirement: GUEST-01
    verification:
      - kind: integration
        ref: "python3 -B scripts/build_sh2_kernels.py --output-dir build/headless/fixtures/original-tile-game --verify-original-tile-game --contract build/headless/original_tile_game_contract --host-cc /usr/bin/cc"
        status: pass
    human_judgment: false
  - id: D2
    description: "VBlank-IN handler advances SCXIN0 once; two frames satisfy frame1(x) == frame0(x+1) for x 0..318 (one-dot LEFT) with accepted[0] > 0."
    requirement: GUEST-02
    verification:
      - kind: integration
        ref: "build/headless/original_tile_game_contract --fixture build/headless/fixtures/original-tile-game/program.bin"
        status: pass
    human_judgment: false
  - id: D3
    description: "Builder publishes the admitted build-evidence.json and the Python runner re-validates the schema, admission digests, captures and negative controls."
    requirement: GUEST-02
    verification:
      - kind: integration
        ref: "python3 -B tests/original_tile_game_runner.py --runner build/headless/original_tile_game_contract --fixture build/headless/fixtures/original-tile-game/program.bin --manifest tests/fixtures/original-tile-game/manifest.json --admission build/headless/fixtures/original-tile-game/build-evidence.json --capture-dir build/headless/evidence/original-tile-game"
        status: pass
    human_judgment: false

# Metrics
duration: 26min
completed: 2026-12-09
status: complete
---

# Phase 30 Plan 01: Original guest and literal oracles Summary

**Original SH-2 tile guest composes the literal 320x224 tile frame and a VBlank-IN handler moves it one literal dot left between two public-API frames**

## Performance

- **Duration:** 26 min
- **Started:** 2026-12-09T18:01:29-05:00
- **Completed:** 2026-12-09T18:27:47-05:00
- **Tasks:** 3
- **Files modified:** 8

## Accomplishments
- An original, rights-cleared assembly guest writes the full pinned profile-7 tile tuple (including the four zoom registers the tile gate pins), one CRAM palette, two 4bpp cells and the non-aliasing PNT layout, then drives FBCR 1->2->3 and reaches the literal frame in at most 4096-tick chunks.
- A VBlank-IN handler is the sole SCXIN0 driver: it advances 0 -> 1 once, and the second frame satisfies frame1(x) == frame0(x+1) for x 0..318 with accepted[0] = 1.
- The builder assembles the guest twice to a byte-identical image, admits the contract path, validates the one-line schema, runs five negative admission controls and publishes an admitted original-four-cell-shaped build-evidence.json.
- The Python runner re-validates the same schema, admission digests, both 143360-byte captures, the literal rows and the one-dot relation, and fails closed on mutated records/captures/manifests/admissions.

## Task Commits

Each task was committed atomically:

1. **Task 1: End-to-end literal single tile frame** - `6ce4d19` (feat)
2. **Task 2: VBlank-IN scroll handler and two-frame assertion** - `64bdb6f` (feat)
3. **Task 3: Python runner re-validating the contract schema** - `aa9739c` (test)

**Plan metadata:** `SUMMARY.md` committed separately; the orchestrator owns STATE.md and ROADMAP.md.

## Files Created/Modified
- `tests/fixtures/original-tile-game/program.s` - Original SH-2 tile guest: tuple, palette, cells, PNT, FBCR composition, VBlank-IN handler.
- `tests/fixtures/original-tile-game/manifest.json` - Provenance, memory contract, image identity, tile tuple and measured ticks.
- `tests/fixtures/original-tile-game/expected.json` - Pinned symbol/vector layout and tile tuple record.
- `tests/original_tile_game_contract.c` - Public-API two-frame contract with literal rows, shift relation, SHA-256 and captures.
- `tests/original_tile_game_runner.py` - Bounded admission, schema, capture and negative-control validation.
- `scripts/build_sh2_kernels.py` - `--verify-original-tile-game` mode, contract-path admission, layout checks and evidence publication.
- `CMakeLists.txt` - `original_tile_game_contract` executable and `original_tile_game_fixture` default-build wiring.
- `docs/tile-profile.md` - Records ZMXIN0/ZMXDN0/ZMYIN0/ZMYDN0 in the admitted tile tuple.

## Decisions Made
- Placed VBR at `0x06005f00` so the vector-0x40 table is `0x06006000` and the handler `0x06006100`; the guest body is larger than the profile-6 0x200-byte window, and the VBR+0x100 convention is unchanged.
- Masked interrupts during setup and both compositions and accepted exactly one pending VBlank-IN between frames, making the SCX 0 -> 1 step deterministic.
- Used erase fill 0 so the second composition reads the tile plane rather than an opaque fill.
- Kept the contract dependency-free with a local SHA-256 implementation.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Vector table moved past the profile-6 window**
- **Found during:** Task 2 (VBlank-IN scroll handler)
- **Issue:** The unrolled guest body exceeds 0x200 bytes, so the profile-6 `.org 0x200` vector table would collide with code.
- **Fix:** Placed `__vector_base` at `0x06006000` and the handler at `0x06006100` with VBR `0x06005f00`; pinned both in expected.json and validated by the builder.
- **Files modified:** tests/fixtures/original-tile-game/program.s, tests/fixtures/original-tile-game/expected.json
- **Verification:** Builder layout/vector check and the two-frame contract pass.
- **Committed in:** `64bdb6f` (Task 2 commit)

**2. [Rule 3 - Blocking] Primary products written at the fixture root**
- **Found during:** Task 1 (builder mode + CMake wiring)
- **Issue:** The first implementation wrote `program.bin` under an `assembly/` subdirectory, so the CMake custom-command OUTPUT path never existed.
- **Fix:** Primary `program.o/elf/bin` now land at the fixture directory root; the repeat build stays under `repeat/`.
- **Files modified:** scripts/build_sh2_kernels.py
- **Verification:** `cmake --build build/headless --target virtuasaturn-headless` regenerates `build/headless/fixtures/original-tile-game/program.bin` and `build-evidence.json`.
- **Committed in:** `6ce4d19` (Task 1 commit)

---

**Total deviations:** 2 auto-fixed (2 blocking)
**Impact on plan:** Both were necessary to fit the larger original guest and the CMake output contract. No scope creep; the public contract and evidence shape are as planned.

## Issues Encountered
- The first literal-row function ignored the PNT row, so rows 8+ were wrongly expected to carry the pattern; fixed to gate the pattern on PNT row 0 and re-verified against the actual frame.
- The initial `mov.l` literals at the end of the assembly file were out of PC-relative range; replaced with the `immediate` macro and verified by assembly.
- Readiness/scroll/final ticks were measured from a public-API observation run at 4096-tick boundaries: 475136 / 475136 / 615318 (quantized by at most 4095 ticks).

## User Setup Required
None - no external service configuration required.

## Next Phase Readiness
- Plan 30-02 can build the independent Python cell-plane oracle against the same two-frame contract and register both tests with the updated count literals.
- The fixture is built by a plain `cmake --build build/headless`; no binary is committed.
- Headless and headless-sanitize gates both pass with the new fixture dependency.

---
*Phase: 30-original-guest-and-literal-oracles*
*Completed: 2026-12-09*

## Self-Check: PASSED

- All five plan artifacts and this SUMMARY exist on disk.
- Task commits `6ce4d19`, `64bdb6f` and `aa9739c` are ancestors of HEAD.

