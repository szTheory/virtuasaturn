# Milestones: VirtuaSaturn

## v1.7 Indexed-colour sprites, priority, and a visible frame (Shipped: 2026-12-10)

**Phases completed:** 6 phases, 15 plans, 18 tasks

**Key accomplishments:**
- Build-tree `--frame` mode writes a 215,055-byte PPM P6 from the actual published profile-7 frame, with a bounded sidecar, and an independent comparator proves every payload byte under the pinned RGB555-to-8-bit rule.
- The optional profile-5 WAV, three typed fail-closed controls, the registered `headless_frame_artifact` test (57-test headless gate) and the presentation-not-correctness record are complete.
- Profile-8 per-pixel sprite-vs-NBG0 priority: a pure comparator (larger 3-bit priority wins, equal gives the sprite the tie, zero priority is transparent), wired into the compositor with raw opacity flags and effective NBG0 opacity, proven end-to-end with literal sprite-over-tile and fall-through frames.
- Profile 8 admits PRINA 0-7 while PRISA stays fixed at 2, the reserved PRINA field faults at the trigger, and four literal frames at one scene pin transparent/above/tie/below plus the opaque-black case; the public query now reports the per-pixel priority comparator available.
- Profile 8 interprets CMDXA/CMDYA as signed 16-bit coordinates and clips the destination to the 512x256 surface, storing only in-surface pixels with one source read per source pixel and one drawing write per stored pixel, while profiles 1-7 keep the exact GRAPHICS_RANGE fault and the 0x13d34bad preservation digest.
- Final indexed-frame PPM from the original guest capture plus the frozen-source 61-test headless/sanitizer gates, the 0x13d34bad preservation digest, an exact installed de-scope, the live 41.41% bookkeeping ratio and the Phase 37 qualification record.

---

## v1.6 Colour RAM and tile background plane (Shipped: 2026-12-09)

**Phases completed:** 4 phases, 8 plans, 21 tasks

**Key accomplishments:**
- Profile-7 tile tuple admission, a pure 4bpp cell / one-word PNT / 320x224 render in src/vdp2.c, and one literal RGB555 pixel composed under zero sprites in the public frame.
- PNT flip, 512x512 wrap, tile-under-sprite composition and atomic last-good publication are proven with literal pixels, and the profile-7 render bit is cleared with the tile tuple recorded.
- Original SH-2 tile guest composes the literal 320x224 tile frame and a VBlank-IN handler moves it one literal dot left between two public-API frames
- An independent Python cell-plane oracle recomputes the literal tile frames with its own address arithmetic, a mutation self-check falsifies stale expectations, and both Phase 30 tests register at 50 headless
- A copy-tree mutant ladder proves all eight named profile-7 tile rules are falsifiable by one-line source mutants, with a compile-failure control and the test registered as the 51st headless check.
- The installed tile branch is de-scoped on measured payload, and the final headless and sanitizer gates pass on a recorded frozen source with the Phase 31 qualification delta, preservation digests and the 51-test count.

---

## v1.5 Interrupts and synthetic raster (Shipped: 2026-12-09)

**Phases completed:** 4 phases, 13 plans, 32 tasks

