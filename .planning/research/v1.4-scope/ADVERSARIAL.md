# v1.4 adversarial review of SUMMARY.md

2026-12-01. Nothing built or tested; only `ctest -N` / `--show-only` listing on the existing `build/audio-headless` tree. Report claims about outside tests, manuals and timings were not re-verified. Labels: [S] source fact, [O] repo observation, [I] inference, [U] unknown.

**Held up:** [O] 23 admitted forms (`src/core.c:1494-1594`); 97 + 22 = 119 missing-form arithmetic; builder 63,003 B; native allowances spent (v1.3 audit:127). [O] The DEBT command lists 32 tests, none installed or AppKit, none requiring a fixture; AppKit targets are guarded (`CMakeLists.txt:69,533`).

## Findings, most severe first

### 1. The route's conditions are dropped (critical)
- [O] The CPU report says alone it has low value; CPU first only if interrupts follow, else graphics (CPU-FIDELITY:9,94). PRODUCT says its pick beats indexed colour only with the test corpus, and without it should lose (PRODUCT-ROUTES:10,70).
- [O] SUMMARY:12 keeps one condition; decisions 1 and 2 are independent. The owner can approve SH-2, refuse tests and commit to no interrupts. The draft's own table has tile 4 value / risk 2 against 2 / 3, equal verifiability.
- [O] The rolled-forward v1.4 ended in an interrupt-driven game (rolling-priorities:8); this cut removes the visible part.
- **Change:** couple the decisions. Recommend SH-2 only if interrupts are committed as v1.5 AND an outside oracle has passed a spike before milestone start; otherwise recommend the tile slice.

### 2. The outside-evidence plan does not work as phased (critical)
- [O] The spike sits in Phase 20, after commitment and before implementation. PRODUCT put admission first and held the corpus out: implement from the manual, record first-run failures (PRODUCT-ROUTES:59,65). The draft drops that rule.
- [O] Runner and CPU-state query are on the cut line (SUMMARY:32), yet running and reporting the tests depends on a harness. The success marker at 0xABCD0000 needs a report port (new diagnostic behavior) or a rewrite of third-party source (PRODUCT-ROUTES:33,59); neither appears.
- [O]/[U] Expected at best 14 of 16: the data-transfer file runs a non-SH-2 instruction before its only success marker, the shift file tests non-SH-2 shifts (PRODUCT-ROUTES:36). The CPU researcher's default for third-party test binaries was "no" (CPU-FIDELITY:98), undisclosed.
- **Change:** spike (with permission) before start; restore the held-out rule; make harness, runner and query required; decide the report port; state expected coverage and the permitted claim.

### 3. Deferring interrupts creates unpriced rework (high)
- [I] Profiles keep their behavior once shipped, so v1.5 wake and acceptance need profile 7: another preservation table, consumer route and budget share. The draft's own stop trigger is budgets not absorbing a sixth.
- [O] The reports conflict on profile 6: a superset of 5 with audio (CPU-FIDELITY:63) versus no audio, because its 512-tick cadence does not fit the proposed raster (INTERRUPTS-TIMING:38). The draft does not choose.
- [O] The seam omits the pending-source input to `terminal_waiting` (CPU-FIDELITY:44; `src/core.c:1618`), exception tick cost, load-time SR/VBR (load sets only PC and R15, `src/core.c:877-878`) and the not-taken BT/S, BF/S rule. [I] With these fixed now, no decoder redesign is expected.
- **Change:** decide either "profile 6 stays provisional until v1.5 closes" or "profile 7 accepted"; choose the base profile; make the four items requirements.

### 4. The user and developer outcome is overstated (high)
- [O] The host admits only profiles 3-5 (`src/host/macos/appkit_host.m` init; `main.m:19-23`) and no host work is planned: nothing new can be seen or played in the app.
- [I] A developer gains: more SH-2 assembly running in a 64 KiB direct-load image through the C API, and a runner only if not cut. No C compiler; pinned assembler lives in an ignored build tree (`CMakeLists.txt:143`); no license, so no outside adopter (PRODUCT-ROUTES:16). Real programs still stop at interrupts, peripherals and unmapped windows.
- [O] "Most outside code stops early" is tagged [O]; no outside code was run, and PRODUCT tags it [I] (line 14). "Complete SH-2 CPU" excludes address errors, interrupts, cache and on-chip units.
- **Change:** rename to "SH-2 instruction set (profile 6)"; relabel; add a plain "after v1.4 you can / cannot" list.

