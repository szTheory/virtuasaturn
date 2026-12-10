# Emulator lessons from sibling projects (2026-12)

**Purpose:** Distilled, provenance-tagged lessons from the owner's other emulator and API projects that bear on VirtuaSaturn's next milestones. Not a spec and not a source of record. Re-read the cited files before turning a lesson into a requirement.

Label key: `[O]` observed in the cited project, `[I]` inference/recommendation for VirtuaSaturn, `[U]` unknown. Provenance is `project:repo-relative-path` (or a short commit) inside `~/projects`.

## Determinism and the time model

- `[O]` Determinism is enforced mechanically, not by convention: a lint bans host clock/entropy/file/stdio/malloc/thread/env names, floats, TLS, atomics, inline asm and file-scope mutable state, and a second pass rejects writable sections and undefined host symbols, forcing all state into a caller-owned instance. `[tendies64:tools/lint/core-lint.sh, tools/lint/rule*]`
- `[O]` The time unit and its mapping are published explicitly (`ticks_per_retired`, model version; retired instructions are not cycles) and the version bumps when the mapping changes. `[gamecubicle:docs/homebrew-vi-profile.md, tendies64:docs/profile-limits.md]`
- `[O]` Capabilities arrive as new named profiles; older profiles keep identical behavior and digests. `[gamecubicle:README.md, tendies64:.planning/PROJECT.md]`
- `[O]` Determinism is proven by replaying identical input in two fresh OS processes (and on every platform) and comparing full frame/PCM/state digests, with a one-byte mutation twin proving the check can fail. `[gamebloke:tests/determinism.cmake, nesturbator:tests/runner/hashes.txt]`
- `[O]` Drive input, frame boundaries and checkpoints from one master timeline, not a completed-frame counter: the counter stops advancing while the display is disabled and drifts. `[gabbaboy:.planning/context/LESSONS.md GB-GAME-006]`
- `[I]` VirtuaSaturn should keep the synthetic dispatch tick, the raster tick and the SH-2 instruction budget as three explicitly named, versioned units. The dual-CPU scheduler and VDP2 raster cadence are where nondeterminism will first appear.

## Interrupts and same-tick ordering

- `[O]` Model interrupts as a device-edge *captured* request plus a separate instruction-boundary *poll* latch, define the same-timestamp ordering, and serialize/replay both. IRQ latency after CLI/SEI/PLP/RTI and NMI hijack during BRK/IRQ are the concrete failure cases. `[nesturbator:docs/api.md, commits 45a078d/a64c23f]`
- `[O]` Model pending status, enable mask and edge detection separately: output is `F AND IE`, a status read clears `F`, an unchanged asserted level must not re-trigger NMI, and the flag, edge and frame publication occur at distinct guest ticks. `[colecoloco:docs/native-api.md]`
- `[O]` Declare same-tick event order instead of inheriting C evaluation order: ties by `(tick, priority, sequence)`, timer-bank work before a same-tick CPU poll, PIT before video before serial, and a CPU write affecting only later pixel samples. `[jaggywar:docs/av-diagnostic.md, lynxplosion:docs/timers-interrupts.md]`
- `[O]` Name each timing model as a versioned policy identity so adding a bus/video model is an explicit opt-in that never reinterprets old results. `[lynxplosion:docs/bus-video-policy.md]`
- `[I]` Pin the SH-2 IRQ sampling point, the VDP2 raster event point and the CRAM/VRAM write-effective point with before/on/after boundary tests before v1.7's per-dot priority lands.

## Video, VDP2, CRAM and tile planes

- `[O]` Compose per scanline from live VRAM/palette RAM with an explicit order (backdrop -> sprites -> fixed plane), and keep `render_frame` a pure observation that never advances time. `[glueyneo:src/instance.c]`
- `[O]` Palette state is first-class: selected bank, shadow bit and palette-word control bits are stored, validated, serialized, and only then converted to RGB. `[glueyneo:src/instance.c]`
- `[O]` Capture palette state at the exact row boundary and prove it with a mutation; pens are high-nibble-first, and a `palette_boundary` fault control skips the first row's snapshot to catch an off-by-one latch. `[lynxplosion:docs/video-input.md, docs/video-faults.md]`
- `[O]` Document the exact bitfield and expand by bit replication; use nontrivial colours in tests because a channel swap or width error passes on black/white fixtures. `[jaggywar:docs/av-diagnostic.md]`
- `[O]` A valid frame must be a newly completed frame committed atomically; return explicit not-ready/unsupported instead of relabeling old pixels, and validate every source/header/destination before committing. `[jaggywar:docs/av-diagnostic.md, colecoloco:docs/native-api.md]`
- `[O]` Validate device invariants on snapshot restore, not just a checksum (reject non-canonical palette bytes; re-check aggregate debt bounds). `[lynxplosion:docs/snapshot-video.md]`
- `[I]` The CRAM seam already returns typed refusals and publishes atomically; the next gaps are the scanline-boundary palette snapshot, the exact BGR bitfield tests, and a v1.7 priority tie contract.

