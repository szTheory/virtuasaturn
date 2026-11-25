# Phase 17: Original audible guest and headless proof - Research

**Researched:** 2026-11-25
**Domain:** SH-2 guest cues through the Phase 16 SCSP slot engine; headless C consumer, WAV/digest, oracle and admission provenance
**Confidence:** HIGH for measurements (all run against unmodified `src/` at HEAD 235d982 in the session scratchpad, nothing committed); MEDIUM for plan-level choices. Tags: [O] observed this session, [I] inference, [U] unknown, [VERIFIED: file:lines] read this session with the quoted value, [ASSUMED] needs confirmation. No web research (SCSP facts are settled in the record); no external package is installed.

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions
- A new fixture tests/fixtures/audio-four-cell-game/ is forked from the v1.2 guest with every audio hunk between AUDIO BEGIN/END markers; admission requires that the guest with those markers stripped equals the v1.2 program.s digest, so the v1.2 fixture and its profile-4 pins are untouched.
- Admission lives in a new module scripts/sh2_audio_game_admission.py reached through the existing audio_admission() hook; the builder edit is limited to a registry entry and a prefix dispatch, net zero bytes against 63,088 (fallback: a driver that patches FIXTURE_SPECS).
- Preservation: the unmodified v1.2 image runs on profile 4 and profile 5 under the same schedule; semantic words, frames and work totals must match and every profile-5 audio frame is a counted zero (this doubles as the silent-guest control).
- Three loop-off slots (8, 9, 10): collect (PCM16, 96 samples), win (PCM16 arpeggio, 192 samples, left-attenuated), replay (PCM8 at OCT=1, TL 0x10); waveform tables are script-generated integer formulas uploaded once at boot (about 1.9k ticks); cue registers are never rewritten after boot, respecting latch-at-KYONEX.
- Collect fires on token 1 or 2, win replaces collect on token 3, replay fires on every Start edge; each trigger issues a key-off KYONEX then a key-on KYONEX because an ENDED slot with KYONB=1 ignores KYONEX; a new cue record at 0x06020420 leaves the v1.2 semantic words unchanged.
- Literal schedule (start 1,048,576, step 262,144, about 20 named checkpoints, one preempt pair); vectors are onset-relative: zeros, then the exact literal cue frames from the first nonzero frame, then zeros; the onset must fall within a bounded latency and is pinned as an observation; the stdlib-only oracle has no guest-timing model, is cross-checked against the slot-case oracle, and its --self-check is wired into a CTest (closing the Phase 16 IN-04 gap).
- The headless consumer is a test-only public-API C program plus a Python runner that recomputes WAV and digest independently; it does not extend src/headless.c; WAV is S16LE stereo with header rate 44100 labeled a playback convention (ICMT chunk and JSON), not hardware timing; controls and exact failure codes: audio_vector_mismatch, wav_truncated, fifo_full (advance call 33, consumed ticks 131,072, pending 256) and silent_guest.
- Partition invariance: fresh regular (4096) and irregular (1/17/997/4096/211) runs each drain after every advance, compared by per-checkpoint audio, video and semantic digests; lifecycle covers reset during a cue, reset after the slot has ENDED (stale-state hazard) and load without reset.
- Diagnostic cues absent and no fixture recognition: static table and slot disjointness, slots 0/1 registers stay zero during play, a patched-table run, and the same cue configs played from a different guest (slot-case script); a src/ lint is labeled as lint, not proof.
- [Wiring] one new CTest original_audio_game_contract (plus fixture target and oracle self-check CTest), TIMEOUT 20, check.py REQUIRED and identity edits only in the last plan, no bound raised. [Budget] estimate about 29M ticks, +3.5 s under sanitizer (34.42 s now vs 45 s ceiling); measure and record; consolidate duplicate runs if the ceiling is approached. [Scope] Deferred to Phase 18: installed consumer, AppKit host, headless.c flag, TL bits 0-3 widening. [Research] unknowns to measure: cue onset latency vs the 262,144 step, hook-site register liveness, sanitizer cost per Mtick, net builder bytes, scsp_kyonex handling of a +00 rewrite.

### Claude's Discretion
- Exact file names, cue sample values within the stated formulas, JSON field names, slot register values within the admitted subset.

### Deferred Ideas (OUT OF SCOPE)
- Installed/relocated consumer and AppKit playback (Phase 18); TL bits 0-3 weights; looped music cues; live register decode.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| AUD-09 | Guest-owned collect/win/replay cues, literal named-checkpoint vectors, diagnostic cues absent, no fixture recognition | Cue words + formulas validated against the core (Cues); hooks and liveness (Guest); oracle and vector design; recognition controls (Validation) |
| AUD-10 | Equal logical schedules give equal audio/video/semantic results under regular and irregular partitions; reset/reload leaves no stale sound | Partition equality [O], preservation vs v1.2 [O], lifecycle prototype [O] with a stated sensitivity limit (Pitfall 6) |
| AUD-11 | Headless runner/consumer writes WAV and digest; wrong-sample, truncation, FIFO-full and silent-guest controls fail | Consumer/runner design, failure-code ownership, fifo arithmetic [O], silent guest [O] |

