# Requirements: VirtuaSaturn v1.9

**Defined:** 2026-12-10
**Core Value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.
**Milestone:** v1.9 — Libretro core and first public release (Linux x86_64, profile 5, Apache-2.0)

## v1.9 Requirements

### Core ABI and build (LIB)

- [x] **LIB-01**: A Linux x86_64 `virtuasaturn_libretro.so` exports all 25 required libretro symbols; `nm -D` shows exactly the required set, `readelf -d` shows the expected SONAME, and `ldd` shows libc only.
- [x] **LIB-02**: `retro_get_system_info` reports the core name/version and the `.vsimg` extension; `retro_get_system_av_info` reports 320x224 RGB565 and the model-derived frame rate; `retro_set_environment` negotiates the pixel format and input descriptors.
- [x] **LIB-03**: `retro_load_game` validates a `.vsimg` direct-load image (at most 64 KiB, even length, load/entry `0x06004000`), creates a profile-5 instance, loads it, and rejects malformed or oversized content with a clear message rather than crashing.
- [x] **LIB-04**: `retro_run` advances one 269,312-tick video frame in at most 4,096-tick chunks, converts the machine's RGB555 big-endian frame to RGB565 in the wrapper, and presents exactly one frame per run (duplicating the last frame when no new composition exists).
- [x] **LIB-05**: The 13 Saturn pad bits map to RetroPad IDs; Left/Right move the authored demo's player, A collects, and Start restarts; input is scheduled at the current tick without wall-clock sleeps.
- [x] **LIB-06**: Audio drains the FIFO after every advance and submits 526 S16 stereo frames per run through `retro_audio_sample_batch`, declaring the derived `526 * fps` rate; a 60-second run has no underrun or desync.
- [x] **LIB-07**: `retro_reset` reloads the stored `.vsimg`; `retro_serialize_size` returns 0; `retro_get_memory_data`/`retro_get_memory_size` return NULL/0; save states, cheats, rewind and netplay are declared unavailable rather than faked.
- [x] **LIB-08**: A pinned Linux x86_64 Docker recipe builds the `.so` reproducibly, and a smoke test dlopens it, checks the 25 exports and loads a trivial `.vsimg`.

### Packaging and release (REL)

- [x] **REL-01**: RetroArch and Steam Deck install/launch instructions cover native and Flatpak core directories, the `.info` file, and an ES-DE-compatible launch path; a fresh Deck installs the tarball and runs the bundled `demo.vsimg` with sound and controls.
- [x] **REL-02**: The first public release (`v0.1.0`) carries the `.so`, `.info`, LICENSE/NOTICE, `SHA256SUMS` and honest limits (no retail disc/BIOS/firmware; profile-5 graphics; synthetic time; no save states), and is published on the existing public repository after a clean public-history audit.
- [x] **REL-03**: The end-of-milestone release cadence is recorded and repeatable: a release script/checklist builds the artifact, writes checksums and notes, tags, and publishes; later milestones publish incremental cores.

## Future Requirements (deferred)

- **Retail disc/BIOS/firmware boot** — no CD subsystem, IPL, or firmware path; rights-sensitive.
- **Profile-9 graphics in the core** — profiles 6-9 report `audio_available=0`; a combined audio+profile-9 profile is machine work.
- **Save states, rewind, run-ahead, netplay** — the snapshot API is `VS_UNSUPPORTED`.
- **44.1 kHz in-core resampler** — declare the model rate first; resample later.
- **PAL, multitap, analog/3D pad, keyboard, mouse, light gun** — one digital pad, NTSC presentation only.
- **Cheats and memory search** — no memory descriptors.
- **Retail compatibility claims** — none until the disc path and evidence exist.

## Out of Scope

| Feature | Reason |
|---------|--------|
| `.cue`/`.bin`/`.chd` content | No CD/BIOS/firmware path; advertising them would be false |
| Commercial game compatibility | The core runs authored direct-load images only |
| XRGB8888 or 0RGB1555 primary output | RGB565 is the least-conversion, best-supported trade |
| Changing the machine's RGB555/audio cadence for libretro | Convert in the wrapper; keep the deterministic core unchanged |
| Fake save-state/memory/cheat support | Honest capability declarations are required |
| Wall-clock sleeps in `retro_run` | Frontend paces the core; deterministic ticks only |

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| LIB-01 | Phase 43 | Complete |
| LIB-02 | Phase 43 | Complete |
| LIB-08 | Phase 43 | Complete |
| LIB-03 | Phase 44 | Complete |
| LIB-04 | Phase 44 | Complete |
| LIB-05 | Phase 45 | Complete |
| LIB-06 | Phase 45 | Complete |
| LIB-07 | Phase 45 | Complete |
| REL-01 | Phase 46 | Complete |
| REL-02 | Phase 46 | Complete |
| REL-03 | Phase 46 | Complete |

**Coverage:**
- v1.9 requirements: 11 total
- Mapped to phases: 11
- Unmapped: 0

**Paused v1.8:** Phases 38-39 complete; Phase 40 executed with verification pending; Phases 41-42 deferred. The v1.8 requirements and roadmap are archived at `milestones/v1.8-REQUIREMENTS.md` and `milestones/v1.8-ROADMAP.md`.

---
*Requirements defined: 2026-12-10*
*Last updated: 2026-12-10 after creating the v1.9 roadmap (Phases 43-46)*
