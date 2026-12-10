# Lens — timing, persistence, performance, git hygiene

**Prepared:** 2026-12-09 | Read-only verification of owner-supplied cross-project advice (dated 2026-12-09) against VirtuaSaturn at HEAD `34ae71f`. Labels: [S] source fact, [O] repo observation, [I] inference. The advice is unverified input; findings below are the project's own check.

## Claim classification

1. Decide time/bus granularity and persisted formats before layering devices — **ADAPT.** Granularity is decided and documented but one counter is conflated and unversioned; persisted format is deliberately absent, not undecided.
2. ABI / behaviour revision / state-format as three separate versions; freeze state format once — **ADAPT** for separation; **DISAGREE** with freezing now (no state format exists; freezing would be premature).
3. Performance is a correctness bar for a human — **ALREADY SATISFIED** in the regression sense (byte-identical outputs + deadlines), but **DISAGREE/ADAPT** on "for a human": no human-facing real-time bar exists.
4. Set a real-time target early — **ADOPT but PREMATURE** for a headless synthetic-time machine; justified only when host admission/live playback is scoped.
5. Git hygiene — push **ADOPT**; merge/rename/worktrees **NOT APPLICABLE**; build prune **ADOPT**; README/STATE consistency **ADOPT** (STATE drift exists).
6. Push/merge authority — **ADAPT**: no explicit routine-push stop, but practice records "no push" and owner-gates publication/visibility; confirm before pushing. Merging is N/A.

## Time units and frame mappings

- [S] Dispatch tick: `diagnostic_ticks` (`src/core.c:52`); one tick per attempted instruction including delay slot/fault/SLEEP (`docs/api-contract.md:26`). Budgets 4096/call (`include/virtuasaturn/core.h:9,12`).
- [S] Raster: 263 lines x 1024 ticks = 269,312 ticks/frame; HBlank tick 768, VBlank-in line 224, VBlank-out line 262 (`src/scu.h:21-28`; `docs/api-contract.md:924-927`).
- [S] Audio: 512 ticks/frame, FIFO 256, read 256, 8 frames/advance (`core.h:38-44`; `docs/audio-profile.md:9,24-26`).
- [S] Graphics device units: 1/tick, 4096/call, 468,992/transaction (`core.h:26-35`); surface 512x256, visible 320x224 (`src/core.c:686-687`).
- [S] Video frame id: profile 3 = `ticks/1024` (`src/core.c:18,439`); profiles 4-7 = `++` per composition (`src/core.c:1384-1389`) — same public field, two meanings.
- [S] Host audio 44,100 Hz is a playback label only; no resampling, unpaced, "underruns by design" (`src/host/macos/audio_sink.h:29-30,50`; `docs/audio-profile.md:89`).
- [O] No versioned time policy: three `*_TIME_SYNTHETIC = 0` enums with no version/policy id (`core.h:191,236,310`). No single published per-profile tick→frame table; mappings are scattered prose.
- [I] ADOPT cheapest part: add a `time_model_version`/policy id beside the enums and one tick→frame table in `docs/api-contract.md`. Harmful if it renames `diagnostic_ticks`, changes any profile digest, or implies hardware timing.

## Persisted formats and version separation

- [S] No persisted machine state: backup/snapshot calls return `VS_UNSUPPORTED`; header says no format exists (`core.h:432-441`; `core.c:300-315`).
- [S] ABI stance: source-level API, no stable binary ABI promised (`core.h:72`; `README.md:98`; `docs/api-contract.md:44,291`).
- [S] Behaviour identity = named profiles; older profiles keep identical behaviour/digests (v1.7 SUMMARY conditions; `.planning/wiki/emulator-lessons-2026-12.md:10-12`).
- [O] ABI, behaviour revision and state-format are not three separate version numbers; only JSON report `schema_version` fields exist (`src/headless.c:498,772`; `src/sh2_run.c:310`). This is consistent, not a defect.
- [I] ADAPT: keep the three concerns distinct, but do not freeze a state format now — none exists and snapshot work is explicitly out of scope. Record profile-id→behaviour/digest preservation instead.

## Performance

