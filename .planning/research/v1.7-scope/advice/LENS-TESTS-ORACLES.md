# Lens — tests, oracles, fault logs

**Prepared:** 2026-12-09 | Basis: HEAD `34ae71f`, read-only; no build/test/app/asset fetch. Labels: [S] source fact, [O] repo observation, [I] inference.

## Claim-by-claim

1. **"Tests prove what their author imagined; a shared misreading passes every gate."**
   - [O] ALREADY SATISFIED in awareness and mostly in structure. The repo already names the limit: "the mutant ladder proves sensitivity, not correctness" (`.planning/research/v1.7-scope/ADVERSARIAL.md:76`).
   - [O] Tile and audio expectations come from independent Python oracles that share no code with the emulator, contract or runner: `tests/fixtures/original-tile-game/oracle.py:1-19` ("imports only argparse... shares no code..."), with a mutating self-check (`:358-366`, `:396`). `tests/fixtures/audio-*/oracle.py` follow the same pattern.
   - [I] ADAPT, not ADOPT: the blanket claim is stale for tile/audio/CPU, but still true for unpinned model-policy graphics rules (priority tie, flip anchor, CRAM write point).

2. **"CPU vectors are best-covered."**
   - [O] ALREADY SATISFIED on breadth: all 65,536 words x profiles 1-5 (`tests/cpu_classification_contract.py:1-20`), a pinned GNU objdump decode oracle (`tests/sh2_decode_oracle.py:2-14,47-49`), and host-sanitizer-compiled kernels as the arithmetic oracle (`tests/kernels/README.md`).
   - [O] Caveat: `classification.json` is a self-recorded baseline; its only negative control flips its own digest (`tests/cpu_classification_contract.py:82-95`). That proves comparison sensitivity, not CPU semantics. Real external coverage is decode (objdump) and C arithmetic (host cc), not an external SH-2 semantics suite.
   - [I] ADAPT: keep the CPU oracle, but do not cite "best-covered" as external correctness.

3. **"Human-visible bugs live at bus/DMA/interrupt/device seams."**
   - [O] ADAPT. Interrupt and device seams are covered: SCU/raster contract textual-includes production TUs (`tests/scu_raster_contract.c:4-9`), tile plane/CRAM seam (`tests/tile_plane_contract.c:7-8`), audio slot/access contracts.
   - [O] Bus and SCU DMA are **not modelled**: `VS_RASTER_NOT_MODELLED_SCU_DMA` (`include/virtuasaturn/core.h:245`); no bus model in `src/`. External-oracle work there is NOT APPLICABLE until a model exists.
   - [I] Reframe the advice as "seams that exist", not "bus/DMA", for this milestone.

4. **"Use external oracles at the seams and a claim ladder."**
   - [O] ALREADY SATISFIED at current seams. External: pinned objdump (above); host-sanitizer kernels; Renesas SH-2 manuals cited for exception vectors (`tests/kernels/README.md`, Profile-6 guest proof section).
   - [O] Claim ladder exists: `docs/qualification.md:217-240` ("Matching words/hashes or another emulator's result do not establish independent hardware truth"), `:2327-2367` (Unobserved boundaries), and a literal Proves/Cannot-prove table in `.planning/research/v1.7-scope/ROUTE-D-DETERMINISM.md:29-40`. `docs/graphics-profile.md:317-320` states "synthetic model behavior, not scanout or hardware timing."
   - [I] ADOPT only as a pre-freeze requirement for the new v1.7 priority/palette oracle; it is already the house style.

5. **"Every fault log should carry first-fault PC/opcode/stage and keep the last N events."**
   - [O] PARTIAL. `vs_advance_result` carries `fault_kind`, `fault_pc`, `fault_opcode`, `fault_address`, three valid flags, and `fault_cpu` (`include/virtuasaturn/core.h:151-165`). `record_fault` overwrites one slot (`src/core.c:540-554`); advance stops at the first fault (`src/core.c:2086-2089`); headless prints one fault object (`src/headless.c:454-477`).
   - [O] **No stage/substage field** (no fetch/decode/execute/memory/device or graphics-job stage). The closest is `vs_graphics_work_info.job` (`core.h:218-226`), not attached to the fault. Device category is inferable from `fault_kind`; graphics faults clear `fault_pc_valid` and set `fault_device` internally (`src/core.c:1341-1345,2100`).
   - [O] **No event history / last-N ring.** No fault history in `src/` or `include/`.
   - [I] ADOPT (bounded): add `fault_stage` enum + a fixed-size `vs_fault_event` ring (e.g. 8) with a getter; keep the existing first-fault fields unchanged for compatibility.

6. **"Treat the harness as code under test."**
   - [O] MOSTLY SATISFIED: `qualification_evidence_contract.py` unit-tests the validator; oracles have `--self-check`; fixture builders run `--verify --self-test` (`CMakeLists.txt:222,247,267,286,445,540,595,621`); mutant ladders are copy-tree harnesses (`tests/tile_mutant_contract.py:1-20`).
   - [O] GAP: `tests/launch_guard_scan.py` has a self-test (`:184-191`) but is **not registered as a CTest and not invoked by `scripts/check.py`**; it appears only in the identity manifest (`scripts/check.py:459`). Its guard pass is manual, per phase plans.
   - [I] ADOPT: register `launch_guard_scan.py --self-test` (and a scan over the harness scripts) in the headless gate.

