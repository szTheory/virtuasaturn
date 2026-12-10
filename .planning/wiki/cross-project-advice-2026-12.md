# Cross-project emulator advice — verified takeaways (2026-12)

**Source:** owner-supplied cross-project advice dated 2026-12-09, from a read-only review of ~20 sibling emulator projects and the shared LibFuturo contract. It is dated input, not authority. This page records what VirtuaSaturn checked, what it adopted, and what it rejected. No sibling code was copied and no private path is recorded.

**Verification:** five read-only lenses against HEAD `34ae71f` on 2026-12-09: tests/oracles, process cost, visible result, LibFuturo fit, and timing/hygiene. No build, test, app, hardware or protected asset was used. The lenses are in [`research/v1.7-scope/advice/`](../research/v1.7-scope/advice/). Where a claim was not independently checked, this page says so.

## Headline finding

The gap between passing tests and what a human can see is real here: the machine publishes full frames and PCM, but no developer-runnable command emits a frame artifact; the only producers are test-only. A bounded headless PPM (and optional profile-5 WAV) from an existing original guest is achievable now without native authority or protected assets. A real unmodified commercial program is **not** achievable now: it needs a firmware/IPL or disc boot route, which remains an explicit owner stop.

## Dispositions

### Already satisfied (do not re-add)

- Independent oracles, copy-tree mutant ladders, pinned `objdump` decode and host-compiled kernels already break the single-author loop for tile/audio/CPU; the limit ("sensitivity, not correctness") is already stated. The blanket "tests prove only what their author imagined" is stale for those areas.
- Claim ladder and unobserved-boundary records exist in `docs/qualification.md` and `docs/graphics-profile.md`.
- Negative controls generally prove their cause (owning assertion/case, not just nonzero exit).
- Bounded deadlines and byte-identical-output regression checks exist; a human real-time/FPS target is premature for a headless synthetic-time machine.
- One branch, one worktree, no unmerged phase branches; `branching_strategy: none`. Merge/rename/worktree advice is not applicable.
- LibFuturo's S16 audio, one content span, compiled-in profiles and no-stable-ABI stance match the project's existing understanding.

### Adopt (bounded, into v1.7)

1. **Visible result first.** A build-tree-only headless `--frame` path that runs an existing original guest on profile 7 and writes a bounded PPM (<=215,040 B) under `build/`, with a wrong-pixel and truncated-frame control. Optional profile-5 WAV. This is observability, not capability, and proves the frame copy is visible, not that the emulator is right.
2. **Fault stage + bounded history.** Add a `fault_stage` enum and a fixed-size (8-entry) fault-event ring with a getter; print it in headless JSON. Keep the existing first-fault fields unchanged. Harm: if stage is merely re-derived from `fault_kind`, it adds no information; a public ring grows the result and can perturb bounds. No allocation, no guest-data logging.
3. **Gate the harness self-tests.** Register `launch_guard_scan.py --self-test` and a harness scan in the headless gate; port the tile ladder's compile-failure control to the profile-6 mutant ladder. Headless only, so the 58 s canonical deadline is untouched.
4. **Process brakes.** Split `STATE.md` into an <80-line current page plus archived history; stop hashing planning prose (`ROADMAP`/`PLAN`/`SUMMARY`) into `covered_digest` (keep a separate immutable plan hash); replace numeric attempt quotas with a diagnosis-bounded stop; record an opaque run UUID + commit SHA + measured elapsed beside gate/timeout records. Target bookkeeping below 45% of commits.
5. **LibFuturo fit refresh (docs-only).** Replace the all-Unknown table in `docs/libfuturo-fit.md` with current pinned-header evidence and keep the adoption gate. Raise extension requests (RGB555 video, Saturn time unit, richer input, multi-span/disc media) without adopting a dependency.
6. **Time-unit versioning.** Add a `time_model_version`/policy id and one per-profile tick→frame table in `docs/api-contract.md`; do not rename `diagnostic_ticks` or change any digest.
7. **Two-process digest replay + one-byte mutation twin** (already scoped in `ROUTE-D-DETERMINISM.md`), labelled determinism evidence, never hardware truth.
8. **Build hygiene.** Prune stale `build/` directories (~2.1 GB), keeping `build/headless` and the SH toolchain unless rebuild steps are re-recorded. Refresh `STATE.md` to HEAD and fix dead links. Pushing the unpushed docs commit requires owner approval (see below).

