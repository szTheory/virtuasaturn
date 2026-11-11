---
phase: 06-direct-load-profile-and-sh-2-tracer
plan: "01"
subsystem: emulator-core
tags: [c17, sh-2, direct-load, workram-h, binutils, ctest]

requires:
  - phase: 02-bounded-sh-2-diagnostic-execution
    provides: Existing generic SH-2 decoder and retained diagnostic behavior
  - phase: 05-installed-consumer-and-milestone-qualification
    provides: Existing public C package and native verification baseline
provides:
  - Public profile-scoped direct-load WorkRAM-H loader and literal MOV/ADD/PC-relative MOV.L/SLEEP execution slice
  - Original SH-2 semantic tracer source with a bounded WorkRAM-H linker map, result oracles and provenance manifest
  - Offline builder that admits pinned GNU tools, ELF attributes, opcodes, raw image, linker map, bounds and reproducibility
affects: [06-02, 06-03, direct-load-profile, sh-2-tracer]

actuals:
  tokens: 16104
  tasks: 2
  commits: 4
plan_head_before: b4e4c5f892c0ad09b8933875c625bbd9090af39d
plan_head_after: fa6060cdd9c661d1751d5e605ef8a4f1426e3e02

tech-stack:
  added: [GNU Binutils sh-elf build tools, Python standard-library fixture builder]
  patterns: [bounded local subprocess capture, independent opcode and result manifest, linker-map admission]

key-files:
  created:
    - tests/direct_load_contract.c
    - tests/fixtures/sh2-tracer/program.s
    - tests/fixtures/sh2-tracer/workram-h.ld
    - tests/fixtures/sh2-tracer/manifest.json
    - scripts/build_sh2_tracer.py
  modified:
    - include/virtuasaturn/core.h
    - src/core.c
    - CMakeLists.txt
    - scripts/check.py

key-decisions:
  - "Use a separate 1 MiB direct WorkRAM-H backing with canonical/cache-through views, a 64 KiB image cap, and a 64 KiB stack; do not infer 32 MiB mirroring."
  - "Use the already-built GNU Binutils 2.47.20260726 tools offline and retain original source plus independently derived opcode/result expectations."
  - "Keep this slice scoped to direct injection; IPL, firmware, CD, peripherals, video and audio remain unavailable."

patterns-established:
  - "The fixture builder checks version, ELF, listing, raw bytes and linker map as separate observations, then rebuilds into a second output directory."
  - "Negative admission tests mutate actual tool, ELF-header, map and bounds observations and require rejection."

requirements-completed: []
coverage:
  - id: D1
    description: "Public direct-load profile with copied literal execution, bounded RAM access, isolation, refusal and legacy-compatibility checks."
    verification:
      - kind: unit
        ref: "ctest --test-dir build/native --output-on-failure --no-tests=error -R '^(direct_load_contract|profile_contract|output_capabilities|execution_contract)$'"
        status: pass
      - kind: integration
        ref: "./scripts/check.sh"
        status: pass
    human_judgment: false
  - id: D2
    description: "Original assembled tracer image, opcode inventory, linker map, software bounds and reproducible tool outputs are admitted; full fixture execution belongs to Plan 06-02."
    verification:
      - kind: other
        ref: "python3 scripts/build_sh2_tracer.py --output-dir build/native/fixtures/sh2-tracer --verify --self-test"
        status: pass
    human_judgment: false

metrics:
  duration: 37 min
  completed: 2026-11-10
status: complete
---

# Phase 6 Plan 01: Direct-load Profile and SH-2 Tracer Summary

**A new direct-load profile runs a copied literal SH-2 program, and an offline GNU toolchain builder admits the original semantic fixture and its bounded image.**

## Performance

- **Duration:** 37 min
- **Started:** 2026-11-10T16:20:46Z
- **Completed:** 2026-11-10T16:57:53Z
- **Tasks:** 2
- **Files modified:** 9

## Accomplishments

- Added `VS_PROFILE_DIRECT_LOAD`, explicit software bounds and a pointer-first atomic loader. The new profile owns an isolated 1 MiB WorkRAM-H backing with canonical/cache-through aliases, accepts a 64 KiB image below the reserved stack, and preserves existing profile behavior.
- The public test exercises profile metadata and unavailable devices, copied literal execution, guest writes, alias reads, peer isolation, failed-load atomicity, reset, loader boundaries and exact synthetic dispatch counts. Its initial supported instruction slice is MOV/ADD, PC-relative MOV.L and terminal SLEEP.
- Authored an original assembler fixture covering MOV/ADD, width-specific indirect memory, PC-relative MOV.W/L literals, signed comparisons and T, both taken and non-taken BT/BF paths, delayed BRA/BSR/JSR/RTS slots, NOP and SLEEP. Its independent expected result words include arithmetic `0x80`, signed byte/word results, big-endian composition and alias readback, comparison result `0x2a`, and subroutine/slot markers.
- Added an offline builder that uses the five pinned local GNU tools, applies explicit assembler/linker flags, and checks tool versions, big-endian ELF32 SH-2 flags, entry, sections, no relocations, exact golden opcode words, literal bytes, map symbols, image/stack/result bounds and reproducibility. Four negative controls rejected changed tool identity, ELF endian, image map and image bounds.
- The admitted image is 296 bytes at `0x06004000`, ending at `0x06004128`. Both builds produced raw SHA256 `dc9f72fcd70ce75702df583c56f5424c7449a7567af2f5c76a241cbedad1eb7a` and ELF SHA256 `8d24fcc0a1ec789c77a3c6257da7da6f78dcf44d7621c6e6b07a51b5af711c96`; all eight linker assertions passed.
- `./scripts/check.sh` passed all 13 required native checks, including `direct_load_contract`.

