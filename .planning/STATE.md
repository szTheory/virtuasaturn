---
gsd_state_version: "1.0"
milestone: v1.9
milestone_name: Libretro core and first public release
current_phase: 46
current_phase_name: Packaging and release truth
current_plan: 4
status: executing
stopped_at: Completed 46-03-PLAN.md
last_updated: "2026-12-11T12:49:02.421Z"
state_head: 2a0f0138cd16f2700d4266d95d0415caf8bf31f2
progress:
  total_phases: 4
  completed_phases: 2
  total_plans: 11
  completed_plans: 10
  percent: 50
last_activity: 2026-12-11
last_activity_desc: Phase 46 execution started
---

# Project State

## Project Reference
See [PROJECT.md](PROJECT.md), [ROADMAP.md](ROADMAP.md), [REQUIREMENTS.md](REQUIREMENTS.md), [MILESTONES.md](MILESTONES.md) and the [prior-state archive](milestones/state-archive-2026-12.md).

**Core value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified. **Current focus:** Phase 46 — Packaging and release truth (43 executed with one deferred human check; 44-45 complete; 46-01 to 46-03 done).

## Current Position
Current Plan: 4
Total Plans in Phase: 4
Phase: 46 (Packaging and release truth) — EXECUTING
Status: Ready to execute

Progress: [█████░░░░░] 50%

## Boundaries
Linux x86_64 libretro core only. The deterministic machine stays untouched; RGB565 conversion, input scheduling and pacing live in the wrapper. No retail disc/BIOS/firmware, no commercial-game compatibility, no profile 6-9 graphics, no save states/rewind/netplay, no cheats, no PAL, no multitap/analog, and no 44.1 kHz in-core resampler. No protected firmware, games, saves, private paths or secrets in tracked artifacts or public CI. The `v0.1.0` release at milestone close is owner-approved after a clean public-history audit; push, tag and publication remain explicit owner stops until Phase 46. Existing stops remain in [AUTONOMY.md](AUTONOMY.md).

## Accumulated Context
- **v1.9 scope (2026-12-10):** 4 phases (43-46), 11 requirements across LIB/REL. An installable Linux x86_64 libretro core for RetroArch (Steam Deck), profile 5 only, Apache-2.0, first `v0.1.0` release at milestone close. See [libretro research](research/libretro-core/RESEARCH.md).
- **Machine boundary:** RGB555_BE output and the 512-tick audio cadence stay in the core; the wrapper converts to RGB565, maps input and paces frames; each `retro_run` advances 269,312 ticks in at most 4,096-tick chunks.
- **Audio:** declare `526 * fps` (about 31,470.58 Hz at 59.83 fps), not 44.1 kHz; no in-core resampler in v1.9.
- **Content:** `.vsimg` direct-load only (at most 64 KiB, even length, load/entry `0x06004000`); no retail disc/BIOS/firmware path.
- **Capability honesty:** `retro_serialize_size` 0, memory NULL/0, cheats no-ops; `.info` declares `savestate=false`, `cheats=false`, `memory_descriptors=false`. Apache-2.0 plus the vendored MIT `libretro.h` notice.
- **v1.8 remainder paused:** Phases 38-39 complete, Phase 40 executed with verification pending, Phases 41-42 deferred; v1.8 dirs archived under `milestones/v1.8-phases/`.
- **Budget baseline:** headless gate 62 tests, 300 s deadline; installed copy 221,037/262,144 B; tracer builder 51,459/65,536 B; `build/` ~2.2 GB. No product bound is raised in v1.9.
- **Phases 44-45 shipped:** `demo.vsimg` (9,024 B) and `reference-16-frame.wav` (33,708 B) pinned in CMake; profile-5 load, 269,312-tick chunked advance with per-chunk drain, RGB565 conversion, one callback/run, reset reload, guest-fault keep-last; 13-bit RetroPad map with current-tick scheduling, 526-frame/run batch submission (bit-exact WAV, 3,590-run soak), honest refusals and a no-wall-clock scan. 44 verified 11/11; 45 verified 13/13; 15 Info review findings open (non-blocking).
- **Phase 46-01:** release docs layer — `release/limits.txt` (11 canonical limits), `INSTALL.md`, `docs/release-notes-v0.1.0.md`, `release/CHECKLIST.md`; corrected Core Info/ES-DE guidance; limits in README and `.info`.

