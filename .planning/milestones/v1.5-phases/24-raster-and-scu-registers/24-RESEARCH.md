# Phase 24: Raster and SCU registers — Research

**Researched:** 2026-12-08
**Domain:** Sega Saturn SCU interrupt sources and a synthetic raster in the portable C17 emulator
**Confidence:** HIGH for source facts and repo placement; MEDIUM-HIGH for the tick-0/T0C alignment and the admission-policy choices

**Provenance labels:** `[S]` source fact (manual section/page); `[O]` repo observation (`file:line`, with the discrete value quoted verbatim); `[I]` inference/recommendation; `[U]` unknown. Every in-repo value quoted below was read this session. No build, test, app or hardware was run. The primary manual PDFs were not re-downloaded here; the HTML transcriptions were read directly and cross-checked against the v1.5 `SOURCE-RECHECK`, which read the PDFs.

## User Constraints (from CONTEXT.md)

<user_constraints>

### Locked Decisions (verbatim from `24-CONTEXT.md`)

#### Raster timeline
- Raster state lives in a new `src/scu.c` + `src/scu.h`, called once per tick from `src/core.c`; the CPU entry primitive stays in `src/sh2.c`. — **Reversibility:** reversible — internal file layout with no external contract.
- Raster phase is a pure function of `diagnostic_ticks` since load/reset with explicit IST/IMS/T0C/counter state in the instance; no wall clock, callbacks or threads. — **Reversibility:** reversible — internal representation.
- Tick 0 is the VBlank-OUT edge; the VBlank-OUT event fires on the first tick after load/reset. — **Reversibility:** reversible — one phase anchor.
- TVSTAT is a shadow word updated each tick; reads are side-effect-free; VBLANK reads 1 when TVMD.DISP=0 (source-backed Technical Bulletin #13). — **Reversibility:** reversible — one shadow field.

#### SCU register window
- Longword-only, 4-byte aligned, cache-through access; IMS writable, IST read-only; wrong width/address or an IST write is a typed fault with no partial commit. — **Reversibility:** reversible — admission policy and tests.
- Add new `VS_GUEST_FAULT_SCU_*` values at the end of the public enum, preserving existing values. — **Reversibility:** reversible — additive enum with no renumbering.
- Preserve IMS reset `0x0000BFFF`; bit 14 is unmasked but unimplemented and never fires; a guest write that clears an unimplemented bit is refused. — **Reversibility:** reversible — one mask constant.
- Model the ST-162-R1 mask-change clear: an IMS write also writes its value to IST; enabled sources' pending bits clear and masked bits maintain. — **Reversibility:** reversible — model behavior in one function.

#### Public contract
- Add `vs_raster_profile_get` and `vs_instance_interrupt_work_get`; existing structs keep their layout. — **Reversibility:** reversible — additive API with no published ABI.
- Flip `interrupts_available` to 1 for profile 6, keep `hardware_timing_qualified` 0, keep the one-way name `direct-load-sh2-provisional`; the machine string says interrupts available, timing unavailable. — **Reversibility:** reversible — capability booleans and one string.
- The not-modelled mask names slave CPU, NMI, SMPC, SCU DMA and sprite-end. — **Reversibility:** reversible — mask bits and documentation.
- Set profile-6 reset SR to `0xF0` (source mask 15) and update the two reset assertions and the API contract. — **Reversibility:** reversible — one model default.

#### Verification
- One new C contract `tests/scu_raster_contract.c` registered in CTest, plus metadata updates in `profile6_contract.c`; no new fixture builder. — **Reversibility:** reversible — test registration.
- Update `scripts/check.py` `REQUIRED`/`HEADLESS` and both `len(HEADLESS)==43` literals to the new count; no time, size or tick-cap bound raised. — **Reversibility:** reversible — deliberate literal update.
- Fold W5, W6 and W7 into Phase 24; defer W4 to Phase 27 and WR-01 with its existing trigger. — **Reversibility:** reversible — documentation and notes.

#### Decided autonomously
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

### Deferred Ideas (OUT OF SCOPE)
- Acceptance, vectors, stacked frame, inhibit/slot rules and RTE resume — Phase 25.
- SLEEP wake predicate, `terminal_waiting`, accounting and partition invariance — Phase 26.
- Original and compiled-C guests, installed qualification, throughput parity and W4 binding — Phase 27.
- WR-01 remains deferred with its existing trigger (native authority not granted).

</user_constraints>

## Summary

Phase 24 adds the **source side** of the interrupt milestone to profile 6: a deterministic synthetic raster (263 lines, 224 effective, 1024 ticks per line, HBlank-IN at line tick 768, VBlank-IN at line 224, VBlank-OUT at the frame boundary, 269,312 ticks per frame) and a bounded SCU window (IMS `0x25FE00A0`, IST `0x25FE00A4`, Timer 0 T0C `0x25FE0090`, T1MD `0x25FE0098`). No production CPU acceptance is added; the existing test-injected `vs_sh2_enter_interrupt` seam stays the only entry path, and acceptance/vector/frame/inhibit/RTE work is Phase 25.

The source table is unambiguous: IMS bit 0 is V-Blank-IN (vector `0x40`, level 15), bit 1 V-Blank-OUT (`0x41`, 14), bit 2 H-Blank-IN (`0x42`, 13), bit 3 Timer 0 (`0x43`, 12); bits 4–15 are unimplemented, and the reset `0x0000BFFF` leaves the undocumented bit 14 unmasked while every real source stays masked. The one non-obvious source rule is the ST-162-R1 mask-change clear: an IMS write also writes its value to IST, so enabled bits clear and masked bits maintain (`ist &= ims`). This is modeled; it supersedes the older "masked events deliver on unmask" idea.

The main implementation risk is **phase alignment**: tick 0 must be the VBlank-OUT edge, and the Timer 0 table only matches ST-210 No.30 if line 0 begins at that edge, HBlank is at line tick 768, and the first HBlank after the clear is line 0's (T0C=1). Numbering the phase-0 tick as line 262 instead shifts every T0C literal by one. The second risk is mechanical: seven existing tests include `../src/core.c` textually, so adding `vs_scu_tick` to `core.c` requires adding `../src/scu.c` to each of them (and to the new contract). The headless test count moves deliberately from 43 to 44.

**Primary recommendation:** put the raster/SCU state in `src/scu.c`/`src/scu.h`, call `vs_scu_tick` once per tick before the CPU step, gate every new path on `is_sh2_profile`, stage IMS writes to the next tick boundary, and pin the literal tick/line/T0C table in one white-box contract.

## Phase Requirements

| ID | Description (from `REQUIREMENTS.md`) | Research support |
|----|--------------------------------------|------------------|
| TIM-01 | A public query reports the synthetic raster constants (263 lines, 224 effective, ticks per line and phase anchors), the synthetic time policy and the not-modelled source mask; `hardware_timing_qualified` stays 0; a build with a wrong constant fails the contract. | `vs_raster_profile_get` literal struct; contract checks every constant; profile-6-only. |
| TIM-02 | Over one frame a guest-visible counter observes exactly 263 HBlank-IN events, one VBlank-IN after 224 effective lines and one VBlank-OUT at line 262 at literal tick numbers; with TVMD.DISP=1, TVSTAT bits 3 and 2 agree at sampled ticks; with DISP=0, VBLANK reads 1. | Raster event table + TVSTAT shadow; literal tick/line samples; `vs_instance_interrupt_work_get` raised counts. |
| TIM-03 | Timer 0 sets its IST bit at T0C values 0, 1, 2, 224, 225 and 263 at literal lines; 264 and 1023 never fire; TENB=0 suppresses it; the counter clears at VBlank-OUT. | T0C/T1MD window; counter/compare in `vs_scu_tick`; literal line table. |
| SCU-01 | IMS resets to `0x0000BFFF` with 1 = masked and the four modeled bit-to-source assignments stated; IST resets to 0 and is read-only to the guest; only longword cache-through access is admitted; a wrong width or address, an IST write, or clearing an unimplemented IMS bit is a typed fault with no partial commit; the reset-unmasked unimplemented bit never fires. | IMS/IST source table; longword window; validate-before-commit; new `VS_GUEST_FAULT_SCU_*`. |
| SCU-02 | A masked event remains set while masked; an IMS write also writes its value to IST (source-backed mask-change clear): enabled sources' pending bits clear and masked bits maintain; only the accepted bit clears on acceptance (model policy, no primary source); a simultaneously pending source remains pending. | `ist &= ims` on the staged IMS write; `vs_scu_accept` internal clear-one-bit; Phase 24 tests the mask-change and pending rules; acceptance-clear path is exercised via the existing seam. |
| SCU-03 | Within one tick, HBlank-IN is processed before Timer 0; an IMS write takes effect at the next tick boundary. | Event order in `vs_scu_tick`; staged `pending_ims` committed at the next tick start. |

## Focus Question Answers

### 1. Exact IMS bit-to-source mapping and the `0x0000BFFF` reset

[S] SCU ST-097-R5 §3.5 Fig. 3.21 p.57; the same table is in the English HTML transcription `hard/scu_/hon/p03_05.htm` (infoChunk and the Exodus archive mirror agree):

| IMS bit | Source | Vector | Level | Modeled? |
|---:|---|---:|---:|---|
| 0 | V-Blank-IN | `0x40` | 15 | yes |
| 1 | V-Blank-OUT | `0x41` | 14 | yes |
| 2 | H-Blank-IN | `0x42` | 13 | yes |
| 3 | Timer-0 | `0x43` | 12 | yes |
| 4 | Timer-1 | `0x44` | 11 | no |
| 5 | SP/DSP end | `0x45` | 10 | no |
| 6 | Sound request | `0x46` | 9 | no |
| 7 | System manager | `0x47` | 8 | no |
| 8 | PAD | `0x48` | 8 | no |
| 9 | Level-2 DMA end | `0x49` | 6 | no |
| 10 | Level-1 DMA end | `0x4A` | 6 | no |
| 11 | Level-0 DMA end | `0x4B` | 5 | no |
| 12 | DMA illegal | `0x4C` | 3 | no |
| 13 | Sprite drawing end | `0x4D` | 2 | no |
| 14 | Undocumented | — | — | no |
| 15 | A-Bus | — | — | no |

[S] IMS is at `25FE00A0H`, write-only, initial `0000BFFFH`, and **0 = enabled, 1 = masked** (`p03_05.htm`: "When the register value is 0, interrupts are not masked, and when the register value is 1, interrupts are masked"). `0xBFFF = 0b1011_1111_1111_1111`, so bit 15 = 1 (masked), bit 14 = 0 (unmasked), bits 13–0 = 1 (masked). The four modeled sources (bits 0–3) are therefore **all masked at reset**; bit 14 is the reset-unmasked unimplemented bit and has no event, so it never sets IST. The WebSearch summary that said "only bit 14 is 1" was self-contradictory; the two HTML mirrors agree with the binary above.

[S] IST is at `25FE00A4H`, initial `00000000H`, read-only; 0 = no interrupt, 1 = interrupt occurring; bits 31–16 are external interrupts, bits 13–0 mirror IMS13–0, bits 15/14 are reserved. Writes are prohibited (`ST-210 No.07 p.4`; `p03_05.htm`: "writing to this register is prohibited").

### 2. Register widths, alignment, cache-through addresses, and IMS/IST semantics

- [S] Use cache-through addresses for SCU registers (`ST-210 No.05 p.4`). The admitted window is `0x25FE0090` (T0C), `0x25FE0098` (T1MD), `0x25FE00A0` (IMS), `0x25FE00A4` (IST); the `0x05FE....` alias is not admitted.
- [I] **Longword-only, 4-byte aligned** is the project's admission policy (the context decision), not a quoted manual sentence. The SCU registers are 32-bit-aligned; a word/byte access or a misaligned longword returns a typed `VS_GUEST_FAULT_SCU_ACCESS_WIDTH`; a longword at an unadmitted address returns `VS_GUEST_FAULT_SCU_UNADMITTED`.
- [S] IMS is write-only; IST is read-only. [S] ST-162-R1 §2.1–2.2 p.9: after the mask is set/changed, the SCU interrupt status register is cleared; `SYS_SETSCUIM` writes the same mask value to IST, where **write 0 clears and write 1 maintains**. [I] The equivalent model is `ist &= ims` on an IMS write: bits where IMS=0 (enabled) clear; bits where IMS=1 (masked) maintain. The IST side effect is internal to the IMS write; the guest still cannot write IST directly.
- [S] T0C is `25FE0090H`, 10 bits (T0C9–0), write-only, initial value undefined; Timer 0 increments on H-Blank-IN, is cleared by V-Blank-OUT, and interrupts when the counter equals T0C. T0C=0 fires at the same timing as V-Blank-OUT; T0C=1 is the first active line's H-Blank, 224 the last active line, 225 immediately after the active display, 263 the H-Blank one line before the effective screen, and 264–1023 never (`ST-097 §2.2 p.30, §3.4 p.55-56`; `ST-210 No.30 p.9`).
- [S] T1MD is `25FE0098H`, initial `00000000H`; bit 0 is `TENB` (0 = timer operation off, 1 = on), bit 8 selects Timer 1 every-line vs Timer-0-line. [I] The phase needs only bit 0.

### 3. Timer 0 behavior and the NTSC 263/224-line T0C table

[S] The source table is literal; the **line numbers are model policy** and must be aligned to the raster:

| T0C | Event | Model tick (one frame from tick 0) | Model line |
|---:|---|---:|---:|
| 0 | same timing as V-Blank-OUT | 0 | VBlank-OUT boundary (profile anchor line 262) |
| 1 | first active line's H-Blank | 768 | 0 |
| 2 | second active line's H-Blank | 1,792 | 1 |
| 224 | last active line's H-Blank | 229,120 | 223 |
| 225 | just after the active screen | 230,144 | 224 |
| 263 | one line before the effective screen | 269,056 | 262 |
| 264–1023 | never | — | — |

[I] Implementation: clear `timer0_counter` at VBlank-OUT (phase 0); on each HBlank-IN, if `TENB`, increment the counter and compare to `T0C`; if equal, set IST bit 3 and increment the raised count. If `T0C==0`, fire at the VBlank-OUT tick. `TENB=0` suppresses both the increment and the fire; the counter still clears at VBlank-OUT. The counter reaches 263 and never 264+, so 264–1023 never fire. Mid-frame T0C/TENB changes are policy; apply them at the next tick boundary for consistency with IMS.

**Critical alignment:** the model must treat tick 0 as the VBlank-OUT boundary **after line 262 / start of line 0**, with line `l` at `[l*1024, (l+1)*1024)`, HBlank at `l*1024+768`, VBlank-IN at `224*1024`, and VBlank-OUT at `phase == 0` and `phase == 269312`. Then the first HBlank after the clear is line 0's and T0C=1 matches the source. If the planner numbers the phase-0 tick as line 262 (the literal "VBlank-OUT at line 262" read as the start of that line), T0C=1..263 shift by one and TIM-03 fails the source table. The profile constant `vblank_out_line = 262` is the **anchor line whose end is the boundary**, not the `last_line` value at tick 0 (which is 0).

### 4. TVSTAT bit layout, TVMD.DISP gating, and where the VDP2 window lives

- [S] TVSTAT (VDP2 offset `0x004`): VBLANK bit 3, HBLANK bit 2, ODD bit 1 (always 1 in non-interlace), PAL bit 0 (`VDP2 ST-058-R2 p.21-22`). [S] Technical Bulletin #13 (Sattechs, 1995-06-02): VBLANK is valid only when TVMD.DISP=1; when DISP=0, VBLANK always reads 1.
- [O] The current VDP2 window is at `0x05F80000` and `0x25F80000` (`src/core.c:898-909`), with a 256-byte register array (`VDP2_REGISTER_CAPACITY`). `src/core.c:943-947`:
  ```c
  static int vdp2_register_readable(size_t offset)
  {
      return offset == 0x000U || offset == 0x00eU ||
             (offset >= 0x070U && offset <= 0x07eU) || offset == 0x0f8U;
  }
  ```
  Offset `0x004` is not readable today, and `vdp2_register_write_mask` has no `0x004` case, so a guest read of TVSTAT is refused.
- [I] Store the shadow in `vdp2_registers[0x004]` each tick for profile 6 (big-endian), and special-case a **word read** (`size == 2`) of offset `0x004` in `vdp2_access_pointer` before the generic loop:
  ```c
  if (!write && is_sh2_profile(instance->profile_id) &&
      offset == 0x004U && size == 2U) {
      *out_pointer = instance->vdp2_registers + 0x004U;
      return 1;
  }
  ```
  A longword read at `0x004` spans `0x004`/`0x006`; recommend refusing it (word-only) rather than admitting a second reserved halfword. A guest write to `0x004` stays refused (read-only).
- [I] Shadow policy: `vblank = (line >= 224)`; `hblank = (tick_in_line >= 768)`; `tvstat = ((vblank || !disp) ? 0x8 : 0) | (hblank ? 0x4 : 0) | 0x2`. The ODD bit is always 1 and PAL is 0. This gives `0x0002` at tick 0 with DISP=1, `0x0006` at tick 768, `0x000A` at line 224 tick 0, `0x000E` at line 224 tick 768, and `0x000A` at tick 0 with DISP=0. The HBlank window width is model policy; only the event position (768) is source-backed.

### 5. Current tick loop, reset path, bus windows, profile gating; where `src/scu.c` fits

- [O] `src/core.c:109-112` is the profile gate: `static int is_sh2_profile(vs_profile_id profile_id) { return profile_id == VS_PROFILE_DIRECT_LOAD_SH2; }`.
- [O] `include/virtuasaturn/core.h:154-163` fixes profile 6:
  ```c
  typedef enum {
      VS_PROFILE_DIRECT_DIAGNOSTIC = 1,
      VS_PROFILE_SHARED_DIAGNOSTIC = 2,
      VS_PROFILE_DIRECT_LOAD = 3,
      VS_PROFILE_DIRECT_LOAD_GRAPHICS = 4,
      VS_PROFILE_DIRECT_LOAD_AUDIO = 5,
      /* Provisional: built on profile 4 (graphics, no audio); interrupts and
       * timing are unavailable and the hardware is unqualified. */
      VS_PROFILE_DIRECT_LOAD_SH2 = 6
  } vs_profile_id;
  ```
- [O] `include/virtuasaturn/core.h:125-130` is the fault-enum tail where the new `VS_GUEST_FAULT_SCU_*` values append:
  ```c
      VS_GUEST_FAULT_AUDIO_ACCESS_WIDTH,
      VS_GUEST_FAULT_AUDIO_UNADMITTED,
      VS_GUEST_FAULT_AUDIO_UNINITIALIZED,
      VS_GUEST_FAULT_AUDIO_UNSUPPORTED
  } vs_guest_fault_kind;
  ```
- [O] `include/virtuasaturn/core.h:190` is the capability line:
  ```c
  uint32_t disc_boot_available, interrupts_available, hardware_timing_qualified;
  ```
- [O] `clear_execution_state` (`src/core.c:423-474`) zeroes the CPUs (`(void)memset(instance->cpus, 0, sizeof(instance->cpus));`) and conditionally resets the SCSP (`if (is_audio_profile(instance->profile_id)) vs_scsp_reset(&instance->scsp);`). It is called by `vs_instance_reset` and `vs_instance_load_direct`. Add a profile-6 SCU reset here and set `instance->cpus[0].sr = 0x000000f0` after the CPU memset for profile 6.
- [O] `data_pointer` (`src/core.c:1245-1271`) and `write_guest_data` (`src/core.c:1372-1406`) are the guest bus. The profile-5 SCSP path is special-cased before the passive-write path; the SCU window should follow that pattern (read in `vs_core_read` before `data_pointer`; write in `write_guest_data` before `prepare_passive_guest_write`).
- [O] `vs_instance_advance` (`src/core.c:1669-1768`) does one CPU step per tick (`vs_sh2_step`, `:1728`), then graphics, then `++instance->diagnostic_ticks` (`:1736`). Insert `vs_scu_tick` **before** the CPU step (after input/SMPC completion), passing the current `diagnostic_ticks` and the TVMD.DISP bit; the CPU then sees the tick's IST/TVSTAT state. The tick increment stays after the CPU.
- [O] The library source list is `add_library(virtuasaturn STATIC src/core.c src/scsp.c src/sh2.c src/sh2_decode.c)` (`CMakeLists.txt:29`); add `src/scu.c`. `src/scu.h` is internal (not installed).
- [O] Seven tests include `../src/core.c` textually: `tests/audio_fault_contract.c`, `tests/cpu_classify_sweep.c`, `tests/execution_overflow.c`, `tests/graphics_work_overflow.c`, `tests/kernel_runner.c`, `tests/smpc_contract.c`, `tests/sh2_noncontrol_contract.c`. Each must also `#include "../src/scu.c"` once `core.c` calls `vs_scu_tick`, or the textual build will not link.
- [O] `vs_core_interrupt_request_eligible` (`src/core.c:1634-1648`) and `vs_sh2_enter_interrupt` (`src/sh2.c:439-458`) are the existing seam. `vs_sh2_enter_interrupt` refuses when `cpu->waiting_for_interrupt != 0` and otherwise checks the eligibility gate; it stays test-injected only in Phase 24.

### 6. Existing public API shape and the smallest additive surface

- [O] The public header already has `vs_graphics_profile_info` with `interrupts_available` and `hardware_timing_qualified` (`include/virtuasaturn/core.h:182-197`); `vs_audio_profile_get` and `vs_graphics_profile_get` are the profile-query pattern (out pointer first, profile check, static struct, output unchanged on refusal).
- [I] Add:
  ```c
  typedef enum { VS_RASTER_TIME_SYNTHETIC = 0 } vs_raster_time_policy;

  #define VS_RASTER_NOT_MODELLED_SLAVE_CPU  UINT32_C(0x0001)
  #define VS_RASTER_NOT_MODELLED_NMI        UINT32_C(0x0002)
  #define VS_RASTER_NOT_MODELLED_SMPC       UINT32_C(0x0004)
  #define VS_RASTER_NOT_MODELLED_SCU_DMA    UINT32_C(0x0008)
  #define VS_RASTER_NOT_MODELLED_SPRITE_END UINT32_C(0x0010)

  typedef struct {
      uint32_t lines;                 /* 263 */
      uint32_t effective_lines;       /* 224 */
      uint32_t ticks_per_line;        /* 1024 */
      uint32_t hblank_tick;           /* 768 */
      uint32_t vblank_in_line;        /* 224 */
      uint32_t vblank_out_line;       /* 262 (anchor line whose end is tick 0) */
      uint64_t ticks_per_frame;       /* 269312 */
      vs_raster_time_policy time_policy;
      uint32_t not_modelled_mask;
      uint32_t hardware_timing_qualified; /* 0 */
  } vs_raster_profile_info;

  typedef struct {
      uint64_t raised[4];    /* VBlank-IN, VBlank-OUT, HBlank-IN, Timer 0 */
      uint64_t accepted[4];  /* zero until Phase 25 */
      uint64_t sleep_ticks;  /* zero until Phase 26 */
      uint32_t last_line;
      uint32_t last_tick_in_line;
      uint32_t ims;
      uint32_t ist;
  } vs_interrupt_work_info;

  vs_status vs_raster_profile_get(vs_profile_id profile_id, vs_raster_profile_info *out_info);
  vs_status vs_instance_interrupt_work_get(const vs_instance *instance,
                                           vs_interrupt_work_info *out_info);
  ```
  Both are profile-6-only; null arguments are `VS_INVALID_ARGUMENT` before the profile check; a non-profile-6 argument is `VS_UNSUPPORTED`; output is unchanged on refusal. The `ims`/`ist` words make SCU-01 observable through the public query; if the owner prefers the minimum API, the white-box contract can read `instance->scu` instead.
- [I] The `not_modelled_mask` must at least name the five required sources; optionally add bits for the other IMS-unimplemented sources (Timer 1, DSP end, sound request, system manager, PAD, A-Bus, undocumented bit 14). Document the mask in `docs/api-contract.md`.

### 7. Test strategy, gate updates, and budgets

- [I] One **white-box** C contract `tests/scu_raster_contract.c` following `tests/sh2_noncontrol_contract.c`: `#include "../src/core.c"`, `"../src/scu.c"`, `"../src/scsp.c"`, `"../src/sh2_decode.c"`, `"../src/sh2.c"`, no library link, `main` prints `scu_raster_contract: ok`. This gives the contract direct access to `instance->scu.ims/ist/timer0_counter` while still calling the real public functions.
- [O] `CMakeLists.txt:691-694` is the `profile6_contract` registration pattern:
  ```cmake
  add_executable(profile6_contract tests/profile6_contract.c)
  target_link_libraries(profile6_contract PRIVATE virtuasaturn)
  add_test(NAME profile6_contract COMMAND profile6_contract)
  set_tests_properties(profile6_contract PROPERTIES TIMEOUT 10)
  ```
  Add `scu_raster_contract` beside it (no `target_link_libraries`; include dirs only, like `sh2_noncontrol_contract`), `TIMEOUT 10`, above the final `FAIL_REGULAR_EXPRESSION` statements.
- [O] `scripts/check.py:47-59` is the literal `HEADLESS` set; add `scu_raster_contract` to both `REQUIRED` and `HEADLESS`, and add `src/scu.c`, `src/scu.h` to the `files` identity list (the `tests/*.c` glob covers the new test).
- [O] **Only one** `len(HEADLESS)==43` literal exists: `tests/qualification_evidence_contract.py:853` (`self.assertEqual(len(HEADLESS),43)`). The ADVERSARIAL's "line 620" is the builder-size assertion, not a HEADLESS count. Update line 853 to 44; add `scu_raster_contract` to the subset at `:855` if desired.
- [O] Current-state prose counts also move 43 -> 44: `README.md:23` ("runs the 43 tests"), `docs/qualification.md:1623` ("43 entries"), `:1625` ("43-entry qualification invariant"). `docs/qualification.md:1675` ("43/43 in 6.039 s") is a historical Phase 23 observation; leave it as historical or annotate it.
- [I] No new fixture builder. Hand-encode the guest programs in the contract, following `p6_guest`/`p6_put` in `tests/profile6_contract.c`. No new SH-2 compiler run. No time, size or tick-cap bound raised: the 300 s headless deadline, 58 s canonical deadline, 200,000-tick caps (`src/sh2_run.c:39`, `tests/kernel_runner.c:42`, `scripts/build_sh2_kernels.py:287`), 4096-tick per-call cap and copy caps stay unchanged. The one-frame test advances 269,312 ticks in 4096-tick chunks (~66 calls).

### 8. Implementation pitfalls

- **Tick-0/T0C alignment:** see §3. Pin tick 0 = VBlank-OUT at the line-262/line-0 boundary; first HBlank is line 0's.
- **TVSTAT read side effects:** the shadow is written only by the tick; a read copies `vdp2_registers[0x004]` and must not clear/latch it.
- **IMS write timing:** stage `pending_ims`; commit `ims = pending_ims; ist &= ims;` at the start of the next `vs_scu_tick`. The current tick's raster events use the old mask. Validate the width/address/unimplemented bits **before** staging so a refusal commits nothing.
- **Same-tick order:** process HBlank-IN before the Timer 0 comparison. This is observable: with T0C=1, Timer 0 must fire at the first HBlank (tick 768), which only happens if the counter increments before the compare.
- **Reset SR `0xF0`:** set it in `clear_execution_state` for profile 6 after the CPU memset; do not change profiles 1–5. The existing `sh2nc_check_special_registers` helper (`tests/sh2_noncontrol_contract.c:1810-1825`) currently expects `sr = 0` for the reset/direct-load poststate; update the two poststate calls (`:1853`, `:1872`) to expect `0xF0`. A fresh unloaded instance still reports SR 0 until load/reset.
- **Test-injected seam:** `vs_sh2_enter_interrupt` still refuses a waiting CPU and requires `image_loaded`, no fault, level > SR mask and no inhibit. Add an internal `vs_scu_accept(&instance->scu, source_index)` that clears only the taken IST bit and increments `accepted[source_index]`; call it from the Phase 25 acceptance path and from the Phase 24 contract after a successful seam entry. Do not call it from the tick loop.
- **Profiles 1–5:** gate every new path on `is_sh2_profile`. The `vs_scu` field is new in the instance, but no test pins `sizeof(vs_instance)` or hashes the whole instance; the existing heap snapshots compare before/after and include the zeroed field.
- **`terminal_waiting` stays unchanged:** it uses `injected_level=0`, so a sleeping profile-6 guest still stops after one tick; Phase 26 changes it. The reset SR `0xF0` and the masked IMS keep the existing sleep tests terminal.
- **Installed consumer:** `tests/installed/consumer.c:384-385` currently checks `!g.interrupts_available && !g.hardware_timing_qualified`; update to `g.interrupts_available && !g.hardware_timing_qualified`. The sleep stop at 5 ticks (`:416-427`) stays valid.
- **`profile6_contract.c`:** update the machine string (`:38-41`), the availability assertion (`:49`), and add `loaded.sr == 0xF0` to `p6_cpu_state_contract`; the profile name `direct-load-sh2-provisional` is unchanged.

### 9. Validation Architecture

See the dedicated section below. The validation dimensions are: literal source constants; literal tick/line/T0C tables; guest-visible register reads/writes; typed-fault/no-partial-commit; profile preservation; installed/public capability; and headless-only claim limits. The commands are targeted CTest, the full headless gate, and the focused headless sanitizer. Hardware event timing, acceptance-clear, TVSTAT latch timing, IMS write buffering, mid-frame changes, native/AppKit and retail software remain unobservable.

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Synthetic raster timeline | Core device model (`src/scu.c`) | Tick loop (`src/core.c`) | Pure function of `diagnostic_ticks`; explicit state in the instance. |
| SCU register window | Core bus (`src/core.c`) -> SCU handler (`src/scu.c`) | Public `vs_instance_read_memory` | Guest bus access with width/address admission and typed faults. |
| TVSTAT shadow | VDP2 register window (`src/core.c`) | SCU tick (`src/scu.c`) | Shadow updated each tick; read-only and side-effect-free. |
| Timer 0 | SCU device (`src/scu.c`) | Tick loop | Counter/compare state; clear at VBlank-OUT. |
| Public raster/work queries | Public API (`core.h`/`core.c`) | — | Additive, no stable ABI. |
| Profile metadata | Public API (`src/core.c`) | — | `interrupts_available=1`, `hardware_timing_qualified=0`, machine string. |
| Verification | `tests/scu_raster_contract.c` | CTest / `scripts/check.py` | One white-box contract; no new fixture builder. |

## Standard Stack

### Core
| Library | Version | Purpose | Why Standard |
|---------|---------|---------|--------------|
| C17 (project compiler) | AppleClang 21.0.0.21000101 (documented) | Core and tests | Existing project language; libc only. |
| CMake / CTest | 4.4.3 (documented) | Build and test registration | Existing gate. |
| Python 3 | 3.14.4 (documented) | Check scripts, qualification contract | Host orchestration only, not a core runtime dependency. |

[O] Versions are from `docs/qualification.md:70-79`; they were not re-probed this session.

### Supporting
| Library | Version | Purpose | When to Use |
|---------|---------|---------|-------------|
| Existing `src/core.c` bus and fault helpers | current | Address windows, `window_valid`, `set_data_fault`, `prepare_passive_guest_write` | Reuse for the SCU/TVSTAT window; do not duplicate. |
| Existing `src/scsp.c` device-module pattern | current | Reset/tick/write/read shape | Model `src/scu.c` on it. |

### Alternatives Considered
| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| New `src/scu.c` | Put raster/SCU state in `core.c` | `core.c` is already 1,782 lines; the context locks the new translation unit. |
| White-box contract | Public-only contract | Public-only needs `ims`/`ist`/counter in the work query; white-box follows `sh2_noncontrol_contract.c` and inspects the real state. |
| Guest longword T0C/T1MD access | Test-only internal setter | Guest access matches the "SCU interrupt-source window" scope; a test-only setter is smaller but less representative. |

**Installation:** none. No external package is added.

## Package Legitimacy Audit

Not applicable: this phase installs no external package. It adds C source files to the existing C17/CMake project; the core uses libc only. The package-legitimacy gate is not run.

## Architecture Patterns

### System Architecture Diagram

```
guest store/load                    tick loop (src/core.c)
      |                                   |
      v                                   v
core bus window  --profile 6-->  vs_scu_tick(scu, diagnostic_ticks, DISP)
  |         |                           |
  |         |                           +--> raster phase (tick % 269312)
  |         |                           +--> VBlank-OUT / VBlank-IN / HBlank events
  |         |                           +--> Timer 0 counter/compare (TENB, T0C)
  |         |                           +--> IST bits + raised counts
  |         |                           +--> TVSTAT shadow (VBLANK/HBLANK/ODD/PAL)
  |         v
  |   SCU handler (src/scu.c)
  |     IMS write -> stage pending_ims (next tick: ist &= ims)
  |     IST read  -> current IST (read-only)
  |     T0C/T1MD  -> timer state
  |     faults    -> VS_GUEST_FAULT_SCU_* (no partial commit)
  v
CPU step (src/sh2.c)  -- no production acceptance in Phase 24
      |
      v
public queries: vs_raster_profile_get, vs_instance_interrupt_work_get
```

### Recommended Project Structure

```
src/
├── core.c          # instance field, reset, bus windows, tick-loop call, public wrappers
├── core.h          # public declarations (include/virtuasaturn/core.h)
├── scu.c           # NEW: raster timeline, IMS/IST, Timer 0, TVSTAT, work counts
├── scu.h           # NEW: internal vs_scu struct and functions
├── sh2.c           # unchanged: CPU entry primitive stays here
└── scsp.c          # model for a profile-specific device translation unit
tests/
├── scu_raster_contract.c   # NEW: one white-box contract
├── profile6_contract.c     # metadata + reset SR updates
└── sh2_noncontrol_contract.c # availability + reset SR + include scu.c
```

### Pattern 1: Profile-specific device translation unit (SCSP model)
**What:** `vs_scu` state and `vs_scu_reset`/`vs_scu_tick`/`vs_scu_write`/`vs_scu_read` live in `src/scu.c`; `core.c` owns the instance field and calls once per tick.
**When to use:** all profile-6 raster/SCU work.
**Example:**
```c
/* [I] skeleton; constants are source-backed where noted, tick mapping is policy */
typedef struct {
    uint32_t ims, ist, pending_ims, ims_pending;
    uint32_t t0c, t1md, timer0_counter;
    uint64_t raised[4], accepted[4], sleep_ticks;
    uint32_t last_line, last_tick_in_line;
} vs_scu;
```

### Pattern 2: Validate-before-commit typed fault (SCSP `scsp_classify` model)
**What:** validate width, alignment, address and value; only then mutate IMS/IST/Timer state. A refusal records a `vs_guest_fault_kind` and leaves state unchanged.
**When to use:** every SCU guest access and the IMS write.

### Pattern 3: Once-per-tick device step (SCSP `vs_scsp_tick` model)
**What:** `vs_scu_tick` runs once per tick, before the CPU step, using the current `diagnostic_ticks`; it is a pure phase calculation plus explicit device state.
**When to use:** raster events, Timer 0, TVSTAT shadow.

### Pattern 4: Public profile query (`vs_audio_profile_get` model)
**What:** null out pointer -> `VS_INVALID_ARGUMENT`; non-profile-6 -> `VS_UNSUPPORTED`; fill a static struct; output unchanged on refusal.
**When to use:** `vs_raster_profile_get`, `vs_instance_interrupt_work_get`.

### Pattern 5: Profile gating (`is_sh2_profile`)
**What:** every new field, bus branch, tick call and metadata change is gated on profile 6; profiles 1–5 keep their current behavior and digests.

### Anti-Patterns to Avoid
- **Putting raster state in `sh2.c`:** the context keeps CPU entry in `sh2.c`; the source side belongs in `scu.c`.
- **Wall clock, callbacks or threads:** the raster is a pure function of `diagnostic_ticks`.
- **Clearing all IST bits on acceptance:** only the taken bit clears; a simultaneously pending source remains pending (Phase 25 mutant).
- **Applying IMS writes immediately within the tick:** stage to the next tick boundary (SCU-03).
- **Admitting word/byte SCU access:** longword-only, 4-byte aligned, cache-through.
- **Changing profiles 1–5 or the profile name:** only profile 6 changes; the name is one-way.
- **Raising a bound or adding a fixture builder:** update the test-count literal deliberately; no new compiler/fixture.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Address-window validation | New ad-hoc pointer arithmetic | `window_valid` (`src/core.c:879-883`) | Already handles 64-bit bounds and zero-size spans. |
| Typed guest faults | New status/stop reason | Existing `vs_guest_fault_kind` + `set_data_fault` | Preserves the established stop/fault contract. |
| Exception/entry frame | New stack/vector code | `vs_core_exception_frame`, `vs_sh2_enter_interrupt` | Phase 25 uses them; Phase 24 keeps the seam. |
| Profile-specific device module | Put SCU in `core.c` | `src/scsp.c` pattern | Keeps `core.c` from growing and mirrors the existing translation unit. |
| Public profile query | New query style | `vs_audio_profile_get`/`vs_graphics_profile_get` pattern | Consistent refusal order and output preservation. |
| Guest program encoder | New fixture builder/compiler | Hand-encoded words in the test (`p6_put`/`p6_guest`) | No new fixture builder; the context forbids one. |

**Key insight:** the hard parts are the phase alignment and the mask-change semantics, not the plumbing. Reuse the existing bus/fault/profile-query patterns and spend the effort on the literal tables and the no-partial-commit tests.

## Folded Debt (W5/W6/W7)

- **W5** [O]: `docs/qualification.md:1623-1626` says "The Phase 23 additions are `profile6_contract`, `profile6_runner_contract` and `profile6_guest_proof`, pinned by ... the `vs_build_tree` lock group." `profile6_contract` is a Phase 20 registration (`CMakeLists.txt:691-694`, `TIMEOUT 10`, no `vs_build_tree` lock). Correct the sentence: only `profile6_runner_contract` and `profile6_guest_proof` are Phase 23 additions in `vs_build_tree`; `profile6_contract` is Phase 20 without the lock. Update the count to 44.
- **W6** [O]: `build/headless-sanitize/headless-evidence.json` is a stale Phase 22 failing aggregate record (12,214 bytes, 2026-12-05). Remove or rename it and record in the Phase 24 summary that it was a Phase 22 aggregate, not current evidence; the fresh focused sanitizer result is the `LastTest.log` 8/8 observation.
- **W7** [O]: `.planning/milestones/v1.4-phases/23-proof-and-qualification/23-02-SUMMARY.md:142` records the historical plain-runner digest `45d39b70…3d066a`; the retained proof report records the current runner `536140a9…`. Add a dated correction note to the summary (do not silently rewrite the historical record).
- **W4** deferred to Phase 27; **WR-01** deferred with its existing trigger.

## Common Pitfalls

### Pitfall 1: Tick-0/line-262/T0C off by one
**What goes wrong:** tick 0 is labeled line 262 and the first HBlank is line 262's; T0C=1 then fires at line 262, T0C=263 at line 261, and TIM-03 fails the ST-210 table.
**Why it happens:** the prose "VBlank-OUT at line 262" is read as "start of line 262" instead of "the boundary after line 262."
**How to avoid:** phase 0 = VBlank-OUT boundary; line `l` at `[l*1024, (l+1)*1024)`; HBlank at `l*1024+768`; VBlank-IN at `224*1024`; VBlank-OUT at `phase==0`/`269312`. Pin the literal table.
**Warning signs:** T0C=1 fires at tick 768 but the work query says line 262; T0C=263 fires at tick 268,288.

### Pitfall 2: IMS bit-14 confusion
**What goes wrong:** `0xBFFF` is read as "bit 14 set" or "all sources enabled"; the model masks/unmasks the wrong bits.
**Why it happens:** `0xBFFF = 1011_1111_1111_1111`: bit 15=1, bit 14=0, bits 13–0=1. The WebSearch summary was self-contradictory.
**How to avoid:** use the primary HTML table; bits 0–3 are the modeled sources and are masked at reset; bit 14 is unmasked but undocumented and never fires.
**Warning signs:** a reset frame sets IST bit 14 or leaves VBlank unmasked.

### Pitfall 3: Mask-change clear implemented as "deliver on unmask"
**What goes wrong:** unmasking a source delivers a latched event; the source-backed ST-162-R1 behavior clears it.
**Why it happens:** the older v1.5 draft policy said "masked events deliver on unmask."
**How to avoid:** on an IMS write, `ist &= ims`: enabled bits clear, masked bits maintain. Test both directions.
**Warning signs:** a guest unmasks a source and its pending IST bit survives.

### Pitfall 4: Partial commit on a refused SCU access
**What goes wrong:** a wrong-width or unimplemented-bit write changes `ims` or `ist` before the fault.
**Why it happens:** the handler mutates before validating.
**How to avoid:** validate width, alignment, address and the unimplemented-bit pattern; stage `pending_ims`; only commit at the next tick.
**Warning signs:** a fault result with changed IMS/IST bytes.

### Pitfall 5: TVSTAT read side effects / wrong window
**What goes wrong:** a read latches/clears the shadow, or the read is refused because `0x004` is not in `vdp2_register_readable`.
**Why it happens:** reusing the write-mask loop for a read-only register.
**How to avoid:** special-case a profile-6 word read of `0x004` before the loop; update the shadow only in the tick.
**Warning signs:** a second TVSTAT read differs, or the guest data fault is `DATA_RANGE`.

### Pitfall 6: Forgetting the textual `core.c` tests
**What goes wrong:** the seven tests that include `../src/core.c` fail to link after `core.c` calls `vs_scu_tick`.
**Why it happens:** `src/scu.c` is a new translation unit not included in those tests.
**How to avoid:** add `#include "../src/scu.c"` to all seven (and the new contract), and `src/scu.c` to the library source list.
**Warning signs:** undefined `vs_scu_*` symbols in the textual test builds.

### Pitfall 7: Gate literals and prose counts
**What goes wrong:** the selection invariant fails or the docs lie.
**Why it happens:** the 43 -> 44 count appears in `scripts/check.py`, `tests/qualification_evidence_contract.py:853`, `README.md:23`, `docs/qualification.md:1623/1625`.
**How to avoid:** update all deliberately; only one `len(HEADLESS)==43` literal exists (line 853), contrary to the "both literals" shorthand.
**Warning signs:** `len(HEADLESS)` assertion failure; README says 43 while the gate runs 44.

## Code Examples

### IMS write (staged, validate-before-commit, ST-162-R1 clear)

```c
/* [I] recommendation; source facts: IMS bits 0-3, reset 0xBFFF, 1=masked,
 * ST-162-R1 "write 0 clears, write 1 maintains". */
static int scu_write_ims(vs_scu *s, uint32_t value, vs_guest_fault_kind *out_kind)
{
    /* Unimplemented bits 4-15 keep their reset pattern (bit 14=0, others=1). */
    if ((value & UINT32_C(0x0000fff0)) != UINT32_C(0x0000bff0)) {
        *out_kind = VS_GUEST_FAULT_SCU_UNIMPLEMENTED;
        return 0;
    }
    s->pending_ims = value;
    s->ims_pending = 1;
    return 1;
}

/* at the start of the next vs_scu_tick */
if (s->ims_pending) {
    s->ims = s->pending_ims;
    s->ist &= s->ims;   /* enabled bits clear, masked bits maintain */
    s->ims_pending = 0;
}
```

### Raster/Timer tick (literal table)

```c
/* [I] tick mapping is policy; counts and T0C table are source-backed. */
uint16_t vs_scu_tick(vs_scu *s, uint64_t tick, uint32_t disp)
{
    const uint64_t phase = tick % UINT64_C(269312);
    const uint32_t line = (uint32_t)(phase / UINT32_C(1024));
    const uint32_t in_line = (uint32_t)(phase % UINT32_C(1024));

    if (phase == 0) {                       /* VBlank-OUT boundary */
        s->timer0_counter = 0;
        s->ist |= (1u << 1);
        ++s->raised[1];
        if (s->t1md & 1u && s->t0c == 0) { s->ist |= (1u << 3); ++s->raised[3]; }
    }
    if (in_line == 0 && line == 224) {      /* VBlank-IN */
        s->ist |= (1u << 0);
        ++s->raised[0];
    }
    if (in_line == 768) {                   /* HBlank-IN before Timer 0 */
        s->ist |= (1u << 2);
        ++s->raised[2];
        if (s->t1md & 1u && ++s->timer0_counter == s->t0c) {
            s->ist |= (1u << 3);
            ++s->raised[3];
        }
    }
    s->last_line = line;
    s->last_tick_in_line = in_line;
    {
        const uint32_t vblank = line >= 224u;
        const uint32_t hblank = in_line >= 768u;
        return (uint16_t)((vblank || !disp ? 0x8u : 0u) | (hblank ? 0x4u : 0u) | 0x2u);
    }
}
```

### Public query (profile-6-only, output unchanged on refusal)

```c
/* [I] follows vs_audio_profile_get / vs_graphics_profile_get. */
vs_status vs_raster_profile_get(vs_profile_id profile_id, vs_raster_profile_info *out_info)
{
    if (out_info == NULL) return VS_INVALID_ARGUMENT;
    if (!is_sh2_profile(profile_id)) return VS_UNSUPPORTED;
    *out_info = (vs_raster_profile_info){
        .lines = 263, .effective_lines = 224, .ticks_per_line = 1024,
        .hblank_tick = 768, .vblank_in_line = 224, .vblank_out_line = 262,
        .ticks_per_frame = UINT64_C(269312),
        .time_policy = VS_RASTER_TIME_SYNTHETIC,
        .not_modelled_mask = VS_RASTER_NOT_MODELLED_SLAVE_CPU |
                             VS_RASTER_NOT_MODELLED_NMI |
                             VS_RASTER_NOT_MODELLED_SMPC |
                             VS_RASTER_NOT_MODELLED_SCU_DMA |
                             VS_RASTER_NOT_MODELLED_SPRITE_END,
        .hardware_timing_qualified = 0
    };
    return VS_OK;
}
```

## State of the Art

| Old Approach | Current Approach | When Changed | Impact |
|--------------|------------------|--------------|--------|
| Interrupt seam test-injected only; no production sources | SCU source window (IMS/IST, Timer 0) + synthetic raster | Phase 24 | Sources are modeled; acceptance/wake stay Phase 25/26. |
| TVSTAT unreadable | Profile-6 TVSTAT shadow word read | Phase 24 | Guest can observe VBlank/HBlank bits. |
| IMS/IST absent | Longword cache-through IMS/IST window | Phase 24 | Guest can mask/unmask and read status; typed faults. |
| `interrupts_available=0` for profile 6 | `interrupts_available=1`, `hardware_timing_qualified=0` | Phase 24 | Capability claim; name unchanged. |
| "Masked events deliver on unmask" | ST-162-R1 mask-change clear (`ist &= ims`) | Phase 24 | Source-backed behavior; pending events clear on unmask. |
| Table 2.16 inhibit list | SH7604 Table 4.10 / §4.5.1 | Phase 22 (recheck) | Not used in Phase 24; note for Phase 25. |

**Deprecated/outdated:**
- The machine string "interrupts and timing unavailable" for profile 6: replace with "interrupts available; hardware timing unavailable."
- The "masked events deliver on unmask" policy: superseded by the ST-162-R1 mask-change clear.
- The "IST write to clear" idea: IST is read-only to the guest; the IMS write performs the clear.
- The circulating "AIACK/Bulletin #7 auto-clear" claim: false; AIACK is A-Bus-only and does not clear VBlank/HBlank/Timer 0 IST bits.

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | Tick 0 = VBlank-OUT at the end of line 262; line 0 first; T0C=1 at line 0 HBlank | §3, Pitfall 1 | TIM-03 table shifts by one; source mismatch. |
| A2 | TVSTAT HBlank window is `tick_in_line >= 768`; VBlank is `line >= 224` | §4 | TIM-02 sampled ticks mismatch; policy only. |
| A3 | IMS unimplemented bits 4–15 must equal the reset pattern `0xBFF0` (bit 14 fixed at 0) | §2, Pitfall 2 | Admission tests; a more permissive bit-14 rule is possible. |
| A4 | T0C/T1MD are guest longword registers in the same SCU window | §2, §6 | If a test-only setter is preferred, the guest window shrinks. |
| A5 | `vs_instance_interrupt_work_get` includes `ims`/`ist` and is added in Phase 24 | §6 | If deferred/minimal, the contract needs a white-box path. |
| A6 | `vs_scu_accept` is an internal function tested in Phase 24 via the seam; production acceptance is Phase 25 | §8 | The SCU-02 acceptance clause must close in Phase 25. |
| A7 | TVSTAT admits word reads only (2 bytes) | §4 | A long read faults; the contract uses word loads. |
| A8 | Four distinct `VS_GUEST_FAULT_SCU_*` values (width, address, write-protected, unimplemented) | §2 | Enum naming/values are additive; planner may merge. |
| A9 | The new contract is white-box (includes `core.c`/`scu.c`) | §7 | Public-only would need more query surface. |
| A10 | Reset SR `0xF0` applies after reset/direct load, not on a fresh unloaded instance | §5, §8 | Test/API wording; a fresh instance still reports SR 0. |

## Open Questions (RESOLVED)

> Dispositions recorded from the `24-CONTEXT.md` locked decisions. Recommendations retained for traceability.

1. **Tick-0/line-262/T0C alignment.** Recommendation: tick 0 = boundary after line 262; line 0 first; T0C=1 at line 0 HBlank. The planner must pin the literal table in the contract. If the owner insists phase 0 is "line 262 start," the T0C table must be re-derived and will contradict ST-210. **Resolution:** tick 0 is the VBlank-OUT edge / boundary after line 262 (CONTEXT "Tick 0 is the VBlank-OUT edge"); the contract pins T0C=0/1/2/224/225/263 at ticks 0, 768, 1792, 229120, 230144, 269056.
2. **TVSTAT HBlank window.** Recommendation: HBLANK=1 for `tick_in_line >= 768`; VBLANK=1 for lines 224–262; DISP=0 forces VBLANK=1. Only the event position is source-backed; the window width is policy. **Resolution:** DISP=0 forces VBLANK=1 (CONTEXT TVSTAT shadow decision); HBLANK=1 for `tick_in_line >= 768`, VBLANK=1 for `line >= 224`. Window width remains policy.
3. **Timer 0 register admission.** Recommendation: admit guest longword writes to T0C (`0x25FE0090`, 10-bit mask) and T1MD (`0x25FE0098`, bit 0 TENB), and a read of T1MD; T0C reads return 0 or fault. If the owner prefers the smallest guest surface, use a test-only internal setter instead. **Resolution:** the SCU window admits guest longword writes to T0C (10-bit) and T1MD, and longword reads of IST only — T0C/T1MD reads and any width/alignment violation are typed faults (CONTEXT longword-only admission).
4. **IMS unimplemented-bit rule.** Recommendation: require `(value & 0xFFF0) == 0xBFF0` (all unimplemented bits equal reset). Alternative: allow bit 14 to change (it never fires). Document the choice. **Resolution:** require `(value & 0x0000FFF0) == 0x0000BFF0` (bits 4..13 stay 1, bit 14 stays 0); a write clearing bit 4 (`0x0000BFEF`) or setting bit 14 is refused as VS_GUEST_FAULT_SCU_UNIMPLEMENTED with no partial commit (CONTEXT "preserve 0x0000BFFF reset; clearing an unimplemented bit is refused").
5. **Work-query fields and Phase 24 population.** Recommendation: add the full struct now; populate `raised[4]`, `last_line`, `last_tick_in_line`, `ims`, `ist`; leave `accepted[4]` and `sleep_ticks` zero until Phase 25/26. API-01 (Phase 27) verifies the final values. **Resolution:** full struct added in Phase 24; raised/last_line/last_tick_in_line/ims/ist populated now, accepted[4] and sleep_ticks stay 0 until Phase 25/26.
6. **Acceptance-clear split.** Recommendation: implement `vs_scu_accept` in Phase 24 and test "only the accepted bit clears; a simultaneously pending source remains pending" via the existing test seam; enable production acceptance only in Phase 25. **Resolution:** `vs_scu_accept` (clear-one-bit) is implemented in Phase 24 and tested via the existing `vs_sh2_enter_interrupt` seam; production CPU acceptance stays Phase 25.
7. **Fault-kind names/values.** Recommendation: append four values after `VS_GUEST_FAULT_AUDIO_UNSUPPORTED`: `VS_GUEST_FAULT_SCU_ACCESS_WIDTH`, `VS_GUEST_FAULT_SCU_UNADMITTED`, `VS_GUEST_FAULT_SCU_WRITE_PROTECTED`, `VS_GUEST_FAULT_SCU_UNIMPLEMENTED`. **Resolution:** exactly those four values appended after `VS_GUEST_FAULT_AUDIO_UNSUPPORTED`, no renumbering (CONTEXT additive-enum decision).
8. **White-box vs public contract.** Recommendation: white-box `tests/scu_raster_contract.c` following `sh2_noncontrol_contract.c`; it still calls the real public functions and avoids expanding the public surface just for tests. **Resolution:** white-box `tests/scu_raster_contract.c` (textual include of core.c/scu.c/scsp.c/sh2_decode.c/sh2.c), still calling the real public functions.
9. **Reset SR on a fresh instance.** Recommendation: set `0xF0` in `clear_execution_state` only; a fresh unloaded instance reports SR 0. If the owner wants a fresh instance to report `0xF0`, set it in `vs_instance_create` too. **Resolution:** set `0xF0` in `clear_execution_state` only (CONTEXT "profile-6 reset SR 0xF0"); a fresh unloaded instance reports SR 0.
10. **W6/W7 disposition.** Recommendation: delete/rename the stale W6 build file and add a dated W7 correction note to the archived summary; do not rewrite historical evidence silently. **Resolution:** delete/rename the stale `headless-evidence.json` and append a dated correction note to `23-02-SUMMARY.md` without rewriting the historical digest (CONTEXT "fold W6/W7"; W4 to Phase 27, WR-01 with its existing trigger).

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| C17 compiler | Core and tests | ✓ (documented) | AppleClang 21.0.0.21000101 | Existing toolchain; no new dependency. |
| CMake / CTest | Build and test registration | ✓ (documented) | 4.4.3 | — |
| Python 3 | `scripts/check.py`, qualification contract | ✓ (documented) | 3.14.4 | — |
| POSIX shell | `scripts/check.sh` | ✓ (Darwin) | — | — |
| SH-2 GNU toolchain | Not required in Phase 24 (no new fixture) | — | — | Existing kernels builder unchanged. |

**Missing dependencies with no fallback:** none identified for Phase 24.

**Missing dependencies with fallback:** none. The phase is headless and uses the existing toolchain.

## Validation Architecture

> `workflow.nyquist_validation` is `true` in `.planning/config.json`; this section is required.

### Test Framework
| Property | Value |
|----------|-------|
| Framework | CTest 4.4.3 + CMake; C17 contracts; Python 3.14.4 check scripts |
| Config file | `CMakeLists.txt`; `scripts/check.py`; `tests/qualification_evidence_contract.py` |
| Quick run command | `ctest --test-dir build/headless -R '^(scu_raster_contract\|profile6_contract\|sh2_noncontrol_contract)$' --output-on-failure --no-tests=error` |
| Full suite command | `./scripts/check.sh --headless` |
| Focused sanitizer | `./scripts/check.sh --headless --sanitize` |

### Phase Requirements -> Test Map
| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|--------------|
| TIM-01 | Public raster constants/policy/mask; wrong constant fails | unit (C contract) | `ctest --test-dir build/headless -R '^scu_raster_contract$' --output-on-failure --no-tests=error` | ❌ Wave 0 (`tests/scu_raster_contract.c`) |
| TIM-02 | 263 HBlank, 1 VBlank-IN line 224, 1 VBlank-OUT at the boundary, literal ticks; TVSTAT bits 3/2; DISP=0 VBLANK=1 | unit (C contract) | same | ❌ Wave 0 |
| TIM-03 | Timer 0 at T0C 0,1,2,224,225,263; 264/1023 never; TENB=0; counter clears at VBlank-OUT | unit (C contract) | same | ❌ Wave 0 |
| SCU-01 | IMS reset `0xBFFF`; IST reset 0 read-only; longword cache-through; typed faults/no partial commit; bit 14 never fires | unit (C contract) | same | ❌ Wave 0 |
| SCU-02 | Masked event stays set; IMS write writes IST (enabled clear/masked maintain); only accepted clears; simultaneous pending stays | unit (C contract) | same | ❌ Wave 0 |
| SCU-03 | HBlank before Timer 0; IMS write next tick | unit (C contract) | same | ❌ Wave 0 |
| Metadata | `interrupts_available=1`, `hardware_timing_qualified=0`, machine string | unit (C contract) | `ctest --test-dir build/headless -R '^profile6_contract$' --output-on-failure --no-tests=error` | ✅ `tests/profile6_contract.c` (edit) |
| Preservation | Profiles 1–5 digests unchanged; profile-6 exception words; installed capability | regression | `./scripts/check.sh --headless` | ✅ existing tests |

### Sampling Rate
- **Per task commit:** the targeted CTest command above.
- **Per wave merge:** `./scripts/check.sh --headless`.
- **Phase gate:** full headless suite green; focused headless sanitizer reported; profiles 1–5 digests byte-match; no bound raised.

### Wave 0 Gaps
- [ ] `tests/scu_raster_contract.c` — new white-box contract covering TIM-01/02/03 and SCU-01/02/03.
- [ ] `CMakeLists.txt` — add `src/scu.c` to the library; register `scu_raster_contract` with `TIMEOUT 10`.
- [ ] `scripts/check.py` — add `scu_raster_contract` to `REQUIRED`/`HEADLESS`; add `src/scu.c`, `src/scu.h` to `files`.
- [ ] `tests/qualification_evidence_contract.py:853` — `len(HEADLESS)` 43 -> 44; add the new name to the subset at `:855`.
- [ ] `README.md:23`, `docs/qualification.md:1623/1625` — prose counts 43 -> 44.
- [ ] Seven textual-`core.c` tests — `#include "../src/scu.c"`.
- [ ] `tests/profile6_contract.c` — machine string, `interrupts_available=1`, `loaded.sr == 0xF0`.
- [ ] `tests/sh2_noncontrol_contract.c` — `interrupts_available=1`; reset SR `0xF0`; include `scu.c`.
- [ ] `tests/installed/consumer.c` — `g.interrupts_available` assertion.
- [ ] `docs/api-contract.md` — profile-6 section, CPU defaults, raster/SCU window, public queries.
- [ ] `docs/qualification.md` — W5 correction, Phase 24 delta, cost row; W6/W7 notes.
- [ ] No framework install needed; no new fixture builder.

### What Remains Unobservable Headlessly
- Whether HBlank/VBlank/Timer 0 occur at these ticks on hardware.
- IST clear/drop on acceptance (Phase 25 model policy; the Phase 24 contract can only test the internal clear path).
- Masked-event delivery on hardware (the model uses the ST-162-R1 clear).
- TVSTAT latch/read timing and bits other than 3/2/1/0.
- IMS write buffering and mid-frame T0C/TENB effects.
- Simultaneous-source priority beyond the chosen level/order.
- Interrupt latency, wake latency, native/AppKit, audio cadence and retail software.

## Security Domain

> `security_enforcement` is `true` and `security_asvs_level` is `1` in `.planning/config.json`; this section is required.

### Applicable ASVS Categories
| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | no | No authentication surface. |
| V3 Session Management | no | No sessions. |
| V4 Access Control | no | No principals or roles. |
| V5 Input Validation | yes | Null out-pointer checks; exact address/width/alignment checks; bounded `window_valid`; validate-before-commit; typed faults; output unchanged on refusal. |
| V6 Cryptography | no | No cryptography. |

### Known Threat Patterns for this Stack
| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Out-of-bounds SCU/TVSTAT access | Tampering | Exact address/width checks; bounded register array; no guest-derived host pointer beyond the bounded window. |
| Address/size integer overflow | Tampering | 64-bit `window_valid` (`size <= capacity - offset`); no signed arithmetic. |
| Partial commit on a refused write | Tampering | Validate width/address/value first; stage IMS; apply atomically at the next tick. |
| Uninitialized/leaked device state | Information Disclosure | `vs_scu_reset` zeroes state; IMS reset `0xBFFF`; reads return only modeled bits. |
| Public query null/aliasing | Tampering / DoS | Null checks before profile admission; small copied output; no overlapping output. |
| Guest-controlled fault address | Information Disclosure | Record the guest address as data; never dereference it. |

**Security audit step:** ASVS L1 review of `vs_raster_profile_get`, `vs_instance_interrupt_work_get`, the SCU width/address admission, the IMS/IST no-partial-commit path and the TVSTAT read. No open high finding expected; the review is a phase gate, not an automated test.

## Sources

### Primary (HIGH confidence)
- Sega SCU User's Manual ST-097-R5: §2.2 Table 2.1 p.27 (vectors/levels); §3.5 Fig. 3.21 p.57 (IMS); Fig. 3.22/Table 3.8 p.58-59 (IST); §3.4 p.55-56 (Timer 0). `https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf`
- Sega SCU Final Specifications: Precautions ST-210: No.05 (cache-through), No.07 (IST writes prohibited), No.30 (NTSC 263/224 T0C table). `https://www.segaretro.org/images/9/94/ST-210-110194.pdf`
- VDP2 Manual ST-058-R2 p.21-22 (TVSTAT). `https://antime.kapsi.fi/sega/files/ST-058-R2-060194.pdf`
- Technical Bulletin #13 (VBLANK/DISP gating). `https://antime.kapsi.fi/sega/files/Sattechs.pdf`
- System Library User's Guide ST-162-R1 §2.1-2.2 p.9 (mask-change IST clear). `https://antime.kapsi.fi/sega/files/ST-162-R1-092994.pdf`
- SH7604 Hardware Manual §4.1.2 p.69 (reset SR mask 15), §4.4/§4.5.1/Table 4.10 (Phase 25). `https://antime.kapsi.fi/sega/files/sh7604.pdf`

### Secondary (MEDIUM confidence)
- English HTML transcription of the SCU manual, §3.5 IMS/IST: `https://www.infochunk.com/saturn/segahtml_en/hard/scu_/hon/p03_05.htm`; mirror `https://docs.exodusemulator.com/Archives/SSDDV25/segahtml/hard/scu_/hon/p03_05.htm`. Both agree on the bit table, reset `0000BFFFH`, 0=enabled/1=masked, IST read-only.
- English HTML transcription, §2.2 interrupt factors: `https://www.infochunk.com/saturn/segahtml_en/hard/scu_/hon/p02_20.htm` (vectors `0x40`–`0x43`, levels F/C).
- `.planning/research/v1.5-scope/SOURCE-RECHECK.md` (PDF re-read; fact table and corrections).
- `.planning/research/v1.5-scope/INTERRUPT-INTEGRATION.md`, `VERIFICATION-DESIGN.md`, `ADVERSARIAL.md`, `SUMMARY.md` (repo integration and verification design).

### Repo (HIGH for presence)
- `src/core.c:109-112` (`is_sh2_profile`), `:423-474` (`clear_execution_state`), `:879-883` (`window_valid`), `:943-947` (`vdp2_register_readable`), `:1245-1271` (`data_pointer`), `:1372-1406` (`write_guest_data`), `:1634-1648` (eligibility), `:1669-1768` (tick loop).
- `src/sh2.c:439-458` (`vs_sh2_enter_interrupt`); `src/sh2.h:37-42` (SR constants).
- `include/virtuasaturn/core.h:111-130` (fault enum), `:154-163` (profile enum), `:182-197` (`vs_graphics_profile_info`).
- `tests/profile6_contract.c:38-49` (machine string/availability); `tests/sh2_noncontrol_contract.c:1810-1825` (reset helper), `:1847-1872` (poststate calls), `:3101-3103` (availability); `tests/installed/consumer.c:384-385` (capability).
- `scripts/check.py:47-59` (`HEADLESS`), `:429-446` (`files`); `tests/qualification_evidence_contract.py:853` (`len(HEADLESS)==43`); `CMakeLists.txt:29` (library), `:691-694` (`profile6_contract`).
- `docs/api-contract.md:796-806` (profile-6 metadata), `:909-915` (CPU defaults); `docs/qualification.md:70-79` (host/versions), `:1623-1626` (W5), `:1675` (historical 43/43); `README.md:23`.

### Tertiary (LOW confidence)
- WebSearch summary of the SCU IMS/Timer 0 facts (cross-check only; its "only bit 14 is 1" sentence was self-contradictory and was corrected against the two HTML mirrors). No emulator source was used as an oracle.

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — existing C17/CMake/CTest, no packages.
- Architecture: HIGH — repo observations of the tick loop, bus, reset and tests.
- Source facts: HIGH — manual pages plus two independent HTML mirrors and the v1.5 PDF recheck.
- Pitfalls: MEDIUM-HIGH — the tick-0/T0C alignment and the IMS admission rule are inferences/policy choices; the source table itself is HIGH.

**Research date:** 2026-12-08
**Valid until:** 30 days for the stable source facts (manual-derived); recheck the repo placement if `src/core.c`, `src/sh2.c`, `CMakeLists.txt` or the test count changes before Phase 25.
