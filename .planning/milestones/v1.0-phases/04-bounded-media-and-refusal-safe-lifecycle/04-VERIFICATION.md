---
phase: 04-bounded-media-and-refusal-safe-lifecycle
verified: 2026-11-10T07:36:00Z
status: passed
score: 5/5 must-haves verified
covered_files:
  - .planning/milestones/v1.0-phases/04-bounded-media-and-refusal-safe-lifecycle/04-01-PLAN.md
  - .planning/milestones/v1.0-phases/04-bounded-media-and-refusal-safe-lifecycle/04-01-SUMMARY.md
  - CMakeLists.txt
  - cmake/VirtuaSaturnConfig.cmake.in
  - docs/api-contract.md
  - docs/qualification.md
  - include/virtuasaturn/core.h
  - scripts/check.py
  - scripts/check.sh
  - src/core.c
  - tests/execution_overflow.c
  - tests/installed/CMakeLists.txt
  - tests/installed/consumer.c
  - tests/installed_consumer.py
  - tests/interaction_record.py
  - tests/media_contract.c
  - tests/persistence_contract.c
covered_digest: "v4:sha256:a30a6915e5e193f0f9c4273696e4e2a9c781694fb98f662e7d7edf7ffdcfe79f"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: "5/5"
  gaps_closed: []
  gaps_remaining: []
  regressions: []
decision_coverage:
  honored: 0
  total: 0
  not_honored: []
---

# Phase 4: Bounded Media and Refusal-Safe Lifecycle Verification

**Phase Goal:** As a host integrator, I want to supply small authored media deterministically and inspect media identity across lifecycle operations, so that I can rely on explicit state-preserving refusals.
**Verified:** 2026-11-10T06:26:47Z
**Status:** passed
**Re-verification:** No — initial verification

## User Flow Coverage

User story: “As a host integrator, I want to supply small authored media deterministically and inspect media identity across lifecycle operations, so that I can rely on explicit state-preserving refusals.” The user-story format validator passed.

| Step | Expected | Evidence | Status |
|---|---|---|---|
| Admit authored media | Shared-profile API copies bounded track metadata and media identity; later caller mutation does not change the mount. | `tests/media_contract.c` `copied_path`; `src/core.c` `vs_instance_media_replace` | ✓ |
| Supply and inspect sectors | A ticket identifies a bounded request; supplied bytes are copied and returned by repeatable reads, with no guest-time advance. | `tests/media_contract.c` `copied_path`, literal byte and suffix checks; `vs_instance_media_supply/read` | ✓ |
| Exercise lifecycle and refusals | Reset/load retain mount identity and counters while clearing work; eject/replacement invalidate old work; failed operations preserve state and outputs. | `tests/media_contract.c` lifecycle/refusal peer cases; `tests/execution_overflow.c` private counter limits | ✓ |
| Check persistence operations | Backup import/export and snapshot capture/restore are distinct and return unsupported without changing caller storage or machine continuation. | `tests/persistence_contract.c`; public declarations in `include/virtuasaturn/core.h` | ✓ |
| Outcome | The host integrator can rely on explicit, bounded state-preserving refusals for this native diagnostic media seam. | All four roadmap criteria and the plan-specific regression truth verified below. | ✓ |

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | A shared-profile caller can mount copied authored metadata, request sectors, supply bytes and read an independent owned copy without core file/clock access or guest-time change. | ✓ VERIFIED | Header records and `src/core.c` implement the bounded path; `tests/media_contract.c` checks descriptor and response lifetime, literal byte values, instance isolation, repeat reads and unchanged guest ticks. No file or clock calls appear in the core. |
| 2 | Malformed layouts, overflow, range, missing-data, unsupported and capacity cases receive bounded typed refusals that preserve machine and caller outputs. | ✓ VERIFIED | Public refusal tests use sentinels and matched active peers for media, output and continuation state; the private overflow test covers unreachable counter limits. Fresh native checks pass. |
| 3 | Reset/load retain mounted identity and nonrewinding counters while invalidating pending/ready work; eject and replacement invalidate old tickets; refused replacement preserves mount and continuation. | ✓ VERIFIED | `clear_execution_state` calls `clear_media_work` without clearing `media` or `last_request_id`; successful paths and stale tickets are exercised in `tests/media_contract.c`, with generation exhaustion in `tests/execution_overflow.c`. |
| 4 | Backup and snapshot functions have distinct callable contracts, valid calls refuse without mutation, and no save capability is advertised. | ✓ VERIFIED | Four implementations validate required pointers then return `VS_UNSUPPORTED`; `tests/persistence_contract.c` checks both profiles, `SIZE_MAX`, nullable zero-length inputs, sentinels and matched-peer continuation. Docs disclaim formats and positive capability. |
| 5 | Existing native and sanitizer regressions remain passing without unsupported hardware, retail-media or persistence claims. | ✓ VERIFIED | Fresh `./scripts/check.sh` passed all 11 CTests (3.46 seconds total test time). The post-review Phase 4 validation audit records both native and ASan/UBSan commands passing all 11 after the final source changes; sanitizer was not repeated in this verification pass. |

