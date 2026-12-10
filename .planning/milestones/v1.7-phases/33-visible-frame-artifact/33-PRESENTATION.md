# Phase 33: Visible frame artifact - presentation record

**Status:** Build-local headless observation, non-canonical
**Claim:** presentation, not correctness

The artifact is the earliest lawful human-visible result under the native-authority
and rights stops. It is presentation, not correctness: a matching frame proves only
what this software-model observation checked. It is not hardware truth, not a
compatibility claim, and not evidence for release.

## Run command

```sh
./scripts/check.sh --headless
# or the registered harness directly against a headless build tree:
python3 -B tests/headless_frame_record.py \
  --runner build/headless/virtuasaturn-headless \
  --contract build/headless/frame_artifact_contract \
  --fixture build/headless/fixtures/original-tile-game/program.bin \
  --audio-fixture build/headless/fixtures/audio-four-cell-game/program.bin \
  --work-dir build/headless
```

The CLI surface is build-tree-only:

```sh
build/headless/virtuasaturn-headless --frame IMAGE --profile 7 --ticks 1048576 \
  --out build/headless/evidence/frame-artifact/frame.ppm
build/headless/virtuasaturn-headless --frame IMAGE --profile 5 --ticks 5242880 \
  --wav build/headless/evidence/frame-artifact/audio.wav \
  --input-start 1048576 --input-step 262144 \
  --buttons 32,4,32,0,32,8,0,40,0,8,32,0,32,16,4,32
```

## Bounds and pinned rule

- PPM P6, 320x224, RGB24: 215,040-byte pixel payload; 215,055-byte total with the
  15-byte `P6\n320 224\n255\n` header. The sidecar records `stride` as the source
  RGB555 row stride (640 bytes) and `ppm_row_bytes` as the tightly packed P6 row
  (960 bytes = width*3), so a consumer cannot walk the P6 payload with the
  source stride.
- Sidecar JSON: at most 4,096 bytes.
- Optional WAV: S16 stereo at the existing 44,100 Hz host label, 44-byte canonical
  RIFF/WAVE header, `data` chunk at most 65,536 bytes.
- Tick budgets: 2,097,152 for the profile-6/7 PPM path; 8,388,608 for the profile-5
  WAV path. No existing deadline, tick cap or installed cap is raised.
- Pinned conversion: RGB555 bit 15 clear, B[14:10], G[9:5], R[4:0], with
  `c8 = (c5 << 3) | (c5 >> 2)` for each channel. The sidecar records
  `rgb555_to_8bit=bit_replication` and the rule string.
- The artifact stays under `build/`, is not installed or committed, is git-ignored
  and untracked, and makes no release claim. The sidecar records
  `presentation_only=true` and `release_claim=false`. The CLI refuses output
  paths that resolve to the input image (including a differently-spelled,
  symlinked or hardlinked name) or to each other; the registered harness
  enforces the build-tree confinement, git-ignored and untracked assertions.

## Controls

- `wrong-pixel`: flips exactly one PPM payload byte and requires the independent
  comparator to reject it (`wrong_pixel`, exit 1).
- `truncated-frame`: requires `VS_LIMIT_EXCEEDED` (4) for a one-byte-short copy
  capacity and rejects a 215,039-byte payload (`truncated_frame`, exit 1).
- `missing-frame`: requires `VS_NOT_READY` (6) for a copy before any advance
  (`missing_frame`, exit 1).
- Zero tick budget with `--out`: exits 1 with `frame_unavailable` and leaves no
  PPM or sidecar. A `--wav`-only run with zero ticks writes an empty 44-byte
  bounded header and exits 0; it makes no frame claim.

## Non-claims

- presentation, not correctness.
- No release claim; no correctness claim; no compatibility claim.
- Not installed, not committed, not published.

## Unobserved boundary

- Native/AppKit presentation and host audio output.
- Saturn hardware timing; the guest cadence is synthetic policy.
- Retail, firmware and disc boot.
- Other hosts and other host loads.
