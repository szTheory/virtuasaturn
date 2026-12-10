# Phase 37: Proof and closure - Context

**Gathered:** 2026-12-10
**Status:** Ready for planning
**Mode:** Autonomous smart discuss

<domain>
## Phase Boundary

The frozen source passes the mutant ladder and the final headless/sanitizer gates, records preservation digests and installed fit-or-de-scope, produces a final indexed-frame PPM, and states the unobserved boundary. This phase covers QUAL-03 and QUAL-04 and closes the v1.7 milestone.

</domain>

<decisions>
## Implementation Decisions

### Mutant ladder
- Copy-tree harness modeled on `tests/tile_mutant_contract.py`: copy the contract and the profile-8 production sources, apply one literal replacement per rule, rebuild under `-Werror`, and require the owning assertion.
- Named rules: `CMDPMOD` mode-0 admission, `CMDCOLR` 0xF80F mask, 4bpp high-nibble order, code-0 transparency/opaque black, end code 0xF second occurrence, ECD/SPD admission, raw-word surface/CRAM lookup, priority comparator tie/zero-priority, PRINA 0-7 admission/latch, profile-8 clipping, tile bit-15 marker.
- Compile failures and timeouts never count as a passing mutant; include a compile-failure control.

### Final gates and evidence
- `./scripts/check.sh --headless` and `./scripts/check.sh --headless --sanitize` on the frozen source; record the measured test count (60) and times; no time/size/tick bound raised.
- Preservation digests for profiles 1-7; the profile-8 preservation digest 0x13d34bad.
- Installed evidence is pre-de-scoped at 1,107 B slack against the 40,000 B guard; measure the current payload and record an exact de-scope (or fit if a bounded compaction recovers the guard). Do not raise the cap.
- Produce a final indexed-frame PPM from the original guest/fixture; build-local, git-ignored, presentation-only.
- Run the live milestone-wide bookkeeping ratio from `3d67d1c` and record it with the 45% milestone-close rule (the Phase 32 Nyquist deferral).
- Qualification record states the unobserved boundary (native/AppKit, Saturn hardware timing, retail/firmware/disc boot, other hosts) and the exact headless/sanitizer evidence.

### Claude's Discretion
Harness layout, mutant row wording, the PPM source and the qualification record structure are at Claude's discretion. Reuse the existing mutant/qualification patterns.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `tests/tile_mutant_contract.py`, `tests/profile6_mutant_contract.py`, `tests/qualification_evidence_contract.py`, `scripts/check.py`, `scripts/bookkeeping_ratio.py`, `scripts/verification_fingerprint.py`, the frame artifact path from Phase 33, `docs/qualification.md`, `src/core.c`, `src/vdp2.c/.h`.

### Established Patterns
- Copy-tree mutant ladder with compile-failure control; frozen-source gates; preservation digests; installed fit-or-de-scope; build-local artifacts; headless-only; no product bound raise.

### Integration Points
- `CMakeLists.txt`/`scripts/check.py` for the new test; `docs/qualification.md` for the Phase 37 delta; the phase record and the milestone audit.

</code_context>

<specifics>
## Specific Ideas

See `34-GATE.md` and the Phase 34/35 verification designs for the named rules and literals. The mutant ladder must falsify the indexed/priority/clipping rules, not re-prove them from the same code.

</specifics>

<deferred>
## Deferred Ideas

The milestone audit/complete/cleanup follows this phase. Command-list control, 8bpp, per-sprite priority registers, user clipping, NBG1/rotation, native/AppKit and any new dependency remain deferred.

</deferred>