**Score:** 5/5 truths verified (0 present, behavior-unverified)

### Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| `include/virtuasaturn/core.h` | Bounded media records and distinct unsupported persistence declarations | ✓ VERIFIED | Exists, substantive public contracts; used by native contract tests. |
| `src/core.c` | Per-instance copied media, transactional lifecycle and checked ticket allocation | ✓ VERIFIED | Implements bounded preflight, owned response storage and lifecycle clearing. |
| `tests/media_contract.c` | Public-header copy, identity, lifecycle and refusal evidence | ✓ VERIFIED | Registered CTest exercises real copies, sentinels and peer continuation. |
| `tests/persistence_contract.c` | Unsupported persistence and state-preservation evidence | ✓ VERIFIED | Registered CTest calls all four functions for both profiles. |
| `tests/execution_overflow.c` | Private unreachable media-counter boundary evidence | ✓ VERIFIED | Includes core privately; no public test setter was added. |
| `docs/api-contract.md` | Exact limits, ownership, recovery, provenance and qualification limits | ✓ VERIFIED | Documents the native-only seam, authored recipe and unsupported formats/capabilities. |

### Key Link Verification

| From | To | Via | Status | Details |
|---|---|---|---|---|
| `tests/media_contract.c` | `include/virtuasaturn/core.h` | Public declarations and library link | ✓ WIRED | Test includes the public header and invokes the API; CMake links its executable to `virtuasaturn`. The automated path heuristic did not recognize the C include. |
| `src/core.c` | `src/core.c` | Reset/load clear work but retain mount and request counters | ✓ WIRED | Both successful load paths and reset call `clear_execution_state`, which calls `clear_media_work`; lifecycle and counter tests cover the postconditions. |
| `CMakeLists.txt` | `tests/media_contract.c` | Native and sanitizer CTest registration | ✓ WIRED | `media_contract` target links the library and is registered with a 10-second timeout; `scripts/check.sh` retains the same CTest set in both modes. |
| `tests/persistence_contract.c` | `src/core.c` | Public calls linked to the library | ✓ WIRED | Test includes the header, calls all four functions, and CMake links the library containing `src/core.c`; the fresh CTest passes. The automated path heuristic did not recognize this C link. |

### Data-Flow Trace (Level 4)

| Artifact | Data variable | Source | Produces real data | Status |
|---|---|---|---|---|
| `vs_instance_media_read` | `media_bytes` → caller destination | Bytes supplied by the host and copied into per-instance storage | Yes; the contract test independently checks literal values and sector transitions | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|---|---|---|---|
| Native build and retained regressions | `./scripts/check.sh` | Build succeeded; all 11 CTests passed. | ✓ PASS |

### Probe Execution

Not applicable: this is a native API phase, not a migration or tooling phase; no phase probe is declared.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|---|---|---|---|---|
| MEDIA-01 | `04-01-PLAN.md` | Bounded copied in-memory descriptor and deterministic sector data through identity/request/result records | ✓ SATISFIED | Public header and `tests/media_contract.c`; no core filesystem or clock calls. |
| MEDIA-02 | `04-01-PLAN.md` | Typed bounded refusals preserve guest and caller state | ✓ SATISFIED | Public refusal/matched-peer cases and private counter-exhaustion coverage. |
| MEDIA-03 | `04-01-PLAN.md` | Reset, eject and replacement expose identity and failure postconditions | ✓ SATISFIED | Lifecycle tests inspect identity, generation, stale work and continuation. |
| SAVE-01 | `04-01-PLAN.md` | Distinct unsupported persistence/restore calls preserve state and advertise no save feature | ✓ SATISFIED | Public persistence contract test and API documentation. |

No Phase 4 requirement is orphaned from the plan.

### Phase Gates

Security review found all seven ASVS L1 authored mitigations, with zero accepted or open risks. Independent code review is clean. External API coverage is not applicable to this native C API; the UI gate is disabled for this phase. Validation audit reports zero gaps. The media channel remains a shared-diagnostic native seam: it is not a guest CD device, retail-disc path, hardware qualification, stable ABI, rights grant, durable-save implementation or LibFuturo qualification.

### Decision Coverage

No trackable decisions in `04-CONTEXT.md` (gate result: 0/0).

### Anti-Patterns Found

None in the phase implementation files. Debt-marker, placeholder, empty-implementation and hardcoded-empty-output scans found no matches.

### Human Verification Required

None. The phase’s observable native paths are exercised by retained automated tests. Hardware, protected media, rights and durable-storage qualification are explicitly outside the phase goal.

