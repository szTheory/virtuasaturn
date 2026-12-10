# Lens — visible result under current authority

**Prepared:** 2026-12-09, HEAD `34ae71f`, read-only. Labels: [S] source/doc fact, [O] repo observation, [I] inference.

## Verdict

[I] The advice is directionally right, but "real unmodified program in a real host in week one" is not achievable under current authority. A bounded headless PPM (and, on profile 5, WAV) from an existing rights-clean original guest is achievable now and is the smallest visible step. A real unmodified commercial program is blocked by boot/firmware/CD rights, not by AppKit.

## 1. Headless CLI modes — JSON only, no frame bytes

- [O] Four modes: default lifecycle, `--diagnostic`, `--interaction`, `--tracer` (`src/headless.c:1066-1082`).
- [O] None calls `vs_instance_copy_video_frame`; every record hard-codes `"raw_artifacts_emitted":false` (`src/headless.c:543,545,807,912`).
- [O] The modes cover profiles 1-3 only; profiles 6/7 are never loaded. `virtuasaturn-sh2-run` is profile 6 but emits CPU registers and requested memory only (`src/sh2_run.c:310,368`; `CMakeLists.txt:72-76`, UNIX-only, not installed).
- [I] "Run something and look at it" is false today even though the machine can produce frames.

## 2. Public frame API and profile 6/7 — API satisfied, developer surface not

- [S] `vs_instance_copy_video_frame` is public: 320x224, `VS_VIDEO_FORMAT_RGB555_BE`, 640 B/row, 143,360 B (`include/virtuasaturn/core.h:511-524`).
- [O] Implemented for every direct-load profile including 6/7 (`src/core.c:757-793`); video capability reports RGB555 for all direct-load profiles (`src/core.c:641-668`).
- [O] Profiles 6/7 publish a completed composition and increment `frame_id` (`src/core.c:1383-1387`); tests read it (`tests/profile6_contract.c:291`; `tests/tile_plane_contract.c:201-243`).
- [O] No AppKit is needed to call the API. But no CLI or installed example exposes it. The only producers are test-only: PNG from profile-4 captures (`tests/original_graphics_game_runner.py:127-146`) and `video.bin` + `audio.wav` from the profile-5 original audio guest (`tests/original_audio_game_consumer.c:9-11,201-202,367-388`).
- [I] A developer can get PPM/PNG today only by writing a C harness; there is no documented command.

## 3. Bounded headless run mode + PPM — ADOPT, cost S-M

- [I] Scope OBS-01..06: `--run IMAGE --profile 6|7 --ticks N --frame out.ppm`, typed refusals, PPM derived from copied bytes, metadata (profile, tick, frame_id, 320x224, stride 640).
- [O] Route C rates it S-M, roughly one phase of a three-phase route (`ROUTE-C-HOST-ADMISSION.md:38,59-63`); no `core.c` change, no dependency, no protected asset, no native authority.
- [I] Cheapest version reuses the existing test-only consumer mechanics rather than writing new presentation code.
- [I] Bound the artifact: 320x224x3 plus header ~215 KB; write under `build/`, not installed or committed.
- [I] Would NOT prove: new Saturn device behavior; hardware timing/scanout; retail/firmware/disc boot; AppKit/native behavior; broad compatibility; adopter demand; performance; canonical qualification. A PPM proves the frame copy is visible, not that the emulator is right.

## 4. Independent public program vs BIOS-less boot — split verdict

- [O] A rights-clean independent public test program is feasible now: the repo already ships original assembly/C guests, an installed public consumer, and local-use provenance (`docs/qualification.md:15-30`; `.planning/PROJECT.md:45-47`). Local authored execution is authorized (`docs/qualification.md:29`).
- [O] A BIOS-less/firmware-free boot path is blocked: current boot is copied image injection only; no retail IPL, firmware or disc boot (`docs/qualification.md:225`; `src/core.c:634-635`). No inspected source establishes a complete firmware-free boot recipe (`docs/qualification.md:280-282`).
- [O] Protected firmware/boot ROMs, commercial discs and SDK material are explicit owner stops (`.planning/AUTONOMY.md:335-344`; `AGENTS.md:44-47`; `.planning/PROJECT.md:166`).
- [I] Feasible now = an original program, not real/unmodified Saturn software. Blocked = anything requiring IPL/firmware/disc.

