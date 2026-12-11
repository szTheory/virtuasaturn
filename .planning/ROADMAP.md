# Roadmap: VirtuaSaturn

## Milestones

- 🚧 **v1.9 Libretro core and first public release** — Phases 43-46 (in progress)
- ⏸️ **v1.8 VDP1 command record and per-sprite priority** — Phases 38-42 (paused 2026-12-10; 38-39 complete, 40 verification pending, 41-42 deferred)
- ✅ **v1.7 Indexed-colour sprites, priority, and a visible frame** — Phases 32-37 (completed 2026-12-10)
- ✅ **v1.6 Colour RAM and tile background plane** — Phases 28-31 (completed 2026-12-09)
- ✅ **v1.5 Interrupts and synthetic raster** — Phases 24-27 (completed 2026-12-09)
- ✅ **v1.4 SH-2 instruction set** — Phases 19-23 (completed 2026-12-09)
- ✅ **v1.3 Guest-driven SCSP audio** — Phases 15-18 (completed 2026-11-25)
- ✅ **v1.2 Guest-driven VDP1 graphics and play** — Phases 11-14 (completed 2026-11-11)
- ✅ **v1.1 Rights-cleared playable Saturn route** — Phases 6-10 (completed 2026-11-10)
- ✅ **v1.0 Diagnostic Proof** — Phases 1-5 (completed 2026-11-10)

## Current milestone: v1.9 Libretro core and first public release

**Goal:** Ship an installable Linux x86_64 libretro core for RetroArch (Steam Deck) that runs the authored direct-load audio demo with video, audio and controls, licensed Apache-2.0, and publish the first `v0.1.0` release at milestone close.

**Shape:** Four phases, 43-46. A loadable API and build skeleton, then content and video, then input and audio, then packaging and release truth. The deterministic machine core is untouched: the wrapper owns RGB565 conversion, host input and frame pacing.

**Scope decisions (owner, 2026-12-10):** libretro core prioritized over a separate SDL/ES-DE host; profile 5 first (the only profile with both video and audio); true `526 * fps` audio rate; Apache-2.0; end-of-milestone public releases; full-history audit then push. See [libretro research](research/libretro-core/RESEARCH.md) and the [release cadence](AUTONOMY.md).

**Excluded from v1.9:** retail Saturn disc/BIOS/firmware boot, commercial-game compatibility, profile-9 graphics in the first core (profiles 6-9 are silent), save states/rewind/netplay, cheats, PAL, multitap/analog, and a 44.1 kHz in-core resampler.

### Paused v1.8 remainder

v1.8 is paused, not closed. Phases 38-39 are complete and verified; Phase 40 (per-sprite priority) is executed with verification pending; Phases 41-42 (original guest/oracle/mutant ladder and proof/closure) are deferred. The v1.8 phase directories are archived under [`milestones/v1.8-phases/`](milestones/v1.8-phases/), with requirements and roadmap at [`milestones/v1.8-REQUIREMENTS.md`](milestones/v1.8-REQUIREMENTS.md) and [`milestones/v1.8-ROADMAP.md`](milestones/v1.8-ROADMAP.md). Resume before or after v1.9.

## Phases

- [ ] **Phase 43: Libretro API and build skeleton** - All 25 exports, vendored MIT `libretro.h` and notice, the CMake shared-library target, `.info`, pinned Docker x86_64 build and a dlopen smoke test.
- [x] **Phase 44: Content and video** - `.vsimg` validation, profile-5 loading, RGB555_BE to RGB565 conversion, 269,312-tick frame pacing in at-most-4,096-tick chunks, frame duplication and reset reload. (completed 2026-12-10)
- [x] **Phase 45: Input and audio** - 13 pad bits to RetroPad, tick-scheduled input, audio FIFO drain, 526 S16 stereo frames per run at the derived `526 * fps` rate, and honest capability declarations. (completed 2026-12-11)
- [ ] **Phase 46: Packaging and release truth** - RetroArch/Steam Deck install and launch instructions, tarball with `.so`/`.info`/LICENSE/NOTICE/SHA256SUMS, honest limits, public-history audit and the first `v0.1.0` release.

## Phase Details

### Phase 43: Libretro API and build skeleton

