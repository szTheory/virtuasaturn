# v1.5 scope: interrupt integration for profile 6

**Researched:** 2026-12-08 | **Question:** if the next milestone is interrupts, what must change and what breaks?
**Labels:** [S] source fact | [O] repo observation | [I] inference/recommendation | [U] unknown. Read-only; nothing built, run or committed.

## Verdict

[I] Interrupts are feasible in profile 6 with a new `src/scu.c`, one new delivery primitive, additive queries, and deliberate edits to four test files. [I] The milestone should claim only "source-ordered interrupt model on synthetic time", never durations, latency or hardware timing. [I] The strongest case against is credible (see last section): this is foundation work with no visible output, and the tile background plane is already rated higher value and lower risk.

## 1. Inventory: what already exists

| Machinery | Where | State |
|---|---|---|
| Interrupt entry primitive | `vs_sh2_enter_interrupt` `src/sh2.c:439-458`; `sh2_enter_exception` `:416-437` | [O] Pushes SR then PC through `vs_core_exception_frame`, fetches `VBR + 4*n`, sets SR I=level, clears delay/inhibit. Refuses when `waiting_for_interrupt != 0` (`:446`). |
| Eligibility gate | `vs_core_interrupt_request_eligible` `src/core.c:1634-1648` | [O] Profile 6, master CPU, image loaded, no sticky fault, level 1..15, `interrupt_inhibit_next == 0`, level > SR I3-I0. Does not check waiting. |
| Inhibit flag | `vs_cpu.interrupt_inhibit_next` `src/sh2.h:33`; set by `sh2_latch_delayed_branch` `src/sh2.c:401-408`; form list `:366-399`; end of step `:1277-1278` | [O] Protects the delay slot and the instruction after LDC/STC/LDS/STS and BT/S, BF/S. |
| Exception frame | `vs_core_exception_frame` `src/core.c:1553-1618` | [O] Profile-6 only; preflights SR write, PC write and vector read; commits SR then PC; failure changes no memory. |
| SR/VBR | fields/constants `src/sh2.h:26-42`; LDC/STC `src/sh2.c:565-579`, `:1086-1112`; RTE `:1030-1047` | [O] SR writable mask `0x3f3` includes I3-I0; VBR is a full register; RTE reads PC then SR and latches a delay slot. |
| SLEEP | `waiting_for_interrupt` `src/sh2.h:34`; set `src/sh2.c:1260-1262`; skipped `src/core.c:1723`; `terminal_waiting` `src/core.c:1650-1667` | [O] SLEEP advances PC and enters a sticky wait; the tick loop skips a waiting CPU; terminality is a pure level/mask test. |
| Profile gating | `vs_core_rules` `src/core.c:1490-1496`; `is_sh2_profile` `:109-112`; machine string `:555-558`; `interrupts_available` `include/virtuasaturn/core.h:190` | [O] Profile 6 is the only `VS_SH2_RULES_PROFILE6`; its public capability is currently 0 and its machine string says interrupts/timing unavailable. |
| Tick loop | `vs_instance_advance` `src/core.c:1669-1768` | [O] One CPU step per tick (`:1722-1733`), graphics step (`:1734`), tick increment (`:1736`), terminal check (`:1748`); preflight reserves one instruction attempt per tick. |
| Public CPU state | `vs_cpu_state` `include/virtuasaturn/core.h:77-88`; `vs_instance_get_cpu_state` `src/core.c:793-815` | [O] Copies R0-R15, PC, PR, SR, GBR, VBR, MACH, MACL, delay state; waiting/inhibit are deliberately private. |
| Existing test seam | `tests/sh2_noncontrol_contract.c:3051-3217`; `tests/profile6_contract.c:340-428`; `tests/profile6_runner_contract.py` | [O] Entry, refusals, SR/mask matrix, saved frame and waiting refusal are already pinned; the 43-test gate includes these. |

## 2. Gap list for a raster + four SCU sources + acceptance + wake