## 5. Owner-local diagnostic lane — ADAPT

- [O] Local implementation and local authored-test execution are authorized (`.planning/AUTONOMY.md:346-349`; `docs/qualification.md:29`); local commits on `main` are authorized for scoped milestones (`.planning/AUTONOMY.md:36-43`).
- [I] Permitted today: an owner-local, uncommitted run against authored fixtures, labeled `evidence: none`/non-canonical; it may inform a decision but cannot be cited as qualification evidence.
- [O] Banned: protected firmware/disc/saves/SDK; physical hardware; PII, credentials or private paths; publication/visibility/license changes; native/AppKit runs without current authority (`.planning/AUTONOMY.md:335-344`; `AGENTS.md:100-103`; `.planning/PROJECT.md:166`).
- [I] `evidence: none` is honest, but it must not launder a protected asset or private path into tracked artifacts.

## 6. Does a real unmodified program require firmware/CD rights or native authority?

- [I] It requires a boot route: retail IPL/firmware or a disc image, both rights-bearing and unavailable here (`docs/qualification.md:225,280-282`; `.planning/AUTONOMY.md:335-344`). Native authority is NOT required to render headlessly; it is required only for the AppKit host, which admits profiles 3/4/5 and refuses 6/7 (`src/host/macos/appkit_host.m:361-363`) and has not run since v1.3.
- [O] Historical context: an original (not commercial) game was human-playable through AppKit in v1.1/v1.2 (`.planning/PROJECT.md:5,98`; qualification Phase 9/10), but that route is currently unauthorized and headless-only (`.planning/PROJECT.md:199-209`).
- [I] Smallest lawful visible step: PPM (see) and, on profile 5, WAV (hear) from an existing original guest via the public API, build-local, no native, no protected asset.

## Classification

- "Real unmodified program in a real host in week one": **NOT APPLICABLE / DISAGREE** under current authority — boot/firmware/CD rights block it; AppKit declined.
- "End every milestone with something a human can see and hear": **ADOPT/ADAPT** — PPM plus optional WAV from an original guest; not a commercial game.
- "Two cores, 1000+ commits, no human-played game": **DISAGREE** for this repo — an original game was human-played in v1.1/v1.2; true only for commercial/unmodified software.
- "Gap between passing tests and what a human sees is the main finding": **ADOPT** — full frames are asserted but only test-only artifacts exist; there is no developer-runnable visible command.

## Recommendation for v1.7

[I] Fold the smallest visible-result addition into the next milestone: a build-tree-only headless `--frame` mode (or a tiny example consumer) that runs one existing original guest on profile 6/7 and writes a PPM under `build/`, <=215,040 B, with a wrong-pixel and truncated-frame control. Optionally add profile-5 WAV for "hear." Do not install it, do not touch AppKit, do not claim a release.

## Strongest argument against

[I] It is presentation, not capability: it adds zero Saturn behavior, creates a public CLI surface the project must maintain, and its artifact cannot be published because fixture redistribution is undecided (`ROUTE-C-HOST-ADMISSION.md:53`; `docs/qualification.md:29-30`). The project's own matrix ranks Route A above C on machine capability, and the artifact could be read as routing around the native decline. A reviewer may reasonably say the milestone should advance the machine, not produce a screenshot.

## Provenance

Read-only at HEAD `34ae71f`: `src/headless.c`; `src/sh2_run.c`; `src/core.c`; `include/virtuasaturn/core.h`; `src/host/macos/appkit_host.m`; `CMakeLists.txt`; `tests/{profile6_contract.c,tile_plane_contract.c,original_graphics_game_contract.c,original_graphics_game_runner.py,original_audio_game_consumer.c,installed_consumer.py,installed/graphics_consumer.c}`; `docs/{qualification.md,api-contract.md}`; `README.md`; `AGENTS.md`; `.planning/{PROJECT.md,AUTONOMY.md}`; `.planning/research/v1.7-scope/{SUMMARY.md,ROUTE-C-HOST-ADMISSION.md,ADVERSARIAL.md}`. No build, test, app, edit or fetch ran.