### Adapt

- **"End every milestone with something a human can see and hear"** — a PPM plus optional WAV from an original guest, not a commercial game.
- **"Frame-granular, one mask"** — true for LibFuturo's real cores, not universal; synthetic steps and a NES tick unit exist. The missing item is a Saturn clock unit.
- **"Snapshots missing"** — false for LibFuturo (capture/restore exist); true for VirtuaSaturn, whose four persistence calls return `VS_UNSUPPORTED`.
- **"Colour codes missing"** — false; `INDEX8` is raw colour-number bytes. RGB555/RGBA/YUYV are genuinely absent.
- **"Cap repo-check code at ~10% of source"** — the check driver is already 7.0%; cap the driver, not the oracle/fixture harness.
- **"Record a run ID beside timeouts"** — use an opaque UUID plus SHA and elapsed; do not embed host paths.
- **"Owner-local diagnostic lane"** — local authored runs labelled `evidence: none` are already permitted; protected assets, hardware, native/AppKit and publication remain banned. A lane may inform a decision but cannot be cited as qualification evidence.

### Reject / stale / wrong for this project

- **"Real unmodified program in a real host in week one"** — blocked by boot/firmware/CD rights and the native-authority decline. An original game was human-played through AppKit in v1.1/v1.2; that route is currently unauthorized.
- **"Phases past ~15 plans"** — max is 10 here.
- **"Cap real-host test code at ~300 lines"** — already ~4,901 lines and no new native code is authorized; applying it retroactively would delete coverage.
- **"One squash PR + release per phase"** — the project commits directly to local `main`, with no PR/tag/release process.
- **"Freeze the state format once"** — no state format exists; snapshots/backup are deliberately unsupported. Do not invent one ahead of a durable-save requirement.
- **"Set a real-time target early"** — premature for a headless synthetic-time machine; set it when host admission/live playback is scoped.
- **"Bus/DMA seams"** — neither a bus nor SCU DMA is modelled, so external-oracle work there is not applicable yet.
- **"Each bookkeeping failure spawns a prerequisite plan"** — only four prereq commits and two gate/floor phases; the pattern is not per-failure.

## Owner decisions still open

1. **Push the unpushed docs commit** (`34ae71f`) to the existing origin. No explicit routine-push stop exists, but practice treats push/tag/release as owner-gated. Recommend: approve a docs-only push; no tag or release.
2. **LibFuturo adapter direction and licensing posture.** A thin adapter on a public synthetic fixture would prove contract expressiveness, not play or hardware timing, and creates a source-pinned cross-repo dependency. Recommend: docs-only fit refresh in v1.7; timebox an adapter spike after, only with an owner direction.
3. **A real unmodified program / boot route** remains gated on rights, firmware/disc authority and native authority. Recommend: keep it on the long-term ladder, not v1.7.

## Where this lands in v1.7

Adopted items 1-8 are folded into the v1.7 scope: Phase 32 (boundary, process brakes, determinism floor, LibFuturo fit refresh), Phase 33 (visible frame artifact), then the indexed-sprite and priority phases. See [v1.7 scope synthesis](../research/v1.7-scope/SUMMARY.md).

## Provenance

Owner-supplied cross-project advice, 2026-12-09 (read-only sibling review; nothing built or run). Verified by five read-only lenses at HEAD `34ae71f` on 2026-12-09. Not verified: sibling projects' current state, any hardware claim, any claim requiring a build or protected asset. Confidence: HIGH for repo observations; MEDIUM for cross-project generalizations.