### 5. Two credible options were never compared (high)
- [I] Compiled-code differential: build sh-elf GCC locally from pinned GNU source, as binutils already is; run the same C kernels on the host and on the core and compare. An outside code generator, no disputed corpus, and developers get C guests. Limits: only emitted forms, own kernels, byte-order care; build cost and tool admission [U].
- [I] Thin interrupt slice: only the instructions interrupts need (INTERRUPTS-TIMING:57-59), VBlank, SLEEP wake, visible paced game; MAC/divide later. The draft rejects only "all 142 forms plus interrupts".
- **Change:** add both rows with ratings or rejection reasons; spike the compiler before choosing.

### 6. The headless gate is clean today but not fail-closed (high)
- [O] Config still names `./scripts/check.sh` (`.planning/config.json:57`); README tells readers to run it; `build/native`, `build/sanitize`, `build/background-preflight` are AppKit ON. Changing config binds only the GSD gates, not an agent following README or running bare `ctest`.
- [I] The command is a denylist: a new test with an unmatched name that runs the default installed route would launch native code automatically. The gate also never runs sanitizers, so CPU undefined behavior passes it even after the Phase 19 fix.
- [I] New `--headless` / `--no-native` code is developed by executing the scripts whose native suppression is unproven (cf. the Phase 12 incident).
- **Change:** commit the config edit at milestone start; first plan makes `check.py` refuse native without `--native` and enforces an allowlist, reviewed before first run; ban bare check.sh and AppKit-ON ctest in plans; schedule headless sanitizer runs explicitly.

### 7. The native request is not self-contained (high)
- [O] Decision 3 omits no speaker output, no focus change, the contingency precondition (diagnosis, headless reproduction, fix, pass), expiry and "renews nothing"; these sit only in DEBT section 6. Each counted run starts several native processes; that is unstated.
- [O] A past scope answer was delegated and needed a later determination (AUTONOMY:196-204). [I] With no host change, these runs mostly requalify old behavior.
- **Change:** ask at Phase 23 on frozen sources, with full terms; default one pair, contingency asked separately; delegated or unclear answer means headless-only.

### 8. Owner decisions are incomplete and some can widen authority (high)
- [I] Decision 2 asks to proceed "despite" a licence conflict. An owner yes accepts risk but may not be the documented permission AUTONOMY:294-295 requires. Add: who fetches, no copying into the core, no modified copies unless named, what results or digests may be committed, expiry; delegated answer = no.
- [O] DEBT listed `--native` for canonical and the headless installed route plus AGENTS.md rewording as owner decisions (DEBT-VERIFICATION:81-85). The draft made them defaults. Rewording a safety boundary belongs to the owner.
- [O] Missing: approval of scope and roadmap (protocol step 11), v1.5 commitment, profile base, report port, public API addition, model policy for hardware unknowns (CPU-FIDELITY:98).
- **Change:** list these; state that a route answer alone does not start the milestone.

### 9. Phase boundaries and size are weak (medium)
- [O] Phase 19 holds seven items; DEBT sized a floor of about three plans and warned the installed route could exceed it (DEBT-VERIFICATION:7,79). Phase 22 joins MAC, divide, RMW, five delayed branches and all exceptions: the hardest semantics in one phase. Phase 23 holds guest, tests, runner, query, consumer and native.
- [O] Missing: builder split (2,533 B left) and load preflight. [I] A new consumer run threatens the 36 s trigger; 19-27 plans looks low once the floor is added to the CPU report's 16-24.
- **Change:** limit 19 to safety items; MAC/divide/RMW with integer work; branches and exceptions alone; budget go/no-go measurement after Phase 20.

### 10. VDP2 item: wrong citation, unresolved inheritance (medium)
- [O] The tuple is at `src/core.c:363-364`, not 370-371; `tests/vdp2_frame_contract.c:33-34` pins it. [U] No scan seen. [I] A profile-6 superset would ship the disputed tuple.
- **Change:** fix the citation; mark the claim disputed now; decide whether profile 6 also admits a compliant tuple.

## Verdict: AMEND (do not approve as written)
CPU work is a defensible next step, but not on this evidence. Before the owner chooses: run the oracle spikes (findings 2, 5), settle profile and interrupt commitment (3), make the headless floor fail-closed (6), and rewrite the decisions (7, 8). If the owner will not commit interrupts next, or no outside oracle survives, or visible progress matters now, replace the pick with the tile slice.
