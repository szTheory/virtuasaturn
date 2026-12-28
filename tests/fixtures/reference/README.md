# Reference synthetic state fixture

This directory holds the authored synthetic inputs for the opt-in reference
harness (Phase 74, BOOT-09). It contains no real BIOS, disc, savestate, owner
path or protected byte. The automated self-test uses only these synthetic
images; the private pinned-core capture is an opt-in owner step added by a
later plan.

## What it is

`state.py` is a Python-standard-library builder for a deterministic `MDFNSVST`
savestate. The framing follows the pinned core's documented container:

- a 32-byte header: `MDFNSVST`, eight reserved bytes, a little-endian u32
  version `0x00103201`, a little-endian u32 total length, eight reserved bytes;
- sections: a 32-byte NUL-padded ASCII name, a little-endian u32 body length and
  the body;
- fields: a one-byte name length, the ASCII name, a little-endian u32 payload
  size and the payload.

The builder emits `SH2-M` and `SH2-S` (an `R` field of 16 little-endian u32
registers, a `PC` u32 and a `CtrlRegs` field of `SR`, `GBR` and `VBR`), a `MAIN`
section with 1 MiB `WorkRAML` and `WorkRAMH` fields, and an `SCSP` section with a
512 KiB `RAM` field (262,144 little-endian u16 words). Optional `SMPC`, `CDB`,
`SCU` and `M68K` chunks are emitted only when their named fields are supplied.
The builder is deterministic and refuses an out-of-range length with a typed
`ValueError`.

`manifest.json` pins the generator and fixture digests, the expected
`SH2-M`/`SH2-S` `PC`/`SR`/`VBR`, the section and field names (including
`SCSP`/`RAM`), the guest-order WorkRAM digest for a fixture that writes guest
`0x11` at `0x06000000` and `0x22` at `0x06000001` (raw `22 11` at buffer offset
`0x100000`), the zero sound-RAM digest and one project-recipe frame hash.

## What it does not contain

No BIOS or firmware image, no disc image or sector bytes, no savestate produced
by a core, no owner path and no protected title content. The fixture is a
synthetic byte stream whose only purpose is to prove the decoder, the byte-order
conversion, the sampling grid and the capture protocol.

## Reproduce

From the repository root, build and decode the canonical fixture:

    python3 -I -c "import sys; sys.path.insert(0, 'tests/fixtures/reference'); \
        import state; d = state.state(pc=0x2B6, sr=0x0F0, vbr=0, \
        workram_low=b'\x00' * (1 << 20)); \
        assert d[:8] == b'MDFNSVST' and len(d) == int.from_bytes(d[20:24], 'little')"

Run the capture-protocol stub against a temporary directory:

    python3 -I tests/reference_stub.py --frames 3 --samples 1,2,3 --output "$(mktemp -d)"

Run the harness self-test and static check:

    python3 -I scripts/reference.py --self-test
    python3 -I scripts/reference.py --static-check

## Capture record schema

The stub writes, for each requested sample, a `state-<index>.bin` (a synthetic
`MDFNSVST`) and a `workram-<index>.bin` (the raw 2 MiB WorkRAM image). It prints
one small JSON object on stdout naming the written files and the sample count;
it writes no timestamp and no host path.

The harness extracts a capture whose samples carry guest numbers and digests
only, in a fixed order:

    index, tick, master_pc, master_sp, master_sr, master_vbr,
    slave_pc, slave_sp, slave_sr, slave_vbr, ipra, iprb, vcrwdt, icr,
    workram_low_sha256, workram_high_sha256, sound_ram_sha256,
    frame_hash, smpc_last_command, cd_last_command, smpc_ireg, cd_ctr_cd,
    scu_imask

`tick` is `index * 320512`, the project's model constant. It is a frame label,
not a measurement of reference guest time. The three digests cover the
guest-order WorkRAM low bank, WorkRAM high bank and sound RAM; `frame_hash`
reproduces the project's `hash_frame` recipe over the tick, master PC, SP
(`R[15]`), SR and the three guest-order regions. The raw regions never enter the
capture, and two fresh-process captures must be byte-identical.

