# Phase 32 — v1.7 headless baseline

**Recorded:** 2026-12-09
**Scope:** BOUND-04. This record measures the headless gate and installed payload that
Phase 32 hands to later phases. It is a software-model observation, not hardware,
native, canonical or release evidence.

## Git identities

| Label | Commit | Meaning |
|---|---|---|
| Execution HEAD | `6591f07c4517a5d90edd1beade63f3fa10d91085` | HEAD at Phase 32 plan execution (a3e68a5 or later; a3e68a5 is the phase-plan commit) |
| Pre-plan baseline | `5e0ae49` | Auto-generated Phase 32 context, before plan execution |

## Test sets

`scripts/check.py` holds three literal sets; on macOS the native set includes the two
AppKit tests.

| Set | Count | Notes |
|---|---:|---|
| Headless | 51 | `scripts/check.sh --headless` acceptance surface |
| Native | 7 | `installed_consumer`, `installed_copy_contract`, `installed_graphics_contract`, `installed_audio_contract`, `original_game_contract`, `appkit_background_smoke`, `appkit_audio_smoke` |
| Required | 58 | Headless ∪ native, disjoint |

Headless and native are disjoint and their union equals the required set (verified).

## Installed payload

`python3 -B tests/installed_consumer.py --build-dir build/headless --inventory-only --no-native`
reports:

| Field | Value |
|---|---:|
| `actual` | 221,037 B |
| `aggregate` | 262,144 B |
| Free | 41,107 B |
| Slack against the 40,000 B guard | 1,107 B |

The inventory status is `pass`; it does not install or launch anything.

## Unchanged bounds

No bound is raised in v1.7. All of the following stay at their pre-Phase-32 values:

| Bound | Value |
|---|---:|
| Headless deadline | 300 s |
| Canonical deadline | 58 s |
| Tick caps | three × 200,000 |
| Installed copy cap | 262,144 B |
| Installed guard | 40,000 B |

## Acceptance surface

`./scripts/check.sh --headless` is the developer and automatic gate. Its record is
non-canonical and lists native tests as not run. A headless pass is never reported as
canonical evidence.
