# Phase 15: Audio profile, stream seam and oracle provenance - Context

**Gathered:** 2026-11-23
**Status:** Ready for planning

<domain>
## Phase Boundary

Profile 5 (profile 4 plus an SH-2-driven SCSP PCM path, no 68000) becomes discoverable through the public API. A consuming, partition-invariant audio drain and an advance-time FIFO preflight exist, backed by a separate SCSP translation unit that emits only idle (zero) frames until Phase 16. An original SH-2 audio diagnostic is source-built with a provenance manifest and script-generated waveforms, and a core-independent Python reference oracle authors expected frame vectors before any slot behavior exists. A single numeric-behavior record (AUD-15) classifies every SCSP numeric behavior as source-backed or model policy. Guest access to sound RAM and registers, slot behavior, game cues, installed consumers and host playback are NOT in this phase.

Research inputs (read these, not the candidate file): 15-DISCUSS-source-access.md, 15-DISCUSS-numeric-policy.md. Source facts are cited to the archived Sega SCSP manual pages (SEGA 1997 notice: cite and paraphrase, never reproduce).

</domain>

<decisions>
## Implementation Decisions

### Profile and public API contract
- Profile 5 is appended after profile 4 with a new name string; ordinals 1-4 and all existing enum values are unchanged — **Reversibility:** costly — public enum ordinals are pinned literally in profile_contract.c and consumed by tests; experimental API, no stable ABI or release exists, so a rename is a coordinated edit but not a migration.
- Add VS_AUDIO_FORMAT_S16 as ordinal 1 meaning signed 16-bit native-endian interleaved left/right; channels=2 — **Reversibility:** costly — appended enum value consumed by the host and consumers; pre-1.0.
- vs_audio_capability for profile 5 reports available=1, S16 format, channels=2 and the cadence as ticks-per-frame numerator/denominator (512/1); profiles 1-4 keep their all-zero descriptor byte-for-byte — **Reversibility:** costly — the stub fields were designed for this and tests assert zeros for 1-4.
- A new getter (vs_audio_profile_get style, modeled on vs_graphics_profile_get) reports FIFO capacity in frames, per-call read frame bound, per-advance worst-case frames and an unavailable-features bitmask; it returns VS_UNSUPPORTED with outputs unchanged for profiles 1-4 — **Reversibility:** costly — new public struct and symbol.
- A consuming drain vs_instance_audio_read(instance, dst, capacity_frames, out_info) mirrors vs_instance_copy_video_frame refusal order: NULL args INVALID_ARGUMENT, wrong profile UNSUPPORTED, overlap INVALID_ARGUMENT (using output_ranges_overlap), short capacity LIMIT_EXCEEDED; every refusal leaves FIFO, instance, dst and out_info unchanged — **Reversibility:** costly — new public call; refusal order is the documented contract.
- The drain is all-or-nothing: it removes every pending frame or refuses when capacity is below the pending count; an empty FIFO is VS_OK with 0 frames (stream semantics), not NOT_READY — **Reversibility:** costly — documented drain semantics; callers size the buffer from the FIFO capacity in the profile info.
- vs_instance_advance on profile 5 preflight-refuses with VS_NOT_READY (retry after draining) when pending plus worst-case new frames from the request would exceed FIFO capacity, before any state, tick, input or result mutation; this is a profile-5-only advance semantic and VS_LIMIT_EXCEEDED keeps meaning over-the-tick-cap — **Reversibility:** costly — new advance refusal contract; documented in api-contract.md.
- Cadence is 512 ticks per frame, a named synthetic-policy constant (not hardware timing; a coincidence with SCSP clock / Fs that docs must say is not a derivation); the sub-frame remainder (ticks mod cadence) is carried in the instance and cleared by reset and load — **Reversibility:** costly — every recorded vector depends on the constant; kept in one named constant and parameter of the reference generator so a later timing milestone changes it in one place.
- FIFO capacity is a synthetic-policy 256 frames (at least 8 advance calls of worst-case 8 frames), labeled like the VS_GRAPHICS_* quotas, not a hardware capacity — **Reversibility:** costly — appears in the public profile info.

