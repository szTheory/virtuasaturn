#!/usr/bin/env python3
"""Deterministic capture-protocol stub for the reference harness self-test.

This module stands in for the pinned libretro core. It builds one synthetic
2 MiB WorkRAM image and, for each requested sample, writes a synthetic
`MDFNSVST` state and a copy of the WorkRAM image into an output directory. The
bytes are deterministic: no timestamp, host path or random value enters either
file or the small stdout summary.

It is importable and is also a CLI:

    python3 -I tests/reference_stub.py --frames N --samples 1,2,7 --output DIR

The module must not import `scripts/reference.py`; the harness launches it as a
child process through `tests/bounded_process.collect` and reads only the written
files and the JSON summary.
"""

from __future__ import annotations

import argparse
import json
import struct
import sys
from pathlib import Path

sys.dont_write_bytecode = True
FIXTURE_DIR = Path(__file__).resolve().parent / "fixtures" / "reference"
sys.path.insert(0, str(FIXTURE_DIR))

import state as fixture  # noqa: E402

WORKRAM_BYTES = 1 << 20
BASE_PC = 0x000002B6
SR = 0x0F0
VBR = 0
# Guest byte 0x11 at 0x06000000 and 0x22 at 0x06000001. The core stores 16-bit
# words host-native, so the raw high-bank buffer starts 22 11.
WORKRAM_PROBE = b"\x22\x11"
# The core names a saved field by its expression text, so these are the saved
# names. The values are synthetic; the SMPC command byte is the last OREG byte.
SMPC_FIELDS = {"OREG": bytes(31) + b"\x06",
               "IREG": b"\xa1\xa2\xa3\xa4\xa5\xa6\xa7", "SR": b"\x00"}
CDB_FIELDS = {"CTR.Command": b"\x01",
              # CR1-CR4, saved little-endian as the core does.
              "CTR.CD": struct.pack("<4H", 0xC1C2, 0xC3C4, 0xC5C6, 0xC7C8)}
SCU_FIELDS = {"IMask": b"\xbd\x3f\x00\x00"}


def build_workram() -> tuple[bytes, bytes]:
    """Return the raw 1 MiB low and high WorkRAM banks."""
    low = bytes(WORKRAM_BYTES)
    high = bytearray(WORKRAM_BYTES)
    high[0:2] = WORKRAM_PROBE
    return low, bytes(high)


def parse_samples(text: str) -> list[int]:
    values = []
    for part in text.split(","):
        part = part.strip()
        if not part:
            raise ValueError("empty sample")
        value = int(part, 10)
        if value < 1:
            raise ValueError("sample must be at least 1")
        values.append(value)
    if not values:
        raise ValueError("no samples")
    return sorted(set(values))


def write_capture(output_dir: Path, frames: int, samples: list[int]) -> dict:
    """Write one synthetic state and WorkRAM image per sample."""
    low, high = build_workram()
    workram = low + high
    files = []
    for index in samples:
        pc = BASE_PC + index
        state_bytes = fixture.state(pc=pc, sr=SR, vbr=VBR,
                                    workram_low=low, workram_high=high,
                                    smpc=SMPC_FIELDS, cdb=CDB_FIELDS,
                                    scu=SCU_FIELDS)
        state_name = "state-%d.bin" % index
        workram_name = "workram-%d.bin" % index
        (output_dir / state_name).write_bytes(state_bytes)
        (output_dir / workram_name).write_bytes(workram)
        files.extend([state_name, workram_name])
    return {"frames": frames, "samples": list(samples), "files": files,
            "sample_count": len(samples)}


def build_argument_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--frames", type=int, required=True,
                        help="number of frames the stub represents")
    parser.add_argument("--samples", required=True,
                        help="comma-separated frame indices to write")
    parser.add_argument("--output", type=Path, required=True,
                        help="directory for the state and WorkRAM files")
    return parser


def main(argv=None) -> int:
    parser = build_argument_parser()
    arguments = parser.parse_args(argv)
    if arguments.frames < 0:
        parser.error("--frames must be at least 0")
    try:
        samples = parse_samples(arguments.samples)
    except ValueError as error:
        parser.error(str(error))
    arguments.output.mkdir(parents=True, exist_ok=True)
    summary = write_capture(arguments.output, arguments.frames, samples)
    sys.stdout.write(json.dumps(summary, sort_keys=True, separators=(",", ":")) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