### Gaps Summary

No gaps found. The roadmap goal and all four requirements are achieved within the documented shared-profile native scope.

---

_Verified: 2026-11-10T06:26:47Z_  
_Verifier: the agent (gsd-verifier)_


## Final-state revalidation — 2026-11-10T07:36:00Z

**Status: passed.** Original dated sections above remain historical evidence; statements such as “no guest execution” describe the earlier slice, not the final checkout. This revalidation supersedes their current-state interpretation and binds the frontmatter fingerprint to the final source. Previous verification: 2026-11-10T06:26:47Z; previous score 5/5; no gaps or regressions. All 5/5 previously established truths remain VERIFIED, with zero behavior-unverified items or overrides.

Fresh verifier `./scripts/check.sh` exited 0: all twelve named CTests ran and passed, including the earlier lifecycle/profile/output/execution/shared/media/persistence behavior and the independent installed consumer. Whole native check: 4.715406s; CTest: 4.162749s. The retained final-code sanitizer result reports 9.858806s and twelve passing, unskipped tests. Independently checked all 27 recorded source identities, built archive/headless/CTest-result identities, and installed-result hash against current files in both modes: no mismatches. Sanitizer evidence was reused, not rerun.

| Requirement | Source Plan | Description | Status | Current source and behavioral evidence |
|---|---|---|---|---|
| MEDIA-01 | 04-01 | A host can admit a small documented in-memory track/sector descriptor and supply deterministic sector data through an explicit identity/request/result boundary without core filesystem access. | ✓ SATISFIED | vs_instance_media_replace/request/supply/read own metadata and bytes; media_contract copied_path and installed literal bytes exercise real native identity/tickets/data with no guest-time or host I/O. |
| MEDIA-02 | 04-01 | A caller receives bounded typed refusals for malformed layouts, overflow, out-of-range sectors, missing data and unsupported media, with specified guest/output state preservation. | ✓ SATISFIED | media_contract refusal_peers/layout_and_missing/missing_peers use sentinels and active equal-history continuation; execution_overflow privately covers exhausted counters; installed malformed/range/data cases pass. |
| MEDIA-03 | 04-01 | A caller can exercise reset, eject and replacement lifecycle cases using authored media and observe the documented active-media identity and failure postconditions. | ✓ SATISFIED | clear_execution_state clears work without mount/counter rewind; media_contract lifecycle and installed reset/load/eject/replace loop observe retained identity and invalidated pending/ready tickets. |
| SAVE-01 | 04-01 | An integrator can distinguish durable backup bytes from snapshots and exercise declared unsupported-operation refusals without mutation; no unimplemented save feature is advertised. | ✓ SATISFIED | Four distinct pointer-first unsupported entrypoints; persistence_contract checks both profiles, SIZE_MAX, caller storage and active guest/input/SCU/media continuation; installed public refusal checks pass. |

Source→behavior links remain substantive: public calls reach per-instance implementation, guest results come from actual copied-image execution and memory reads, and native media bytes come from host supply into owned storage. Existing named tests exercise state transitions/refusal postconditions; none are verified on symbol presence alone. The relocated installed consumer independently checks direct 19-tick results and shared 20 timestamps/27 attempts/one transfer plus media/persistence isolation/refusals. Actual missing config/archive/header and wrong-expectation controls pass their required failure checks.

The public qualification document's native artifact/timing table identifies the earlier execution run. Fresh verifier identities are recorded in [Phase 5 verification](../05-installed-consumer-and-milestone-qualification/05-VERIFICATION.md); fresh installation changes archive metadata through macOS ranlib. No historical aggregate digest is represented as unchanged. Current canonical `verification.fingerprint` output supplies the exact covered set/digest above; mutable roadmap/state/model-routing configuration is not machine input and is excluded.

No unresolved debt markers, disabled requirement tests, circular semantic oracles, hollow data paths, newly unsupported behavior or human-verification items were found. Scope remains synthetic diagnostic execution/native media, waiting-only SLEEP (PC/resume must be revisited for interrupts), no hardware timing/accuracy, guest CD, raw A/V, retail/firmware boot, positive persistence or playability. Other host/tool tuples are untested; current LibFuturo source and complete playable-route rights remain unknown. Publication/license/hardware/new-milestone stops remain intact.

### Advisory (New Scope, Unevidenced)

None. No new blocking scope or deferred current-phase gap was introduced.


## Archive Location Reconciliation

The default installed milestone completion moved this phase without deleting evidence. Relative Markdown links and covered-file locations now point to the retained archive; canonical fingerprint recomputed from identical source and location-adjusted planning inputs. This is metadata maintenance, not a new behavior run or changed verdict. Final pre-archive fingerprint: `v4:sha256:b519ff4720bef5155374fe7e2e2c254418b159216e3db311141493837e8c2bdd`.
