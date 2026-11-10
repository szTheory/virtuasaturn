---
phase: "06"
slug: "direct-load-profile-and-sh-2-tracer"
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-11-10"
---

# Phase 6 — Validation Strategy

## Test Infrastructure

| Property | Value |
|----------|-------|
| Framework | Existing CMake/CTest, strict C17, Python standard library |
| Config file | CMakeLists.txt; scripts/check.py |
| Quick run command | The plan's CTest selection for new direct-load/profile/execution checks, after configure/build |
| Full suite command | `./scripts/check.sh` |
| Sanitizers | Existing canonical documented ASan/UBSan mode; include new core/public route |
| Estimated runtime | Baseline native check observed about 7 seconds; new coverage not measured yet |

## Sampling Rate

- Verify each observable implementation task with its exact planned automated
  command before committing. Newly created tests must exist before they are
  treated as verification; no passing empty selections.
- Run the canonical full suite after each completed plan wave and before phase
  qualification. Broaden/repeat only after relevant changes or unresolved issues.
- Do not rebuild/download the cross tools in recurring tests. Their validated
  pinned local binaries produce the fixture; missing tooling fails actionably.

## Per-Task Verification Map

Planner must replace these seam placeholders with concrete task identifiers,
file/executable paths, threat references and runnable commands once plans exist.

| Seam | Requirements | Type | Required evidence | Status |
|------|--------------|------|-------------------|--------|
| Profile/loader | PROF-03, LOAD-01 | public contract | Metadata, owned bytes, bounds/entry/refusal/reset/isolation sentinels | pending plan |
| Original assembled tracer | CORE-05 | fixture/public execution | Pin/tool identity, exact listing/map bounds, independent semantic stores | pending plan |
| Generic decoder/bus | CORE-05 | unit/seam | Width/sign extension/aliases, T/branches/slots, faults/no partial effects | pending plan |
| Work and state | CORE-06 | public contract | Exact counts, split calls, overflow/zero/cap, waiting/fault terminal behavior | pending plan |
| Failure controls/regression | all four | integration | Wrong expected result cannot pass; old profiles/tests unchanged; sanitizers | pending plan |

## Wave 0 Requirements

- Plan and create meaningful new contract/fixture/runner checks before accepting
  their behaviors. Existing test framework is available; no new framework needed.
- Resolve exact final fixture opcodes, entry, image extent and stack fit from the
  actual assembly/listing/map before freezing the contract.
- Carry toolchain/source evidence from 06-TOOLS-RESEARCH.md; canonical tests use
  local tools offline and never a second encoder fallback.

## Manual-Only Verifications

| Behavior | Why semantic review | Disposition |
|----------|---------------------|-------------|
| Instruction/manual and original-content provenance | Runtime tests do not establish source interpretation or rights | Independent agent source/listing/provenance review; no owner action needed |

Hardware timing, normal boot, physical input/display and other hosts are outside
Phase 6. Missing evidence is not accepted or converted into a human UAT gate.

## Validation Sign-Off

- [ ] Plans contain exact runnable commands and observable failure signals.
- [ ] Every task has automation or a concrete Wave 0 dependency.
- [ ] No three consecutive implementation tasks lack useful feedback.
- [ ] New tests are present, nonempty and included in recurring coverage.
- [ ] Canonical native and supported sanitizer results are observed after edits.
- [ ] Independent semantic review is dispositioned with actual evidence.
- [ ] Set validated/compliant fields only after checks establish them.

**Approval:** Draft strategy under delegated scope; no implementation verified.