## Session Continuity
**Last session:** 2026-12-11T12:49:02.175Z
**Stopped at:** Completed 46-03-PLAN.md
**Resume file:** None

## Deferred Verification
| Phase | State | Resume |
|-------|-------|--------|
| 43 | verification_deferred_human | /gsd-verify-work 43 |
Deferred item: load the built core in a real RetroArch or Steam Deck; expect "VirtuaSaturn (direct-load)" and a black 320x224 frame. Owner deferred 2026-12-11; Phase 46's packaged release check re-covers it.

## Deferred Items
- Unknown `preferences` key in `.planning/config.json` (preserved unchanged): acknowledged, v1.4.
- Phase 38/39 and 43-45 `SECURITY.md` not produced; the explicit security audit remains an owner step (v1.8/v1.9). v1.8 Phase 40 verification and Phases 41-42: deferred, v1.8.

## Blockers
None.

## Performance Metrics
Phase 43: P01 ~20 min/9 files, P02 ~5 min/7 files. Phase 44: P01 7 min/2 tasks/5 files; P02 10 min/3 tasks/2 files. Phase 45: P01 13 min/3 tasks/2 files; P02 19 min/2 tasks/4 files; P03 7 min/3 tasks/6 files. Phase 46: P01 3 min/3 tasks/7 files; P02 5 min/3 tasks/2 files; P03 17 min/2 tasks/2 files.

## Decisions
- [v1.9]: 4 phases, 43-46; libretro core over a separate SDL/ES-DE host; profile 5 first; RGB565; `526 * fps` audio; `.vsimg` only; no fake save states/memory/cheats; Apache-2.0 with MIT `libretro.h`; first `v0.1.0` release at milestone close.
- [Phase 43]: 43-01 vendored MIT `libretro.h` (SHA-256 recorded), optional `VS_ENABLE_LIBRETRO` OFF by default with `-fvisibility=hidden` and a Linux version script, all 25 `retro_*` exports; 43-02 added the `.info`, MIT notice and pinned Debian provenance; the pinned Docker build is byte-reproducible across two clean trees and the artifact gate proves 25 exports/no `vs_*`/libc-only.
- [Phase 44]: 44-01 committed `demo.vsimg` (9,024 B, digest-pinned) with profile-5 load, chunked advance, RGB565 conversion and one callback/run; 44-02 proved reset reload, guest-fault survival, exact 269,312-tick pacing and documented honest limits.
- [Phase 45]: 45-01 mapped the 13 Saturn bits to RetroPad with current-tick scheduling and a 526-frame batch submit; 45-02 committed the 16-frame WAV reference (digest-pinned, bit-exact PCM, 44.1 kHz header is a label); 45-03 holds the capability refusals to the `.info` line for line and runs a self-tested no-wall-clock scan.
- [Phase 46]: 46-01: `release/limits.txt` is the canonical 11-limit list checked verbatim in the notes, README, `.info`, `INSTALL.md` and docs; `INSTALL.md` teaches Settings -> Directory Cores/Core Info and the Flatpak read-only `/app/share/libretro/info` override; ES-DE launches via `es_systems.xml`; the tarball digest is a `{{TARBALL_SHA256}}` placeholder for Plan 46-03; the Owner Deck check stays pending for the Plan 46-04 gate.
- [Phase 46]: 46-02: verify_release.py and audit_public_history.py are stdlib-only read-only gates; the audit splits findings public/local with merge-base and reports 35 local-only private-path blobs with zero public, secret, protected or large findings.
- [Phase 46]: 46-03: scripts/release.sh --check builds the pinned core, assembles the eight-member tarball, writes inner/outer checksums and generated notes, and runs the verifier and audit without mutation; --publish is gated on a clean tree, absent tag, passed milestone audit, headless check and zero public audit findings.
