# reference-16-frame.wav provenance

`reference-16-frame.wav` is the committed audio reference for the VirtuaSaturn
libretro core. The smoke test drives the same 16-frame input sequence through
the core one event per run and compares the submitted PCM against this file's
data chunk byte for byte.

## Identity

| Property | Value |
|----------|-------|
| Bytes | 33,708 |
| SHA-256 | `fc8a67f54fa09d3faa5597c9d516bbed2bc54ed290fe9af4aae374d0c680f4a5` |
| Header | 44-byte canonical RIFF/WAVE, PCM format 1, 2 channels, 16 bits |
| Header rate | 44,100 (playback label; see below) |
| Data chunk | 33,664 bytes = 8,416 interleaved S16 stereo frames |
| Source | `demo.vsimg` (SHA-256 `0fad450bc8dd9e90bd0aa6d5286a3db01edf69e2e4c2b76e58a460c36d05fa42`) |

The committed bytes are the raw output of the tracked headless writer, not
hand-edited. The CMake `libretro_smoke` registration re-checks this digest with
`file(SHA256 ...)` and fails configuration on a mismatch.

## Source and recipe

Generated once from the current tree with the tracked headless target:

```sh
./build/headless/virtuasaturn-headless \
  --frame tests/fixtures/audio-four-cell-game/demo.vsimg \
  --profile 5 --ticks 4308992 \
  --wav tests/fixtures/audio-four-cell-game/reference-16-frame.wav \
  --input-start 0 --input-step 269312 \
  --buttons 0,0,8,0,32,0,8,0,32,0,4,0,4,0,4,32
```

- `4308992 = 16 * 269312` synthetic ticks; each 269,312-tick run produces
  exactly 526 S16 stereo frames (269,312 / 512), so the run produces
  16 * 526 = 8,416 frames.
- The button list is 16 logical masks (Right=8, A=32, Left=4), one event per
  269,312-tick run at timestamps 0, 269312, ... 15 * 269312.
- Toolchain: the repository's pinned GNU toolchain and CMake build; the WAV
  writer is `write_frame_wav` in `src/headless.c`, which emits the canonical
  44-byte header followed by the machine's little-endian interleaved PCM.
- The PCM is the machine's own profile-5 samples, not a synthetic tone or a
  generated waveform. The headless run reports `presentation_only: true`.

## Rate label

The WAV header rate 44,100 is a playback convention for ordinary players, not
the core's output rate. The stream cadence is 512 synthetic ticks per frame and
the core declares `526 * fps` (about 31,470.58 Hz). The smoke comparison is
bit-exact on the PCM and performs no resampling; only the playback duration of
the same sample values differs between the two labels.

## Redistribution

The file is project-authored machine output derived from the project-authored
`demo.vsimg`. No SDK, firmware, retail disc, save, sound driver, sample or
third-party fixture content is included. It is licensed under Apache-2.0 (see
`LICENSE` and `NOTICE`). This statement is not legal clearance or proof of
ownership and grants no rights in third-party material.