- [S] No real-time/FPS target; host audio is unpaced best effort (`docs/audio-profile.md:89`).
- [S] Performance is a correctness/regression bar only: five-guest throughput table with byte-identical digests, explicitly "measurement only, no speed claim" (`docs/qualification.md:1655-1672,2020-2044`).
- [S] Bounded deadlines: 300 s headless, 58 s canonical, 40 s installed / 45 s CTest, 15 s CTest default (`docs/qualification.md:1206-1222`; `.planning/STATE.md:52`).
- [O] Last measured: plain headless 6.039/300 s; focused sanitizer 7.18 s; installed 5.967/16.434 of 40 s; copy 219,609/262,144 B (`.planning/STATE.md:52`).
- [I] ADAPT/DISAGREE with "set a real-time target early": premature for a headless synthetic-time machine. Set a host-visible target only when host admission/live playback is scoped; keep the current bar (byte-identical outputs + bounded deadlines).

## Git hygiene

- [S] Remote: `origin https://github.com/szTheory/virtuasaturn.git` (`git remote -v`).
- [S] 1 unpushed commit: `34ae71f chore: commit v1.6 phase archive move` — docs-only, 33 files, 102 deletions (`git log origin/main..HEAD`; `git show --stat HEAD`).
- [S] Branches: only `main` + `origin/main`; no unmerged phase branches; no tags; no stashes. `.planning/config.json` `branching_strategy: "none"`.
- [S] Worktrees: one — nothing to prune.
- [S] `build/` = 2.5 GB; largest stale dirs `research-sh2-gcc` 1.6 GB, `research-sh2-toolchain` 508 MB, many `phase20-*` dirs dated 2026-12-01.
- [S] STATE drift: `state_head: b868c82` vs HEAD `34ae71f`; links deleted `.planning/REQUIREMENTS.md` (`.planning/STATE.md:24,43`; removed in `9fdbd6d`); `milestone_name` says "in progress" while status/body/PROJECT/ROADMAP say complete. README "51 tests" matches RETROSPECTIVE v1.6; STATE:297's "44->46" is a historical Phase 27 record.
- [I] ADOPT: push the docs commit, refresh STATE (state_head, dead links, status), prune `build/`. Merge/rename branches and prune worktrees are NOT APPLICABLE.

## Authority for push/merge

- [S] AUTONOMY explicit stops: first publication, repository visibility, license, release channel (`.planning/AUTONOMY.md:341`); no routine-push rule. Practice records "No tag or push was created" repeatedly (`.planning/STATE.md:36`; ROADMAP).
- [I] Pushing a docs commit to an already-existing origin is not a listed stop, but project practice treats push/tag/release as owner-gated; obtain owner approval before pushing. Merging is N/A.

## Top actions

1. Version the time units + publish one tick→frame table (docs+enum only). Harm: renames the tick counter, changes digests, or claims hardware timing.
2. Refresh STATE.md to HEAD and push `34ae71f` with owner approval. Harm: pushing without authority, or writing claims beyond headless evidence.
3. Prune `build/` stale dirs (~2.1 GB), keeping `build/headless` (the QUAL-03 reference tree) and the SH toolchain unless rebuild steps are re-recorded. Harm: deleting the referenced headless tree or fixture toolchain without a rebuild note.
4. Land two-process digest replay + mutation twin before priority work. Harm: a host-clock/flaky check, or replacing in-process partition tests instead of supplementing them.
5. If persistence enters scope, define state-format versioning then; do not freeze it now. Harm: premature format or an ABI promise the project deliberately avoids.

## Stale or wrong for this repo

- "Freeze the state format once" — WRONG NOW: no state format exists; snapshots/backup are deliberately `VS_UNSUPPORTED`.
- "Merge phase branches / rename stale branches / prune worktrees" — STALE/NOT APPLICABLE: one branch, one worktree, branching disabled.
- "Performance is a correctness bar for a human / set a real-time target early" — PARTLY WRONG: the bar is byte-identical outputs + bounded deadlines, not human-perceived real time; no FPS target exists or is currently justified.

## Provenance

Git commands at HEAD `34ae71f`; `src/include/docs/.planning` files as cited; prior scoping memo `ROUTE-D-DETERMINISM.md`; `.planning/wiki/emulator-lessons-2026-12.md`. No build/test/app run, no fetch, no push, no private paths recorded.
