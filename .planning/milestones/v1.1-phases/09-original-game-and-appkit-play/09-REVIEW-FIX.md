---
phase: 09-original-game-and-appkit-play
fixed_at: 2026-11-10T23:01:41Z
review_path: .planning/milestones/v1.1-phases/09-original-game-and-appkit-play/09-REVIEW.md
iteration: 1
findings_in_scope: 2
fixed: 2
skipped: 0
status: all_fixed
qualification_status: passed
---

# Phase 9: Code Review Fix Report

Two scoped corrections were applied: the one code-review warning and the UI
review's waiting/fault correction, including its concrete grouping/typography
contract gaps. No findings were skipped. Final native and sanitizer canonical
qualification passed after the scoped harness resource/work reductions below.

## Fixed Issues

### WR-02: Required AppKit test ignores the CMake feature toggle

**Files modified:** `scripts/check.py`  
**Commit:** `b95a705`  
**Status:** fixed

Darwin canonical configuration explicitly passes `-DVS_ENABLE_APPKIT=ON`,
overriding an old disabled cache while keeping the real GUI test and evidence
mandatory. Raw CMake C-only configuration remains supported. This deliberately
adapts the review suggestion to preserve canonical qualification coverage.
Python AST parsing and rereading passed. A seeded native cache with AppKit OFF
was restored to ON by the canonical check, which passed.

### UI follow-up: Waiting/fault state and minimum-size copy

**Files modified:** `src/host/macos/appkit_host.m`, `tests/appkit_host_integration.m`  
**Commit:** `3f3930f`  
**Status:** fixed; independent phase verification pending

Waiting copy is a wrapped native label using the available image-area width,
hidden after a guest frame arrives or a fault occurs. The information/status
group uses its semantic background and a native separator outline; the latter
keeps the group visible when dark-appearance semantic backgrounds coincide.
Paragraph styles explicitly set the contracted role line heights, including
dynamic status text. The Start guidance retains its semantic accent.

Focused native assertions check complete waiting copy and its measured wrapping,
separation from exterior labels at 480×400, hiding on fault, and role line
heights. Two extra startup PNGs capture the production view. Existing gameplay,
fault lifecycle, real responder, guest pixel and failure-control checks remain.
The independent phase verifier can assess the automated and visual evidence
below; no human UAT is required for the observed software behavior.

### Resource-bound follow-up

**File modified:** `tests/appkit_host_integration.m`  
**Commit:** `58f3a6f`

An observation-scoped autorelease pool now drains transient full-view captures
and converted bitmaps after each checkpoint. The unchanged observation function
retains baseline and result evidence through its existing arrays. All 100 capture
assertions, guest/input policies and deadlines remain intact. The prior main-only
pool allowed these temporaries to live until process exit; this structural
lifetime issue is source-grounded. Its causal contribution to the previous
timeout is unproven. Concurrent CPU contention was observed by the orchestrator;
that correlation also does not establish causation. Other processes were untouched.

**Further harness commit:** `3614ece`

Unnamed checkpoints capture the actual production raster with `cacheDisplayInRect`;
named UI states retain full-view captures. All 100 semantic/raw/captured-pixel
assertions remain. Mapping subtracts the crop origin, checks bitmap/backing
geometry, and independently checks sample coordinates through AppKit backing
conversion, including its unflipped Y axis. An initial mapping assertion exposed
that axis difference; it was diagnosed before correction and retesting.

Four observation-only negative controls share one actual host stopped at the
same ready tick, avoiding three redundant readiness runs. Withheld-input still
uses real native play with events suppressed; missing-frame still uses a fresh
host before its first frame. All six exact failure classifications and host
cleanup assertions remain. No core, guest, event policy or deadline changed.

## Verification

All builds and gates ran in the **main checkout**, as configured by
`workflow.use_worktrees=false`. Objective-C targets compiled with the project's
warning-as-error settings; affected sections were reread and `git diff --check`
passed. No deadlines were increased.

| Final source run | Result | Elapsed | Evidence |
|---|---|---:|---|
| `./scripts/check.sh` | pass | 18.951099 s | `build/native/check-evidence.json` |
| `./scripts/check.sh --sanitize` | pass | 39.726564 s | `build/sanitize/check-evidence.json` |

Earlier sanitizer attempts reached the unchanged child or aggregate deadline.
Each failure was inspected before another source correction or retry. Pooling
and cropping alone did not establish sufficient aggregate margin; repeated
negative-control readiness was then removed. The final focused native/sanitizer
gates both passed before the necessary canonical source-identity refresh.

| Final canonical AppKit measurement | Native | Sanitizer |
|---|---:|---:|
| Success child (11 s limit) | 4.423944 s | 8.510655 s |
| Native failure controls | 0.706897 s | 1.287572 s |
| Production launch/close | 0.406846 s | 0.589812 s |
| Overall harness (14 s limit) | 6.241184 s | 11.309011 s |

Final sanitizer margins are 2.489345 s for the success child and 2.690989 s for
the aggregate harness. CTest's 15-second and canonical 58-second bounds remain.
Both final source-identity sets match the committed files. During the final
focused gates, `/usr/bin/time -l` reported command-level maximum resident sizes
of 222,052,352 bytes native and 636,141,568 bytes sanitizer, with zero reported
swaps. These are not GUI-only attribution; no comparable pre-fix RSS baseline
exists. Changes in contention prevent attributing the timing delta to one cause.

Final native evidence SHA-256:
`7e2235252ed9abdf9b81bb2e000ebf2e7fe22ee89aa9b805fa03c393236c54b5`.
Final sanitizer evidence SHA-256:
`b547c47d8a6d4ba1baac42ecbc806d2194f1639fcab41d8bcdd191e44f0e5897`.

### Focused production-view inspection

Personally inspected native `waiting-0.png`, `fault-0.png` and `play-1.png`
under `build/native/appkit-captures/`, all at 480×400 logical points (2× backing).
The full waiting sentence, including “completes.”, fits; fault shows no stale
waiting copy and retains complete readable fault/relaunch text; gameplay remains
guest-owned. Group outline, hierarchy and Start accent are visible. This is a
focused disposition of the prior UI findings, not a repeated whole-app audit or
new pillar score. After the harness-only fixes, current native and sanitizer
captures have the same hashes, retaining this inspection without a repeated audit.

| Inspected capture | SHA-256 |
|---|---|
| `waiting-0.png` | `b88d66132002926e45cdd4d404956db8f9fd60f6ac8c39e1f47c220980e9bc3f` |
| `fault-0.png` | `c1d743ca2c7bed851a7b2262579b16ca7e7d9d70bd6bd8c7ec3c2619a92985ed` |
| `play-1.png` | `f127492c4bca82f40de41f5d7f978b37a90864f2e1c565a86169dbb0db07f4df` |

The original eight recorder captures remain hashed in `appkit-evidence.json`;
the additional waiting capture identity is recorded here. Software rendering
and event routing are observed; physical keyboard, monitor and Saturn hardware
behavior remain outside this evidence. Prior WR-01 remains resolved by the
existing tool-hash comparison, without imposing historical platform pins.

## Handoff

The orchestrator owns this uncommitted report and independent phase verification.
No known review-fix blocker remains. No further cosmetic changes, publication or
owner action were initiated; no user action is needed for this local handoff.