## Private capture (`--run`)

`--run` resolves the descriptor, core, core digest and record from arguments or
the matching environment variables (`VS_RETAIL_DESCRIPTOR`,
`VS_REFERENCE_CORE`, `VS_REFERENCE_CORE_SHA256`); no path or digest is
hard-coded. It verifies the descriptor and the core digest before launching any
core, and the state version from the first serialized state's header bytes
16-19 (`0x00103201`). It loads the pinned core in two fresh child processes and
requires the two extracted captures to be byte-identical before writing the
first. Raw states stay in a temporary directory and are deleted.

The capture is one JSON object with `schema_version`, `core_version`,
`core_sha256` and `samples`. `schema_version` is 2. `--compare` and `--replay`
refuse any other value (`reference_record_stale`), so a capture made by an
older decoder has to be taken again. Each sample carries guest numbers and
digests only:

    index, tick, master_pc, master_sp, master_sr, master_vbr,
    slave_pc, slave_sp, slave_sr, slave_vbr, ipra, iprb, vcrwdt, icr,
    workram_low_sha256, workram_high_sha256, sound_ram_sha256,
    frame_hash, smpc_last_command, cd_last_command, smpc_ireg, cd_ctr_cd,
    scu_imask

WorkRAM comes from `retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM)` (2 MiB) and
sound RAM from the state's `SCSP` `RAM` field (262,144 u16 LE words, 512 KiB);
both are converted to guest byte order before hashing. Master and slave
registers come from the state's `SH2-M`/`SH2-S` sections by name. The `ipra`,
`iprb`, `vcrwdt` and `icr` fields are `null` when the pinned core's state does
not serialize them; the comparison then annotates the register rule as
unavailable instead of guessing a verdict. The slave PC is reference-only
evidence: the project `frames` sample records the master PC only.

The command state is read by the names the core saves, which are the variable
expression texts:

| Sample key | Section and field | Size | Value |
|------------|-------------------|------|-------|
| `smpc_last_command` | `SMPC` `OREG` | 32 bytes | the last byte, `OREG[31]` |
| `cd_last_command` | `CDB` `CTR.Command` | 1 byte | the byte |
| `smpc_ireg` | `SMPC` `IREG` | 7 bytes | hex string |
| `cd_ctr_cd` | `CDB` `CTR.CD` | 8 bytes | hex string, CR1 to CR4, each register high byte first |
| `scu_imask` | `SCU` `IMask` | 4 bytes | little-endian integer |

A field of any other size is a typed `state_field_command` refusal. A missing
section or field is never 0, because 0 is a command code: the stub capture
records `null`, and `--run` refuses it (`state_field_command_absent`). A
version 1 capture may carry 0 in both `*_last_command` columns whatever the
guest did, because an older decoder asked for names the core does not save, and
may hold `cd_ctr_cd` with the two bytes of each register swapped.

## Region (`--region`)

`--region` is a visible option that selects the core's region label. It defaults
to `Europe` and accepts `Europe`, `North America` and `Japan`. The same value
selects both the label passed to the core's `beetle_saturn_region` option and
the BIOS filename the parent renames the verified copy to: `Europe` and
`North America` use the existing Europe/US firmware name, and `Japan` uses the
core's region-specific name. The label and the BIOS filename are therefore
selected from one value and cannot disagree, so a `Japan` run cannot pass
`Japan` while the parent stages the Europe/US filename.

A label outside the map is a typed `region_unsupported` refusal, never a silent
wrong region, and the `Europe` default keeps an existing Europe run
byte-identical. The Japan label and the Japan firmware filename are external
facts confirmed against the pinned core on the first Japan run; each stays a
one-line map value.

## Comparison (`--compare`)

`--compare` reads a probe record and a reference capture with bounded reads. It
requires the probe record to carry a non-empty `frames` array
(`probe_frames_missing`) and the reference capture to carry a sample for every
index in `sample_grid(frames_observed, stop_tick)` (`reference_frames_missing`).
A reference sample that is compared must carry an integer in both
`*_last_command` columns (`reference_command_absent`); `--replay` applies the
same rule.

