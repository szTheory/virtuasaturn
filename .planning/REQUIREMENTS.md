# Requirements: VirtuaSaturn

**Milestone:** v1.1 Rights-cleared playable Saturn route
**Defined:** 2026-11-10
**Core value:** Run Saturn software faithfully through one deterministic machine
whose behavior and host integration can be independently verified.

## Scope decision

The owner requested upstream research fan-out, coherent recommendations followed
autonomously, and whole-milestone execution/closeout. The selected scope follows
[research synthesis](research/SUMMARY.md): one original silent 2D SH-2 game,
direct RAM injection, source-supported guest-configured VDP2 bitmap output and
guest-read SMPC pad input, a macOS AppKit host, and installed-consumer proof.
This selection uses delegated reversible defaults; it accepts no missing rights,
hardware evidence, publication authority or implementation risk on the owner's
behalf. GSD v1.1 is an engineering identifier, not a software release version.

The provisional PLAY identifiers in research are category suggestions, not this
canonical numbering. Existing identifiers remain preserved in the v1.0 archive;
new requirements continue existing category numbering. In particular, deferred
PLAY-01 normal boot is not silently redefined as direct loading.

## v1.1 Requirements

### Original content and explicit load route

- [x] **EVID-02**: A contributor can reproduce the original guest image from
  project-authored source and data using a pinned, locally validated SH-2
  assembler/linker recipe, with source/tool revisions, image identity, component
  provenance, local-use rights status and independent expectation sources in a
  manifest; no firmware, SDK, IP.BIN or protected media is an input.
- [x] **PROF-03**: An integrator can query a distinct direct-RAM-loaded profile
  naming the CPU/device subset, entry/initial state, area/video uncertainties,
  output availability and unsupported firmware/IPL/CD/audio/peripheral behavior,
  without changing the diagnostic profiles' claims.
- [x] **LOAD-01**: A caller can copy a bounded guest image into the selected
  WorkRAM-H range and start it at a validated aligned entry, with documented
  register/stack/reset state and mutation-free refusals for invalid images,
  addresses, entries and sizes.

### Real guest execution and compatibility

- [x] **CORE-05**: An original guest executes the documented master SH-2
  instruction/control-flow and memory/bus subset and writes independently
  expected semantic results through actual guest instructions; unknown opcodes,
  unsupported addresses, alignment errors and guest faults stop explicitly.
- [x] **CORE-06**: A caller can run the direct-load profile with finite work
  budgets and exact consumed-time/stop reporting under a documented deterministic
  model schedule, including counter limits and refusal postconditions; model
  ticks and frames are not advertised as hardware cycle accuracy.
- [x] **CORE-07**: A contributor can run the existing direct/shared diagnostic,
  media, persistence-refusal and installed-package checks unchanged in meaning,
  proving the new profile does not change their validated public behavior.

### Guest-configured raw video

- [x] **VIDEO-02**: A guest can configure the admitted source-supported VDP2
  NBG0 bitmap register/VRAM path from its declared reset state and produce the
  selected 320×224 visible RGB image from the documented bitmap backing; the
  core derives scanout from guest-written registers and memory without game
  rules or host-supplied favorable display setup.
- [x] **VIDEO-03**: A public C caller can copy raw frames with explicit pixel
  format, dimensions, row stride and frame identity into caller-owned storage;
  unavailable, invalid and short-buffer requests preserve specified machine,
  metadata and destination storage.
- [x] **VIDEO-04**: An independent check observes the admitted pixel order,
  geometry, representative colors, blank/reset behavior and unsupported-mode
  response using guest-authored display state and source-justified expectations,
  rather than treating a digest or a VRAM dump as a rendered frame.

### Guest-visible controller interaction

- [x] **INPUT-02**: A guest obtains standard digital-pad press/release data
  through the admitted source-supported SMPC INTBACK command/status/OREG path;
  the host supplies logical buttons only, and the diagnostic latch is not a
  substitute controller device.
- [x] **INPUT-03**: A caller supplies bounded logical input at named guest-time
  boundaries and observes identical guest state and raw frames across fresh
  instances and different advance chunking for the same sequence.
- [x] **INPUT-04**: An independent public-path check observes guest-driven state
  and pixel changes for press, hold and release, along with reset/no-input and
  unsupported-command behavior, without host writes to private game state.

### Playable original game

- [x] **PLAY-02**: A user can pursue a visible objective in one original silent
  2D game whose movement, progress/score, collision or collection and terminal
  outcome are implemented by the guest's SH-2 code and guest memory.
- [x] **PLAY-03**: A user can restart after a terminal outcome and replay from
  fresh guest state through a guest-readable controller action; an automated
  fixed-input run independently verifies progress, terminal state and restart.

### Native host usability

- [x] **HOST-02**: A user can launch the local macOS AppKit app and see the
  guest's copied raw frames in a visible window with a clear objective/control
  map and readable failure states; host code contains no substitute game logic
  or guest-frame drawing.
- [x] **HOST-03**: A user can operate the game through mapped keyboard state,
  with focus loss and reset clearing held keys at the documented sampling
  boundary, and can close the app cleanly with bounded shutdown.
- [x] **HOST-04**: An automated AppKit integration run exercises actual
  window/view/responder code with synthetic press/release, bitmap capture,
  guest progress, restart and close, recording exactly which software behavior
  it observes and the unobserved physical keyboard/monitor boundary.