| Gap | Integration point | Smallest correct change |
|---|---|---|
| Free-running synthetic raster (263 lines, 224 effective, 1024 ticks/line, HBlank at 768, VBlank-IN line 224, VBlank-OUT line 262, frame 269,312) | `vs_instance_advance` tick loop before the CPU slot | [I] New `src/scu.c` `vs_scu_tick(instance)` called once per tick; phase is a pure function of `diagnostic_ticks` since load/reset. |
| SCU IMS/IST window at `0x25FE00A0/A4` | `data_pointer` `src/core.c:1245-1271`; `prepare_passive_guest_write` `:1304-1353`; `write_guest_data` `:1372-1406` | [I] Profile-6-only cache-through window in `src/scu.c`: IMS writable, IST read-only, IST write refused atomically; width/alignment policy chosen at phase research. |
| Timer 0: T0C `0x25FE0090`, TENB `0x25FE0098` | same window + `vs_scu_tick` | [I] 16-bit counter cleared at VBlank-OUT, incremented on HBlank-IN, compare T0C; TENB gate; implement the sourced position table (0, 1, 2, 224, 225, 263; 264+ never). |
| Vector/level/priority | `src/scu.c` selection; `vs_sh2_enter_interrupt` `src/sh2.c:439` | [I] Static table VBlank-IN 0x40/15, VBlank-OUT 0x41/14, HBlank-IN 0x42/13, Timer 0 0x43/12; highest level wins; fixed tie order (HBlank before Timer 0). |
| Acceptance point | `src/core.c:1722-1733` | [I] Before `vs_sh2_step`, if a pending source is eligible, deliver it; the entry consumes the tick and zero instructions, so do not dispatch that tick. |
| SLEEP wake | `vs_sh2_enter_interrupt` waiting refusal `src/sh2.c:446`; skip `src/core.c:1723`; `terminal_waiting` `src/core.c:1650-1667` | [I] Keep `vs_sh2_enter_interrupt` unchanged; add `vs_sh2_deliver_interrupt(..., wake=1)` that skips the waiting refusal, clears `waiting_for_interrupt` only on success, and is called by the tick loop before the skip. |
| Terminal-sleep rule | `terminal_waiting` call sites `src/core.c:1699`, `:1748` | [I] Keep the function and its `injected_level` test seam unchanged; pass `vs_scu_wakeable_level(instance, &cpus[0])` instead of 0. Return 0 for profiles 1-5. |
| IST clear on acceptance | `src/scu.c` + delivery | [I] Clear the taken IST bit after successful entry. This is the central inferred rule; without it handlers re-enter forever. |
| Reset/boot state | `clear_execution_state` `src/core.c:423-474`; `vs_instance_create` `:510-534` | [I] Reset SCU state (IMS 0xBFFF, IST 0, T0 0, TENB 0). Decide SR reset: set profile-6 SR I=15 (`0xF0`) as the v1.4 proposal recommends, or keep SR 0 and mask all IMS bits as a provisional policy. The first is source-faithful and preserves sleep tests; it edits one reset assertion. |
| TVSTAT `0x004` | `vdp2_register_readable` `src/core.c:943-947`; `vdp2_access_pointer` `:949-974` | [I] Profile-6-only read of VBLANK bit 3, HBLANK bit 2, ODD bit 1, PAL bit 0; update a shadow word each tick so reads stay side-effect-free. |
| Public query | `include/virtuasaturn/core.h` | [I] Add `vs_raster_profile_get` (constants, synthetic policy, not-modelled mask) and `vs_instance_interrupt_work_get` (raised/accepted per source, sleep ticks, line/phase). Flip `interrupts_available` to 1 for profile 6; keep `hardware_timing_qualified` 0. |
| Tick/instruction accounting | `src/core.c:1725-1727`, `:1754-1755` | [I] Entry ticks increment `diagnostic_ticks` but not `instructions`/`consumed_instructions`; preflight already reserves one attempt per tick, so the reserve remains safe. |
| 200,000-tick caps | `src/sh2_run.c:39`; `scripts/build_sh2_kernels.py:287` | [O] The developer runner and proof harness cap total ticks at 200,000, below the proposed 269,312-tick frame; a VBlank guest must either raise these caps or use a shorter phase/constant. The public 4,096-per-call cap is not the issue; a C test can loop 66 calls. |

