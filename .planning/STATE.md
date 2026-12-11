---
gsd_state_version: "1.0"
milestone: v1.9
milestone_name: Libretro core and first public release
current_phase: 43
current_phase_name: Libretro API and build skeleton
current_plan: 2
status: verifying
stopped_at: Completed 43-02-PLAN.md
last_updated: "2026-12-11T00:23:36.881Z"
last_activity: 2026-12-11
last_activity_desc: v1.9 roadmap created (4 phases)
state_head: c4d0b6dc15376bbadd5c2c012cd40406af603731
progress:
  total_phases: 4
  completed_phases: 0
  total_plans: 2
  completed_plans: 2
  percent: 0
---

# Project State

## Project Reference

See [PROJECT.md](PROJECT.md), [ROADMAP.md](ROADMAP.md), [REQUIREMENTS.md](REQUIREMENTS.md), [MILESTONES.md](MILESTONES.md) and the [prior-state archive](milestones/state-archive-2026-12.md).

**Core value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified. **Current focus:** Phase 43 — Libretro API and build skeleton.

## Current Position

Phase: 43 (1 of 4) — Libretro API and build skeleton
Current Plan: 2
Total Plans in Phase: 2
Status: Phase complete — ready for verification
Last activity: 2026-12-11 — Phase 43 execution complete (2/2 plans); verification pending

Progress: [░░░░░░░░░░] 0%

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

## Session Continuity

**Last session:** 2026-12-11T01:12:00Z
**Stopped at:** Phase 43 verified 13/14; one real-RetroArch load deferred by owner; autonomous run continuing to Phase 44
**Resume file:** None

## Deferred Verification

| Phase | State | Resume |
|-------|-------|--------|
| 43 | verification_deferred_human | /gsd-verify-work 43 |

Deferred item: load the built core in a real RetroArch (native Linux or Steam Deck Flatpak) and start a trivial `.vsimg`; expect "VirtuaSaturn (direct-load)" and a black 320x224 frame. Owner chose to defer and continue (2026-12-11). Phase 46's Deck install/launch release check re-covers this with the packaged artifact.

## Deferred Items

| Category | Item | Status | Deferred At | Milestone |
|----------|------|--------|-------------|-----------|
| deferred_items | Unknown `preferences` key in `.planning/config.json` (preserved unchanged) | acknowledged | 2026-12-09 | v1.4 |
| security | Phase 38/39 `SECURITY.md` not produced; autonomous execution does not run the explicit security audit | owner step | 2026-12-10 | v1.8 |
| paused | v1.8 Phase 40 verification and Phases 41-42 | deferred | 2026-12-10 | v1.8 |

## Blockers

None.

## Performance Metrics

Phase 43: P01 ~20 min/9 files, P02 ~5 min/7 files.

## Decisions

- [v1.9]: 4 phases, 43-46; libretro core over a separate SDL/ES-DE host; profile 5 first; RGB565; `526 * fps` audio; `.vsimg` only; no fake save states/memory/cheats; Apache-2.0 with MIT `libretro.h`; first `v0.1.0` release at milestone close. [Phase 43]: 43-01 vendored MIT `libretro.h` (commit `ae22debd...`, SHA-256 recorded); optional `VS_ENABLE_LIBRETRO` shared target OFF by default with `-fvisibility=hidden` and a Linux version script; all 25 `retro_*` exports; RGB565/320x224/59.83fps/526*fps; bounded `.vsimg` admission and two black frames proven by the pinned Docker dlopen smoke test. 43-02 added the `.info` (Apache-2.0, `vsimg` only, `need_fullpath=false`, no save states/cheats/memory descriptors), the MIT notice and pinned Debian provenance; the pinned Docker build is byte-reproducible across two clean trees, the artifact gate proves 25 exports/no `vs_*`/unversioned SONAME/libc-only, and `scripts/check.py` plus the 62-test macOS gate are unchanged.