**Key accomplishments:**
- A deterministic profile-6 raster timeline and Timer 0 source, ticked once per CPU step and pinned to literal VBlank/HBlank/T0C/TVSTAT tables.
- Profile-6 SCU register admission with typed faults, public raster/interrupt-work queries, and a guest word-readable TVSTAT shadow.
- Clear-one-bit acceptance and next-tick IMS semantics pinned in the contract, profile 6 flipped to interrupts-available with SR 0xF0, and the 44-test gate and W5/W6/W7 bookkeeping closed.
- Pending profile-6 sources now deliver through the production tick loop: highest-level selection, stacked non-delayed frame, VBR+4n vector, IST clear-on-acceptance and RTE resume, pinned by three white-box contract cases.
- Production profile-6 acceptance now honors the existing interrupt_inhibit_next flag: no entry in a delayed-branch slot or after any LDC/STC/LDS/STS form, a not-taken BT/S/BF/S inhibits its successor without a slot, and the next eligible tick accepts the still-pending source.
- The production tick loop now proves one-tick/zero-instruction acceptance, IST clear-one with a surviving simultaneous source, and RTE re-entry prevention, and the API and qualification docs state modeled acceptance instead of claiming production delivery is unavailable.
- The SCU now answers "can any unmasked source above SR still occur this frame?", and the shared terminal decision consumes that answer for profile 6 only — landing behind a green 44-test mid-phase gate before any wake delivery exists.
- A mask-0 sleeping profile-6 CPU now wakes at the next eligible source through the production tick loop — one tick, zero instructions, saved PC after SLEEP — while `sleep_ticks` counts only pure waiting ticks under a disjoint partition and the pinned `vs_sh2_enter_interrupt` waiting refusal stays untouched.
- The tick loop is pinned partition-invariant across five chunked schedules and a full-frame sub-case, and the modeled Phase 26 SLEEP wake/terminal policy is now documented with the software-model qualifier and narrowed Unobserved bullets.
- An original GNU-assembled profile-6 guest now sleeps, wakes on HBlank, counts 526 HBlanks, marks line 100 with Timer 0 and completes with literal counters through a public-API C contract in <=4096-tick chunks, with a sub-200000-tick runner fragment observing the Timer 0 mark.
- Profile 6 now names its interrupt source policy in the public header, an additive compiled-C guest reproduces the assembly guest's 526/2/2 HBlank/VBlank-OUT/Timer counters with a distinct marker, and the installed headless consumer observes one HBlank wake while re-recording the changed header/archive identities.
- A copy-tree harness now recompiles the white-box profile-6 contract twelve times, and every named mutant (vector, mask, inhibit, Timer 0, wake, IST clear, HBlank count, ordering, acceptance) fails its owning assertion while the unpatched baseline passes.
- W4 is bound in the headless gate, the headless count is deliberately 46, and the five-guest throughput on the final committed source matches the retained baseline digest-for-digest with no speed claim, closing the Phase 27 proof and documentation.

---

## v1.4 SH-2 instruction set (Shipped: 2026-12-08)

**Phases completed:** 5 phases, 34 plans, 43 tasks

**Key accomplishments:**
- check.py and check.sh take `--headless` or `--native` (with `--sanitize`), refuse a bare or shortened macOS command before creating a directory or starting a process, verify a literal 33-test HEADLESS allowlist against the CTest registry before running it, and write a non-canonical `headless-evidence.json`. The installed route refuses its macOS run path without `--native`, and CMake registers AppKit tests and passes `--native` only when `VS_ENABLE_NATIVE_TESTS` (default OFF) is set on an AppKit-ON tree. The new check itself has not been executed; that waits for the 19-02 review.
- An independent read-only reviewer approved commit cc7c018 on all eight items. `./scripts/check.sh --headless` (33 tests, 9.55 s) and `--headless --sanitize` (33 tests, 22.14 s) each passed once with 7 native tests recorded as not run and `canonical: false`. Only then did `workflow.test_command` become `./scripts/check.sh --headless`, and the five documents were aligned on one boundary.
- The copied installed payload went from 260,278 to 214,186 bytes (47,958 free of 262,144) and the builder from 63,003 to 51,459 bytes (14,077 free of 65,536), with no bound changed, builder controls and image digests equal to the pre-change capture, and every process-start call site AST-equal to the base commit.
- A sanitizer report in a child's output now fails its run on every existing path (collector, classifier, two direct-subprocess runners, every CTest registration), sanitized builds halt, and the self-comparing identity and stream checks can now fail; no process start, test registration, command or selection changed.
- A halting sanitizer build now provably halts (control observed failing with halt_not_observed in recover mode), an output-matched CTest carrying the project's three patterns fails on a report while the plain one passes, the audio host record rejects input-touch or configuration-change contact, and the runner self-test runs in the 35-test headless allowlist; `./scripts/check.sh --headless --sanitize` passes with no undefined behavior exposed.
- `tests/installed_consumer.py --no-native` installs, relocates and exercises the headless consumers on an AppKit-OFF tree without building or launching any AppKit or AVFAudio target, passed independent review before first use, and ran green in plain (5.46 s) and sanitize (15.54 s) modes with non-canonical evidence; it is not registered in CTest because the sanitize time exceeds the fit bound.
- Four independent audits of Phases 15-18 verify with no open high threat; both headless modes pass once each on the final code (21.54 s and 53.18 s); the VDP2 recheck is recorded with its limits, and the one wrong current-claim sentence in docs/qualification.md is corrected in place.
- Profile 6 byte RMW and TAS with successful, checked execution coverage for all 129 non-control forms.
- A current original-C kernel now checks 17 profile-6 result words against an independently sanitized host build, with the seven historical digests preserved.
- Profile 6 now dispatches TRAPA, general-illegal, and slot-illegal exceptions through an atomic bounded frame path.
- Profile 6 executes delayed conditional and register branches with latched targets, target-relative slot loads, and partition-equivalent results.
- Profile 6 now dispatches the complete 16-bit opcode domain under bounded state and reports all 142 successfully checked semantic forms.
- All eight profile-6 kernels now match sanitized host expectations, with a checked 142-form report tied to real dispatches and an independent security review.
- The frozen source now carries independent review and security closure plus fresh headless plain, focused sanitizer, installed and five-guest throughput evidence, with the observation boundary stated exactly.

