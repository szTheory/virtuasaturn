# Phase 9 AppKit Host and Automation Research

**Researched:** 2026-11-10  
**Domain:** Objective-C / macOS AppKit integration around the portable C17 core  
**Confidence:** MEDIUM (official Apple API docs checked; no GUI run)

<user_constraints>
## User Constraints

- Keep a small, dependency-free native AppKit host in Objective-C, isolated from the portable C17 machine; only guest pixel conversion and presentation belong in the host. [VERIFIED: `.planning/ROADMAP.md:120-122`]
- Use the actual `NSWindow` / `NSView` / responder path, copied guest `RGB555_BE` frames, and software bitmap capture. [RECOMMENDED by Phase 9 scope: `.planning/ROADMAP.md:97-102`]
- Keep host pacing and display scaling outside deterministic guest execution. Enable Objective-C/AppKit only on Apple builds; add no SDL runtime or mandatory LibFuturo dependency. [VERIFIED: `.planning/ROADMAP.md:120-122`]
- Preserve the existing rights, hardware, publication, and release stops in `.planning/AUTONOMY.md`.
</user_constraints>

## Summary

Use AppKit’s main event loop, a focused custom `NSView`, and a bounded main-thread pacing callback. Copy frames through the public C API, convert the copied big-endian RGB555 pixels into an AppKit bitmap, present that bitmap with interpolation disabled, and capture the same view through AppKit for integration evidence. Apple documents the event, view-capture, bitmap, focus-loss, timer, and close APIs below. [CITED: [NSApplication](https://developer.apple.com/documentation/appkit/nsapplication), [NSView capture](https://developer.apple.com/documentation/appkit/nsview/cachedisplay%28in%3Ato%3A%29), [NSBitmapImageRep](https://developer.apple.com/documentation/appkit/nsbitmapimagerep)]

**Primary recommendation:** production and automated integration should share one small AppKit host/view module; automation injects events into its real window/responder path and captures that view, while guest semantics and raw pixels remain asserted via public C observations. Do not treat synthetic events or bitmap capture as physical keyboard or monitor evidence.

## Phase Requirements

| ID | Research support |
|---|---|
| HOST-02 | A single AppKit view presents copied guest frames and static objective/control/failure text; guest owns gameplay and frame contents. [VERIFIED: `.planning/REQUIREMENTS.md:94-99`] |
| HOST-03 | Map key-down/up to a host-held logical state; clear on `windowDidResignKey:` and reset, then release at the documented guest input-sampling boundary. [VERIFIED: `.planning/REQUIREMENTS.md:100-102`; CITED: [windowDidResignKey](https://developer.apple.com/documentation/appkit/nswindowdelegate/windowdidresignkey%28_%3A%29)] |
| HOST-04 | Synthesize press/hold/release through AppKit, capture the actual view bitmap, assert guest progress/terminal/restart, then exercise close cleanup. [VERIFIED: `.planning/REQUIREMENTS.md:103-106`] |
| HOST-05 | Repeat fixed guest input and guest-time requests under changed host pacing/scaling; compare public guest results and raw frames. [VERIFIED: `.planning/REQUIREMENTS.md:107-109`] |

## Architectural Responsibility Map

| Capability | Primary tier | Secondary tier | Rationale |
|---|---|---|---|
| Guest rules, progress, terminal state, restart | Portable C core / guest | — | Phase 9 assigns these behaviors to executed SH-2 code and guest memory. [VERIFIED: `.planning/REQUIREMENTS.md:87-92`] |
| Keyboard mapping, pacing, conversion, window presentation | macOS host | AppKit view | Host maps real/synthetic keys to logical input and presents copied core frames. [CITED: [NSView](https://developer.apple.com/documentation/appkit/nsview)] |

## Standard Stack and Minimal Files

- Use Objective-C with system AppKit/Foundation only; no external package install or package-legitimacy audit is needed. AppKit owns windows, views, responders and the main event loop. [CITED: [NSApplication](https://developer.apple.com/documentation/appkit/nsapplication), [NSView](https://developer.apple.com/documentation/appkit/nsview)]
- CMake currently has `project(VirtuaSaturn LANGUAGES C)` and `set(CMAKE_C_STANDARD 17)`. Add `enable_language(OBJC)` inside an Apple-only branch, link AppKit only to Apple host targets, and leave the portable core target C-only. [VERIFIED: `CMakeLists.txt:3-7`; RECOMMENDED: `.planning/ROADMAP.md:120-122`]
- Minimal additions: `src/host/macos/appkit_host.h/.m` (shared window, responder, timer, frame conversion/presentation and shutdown); `src/host/macos/main.m` (app entry); `tests/appkit_host_integration.m` (same host module under an actual AppKit window). Keep the headless public-API evidence path separate.

## Public C API Contract and Important Cross-Phase Seam

- Current declarations, verbatim: `VS_PROFILE_DIRECT_DIAGNOSTIC = 1`, `VS_PROFILE_SHARED_DIAGNOSTIC = 2`, `VS_PROFILE_DIRECT_LOAD = 3`; `VS_VIDEO_FORMAT_NONE = 0`; `VS_VIDEO_FORMAT_RGB555_BE = 1`. [VERIFIED: `include/virtuasaturn/core.h:86-123`]
- Current frame contract, verbatim: “RGB555 uses Saturn bit fields B[14:10], G[9:5], R[4:0], with bit 15 clear, packed big-endian at 320x224 and 640 bytes per row.” It also says “frame_id counts each 1024 cumulative attempted dispatches; this synthetic boundary is not Saturn cycles, V blank, or calibrated display timing.” [VERIFIED: `include/virtuasaturn/core.h:257-269`]
- Use `vs_video_capability()` and `vs_instance_copy_video_frame()`; honor reported row stride, caller-owned destination capacity, frame identity, and unchanged outputs on unavailable/refused requests. [VERIFIED: `include/virtuasaturn/core.h:129-141,257-269,273-278`]
- Existing input seam, verbatim: “Logical active-high bits: Up,Down,Left,Right,Start,A,B,C,X,Y,Z,L,R (bits 0..12). This latch is diagnostic policy, not SMPC encoding.” Therefore Phase 9 must bind to the Phase 8 public guest-readable SMPC input contract once it exists; do not use `vs_instance_schedule_input()` as the playable controller. [VERIFIED: `include/virtuasaturn/core.h:234-238`; Phase 8 scope: `.planning/REQUIREMENTS.md:72-83`]
- The header states: “must serialize operations on each handle” and “no stable binary ABI is promised.” Keep host calls serialized on the AppKit main thread and use the installed public header/API only. [VERIFIED: `include/virtuasaturn/core.h:25-30`]

## Recommended Event, Frame, and Shutdown Flow

```text
synthetic NSEvent -> NSApplication queue -> real NSWindow -> first-responder NSView
                                      -> held logical keys -> Phase 8 input API at named guest boundary
bounded host callback -> finite C advance -> copied raw frame -> RGB555 conversion -> NSBitmapImageRep
NSView.drawRect: -> window; bitmapImageRepForCachingDisplayInRect: + cacheDisplayInRect:toBitmapImageRep: -> test capture
```

- For key events, construct `NSEvent` with `keyEventWithType:...windowNumber:...keyCode:` and post it using `NSApplication.postEvent:atStart:`. Apple documents that app event dispatch routes key events to the event’s `NSWindow`, which distributes them through its view hierarchy; the view must accept first-responder status and handle `keyDown:` / `keyUp:`. [CITED: [NSEvent keyEventWithType](https://developer.apple.com/documentation/appkit/nsevent/keyevent%28with%3Alocation%3Amodifierflags%3Atimestamp%3Awindownumber%3Acontext%3Acharacters%3Acharactersignoringmodifiers%3Aisarepeat%3Akeycode%3A), [NSApplication sendEvent](https://developer.apple.com/documentation/appkit/nsapplication/sendevent%28_%3A%29), [NSResponder keyDown](https://developer.apple.com/documentation/appkit/nsresponder/keydown%28with%3A%29)]
- Example API path: `[NSApp postEvent:keyDownEvent atStart:NO]`; post its matching key-up only after holding for the bounded guest step. Pump the app’s main loop to a fixed deadline and fail if the responder or guest assertion is not observed. The synthetic event proves only software dispatch, not physical keyboard input. [CITED: [NSApplication postEvent](https://developer.apple.com/documentation/appkit/nsapplication/postevent%28_%3Aatstart%3A%29)]
- Create a cache-compatible bitmap with `bitmapImageRepForCachingDisplayInRect:` and capture with `cacheDisplayInRect:toBitmapImageRep:`; the latter draws the view and descendants into that bitmap. Reuse only a correctly configured rep, check allocation, and use its `bitmapData` / `bytesPerRow` rather than assuming packed RGB rows. [CITED: [bitmapImageRepForCachingDisplayInRect](https://developer.apple.com/documentation/appkit/nsview/bitmapimagerepforcachingdisplay%28in%3A%29), [cacheDisplayInRect](https://developer.apple.com/documentation/appkit/nsview/cachedisplay%28in%3Ato%3A%29), [bytesPerRow](https://developer.apple.com/documentation/appkit/nsbitmapimagerep/bytesperrow)]
- Set `NSGraphicsContext.imageInterpolation` to `NSImageInterpolationNone` for pixel-preserving scaling; Apple describes that value as “No interpolation.” Test raw frame bytes separately from captured/presented view pixels so AppKit color conversion is not mistaken for guest output. [CITED: [NSImageInterpolationNone](https://developer.apple.com/documentation/appkit/nsimageinterpolation/high?language=objc), [imageInterpolation](https://developer.apple.com/documentation/appkit/nsgraphicscontext/imageinterpolation)]
- Use a repeating `Timer` only to schedule fixed bounded guest-time work. Apple documents timers as run-loop based, not real-time; invalidate the repeating timer on its installation thread. On `windowWillClose:`, clear held keys, invalidate timer, destroy the core handle, and allow normal termination after the last window closes. Exercise user-close handling with `performClose:`; `close()` bypasses `windowShouldClose:`. [CITED: [Timer](https://developer.apple.com/documentation/foundation/timer), [windowWillClose](https://developer.apple.com/documentation/appkit/nswindowdelegate/windowwillclose%28_%3A%29), [last-window termination](https://developer.apple.com/documentation/appkit/nsapplicationdelegate/applicationshouldterminateafterlastwindowclosed%28_%3A%29), [close](https://developer.apple.com/documentation/appkit/nswindow/close%28%29), [performClose](https://developer.apple.com/documentation/appkit/nswindow/performclose%28_%3A%29)]

## Validation and Limits

- AppKit integration: create the same production window/view; synthesize down, retain the hold across a bounded guest advance, synthesize up, drive the guest restart action, assert public guest memory plus raw-frame changes, capture the actual view bitmap, then call `performClose:` and assert timer/instance cleanup. Give every event/run-loop wait a finite deadline. [RECOMMENDED; HOST-04: `.planning/REQUIREMENTS.md:103-106`]
- Determinism: run the identical input schedule and guest-time budgets with different host timer intervals and view scales; compare guest results and raw frames exactly. A timer’s wall-clock firing cadence is not guest time. [CITED: [Timer](https://developer.apple.com/documentation/foundation/timer); HOST-05: `.planning/REQUIREMENTS.md:107-109`]
- Capture of an `NSView` establishes software-rendered view contents only; posted events establish software responder delivery only. Physical keyboard handling, compositor scanout, monitor output, and Saturn hardware accuracy remain unobserved. [CITED: [NSView capture](https://developer.apple.com/documentation/appkit/nsview/cachedisplay%28in%3Ato%3A%29); Phase 9 evidence boundary: `.planning/ROADMAP.md:97-102`]
- Keep C-core handles and caller buffers valid, disjoint as specified, and serialized; reject frame conversion/capture if allocation or frame-copy calls fail. Do not put files, host clocks, keyboard devices, scaling, or game rules into the deterministic core. [VERIFIED: `include/virtuasaturn/core.h:25-30,257-269`; `.planning/ROADMAP.md:120-122`]
- Security: use only fixed in-process key mappings and bounded frame buffers; keep no media parser or arbitrary file-loading path in the AppKit adapter. Preserve existing pointer-lifetime and serialization preconditions. [RECOMMENDED]
- Environment observed: Darwin, CMake 4.4.3, Apple Clang 21, Xcode 26.6. [VERIFIED: local tool probes] No GUI integration was run for this research-only task. [VERIFIED: this research session]

## Open Dependency

Phase 8’s guest-readable SMPC input API is not present in the inspected current header. Plan the host adapter against that public contract after Phase 8, preserving named sampling semantics; the present diagnostic input function is not a substitute. [VERIFIED: `include/virtuasaturn/core.h:234-238`; `.planning/REQUIREMENTS.md:72-83`]

## Assumptions Log — None (no `[ASSUMED]` technical claims; Phase 8 input API is an open dependency above)

## Sources

- Apple AppKit: [NSApplication event loop and dispatch](https://developer.apple.com/documentation/appkit/nsapplication), [postEvent](https://developer.apple.com/documentation/appkit/nsapplication/postevent%28_%3Aatstart%3A%29), [sendEvent](https://developer.apple.com/documentation/appkit/nsapplication/sendevent%28_%3A%29), [NSEvent keyEvent](https://developer.apple.com/documentation/appkit/nsevent/keyevent%28with%3Alocation%3Amodifierflags%3Atimestamp%3Awindownumber%3Acontext%3Acharacters%3Acharactersignoringmodifiers%3Aisarepeat%3Akeycode%3A).
- Apple view/bitmap: [NSView cache bitmap](https://developer.apple.com/documentation/appkit/nsview/bitmapimagerepforcachingdisplay%28in%3A%29), [NSView cache display](https://developer.apple.com/documentation/appkit/nsview/cachedisplay%28in%3Ato%3A%29), [NSBitmapImageRep initializer](https://developer.apple.com/documentation/appkit/nsbitmapimagerep/init%28bitmapdataplanes%3Apixelswide%3Apixelshigh%3Abitspersample%3Asamplesperpixel%3Ahasalpha%3Aisplanar%3Acolorspacename%3Abitmapformat%3Abytesperrow%3Abitsperpixel%3A%29), [imageInterpolation](https://developer.apple.com/documentation/appkit/nsgraphicscontext/imageinterpolation).
- Apple lifecycle: [windowDidResignKey](https://developer.apple.com/documentation/appkit/nswindowdelegate/windowdidresignkey%28_%3A%29), [windowWillClose](https://developer.apple.com/documentation/appkit/nswindowdelegate/windowwillclose%28_%3A%29), [Timer](https://developer.apple.com/documentation/foundation/timer), [UI responsiveness/main thread](https://developer.apple.com/documentation/xcode/understanding-user-interface-responsiveness).

**Research date:** 2026-11-10  
**Valid until:** 2027-02-10 for stable AppKit API shape; recheck before implementation.