## Audio

- `[O]` Make audio samples absolute guest-tick ordinals with a fixed lattice; device/timer work precedes emission, emission precedes CPU grants, half-open boundaries defer work, and consumers copy PCM immediately after each advance. `[lynxplosion:docs/audio.md, colecoloco:docs/gem-grid.md]`
- `[O]` Derive audio capacity from worst-case CPU/Z80/YM/converter remainders with an exact rational resampler; size buffers from worst case, not averages. `[glueyneo:src/sdk_private.h]`
- `[O]` Reserve worst-case PCM capacity before an indivisible instruction, return a distinct output-full status treated as continuable, and never drop or reorder required frames. `[gabbaboy:docs/audio-and-playback.md]`
- `[O]` Audio scale bugs survive synthetic kernel tests and get frozen into digests; probe real content and count pre-filter clipped samples before re-blessing a digest. `[gabbaboy:LESSONS GB-AUDIO-001]`
- `[I]` The future 68K/SCSP work should define the sample lattice and the worst-case FIFO before implementing slots, not after.

## Media, fixtures and rights

- `[O]` Treat firmware/cartridge/disc bytes as bounded untrusted input with no silent route fallback: exact sizes, header/entry validation before transfer, copy before create returns, borrowed spans valid only for the call, and never let a diagnostic shim satisfy a normal-boot request. `[colecoloco:docs/supported-behavior.md, jaggywar:docs/native-contract.md]`
- `[O]` Build fixtures with independent emitters and hand-derived oracles; the emitter must not link the core or compute expectations by running the emulator; each asset/tool/image/expected result gets its own provenance and rights ledger with no committed BIOS/ROM. `[jaggywar:docs/diagnostic.md, colecoloco:fixtures/README.md]`
- `[O]` A digest proves byte identity, not redistribution rights; admit each fixture through a manifest with explicit repository/public-CI permissions, full source revisions, per-file digests and an immutable admission commit. `[gabbaboy:docs/fixture-admission.md]`
- `[O]` Generated guest code is build output: never hand-edit it; fix the generator/metadata; keep ROM-derived content out of the repo and caches; hash guest state separately from presentation. `[earthbound-recomp:CLAUDE.md, docs/adr/0001, docs/adr/0002]`
- `[I]` The Saturn CD-block and retail-boot work should adopt the untrusted-input and rights-ledger patterns before any disc path is attempted.

## API and host boundary

- `[O]` One canonical machine per core behind an opaque, host-owned instance with serialized synchronous calls and a queried profile record carrying every bound and capability, not ambient global configuration. `[libfuturo:docs/contract.md LC-LIFE-01]`
- `[O]` Bound guest work in declared units, report requested/actual/cumulative separately, never present it as host elapsed time, and declare exact rational cadence or `0/0`. `[libfuturo:docs/contract.md LC-TIME-01]`
- `[O]` Input is a pending logical mask sampled once at the declared boundary; zero work must not sample; physical mapping stays in the host. `[libfuturo:docs/contract.md LC-INPUT-01]`
- `[O]` Outputs are host-owned, disjoint, formatted spans with stride/extent/capacity/produced counts, published only when complete; raw index/shade values stay separate from host palette policy. `[libfuturo:docs/contract.md LC-OWN-01]`
- `[O]` Replacement is expressed through load: success resets pending input/history/halt only after native success; a rejected load preserves the session; console Reset is guest input, not a host reset. `[libfuturo:docs/contract.md LC-LOAD-01]`
- `[O]` Status names alone are insufficient; each profile defines per-result postconditions and distinguishes malformed, unsupported, bound-exceeded, short-capacity and allocation failure, with preflight rejects leaving state and caller buffers untouched. `[libfuturo:docs/contract.md LC-ERROR-01]`
- `[O]` Treat the surface as an experimental source API, not a stable ABI: sized records, explicit rebuild-on-change, no cross-compiler layout promise. `[libfuturo:docs/contract.md, commit f13f3a8]`
- `[O]` A real Saturn profile needs its own composite topology and policy: dual SH-2 clocks, VDP1/VDP2 and field/interlace, SCU DSP, CD-block media identity/extent, SMPC and cartridge/backup slots, region plus 50/60 Hz cadence, and an explicit RTC/host-time nondeterminism policy. `[libfuturo:docs/contract.md LC-TIME-01; console-ecosystem:research/local/virtuasaturn-bootstrap-review-2026-11-09.md]`
- `[I]` Do not flatten CD tracks, dual-CPU timing or VDP2 raster semantics into LibFuturo's generic span/frame API; distinguish API gap, core capability and host policy, and prove the boundary with a real core plus installed consumer.