**Goal**: A Linux x86_64 `virtuasaturn_libretro.so` that RetroArch can load, with all 25 libretro exports, a vendored MIT `libretro.h` and notice, the CMake shared-library target, the `.info` file, a pinned Docker build and a dlopen smoke test.
**Depends on**: Nothing (first phase of v1.9)
**Requirements**: LIB-01, LIB-02, LIB-08
**Success Criteria** (what must be TRUE):
  1. `nm -D --defined-only virtuasaturn_libretro.so` lists exactly the 25 required `retro_*` exports with no `vs_*` leakage; `readelf -d` shows the unversioned SONAME `virtuasaturn_libretro.so`; `ldd` shows libc only.
  2. RetroArch loads the core and presents a black 320x224 RGB565 frame; `retro_get_system_info` reports "VirtuaSaturn", version `0.1.0` and the `.vsimg` extension; `retro_get_system_av_info` reports 320x224 and the model-derived frame rate and sample rate.
  3. `libretro.h` is vendored under `third_party/libretro/` with its MIT text and source/retrieval record, the root `NOTICE` carries the MIT notice, and the `.info` declares Apache-2.0, `vsimg`, `savestate=false` and `cheats=false`.
  4. A pinned Debian x86_64 Docker recipe builds the `.so` reproducibly with PIC, the version script and no SOVERSION, and a smoke test dlopens it, resolves all 25 symbols, loads a trivial `.vsimg` and runs two frames.
  5. A developer builds the core with `-DVS_ENABLE_LIBRETRO=ON` on Linux x86_64 while the existing static-library and macOS targets build and pass unchanged; the smoke test is registered only when the option is on.
**Plans:** 2/2 plans executed
- [x] 43-01-PLAN.md — Tracer: vendored header, 25 exports, CMake target, Docker build, dlopen smoke
- [x] 43-02-PLAN.md — `.info`, MIT notice, artifact assertions, reproducible build, docs

### Phase 44: Content and video

**Goal**: The core validates and loads a `.vsimg` direct-load image into a profile-5 instance, advances one 269,312-tick video frame in at most 4,096-tick chunks, converts the machine's RGB555 big-endian frame to RGB565 in the wrapper, presents exactly one frame per run, and reloads the stored image on reset.
**Depends on**: Phase 43
**Requirements**: LIB-03, LIB-04
**Success Criteria** (what must be TRUE):
  1. A valid `.vsimg` (at most 64 KiB, even length, load and entry `0x06004000`) loads into a profile-5 instance and renders the authored audio four-cell demo; a 65,537-byte, odd-length or non-`.vsimg` image is rejected with a clear message and no crash.
  2. Each `retro_run` advances exactly 269,312 synthetic ticks in chunks of at most 4,096 and calls the video callback exactly once with a 320x224 RGB565 frame at pitch 640.
  3. The wrapper's RGB555_BE to RGB565 conversion matches an independent reference (the headless PPM path) pixel for pixel, and the machine's RGB555_BE output contract is unchanged.
  4. When no new composition exists, the previous frame is presented again (black before the first), so frame duplication satisfies the one-callback-per-run rule.
  5. `retro_reset` reloads the stored `.vsimg` and restarts the demo, and a guest fault stops advancing and keeps presenting the last frame instead of crashing the frontend.
**Plans:** 2/2 plans complete
**Wave 1**
- [x] 44-01-PLAN.md — Tracer: committed demo, profile-5 load, chunked advance, RGB565 presentation, admission controls

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 44-02-PLAN.md — Reset reload, duplication, guest-fault survival, pacing proof, docs

### Phase 45: Input and audio