- [x] **HOST-05**: A caller varying host render/pacing policy while holding
  guest input and guest-time requests fixed obtains identical guest results;
  wall-clock pacing and display scaling stay outside deterministic execution.

### Installed route and failure-sensitive qualification

- [x] **PKG-03**: An independent Release consumer builds the playable host/route
  from copied public consumer sources against an installed and relocated C
  package outside source/build roots, with no private headers, internal symbols
  or source-tree fallback.
- [x] **PKG-04**: The relocated consumer reproduces guest semantics, input
  effects, raw pixels and public refusal behavior, and fails when required
  installed headers, library or package metadata are unavailable.
- [x] **RUN-05**: A headless public-API run records the exact profile/build,
  original content provenance, input schedule, finite guest work, independent
  semantic predicates and separate raw video observations without private
  paths or unsupported compatibility claims.
- [x] **RUN-06**: The harness fails closed for deliberately wrong guest/pixel
  expectations, missing/malformed frames, absent input effect, unsupported
  profile, timeout, guest fault, launch failure, crash and cleanup/reap failure;
  a required skip cannot pass.
- [x] **QUAL-03**: A contributor can run the canonical local check and supported
  sanitizer path for the new route, retaining useful component/seam/integration
  checks while measuring runtime and avoiding duplicate builds or needless
  permanent CI work.
- [x] **QUAL-04**: A maintainer can review a profile-scoped qualification report
  and independent implementation/security review dispositions that link each
  requirement to observed evidence, distinguish manual source review from
  automation and state remaining rights, hardware, host and publication limits.

## Future requirements

- **PLAY-01**: Normal boot and interaction with rights-cleared homebrew/demo
  under an independently qualified firmware/media route; direct loading does
  not satisfy this previously deferred requirement.
- **VIDEO-01**: Broader VDP1/VDP2 modes, fields/interlace and independently
  supported hardware timing.
- **AUDIO-01**, **DISC-01**, **BACKUP-01**, **DEVICE-01**, **SNAP-01**:
  Sound, guest CD, durable backup, additional hardware/peripherals and snapshots
  require separate profiles and evidence.
- **FIT-02**: A real Saturn consumer qualifies an optional LibFuturo adapter
  against available current sources before adoption or shared API changes.
- **PERF-01**: Named correct workloads meet measured performance targets.
- **HOST-01**: Portable host frontend across independently tested platforms.
- **RELEASE-01**: Owner selects license, visibility, publication and release
  channel before any public artifact.

## Out of scope

| Capability | Reason |
|------------|--------|
| Normal IPL/firmware/CD boot and broad retail compatibility | Direct injection bypasses these; no rights or implementation evidence |
| Jo FPS, Jo/Yaul SDK or third-party game/assets | Larger machine surface and unresolved component/boot obligations |
| VDP1, sound, slave CPU/SCU and full bus/cycle accuracy in new profile | Not needed for the original bitmap game; diagnostic behavior is preserved separately |
| Physical console, owner files, physical keyboard/monitor qualification | No authority or observation; software automation does not establish these |
| Additional host platforms, SDL runtime, web host, JIT, stable ABI | No demonstrated consumer need in this slice |
| Protected assets, public license choice, publication, hosted CI or release | Explicit owner stops remain unresolved |

## Traceability

Each v1.1 requirement has exactly one primary acceptance phase. Useful checks
start at the earliest practical seam: Phase 6 establishes tracer tooling and
provenance; final-game EVID-02 completes in Phase 9. Regressions, public runner
observations, refusal/negative controls and supported sanitizers extend through
all phases, with final installed qualification in Phase 10. Primary assignment
does not mark partial evidence complete or postpone cross-phase checks.

| Requirement | Phase | Status |
|-------------|-------|--------|
| EVID-02 | Phase 9 | Complete |
| PROF-03 | Phase 6 | Complete |
| LOAD-01 | Phase 6 | Complete |
| CORE-05 | Phase 6 | Complete |
| CORE-06 | Phase 6 | Complete |
| CORE-07 | Phase 10 | Complete |
| VIDEO-02 | Phase 7 | Complete |
| VIDEO-03 | Phase 7 | Complete |
| VIDEO-04 | Phase 7 | Complete |
| INPUT-02 | Phase 8 | Complete |
| INPUT-03 | Phase 8 | Complete |
| INPUT-04 | Phase 8 | Complete |
| PLAY-02 | Phase 9 | Complete |
| PLAY-03 | Phase 9 | Complete |
| HOST-02 | Phase 9 | Complete |
| HOST-03 | Phase 9 | Complete |
| HOST-04 | Phase 9 | Complete |
| HOST-05 | Phase 9 | Complete |
| PKG-03 | Phase 10 | Complete |
| PKG-04 | Phase 10 | Complete |
| RUN-05 | Phase 10 | Complete |
| RUN-06 | Phase 10 | Complete |
| QUAL-03 | Phase 10 | Complete |
| QUAL-04 | Phase 10 | Complete |

**Coverage:** 24/24 v1.1 requirements mapped once; no orphaned or duplicate
primary assignments. All are implemented and verified against the final local native/sanitizer evidence and independent reviews.

---
*Last updated: 2026-11-11 after final goal and integration verification.*
