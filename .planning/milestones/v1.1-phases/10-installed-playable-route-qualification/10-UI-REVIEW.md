# Phase 10 — Installed UI Parity Review

**Audited:** 2026-11-10
**Scope:** Installed-consumer parity for the unchanged Phase 9 production AppKit view.
**Baseline:** Inherited [09-UI-SPEC.md](../09-original-game-and-appkit-play/09-UI-SPEC.md). Phase 9's whole-view score was 16/24; its final focused visual disposition records the waiting/fault, surface, and line-height fixes. This scoped review does not rescore the unchanged design.

## Result

**Installed view parity: PASS.** Inspected the five requested native captures: `play-0.png`, `play-1.png`, `win-0.png`, `large-0.png`, and `fault-0.png`. All are readable states of the production view. Required objective, controls, Start guidance, and direct-load scope stay outside the guest raster. The smallest capture wraps the objective and keeps the controls group and key map visible; the large capture scales the guest frame without moving host copy over it. Gameplay and win pixels remain guest-authored. Fault shows the detailed red error and relaunch instruction, with no stale waiting copy. The dark semantic shell, blue focus/Start accent, and framed raster are consistent across states.

The capture set is current and tied to the installed route: `installed-consumer.json` is `pass` for run `e903cbae15ae4cd9994d3e517a6c9ae1`; its AppKit evidence reference matches the SHA-256 of `build/native/appkit-evidence.json` (`089308514ca20f7831281092f632e33d5a065b6cb71f8f0e34f3fab31fa3984a`). The current AppKit evidence map matches the five inspected PNGs byte-for-byte. Its app binary identity matches the installed app artifact, and recorded copied AppKit source hashes match the current production host files. The AppKit success record reports 270/270 synthetic events delivered, production-window responder capture, lifecycle pass, focus-loss clearing, and passing 2× backing-scale capture observations. This is existing run evidence; no tests or new UI interactions were run for this review.

| Inspected capture | Pixels | SHA-256 |
|---|---:|---|
| `play-0.png` | 1600×1120 | `249708bd28be4434f2cdc7f9d187ed628bf8b8e3a8909c03745ed9bf72986855` |
| `play-1.png` | 960×800 | `f127492c4bca82f40de41f5d7f978b37a90864f2e1c565a86169dbb0db07f4df` |
| `win-0.png` | 1600×1120 | `c3c4124aefae26d8de20039d4a132be6b6c58d93438a84e4a2c881bd89957b10` |
| `large-0.png` | 2560×1702 | `29634dcfb44801a2f45cbe45a7d832cb107c90571758a0e320780aa1e60bc9dd` |
| `fault-0.png` | 960×800 | `c1d743ca2c7bed851a7b2262579b16ca7e7d9d70bd6bd8c7ec3c2619a92985ed` |

## Findings and limits

- **No Phase 10 visual or copy parity gap found.** Phase 10 changes packaging and qualification only; it adds no view implementation or design token changes.
- **Evidence boundary:** raw guest pixels and captured-view samples are checked separately against the 10:7 frame contract. The guest image itself has a black background, so the screenshots alone cannot distinguish its black pixels from any black unused raster area. This does not establish physical keyboard delivery, monitor scanout, another display scale, or Saturn hardware behavior. Physical keyboard/scanout remain unobserved and are not a Phase 10 UAT gate.
- **No new interaction capture:** the inspected captures are the named production-view states from the current native evidence bundle.

## Files and artifacts inspected

- `.planning/milestones/v1.1-phases/09-original-game-and-appkit-play/09-UI-SPEC.md`, `09-UI-REVIEW.md`, `09-REVIEW-FIX.md`, and `09-UI-CHECK.md`
- `.planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-UI-SPEC.md`, `10-01-SUMMARY.md`, and `docs/qualification.md`
- `build/native/appkit-evidence.json`, `build/native/installed-consumer.json`, and the five named PNGs under `build/native/appkit-captures/`
- Current `src/host/macos/appkit_host.{h,m}`, `src/host/macos/main.m`, `tests/appkit_host_integration.m`, and `tests/appkit_host_runner.py` identities