**Goal**: The 13 Saturn pad bits map to RetroPad and are scheduled at the current tick, the audio FIFO is drained after every advance and 526 S16 stereo frames are submitted per run at the derived `526 * fps` rate, and unsupported capabilities are declared honestly.
**Depends on**: Phase 44
**Requirements**: LIB-05, LIB-06, LIB-07
**Success Criteria** (what must be TRUE):
  1. Left/Right move the authored demo's player, A collects and Start restarts; the 13 pad bits use the documented Saturn-to-RetroPad mapping (Saturn A is RetroPad B, Saturn B is RetroPad A, Saturn X is RetroPad Y, Saturn Y is RetroPad X, and C/Z/L/R go to the shoulders and triggers).
  2. Input is polled once per run, scheduled at the current `total_ticks` without wall-clock sleeps, and respects the machine's duplicate-timestamp and pending-event limits.
  3. Each `retro_run` drains the FIFO after every at-most-4,096-tick advance and submits exactly 526 S16 stereo frames through `retro_audio_sample_batch`, while `retro_get_system_av_info` declares `526 * fps` (about 31,470.58 Hz at 59.83 fps).
  4. A 60-second run has no underrun or A/V desync, and the submitted audio matches the existing WAV reference bit-exactly (the WAV's 44.1 kHz header is a playback label over the synthetic cadence, not a resample target).
  5. `retro_serialize_size` returns 0, serialize/unserialize return false, memory data/size return NULL/0, and cheat calls are no-ops; save states, rewind, run-ahead and netplay are declared unavailable rather than faked.
**Plans:** 3/3 plans complete

Plans:
**Wave 1**
- [x] 45-01-PLAN.md — Input mapping, scheduling, audio submission and exact per-run controls

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 45-02-PLAN.md — Pinned 16-frame WAV reference and 60-second soak

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 45-03-PLAN.md — Capability honesty, no-wall-clock scan and Phase 45 docs

### Phase 46: Packaging and release truth

**Goal**: RetroArch and Steam Deck users can install and launch the core with the bundled demo, the `v0.1.0` release carries the `.so`, `.info`, LICENSE/NOTICE and checksums with honest limits, and a repeatable release cadence follows a clean public-history audit.
**Depends on**: Phase 45
**Requirements**: REL-01, REL-02, REL-03
**Success Criteria** (what must be TRUE):
  1. RetroArch and Steam Deck instructions cover the native and Flatpak core directories, the `.info` file and an ES-DE-compatible launch path; a fresh Deck installs the tarball and runs the bundled `demo.vsimg` with sound and controls.
  2. The `v0.1.0` tarball carries `virtuasaturn_libretro.so`, `virtuasaturn_libretro.info`, LICENSE, NOTICE (including the vendored MIT notice), `SHA256SUMS` and `demo.vsimg`.
  3. The release notes, README and `.info` state every honest limit: no retail disc/BIOS/firmware, no commercial-game compatibility, profile-5 graphics only, synthetic time, no save states/rewind/run-ahead/netplay, no cheats or memory search, one digital pad, NTSC only, model-derived audio rate, unmeasured real-time performance, experimental.
  4. The public-history audit finds no protected firmware, games, saves, private paths or secrets, and the release is published on the existing `szTheory/virtuasaturn` repository with a `v0.1.0` tag.
  5. The release cadence is recorded and repeatable: a release script or checklist builds the artifact, writes checksums and notes, tags and publishes, so later milestones publish incremental cores.
**Plans:** 1/4 plans executed
**Wave 1**
- [x] 46-01-PLAN.md — Canonical limits, install/launch truth, release notes and checklist

**Wave 2** *(blocked on Wave 1 completion)*
- [ ] 46-02-PLAN.md — Release verifier and read-only public-history audit

**Wave 3** *(blocked on Wave 2 completion)*
- [ ] 46-03-PLAN.md — Pinned release artifact and two-stage release script

**Wave 4** *(blocked on Wave 3 completion)*
- [ ] 46-04-PLAN.md — Sanitize, owner-authorized scrub, re-audit and publish gate

## Execution and Verification Constraints

### v1.9

- **Host scope:** Linux x86_64 only. The macOS/AppKit host and the existing machine profiles stay untouched and unqualified; the wrapper is the only new host code.
- **Machine boundary:** the deterministic core keeps its RGB555_BE frame contract and 512-tick audio cadence; RGB565 conversion, input scheduling and pacing live in `src/libretro.c`.
- **Content:** `.vsimg` authored direct-load images only (at most 64 KiB, even length, load and entry `0x06004000`). No `.cue`/`.bin`/`.chd`, no BIOS/IPL/firmware, no retail or commercial-game compatibility.
- **Profile:** profile 5 only. Profiles 6-9 report `audio_available=0` and are out of scope for the first core.
- **Audio:** declare the model-derived `526 * fps` rate (about 31,470.58 Hz at 59.83 fps), not 44.1 kHz; RetroArch resamples. A 44.1 kHz in-core resampler is a later phase.
- **Pacing:** `retro_run` advances 269,312 synthetic ticks per frame in at most 4,096-tick chunks; no wall-clock sleeps; the frontend paces the core. The 269,312-tick policy is a documented presentation choice, not hardware timing.
- **Honesty:** `retro_serialize_size` is 0, memory data/size are NULL/0, and cheat calls are no-ops; no fake save-state, memory or cheat support. The `.info` sets `savestate=false`, `cheats=false` and `memory_descriptors=false`.
- **Licensing:** Apache-2.0 project license; vendored `libretro.h` stays MIT with its notice; no GPL code is linked. The tarball includes LICENSE, NOTICE and `third_party/libretro/LICENSE`.
- **Build:** pinned Debian bookworm x86_64 Docker builder; PIC static archive, `-fvisibility=hidden`, version script and no SOVERSION; verify with `nm -D`, `readelf -d` and `ldd`.
- **Release authority:** the `v0.1.0` publication is the owner-approved end-of-milestone action; the public-history audit must pass first. Push, tag and publication remain explicit owner stops until Phase 46; existing rights, hardware, paid-service and license/visibility stops remain in [AUTONOMY.md](AUTONOMY.md).
- **Evidence:** the smoke test and Docker build are the local gates; a headless pass is not canonical evidence. Each phase has an explicit security audit step; autonomous execution does not run one by itself.

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 43. Libretro API and build skeleton | 2/2 | In Progress | - |
| 44. Content and video | 2/2 | Complete    | 2026-12-10 |
| 45. Input and audio | 3/3 | Complete    | 2026-12-11 |
| 46. Packaging and release truth | 1/4 | In Progress | - |

**Coverage:** v1.9 — 11/11 requirements mapped to phases, 0 unmapped.
