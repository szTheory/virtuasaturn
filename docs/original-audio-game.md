# Original audible four-cell game (Phase 17)

`audio-four-cell-game` is the [original four-cell graphics game](original-graphics-game.md)
with guest-owned sound cues added. The guest plays a collect cue, a win cue and a
replay cue through the profile-5 SCSP slot engine; the host synthesizes no audio.
Its [manifest](../tests/fixtures/audio-four-cell-game/manifest.json) is the
canonical provenance, local-use, source and product identity, recipe, cue-table
and observation record. Numeric policy and source classes are in the
[audio profile record](audio-profile.md), and the API is in
[Profile 5 SCSP slot engine](api-contract.md#profile-5-scsp-slot-engine-phase-16).
No SDK, firmware, sound driver, sample or protected content is included. Original
project-authored source and generated images are licensed under Apache-2.0 (see
LICENSE and NOTICE).

D-numbers are the Phase 17 context decisions (17-CONTEXT.md, in document order).
Every check below is a headless software predicate. Machine observations go
through the public C API; the admission lint, the WAV parse, the src scan and the
oracle self-check run in Python only.

## Fork and admission (D-01, D-02)

`tests/fixtures/audio-four-cell-game/program.s` is a copy of the v1.2 guest with
five inserted hunks, each between whole-line `/* AUDIO BEGIN <name> */` and
`/* AUDIO END <name> */` markers. In file order they are `boot`, `hook-replay`,
`hook-collect`, `cues` and `tables`. Removing every hunk, markers included,
leaves bytes whose SHA-256 is the v1.2 `program.s` digest `4187836b...5251`, so
every original line is present, unchanged and in order. The v1.2 fixture, its
manifest and its profile-4 pins are not edited; admission also pins the v1.2
manifest bytes, so drift in either file fails as `audio_game_baseline_drift`.

The strip rule proves only that the original lines are intact. Two more checks
cover the inserted code:

- **Hunk pins.** The manifest's `audio_hunks` records the SHA-256 of each hunk
  body (boot `45bea235`, hook-replay `129e1d43`, hook-collect `4f264029`, cues
  `267b7a8c`, tables `2b28a18d`).
- **Hunk lint.** Code hunks may use only the core's direct-load instruction forms
  and the `immediate`/`write_word` macros. They may not write r2 (the constant
  zero) or r8-r15 (game state), and they may hold no data directives. The tables
  hunk holds data only.

Admission lives in `scripts/sh2_audio_game_admission.py`, which the builder reaches
through its `audio_admission()` hook. The builder change is one registry entry and
an `audio-` prefix dispatch, and the builder shrank from 63,088 to 63,003 bytes.
The build evidence lists 44 negative admission controls: 4 builder, 37
`reject_audio_game_*` and 3 tool-identity. Every admission check has at least one
`reject_audio_game_*` control. Three of them give an integer field an equal value
of the wrong type (`schema_version` true, `image_capacity_bytes` 65536.0, cue
table `words` 352.0), because admission compares the manifest records by type as
well as value. The runner requires that exact list. The image is 9,024 bytes (`program.bin` `0fad450b...`).

## Cues and triggers (D-04, D-05)

The boot hunk writes 0x0200 to +400, then copies the 352 cue-table words
(`audio_cue_tables`, 704 bytes, SHA-256 `3ca8b901...`) to sound RAM offset 0x1000.
It then sets each cue slot's words with +00 keyed off, writes 0x020F (MVOL Fh),
and finally writes the cue record. After boot, no cue register except +00 is
written, as `kyonex_latch` requires. Slots 0 and 1, which the Phase 16
diagnostic uses, are never written.

| Cue | Slot (base) | Format, samples | SA, LEA | TL, OCT | +16 (DISDL, DIPAN) | Key-off / key-on +00 | Frames |
|---|---|---|---|---|---|---|---|
| collect | 8 (0x25B00100) | PCM16, 96 | 0x1000, 0x60 | 0, 0 | 0xE000 (7, 00h) | 0x0000 / 0x1800 | 96 |
| win | 9 (0x25B00120) | PCM16, 192 | 0x10C0, 0xC0 | 0, 0 | 0xE200 (7, 02h: left one shift) | 0x0000 / 0x1800 | 192 |
| replay | 10 (0x25B00140) | PCM8, 128 | 0x1240, 0x80 | 0x10, 1 (step 2) | 0xF200 (7, 12h: right one shift) | 0x0010 / 0x1810 | 64 |

All three slots share +04 0, +08 0x001F, +0A 0x3C1F (the EG stub) and +14 0, and
all are loop-off. The integer sample formulas are in the
[oracle](../tests/fixtures/audio-four-cell-game/oracle.py):

- **collect:** two 48-sample square runs of ±12000 with half-periods 8 and 4.
  L = R = s.
- **win:** three 64-sample square runs with half-periods 8, 6 and 4 and
  amplitudes 6001, 8001 and 10001. L = trunc_div(s, 2) and R = s; the odd
  amplitudes make truncation toward zero visible.
- **replay:** a PCM8 ramp s(i) = 127 - 2i, two samples per word with the even
  index in the high byte. At step 2, frame k uses x = 256 * s(2k), with
  L = trunc_div(x, 2) and R = trunc_div(x, 4).

Triggers come from two hooks. Each hook is a single `bsr` plus `nop`, placed
beside unchanged game code:

- `hook-collect` follows the token count increment. It plays collect on the
  first and second token and win on the third.
- `hook-replay` sits in the Start-edge restart block and plays replay on every
  Start edge.

The shared trigger first stores the key-off words: 0x0000 to slots 8 and 9, and
0x1010 to slot 10. The slot-10 store carries KYONEX, so all three slots go idle.
A second store then writes the chosen slot's key-on word, which carries KYONB
and KYONEX together. The key-off comes first because of `kyonex_ended_ignored`:
a loop-off slot that has ENDED with KYONB=1 ignores a further KYONEX, so without
the key-off the second collect would stay silent. A record row, `cue_retrigger_keyoff`,
states this.

The trigger also updates a cue record at 0x06020420: magic 0x56534741, `cue_count`
at +4 and `last_cue` at +8 (1 collect, 2 win, 3 replay). The v1.2 semantic record
at 0x06020400 keeps its eight words and their meaning.

## Schedule, checkpoints and vectors (D-06)

The literal schedule has 16 steps from tick 1,048,576 at a 262,144-tick step and
ends at 5,242,880 ticks (10,240 frames). It queues one input event per step,
with buttons `32,4,32,0,32,8,0,40,0,8,32,0,32,16,4,32` (Left 4, Right 8, Start 16,
A 32). That gives 17 named checkpoints, `step-00` to `step-15` and `end`: 16
steps and 17 checkpoints, not about 20.

Window k covers frames [2048 + 512k, 2048 + 512k + 512):

- **Cue windows:** step 2 collect, step 7 collect (Right+A), step 10 win, step 13
  replay (Start) and step 15 collect.
- **Silent cue-relevant steps:** step 0 (A on a cell with no token), step 4 (a
  duplicate A) and step 12 (A after the win).

At each checkpoint, semantic words 0-6 and the cue record must equal the oracle's
literal table. That table is derived from the game rules, not from a run.

One oracle rule differs from the guest, and the difference does not arise on this
schedule. The oracle cancels opposing direction *edges*: Left and Right both newly
pressed in one step. The guest cancels opposing *presses*: while Left and Right
are both held, neither moves, even when only one of them is a new edge. No step of
the literal schedule holds Left and Right together, so the two rules agree on it.
A schedule that holds both would need the guest's rule in the oracle.

The vectors in `expected-vectors.json` are onset-relative. A cue window must hold
zeros, then exactly the oracle's literal frames from the first nonzero frame, then
zeros. Every other window must be all zero. Every frame outside the windows, which
is frames 0-2047, must be zero too (`audio_vector_mismatch:outside:<frame>:<L|R>`).
A control that adds a 100-frame burst at frames 1800-1899 fails as
`audio_vector_mismatch:outside:1800:L`. On both partitions, the consumer's
nonzero-frame count must equal the cues' 544 nonzero frames
(`audio_nonzero_frames_mismatch:<run>`). The onset must be at most 16 frames
after the window start (`cue_onset_bound`); the oracle has no SH-2 or VDP timing
model and does not predict the onset. The observed onsets are pinned in the
manifest's `observations.onset_frames` as core observations: 4, 4, 0, 5 and 2
frames for steps 2, 7, 10, 13 and 15. A different onset fails as
`onset_observation_mismatch:<step>`, and a differing frame fails as
`audio_vector_mismatch:<step>:<frame>:<L|R>`. Comparisons with v1.2 use words
0-6, because word 7, the sample counter, is offset by the 2,389-tick boot upload.
`observations.boot_ticks` records that figure but no test checks it.

## Consumer and digest contract (D-07)

`tests/original_audio_game_consumer.c` is a test-only C17 program. It uses libc
and `include/virtuasaturn/core.h` only. `src/headless.c` is not extended.

```
original_audio_game_consumer --fixture IMG --profile 4|5 --partition regular|irregular
    --start N --step N --end N --buttons CSV --out-dir DIR
    [--control no-drain] [--lifecycle reset|reload --at TICK]
```

The consumer advances in bounded calls that land exactly on every checkpoint
tick and drains the audio FIFO after every advance. It keeps its own tick counter,
because a refused advance writes nothing to `vs_advance_result`. At each
checkpoint it reads the semantic record, the cue record and, on profile 5, the 32
slot 0/1 words (0x25B00000-0x25B0003F). It also reads the work totals (`job`,
`total_cpu_attempts`, `total_device_units`) and appends the copied frame.

It writes three files into the runner-created `--out-dir` (opened with
`O_NOFOLLOW`):

- **`audio.wav`** (profile 5 only): RIFF PCM, 2 channels, 16-bit little-endian,
  block align 4. The header rate is 44100, and a `LIST`/`INFO`/`ICMT` chunk
  carries the text "synthetic cadence 512 ticks/frame; header rate 44100 is a
  playback convention, not hardware or tick timing". The data chunk holds
  4 x floor(ticks/512) bytes: 40,960 bytes for the main run, 41,130 bytes for the
  whole file.
- **`video.bin`**: 17 x 143,360 bytes.
- **`run.json`**: schema_version, origin, profile, partition, ticks,
  advance_calls, drain_calls, audio, checkpoints and, for a lifecycle case,
  lifecycle.

The WAV header rate is a playback convention for ordinary players
(`wav_header_rate`). It is not hardware timing and not tick timing; the cadence
is the synthetic 512 ticks per frame.

The runner then writes `audio-digest.json` beside the main run's WAV. Its fields
are schema_version, image_sha256, profile, cadence (512, "synthetic policy"),
wav_bytes, header_rate (44100, "playback convention, not hardware or tick
timing"), frames, pcm_sha256, nonzero_frames, peak and checkpoints. Each
checkpoint row has name, tick, frame_id, segment_first_frame, segment_frames,
onset, peak, nonzero_frames, audio_sha256, video_sha256 and semantic_sha256.

A checkpoint's audio segment is the frames drained since the previous checkpoint.
The runner re-reads the file strictly and recomputes every field from the bytes on
disk, never from the consumer's counts; a difference fails as
`digest_mismatch:<field>`.

WAV parsing has one owner, `parse_wav`, and it alone emits `wav_truncated`. The
other parse codes stay distinct: `wav_trailing_bytes`, `wav_header:<field>`,
`wav_chunk_order`, `wav_icmt_text` and `wav_data_excess`. The classifier applies
three checks in order: the parse code, then `silent_guest`, then
`audio_vector_mismatch`.

### The four controls

Each control runs once and must fail with its exact code. A different code is
refused as `wrong_control_predicate:<code>`, and an accepted mutation as
`mutation_accepted:<code>`. One harness self-test at startup shows both refusals.

| Control | Input | Exact code |
|---|---|---|
| wrong sample | one bit flipped in collect frame 17, left channel | `audio_vector_mismatch:2:3093:L` |
| truncation | a header-consistent copy 3 frames short (parse rule 4), and a 6-byte cut (rule 1) | `wav_truncated` |
| consumer stops draining | `--control no-drain`: advance preflight refuses call 33 after 131,072 consumed ticks with 256 frames pending; one drain returns frame id 0 and the next advance succeeds | `fifo_full` |
| silent guest | the unmodified v1.2 image on profile 5 (all counted zeros) | `silent_guest` |

`fifo_full` shows that a consumer that stops draining is refused and reports it.
It is a consumer-detection control, not a core overflow: the advance preflight
keeps the FIFO from overflowing.

## Partitions and preservation (D-03, D-08)

**Partitions.** The fork runs twice from a fresh instance, both draining after
every advance:

- regular: 4096-tick advances, 1,280 calls;
- irregular: repeating chunks of 1/17/997/4096/211 ticks, 4,984 calls.

At all 17 checkpoints, the two runs give equal audio, video and semantic digests,
frame ids and work totals, and their PCM bytes are identical (`partition_mismatch:<checkpoint>:<kind>`).

**Preservation.** The unmodified v1.2 image runs the same schedule on profiles 4
and 5:

- Profile 4 equals profile 5 on all eight words, frame ids, video and work.
- The fork equals v1.2 on words 0-6, frame ids, video and work.
- Every v1.2 profile-5 audio frame is a counted zero. This doubles as the
  silent-guest control.

## Lifecycle (D-08)

A separate schedule presses Left at 600,000 and A at 800,000 and ends at 900,000.
On the fresh reference run, the collect cue sounds frames 1567-1662, which is
onset 5. There are three cases:

- `reset_during@810000`
- `reset_ended@880000`
- `reload_during@810000`

A fourth case, `reload_ended@880000`, ran through 17-04. Plan 17-05 dropped it
under the D-11 consolidation rule after the first sanitizer ctest stage measured
above 45 s. It was the most redundant case: reload shares reset's clearing
helper (below), and `reset_ended` keeps the ENDED state.

Each case does the same thing:

1. **Before the operation:** the consumer records the interrupted state. That
   state must match the case's name. The consumer drains after every advance
   except the last one before the operation, so that advance's 6 frames are
   still pending. The pending count is the frames produced at 512 ticks per
   frame minus the frames drained. The core refuses a read of 5 frames with
   `VS_LIMIT_EXCEEDED`, and a refused read keeps the FIFO, so at least 6 frames
   are pending. At 810,000 the run has drained 1,576 frames, 9 of them nonzero
   and the last one nonzero. At 880,000 it has drained 1,712 frames, all 96 cue
   frames have played and the last frame is zero. Both times slot 8 +00 reads
   0x0800 (KYONB=1).
2. **The operation:** `vs_instance_reset` then a load, or `vs_instance_load_direct`
   alone.
3. **After the operation:** all 512 KiB of sound RAM and the 0xEE4 guest-view
   register bytes read zero (`sound_ram_zero`, `registers_zero`), and a drain
   returns 0 frames from frame id 0, so the pending frames were dropped.
4. **The rerun** equals the fresh reference byte for byte.

Failure codes are `stale_state:<case>:<field>`, `lifecycle_mismatch:<case>:<kind>`
and `lifecycle_precondition:<case>:<field>`.

These cases have two limits:

- **Sensitivity.** They cannot detect a surviving ENDED slot, because the guest's
  own key-off KYONEX clears it before every key-on. That covers slot-internal
  state: play position, the ended flag and the latched KYONB. They also cannot
  detect a surviving init gate or MVOL. `registers_zero` reads the guest view, in
  which +400 and the common words always read 0. The reruns cannot show them
  either: with the init gate still set, the boot's 0x0200 store takes the MVOL
  path and sets MVOL to 0, which has the same effect as initialization.
  Surviving sound RAM, slot register words or pending frames are still caught by
  `sound_ram_zero`, `registers_zero` and the drain. The Phase 16
  `audio_access_contract` `stale_state` case covers the init gate, sound RAM, the
  guest-view registers and the FIFO: after its reset or load, sound RAM and the
  registers read zero, a drain returns 0 frames from id 0, and its probe must
  fault AUDIO_UNINITIALIZED. It does not cover slot-internal state. Its slot is
  PLAYING, and its probe faults at tick 2, before any frame renders.
  Slot-internal state has a designed check, `audio_fault_contract`
  `slot_state_cleared`. It starts from slot 6 ENDED with KYONB 1, and from slot
  17 PLAYING. In both, the init gate is set, MVOL is 15, 8 frames are pending,
  produced is 8 and the carry is 37. After `vs_instance_reset` and after
  `vs_instance_load_direct`, every `vs_scsp_slot` must be zero and IDLE, every
  slot register word zero, and the init gate, MVOL, FIFO count, carry and
  produced counter cleared. 32 skip-clear controls, each restoring one field,
  must be rejected. The case restores, at the engine level, the
  reload-after-ENDED cell that the D-11 consolidation dropped from the runner.
- **Reload is not independent of reset.** `vs_instance_load_direct` calls the same
  `clear_execution_state` helper as `vs_instance_reset`. The reload case exercises
  the load entry point, not a second clearing mechanism.

## Diagnostic absence and no recognition (D-09)

**Absence.** The Phase 16 diagnostic cues are absent from the game:

- No 16-word run of the diagnostic tables (81 runs) appears in the 352 game table
  words (`diagnostic_table_present`).
- Slots 8-10 and SA bytes 0x1000-0x12BF are disjoint from the diagnostic's slots
  and sample addresses (`diagnostic_slot_overlap`).
- The slot 0/1 words read zero at all 49 checkpoints of the 7 fork runs
  (`diagnostic_slot_touched:<run>:<checkpoint>`).

**No recognition.** Two behavioral controls show that the engine follows the
guest's bytes and registers, not the fixture's identity:

- **The patched-table run.** The collect table bytes are negated in a temporary
  copy of the image, which then runs the lifecycle schedule. The run plays the
  oracle's render of the replaced bytes at the reference onset. Words, frame ids,
  video and work equal the reference; only the audio differs
  (`recognition_patched_mismatch`).
- **The host-scripted register replay through `audio_slot_player --script`.**
  A host-authored script of each cue's register writes is compiled by
  `audio_slot_player --script` into a generated SH-2 store program, and
  `vs_instance_load_direct` loads it. It is a different guest program making the
  same register writes. Each replay must equal both the slot oracle's simulation
  and the game oracle's render; the key-on frames are collect 0, win 1 and
  replay 0. This shows engine independence from the fork's image identity. The
  generated program is not a second hand-written game: it has no game logic,
  input or video, only the stores, the branches over its literal pools and a final
  idle loop.

The src scan is a lint, not proof. It lowercases `src/*.c` and `src/*.h` and
refuses the fixture name, "four-cell", the cue-record address, the cue-table
symbol, the cue magic and any 64-hex-digit run
(`src_fixture_reference:<file>:<token>`). A core could still recognize the fixture
without naming it, so no-recognition rests on the two behavioral controls.

## Retrigger and scripted preempt

The guest has no in-guest preempt pair (research C1). After a trigger, the guest
does not poll input again for about 146k ticks, so every earlier cue has ENDED
before the next trigger. The in-guest case is therefore retrigger after ENDED on
slot 8, at steps 2 and 7 and again at step 15.

Preemption is shown by a scripted control instead, built from the same register
sets. It is a 192-op player script. Collect keys on at player frame 1. Sounding
frames are counted from 0 at the first collect frame:

- Sounding frames 0-19 are collect.
- The key-off triple and the replay key-on both land in sounding frame 20, which
  is player frame 21. The runner asserts both KYONEX stores fall in that frame.

The result equals the slot oracle. Shifting the expectation by one frame fails
as `preempt_control_mismatch:21`.

## Oracle self-check

`audio_oracle_self_check` runs both oracle self-checks, the game oracle's
hand-worked literals and the slot oracle's, and requires each exact PASS line. It
class-checks every record row that the slot cases and the game oracle cite (36
rows over 238 citations). It also requires the game render of each cue to equal
the slot oracle's simulation of the same register writes. This closes Phase 16
IN-04.

## Running it

```sh
cmake -S . -B build/audio-headless -DVS_ENABLE_APPKIT=OFF -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/audio-headless
ctest --test-dir build/audio-headless -N --fixture-exclude-any '.*' -R '^(original_audio_game_contract|audio_oracle_self_check)$'
ctest --test-dir build/audio-headless --output-on-failure --no-tests=error --fixture-exclude-any '.*' -R '^(original_audio_game_contract|audio_oracle_self_check)$'
```

Neither test has a CTest fixture property. Evidence is written under
`build/audio-headless/evidence/audio-four-cell-game/`, with one directory per run:
`main`, `irregular`, `baseline-p4`, `baseline-p5`, `fifo-control`,
`lifecycle-reference`, the three `lifecycle-<case>` runs and `patched-table`.

## Claim limit

The checks are software predicates. They show agreement with the project's
recorded policy and its two project-authored oracles. They do not show audibility,
absolute level, hardware timing (including 44.1 kHz output timing), DAC output or
sound-CPU behavior. The onsets are observations of this core, not predictions.

## Deferred to Phase 18 (D-12)

- the installed or relocated consumer;
- AppKit host playback;
- any `src/headless.c` audio flag;
- weights for TL bits 0-3, which stay typed faults (`tl_low_bits`).

Phase 18 also owns the canonical native `scripts/check.py` run and its 58 s
deadline. The two Phase 17 CTests are in its REQUIRED set.

## Phase 18 status

The deferral list above is kept as history. In Phase 18:

- the installed/relocated consumer is `tests/installed/audio_consumer.c`, run by
  the `installed_consumer` route and accepted by `installed_audio_contract`,
  which ties its PCM digest to this game's `audio-digest.json`;
- AppKit host playback is observed offline and in the background by
  `appkit_audio_smoke`; the live path is owner-optional and unobserved;
- there is still no `src/headless.c` audio flag (still deferred);
- TL bits 0-3 stay typed faults (`tl_low_bits`).

`host_audio_sink_contract`, `appkit_audio_smoke` and `installed_audio_contract`
join the canonical `scripts/check.py` REQUIRED set, under the unchanged 58 s
deadline.
