# Phase 14 Background Host Research

**Researched:** 2026-11-11  
**Scope:** Background AppKit automation and installed/profile-4 host seams. No app or test was launched.

## Requirements and Constraints

| ID | Requirement (verbatim) | Research support |
|---|---|---|
| GQUAL-01 | “One installed/relocated public consumer route reproduces both diagnostic and graphics-play expectations against the packaged canonical core.” | Compile the project-owned graphics-game consumer against the relocated package; feed it both admitted fixtures. |
| GQUAL-02 | “Required wrong-pixel/semantic and malformed/limit/fault controls fail sensitively; existing package/process controls are reused instead of duplicated.” | Reuse existing graphics-game and install/process runners; add only the new profile-4 expected-result controls. |
| GQUAL-03 | “Automated host/test launch runs in the background by default, preserving ordinary interactive use; necessary production-view smoke observes the new route without taking focus.” | Use explicit test-only background mode and a windowless production-view capture; preserve normal interactive launch branch. |
| GQUAL-04 | “Relevant native/sanitizer canonical checks establish regression and new-route acceptance; measured stage costs, coverage dispositions and concrete change triggers are retained.” | Use exact native selection, paired sanitized installed consumer, measured stages and scope-specific evidence. |

Source: `[VERIFIED: .planning/REQUIREMENTS.md:39-42]`.

## Recommendation

Keep normal `virtuasaturn-appkit --image FILE` on its existing regular interactive path. Give automation an explicit `--automation-background` mode and make each test launcher select it by default. Use `NSApplicationActivationPolicyProhibited` for that mode and do not create/order a window, key a window, or request activation. Apple says Prohibited apps cannot be activated and may not create windows; Accessory is insufficient because it may be activated programmatically or by clicking a window. `[CITED: https://developer.apple.com/documentation/appkit/nsapplication/activationpolicy-swift.enum/accessory?language=objc]`

The host must therefore separate view setup/timer/frame refresh from its window-opening method. Build the same production `VSGameView` without a window, advance the new guest on its bounded AppKit timer, update its image, then capture with `cacheDisplayInRect:toBitmapImageRep:`. Apple documents that method as drawing the view and descendants into a bitmap. Detached-view behavior is not proven by current code or docs; make it the first compile-only plus bounded no-focus smoke preflight. If it cannot render, stop before any native focus-capable run and report the blocker for a policy decision. `[CITED: https://developer.apple.com/documentation/appkit/nsview/cachedisplay%28in%3Ato%3A%29?language=objc]`

Do not use `makeKeyAndOrderFront:`: Apple specifies it both fronts the window and makes it key. `orderFront:` does not key it, but still puts it on-screen; it is unnecessary for an offscreen capture. `[CITED: https://developer.apple.com/documentation/appkit/nswindow/makekeyandorderfront%28_%3A%29?changes=_1_8]`

### Exact profile-4 path

- The public enum quote is: `VS_PROFILE_DIRECT_LOAD = 3,` and `VS_PROFILE_DIRECT_LOAD_GRAPHICS = 4`. `[VERIFIED: include/virtuasaturn/core.h:105-110]`
- The host currently constructs the profile-3 instance (`appkit_host.m:127-130`), asks video capability for profile 3 and requires `frame_id == tick/1024` (`appkit_host.m:263-272`). Profile-4 docs say: “Frame identity advances once per successful graphics transaction, independently of sample counter and elapsed ticks.” The profile-4 host path must select `VS_PROFILE_DIRECT_LOAD_GRAPHICS`, query that capability, and preserve the copied frame identity rather than impose profile-3 cadence. `[VERIFIED: src/host/macos/appkit_host.m:127-130,263-272; docs/original-graphics-game.md:33-34]`
- Supply the `program.bin` emitted by the existing `original_graphics_game_fixture` target; CMake declares its output as `"${ORIGINAL_GRAPHICS_GAME_FIXTURE_DIR}/program.bin"`. Its separate guest owns input, VDP1 commands, and rendered states. The existing AppKit wrapper and installed-consumer loop use `resources/original-game.bin`, so they currently exercise the old profile-3 route. `[VERIFIED: CMakeLists.txt:308-324; tests/installed_consumer.py:433-443; docs/original-graphics-game.md:3-17]`
- Include `tests/fixtures/vdp1-diagnostic` as the independent diagnostic route. Its current strict runner invokes the diagnostic C consumer plus engine and overflow children; compile all three against the relocated package and reuse `vdp1_diagnostic_contract_runner.py` with its existing manifest/vector inputs. `[VERIFIED: CMakeLists.txt:243-263; tests/vdp1_diagnostic_contract_runner.py:398-423]`
- Add both profile-4 public consumers to `tests/installed/CMakeLists.txt` linking `VirtuaSaturn::virtuasaturn`; extend `tests/installed_consumer.py` to run the diagnostic and graphics-game runners with their fixture/manifest/vector inputs. Keep existing relocated package isolation, bad-input/process controls, and old-profile observations. `[VERIFIED: tests/installed/CMakeLists.txt:14-47; tests/installed_consumer.py:348-455]`

