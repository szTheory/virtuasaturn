#!/usr/bin/env python3
"""Bounded RGB555-capture to P6-PPM presentation converter (Phase 37, Plan 02).

Converts the original indexed guest fixture's captured 143,360-byte big-endian
RGB555 frame (bit 15 clear) into the pinned 215,055-byte P6 PPM presentation
artifact. The output must resolve under the repository build/ tree; the artifact
is build-local, git-ignored and untracked. This is presentation only: it makes
no correctness or release claim and never touches src/ or include/.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import sys
import tempfile

sys.dont_write_bytecode = True

WIDTH = 320
HEIGHT = 224
FRAME_BYTES = 143360
PIXEL_BYTES = WIDTH * HEIGHT * 3
TOTAL_BYTES = 15 + PIXEL_BYTES
HEADER = b"P6\n320 224\n255\n"

REPO_ROOT = Path(__file__).resolve().parents[1]
BUILD_ROOT = REPO_ROOT / "build"


class ConversionError(Exception):
    """A typed presentation-conversion refusal."""


def require(condition, code):
    if not condition:
        raise ConversionError(code)


def read_capture(capture):
    """Read exactly FRAME_BYTES from a regular, non-symlink file, bounded."""
    require(not capture.is_symlink(), "capture_symlink")
    require(capture.is_file(), "capture_regular")
    with capture.open("rb") as handle:
        data = handle.read(FRAME_BYTES + 1)
    require(len(data) == FRAME_BYTES, "capture_size")
    return data


def convert(capture, out):
    """Convert one RGB555 capture to the pinned P6 PPM under the build tree."""
    capture = Path(capture)
    out = Path(out)
    require(not capture.is_symlink(), "capture_symlink")
    capture_resolved = capture.resolve()
    require(capture_resolved.is_file(), "capture_regular")
    require(not out.is_symlink(), "out_symlink")
    out_resolved = out.resolve()
    require(out_resolved.is_relative_to(BUILD_ROOT), "out_outside_build")

    data = read_capture(capture_resolved)
    payload = bytearray(PIXEL_BYTES)
    for pixel in range(WIDTH * HEIGHT):
        word = (data[pixel * 2] << 8) | data[pixel * 2 + 1]
        require((word & 0x8000) == 0, "bit15_set")
        r5 = word & 0x1f
        g5 = (word >> 5) & 0x1f
        b5 = (word >> 10) & 0x1f
        payload[pixel * 3] = (r5 << 3) | (r5 >> 2)
        payload[pixel * 3 + 1] = (g5 << 3) | (g5 >> 2)
        payload[pixel * 3 + 2] = (b5 << 3) | (b5 >> 2)

    out_resolved.parent.mkdir(parents=True, exist_ok=True)
    descriptor, temporary = tempfile.mkstemp(prefix=".indexed-frame-", dir=out_resolved.parent)
    try:
        with os.fdopen(descriptor, "wb") as handle:
            handle.write(HEADER)
            handle.write(payload)
        os.replace(temporary, out_resolved)
    except BaseException:
        try:
            os.unlink(temporary)
        except OSError:
            pass
        raise

    # Report the artifact actually on disk, not the intended bytes: a write or
    # replace anomaly that still reaches here must not print a passing digest
    # and size for a file that does not match them.
    with out_resolved.open("rb") as handle:
        written = handle.read(TOTAL_BYTES + 1)
    require(len(written) == TOTAL_BYTES, "out_size")
    digest = hashlib.sha256(written).hexdigest()
    record = {
        "status": "pass",
        "capture": str(capture_resolved),
        "out": str(out_resolved),
        "bytes": len(written),
        "sha256": digest,
    }
    print(json.dumps(record, sort_keys=True))
    return record


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--capture", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args(argv)
    try:
        convert(args.capture, args.out)
    except (ConversionError, OSError) as error:
        print(json.dumps({"status": "fail", "detail": str(error)}, sort_keys=True))
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