**Closeout:** Verified closeout of local headless engineering scope. All 30 requirements satisfied; all five phases verified on the frozen source (`89aca68`, last source change `cc87471`); milestone audit `tech_debt` with no critical gap. The owner declined native authority on 2026-12-09, so native/AppKit behavior, Saturn hardware timing and production interrupts remain unobserved. Known verification overrides: 1 newly acknowledged, 0 carried forward from a prior close (see STATE.md Deferred Items). Accepted residuals: WR-01 (native-gate inconsistency), IN-02, IN-04, W3–W8. [Audit](milestones/v1.4-MILESTONE-AUDIT.md), [requirements](milestones/v1.4-REQUIREMENTS.md), [phase records](milestones/v1.4-phases/), [qualification](../docs/qualification.md).

"Shipped" is the installed GSD parser heading for local engineering completion. This is not a software release or license/redistribution decision. No tag, push, hosted CI or publication was created.

---

## v1.3 Guest-driven SCSP audio (Shipped: 2026-11-25)

**Phases completed:** 4 phases, 26 plans, 27 tasks

**Key accomplishments:**
- Profile 5: SH-2-driven SCSP PCM with no 68000, S16 stereo at a synthetic 512-tick cadence, a 256-frame consuming drain with advance preflight; profiles 1-4 preserved.
- Bounded slot engine: admitted sound-RAM/register subset, typed faults for everything else with no partial frame, 36 core-independent slot vectors and per-check mutation controls.
- The original graphics game plays guest-owned collect, win and replay cues; literal onset-relative vectors, partition invariance, WAV/digest output and four sensitive controls.
- Installed/relocated consumer reproduces the game audio byte for byte; the AppKit host drains to offline AVAudioEngine rendering under the Prohibited policy with zero realtime starts.
- Native canonical check 21.31 s and sanitizer 43.38 s against the unchanged 58 s deadline (ctest -j 4 with lock groups).

**Closeout:** override closeout with recorded tech debt. Owner-accepted overrides: AUD-15 scanned-figure clause, TL bits 0-3 as typed faults, Phase 18 requirement readings, one renewed native host run, sanitizer-run coverage determined under delegation. Phase 15-17 verification reports are stale by later edits and accepted as superseded by the audit. Deferred review items and the missing per-phase security audit stay open. Speaker audibility, hardware accuracy and sound-CPU behavior are unobserved. See [audit](milestones/v1.3-MILESTONE-AUDIT.md). No tag or push.

