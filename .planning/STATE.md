---
gsd_state_version: "1.0"
milestone: v1.9
milestone_name: Libretro core and first public release
current_phase: 43
current_phase_name: Libretro API and build skeleton
current_plan: 2
status: verifying
stopped_at: Phase 45 complete, ready to verify Phase 43
last_updated: "2026-12-11T05:42:21.558Z"
state_head: 2dc93a789870a9693c58893c6b7f5a23c234caf8
progress:
  total_phases: 4
  completed_phases: 2
  total_plans: 7
  completed_plans: 7
  percent: 50
last_activity: 2026-12-11
last_activity_desc: Phase 44 execution started
---

# Project State

## Project Reference
See [PROJECT.md](PROJECT.md), [ROADMAP.md](ROADMAP.md), [REQUIREMENTS.md](REQUIREMENTS.md), [MILESTONES.md](MILESTONES.md) and the [prior-state archive](milestones/state-archive-2026-12.md).

**Core value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified. **Current focus:** Phase 46 — Packaging and release truth (43 executed with one deferred human check; 44-45 complete).

## Current Position
Current Plan: Not started
Total Plans in Phase: 0
Phase: 46 — Packaging and release truth (next runnable; 43 executed with one deferred human check, 44-45 complete)
Status: Ready to plan

Progress: [█████░░░░░] 50%

## Boundaries
Linux x86_64 libretro core only. The deterministic machine stays untouched; RGB565 conversion, input scheduling and pacing live in the wrapper. No retail disc/BIOS/firmware, no commercial-game compatibility, no profile 6-9 graphics, no save states/rewind/netplay, no cheats, no PAL, no multitap/analog, and no 44.1 kHz in-core resampler. No protected firmware, games, saves, private paths or secrets in tracked artifacts or public CI. The `v0.1.0` release at milestone close is owner-approved after a clean public-history audit; push, tag and publication remain explicit owner stops until Phase 46. Existing stops remain in [AUTONOMY.md](AUTONOMY.md).

## Accumulated Context
- **v1.9 scope approved 2026-12-10:** 4 phases (43-46), 11 requirements across LIB/REL. An installable Linux x86_64 libretro core for RetroArch (Steam Deck), profile 5 only, Apache-2.0, first `v0.1.0` release at milestone close. See [libretro research](research/libretro-core/RESEARCH.md).
- **Machine boundary:** the core keeps RGB555_BE output and the 512-tick audio cadence; the wrapper converts to RGB565, maps input and paces frames. Each `retro_run` advances 269,312 ticks in at most 4,096-tick chunks.
- **Audio:** declare `526 * fps` (about 31,470.58 Hz at 59.83 fps), not 44.1 kHz; no in-core resampler in v1.9.
- **Content:** `.vsimg` direct-load images only (at most 64 KiB, even length, load and entry `0x06004000`); no retail disc/BIOS/firmware path.
- **Capability honesty:** `retro_serialize_size` 0, memory NULL/0, cheats no-ops; `.info` declares `savestate=false`, `cheats=false`, `memory_descriptors=false`.
- **Licensing:** Apache-2.0 plus the vendored MIT `libretro.h` notice; no GPL linkage.
- **v1.8 remainder paused:** Phases 38-39 complete, Phase 40 executed with verification pending, Phases 41-42 deferred; v1.8 phase dirs archived under `milestones/v1.8-phases/`. Resume before or after v1.9.
- **Budget baseline:** headless gate 62 tests, 300 s deadline; installed copy 221,037 of 262,144 B; tracer builder 51,459 of 65,536 B; `build/` ~2.2 GB. No product bound is raised in v1.9.
- **Phases 44-45 shipped:** `demo.vsimg` (9,024 B) and `reference-16-frame.wav` (33,708 B) pinned in CMake; profile-5 load, 269,312-tick chunked advance with per-chunk drain, RGB565 conversion, one callback/run, reset reload, guest-fault keep-last; 13-bit RetroPad map with current-tick scheduling, 526-frame/run batch submission (bit-exact WAV, 3,590-run soak), honest capability refusals and a no-wall-clock scan. 44 verified 11/11; 45 verified 13/13; 15 Info review findings open (non-blocking).