### Sound model policy recorded for Phase 16 (AUD-15)
- Admit aligned 16-bit main-CPU accesses only; byte, odd-address and long-word accesses become typed guest faults. Sources conflict on long-word (one page says word only, another says word or long recommended) and long-word order is unknown, so long-word stays a fault until a source supports it — **Reversibility:** costly — Phase 16 fault table and Phase 17 guest code depend on it.
- Sound RAM and register access before the post-reset 0x0200 write to 0x25B00400 (MEM4MB=1, DAC18B=0, MVOL=0) is a typed fault; the manual says operation is not guaranteed without it and does not state reset values — **Reversibility:** costly — guest init sequence and fault table.
- Slots running with the 68000 held in reset is recorded as an inference labeled documented-capability-only (power-on state has the 68000 off and registers main-accessible; no page states slots run in that state, and the SNDOFF remark discourages leaving sound RAM idle 0.5 s or more) — **Reversibility:** costly — profile 5 identity and docs must carry the label.
- Admitted register subset is PCM only: SSCTL=0, SBCTL=0, LPCTL off or normal loop, no FM, LFO, DSP, noise, DMA, timer or interrupt enables; anything else is a typed fault — **Reversibility:** costly — Phase 16 fault matrix.
- Pitch: OCT>=0 with FNS=0 gives integer steps and is admitted; FNS!=0 or OCT<0 is a typed unsupported fault in v1.3 unless Phase 16 shows an exact rational model fits; fixed-point accumulator widths are unknown and no bit-exact phase claim is made — **Reversibility:** costly — constrains the diagnostic and cue design.
- Envelope: admitted only as the source-compatible stub (AR=1Fh, D1R=0, D2R=0, DL=0, RR=1Fh, KRS=Fh, EGHOLD=0, LPSLNK=0) or SDIR=1 (EG bypass); every other EG setting is a typed fault; the one-frame edges are model policy, not source — **Reversibility:** costly — fault matrix and guest cue code.
- Level: TL bit weights, DISDL 6 dB steps (7 = unity) and DIPAN one-side 3 dB steps are source-backed; MVOL admitted at 0 and Fh only (1h-Eh fault); unity maps to the int16 sample unchanged; only relative gain, period, loop position and silence are claimed — **Reversibility:** costly — expected vectors depend on it.

### Provenance, oracle and code layout
- The SCSP code lives in a separate translation unit (src/scsp.c with a private header), added to the library target; in Phase 15 its render seam returns idle frames only — **Reversibility:** reversible — internal layout, cheap to move.
- The three tests that textually include core.c (smpc_contract, graphics_work_overflow, execution_overflow) must keep building; the planner picks between also including scsp.c or linking the object — **Reversibility:** reversible — test-only wiring.
- A single predicate replaces scattered profile-4 equality checks so profile 5 inherits profile 4 behavior; the planner audits every site the scout listed (data pointer, write path, advance preflight, terminal-waiting, video copy, graphics work, clear_execution_state, create) — **Reversibility:** reversible — internal refactor, covered by existing tests.
- The reference oracle is a Python stdlib script that never imports or links the core, emits expected-vectors.json in the existing expected-vectors schema (expectation_origin, source_basis, authorship), takes the cadence as a parameter, and has a wrong-vector negative control — **Reversibility:** reversible — script and data file.
- The original diagnostic follows the existing fixture layout (program.s, manifest.json, linker script reuse, reproducible double assemble); waveform tables come from a stated integer-only formula (square and triangle, no floating point) generated by a script — **Reversibility:** reversible — fixture content.

### Decided autonomously
- [Verification] Q: "Which CTest and runner names and files carry the new checks" → Selected: "one new headless audio_profile_contract CTest plus a runner for oracle and provenance, with no FIXTURES_REQUIRED installed_route, added to check.py REQUIRED and source-identity lists (src/scsp.c, new scripts)" — add or remove is a one-line list edit
- [Docs] Q: "Where the numeric-behavior record lives" → Selected: "new docs/audio-profile.md as the AUD-15 record and executable preservation map, with concise additive deltas to api-contract.md, libfuturo-fit.md (Audio row stays blocked/unknown fit) and qualification.md" — documents only, easy to restructure
- [Graphics] Q: "What vs_graphics_profile_get does for profile 5" → Selected: "supported with profile 4 content and audio_available=1; graphics_profile_contract loop and preservation assertions updated deliberately" — test and data edit, no persisted format
- [Headless] Q: "Whether profile 5 needs headless runner or host changes in this phase" → Selected: "no; src/headless.c outputs for profiles 1-4 unchanged and the AppKit banner untouched (Phase 17 and 18)" — scope boundary, nothing built
- [Faults] Q: "How new guest fault kinds are added" → Selected: "append VS_GUEST_FAULT_AUDIO_* values after GRAPHICS_LIMIT without renumbering; Phase 15 only reserves the naming convention and Phase 16 adds the values it uses" — enum appends are local until Phase 16
- [Ordering] Q: "Where frame generation sits relative to graphics and SMPC within an advance" → Selected: "frames are produced when the carried tick count crosses a cadence boundary, after the tick's other device work, and the order is stated in api-contract.md" — one function, cheap to reorder before vectors exist