### Safety acceptance

- Assert the automation branch reports Prohibited policy and has no visible/key window, no first responder, and zero own-app activation/key/order notifications throughout startup, timer progress, capture, and close. Assert source path contains no activation, key, or order-front request. Record events with timestamps/counts.
- Do not assert that some other app remains frontmost: user app switching is allowed. Only fail if VirtuaSaturn itself activates, gains a key/visible window, or emits an ordering event. No timeout may trigger an interactive fallback.
- Bound guest time with `stopAtTick`, wall time/process lifetime with the existing runner deadline and cleanup, and require timer callbacks, a completed profile-4 frame, actual production-view capture, and independent expected capture pixels. Keep the regular interactive branch on Regular policy and existing key-window setup; do not launch it during this background qualification.
- Existing `appkit_host_integration` is not a background test: it explicitly activates, keys, transfers focus, and restores the window (`tests/appkit_host_integration.m:323-343`). Reuse its stable logical-input/responder evidence only where unchanged; the new smoke should not execute those focus sections.

### Rights boundary

Use only the project-authored local fixtures. The graphics-game manifest explicitly limits the owner authorization to “local development and verification use in this repository” and says the assembled output has no public redistribution grant. Keep the new guest out of public CI or redistribution unless documented permission is added. `[VERIFIED: tests/fixtures/original-four-cell-graphics/manifest.json:10-14]`

### Preflight before any native run

1. Build/verify the new fixture locally; inspect fixture provenance and confirm profile 4 is selected by the smoke. No native process starts during this step.
2. Compile only the changed app/test targets. Inspect the background branch for prohibited policy and absence of window creation/activation/key/order calls.
3. Run `ctest -N -R '^appkit_host_integration$'` in each intended build tree and inspect the exact fixture/setup insertion. The current test requires `installed_route`; verify setup only builds/copies artifacts and does not start native consumers before running it. `[VERIFIED: CMakeLists.txt:356-361]`
4. Run the background installed smoke only after the windowless capture preflight succeeds; then run the scoped native/sanitizer canonical selections. Record stage durations and avoid duplicating existing package/process controls.

## Assumptions and Open Question

| Claim | Status | Risk |
|---|---|---|
| A detached `VSGameView` can complete layout and production `drawRect:` through bitmap caching while `NSApp` uses Prohibited policy. | `[ASSUMED]` | If false, the chosen no-focus smoke needs a different documented AppKit mechanism; do not fall back to an activatable window without a decision. |
| AppKit's main run loop can service the existing bounded timer under Prohibited policy with no window. | `[ASSUMED]` | Timer smoke may require a dedicated run-loop driver while keeping activation prohibited. |

## Sources

- Apple AppKit activation policy, Accessory and Prohibited semantics: [NSApplicationActivationPolicyAccessory](https://developer.apple.com/documentation/appkit/nsapplication/activationpolicy-swift.enum/accessory?language=objc)
- Apple AppKit view bitmap capture: [cacheDisplayInRect:toBitmapImageRep:](https://developer.apple.com/documentation/appkit/nsview/cachedisplay%28in%3Ato%3A%29?language=objc)
- Apple AppKit key/front semantics: [makeKeyAndOrderFront(_:)](https://developer.apple.com/documentation/appkit/nswindow/makekeyandorderfront%28_%3A%29?changes=_1_8)
- Repository observations are cited inline by file and line.