## 3. Code placement and public surface

- [I] New `src/scu.c` + internal `src/scu.h`: raster timeline, IMS/IST/T0 state, vector/level table, selection and wakeable-level query. This mirrors `src/scsp.c` (profile 5) and keeps `core.c` from growing.
- [I] `core.c` owns the instance field (`vs_scu scu`), reset/clear, the SCU/TVSTAT bus windows, the once-per-tick `vs_scu_tick` call, the `terminal_waiting` call-site argument, and thin public-query wrappers.
- [I] `sh2.c` owns the CPU entry primitive only: add the wake-capable internal variant; do not move raster/SCU state into the CPU.
- [I] The host still owns clocks: no wall clock, callbacks or threads; all state is in the instance; the same tick schedule yields the same result. Profile 6 remains headless; the AppKit host (profiles 4/5) is untouched.
- [I] Additive public surface: new structs/functions only; existing structs keep their layout. The two non-additive semantic changes are the `interrupts_available` value and the profile machine string, both deliberate capability claims. Do not add fields to the runner JSON: `tests/profile6_runner_contract.py:41-43,56-58` asserts exact key sets.

## 4. Breakage risk and preservation

| Risk | What breaks | Preservation |
|---|---|---|
| [O] `tests/profile6_contract.c:39-41` pins the machine string "interrupts and timing unavailable"; `:49` pins `interrupts_available == 0` | Profile 6 metadata test fails | Update both assertions; keep `hardware_timing_qualified == 0` and the profile id/name. |
| [O] `tests/sh2_noncontrol_contract.c:3101-3103` pins `interrupts_available == 0`; `:3180-3185` pins "waiting CPU cannot accept"; `:3298-3301` calls `terminal_waiting` directly; `:1853-1857` pins reset SR 0 | This gate test fails if the seam or reset SR changes | Keep `vs_sh2_enter_interrupt` and `terminal_waiting` signatures/semantics unchanged; add the production primitive and pass the wakeable level at call sites; update only the availability and SR-reset literals. |
| [O] `tests/installed/consumer.c:384-385` pins `!interrupts_available`; `:416-427` expects a sleep stop at 5 ticks | Installed profile-6 route fails | Update the capability assertion; keep sleep terminal by SR reset 0xF0 or masked IMS. The copied payload changes by a few bytes, well inside cap. |
| [O] `tests/profile6_runner_contract.py:112-116` expects a 10-tick sleeper to stop after 2 ticks; `tests/profile6_contract.c:126` expects a 4096-tick advance to stop waiting | These fail if a future unmasked source above the mask is treated as wakeable while SR reset stays 0 | Set profile-6 SR reset to 0xF0 (mask 15) or mask all IMS bits; then no source is above the mask and sleep remains terminal until a guest unmasks. |
| [O] `tests/fixtures/profile6-exception/expected.json` pins final SR 0xF0, saved SR 0xF0, final PC `0x0600403e` | Fixture/proof fails if the guest's explicit SR/VBR or sleep terminality changes | The guest sets SR 0xF0 itself; do not edit `program.s`; keep the fixture and its `guest_source_sha256` unchanged. |
| [O] `tests/qualification_evidence_contract.py:853` asserts `len(HEADLESS) == 43`; `scripts/check.py:21-59` holds literal `REQUIRED`/`HEADLESS`/`NATIVE` sets | Adding any CTest fails the selection invariant | If adding tests, update CMake, both literals and the 43 literal deliberately; if the owner insists on exactly 43, fold assertions into `profile6_contract` or `sh2_noncontrol_contract` instead. |
| [O] `tests/qualification_evidence_contract.py:625-626` asserts `scripts/build_sh2_tracer.py <= 55,000` (not 65,536; 51,459 now, 3,541 free) | Adding interrupt fixture logic to that builder risks the assertion | Put a new interrupt fixture in `scripts/build_sh2_kernels.py` (132,947 B, no such cap) or a new script. |
| [O] Profiles 1-5 tests (`graphics_profile_contract`, `profile_contract`, `execution_overflow`, `audio_*`, `media_contract`, `persistence_contract`, `smpc_contract`, kernel/oracle tests) | Must not change | Gate every new field/behavior on `is_sh2_profile`; keep `vs_core_rules`, eligibility, reset SR 0 and terminal behavior for profiles 1-5; keep existing public struct layouts. |

