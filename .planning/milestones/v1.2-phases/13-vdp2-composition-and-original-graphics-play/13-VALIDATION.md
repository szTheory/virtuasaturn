---
phase: "13"
slug: "vdp2-composition-and-original-graphics-play"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-11-10"
---
# Phase 13 — Validation Strategy

Use existing CMake/CTest and offline assembler in build/graphics-headless, VS_ENABLE_APPKIT=OFF. Every selection excludes automatic fixtures and installed validators and is inspected with -N before execution. No application/native launch or new dependency.

| Requirement | Actual observation |
|---|---|
| COMP01/02 | Source-backed tuple, independent black/transparency/background/overlap/crop literals; disabled vs unsupported active controls |
| COMP03 | Only completed bytes/id published; partial/last-good fault/refusal/reset sentinels and real composition counters/cursors |
| GPLAY01 | Separate source-built guest owns commands/input/interaction/win/replay, independent semantic and UI pixel samples |
| GPLAY02 | Equal absolute schedules, regular/irregular calls, full semantic/raw frame equality and finite whole-run/per-call envelope |
| GPLAY03 | Reset/reload cancellation and stale-state discard; independent diagnostic-only sequence runs without fixture recognition |

Task-owned checks run at the earliest public seam. Source-build and run measurements remain separate from correctness/rights claims. No application/native, installed-route, hardware or network observation is claimed. The named task owners are now executed evidence, as recorded in the summaries and audit below.

## Task verification map

| Task | Test owner / invocation | Failure signal |
|---|---|---|
|13-01-1|graphics_profile_contract|No complete literal sprite/background frame, premature publication, incorrect actual work/capability|
|13-01-2|graphics_profile_contract; graphics_work_overflow|Latch/live/disabled/fault/canary/reset or numeric boundary mismatch|
|13-01-3|vdp1_diagnostic_baseline/drawing/contract plus listed old-route selection|Missing real active case owner, wrong pixel/control classification, source admission or regression failure|
|13-02-1|original_graphics_game|Offline admission, initial/move/collect pixel/state or fixed readiness deadline fails|
|13-02-2|original_graphics_game|Literal checkpoint, full-frame/state partition, fixed envelope, replay/reset mismatch|
|13-02-3|original_graphics_game_contract plus direct game/diagnostic/old-route selection|Wrong actual result passes, malformed/absent output accepted, timeout/crash not classified/reaped, regression|

Every automated task command is in its PLAN and has a `fails_when` predicate. Every CTest selection uses AppKit OFF, inspected `-N`, `--fixture-exclude-any '.*'`, and omits installed validators including `original_game_contract`. `graphics_legacy_game` is the direct preserved guest observation. Both final task commands build all headless targets to catch enum consumers. Existing C17/CMake/CTest and offline builder need no Wave0 dependency installation; new test scaffolds are created with their owning tracer. The owning task checks have run after implementation. Global TDD mode is false; meaningful behavior-first assertions are included without ceremonial RED commits.

## Eight requirement-edge assumptions resolved into observable predicates

These surfaced probe rows are resolved by their named passing observations; they are not waived by matching digests.

| Probe row | Planned observable predicate | Owner |
|---|---|---|
|COMP-01/unclassified|Admitted RGB sprite priority2 above NBG0 priority1 produces literal pixels through canonical public path|13-01-1/3|
|COMP-02/adjacency|Visible-crop edges, row ends and overlapping source/destination positions retain independently specified pixels|13-01-2/3|
|COMP-02/empty|Transparent0000 reveals NBG0; opaque8000 covers it with black; TV-off is complete black, NBG0-off sprite-only; active unsupported never blank success|13-01-1/2|
|COMP-02/ordering|Sequential overlapping sprites and sprite-vs-NBG0 fixed priority resolve independent literal vectors|13-01-2/3|
|COMP-03/concurrency|Serialized calls interrupt/resume staging and counters without partial publication; copy/refusal/fault preserve last-good bytes/id; reset/reload cancels|13-01-2/3|
|GPLAY-01/unclassified|Separate authored guest owns commands/rules/input/ending/replay; independent state and procedural-shape samples pass|13-02-1/2|
|GPLAY-02/unclassified|Equal absolute schedule and named boundaries produce full semantic/frame equality under regular/irregular calls within measured finite bounds|13-02-2|
|GPLAY-03/unclassified|Mid-work reset/reload discards stale sprites and output; distinct diagnostic-only row-end/overlap sequence succeeds generically|13-01-2/3;13-02-2/3|

## All23 resolved UI-state predicates

These predicates are established by the named public engine/game observations. Public engine tests own fault/partial/refusal behavior; the source-built guest owns presentation/state cases. Coordinates/colors are fixed by the checked13-UI-SPEC, not generated from observed frames.

