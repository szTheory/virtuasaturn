# Phase 23: Proof and qualification - Discussion Log

> **Audit trail only.** Decisions are captured in `23-CONTEXT.md`.

**Date:** 2026-12-05
**Phase:** 23 - Proof and qualification
**Areas discussed:** Public copied CPU snapshot; final profile-6 proof shape; headless authority boundary

## Public CPU-state snapshot

The owner selected **Include branch-delay state** for the additive profile-6 CPU-state query. The copied state includes the pending-delay flag and target. The query does not expose internal interrupt bookkeeping. This public header shape is the owner-selected contract.

## Carried decisions and constraints

- From Phase 22: branch-delay state is explicit; interrupt acceptance bookkeeping stays private; failed exception/RTE operations preserve architectural state under the selected profile policy.
- From the approved v1.4 scope: the compiler remains test-only and uncommitted; no new runtime dependency; profiles 1–5 remain unchanged.
- From the headless verification policy: use the headless check and installed `--no-native` route; native tests, AppKit-on CTest, and claims beyond software evidence remain stopped.
- Phase 23 proof and runner implementation details are delegated to the agent within the requirements, fixed bounds, and authority stops.

## Evidence reused

The Phase 23 runner/consumer, API snapshot, and qualification research completed before this context was written. It found a white-box fixed-purpose kernel runner, an established installed headless route, an existing copied-query/refusal pattern, retained five-guest baseline medians, and a digest-only later comparison without final-source medians. Phase planning will use those findings and the retained artifacts instead of repeating broad research.