## Contradiction with CONTEXT (needs the orchestrator's decision before planning)
**C1 - the "one preempt pair" cannot occur in this guest.** [O] After any state-changing trigger the guest redraws and does not poll input again for 146,267 ticks (about 286 frames; cue at tick 1,574,962, next sample counter increment at 1,721,229). Cue lengths are 96/192/64 frames (49,152/98,304/32,768 ticks), so every earlier cue has ENDED when the next trigger fires; no host input timing changes this because the guest is not sampling. A cue would need 300+ frames to be preemptable. Recommended resolution (keeps all locked cue lengths): (a) the in-guest pair becomes retrigger-after-ENDED (collect at step 2 and again at step 7 reuse slot 8 while it is ENDED with KYONB=1, so the key-off KYONEX is observable); (b) a script-mode preempt control on the same three register sets through `audio_slot_player --script` (190 ops; collect plays frames 1-20, replay starts at frame 21 for 64 frames; player equals slot oracle) [O]. Minor numeric deltas (not contradictions): boot upload is 2,389 ticks (352 words), not about 1.9k; the builder rule is met at 63,003 bytes.

## Project Constraints (from CLAUDE.md / AGENTS.md)
Headless only: `VS_ENABLE_APPKIT=OFF`, `ctest --fixture-exclude-any '.*' -E '^(installed_.*|original_game_contract|appkit_.*)$'`, run `ctest -N` first; never run native/AppKit/`check.sh`. No protected content (cue data is formula-generated original). Small dependency tree (stdlib Python, libc C). No private paths or names in files. A passing digest establishes only what it observes; keep synthetic cadence/no-hardware claim limits. Concise additive records; reuse passed checks across doc-only edits.

## Architectural Responsibility Map
| Capability | Primary | Secondary | Rationale |
|---|---|---|---|
| Cue triggering and register programming | SH-2 guest (fork) | - | Guest-owned, no host synthesis |
| Mixing, key-on/off frames, FIFO | Core `src/scsp.c` (unchanged) | - | Phase 16 policy; no core edit needed |
| Schedule, drain, WAV, digests | Test-only C consumer | Python runner | Public API only; runner recomputes independently |
| Expected vectors | Stdlib oracle | Slot-case oracle (cross-check) | Two authors, no core import |
| Provenance (strip digest, hunks, image) | Admission module | Builder | Source-level equality + product checks |

## Standard Stack
No new packages. C17 with the repo's `-Wall -Wextra -Wpedantic -Werror`, libc only, linked to `virtuasaturn`; Python 3 stdlib (`argparse hashlib json pathlib sys` in the oracle); GNU binutils 2.47.20260726 offline via the builder; CTest. **Package Legitimacy Audit:** not applicable (nothing installed). Alternatives rejected: extending `src/headless.c` (ships in product, risks profile 1-4 JSON contracts); sha256 in C (the consumer writes WAV, `video.bin` and JSON and Python hashes them, so no C hash dependency).

## Architecture Patterns
```
schedule literal (oracle) --> runner --spawns--> consumer(image, profile, partition, events)
  consumer: per step schedule 1 input event, advance 4096 or 1/17/997/4096/211 chunks, drain each advance,
            at every checkpoint read 8+3 words, copy video frame -> out-dir {audio.wav, video.bin, run.json}
  runner: parse WAV/JSON strictly -> window slices -> oracle cue match (onset-relative) -> digests -> compare
          partitions / v1.2 baseline (P4,P5) / controls
guest (fork): boot hunk -> v1.2 game loop -> hook-collect/hook-replay --bsr--> cue routine -> 4 SCSP stores
core: store -> scsp_kyonex (key-off clears, key-on latches) -> frame (T-1)//512 -> FIFO -> drain
```
**Files:** `tests/fixtures/audio-four-cell-game/{program.s,oracle.py,expected-vectors.json,manifest.json}`, `scripts/sh2_audio_game_admission.py`, `tests/original_audio_game_consumer.c`, `tests/original_audio_game_runner.py`, `tests/audio_oracle_self_check.py` (optional thin runner), `docs/original-audio-game.md`. Keep the four-plan, four-wave split of 17-DISCUSS section 2.

### 1. v1.2 guest structure and hook sites (program.s, 481 lines, 7,104-byte image)
| Lines | Content |
|---|---|
| 34-35 | `_start:` then `mov #0,r2`. [VERIFIED: program.s:35] `mov #0,r2`; r2 appears in no other write (grep) so r2 is the constant 0 |
| 36-102 | VDP2 clear/regs, 4 lane rects via `bsr .L_RECT` (68-86), `copy_block` patterns, VDP1 regs; state init lines 94-100: r8=cell 1, r9 mask, r10 count, r11 won, r12 prev buttons, r13 counter, r14 current buttons |
| 103-150 | `.L_SAMPLE`: INTBACK handshake, OREG read, decode into r14 (Left 4, Right 8, Start 16, A 32) |
| 151-165 | Start-edge restart: r14&16 and not r12&16 -> reset r8..r13, `mov r14,r12`, `bra .L_DRAW` |
| 166-228 | move edges (vs r12), A edge, tokens at cells 0/2/3 masks 1/4/8; `.L_COLLECTED:` 229 (`add #1,r10` 230, `mov #3,r3` 232, `cmp/eq r3,r10`, `bf .L_FINISH_RULES`, `mov #1,r11` = win) |
| 236-278 | `.L_FINISH_RULES` (r15 changed flag), `.L_PUBLISH` record at 0x06020400, 1024-iteration delay, pool `.L_DELAY: .long 1024` |
| 279-349 | `.L_DRAW`: command copy, EDSR wait, erase wait 23,894x3, compose wait 23,894x3, `bra .L_PUBLISH` |
| 351-372 | `.L_RECT`, `.L_STRIDE: .long 1024` (371), `.balign 32 graphics_commands` (372) |

