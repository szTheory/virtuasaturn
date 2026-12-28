#!/usr/bin/env python3
"""Build a deterministic synthetic MDFNSVST savestate for the reference harness.

The framing matches the pinned core's documented state container: a 32-byte
header (`MDFNSVST`, eight reserved bytes, a little-endian u32 version, a
little-endian u32 total length and eight reserved bytes), then sections as a
32-byte NUL-padded ASCII name, a little-endian u32 body length and the body.
Fields inside a section are a one-byte name length, the ASCII name, a
little-endian u32 payload size and the payload.

The builder is deterministic: no timestamp, host path or random value enters
the emitted bytes. An out-of-range length raises a typed `ValueError`. The
fixture is synthetic model evidence only; it contains no BIOS, disc, savestate
or protected content.
"""

from __future__ import annotations

import struct

MAGIC = b"MDFNSVST"
VERSION = 0x00103201
HEADER_BYTES = 32
NAME_BYTES = 32
STATE_LIMIT = 16 * 1024 * 1024
SECTION_LIMIT = 8 * 1024 * 1024
FIELD_LIMIT = 4 * 1024 * 1024
WORKRAM_BYTES = 1 << 20
SOUND_RAM_BYTES = 512 * 1024
SOUND_RAM_WORDS = SOUND_RAM_BYTES // 2
REGISTER_COUNT = 16


def _ascii(name: str, limit: int) -> bytes:
    if not isinstance(name, str) or not name:
        raise ValueError("name must be a non-empty string")
    encoded = name.encode("ascii")
    if len(encoded) > limit:
        raise ValueError("name longer than %d bytes" % limit)
    return encoded


def field(name: str, payload: bytes) -> bytes:
    """Encode one field: u8 name length, ASCII name, u32 LE size, payload."""
    if not isinstance(payload, (bytes, bytearray)):
        raise ValueError("payload must be bytes")
    encoded = _ascii(name, 255)
    if len(payload) > FIELD_LIMIT:
        raise ValueError("field payload exceeds FIELD_LIMIT")
    return bytes([len(encoded)]) + encoded + struct.pack("<I", len(payload)) + bytes(payload)


def chunk(name: str, body: bytes) -> bytes:
    """Encode one section: 32-byte NUL-padded name, u32 LE length, body."""
    if not isinstance(body, (bytes, bytearray)):
        raise ValueError("body must be bytes")
    encoded = _ascii(name, NAME_BYTES)
    if len(body) > SECTION_LIMIT:
        raise ValueError("section body exceeds SECTION_LIMIT")
    return encoded.ljust(NAME_BYTES, b"\0") + struct.pack("<I", len(body)) + bytes(body)


def _region(name: str, data: bytes, size: int) -> bytes:
    if not isinstance(data, (bytes, bytearray)):
        raise ValueError("%s must be bytes" % name)
    if len(data) != size:
        raise ValueError("%s must be exactly %d bytes" % (name, size))
    return bytes(data)


def _u32(name: str, value: int) -> int:
    if not isinstance(value, int) or isinstance(value, bool):
        raise ValueError("%s must be an integer" % name)
    if not 0 <= value <= 0xFFFFFFFF:
        raise ValueError("%s outside the u32 range" % name)
    return value


def _cpu_body(registers: list[int], pc: int, sr: int, gbr: int, vbr: int,
              extra_fields: dict[str, bytes] | None = None) -> bytes:
    # R is 16 u32 LE registers; PC is one u32 LE; CtrlRegs is SR, GBR, VBR.
    body = (field("R", struct.pack("<%dI" % REGISTER_COUNT, *registers)) +
            field("PC", struct.pack("<I", pc)) +
            field("CtrlRegs", struct.pack("<III", sr, gbr, vbr)))
    for name, payload in (extra_fields or {}).items():
        body += field(name, payload)
    return body


def _optional_chunk(name: str, fields: dict[str, bytes] | None) -> bytes:
    if not fields:
        return b""
    if not isinstance(fields, dict):
        raise ValueError("%s fields must be a mapping" % name)
    body = b"".join(field(field_name, payload)
                    for field_name, payload in fields.items())
    return chunk(name, body)


def state(pc: int, sr: int, vbr: int, workram_low: bytes,
          workram_high: bytes | None = None, sound_ram: bytes | None = None,
          smpc: dict[str, bytes] | None = None,
          cdb: dict[str, bytes] | None = None,
          m68k: dict[str, bytes] | None = None,
          cpu_fields: dict[str, bytes] | None = None,
          scu: dict[str, bytes] | None = None) -> bytes:
    """Build one deterministic synthetic MDFNSVST state.

    `workram_low` and `workram_high` are the raw 1 MiB banks (16-bit-native on a
    little-endian host). `sound_ram` is the raw 512 KiB SCSP RAM image, stored
    as the `RAM` field of 262,144 u16 LE words. The optional SMPC, CDB, SCU and
    M68K chunks are emitted only when their named fields are supplied. `cpu_fields`
    adds named payloads (for example `VCRB`) to both CPU section bodies; it is
    omitted by default so the canonical fixture keeps its pinned digest.
    """
    low = _region("workram_low", workram_low, WORKRAM_BYTES)
    high = _region("workram_high",
                   bytes(WORKRAM_BYTES) if workram_high is None else workram_high,
                   WORKRAM_BYTES)
    sound = _region("sound_ram",
                    bytes(SOUND_RAM_BYTES) if sound_ram is None else sound_ram,
                    SOUND_RAM_BYTES)
    pc = _u32("pc", pc)
    sr = _u32("sr", sr)
    vbr = _u32("vbr", vbr)
    if cpu_fields is not None and not isinstance(cpu_fields, dict):
        raise ValueError("cpu_fields must be a mapping")

    # Both CPUs share the authored values; R stays zero, so SP (R[15]) is zero.
    registers = [0] * REGISTER_COUNT
    cpu = _cpu_body(registers, pc, sr, 0, vbr, cpu_fields)
    main = field("WorkRAML", low) + field("WorkRAMH", high)
    scsp = field("RAM", sound)

    payload = (chunk("SH2-M", cpu) +
               chunk("SH2-S", cpu) +
               chunk("MAIN", main) +
               chunk("SCSP", scsp) +
               _optional_chunk("SMPC", smpc) +
               _optional_chunk("CDB", cdb) +
               _optional_chunk("SCU", scu) +
               _optional_chunk("M68K", m68k))
    total = HEADER_BYTES + len(payload)
    if total > STATE_LIMIT:
        raise ValueError("state exceeds STATE_LIMIT")
    header = (MAGIC + b"\0" * 8 + struct.pack("<I", VERSION) +
              struct.pack("<I", total) + b"\0" * 8)
    return header + payload
