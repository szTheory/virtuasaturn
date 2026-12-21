# Retail probe synthetic fixture

This directory holds the authored synthetic inputs for the private retail boot
probe (Phase 69, BOOT-01/BOOT-03). It contains no real BIOS, firmware, retail
disc, owner path or protected title content. The automated checks use only these
synthetic images; the real-asset run is an opt-in owner step described below.

## What it is

`encode.py` is a Python-standard-library encoder for a small reviewed SH-2
subset: `RESET_PC`, `RESET_SP`, `ORG`, `MOV #imm,Rn`, `MOV.L @Rm,Rn`, `BRA`,
`NOP` and `SLEEP`. It always writes exactly 524288 bytes (512 KiB), big-endian,
and rejects malformed operands, duplicate words and oversize output. A digest
proves identity only; it does not prove rights or instruction correctness.

Three authored programs exercise the probe:

- `program.s` — the reset vector points at `0x00000100`; `MOV #-76,R0` then
  `MOV.L @R0,R1` reads `0xFFFFFFB4`, an unmodelled high-half offset inside the
  on-chip window, so the first typed fault is `data_range` at the `on_chip`
  stage, tick 1. The trailing `SLEEP` lets a discovery run stall cleanly after
  the read (refused in normal mode, stubbed and listed under `--trace-on-chip`).
- `stall-bios.s` — `NOP` then `SLEEP` waits for an interrupt that never
  arrives, so the bounded loop stops with `pending_device` `interrupt`.
- `budget-bios.s` — `BRA -2` loops without faulting or sleeping; the
  descriptor's `max_frames` budget stops the loop, records
  `pending_device` `frame_budget` and hashes each observed frame boundary.

`manifest.json` pins the source and generated SHA-256 values, the reset PC/SP,
and the measured first-fault, stall and budget observations.

## Reproduce

From the repository root, encode an image for inspection:

    python3 -I tests/fixtures/retail-probe/encode.py \
        --source tests/fixtures/retail-probe/program.s \
        --output build/probe/retail-probe/program.bin

Build the opt-in probe and run the synthetic self-test (the self-test writes its
own 2352-byte bin, one-track cue and descriptor under a temporary directory):

    cmake -S . -B build/probe -DVS_ENABLE_RETAIL_PROBE=ON
    cmake --build build/probe --target virtuasaturn-probe
    python3 -I scripts/probe.py --self-test --probe build/probe/virtuasaturn-probe

The static exclusion check is quick and runs no probe:

    python3 -I scripts/probe.py --static-check

## Record schema

The probe emits one JSON object with a fixed key order:

    schema_version, profile, descriptor_sha256, reset_pc, reset_sp, outcome,
    first_fault, stall, frame_sha256, frames_observed, ticks_per_frame, ticks,
    instructions

`first_fault` carries `kind`, `stage`, `pc`, `address` and `tick`; `stall`
carries `last_pc`, `pending_device` and `tick`; each `frame_sha256` entry carries
`frame` and `sha256`. There are no timestamps, paths, byte dumps or host data,
and two runs with the same inputs must be byte-identical.

Normal mode always emits exactly these 13 keys in this order. `--trace-on-chip`
is opt-in and append-only: after `instructions` it adds `"discovery":true` and
eleven keys — `on_chip`, `scu`, `vdp2`, `smpc`, `smpc_commands`, `cd`,
`cd_commands`, `cd_boot`, `cpus`, `frames` and `first_game_owned_frame`, in
that order — before the closing brace. The `on_chip`, `scu`, `vdp2`, `smpc` and
`cd` arrays hold `{tick, pc, address, width, write}` entries in first-occurrence
order; `smpc_commands` holds `{tick, pc, command, ireg}` entries, where `ireg`
is the seven-byte IREG0-6 snapshot taken at the COMREG write; `cd_commands`
holds `{tick, pc, command, cr, status, refusal}` entries, where `cr` is the four
CR1-CR4 values; and `cd_boot` holds `fad`, `valid`, `load_pc`, `entry_pc`,
`first_command` and `first_command_tick`. `first_command` and
`first_command_tick` are `null` until the CD command log is non-empty;
`first_game_owned_frame` is `null` unless `cd_boot.valid` is true and an
alias-masked frame PC is in WorkRAM high (`0x06000000`-`0x060FFFFF`). Every list
is bounded to 256 distinct tuples; the 257th distinct tuple in any list is a
typed `data_range` refusal, never unbounded growth. Two discovery runs are also
byte-identical.

