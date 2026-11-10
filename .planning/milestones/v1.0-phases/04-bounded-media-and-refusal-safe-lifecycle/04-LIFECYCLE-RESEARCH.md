# Phase 4: Lifecycle and Persistence Decision Research

**Scope:** Reset/eject/replacement postconditions, stale sector replies, counter exhaustion, and explicitly unsupported persistence APIs.
**Confidence:** HIGH for current in-repo contracts; MEDIUM for the recommendations below. No external technical claim was needed.

## Verified Project Evidence

- [VERIFIED: `docs/api-contract.md:3-6`] “This document separates the source API implemented by the current library from the requirements for future time, input, media, output, and persistence APIs. The future rows are design constraints; they are not declarations or shipped behavior.”
- [VERIFIED: `docs/api-contract.md:19`] “A live handle clears diagnostic memory, registers, PC, loaded-image state, wait/fault state and diagnostic ticks, then increments `reset_generation`.” The same contract says its unsigned counter “wraps modulo 2^64.”
- [VERIFIED: `docs/api-contract.md:209-215`] “Keep file access and disc parsing in the host”; replacement success is atomic and refusal retains prior identity/state; durable backup and snapshots have distinct contracts; preflight refusals preserve machine, media, staged input and caller buffers.
- [VERIFIED: `docs/api-contract.md:35-40`] “It is not a security boundary or a sandbox for hostile in-process code. The host owns clocks, files and media parsing, physical input mapping, presentation devices, and durable writes.”
- [VERIFIED: `docs/api-contract.md:217-219`] “Media, sector, durable-backup and snapshot functions remain undeclared.”
- [VERIFIED: `include/virtuasaturn/core.h:24-33`] The existing status names are quoted verbatim: `VS_OK`, `VS_INVALID_ARGUMENT`, `VS_UNSUPPORTED`, `VS_OUT_OF_MEMORY`, `VS_LIMIT_EXCEEDED`, `VS_OVERFLOW`.
- [VERIFIED: `.planning/ROADMAP.md:79-82`] “A host can admit the documented bounded in-memory track/sector descriptor”; acceptance also requires authored-sector delivery, refused-operation preservation, lifecycle identity, and unsupported persistence/restore without advertising saves.
- [VERIFIED: `.planning/phases/03-shared-machine-interaction-evidence/03-VERIFICATION.md:140-142`] “The phase is a headless core/evidence foundation and its observable acceptance behavior is covered by automated native checks.” The verification lists the relevant reset, refusal and overflow test artifacts at lines 73-77.

## Recommended Contract

1. **Reset and diagnostic load retain inserted-media identity.** They clear guest/device execution state, sampled input, queued events, any staged sector bytes, and the outstanding request. The host-owned source/layout remains mounted; the next guest request is new. This is a reversible project policy, not a claim about physical Saturn reset behavior.
2. **Never rewind request tickets.** Keep a per-instance monotonic request-ticket allocator across reset, load, eject and replacement. A response is admissible only for the exact currently pending ticket and still-active media identity. Eject, replacement, reset and load invalidate the pending ticket. Reject stale replies before reading/copying their payload; preserve machine, media identity and result/output sentinels. Do not use the existing wrapping `reset_generation` as the ticket.
3. **Make lifecycle transitions transactional.** Eject commits the absent-media identity at the API boundary and discards pending sector work; repeated eject on an already empty instance is an idempotent success. Replacement validates the complete candidate before one atomic commit; every successful replacement, including the same declared identity, invalidates old work. A failed replacement retains the old identity, all guest/input/event state, pending request, and caller outputs. Guest code first observes the new/absent device state on its next deterministic machine boundary; host call arrival time never drives guest time.
4. **Fail closed on ticket exhaustion.** Never wrap/reuse a request ticket. If a new ticket cannot be issued, return `VS_OVERFLOW` before publishing a request, consuming guest time, or changing caller outputs. Do not change the already documented modulo behavior of `reset_generation`; it is observation metadata, not a stale-response token.
5. **Declare real but unsupported persistence entrypoints.** Add distinct typed names for durable-backup import/export and snapshot capture/restore. For a live instance and well-formed arguments, each returns the existing `VS_UNSUPPORTED`; export/capture leave destination bytes and size/result outputs untouched, and import/restore leave the entire instance untouched. Invalid required pointers may return `VS_INVALID_ARGUMENT`, also with no mutation. Do not manufacture empty backup bytes, a dummy snapshot, success status, or a positive save capability query. Keep names, docs and result types distinct so callers cannot confuse user-persistent backup bytes with restorable whole-machine state.

## Architectural Responsibility Map

| Capability | Primary tier | Secondary tier | Rationale |
|---|---|---|---|
| Parse disc/source and own files | Host | — | Deterministic core receives bounded descriptors and explicit sector bytes. |
| Media identity, request admission and lifecycle transition | API/core | Host supplies candidate/data | One serialized instance owns guest-visible state; host cannot mutate it by callback timing. |
| Durable backup storage | Host | Core may later expose bytes | File durability and policy stay outside machine execution. |
| Machine snapshot restore | API/core | Host owns snapshot bytes | Restoring machine state is an atomic core operation, distinct from saving backup media. |

## Native Public Verification Plan

- Use a source-authored guest image and original authored sector bytes with recorded recipe, digest, rights/provenance and literal expected observations. No retail disc, firmware, hardware, private files or external binary.
- Add public-header C tests for reset/load with mounted identity retained; successful eject/replacement; malformed/overflowing replacement refusal; stale response after each invalidating transition; and ticket exhaustion handling. Assert identity, request/result fields, guest bytes, consumed time, and caller-buffer sentinels.
- For every refusal, run a matched peer instance without that call, then continue both through the same valid request/advance/read sequence and compare public observations. This catches hidden queue changes that a one-time state snapshot misses.
- Call every unsupported backup/snapshot operation with valid sentinel buffers and live instances; compare output bytes/size and subsequent guest continuation against a peer. Assert `VS_UNSUPPORTED`, never a fabricated successful artifact.
- Exercise caller-controlled arithmetic overflow through the public media descriptor/request parameters. If allocator exhaustion is unreachable through bounded public work, test the exact production checked-increment helper at its limit in a native unit test; label that as helper coverage, not public-path evidence. Add no public test-only state setter.
- Keep the existing direct/shared diagnostic and headless proof registered as regressions. Automate observable API behavior; no human UAT gate is needed for it. Hardware accuracy remains unmeasured.

## Security and Adversarial Notes

- Treat descriptors, track layouts and sector bytes as untrusted, bound every count/size, validate before mutation, and copy accepted reply bytes during the call. Host parsing/file access stays outside the deterministic core.
- A ticket is correlation, not proof that bytes are truthful or authorized. Keep content identity/provenance separate; do not add cryptographic claims or a new dependency here.
- A valid stale response, short response, out-of-range request or overflow must never partially replace media, guest memory, staged data, or output records. The API remains an in-process C boundary, not a sandbox.

## Decision and Open Question

**Recommendation:** Adopt the five contract rules above as the reversible Phase 4 default. The only selected lifecycle policy is “reset/load preserve mounted identity while invalidating pending work”; eject/replacement remain explicit host operations. No additional user confirmation is needed for this local, testable contract.

**Open implementation detail:** Coordinate the ticket field and stale-response status with the phase’s media request/result seam so both use one exact public type and refusal code. No external dependency or package-legitimacy audit is applicable.
