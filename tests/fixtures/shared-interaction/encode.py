#!/usr/bin/env python3
"""Encode the original bounded annotated .word/.long/.org listing, no assembler."""
import argparse
import os
from pathlib import Path
import re
import sys
import tempfile


def encode(source):
    with source.open("rb") as stream:
        data = stream.read(65537)
    if len(data) > 65536:
        raise ValueError("source_limit")
    image = bytearray()
    for line in data.decode("utf-8", "strict").splitlines():
        text = line.split("#", 1)[0].strip()
        if not text:
            continue
        match = re.fullmatch(r"\.(word|long|org)\s+(0x[0-9a-fA-F]+|[0-9]+)", text)
        if match is None:
            raise ValueError("unsupported_directive")
        directive, number = match.groups()
        value = int(number, 16 if number.startswith("0x") else 10)
        if directive == "org":
            if value < len(image) or value > 4096 or value % 2:
                raise ValueError("overlap_or_image_limit")
            image.extend(bytes(value - len(image)))
        else:
            width = 2 if directive == "word" else 4
            if value >= 1 << (width * 8) or len(image) % width:
                raise ValueError("value_or_alignment")
            if len(image) + width > 4096:
                raise ValueError("image_limit")
            image.extend(value.to_bytes(width, "big"))
    if not image:
        raise ValueError("empty_image")
    return bytes(image)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, default=Path(__file__).with_name("program.s"))
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    try:
        source = args.source.resolve(strict=True)
        output = args.output.resolve()
        if output == source or (output.exists() and output.samefile(source)):
            raise ValueError("source_output_alias")
        image = encode(args.source)
        output.parent.mkdir(parents=True, exist_ok=True)
        temporary = None
        try:
            with tempfile.NamedTemporaryFile(dir=output.parent, prefix=".encode-", delete=False) as stream:
                temporary = Path(stream.name)
                stream.write(image)
            # Atomic replacement never truncates an existing source inode, even
            # if the destination is concurrently changed to a hard/symbolic link.
            os.replace(temporary, output)
        finally:
            if temporary is not None:
                temporary.unlink(missing_ok=True)
        print(f"wrote {len(image)} original diagnostic bytes")
        return 0
    except (OSError, UnicodeError, ValueError):
        print("shared-interaction encoder: invalid source or output", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
