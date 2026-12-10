# Phase 33: Visible frame artifact - Context

**Gathered:** 2026-12-10
**Status:** Ready for planning
**Mode:** Auto-generated (autonomous smart discuss; all decisions reversible technical)

<domain>
## Phase Boundary

A developer can run a build-tree headless frame path that runs an existing original guest on profile 7 and writes a bounded, inspectable PPM (and optional profile-5 WAV) whose bytes equal the published frame. This is observability, not new machine capability. It covers OBS-01 and OBS-02 only.

</domain>

<decisions>
## Implementation Decisions

### Surface
- Add a `--frame` mode to the existing build-tree `virtuasaturn-headless` executable (no new installed binary, no new dependency). The mode takes an image path, a profile (6/7), a tick budget, and an output path. It is build-tree-only and not installed.
- Keep the existing modes unchanged. New flags are documented as a public CLI surface but not a release/install promise.

### Artifact
- PPM P6, 320x224, RGB24. The 215,040-byte bound applies to the 320*224*3 pixel payload; the ASCII header is separately bounded and recorded (total <= 215,060 bytes).
- RGB555-to-8-bit rule: bit replication (`r8 = (r5 << 3) | (r5 >> 2)`, same for g/b), recorded in the output metadata and the contract. No new dependency.
- Sidecar JSON metadata beside the PPM: profile, tick, frame_id, width, height, stride, format, pixel-payload bytes, total bytes, and the RGB555-to-8-bit rule. Bounded small.
- Output stays under `build/`; it is never installed, committed or published. The artifact is presentation, not correctness or a release claim.
- Optional profile-5 WAV: S16 stereo at the existing 44,100 Hz host label, written beside the frame when `--wav` is requested; if it complicates the phase, record a de-scope with the reason.

### Controls
- A wrong-pixel control (mutate one PPM pixel and require the comparator to fail) and a truncated-frame control (short buffer or missing frame) must fail closed with a typed error.
- The PPM pixels must equal the `vs_instance_copy_video_frame` bytes under the pinned rule; the test compares the actual copied frame, not a re-render.

### Claude's Discretion
CLI flag spelling, exact sidecar key order, PPM header comment, and the WAV chunk layout are at Claude's discretion. Reuse existing headless/record and bounded-process patterns; do not invent a framework.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `src/headless.c` existing modes and record writers; `src/core.c` `vs_instance_copy_video_frame`; `tests/original_graphics_game_runner.py` PNG writer pattern; `tests/bounded_process.py` for bounded children.

### Established Patterns
- Headless-only gate `./scripts/check.sh --headless`; non-canonical evidence; no native/AppKit; no product bound raise; typed refusals; test-owned artifacts under `build/`.

### Integration Points
- `src/headless.c`, `CMakeLists.txt` (if a new test is registered), `docs/api-contract.md`/`docs/qualification.md` for the presentation-only note, and the phase record.

</code_context>

<specifics>
## Specific Ideas

See `.planning/research/v1.7-scope/SUMMARY.md` (OBS-01/02), `.planning/research/v1.7-scope/advice/LENS-VISIBLE-RESULT.md`, and the owner-approved visible-result phase. The artifact is the earliest lawful human-visible result under the native-authority and rights stops.

</specifics>

<deferred>
## Deferred Ideas

The full installed CLI/preview/example route, PNG/terminal preview, and any publishable artifact remain v1.8. No protected asset, no native/AppKit, no correctness or release claim.

</deferred>