| UI probe row | Predicate | Owner |
|---|---|---|
|Empty/player|NOT_READY before first completion; afterward a player always exists|13-01-1;13-02-1/2|
|Empty/targets|Zero remaining targets has all3 pips lit and win bar|13-02-2|
|Empty/ending|Win bar absent before won state|13-02-2|
|Empty/frame|No successful frame before first complete transaction|13-01-1;13-02-2|
|Loading/player|Pending work preserves prior complete player pixels or NOT_READY|13-01-2;13-02-2|
|Loading/targets|Pending work never exposes partly updated target pixels|13-01-2;13-02-2|
|Loading/ending|Pending work never exposes a partly drawn ending|13-01-2;13-02-2|
|Loading/frame|Candidate never escapes; identity changes only at final pixel|13-01-1/2|
|Error/player|Fault preserves prior complete player pixels|13-01-2|
|Error/targets|Fault preserves prior complete target pixels|13-01-2|
|Error/ending|Fault preserves prior complete ending pixels|13-01-2|
|Error/frame|Fault retains bytes/id; host refusal retains destination/info|13-01-2/3|
|Populated/player|16x16 plus mask and7fff sample at(cell_x+18,164)|13-02-1/2|
|Populated/targets|8x8 diamond mask and03ff sample at(cell_x+22,114) while present|13-02-1/2|
|Populated/ending|64x16 green bar at(64,64); sample(100,68)=03e0 iff won|13-02-2|
|Populated/frame|Independent state/pixel checks and entire frame equality at fixed boundaries|13-02-2|
|Overflow/player|Four bounded cell positions, plus stays inside320x224|13-02-2|
|Overflow/targets|Exactly3 original targets, bounded masks/counts; no extra items|13-02-2|
|Overflow/ending|Ending bar stays inside320x224|13-02-2|
|Long text/player|Procedural plus carries state; no guest text/font/glyph|13-02-1/2 and source review13-02-3|
|Long text/ending|Procedural bar carries ending; no guest text/font/glyph|13-02-2 and source review13-02-3|
|Partial/targets|Each collection removes precisely its target and updates count pips|13-02-2|
|Zero-one-many/targets|Counts0/1/2/3 have exact target/pip literals; win iff3|13-02-2|

Replay additionally requires Start edge restores initial full bytes and monotonic publication ID; held Start does not repeat. Reset/reload is a separate machine lifecycle observation. Actual public copied initial/win/replay frames and matching semantic/identity records are retained in ignored build evidence for later guest-visual review; previews derive only from those bytes, without native launch. Architecture/provenance source review remains semantic review, not an automated claim based on keywords.

## Multi-source coverage audit

| SOURCE | ID / item | Plan | Status |
|---|---|---|---|
|GOAL|Complete RGB555 composition and distinct input-driven guest ending/replay|01/02|COVERED|
|REQ|COMP-01|01|COVERED|
|REQ|COMP-02|01/02|COVERED|
|REQ|COMP-03|01/02|COVERED|
|REQ|GPLAY-01|02|COVERED|
|REQ|GPLAY-02|02|COVERED|
|REQ|GPLAY-03|01/02|COVERED|
|RESEARCH|Private alternate output, one charged row-major pixel, O(1) publication/id|01-1|COVERED|
|RESEARCH|Latch before change, live unread background, disabled/unsupported distinction|01-1/2|COVERED|
|RESEARCH|Fixed source tuple/quotas, truthful stage/video, preserved old-profile cadence|01-1/2/3|COVERED|
|RESEARCH|Exact completion/limits, last-good fault/copy/canaries, reset/reload|01-2/3|COVERED|
|RESEARCH|Active independent diagnostic pixels/sequence and strict case-owner controls|01-3|COVERED|
|RESEARCH|Separate source-built graphics variant, provenance/admission/offline repeat build|02-1/3|COVERED|
|RESEARCH|Instruction-derived stage waits, fixed absolute cadence and pending input transition|02-1/2|COVERED|
|RESEARCH|Independent literal semantic/pixel oracles, full-frame partition equality, wrong-result controls|02-2/3|COVERED|
|RESEARCH|Eight edge rows and23 resolved UI-state predicates|01/02 and maps above|COVERED|
|CONTEXT|Bounded composition/output: fixed tuple,71680/468992 work, post-CPU progress, private publication, fault retention, reset/refusal preservation|01-1/2/3|COVERED|
|CONTEXT|Validate/latch before ownership; later registers next transaction; unread NBG0 live; TV-off/NBG0-off/unsupported outcomes|01-1/2|COVERED|
|CONTEXT|Separate original-four-cell-graphics, preserve legacy source/manifest, guest-owned commands/rules/input/win/replay and provenance|02-1/2/3|COVERED|
|CONTEXT|Fixed first input/interval, finite measured stage/run bounds, regular/irregular equality, distinct diagnostic|01-3;02-1/2|COVERED|
|CONTEXT|Original procedural checked UI, color+shape states, no timing subsystem or host redesign|02-1/2|COVERED|
|CONTEXT|Headless automation; installed/background-native acceptance14; existing authority stops|01/02 verification boundaries|COVERED|

CONTEXT contains section/bullet decisions without D-NN identifiers; task actions cite the relevant locked decision sections instead of inventing identifiers. Deferred audio/normalboot/broader commands/palette/blending/interrupts/hardware timing/extra hosts and Phase14 installed/native work are excluded source items, not coverage gaps.

## Dependency and cost basis

Plan01 needs Phase12 drawing/lifecycle and creates working copied composition plus independent diagnostic; Plan02 needs that output and creates the separate guest/public consumer. No same-wave file conflict exists; CMake/fixture wiring stays in Plan02. Each plan has3 tasks, at most5 files/task. Raw estimates43000/40000 are calibrated with factor1, sample_count0, confidence low from the current estimate-calibration query. Discovery is Level0: established C17/CMake/offline source-build patterns, current source-backed tuple and no new external library. Graph context is disabled. No new user setup or material irreversible choice is introduced.

## Validation Audit

All six task owners exist and ran green after implementation; no Phase13 gap or manual-only predicate remains. Public compositor/overflow/diagnostic owners establish completed output, real charged work, disabled/unsupported outcomes, latch/live sampling, faults/refusals/reset and diagnostic-only behavior. The separate game establishes49 fixed checkpoints, independent semantic/UI samples, full143360-byte frame equality across regular/irregular partitions, replay/reset/reload and pending input. Its actual initial/win/replay captures were read and compared: correct size/origin/geometry and independent sample pixels, replay equal initial, win distinct. Source/admission and actual negative-result/process controls pass. Current summaries retain exact commands and costs; no duplicate tests generated. Native/installed evidence remains14.