[I] The 43-test gate is preserved by keeping all 43 existing tests passing, not necessarily by keeping the count at 43. Two gate files need small literal edits; adding focused tests raises the count and requires the pinned literal update.

## 5. Budget impact

| Budget | Current | Interrupt impact |
|---|---|---|
| [O] Headless gate | 43/43 in 6.039 s wall; 300 s headless bound | [I] Ample. A 269k-tick guest is milliseconds at measured ~100M instr/s; a few new tests stay far below 300 s. |
| [O] Canonical | 58 s deadline; Phase 20 projected 50.957 s sanitized | [I] The tighter bound. Keep new tests under ~1 s sanitized or headless-only where possible; the canonical aggregate is already not claimed after Phase 23. |
| [O] Copied installed payload | 219,609 of 262,144 B (42,535 free; 65,536/file; 20 inputs) | [I] New `src/scu.c` and public header declarations are not in `COPY_MANIFEST` (`tests/installed_consumer.py:28-45`), so the payload is unchanged; editing `consumer.c` adds only a few bytes. Do not add a new copied fixture. |
| [O] Tracer builder | 51,459 of 65,536 B; test asserts <= 55,000 B (3,541 free) | [I] Do not extend `scripts/build_sh2_tracer.py`; use the kernels builder or a new script. |
| [O] Test count | 43 headless | [I] 43 + N; update `scripts/check.py`, `tests/qualification_evidence_contract.py:853`, CMake and the qualification record. |

## 6. Strongest case against doing interrupts next

[I] The owner sees essentially the same game. Profile 6 has no audio, no retail IPL/firmware/disc boot, and no native authority; the only beneficiary is a project-authored guest that sleeps and samples a pad. [I] The rule that makes handlers terminate (clear IST on acceptance) is an inference no allowed source confirms; a wrong choice produces infinite re-entry or lost events, and a same-team oracle cannot falsify it. [I] The raster constants (1024 ticks/line, 263 lines, 269,312 ticks/frame) are invented policy, so any timing-sensitive software remains wrong; the milestone cannot claim the thing interrupts are for. [O] The change touches the most pinned path (tick loop, terminal sleep, reset SR, eligibility) and forces edits to the 43-test gate and installed consumer, risking the frozen v1.4 qualification. [O] Headroom is thin: 42.5 KB copied payload, 3.5 KB effective builder headroom, and a canonical sanitizer projection near 51 of 58 s. [O] The rolling priorities already record a higher-value, lower-risk candidate: the tile background plane (value 4, risk 2) "may move ahead of interrupts" (`.planning/wiki/rolling-priorities.md:9`). [I] Counter: audio, boot and any real software need interrupts, the instruction oracle is now strong, and the seam already exists; but this milestone buys foundation, not visible progress.

[I] **Route recommendation:** if the owner values foundation, proceed with the bounded plan above (new `src/scu.c`, wake-capable delivery primitive, additive queries, synthetic-time claim only). If the owner values visible progress, put the tile background plane first and keep interrupts as the next foundation milestone. Either way, do not add cycle/state timing, audio, SMPC/PAD interrupts, or a native host route to this milestone.

## Open unknowns

[U] The exact SCU register widths/alignment and the IST-clear-on-acceptance rule need phase research. [U] Whether the owner accepts the 200,000-tick runner/proof cap raise or prefers a shorter test raster. [U] Whether the canonical 58 s bound can absorb new sanitized tests without a measured run.
