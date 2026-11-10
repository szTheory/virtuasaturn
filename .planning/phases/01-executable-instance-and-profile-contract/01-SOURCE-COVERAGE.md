# Phase 1 Source Coverage

Source-to-plan coverage authored before execution; current implementation evidence is in canonical summaries and the final verification report.

| Source | Item | Plan/task | Status |
|---|---|---|---|
| GOAL | Build native executable, independent public instances, truthful profile and inspectable host/core contract | 01-01 Tasks 1–2; 01-02 Tasks 1–2 | COVERED |
| REQ | BUILD-01: one native strict-C command, dependencies and observed tool/host limits | 01-01 Task 1; 01-02 Task 2 | COVERED |
| REQ | CORE-01: create/reset/destroy independent lifecycle state; host I/O separation | 01-01 Tasks 1–2 | COVERED |
| REQ | PROF-01: separate machine/revision, area, timing, boot, media, peripheral dimensions | 01-02 Task 1 | COVERED |
| REQ | PROF-02: direct diagnostic route distinct from unavailable retail IPL/firmware/disc boot | Both plans' executable tasks | COVERED |
| REQ | API-01: lifecycle/profile/time/input/raw-output/media/backup/snapshot contract and refusals | 01-01 Task 2; 01-02 Tasks 1–2 | COVERED |
| REQ | FIT-01: currentness and every required LibFuturo mapping field | 01-02 Task 2 | COVERED |
| REQ | OUT-01: unavailable geometry/format and cadence/format capabilities | 01-02 Task 1 | COVERED |
| CONTEXT | D-01: truthful separate diagnostic-profile dimensions | 01-01 Task 1; 01-02 Task 1 | COVERED |
| CONTEXT | D-02: C17/toolchain validation, libc, canonical check | 01-01 Task 1; 01-02 Task 2 | COVERED |
| CONTEXT | D-03: opaque independent static core with no host services | 01-01 Tasks 1–2 | COVERED |
| CONTEXT | D-04: implemented/future boundary, typed refusals, no fake A/V | Both plans | COVERED |
| CONTEXT | D-05: field mapping, historical/current evidence separation, adoption-only blocker | 01-02 Task 2 | COVERED |
| RESEARCH | Strict C17 required, no extensions; CMake/CTest; no external packages | 01-01 Task 1 | COVERED |
| RESEARCH | Per-instance ownership, immutable metadata, observable reset limits | 01-01 Tasks 1–2; 01-02 Task 1 | COVERED |
| RESEARCH | All profile dimensions explicit; no guessed retail or A/V support | 01-02 Task 1 | COVERED |
| RESEARCH | Future operations docs only; transactional refusal semantics and ownership | 01-02 Task 2 | COVERED |
| RESEARCH | Current LibFuturo evidence unavailable; all fields unknown pending source | 01-02 Task 2 | COVERED |
| RESEARCH | Applicable native pointer/lifecycle security, failure propagation and contract tests | Both plans' threat registers and executable checks | COVERED |
| RESEARCH | No ABI/sandbox promise; host and tool qualification limits | 01-01 Task 2; 01-02 Task 2 | COVERED |

No required source item is missing. Deferred CPU/time, dual-CPU/SCU/input, media/persistence behavior, installed consumer and playability remain in their assigned phases. Lifecycle observations cannot establish future guest CPU/RAM isolation; CORE-01 evidence is limited accordingly and stronger evidence follows when guest state exists.

## Dependencies and Verification Grounding

01-01 (wave 1) creates the native build and lifecycle seam; 01-02 (wave 2) consumes it and expands profile/capability queries and documentation. Shared header/core/CMake/headless files force sequential execution. No other plan runs concurrently on those files. All four tasks touch at most five files. Missing Wave 0 infrastructure is created by the first tracer before its verification; later task commands reuse that exact canonical entry point. The documented file-presence gates currently fail because the files do not exist; no negative text-match gate is used. Calibration factor 1, zero samples, low confidence.

## External API Applicability

No external service/API is called or adopted. The public C header is an in-process library boundary; LibFuturo is a documentation-only fit assessment with unavailable current source. Any detector classifying this phase as external API consumption is a false positive. No endpoint registry, credentials, external API spec or remote contract test is applicable. No frontend is scoped despite the roadmap interface hint.