7. **"Negative controls must prove their cause, not only nonzero exit."**
   - [O] LARGELY SATISFIED. Tile mutant ladder requires the owning TAP case, not just failure (`tests/tile_mutant_contract.py:281-297`); profile6 requires the owning assertion text (`tests/profile6_mutant_contract.py:303-305`); audio self-check requires an exact predicate (`tests/audio_oracle_self_check.py:141-148`); CPU control requires rejection of profile 3 specifically (`tests/cpu_classification_contract.py:82-95`).
   - [O] GAP: `profile6_mutant_contract.py` has no compile-failure control, while `tile_mutant_contract.py` does (`:150,281-297`). `profile6_mutant_contract.py:241` raises `compile_failed` as a failure, but nothing proves a non-compiling mutant can never be scored as a pass.
   - [I] ADOPT: port the compile-failure control to the profile-6 ladder.

8. **"Mocks must not share constants with implementation."**
   - [O] SATISFIED where it matters: independent oracles duplicate formulas as authored literals (tile `oracle.py:30-52`), and the audio reference lives test-side (`tests/audio_reference.h`).
   - [O] White-box contracts deliberately include production code (`tests/scu_raster_contract.c:4-9`; `tests/tile_plane_contract.c:8`); the mutant ladders exist precisely to compensate. This is an accepted exception, not a mock.
   - [O] One shared-constant expectation: `tests/execution_overflow.c:433` uses `VS_DIRECT_LOAD_STACK_TOP` (defined `core.h:15`) as the expected fault address, and `:403-405` constructs a `vs_guest_fault` literal, pinning internal layout. Public API constants are legitimate; internal struct literals are the sharper coupling.
   - [I] ADAPT: flag production constants used in *expected* positions in new tests; do not ban public API constants.

## Top bounded adoptions

1. **Fault stage + bounded history (highest value).** Add `fault_stage` and an 8-entry ring with a getter; print it in headless JSON. Harm: if stage is merely re-derived from `fault_kind`, it adds no information; a public ring grows the copied result and can perturb determinism/bounds. Keep it fixed-size, no allocation, no guest-data logging.
2. **Gate the harness self-tests.** Register `launch_guard_scan --self-test` and add the profile-6 compile-failure control. Harm: source-scan self-tests give false assurance about runtime behavior; adding processes to the canonical gate risks the 300 s/58 s budgets and load sensitivity — run headless only.
3. **Two-process replay + one-byte mutation twin** (already scoped in `ROUTE-D-DETERMINISM.md:29-40`). Harm: a twin that shares the same harness can pass together and will not catch a shared misreading; label it determinism evidence, never hardware truth.
4. **External-oracle boundary for hardware truth.** The only rights-clean hardware oracle is owner-captured traces/measurements (no protected ROM/asset). GNU objdump and host-compiled kernels are already external and sufficient for decode/arithmetic. Harm: presenting an emulator or a public ROM as "hardware-verified" would launder model policy into source; rights exposure if any protected asset is fetched.
5. **Expectation-source lint (bounded).** Scan new tests for expected values taken from `src/` internals; allow `include/` public constants. Harm: false positives on legitimate API contract constants (`VS_DIRECT_LOAD_*`) and pressure to duplicate values, which reduces readability.

## Judged stale or wrong

- **Stale:** "tests prove only what their author imagined" is overstated for this repo — independent Python oracles, copy-tree mutant ladders, pinned objdump and host-compiled kernels already break the single-author loop. It remains valid only for unpinned model-policy rules (priority tie, flip anchor, CRAM write point).
- **Overstated:** "CPU vectors are best-covered" — breadth is real, but the main baseline is self-recorded and its control only proves digest sensitivity.
- **Not applicable here:** "bus/DMA seams" — neither a bus nor SCU DMA is modelled (`core.h:245`).
- **False as stated:** "every fault log ... keep the last N events" — there is no fault log, only one first-fault slot per advance.
- **Stale gap:** "negative controls prove their cause" is implemented, but profile-6 lacks the tile ladder's compile-failure control.

## Provenance

Read `include/virtuasaturn/core.h`, `src/core.c`, `src/headless.c`, `docs/qualification.md`, `docs/graphics-profile.md`, `tests/{tile_mutant_contract.py,profile6_mutant_contract.py,audio_oracle_self_check.py,cpu_classification_contract.py,sh2_decode_oracle.py,scu_raster_contract.c,tile_plane_contract.c,execution_overflow.c,launch_guard_scan.py}`, `tests/fixtures/original-tile-game/oracle.py`, `tests/kernels/README.md`, `scripts/check.py`, `CMakeLists.txt`, and `.planning/research/v1.7-scope/{ROUTE-D-DETERMINISM.md,ADVERSARIAL.md}`. No build, test, app, fetch or source edit ran.