The grid is 1-based and uses the project's 1-based tick count: `stop_tick` is
the record's top-level `ticks` field (`last.total_ticks` in `src/retail.c`), and
the stop frame is `ceil(stop_tick / 320512)`, the same index the C stop-frame
sample uses. `first_fault.tick` is the 0-based diagnostic index (stored before
the advance loop increments it), so it is never used directly; a record without
`ticks` falls back to `first_fault.tick + 1`.
It emits one JSON object:

- `table` — one row per grid frame with the project and reference PC, SP, SR,
  the three region digests, the SMPC/CD last commands, the slave PC as
  reference-only evidence, and a boolean per observable;
- `first_divergent_frame` — the first grid frame whose project `frame_sha256`
  entry differs from the reference `frame_hash`, or where one side only changes
  an SMPC or CD command since the previous grid frame (the frame hash does not
  cover commands); the stop frame has no project frame hash, so its decomposed
  fields are the evidence;
- `observable` and `verdict`;
- `project_stop` — the project's own stop (kind, stage, pc, address, tick);
- `reference_first_divergence` — the first frame and observable where the
  reference differs from the project;
- `not_compared` — SMPC SR, OREG10 and OREG11, which the project record does
  not expose; the SMPC manual is their arbiter.

### Verdict rule

- PC differs with matching WorkRAM -> `wrongly_implemented`.
- WorkRAM differs in a region both models write with matching PC ->
  `wrongly_implemented`.
- A reference command is missing with matching PC/WorkRAM -> `not_implemented`.
- Any other one-sided command change with matching PC/WorkRAM ->
  `unclassified`, naming the command column.
- The project stop is at a register the reference also writes at the matching
  point (the frames the project reached, up to the stop frame) ->
  `not_implemented`.
- The project stop is at a register the reference never writes at the matching
  points -> `wrongly_implemented` upstream; the stop is a symptom.
- The reference capture does not carry the stop register (its field is null) ->
  `unclassified` with `register_unavailable:<name>`; the rule never guesses.
- If no sampled frame differs -> `no_divergence`; the operator must extend
  `--frames` rather than guess.
- A difference confined to the candidate fields (SP, SR) is `unclassified` and
  never decides.

The capture and the comparison contain guest numbers and digests only: no
timestamp, host path, raw state, WorkRAM contents or sector byte.

## Comparison record (`--compare-cross`)

`--compare-cross` reads two probe records with bounded reads (`--probe-record`
and `--probe-record-b`) and emits one JSON object that compares them as a peer
descriptor pair. Operator options name the sides: `--label-a`/`--label-b`
(default `a`/`b`), `--role-a`/`--role-b` (default `probe`) and `--claim`
(default `unknown`). It never treats either side as the baseline and never
records a descriptor, firmware or disc digest.

The record is emitted in the locked `CROSS_DISC_KEYS` order:

    schema_version, kind, claim, statement, descriptors, determinism,
    common_prefix, first_divergence, landmark, anchor_pc_match, post_anchor,
    progress, refusal

- `kind` is `cross_disc_prefix` and `schema_version` is `1`.
- `claim` is one of `CROSS_DISC_CLAIMS`: `unknown`, `prefix_equality`,
  `diverged` or `insufficient_evidence`. `statement` is the fixed sentence for
  that claim; every statement reads as prefix equality / disc-independence and
  none names a firmware-level cause. The fallback run records `unknown`.
  `--claim` accepts `unknown`, `prefix_equality` or `diverged`;
  `insufficient_evidence` is reserved for the refusal path and is refused on the
  normal comparison path.
