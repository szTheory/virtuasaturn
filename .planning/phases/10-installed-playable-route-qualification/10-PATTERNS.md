# Phase 10: Installed Playable-route Qualification - Pattern Map

**Mapped:** 2026-11-10 · **Frozen source:** `fcf08d4` · **Payload:** 12 files, 155,839 bytes

## File Classification and Closed Copy Set

Extend the existing installed batch harness and external CMake consumer. The exact runtime source/resource payload is:

| Path | Role / flow | Bytes |
|---|---|---:|
| `tests/installed/CMakeLists.txt` | config / package request-response | 1,142 |
| `tests/installed/consumer.c` | test / request-response | 22,476 |
| `src/host/macos/appkit_host.h` | provider interface / request-response | 1,427 |
| `src/host/macos/appkit_host.m` | provider / event-driven | 16,305 |
| `src/host/macos/main.m` | controller / event-driven | 1,715 |
| `tests/appkit_host_integration.m` | test / event-driven | 22,981 |
| `tests/original_game_contract.c` | test / request-response | 12,439 |
| `tests/appkit_host_runner.py` | test harness / process batch | 8,287 |
| `tests/original_game_record.py` | test harness / process batch | 6,806 |
| `tests/interaction_record.py` | utility / bounded process I/O | 49,491 |
| `tests/fixtures/original-game/manifest.json` | resource metadata / transform input | 11,550 |
| generated `build/native/fixtures/original-game/program.bin` | resource / guest image input | 1,220 |

Total payload is **155,839 bytes**. Use `lstat` before opening each manifest entry; admit regular non-symlink files only, cap each at **65,536 bytes**, and cap the aggregate at **196,608 bytes (192 KiB)**. The generated image is 1,220 bytes (SHA-256 `00c617f02130ce4692f3f57f575ea4e8210cd9d31309b5d46aac1ef9b972c63d`); the game contract and both runners enforce the public 65,536-byte image ceiling. `tests/installed_consumer.py` is the copy/relocate driver, not a payload entry.

**Closed local include/import graph:** `appkit_host.m`, `main.m`, and `appkit_host_integration.m` each import the copied `appkit_host.h`; that header imports AppKit and `<virtuasaturn/core.h>` from the relocated installed package. `original_game_contract.c` and `installed/consumer.c` also use only the installed public core header. Both Python runners import the copied `interaction_record.py`, whose remaining imports are Python standard library modules. Do not copy `core.h`, private headers, or source-tree libraries. The image is copied as a generated resource; its `.s` source and builder are not runtime dependencies. All named source analogs are git-tracked; the generated image is an observed build artifact, not a source analog.

## Pattern Assignments

- **Install/relocate driver:** `tests/installed_consumer.py:58-110` is the direct analog: owned temp root outside checkout/build, one install then prefix rename, external Release configure, registry disabled, and compile/link/header/archive inputs checked against forbidden roots. Extend its explicit copy loop at `:71-72`; preserve the single install and actual-input audit.
- **Package absence/recovery:** reuse `tests/installed_consumer.py:144-164`: hide config/archive/header individually, require the intended configure/build failure, restore in `finally`, then require the same consumer semantics. Do not add duplicate package-removal controls.
- **External CMake consumer:** `tests/installed/CMakeLists.txt:13-22` uses `NO_DEFAULT_PATH`, exports package inputs, and links `VirtuaSaturn::virtuasaturn`; `tests/installed/consumer.c:1-4` includes only the installed public header. Add copied game/AppKit targets to this project and retain imported-package-only linking.
- **Production route and observations:** copy the named Phase 9 sources verbatim. `appkit_host.h:3-4,14-35` defines the local host interface and public-core dependency; `main.m:10-29` runs the real AppKit application; `appkit_host_integration.m:81-123` separates guest/raw-frame checks from capture of the production view. `original_game_contract.c:164-179` admits the explicit regular image. The runner identity/semantic checks are in `original_game_record.py:66-86` and `appkit_host_runner.py:68-101`.
- **Process controls:** `tests/interaction_record.py:73-149` provides the existing capped pipe collector, process-group termination/reap, and bounded reads; reuse it from both copied runners.

## Metadata

**Search scope:** named installed harness, external consumer, Phase 9 production AppKit/game sources and their direct runners/helper only. **No new project-local include/import dependency found.**
