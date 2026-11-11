# Phase 13 Composition and Play — Pattern Map

**Mapped:** 2026-11-10  
**Scope:** Composition/publication and distinct original guest; current core, diagnostics, fixtures.

| Target seam | Closest analog | Reuse / caution |
|---|---|---|
| `include/virtuasaturn/core.h` | Profile-4 metadata, work query, copied frame API | Append profile-stage truth and composition state without changing old ordinals/refusal semantics; output remains caller-owned. |
| `src/core.c` | `graphics_step`, `clear_execution_state`, `vs_instance_copy_video_frame` | Add one post-CPU compose unit and persistent cursor; keep profile-3 `publish_vdp2_frame` path intact. Add separate staged/published frame slots and swap index only on final pixel. |
| `tests/vdp1_diagnostic_contract.c` | `drawing_partition`, `no_frame`, overlap observation | Promote retained composition cases to active public assertions; check pixels, completion, identity, work counters, canaries and refusal preservation. Avoid private renderer-state oracles. |
| `tests/fixtures/vdp1-diagnostic/expected-vectors.json` | Existing authored drawing/lifecycle literals | Activate `composition_cases`, `retention`, `reset_reload_publication`, and `composition_limit` only when contract assertions exist; add explicit disabled/unsupported controls. |
| `tests/fixtures/vdp1-diagnostic/program.s` | Independent diagnostic sprite list | Keep the known diagnostic-only sequence absent from gameplay; no fixture recognition in core. |
| New original graphics-play fixture | `tests/fixtures/original-game/` + `original_game_contract` | New source/manifest/independent semantic expectations; guest owns sprite commands, SMPC-visible input, state transitions, ending and replay. Do not alter v1.1 fixture. |
| Fixture build and test wiring | `scripts/build_sh2_tracer.py`; `CMakeLists.txt` VDP1/original-game targets | Extend closed builder registry and CMake dependencies with offline reproducible source builds; bounded runner, wrong-pixel/semantic negative controls. |
| `docs/graphics-profile.md` | Phase 12 contract section | Update implemented stage and availability, composition work/cursor/sampling/publication semantics, disabled/fault outcomes, and evidence limits in one authority. |

## Execution and validation shape

1. Keep guest state and all device work in canonical profile 4. Per timestamp: due input, due SMPC, one CPU attempt, then at most one charged VDP1/VDP2 device unit; CPU fault skips device work. `[VERIFIED: docs/graphics-profile.md:221-240; src/core.c:1490-1510]`
2. On accepted change, validate/latch active config, swap VDP1 ownership, initialize cursor and private candidate. Each pixel unit reads immutable displayed VDP1 word plus live unread NBG0 word, composites to RGB555, advances cursor and charges composition/transaction counts. Only the last pixel commits candidate bytes and identity.
3. Tests use fresh instances for whole/one/tiny/irregular partitions; compare semantic guest result, full raw frame and identity. Add fault-after-valid-frame, not-ready/reset/reload, disabled output, unsupported config, canary/refusal, and source mutation on both sides of cursor. Assert maximum cursor/work and completion boundary.
4. Gameplay is a separate original source-built image with guest-owned sequence and repeatable logical input schedules. Host assertions read guest semantic markers and copied frames; a diagnostic-only sequence must still work independently.

## Compatibility and scope edges

- Preserve profile-3 frame cadence and all existing fixture owners; `graphics_legacy_game` remains the prior behavioral owner. `[VERIFIED: docs/graphics-profile.md:280-302; CMakeLists.txt:300-323]`
- No polygon/scaled/flipped sprites, palette/CRAM, blending, general interrupts/timing, audio, firmware/retail boot, host drawing, extra dependency, or hardware accuracy claim. `[VERIFIED: .planning/ROADMAP.md:86-92; docs/graphics-profile.md:244-276]`
- Tests are planned only; this research did not execute them or launch apps.