- `descriptors` is exactly `{"a": {...}, "b": {...}}`; each side carries only
  `label` and `role` (non-empty operator strings, no `/` or `\`). The pair is
  the record's identity: no peer is named as the baseline and no digest
  identifies a side.
- `determinism` states `{"inputs": 2, "per_input_runs": 2}`. Each input is a
  probe record already produced by the two-run-identical `probe.py --run`; the
  comparison records the contract rather than re-running the probe.
- `common_prefix` compares reset identity (`reset_pc`, `reset_sp`), the
  discovery logs as first-touch sets (`on_chip`, `scu`, `vdp2`, `smpc`,
  `smpc_commands`, `cd`, `cd_commands`) and the common pre-anchor frames. Its
  `frames_compared` is an integer count; `equal` is true only when both runs
  reached a WorkRAM landmark, the reset identity matches, every first-touch set
  is equal and no compared frame differs. An absent landmark leaves the prefix
  undefined, so `equal` is false even when the reset identity and the
  first-touch sets match. The discovery logs are first-touch sets, never an
  ordered event stream.
- `first_divergence` is `null` or `{frame, observable, a, b}` — the first
  deciding observable with the two peer values, never a baseline.
- `landmark` is `{"a": ..., "b": ...}`; each side is `null` when the run never
  reached a WorkRAM PC. `anchor_pc_match` is `null` unless both anchors exist,
  then a boolean on the alias-masked PC.
- `post_anchor` is `null` in this mode; the bounded post-anchor window belongs
  to the replay path.
- `progress` carries the three separately-gated observations from
  `progress_observations` for each side (`boot_sector_valid`,
  `cd_command_observed`, `first_game_owned_frame`).
- `refusal` is `null` for a comparison, or a typed code on an
  `insufficient_evidence` record. Only an evidence refusal (an absent or
  malformed sample or landmark) emits such a record; an operator or schema error
  writes no record at all.

The record contains guest numbers, offsets, booleans and guest-memory digests
only: no firmware or disc byte, no protected-asset digest and no owner path.

## Replay record (`--replay-cross`)

`--replay-cross` reads the same two probe records (`--probe-record` and
`--probe-record-b`) and emits the same `CROSS_DISC_KEYS` record as
`--compare-cross`, with `post_anchor` populated by the bounded replay. It
accepts the same `--label-a`/`--label-b`, `--role-a`/`--role-b` and `--claim`
options and never treats either side as the baseline.

The bounded replay decides the common prefix only. It measures a window of
offsets 1 through 3 from each side's WorkRAM landmark and never reads past the
shorter record. A deciding post-anchor comparison requires both anchor phases
and PCs to match and a post-anchor sample to exist; otherwise the record names
the refusal instead of guessing a checkpoint table. The window never changes
`common_prefix.equal`, `first_divergence` or the claim.

`post_anchor` is one object:

- `decided` — true only when both anchors align and a post-anchor sample exists;
- `anchor_mismatch` — true when the two anchor PCs differ, with
  `anchor_pc_match` false;
- `anchor_pc_match` — a boolean when both anchors exist, otherwise null;
- `window_refusal` — a typed code when the window does not decide:
  `replay_window_missing:a` or `replay_window_missing:b` (no post-anchor
  sample on that side), `phase_mismatch` (one anchor is a frame boundary and the
  other is a mid-frame stop) or `landmark_missing` (either side never reached a
  WorkRAM PC);
- `first_mismatch` — null, or `{frame, observable, a, b}` for the first
  deciding post-anchor observable with the two peer values.

A missing WorkRAM landmark is not a refusal: `--replay-cross` emits the
claim-unknown common-prefix record with `post_anchor.window_refusal` of
`landmark_missing` and exits 0. The comparison schema is static-checked:
`CROSS_DISC_KEYS` and `CROSS_DISC_CLAIMS` are enforced in the source and every
key and claim value must appear in this README, so the next milestone can
consume the record mechanically. The replay record carries guest numbers,
offsets and booleans only — no protected value and no owner path.

## Evidence limits

This fixture is synthetic model evidence only. It is not Saturn hardware, boot
or timing evidence, and it makes no compatibility claim. The decoder and the
capture protocol are proven against authored bytes; the pinned core, the real
BIOS and the real disc are exercised only by the private owner run in a later
plan.