Live at the hooks [O by running]: r2=0, r8-r15 are game state (r15 is a flag, not a stack pointer; no stack use); r0,r1,r3-r7 are scratch (r5-r7 only used inside `copy_block`/`.L_RECT` after being set); PR is free (bsr/rts only for `.L_RECT` at init). Core decode in direct-load admits only: `mov #imm`, `mov Rm,Rn`, `add #imm`, `add Rm,Rn`, `cmp/eq Rm,Rn`, `cmp/ge`, `tst #imm,r0`, `bt/bf` (not `bt/s`, `bf/s`), `bra`, `bsr`, `jsr @Rn`, `rts`, `mov.b/w/l` register stores and loads, PC-relative `mov.l/mov.w`, `sleep`, `nop`; anything else is UNKNOWN_OPCODE [VERIFIED: src/core.c:448,1594] `high == UINT16_C(0x8d00) || high == UINT16_C(0x8f00) ||` (bt/s, bf/s unsupported) and `} else if (opcode != UINT16_C(0x0009)) {` followed by `VS_GUEST_FAULT_UNKNOWN_OPCODE`. No `cmp/eq #imm`, no displacement or post-increment moves; a PC-relative load or control instruction in a delay slot faults (core.c:1485-1492).

**Five AUDIO hunks (insert-only, `/* AUDIO BEGIN name */` ... `/* AUDIO END name */` on their own lines):** `boot` (right after the `_start:` label so the entry stays at the image base and r2 is re-zeroed by line 35), `hook-collect` (after line 230, `bsr .A_CUE_COLLECT` + `nop`), `hook-replay` (between lines 163 and 164), `cues` (after line 371, the routine; it must sit within bsr's +-4 KB reach of the hooks, so not at EOF), `tables` (after the final blank line, with a nested `BEGIN/END GENERATED` block like the diagnostic). Local labels use the `.L_` prefix; only `audio_cue_tables`/`audio_cue_tables_end` are visible symbols.

**Admission strip rule:** split the raw bytes with keepends, drop every line from a BEGIN line through its same-name END line inclusive (no nesting, no stray END, no EOF inside a hunk, names unique and equal to the pinned five), then require `sha256(rest) == 4187836b44683ec221e3933d021e176a28c6e98051d43e000c531ae2682f5251` [VERIFIED: tests/fixtures/original-four-cell-graphics/manifest.json:7] and that the on-disk v1.2 program.s and manifest still carry that digest. [O] my fork stripped to exactly that digest and v1.2 reassembles to `e4a06e5a...c3add`, 7,104 bytes (the pinned identity). Limit [I]: the digest proves the original lines are intact and ordered, not that inserted code leaves game state alone. Add defense in depth: pin each hunk body sha256 in the manifest; lint hunk source (mnemonics only from the list above plus `write_word`/`immediate`; no write to r2 or r8-r15; `cmp/eq r3,r10` is a read); and the behavioral check below.

**Behavioral preservation [O]:** over the 17 checkpoints, fork(P5) equals v1.2(P4): semantic words 0-6, frame_id (1,1,2,3,3,3,4,4,5,5,6,7,7,7,8,9,10), a 143,360-byte frame hash, device-unit totals (145,672 ... 1,457,344) and job state all equal; v1.2 P4 equals v1.2 P5 including the counter. Word 7 (sample counter) is NOT equal (174 vs 175 at tick 1,048,576) because boot adds 2,389 ticks; compare words 0-6 only.

### 2. Cue values (all words executed against the core with no fault; all stores aligned words)
Validator rules cross-checked word by word [VERIFIED: src/scsp.c:34-61] e.g. `scsp_bad_eg_08 ... r[4] != 0x001fU`, `scsp_bad_eg_0a ... r[5] != 0x3c1fU`, `scsp_bad_tl_low ... (r[6] & 0x000fU)`, `scsp_bad_fns ... (r[8] & 0x03ffU)`, `scsp_bad_dipan_odd`; constants `SCSP_STRIDE UINT32_C(0x20)`, `SCSP_KYONEX UINT16_C(0x1000)`, `SCSP_KYONB UINT16_C(0x0800)` (scsp.c:10-13), `VS_SCSP_REG_BASE UINT32_C(0x25b00000)` (scsp.h:16).
| Cue | Slot @base | +00 off / on+KYONEX | +02 SA | +06 LEA | +0C TL | +10 | +16 | Frames |
|---|---|---|---|---|---|---|---|---|
| collect PCM16 | 8 @0x25B00100 | 0x0000 / 0x1800 | 0x1000 | 0x0060 | 0x0000 | 0x0000 | 0xE000 | 96 |
| win PCM16 | 9 @0x25B00120 | 0x0000 / 0x1800 | 0x10C0 | 0x00C0 | 0x0000 | 0x0000 | 0xE200 | 192 |
| replay PCM8 | 10 @0x25B00140 | 0x0010 / 0x1810 | 0x1240 | 0x0080 | 0x0010 | 0x0800 | 0xF200 | 64 |
Common: +04 LSA 0, +08 0x001F, +0A 0x3C1F, +14 0 (SDIR=0, LPCTL=0, FNS=0, OCT>=0, DISDL 7; win DIPAN 02h attenuates left one shift; replay TL 1 shift, DIPAN 12h attenuates right one more). Common word +400: 0x0200 first, 0x020F after the registers. Slots 0/1 are never written. SA is contiguous (0x1000/0x10C0/0x1240, 352 words) so one 6-instruction copy loop (2,112 ticks) uploads everything; the DISCUSS gap layout (0x1000/0x1200/0x1400) would need three loops (Claude's discretion; [I]).
**Formulas** (integer; first sample nonzero): collect i<48: j=i,h=8 else j=i-48,h=4; s=+12000 if (j//h)%2==0 else -12000. win k=i//64, j=i-64k, h=(8,6,4)[k], a=(6001,8001,10001)[k], same sign rule (odd a makes truncation visible: trunc_div(-10001,2)=-5000, floor gives -5001). replay s(i)=127-2*i packed two bytes per word, even index in the high byte. Frames: collect L=R=s; win L=trunc_div(s,2), R=s; replay x=256*s(2k), L=trunc_div(x,2), R=trunc_div(x,4). [O] all five played windows equal this model frame for frame, zeros before and after; stream sha256 prefixes collect f2c216a7c9e2faca, win e6ca689e1c4aa591, replay e8f1b6708a127cf8; no 16-word run is shared with the diagnostic tables.
**Trigger routine (executed):** key-off: store 0x0000 to slots 8 and 9 +00 and 0x1010 to slot 10 +00 (this store carries KYONEX, so all three go IDLE; PCM8B kept); key-on: store the table word to the chosen slot +00 (KYONB and KYONEX in one store); then cue_count += 1 at 0x06020424 and last_cue = 1/2/3 at 0x06020428; magic 0x56534741 and zeros stored at boot. The two KYONEX stores are 2 ticks apart [O: slot 8 off 2,885,907, on 2,885,925; KYONEX stores are the 3rd and 4th stores]. A +00 rewrite of a PLAYING/ENDED slot stores raw, and only IDLE slots with KYONB=1 are validated [VERIFIED: src/scsp.c:133] `if (!(reg[0] & SCSP_KYONB) || s->slot[i].state != VS_SCSP_IDLE) continue;`. Sensitivity [O]: deleting the three key-off stores silences the steps-7 and 15 collects (3 runs instead of 5).

### 3. Oracle and vectors
Interface: `frames_for_ticks(ticks,cadence)`=ticks//cadence, `trunc_div`, `cue_samples(name)`, `cue_registers(name)`, `render_cue(name)` (own ~25-line model: pcm8 x256, step 1<<OCT, shifts, mute, single clamp, loop-off end at pos>=LEA), literal `CHECKPOINTS`, `program_block()`, `table_sha256()`, `build_vectors()`, `vectors_text()`, `self_check()`, `main()` ending `if __name__ == "__main__": raise SystemExit(main())`. Literal schedule [O, matches rule-derived expectation]: START 1,048,576 (frame 2048), STEP 262,144 (512 frames), 16 steps, END 5,242,880 = 10,240 frames, buttons `32,4,32,0,32,8,0,40,0,8,32,0,32,16,4,32`; each A or Right edge needs a release first (held Right+A at step 7 only works after the step-6 release). Cue steps: 2 collect, 7 collect (40 = Right+A, move then collect), 10 win, 13 replay (Start), 15 collect. Silent steps: 0 wrong-cell A, 4 duplicate A, 12 post-win A. Semantic literals per checkpoint (cell,mask,count,won,cue_count,last): after step 2 (0,1,1,0,1,1); 7 (2,5,2,0,2,1); 10 (3,13,3,1,3,2); 13 (1,0,0,0,4,3); 15 (0,1,1,0,5,1). Window k is frames [2048+512k, +512). Onset [O]: 4,4,0,5,2 frames after the input frame for steps 2,7,10,13,15, i.e. 2,098 ticks from input to key-on store at step 2; poll period 3,158 ticks (262,144/83 polls, [O]) so the analytic bound is about 7 frames; use literal bound 16 and pin the observed onsets in the manifest. First nonzero frame equals (T-1)//512 for the key-on store ordinal T [O: T=1,574,962 gives 3076]. Vectors JSON holds 352 literal frames (about 5 KB) + per-cue sha256; limit 65,536 bytes [VERIFIED: tests/vdp1_diagnostic_contract_runner.py:135] `require(len(raw) <= 65536, kind + "_size_limit")`.
**Lint (check_oracle_source, reuse; oracle source <= 64 KiB, [VERIFIED: tests/audio_profile_contract_runner.py:77] `SOURCE_LIMIT = 64 * 1024`; existing oracles are 36-40 KB):** imports only argparse/hashlib/json/pathlib/sys with attributes `ArgumentParser`, `sha256`, `dumps`/`loads`, `Path`, `stdout`/`stderr`; no `open`, getattr/exec/eval, os/io/importlib; only `.open('rb')`; `pathlib.Path(...)` with one non-literal argument; `.parent` only as `pathlib.Path(__file__).resolve().parent`; `parse_args`/`write_text` only inside the single top-level `main`, called only from the `__main__` guard; refused string literals (docstrings included) contain `src/`, `build/`, `include/`, `core.h`, `core.c`, `scsp.c`, `scsp.h`, `headless.c`, `audio_slot_player`, `libvirtuasaturn`, or a "/"-segment equal to `build`, `src`, `include` or `..` (a bare `"build"` or `"include"` string is refused). The game runner needs its own loader (copy `load_slot_oracle`: lint then `exec(compile(tree...))`, which writes no `.pyc`; importing an oracle with `spec.loader.exec_module` leaves `__pycache__` in the fixture directory [O, cleaned]).
**Cross-check [O]:** `oracle.Script`/`simulate` of the slot oracle (via `load_slot_oracle`) equals the independent render for each cue, and `audio_slot_player --script` equals the slot oracle: collect 111 ops/104 frames, win 210/201, replay 78/72 (limits `MAX_OPS = 400`, `SCRIPT_LIMIT = 16 * 1024` [VERIFIED: tests/fixtures/audio-slot-cases/oracle.py:34,37]); one script per cue, not one script for all three (352 table writes alone approach the op cap). IN-04: add `--self-check` runs (0.04 s each, last line `# slot oracle self-check: PASS` / `# oracle self-check: PASS`) via the thin `audio_oracle_self_check` CTest; the policy_rows-vs-record check can be a small addition to the slot runner.

### 4. Consumer and runner
Consumer args: `--fixture IMG --profile 4|5 --partition regular|irregular --start N --step N --end N --buttons CSV --out-dir DIR [--control no-drain]`; the runner owns the schedule and every expected value. Schedule one event per step at the step tick (`VS_SHARED_INPUT_CAPACITY ((size_t)16)` [VERIFIED: include/virtuasaturn/core.h:16]; the 16-step schedule exactly fills it if queued at once, a 17th returns VS_LIMIT_EXCEEDED). Drain after every advance (pending <= 8; `VS_AUDIO_FRAMES_PER_ADVANCE` 8). Outputs under the runner-created directory via the v1.2 `openat(O_NOFOLLOW|O_NONBLOCK)`+`fstat`+`ftruncate` helper: `audio.wav`, `video.bin` (17 x 143,360 bytes), `run.json` (stdout <= 64 KiB: `STREAM_LIMIT = 65536`, interaction_record.py:16). WAV: RIFF/`fmt ` PCM 16-bit stereo, header rate 44100, `LIST/INFO ICMT` text "synthetic cadence 512 ticks/frame; header rate is a playback hint, not hardware or tick timing" (even-padded), then `data` 40,960 bytes for 10,240 frames. Runner recomputes: strict WAV parse with bounds, pcm sha256, per-window audio/video/semantic sha256, frames == floor(ticks/512), first_frame_id continuity.
**Failure ownership:** the consumer exits 1 with `fifo_full` only (it alone sees VS_NOT_READY). The runner classifies the rest by precedence: `wav_truncated` (data bytes != 4*floor(ticks/512), also when the header is consistent), then `silent_guest` (frames count right but every cue window empty), then `audio_vector_mismatch` (names step, frame, channel). wrong-sample and truncation are runner-level mutations of the good WAV (no rerun); silent_guest reuses the v1.2 P5 baseline run; only fifo_full spawns a child. Each control also needs a "wrong code rejected" check (`expect_rejected` style). fifo_full [O]: `--control no-drain` with 4096-tick advances returns VS_NOT_READY (status 6) on call 33 with 131,072 ticks consumed; a following drain returns 256 frames, first_frame_id 0 and the next advance succeeds. `vs_advance_result` is NOT written on refusal (it still shows call 32's values), so keep your own cumulative tick counter.
**Recognition controls:** (d) the runner patches the collect table bytes in a copy of the image (location from the manifest/admission, verified) and runs the consumer to the first cue; compare with the oracle render of the patched data; (e) the three cross-check scripts; (f) static scan of `src/*.c,*.h` labeled lint; (b) host-read slots 0/1 words (0x25B00000-0x3F) at every checkpoint, all zero.

### 5. Partition, lifecycle and cost [O unless marked]
Regular and irregular runs of the fork produce identical audio bytes and identical checkpoint words, frame ids and video hashes. Lifecycle prototype schedule (own early events, guest ready at tick 501,797): Left at 600,000, A at 800,000, end 900,000; cue onset frame 1567 (tick 802,304, frames 1567-1662). Cases: reset at 810,000 (during), reset at 880,000 (slot ENDED, KYONB=1), reload without reset at both ticks; after each, all 512 KiB sound RAM and 0xEE4 register bytes read zero, drain returns 0 frames with first_frame_id 0, and the rerun's 1,757 frames equal the fresh run.
| Item (ticks) | Native | ASan+UBSan -O0 (CMake Debug flags) |
|---|---|---|
| One 16-step audio run, 5,242,880 ticks, drain each advance, 17 checkpoints incl. frame copy | 0.05 s | 0.84 s (irregular 0.85 s; -O1 0.20 s) |
| Plan: A regular, B irregular, v1.2 P4, v1.2 P5 = 21M | 0.2 s | about 3.4 s |
| Lifecycle (0.9M reference + 3 x (0.85M + 0.9M)) about 6.1M, patched table 0.9M, fifo 0.13M, script children | 0.1 s | about 1.1 s |
| Python (lint, WAV, sha, JSON), two self-checks | 0.3 s | about 0.4 s |
Total about 28M ticks, [I] +4.9 s under the sanitizer (stage 34.42 s to about 39.3 s of 45 s), TIMEOUT 20 is ample. This slightly exceeds the "+3.5 s" estimate; consolidation levers if a measured run nears the ceiling: share one fresh lifecycle reference, drop one lifecycle case's pre-reset partial, or fold the patched-table run into the lifecycle schedule. 0.16 s/Mtick matches the DISCUSS 0.12 s/Mtick order of magnitude. Re-measure in the real sanitizer tree at execution [U for CI hardware].

### 6. Builder wiring and CMake
Builder is 63,088 bytes [O]; the hard bound is `INPUT_LIMIT = 64 * 1024` applied by `bounded_read(ROOT / name, INPUT_LIMIT)` at builder:1128 (headroom 2,448 before the edit). Exact arithmetic on a scratchpad copy: registry entry (+4 lines) plus prefix dispatch (`fixture.startswith("audio-")` at 4 sites: validate_manifest 544, verify_product 681, main 1056, tool-hash `required` at 1036; `audio_admission(fixture)` loads `scripts.sh2_audio_` + (`game_` if `fixture.endswith("game")`) + `admission` via `importlib.import_module`; builder_sources name from `__file__` at 1127) = +320 bytes -> 63,408; replacing the eight identical `"linker": ROOT / "tests/fixtures/sh2-tracer/workram-h.ld",` lines by one `LD = ROOT / ...` constant = -307 -> 63,101 (+13); shortening the `audio_admission` docstring -> **63,003 bytes (-85)**. [O] with the patched builder in a mirror tree the diagnostic still admits (image sha `2e00e731...4f75`, 38 negative controls) and `--fixture audio-four-cell-game` reaches the new module (a stub raised its marker). Required module API (fixed by the dispatch): `validate_audio_manifest(manifest, source, linker)`, `verify_audio_product(directory, manifest, versions)`, `run_audio_self_tests(manifest, source, linker, output, versions, observations)`. Fallback if a later edit must grow the file: a driver script mutating `builder.FIXTURE_SPECS` (zero builder bytes). Admission checks: strip digest, marker grammar, hunk digests, hunk lint, manifest schema, tool provenance via `observed_tool_hashes(manifest, required=True)`, recipe, generic layout/header/section checks (builder helpers), `audio_cue_tables` bounds and sha vs oracle, image identity, repeat-build equality, a required list of `reject_*` control names for the runner (like `AUDIO_ADMISSION_CONTROLS`). Probe image 9,024 bytes (+1,920) of 65,536.
CMake: copy the audio-diagnostic block (CMakeLists.txt:227-244: DIR/FIXTURE vars, two `foreach` BYPRODUCTS lists, `add_custom_command(OUTPUT ... COMMAND builder --fixture audio-four-cell-game --output-dir ... --verify --self-test DEPENDS scripts/build_sh2_tracer.py scripts/sh2_admission.py scripts/sh2_audio_game_admission.py <fixture files> tests/original... v1.2 program.s+manifest tests/fixtures/sh2-tracer/workram-h.ld ${SH2_TRACER_TOOL_DEPENDENCIES})`, `add_custom_target(audio_game_fixture ...)`). Place the executable/test after line 419 (needs `ORIGINAL_GRAPHICS_GAME_FIXTURE_DIR` from 382 and the `audio_slot_player` target from 313), `add_dependencies(original_audio_game_consumer audio_game_fixture original_graphics_game_fixture)`, no FIXTURES_REQUIRED, `TIMEOUT 20`, mirror line 412-419's `add_test(NAME ... COMMAND "${Python3_EXECUTABLE}" ...)`.

### 7. check.py (17-04 only)
REQUIRED is an exact set [VERIFIED: scripts/check.py:38] `if len(tests)!=len(required) or {t.get("name") for t in tests}!=required:`; add both new names (Darwin 35 -> 37). Add to `files`: `scripts/sh2_audio_game_admission.py`, `tests/original_audio_game_runner.py`, `tests/audio_oracle_self_check.py`; the consumer `.c` and fixture files are globbed (`tests/*.c`, `tests/fixtures/*/*`). Registry sync: parse REQUIRED statically and compare with `ctest -N` names. Docs: `docs/audio-profile.md` new rows must satisfy `validate_record` (class in the five classes, provenance `project record` for non-source rows) and no line outside Unknowns may contain both "scan" and "consult" or "ST-077" (runner line 551).

### Don't Hand-Roll
SHA-256 in C (use Python), WAV parsing by hand-offsets without bounds checks (write one strict parser), a second drain loop (one `advance_and_drain` helper), JSON strict decoding (reuse `load_json_record`/`decode` with duplicate-key rejection), process control (reuse `collect`, `validate_process`, `expect_rejected`), oracle lint (import `check_oracle_source`), timing models of SH-2/VDP waits in the oracle (onset-relative vectors exist to avoid it).

## Common Pitfalls
1. **Preempt pair impossible** (C1): do not build a schedule step expecting overlap.
2. **Held-edge schedule:** an A or Right press only counts after a release step; v1.2's own table releases between edges.
3. **Insert-only does not mean state-safe:** pin hunk digests, lint registers, and compare words 0-6/frames to v1.2 (not word 7).
4. **Boot hunk must follow `_start:` and precede `mov #0,r2`**; the linker asserts `_start == ORIGIN`; `.balign 4` inside the `immediate`/`write_word` macros emits executed nops, so never hand-count ticks (read the listing; measured boot cost 2,389).
5. **bsr reach:** the cue routine must be near the hooks (not EOF); PR belongs to the routine, so `bra` (not `bsr`) between its entries.
6. **ENDED-stale sensitivity:** the guest's own key-off KYONEX clears a stale ENDED slot, so lifecycle cases detect stale PLAYING slots, RAM, registers and FIFO but not a surviving ENDED slot; that is covered by Phase 16 `stale_state` and the `reset_skips_scsp` mutation. Say so in the docs, do not claim more.
7. **Long writes fault:** `mov.l` to sound RAM is AUDIO_ACCESS_WIDTH; copy with `mov.w`; any access before the 0x0200 init faults UNINITIALIZED; +08/+0A must be exactly 0x001F/0x3C1F with SDIR=0; TL bits 3:0 must be 0; keep slots 0/1 untouched.
8. **MVOL:** 0x0200 leaves MVOL 0 (muted); cues are audible only after the 0x020F write.
9. **Refused advance leaves `vs_advance_result` stale**; track ticks yourself; `advance` over 4096 is VS_LIMIT_EXCEEDED.
10. **Input queue 16:** schedule per step.
11. **Oracle lint literals** (bare `"build"`/`"include"`, `src/` in a docstring) and `pyc` leakage into fixture dirs (`sys.dont_write_bytecode = True`, use `exec(compile(tree))`).
12. **Digest of the WAV header:** pcm sha256 must cover only the data chunk; ICMT chunk pad byte; sizes as uint64 with overflow checks.
13. **Frame boundary between the two KYONEX stores** (2 ticks) could split a preempt; irrelevant in-guest, matters only for scripted preempt (the measured case had both in frame 21).

## Code Examples (executed in the scratchpad, not committed)
```
/* AUDIO BEGIN cues */
.L_A_COLLECT: mov #3,r3 / cmp/eq r3,r10 / bt .L_A_WIN / immediate r5,0x25b00100 / immediate r6,0x1800 / mov #1,r7 / bra .L_A_TRIGGER / nop
.L_A_WIN: immediate r5,0x25b00120 / immediate r6,0x1800 / mov #2,r7 / bra .L_A_TRIGGER / nop
.L_A_REPLAY: immediate r5,0x25b00140 / immediate r6,0x1810 / mov #3,r7
.L_A_TRIGGER: write_word 0x25b00100,0x0000 / write_word 0x25b00120,0x0000 / write_word 0x25b00140,0x1010 / mov r6,r0 / mov.w r0,@r5
  immediate r1,0x06020424 / mov.l @r1,r0 / add #1,r0 / mov.l r0,@r1 / add #4,r1 / mov r7,r0 / mov.l r0,@r1 / rts / nop
```
(one instruction per line in the real source; `write_word`/`immediate` are the v1.2 macros.) Probe sources and outputs: `.../scratchpad/p17/{gen.py,probe.c,life.c,ready.c,xcheck.py,preempt.py,game.s}`.

## Assumptions Log
| # | Claim | Section | Risk if wrong |
|---|-------|---------|---------------|
| A1 | Onset bound 16 frames holds on every schedule (measured 5 instances, 0-5 frames; analytic ~7) | Oracle | A flaky window check |
| A2 | Contiguous SA layout and the specific amplitudes/periods are acceptable (discretion) | Cues | Regenerate vectors |
| A3 | Owner accepts replacing the preempt pair with retrigger-after-ENDED plus scripted preempt (C1) | Contradiction | CONTEXT wording stays unmet unless a 300+ frame cue is added (+768 boot ticks per 128 words) |
| A4 | Sanitizer cost on other hardware tracks the 0.16 s/Mtick measured here | Budget | Plan 17-03 consolidation |
| A5 | Separate `audio_oracle_self_check` CTest name/shape | Wiring | Rename only |

## Open Questions (RESOLVED)
1. **Cue onset vs the 262,144 step** - RESOLVED: 0-5 frames after the input frame, trigger-to-resume 146,267 ticks, so a 262,144 step leaves about 110k ticks of margin; literal bound 16 frames.
2. **Hook-site liveness** - RESOLVED: r0,r1,r3,r5-r7 dead at both hooks, PR free, r2 constant; semantic/video/work equality with v1.2 observed.
3. **Net builder bytes** - RESOLVED: +320 naive, 63,003 (-85) with the shared linker constant and shorter docstring; driver fallback kept.
4. **Sanitizer cost per Mtick** - RESOLVED: 0.16 s ASan -O0, 0.038 s -O1, 0.0095 s native; total about +4.9 s.
5. **scsp_kyonex +00 rewrite** - RESOLVED: raw store, only IDLE+KYONB slots validated; key-off KYONEX clears; mutation shows the key-off is required.
6. **fifo_full arithmetic** - RESOLVED: refusal at call 33, 131,072 ticks, pending 256, nothing consumed, no other overflow route.
7. **Preempt pair** - RESOLVED as analysis (C1); the decision needs the orchestrator.
8. **Where the slot self-check runs** - RESOLVED: thin `audio_oracle_self_check` CTest running both oracles under `python3 -I`.

## Environment Availability
| Dependency | Required by | Available | Version |
|---|---|---|---|
| GNU as/ld/objcopy/objdump/readelf | fixture build | yes `build/research-sh2-toolchain/work/sh-elf` | 2.47.20260726 |
| python3 | runners, builder, oracles | yes | 3.14.4 |
| cmake / ctest / cc (Apple clang, ASan+UBSan) | build and tests | yes | ctest 4.4.3 |
| Existing trees | | `build/audio-headless`, `build/audio-headless-san` (stale until rebuilt) | - |
No fallback needed; no network.

## Validation Architecture
| Property | Value |
|---|---|
| Framework | CTest 4.4.3 + stdlib Python runners + public-API C consumer |
| Config | `CMakeLists.txt` (new target and two `add_test`) |
| Quick run | `python3 -I tests/fixtures/audio-four-cell-game/oracle.py --self-check` (empty cwd), then `ctest --test-dir build/audio-headless --output-on-failure --fixture-exclude-any '.*' -R '^(original_audio_game_contract|audio_oracle_self_check)$'` |
| Full | `cmake -S . -B build/audio-headless -DVS_ENABLE_APPKIT=OFF -DCMAKE_BUILD_TYPE=Debug`; `cmake --build`; `ctest --test-dir build/audio-headless -N --fixture-exclude-any '.*' -E '^(installed_.*\|original_game_contract\|appkit_.*)$'` (expect 31 = 29 + 2), then the same without `-N`; sanitizer tree `build/audio-headless-san` with `-DVS_ENABLE_SANITIZERS=ON` |
| Req | Behavior | Type | Command / owner |
|---|---|---|---|
| AUD-09 | build+admission (strip digest, hunks, controls) | build | `audio_game_fixture` (`--verify --self-test`) |
| AUD-09 | literal cue vectors per window, onset bound, oracle=slot oracle=player | integration | `original_audio_game_contract` |
| AUD-09 | diagnostic absent, patched table, other guest, slots 0/1 zero, src lint | integration | same runner |
| AUD-10 | regular=irregular=v1.2 baseline (words 0-6, frames, work) | integration | same runner |
| AUD-10 | reset during/after cue, reload | integration | same runner (prefix runs) |
| AUD-11 | WAV/digest independent recompute; four controls with exact codes | integration | same runner |
| IN-04 | both oracle self-checks | unit | `audio_oracle_self_check` |
Sampling: per task `-R` quick run; per wave full headless selection; phase gate full headless + sanitizer + registry-sync + protected-path diff (`git diff --quiet` on v1.2 fixture, its runner/contract, `src/`, `include/`, `.planning/REQUIREMENTS.md`). Wave 0 gaps: every file in the Files list, the builder edit, CMake block; no framework install.

## Security Domain
ASVS level 1 (config: security_enforcement true). V5 input validation: consumer image read (regular file, <= 65,536, no growth), strict JSON with duplicate-key rejection, bounded WAV parser. V12 files: output only under the runner-created directory with `O_NOFOLLOW`/regular-file checks, no path joins from untrusted input. V14: bounded stdout, per-child deadline, group kill and reap (`collect`). Threats: symlink/TOCTOU in the out-dir (openat helper), oversized or malformed WAV/JSON (strict bounds), runner executing oracle code in-process (static lint, project-authored, not a sandbox), protected content (none: formulas only).

## Sources
Primary (repo, read this session): 17-CONTEXT, 17-DISCUSS-design, docs/audio-profile.md, docs/api-contract.md audio sections, Phase 16 VERIFICATION and REVIEW-FIX, `src/scsp.c`, `src/scsp.h`, `src/core.c` (decode, 405-465, 1470-1640), `include/virtuasaturn/core.h`, v1.2 `program.s` and manifest, `tests/original_graphics_game_contract.c`, `tests/original_graphics_game_runner.py`, `tests/audio_slot_player.c`, both audio runners and oracles, `scripts/build_sh2_tracer.py`, `scripts/sh2_audio_admission.py`, `scripts/check.py`, `CMakeLists.txt`. Measurements: scratchpad `p17/` (public API probes compiled from HEAD `src/`).
**Metadata:** standard stack HIGH (no new dependency); architecture HIGH (executed end to end); pitfalls HIGH; valid until the core, v1.2 fixture or the oracle lint change.