Each access list names every distinct in-window access, modelled or unmodelled.
The stub (a read stores 0, a write is ignored) applies only to unmodelled
offsets; a modelled register still answers normally, even when its list is full.
A wrong-width or read-only access to a modelled register stays a typed refusal in
both modes and is still recorded. The command logs name every COMREG write or
CR4-triggered CD command, accepted or refused, deduplicated on the
command/parameter tuple, so an unknown or busy command appears even though the
write is refused. A command accepted at the trigger but refused at completion
(unknown opcode, missing TOC or source, or the MPEG path) rewrites its entry
with the completion's refusal code and raises a typed `data_range` fault at the
CR4 register, so a refused command is never recorded as accepted. A new tuple on
a full command log is refused before the CR4
write latches or triggers anything. `cd_boot` is a discovery-only measurement
(FAD 150, the `SEGA SEGASATURN ` magic validity, the load/entry PC and the first
CD command tick/byte), and the top-level `first_game_owned_frame` names the
first validated-boot frame in WorkRAM high; both carry no sector byte or host
path. Normal mode keeps the typed refusal for
every unmodelled on-chip, SCU, VDP2, SMPC or CD offset, so a discovery record
can never be mistaken for a faithful run.

## Descriptor keys

The descriptor is JSON and is read with a 1 MiB bound. Two shapes are accepted
and normalised to the same canonical dict before the digest gate, so there is
one parser and one gate:

- **Driver shape** — the top-level form used by the synthetic self-test:
  - `schema_version`: `1`
  - `max_frames`: integer `1..4096`
  - `start`: `"reset"`
  - `stop_on_first_fault`: `true`
  - `bios.sha256`: 64 lowercase hex characters
  - `bios.size`: `524288`
  - `disc.bin_sha256`: 64 lowercase hex characters
  - `disc.sector_bytes`: `2352`

- **Owner shape** — the owner's private descriptor, accepted without a derived
  copy:
  - `probe.max_frames`, `probe.start`, `probe.stop_on_first_fault`
  - `firmware.sha256`, `firmware.bytes`
  - `media.bin_sha256`, `media.sector_size`, and `media.track_count` (or
    `media.tracks` as an integer or a list whose length is the track count)

The owner shape may omit `schema_version`; it defaults to `1`. It **must**
supply `media.bin_sha256`, the digest of the cue's bin. A missing value is a
typed `descriptor_disc_bin_sha256` refusal and a wrong value is
`digest_mismatch disc`; neither launches the probe. The private edit is one
line inside the owner descriptor's `media` object:

    "bin_sha256": "<sha256 of the cue's bin>"

This gates the bin the probe reads, not the source CHD. The BIOS and disc digest
gates are unchanged for both shapes.

Optional keys: `disc.tracks` (must equal the parsed cue track count) and
`never_record` (accepted; the probe record already carries no raw bytes). Unknown
keys are ignored. A missing or wrong-typed key is a typed refusal and the probe
is not launched.

## Digest gate and evidence limits

`scripts/probe.py` verifies the descriptor, the BIOS and the disc bin on the host
with `hashlib.sha256` before any probe launch. The cue is parsed for exactly one
`FILE` and its `TRACK`/`INDEX 01` bounds; every index LBA must lie inside the
bin. The parsed track types and start LBAs are passed to the probe as repeated
`--track MODE1:LBA` / `--track AUDIO:LBA` arguments together with `--disc` (the
verified bin path).

The probe owns the disc descriptor: it opens the verified bin read-only, keeps
it open for the run and reads exactly 2352 bytes at `(fad - 150) * 2352` on
demand through the internal sector-source callback. The core never opens a file
and never sees the path. Only the data track is served; an audio-track FAD, an
out-of-range FAD and a missing or non-MODE1 sector are typed refusals that
commit no FIFO bytes or transfer counters. The 408-byte TOC is synthesized from
the cue's track table in the `cd_readTOC` layout (control/adr plus the 24-bit
big-endian FAD, first/last-track metadata and lead-out). The record carries no
sector bytes and no host path; it holds guest numbers, command bytes and status
only.

The real BIOS and disc are owner-staged private assets. They must never enter a
tracked artifact or public CI. The owner run is:

    VS_RETAIL_BIOS=<private BIOS> \
    VS_RETAIL_DISC=<private cue> \
    python3 -I scripts/probe.py --run \
        --descriptor <private descriptor> \
        --probe build/probe/virtuasaturn-probe \
        --record <private record path> \
        --trace-on-chip

`--trace-on-chip` is required for the Phase 73 discovery record: without it the
probe emits the normal 13-key record with no `cd`, `cd_commands` or `cd_boot`
evidence.

The record stays in the private planning area (or outside the repository); the
driver refuses a record path inside the public repository unless it is under
`.planning/`. No owner path is compiled in and none is written into the record.

This fixture is synthetic model evidence only. It is not Saturn hardware, boot
or timing evidence, and it makes no compatibility claim.