## RED-GREEN Evidence

- **Task 1 RED:** `direct_load_contract` reached public profile creation and failed because the new profile returned `VS_UNSUPPORTED`; the recorded CTest/JUnit evidence classified this expected behavior failure, not a missing-test or compile failure. **GREEN:** the direct profile contract and retained-profile checks passed after implementation.
- **Task 2 RED:** `python3 scripts/build_sh2_tracer.py --self-test` failed its named wrong-tool-version assertion because the scaffold accepted Binutils `2.46.1`. The TDD evidence check classified this as the expected RED. **GREEN:** the full builder admitted the assembled image and all four mutated-observation controls rejected their inputs.

## Task Commits

1. **Task 1 RED:** `4cb9c32` — public direct-load contract probe.
2. **Task 1 GREEN:** `5ae557e` — direct-load SH-2 profile implementation.
3. **Task 2 RED:** `e0e17fd` — pinned-tool identity admission probe.
4. **Task 2 GREEN:** `fa6060c` — original assembled fixture and offline admission builder.

## Files Created/Modified

- `include/virtuasaturn/core.h`, `src/core.c` — public profile/loader and private profile-scoped execution/memory behavior.
- `tests/direct_load_contract.c`, `CMakeLists.txt`, `scripts/check.py` — public contract tests, CTest registration and required-suite registration.
- `tests/fixtures/sh2-tracer/program.s`, `workram-h.ld`, `manifest.json` — original assembly, explicit linker symbols/assertions and source/tool/opcode/result provenance.
- `scripts/build_sh2_tracer.py` — bounded local build, ELF/listing/map admission, reproducibility and negative controls.

## Decisions Made

- Kept the direct profile’s public image cap at 64 KiB and the private WorkRAM-H backing at 1 MiB. Only the selected canonical and cache-through 1 MiB spans map to the same bytes; the fixture does not assume 32 MiB mirroring or hardware cache behavior.
- Reused the already-built Binutils 2.47.20260726 tree. Its source archive digest and locally verified signature fingerprint are recorded; local key trust remains `unknown`.
- Stored source citations and no manual excerpts or assets. The original source and numeric test data have no third-party input; the manifest does not grant public redistribution rights.
- Left `requirements-completed` empty because full Phase 6 CPU/bus semantics and headless evidence remain in Plans 06-02 and 06-03.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Kept legacy instruction fetch profile-scoped**
- **Found during:** Task 1
- **Issue:** An early generic fetch path could have allowed an old shared profile to fetch from the new WorkRAM-H bus.
- **Fix:** Restricted the new fetch path to the direct-load profile; legacy fetch behavior remains on its original low-memory path.
- **Files modified:** `src/core.c`
- **Verification:** Direct-load contract, existing profile/execution/shared-machine tests and canonical native checks passed.
- **Committed in:** `5ae557e`

**2. [Rule 1 - Bug] Aligned fixture-builder integration with its manifest and unittest output**
- **Found during:** Task 2
- **Issue:** The first integration run looked for artifact hashes at the wrong manifest level, and a successful unittest result exposes `testsRun` as a count rather than an iterable.
- **Fix:** Read image identity from the memory contract and return the explicit passing negative-control names.
- **Files modified:** `scripts/build_sh2_tracer.py`
- **Verification:** The exact `--verify --self-test` plan command passed with four actual-observation negative controls.
- **Committed in:** `fa6060c`

**Total deviations:** 2 correctness fixes; no scope changes.

## Issues Encountered

The assembler first rejected a duplicate failure label; the source was corrected before admission. A literal-pool review also caught that MOV.W needs 16-bit constants rather than the first halfword of a 32-bit value. The final listing and bytes confirm the intended `0x5678` and `0xff80` literals.

## User Setup Required

None. No services, downloads or package installations are required; the builder reuses the existing local tools.

## Next Plan Readiness

Plan 06-02 can now execute the admitted fixture against the generic decoder and qualify its full instruction, memory, delay-slot, fault and time contract. The build/map/listing admission here does not establish those runtime results. This plan does not establish normal Saturn boot, hardware timing, playability, firmware or media rights, or final EVID-02 completion. No protected asset or manual content was copied, and no public distribution or license clearance is claimed.

## Self-Check: PASSED

The summary and all nine plan files exist, all four task commits are ancestors of `HEAD`, and `git diff --check` passed.

---
*Phase: 06-direct-load-profile-and-sh-2-tracer*
*Completed: 2026-11-10*