---

## v1.2 Guest-driven VDP1 graphics and play (Shipped: 2026-11-11)

**Delivered:** Bounded guest-controlled VDP1 graphics, atomic NBG0 composition and original graphics play through independently qualified public, installed and background-native consumers.

**Scope:** Four phases (11–14), nine plans, 22 task elements and all 18 requirements verified. The installed CLI recognizes zero tasks from these summary formats; 22 is measured from the retained plan task elements. Three phase boundaries and five end-to-end flows pass. Verified closeout; zero open/suppressed audit items, accepted risks, owner UAT or unresolved scoped findings.

**Accomplishments:**
- Named graphics profile with typed finite work discovery and preserved profiles 1–3.
- Guest-driven normal RGB commands, resumable draw/erase, framebuffer ownership, bounded faults and reset cancellation.
- VDP1/NBG0 priorities, independent transparency/opaque-black/overlap pixels and complete-only copied frame identities.
- Separate source-built diagnostic and guest-owned four-cell graphics interaction, ending and replay, including full-frame partition equality.
- One copied/relocated Release public route for both fixtures, sensitive package/result/process controls and exact source/header/archive closure.
- Prohibited/windowless production AppKit timer/view capture, bounded schema 3 PNG validation, native/sanitizer evidence and portable project-only observations.

