# Phase 24: Raster and SCU registers - Context

**Gathered:** 2026-12-08
**Status:** Ready for planning

<domain>
## Phase Boundary

Profile 6 gains a free-running synthetic raster timeline and a bounded, fault-checked SCU interrupt-source window (TVSTAT shadow, IMS/IST, Timer 0) with source ordering, the public raster query and profile metadata; no guest CPU acceptance in this phase. Profiles 1-5 stay byte-identical, and headless-safe debt W5/W6/W7 folds in. Builds on the archived v1.4 Phase 23 interrupt seam and CPU.

</domain>

<decisions>
## Implementation Decisions

### Raster timeline
- Raster state lives in a new `src/scu.c` + `src/scu.h`, called once per tick from `src/core.c`; the CPU entry primitive stays in `src/sh2.c`. — **Reversibility:** reversible — internal file layout with no external contract.
- Raster phase is a pure function of `diagnostic_ticks` since load/reset with explicit IST/IMS/T0C/counter state in the instance; no wall clock, callbacks or threads. — **Reversibility:** reversible — internal representation.
- Tick 0 is the VBlank-OUT edge; the VBlank-OUT event fires on the first tick after load/reset. — **Reversibility:** reversible — one phase anchor.
- TVSTAT is a shadow word updated each tick; reads are side-effect-free; VBLANK reads 1 when TVMD.DISP=0 (source-backed Technical Bulletin #13). — **Reversibility:** reversible — one shadow field.

### SCU register window
- Longword-only, 4-byte aligned, cache-through access; IMS writable, IST read-only; wrong width/address or an IST write is a typed fault with no partial commit. — **Reversibility:** reversible — admission policy and tests.
- Add new `VS_GUEST_FAULT_SCU_*` values at the end of the public enum, preserving existing values. — **Reversibility:** reversible — additive enum with no renumbering.
- Preserve IMS reset `0x0000BFFF`; bit 14 is unmasked but unimplemented and never fires; a guest write that clears an unimplemented bit is refused. — **Reversibility:** reversible — one mask constant.
- Model the ST-162-R1 mask-change clear: an IMS write also writes its value to IST; enabled sources' pending bits clear and masked bits maintain. — **Reversibility:** reversible — model behavior in one function.

### Public contract
- Add `vs_raster_profile_get` and `vs_instance_interrupt_work_get`; existing structs keep their layout. — **Reversibility:** reversible — additive API with no published ABI.
- Flip `interrupts_available` to 1 for profile 6, keep `hardware_timing_qualified` 0, keep the one-way name `direct-load-sh2-provisional`; the machine string says interrupts available, timing unavailable. — **Reversibility:** reversible — capability booleans and one string.
- The not-modelled mask names slave CPU, NMI, SMPC, SCU DMA and sprite-end. — **Reversibility:** reversible — mask bits and documentation.
- Set profile-6 reset SR to `0xF0` (source mask 15) and update the two reset assertions and the API contract. — **Reversibility:** reversible — one model default.

### Verification
- One new C contract `tests/scu_raster_contract.c` registered in CTest, plus metadata updates in `profile6_contract.c`; no new fixture builder. — **Reversibility:** reversible — test registration.
- Update `scripts/check.py` `REQUIRED`/`HEADLESS` and both `len(HEADLESS)==43` literals to the new count; no time, size or tick-cap bound raised. — **Reversibility:** reversible — deliberate literal update.
- Fold W5, W6 and W7 into Phase 24; defer W4 to Phase 27 and WR-01 with its existing trigger. — **Reversibility:** reversible — documentation and notes.

### Decided autonomously
- [Raster timeline] Q: "Where does the raster live?" → Selected: "New `src/scu.c`/`src/scu.h`, called once per tick from `core.c`; CPU entry stays in `sh2.c`." — internal file layout.
- [Raster timeline] Q: "How is phase derived?" → Selected: "Pure function of ticks since load/reset, with explicit device state in the instance." — internal representation.
- [Raster timeline] Q: "What is tick 0?" → Selected: "The VBlank-OUT edge; the event fires on the first tick after load/reset." — one phase anchor.
- [Raster timeline] Q: "How is TVSTAT read?" → Selected: "A shadow word updated each tick; reads are side-effect-free; DISP=0 forces VBLANK=1." — one shadow field.
- [SCU window] Q: "What access is admitted?" → Selected: "Longword-only, 4-byte aligned, cache-through; IMS writable, IST read-only; wrong access is a typed fault with no partial commit." — admission policy.
- [SCU window] Q: "How are faults typed?" → Selected: "Add `VS_GUEST_FAULT_SCU_*` values at the end of the public enum." — additive enum.
- [SCU window] Q: "How are unimplemented IMS bits handled?" → Selected: "Preserve the 0x0000BFFF reset; bit 14 never fires; clearing an unimplemented bit is refused." — one mask constant.
- [SCU window] Q: "Is the mask-change clear modeled?" → Selected: "Yes, per ST-162-R1: an IMS write also writes its value to IST." — model behavior.
- [Public contract] Q: "What query surface is added?" → Selected: "`vs_raster_profile_get` and `vs_instance_interrupt_work_get`; existing structs unchanged." — additive API.
- [Public contract] Q: "What metadata changes?" → Selected: "`interrupts_available=1`, `hardware_timing_qualified=0`, name unchanged, machine string updated." — capability booleans.
- [Public contract] Q: "What is in the not-modelled mask?" → Selected: "Slave CPU, NMI, SMPC, SCU DMA and sprite-end." — mask bits.
- [Public contract] Q: "What is the profile-6 reset SR?" → Selected: "`0xF0` (source mask 15), with the two reset assertions and API contract updated." — one model default.
- [Verification] Q: "What test vehicle?" → Selected: "One new `tests/scu_raster_contract.c` plus `profile6_contract.c` metadata updates; no new fixture builder." — test registration.
- [Verification] Q: "How are gate literals updated?" → Selected: "Update `check.py` sets and both `len(HEADLESS)==43` literals; no bound raised." — deliberate literal update.
- [Verification] Q: "Which debt folds here?" → Selected: "W5, W6, W7 here; W4 to Phase 27; WR-01 deferred with its existing trigger." — documentation.

### Claude's Discretion
None — every question was technical and reversible.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `src/sh2.h` / `src/sh2.c`: entry primitive, eligibility gate, inhibit flag, exception frame, SR/VBR and SLEEP.
- `src/core.c`: tick loop, bus windows, profile gating, exception frame, reset state.
- `src/scsp.c` is the model for a profile-specific device translation unit; `src/sh2_run.c` is the bounded runner.
- `tests/profile6_contract.c`, `tests/sh2_noncontrol_contract.c`, `tests/fixtures/profile6-exception/`, `scripts/check.py`, `CMakeLists.txt` test registrations.

### Established Patterns
- Additive public structs/functions; profile gating through `vs_core_rules` / `is_sh2_profile`; typed faults with no partial commit; headless C contracts; literal evidence records and pinned digests.

### Integration Points
- `vs_instance_advance` tick loop; `data_pointer`, `prepare_passive_guest_write` and `write_guest_data` bus windows; `clear_execution_state` and `vs_instance_create` reset paths; `include/virtuasaturn/core.h` public surface.

</code_context>

<specifics>
## Specific Ideas

- Source corrections to carry into the plan: TVSTAT.VBLANK is gated by TVMD.DISP; T0C=263 means HBlank one line before the effective screen; use SH7604 Table 4.10 / §4.5.1, not Table 2.16; ST-162-R1 documents the mask-change IST clear; AIACK is A-Bus-only; not-taken BT/S and BF/S are protected as model policy.

</specifics>

<deferred>
## Deferred Ideas

- Acceptance, vectors, stacked frame, inhibit/slot rules and RTE resume — Phase 25.
- SLEEP wake predicate, `terminal_waiting`, accounting and partition invariance — Phase 26.
- Original and compiled-C guests, installed qualification, throughput parity and W4 binding — Phase 27.
- WR-01 remains deferred with its existing trigger (native authority not granted).

</deferred>
