#!/usr/bin/env python3
"""Encode the authored synthetic 512 KiB retail BIOS fixture.

The source is a small reviewed subset: three directives (RESET_PC, RESET_SP,
ORG) and a handful of SH-2 instructions (MOV, MOV.L, BRA, NOP, SLEEP). The
generated image is always exactly VS_RETAIL_BIOS_CAPACITY (524288) bytes,
big-endian, and contains no protected firmware or title content.
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

IMAGE_LIMIT = 524288
SOURCE_LIMIT = 64 * 1024
REGISTER = r"R(0|[1-9]|1[0-5])"
IMMEDIATE = r"#(-?(?:0|[1-9][0-9]*))"


def parse_hex(text: str, line_number: int) -> int:
    try:
        return int(text, 16)
    except ValueError:
        raise ValueError(f"line {line_number}: expected a hexadecimal number") from None


def encode_line(instruction: str, line_number: int) -> int:
    fixed = {
        "NOP": 0x0009,
        "SLEEP": 0x001B,
    }
    if instruction in fixed:
        return fixed[instruction]

    bra = re.fullmatch(r"BRA\s+(-?(?:0|[1-9][0-9]*))", instruction)
    if bra is not None:
        displacement = int(bra.group(1))
        if not -2048 <= displacement <= 2047:
            raise ValueError(f"line {line_number}: BRA displacement outside signed 12-bit range")
        return 0xA000 | (displacement & 0xFFF)

    patterns = (
        (rf"MOV\s+{IMMEDIATE}\s*,\s*{REGISTER}", "mov_imm"),
        (rf"MOV\.L\s+@{REGISTER}\s*,\s*{REGISTER}", "movl_load"),
    )

    for pattern, operation in patterns:
        match = re.fullmatch(pattern, instruction)
        if match is None:
            continue
        if operation == "mov_imm":
            immediate = int(match.group(1))
            register = int(match.group(2))
            if not -128 <= immediate <= 127:
                raise ValueError(f"line {line_number}: immediate outside signed 8-bit range")
            return 0xE000 | (register << 8) | (immediate & 0xFF)
        address_register = int(match.group(1))
        destination_register = int(match.group(2))
        return 0x6002 | (destination_register << 8) | (address_register << 4)

    raise ValueError(f"line {line_number}: unsupported instruction or malformed operands")


def put_word(image: bytearray, written: set[int], offset: int, word: int, line_number: int) -> None:
    if offset < 0 or offset + 2 > IMAGE_LIMIT:
        raise ValueError(f"line {line_number}: word at 0x{offset:x} is outside the image")
    if offset in written:
        raise ValueError(f"line {line_number}: duplicate offset 0x{offset:x}")
    image[offset:offset + 2] = word.to_bytes(2, byteorder="big")
    written.add(offset)


def put_long(image: bytearray, written: set[int], offset: int, value: int, line_number: int) -> None:
    if offset < 0 or offset + 4 > IMAGE_LIMIT:
        raise ValueError(f"line {line_number}: long at 0x{offset:x} is outside the image")
    for delta in (0, 2):
        if offset + delta in written:
            raise ValueError(f"line {line_number}: duplicate offset 0x{offset + delta:x}")
    image[offset:offset + 4] = value.to_bytes(4, byteorder="big")
    written.update((offset, offset + 2))


def encode(source_path: Path) -> bytes:
    with source_path.open("rb") as source_file:
        source_bytes = source_file.read(SOURCE_LIMIT + 1)
    if len(source_bytes) > SOURCE_LIMIT:
        raise ValueError(f"source exceeds {SOURCE_LIMIT} byte limit")
    text = source_bytes.decode("utf-8")

    image = bytearray(IMAGE_LIMIT)
    written: set[int] = set()
    reset_pc: int | None = None
    reset_sp: int | None = None
    origin: int | None = None
    instruction_count = 0

    for line_number, raw_line in enumerate(text.splitlines(), 1):
        line = raw_line.split(";", 1)[0].strip()
        if not line:
            continue
        parts = line.split()
        if parts[0] == "RESET_PC":
            if len(parts) != 2:
                raise ValueError(f"line {line_number}: RESET_PC takes one value")
            reset_pc = parse_hex(parts[1], line_number)
            if not 0 <= reset_pc <= 0xFFFFFFFF:
                raise ValueError(f"line {line_number}: RESET_PC outside 32-bit range")
            if reset_pc & 1:
                raise ValueError(f"line {line_number}: RESET_PC must be word aligned")
        elif parts[0] == "RESET_SP":
            if len(parts) != 2:
                raise ValueError(f"line {line_number}: RESET_SP takes one value")
            reset_sp = parse_hex(parts[1], line_number)
            if not 0 <= reset_sp <= 0xFFFFFFFF:
                raise ValueError(f"line {line_number}: RESET_SP outside 32-bit range")
        elif parts[0] == "ORG":
            if len(parts) != 2:
                raise ValueError(f"line {line_number}: ORG takes one value")
            origin = parse_hex(parts[1], line_number)
            if origin & 1:
                raise ValueError(f"line {line_number}: ORG must be word aligned")
        else:
            if origin is None:
                raise ValueError(f"line {line_number}: instruction before ORG")
            word = encode_line(line, line_number)
            put_word(image, written, origin, word, line_number)
            origin += 2
            instruction_count += 1

    if reset_pc is None or reset_sp is None:
        raise ValueError("source must define both RESET_PC and RESET_SP")
    if instruction_count == 0:
        raise ValueError("source contains no instructions")

    put_long(image, written, 0, reset_pc, 0)
    put_long(image, written, 4, reset_sp, 0)
    if len(image) != IMAGE_LIMIT:
        raise ValueError(f"encoded image must be exactly {IMAGE_LIMIT} bytes")
    return bytes(image)


def main() -> int:
    fixture_dir = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, default=fixture_dir / "program.s")
    output = parser.add_mutually_exclusive_group(required=True)
    output.add_argument("--output", type=Path, help="write generated bytes to this path")
    output.add_argument("--check", type=Path, help="compare generated bytes with this file")
    arguments = parser.parse_args()

    try:
        encoded = encode(arguments.source)
        if arguments.check is not None:
            if not arguments.check.is_file():
                raise ValueError(f"generated output is missing: {arguments.check}")
            with arguments.check.open("rb") as candidate_file:
                candidate = candidate_file.read(IMAGE_LIMIT + 1)
            if len(candidate) != IMAGE_LIMIT:
                raise ValueError(
                    f"candidate output must be exactly {IMAGE_LIMIT} bytes, got {len(candidate)}"
                )
            if candidate != encoded:
                raise ValueError(f"generated output differs from source: {arguments.check}")
            print(f"fixture encoding matches ({len(encoded)} bytes)")
        else:
            arguments.output.parent.mkdir(parents=True, exist_ok=True)
            arguments.output.write_bytes(encoded)
            print(f"wrote {len(encoded)} bytes")
    except (OSError, UnicodeError, ValueError) as error:
        print(f"encode.py: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
