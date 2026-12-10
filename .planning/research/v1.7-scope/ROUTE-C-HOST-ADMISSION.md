# v1.7 Route C — headless host admission and developer observability

**Prepared:** 2026-12-09 | **Status:** read-only scoping research; no build, test, app, source edit, protected fetch or owner question. **Basis:** repo HEAD `34ae71f`, clean tree, v1.6 archived. Labels: [S] project contract/doc statement, [O] repo observation (file:line), [I] inference/recommendation, [U] unknown.

## Verdict

- [I] **Yes — a real but bounded route exists, and it needs no native authority.** A strictly host-side 3-phase milestone (CLI run mode + frame artifact + example/contract fixes) turns profile 6/7 work into something a person can run and see, at near-zero core risk.
- [I] **It narrowly beats indexed sprites for v1.7 on value/risk/verifiability** (V4/H4/R2 vs V3/H4/R3, matching the project's own prior 4/3/2 host-admission rating) **but adds zero machine capability.** It wins because indexed sprites would otherwise produce a fourth headless byte array; it loses if the owner's priority is Saturn coverage.
- [I] **No conflict with the 2026-12-09 native decline** because `appkit_host.m` is never touched. The route is a headless consumer, not a back door to AppKit.

## 1. What exactly blocks profile 6/7 from headless/installed observation today

**The core does not block it.** [O] `vs_instance_copy_video_frame` admits every direct-load profile including 6/7 and copies the published graphics frame (`src/core.c:757-795`; profile gate `:757-762`, frame source `:788-789`). Profile 7 publishes frames (`src/core.c:1385-1387`) and tests read them (`tests/tile_plane_contract.c:201-243`). Creation and load also accept profile 7 (`src/core.c:116-137`, `:959-1000`).

| Layer | What blocks observation | Evidence |
|---|---|---|
| AppKit host | Admission list is profiles 3/4/5 only; profile 6/7 creation is refused. This is the native-authority boundary and stays untouched. | [O] `src/host/macos/appkit_host.m:361-363` |
| Headless CLI | `virtuasaturn-headless` has exactly three modes (`--diagnostic`, `--interaction`, `--tracer`); none loads a profile 6/7 image, none calls the frame copy, and no mode writes frame bytes anywhere. | [O] `src/headless.c:1064-1079` |
| Profile-6 developer runner | `virtuasaturn-sh2-run` hardcodes profile 6, is built only under `if(UNIX)`, is not installed, and emits CPU registers plus requested memory only — no frame. | [O] `src/sh2_run.c:310,368`; `CMakeLists.txt:72-76`; install rules `:50-60` |
| Installed route | `consumer.c` probes profile-6 state/interrupt only; `graphics_consumer.c` is profile-4 only; the tile branch was de-scoped. Copied payload is 221,037 B against a 222,144 B guard (`TOTAL_CAP - 40000`), leaving **1,107 B** of slack; the tile image alone is 8,472 B, and `consumer.c` source itself counts toward the payload. | [O] `tests/installed/consumer.c:401-521`; `tests/installed/graphics_consumer.c:61,106`; `docs/qualification.md:2251-2276`; `tests/qualification_evidence_contract.py:609,621` |
| Public contract | Four rows omit profile 7 (`create`, `load_direct`, `video_capability`, `copy_video_frame`), and the header says "profile-3, 4 or 5 frame". A developer reading the contract would conclude profile-7 frames are unsupported — which is false. `get_cpu_state` is documented profile-6-only but code admits 7. | [S] `docs/api-contract.md:19,24,29,30`; [S] `include/virtuasaturn/core.h:512`; [O] `src/core.c:941` |
| Artifact writer | The only PNG encoder is test-only, profile-4-only, and writes into a test capture directory. There is no PPM/PNG/terminal path in `src/`. | [O] `tests/original_graphics_game_runner.py:134-145` |
| Developer docs | README's only "run something" route is the AppKit app after `--native`, which is unauthorized. No `examples/` directory exists. | [O] `README.md:67-79` |

## 2. What the route delivers, and is it capability or polish

| Deliverable | Substance |
|---|---|
| `--run IMAGE --profile 6\|7 --ticks N --frame out.ppm` on the headless CLI | A developer runs any raw image and gets a frame with stop reason, fault and tick accounting — today impossible without a test harness |
| PPM (dependency-free) and optional PNG (stored-deflate, no new dependency) | A shareable artifact derived from the actual copied words, not a re-render |
| ANSI truecolor terminal preview at a pinned size | Immediate visual feedback on a machine with no window |
| `examples/` consumer built against the installed header/archive | Proves profile 7 is a usable public target, not a test-only enum |
| Contract fixes for profile 7 and the frame API | Closes an existing false statement in the public contract |

- [I] **Value 4:** it directly answers the recurring criticism that milestone payoffs are headless byte arrays. It is the first route since v1.2 that a person can *look at* without native authority.
- [I] **Headless verifiability 4-5:** PPM bytes are a pure function of the frame copy already asserted; a golden hash, a wrong-pixel control and a truncated-frame control are ordinary headless tests. Determinism is unchanged because the artifact is a projection, not a new render.
- [I] **Risk 2:** no `core.c` change is required; no new source reading (no cycle tuple, PNT form or priority tie order); no protected asset; no new dependency if PNG is hand-rolled or dropped to PPM. Main risks are scope creep into presentation and a new CLI surface to maintain.
- [I] **Cost S-M:** 3 phases, ~6-8 plans, one new CLI mode family, one example target, docs.
- [I] **Capability vs polish:** capability for adopters and developers; polish for the machine. It does not make the emulator run more Saturn software. Be honest about that split in the milestone goal.

## 3. Authority and boundary

- [I] No conflict with the owner's native decline: the route adds no AppKit target, no `--native`, no native test registration, no AppKit-ON CTest run, no focus change. It runs inside `scripts/check.sh --headless` and the documented `--no-native` installed command.
- [I] **Must remain untouched:** `appkit_host.m`; `VS_ENABLE_NATIVE_TESTS` gating; the NATIVE test set; canonical evidence claims; the 58 s canonical deadline (unmeasured headless-only); profiles 1-6 byte identity; the 300 s headless deadline; `TOTAL_CAP`/`FILE_CAP`/the 40,000 B guard; existing tick caps.
- [I] A new CLI flag set is a public surface even though the library has no stable ABI. Decide explicitly whether the CLI is installed (a packaging change) or build-tree-only; do not let it imply a release.
- [O] A new executable name must not collide with `NATIVE_COMMAND_NAMES`, and any new launch/selection path needs the recorded independent launch review before its first run (`scripts/check.py:71,213`; Phase 19/20 lesson).
- [I] New total-tick and artifact-size bounds are new named limits, not raises of existing caps; record them in the phase evidence.

## 4. Does it change what later graphics work can demonstrate

- [I] **Yes, in one durable way:** a frame-artifact path becomes the acceptance surface for v1.8 indexed sprites and per-dot priority. Priority, scroll and flip become *visible diffs* (frame A vs frame B) instead of two hashes, and every later graphics phase can require an artifact in its success criteria.
- [I] It does not change what can be claimed: still synthetic software frames from original guests, still non-canonical, still no scanout or hardware timing. A PNG proves presentation, not correctness.
- [I] A README screenshot becomes possible, but the fixture's redistribution status is explicitly undecided (`tests/fixtures/original-tile-game/manifest.json`); keep generated artifacts in `build/`, not committed, until the owner decides.

## 5. Scope and phase shape if chosen

| Phase | Goal | Requirements |
|---|---|---|
| 1. Frame artifact seam | A headless CLI run mode for profiles 6/7 with a bounded budget, typed refusals, frame copy and a PPM artifact equal to the API bytes | OBS-01..06 |
| 2. Preview and goldens | Deterministic terminal preview and optional no-dependency PNG; golden artifacts and failure-sensitive controls, including a two-frame scroll delta | OBS-07, OBS-08, OBS-13 |
| 3. Example, contract and closure | Installed-package example, README quickstart, profile-7 contract corrections, installed branch fit-or-de-scope, final gates and qualification delta | OBS-09..12, OBS-14 |

**Requirement candidates (14):** OBS-01 runs a caller image on 6/7 with a tick budget and reports stop/fault/ticks. OBS-02 bounds the total tick budget and refuses oversize or malformed images. OBS-03 refusals are typed and preserve machine and caller storage. OBS-04 the PPM equals the `vs_instance_copy_video_frame` bytes under a pinned RGB555→8-bit rule. OBS-05 artifact metadata records profile, tick, frame_id, geometry and stride. OBS-06 two consecutive tile frames differ by the literal scroll step. OBS-07 the terminal preview is deterministic at a pinned size and colour map. OBS-08 optional PNG uses no new dependency. OBS-09 an example consumer builds only against the installed header/archive and runs profile 7. OBS-10 README documents the headless run and artifact commands, with no `--native`. OBS-11 the installed route gains a profile-7 frame observation, or records a measured de-scope against the 1,107 B slack. OBS-12 `api-contract.md` and `core.h` name profile 7 correctly for create, load, capability and frame copy, with no behavior change. OBS-13 golden artifacts plus wrong-pixel, truncated, swapped-profile and missing-frame controls fail closed. OBS-14 headless and sanitizer gates pass, no bound is raised, and the qualification delta states what stays unobserved.

- [I] **It would NOT prove:** any new Saturn device behavior; hardware timing or scanout; retail/firmware/disc boot; AppKit/native behavior; broad compatibility; adopter demand or market fit; performance; or canonical qualification. It does not make profile 6/7 "host-admitted" in the AppKit sense — only observable through a separate headless consumer.

## 6. Strongest case for and against choosing it over indexed sprites

**For.** [I] It is the cheapest honest answer to the standing criticism, at ~1/3 the risk of a device slice, with no source-reading gate and no core change. It reuses completed work instead of adding another unobservable feature. It makes v1.8's priority work demonstrable, and it closes a real contract drift (profile 7 missing from the public contract). The project's own prior rating already put host admission at higher value and lower risk (4/3/2) than indexed sprites (3/4/3); the headless-only version improves verifiability to 4-5 by dropping the AppKit half.

**Against.** [I] It adds no machine capability: the emulator still cannot run ordinary Saturn software, and the "demo" is an original guest's tile plane, which can look like a toy. It creates a CLI surface and presentation code the project must maintain, and it risks being read as routing around the native decline or as a product claim without qualification. Indexed sprites at least advances device coverage and uses the CRAM seam v1.6 just built; per-dot priority is the strongest remaining technical differentiator.

**Flip conditions.** [I] Choose indexed sprites instead if the owner values Saturn coverage over observability, or if the artifact work is judged presentation rather than capability. Drop to PPM-only or defer if PNG would need a dependency. Scope to build-tree CLI + in-tree example (drop OBS-11) if the installed payload cannot fit; do not raise the 40,000 B guard for a demo. Stop and fix the core first if a profile-7 frame turns out not to be readable through the public API in a case tests miss. **Fallback:** fold OBS-01..08 as phase 0 of an indexed-sprites v1.7 — acceptable, but the payoff then lands at milestone end and the phase invites scope creep.

## Provenance

Read-only, 2026-12-09, HEAD `34ae71f`: `.planning/PROJECT.md`, `ROADMAP.md`, `STATE.md`, `AUTONOMY.md`, `wiki/rolling-priorities.md`, `wiki/emulator-lessons-2026-12.md`, `research/v1.6-scope/{SUMMARY,ROUTE-COMPARISON,ROADMAP-HORIZONS}.md`, `docs/qualification.md` (v1.6 and Phase 31 deltas), `docs/api-contract.md`, `docs/graphics-profile.md`, `README.md`, `AGENTS.md`, `src/headless.c`, `src/sh2_run.c`, `src/core.c` (profile predicates, frame copy, publication), `include/virtuasaturn/core.h`, `src/host/macos/appkit_host.m`, `scripts/check.sh`, `scripts/check.py`, `CMakeLists.txt`, `tests/installed/{consumer.c,graphics_consumer.c,CMakeLists.txt}`, `tests/installed_consumer.py`, `tests/qualification_evidence_contract.py`, `tests/original_graphics_game_runner.py`, `tests/profile6_contract.c`, `tests/tile_plane_contract.c`, `tests/fixtures/original-tile-game/manifest.json`. No build, test, app, hardware, protected asset or external fetch ran. Confidence HIGH for repo observations; MEDIUM for route judgements.