### Claude's Discretion
- Exact symbol, struct and enum spellings, field order and the unavailable-features bit names, provided they follow existing naming conventions.
- Whether the drain also accepts capacity_frames=0 with a NULL dst as a probe, as vs_instance_read_memory does, provided null and short-capacity refusals stay covered.
- Exact diagnostic program and waveform choices within the integer-only formula rule.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- vs_audio_capability and vs_audio_capability_info stub (core.c:680-700, core.h ~201-223); vs_graphics_profile_info/get as the template for a new profile info (core.c:602-632).
- vs_instance_copy_video_frame (core.c:642-678) and output_ranges_overlap (core.c:400) as the refusal-order template.
- graphics_profile_contract.c composed_partitions (regular {1,8,4096} and irregular {3,1,17,2,31} chunking, sentinel memcmp) as the partition-invariance template.
- tests/fixtures/vdp1-diagnostic/expected-vectors.json plus vdp1_diagnostic_contract_runner.py (--wrong-marker, mutation_controls) as the oracle pattern; tests/fixtures/original-four-cell-graphics/manifest.json and scripts/build_sh2_tracer.py (FIXTURE_SPECS, validate_manifest, verify_product, argparse choices, tool hash check) as the provenance pattern.

### Established Patterns
- Appended enum values with literal ordinal pins; profile metadata gated by profile_exists/is_direct_load_profile; reset and load both route through clear_execution_state; refused API calls leave all outputs unchanged; synthetic quotas are labeled as such.

### Integration Points
- CMakeLists.txt library target (src/core.c only today) and the three tests that include core.c textually; scripts/check.py REQUIRED exact set and source identity list; tests/installed_consumer.py and installed_copy_contract.py hardcode src/core.c identities (check whether scsp.c must be added; Phase 18 owns installed use).

</code_context>

<specifics>
## Specific Ideas

No specific requirements beyond the roadmap. Unknowns the record must keep open: phase accumulator width, EG rate tables and amplitude mapping, interpolation weights/rounding, MVOL steps 1h-Eh, mixer/DAC saturation, register reset values, slot-register mirroring beyond 512 KiB, and the scanned ST-077 figures (not fetchable in this research; no scan was observed). Manual typos noted: VER bit range, an address typo on the 0x400 register, a Fig 4.8 EGHOLD label inconsistency.

Adversarial pass (strongest arguments against, with dispositions): (1) profile 5 advertises available audio while Phase 15 emits only idle frames — accepted because Phase 16 follows in the same milestone; mitigated by a test that Phase 15 frames are idle zeros and docs saying so. (2) 512 invites reading as hardware derivation and locks vectors to a timing model — mitigated by single named constant, policy label and parameterized oracle. (3) A fault before the 0x0200 write may reject software that assumes defaults — unobservable without hardware; kept as labeled policy. (4) The oracle is authored by the same project, so independence is limited to not sharing code with the core — stated limit; vectors derive from source formulas, not core output. (5) All-or-nothing drain forces hosts to drain every advance — acceptable for a bounded single-threaded core; Phase 18 host owns pacing.

</specifics>

<deferred>
## Deferred Ideas

- Fractional pitch interpolation and any exact phase model (revisit if the Phase 17 game needs it).
- 68000 sound CPU, SNDON behavior, DSP, FM, LFO, noise, DMA, timers, interrupts, exact EG curves and DAC behavior (future milestones per REQUIREMENTS.md).
- Reading scanned ST-077 figures when a rights-reviewable scan becomes obtainable.

</deferred>