## Session Continuity
**Last session:** 2026-12-11T05:45:00.000Z
**Stopped at:** Phase 45 complete and verified (13/13); Phase 46 next; Phase 43 human check deferred
**Resume file:** None

## Deferred Verification
| Phase | State | Resume |
|-------|-------|--------|
| 43 | verification_deferred_human | /gsd-verify-work 43 |
Deferred item: load the built core in a real RetroArch or Steam Deck; expect "VirtuaSaturn (direct-load)" and a black 320x224 frame. Owner deferred 2026-12-11; Phase 46's packaged release check re-covers it.

## Deferred Items
- Unknown `preferences` key in `.planning/config.json` (preserved unchanged): acknowledged, v1.4.
- Phase 38/39 and 43-45 `SECURITY.md` not produced; the explicit security audit remains an owner step (v1.8/v1.9).
- v1.8 Phase 40 verification and Phases 41-42: deferred, v1.8.

## Blockers
None.

## Performance Metrics
Phase 43: P01 ~20 min/9 files, P02 ~5 min/7 files. Phase 44: P01 7 min/2 tasks/5 files; P02 10 min/3 tasks/2 files. Phase 45: P01 13 min/3 tasks/2 files; P02 19 min/2 tasks/4 files; P03 7 min/3 tasks/6 files.

## Decisions
- [v1.9]: 4 phases, 43-46; libretro core over a separate SDL/ES-DE host; profile 5 first; RGB565; `526 * fps` audio; `.vsimg` only; no fake save states/memory/cheats; Apache-2.0 with MIT `libretro.h`; first `v0.1.0` release at milestone close. [Phase 43]: 43-01 vendored MIT `libretro.h` (commit `ae22debd...`, SHA-256 recorded); optional `VS_ENABLE_LIBRETRO` shared target OFF by default with `-fvisibility=hidden` and a Linux version script; all 25 `retro_*` exports; RGB565/320x224/59.83fps/526*fps; bounded `.vsimg` admission and two black frames proven by the pinned Docker dlopen smoke test. 43-02 added the `.info` (Apache-2.0, `vsimg` only, `need_fullpath=false`, no save states/cheats/memory descriptors), the MIT notice and pinned Debian provenance; the pinned Docker build is byte-reproducible across two clean trees, the artifact gate proves 25 exports/no `vs_*`/unversioned SONAME/libc-only, and `scripts/check.py` plus the 62-test macOS gate are unchanged.
- [Phase 44]: 44-01: committed demo.vsimg (9,024 B, SHA-256 pinned) with a CMake digest gate; profile-5 load, 269,312-tick chunked advance with per-chunk FIFO drain, wrapper-local RGB555_BE->RGB565 proven against an independent lockstep reference, one callback per run, and IN-09 RGB565-rejection negative control.
- [Phase 44]: 44-02: proved reset reload, no-new-composition duplication, one-shot guest-fault survival, the exact 269,312-tick/66-call pacing and the 32-undrained-chunk FIFO refusal; documented Phase 44 behavior and honest limits.
- [Phase 45]: 45-01: input maps the 13 Saturn bits (Saturn A = RetroPad B), polls once and queries 13 ids per run, schedules one event at the machine's current total_ticks; audio drains per chunk into a 526-frame buffer and submits once via batch with per-sample/discard fallback; the smoke uses a bounded wait-until-record predicate because the demo first publishes in its second 269,312-tick run.
- [Phase 45]: 45-02: committed the 16-frame WAV reference (33,708 B, SHA-256 fc8a67f5...) with a CMake digest gate; the core's per-run sequence reproduces its 33,664-byte PCM chunk bit-exactly and the 44.1 kHz header is a playback label (no resampling).
- [Phase 45]: 45-03: the smoke holds the runtime capability refusals to the committed `.info` line for line (serialize 0/false with an unchanged buffer, memory NULL/0 for all ids, no-op cheats), then still submits 526 frames; a self-tested no-wall-clock scan is registered as a 15 s CTest and the Docker build runs it beside the smoke; docs and `.info` carry the Phase 45 behavior and honest limits with every flag unchanged.