**Final evidence:** Current native/sanitizer canonical commands passed 37.726056/50.373188 seconds; installed 15.532012/20.782804. All 31 required tests ran without failure/skip under unchanged limits. Actual source/package/owner/capture identities were checked. [Audit](milestones/v1.2-MILESTONE-AUDIT.md), [requirements](milestones/v1.2-REQUIREMENTS.md), [roadmap](milestones/v1.2-ROADMAP.md), [phase records](milestones/v1.2-phases/), [portable observations](milestones/v1.2-evidence/README.md), [integration](v1.2-INTEGRATION.md), [qualification](../docs/qualification.md#final-schema-3-acceptance).

**Timeline/accounting:** 2026-11-10–11. 31 source/build files changed (+6687/−380 lines) from `d3b7112` through `7a843a8`; later commits retain audits/archive. Software correctness checks are not emulator performance benchmarks. Exact retry/repair history remains in the phase records; failed attempts do not count as acceptance.

“Shipped” is the installed parser heading for local engineering completion. No software release, tag, push, hosted CI, publication, license grant or new milestone is created. Physical input/scanout/console timing, normal firmware/CD/retail boot, audio, broader platforms/compatibility and demonstrated LibFuturo fit remain unqualified. Existing protected-content, owner hardware/files, paid-service and historical diagnostic stops remain. No action is needed for this completed milestone; the owner chooses and authorizes another milestone.

---

## v1.1 Rights-cleared playable Saturn route (Shipped: 2026-11-10)

**Phases completed:** 5 phases, 9 plans, 6 tasks

**Key accomplishments:**
- A new direct-load profile runs a copied literal SH-2 program, and an offline GNU toolchain builder admits the original semantic fixture and its bounded image.
- The direct-load profile now executes the admitted SH-2 subset with bounded memory, delayed branches, typed faults and exact synthetic instruction accounting.
- The original SH-2 tracer now runs through a bounded public headless process with strict semantic and failure-sensitive evidence.
- Original SH-2 guests configure NBG0 and produce copied 320×224 RGB555 frames with cumulative synthetic identity and transactional device access.
- One relocated public C consumer checks every guest-produced RGB555 crop word, boundary identity and atomic copy refusal while retaining prior diagnostic/package controls.
- Guest-issued INTBACK reads copied logical input and drives independently expected press, hold and release memory and pixels.
- Original SH-2 rules and rectangles independently reach win and replay through public logical input, RAM and copied raw frames.
- A real AppKit responder drives guest-owned play, win and Start replay while the production view presents independently checked copied pixels.

**Closeout:** Verified local engineering scope; all 24 requirements, five current goals, four integration links and five end-to-end flows pass. No open or suppressed audit item, accepted risk, owner UAT or unresolved scoped implementation finding remains. The CLI's six-task count recognizes only some summary formats; the nine retained plans contain **23 task elements**.

**Final evidence:** Native/sanitizer canonical checks passed in 21.639879/33.792124 seconds, with every required observation and unchanged limits. [Audit](milestones/v1.1-MILESTONE-AUDIT.md), [requirements](milestones/v1.1-REQUIREMENTS.md), [phase records](milestones/v1.1-phases/), [portable final observations](milestones/v1.1-evidence/README.md), [qualification](../docs/qualification.md).

“Shipped” is the installed GSD parser heading for local engineering completion. This is not a software release or license/redistribution decision. No tag, push, hosted CI, publication or next milestone was created. Physical input/scanout, Saturn hardware timing, normal boot, audio and broad compatibility remain unqualified; existing rights/owner-file/hardware/paid-service stops remain.

The repair history is retained with exact exhausted budgets and owner renewals. Final input assertions were preserved and passed; the earlier sampled-input failure's runtime cause remains unproven. Original implementation handoff text marking QUAL-04 pending is historical; current goal/audit/requirements record its later parent acceptance.

---

## v1.0 Diagnostic Proof (Shipped: 2026-11-10)

The installed GSD heading uses “Shipped” for parser compatibility; this records completed local engineering scope only, not publication or a software release.

**Delivered:** A bounded original diagnostic core and independent installed/relocated public C consumer, with failure-sensitive qualification evidence.

**Scope:** Five phases, eight plans, twenty-one task elements in retained plans. The installed CLI counted3 tasks from its recognized summary format; the complete plan-element count is21. All24 requirements satisfied, five current goal verifications passed, four integration links and five end-to-end flows complete. Verified closeout, zero open/suppressed audit items and no accepted risk or deferred implementation debt. Phase1 Nyquist is honestly partial automation for completed API/fit semantic review; Phases2–5 are compliant.

**Accomplishments:**
- Portable strict C17 instance/profile/lifecycle and explicit host/API boundaries.
- Original direct SH-2 diagnostic with independent guest-store expectations and typed bounded stops/faults.
- Common two-CPU scheduler with actual guest-produced SCU byte transfer and logical-input observations.
- Bounded copied native media/ticket lifecycle and mutation-free unsupported backup/snapshot calls.
- Relocatable package, external Release/NDEBUG public-only consumer, real no-fallback/wrong-result controls and sanitizer runtime export.
- Bounded privacy-safe native/ASan/UBSan canonical proof, observed host/artifact matrix and exact limits.

**Evidence:** [Audit](milestones/v1.0-MILESTONE-AUDIT.md), [roadmap](milestones/v1.0-ROADMAP.md), [requirements](milestones/v1.0-REQUIREMENTS.md), [all phase artifacts](milestones/v1.0-phases/), [retained normalized observations](milestones/v1.0-evidence/README.md), [integration](v1.0-INTEGRATION.md), [retrospective](RETROSPECTIVE.md), [public qualification](../docs/qualification.md).

**Timeline:** 2026-11-09–10. First implementation0417270 through final package sourcecec34ed; later commits preserve reviews/audit/bookkeeping. Exact artifacts and source identities are retained with verification. Current native macOS arm64 only; synthetic diagnostic time is not hardware timing/performance. No retail boot/playability, A/V, guest CD, positive persistence, broad platforms or LibFuturo adoption is qualified.

**Authority:** This is engineering bookkeeping, not software version selection. No git tag, push, release, publication, hosted CI or license selection. No remote is configured and no other local branch exists. Temporary executor/verifier routing is restored. No next milestone is active. Owner acts next only to select/authorize another milestone or resolve existing rights/hardware/publication choices; no acceptance is needed for this completed local work.