## Verification, mutants and claims

- `[O]` Land the independent oracle and its literal vectors in an ancestor commit of the first implementation, enforce that order, and amend a wrong model only in a labelled model-amendment commit. `[gamecubicle:.planning/LESSONS.md, tendies64:.planning/RETROSPECTIVE.md v1.3]`
- `[O]` Prove every test can fail: run an unmutated control first, plant mutants for each guard, count a build error or timeout as "not detected", and add a completeness flip test because a self-consistent digest cannot see an absent behaviour-bearing member. `[gamecubicle:.planning/LESSONS.md, tendies64:.planning/RETROSPECTIVE.md v1.2]`
- `[O]` Pin per-row hashes rather than one whole-manifest hash: a whole-file pin couples every row edit to approval and hides which member changed. `[tendies64:.planning/RETROSPECTIVE.md v1.1]`
- `[O]` Bind claims to an exact test-inventory hash and fail closed: any inventory change stales a claim; missing/duplicate/unexpected/skipped records fail; copied-source mutation controls exit exactly once at their named assertion. `[lynxplosion:docs/claims/claim.template, colecoloco:docs/verification.md]`
- `[O]` Evidence distinguishes pass/fail/skipped/unsupported/unknown, retains failures, and fails closed on missing or zero-assertion lanes; pair hashes with semantic predicates. `[glueyneo:docs/evidence-schema.md]`
- `[O]` A claim matrix with per-cell evidence files and explicit deferral is more honest than prose support claims; structural proof is not end-to-end proof. `[rendro:guides/viewer_evidence.md]`
- `[I]` Phase 31's mutant ladder should count compile failures and timeouts as "not detected", and the milestone audit should use per-row digests plus a completeness check.

## CI, build identity and process

- `[O]` One local entrypoint must equal the CI gate exactly, with a parity guard that fails when the workflow matrix and lane registry drift; cheap preflight before any compile. `[earthbound-recomp:scripts/ci.sh, scripts/check-workflow-parity.sh; tendies64:scripts/gate.sh]`
- `[O]` Make build identity a path/timestamp-free digest over production inputs, require a single-config generator when build type is part of identity, and pin deterministic archiver/index behavior. `[tendies64:core/CMakeLists.txt, CMakePresets.json]`
- `[O]` Treat a test at ~75%+ of its timeout as a defect, set caps near 1.5x the slowest observed pass, never retry to absorb slowness, and avoid path-filtering required workflows (a skipped required check stays pending). `[gamebloke:docs/verify.md, .github/workflows/ci.yml; gabbaboy:GB-CI-012]`
- `[O]` CI is fail-closed: unknown/unclassifiable diffs select every job, matrix parallelism is bounded, action SHAs are pinned, PR tokens are read-only, and one aggregate check is required. `[glueyneo:.github/workflows/ci.yml]`
- `[O]` Enforce the core/host boundary twice (CMake link graph plus an include/symbol scan) because a header-only SDL/filesystem/chrono dependency compiles until the first call. `[earthbound-recomp:scripts/check-layer-boundaries.sh, tendies64:scripts/check-host-isolation.sh]`
- `[I]` The public repo's Linux CI currently builds only the core because the fixtures need the local sh-elf toolchain. A fail-closed toolchain-cache job is the next CI step if Linux coverage matters.

## What to apply next (recommendations, `[I]`)

1. **v1.7 (indexed sprites + per-dot priority):** write the priority/tie contract and the same-tick event order before implementing; add boundary tests for CRAM/VRAM writes and the raster sample point.
2. **Determinism hardening:** add the two-process digest replay and a mutation twin; add a no-mutable-globals audit to the headless gate; name and version the time units.
3. **Audio/media:** define the sample lattice, worst-case FIFO, untrusted-media admission and a rights ledger before the 68K/SCSP or CD-block work.
4. **API:** keep the Saturn profile's own topology; do not flatten tracks/dual-CPU/raster into a generic span API; keep the experimental source-API stance.
5. **Verification:** count compile failures/timeouts as not-detected in the mutant ladder; use per-row digests and a completeness flip test in the milestone audit; bind claims to the test inventory.

## Provenance

Inputs: read-only surveys of `gamebloke`, `gabbaboy`, `nesturbator`, `gamecubicle`, `tendies64`, `earthbound-recomp`, `recomp-game`, `jaggywar`, `lynxplosion`, `oddytwo`, `colecoloco`, `glueyneo`, `console-ecosystem`, `rendro` and `libfuturo` on 2026-12-09; plus VirtuaSaturn's own `.planning/RETROSPECTIVE.md`, `AGENTS.md` and `docs/qualification.md`. Confidence: MEDIUM for cross-project patterns (single-reader summaries, not re-run); the cited files are the primary source. No sibling code was copied and no private path is recorded. Update in place when a cited project changes materially.
