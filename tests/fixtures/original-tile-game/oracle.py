#!/usr/bin/env python3
"""Independent cell-plane oracle for the original profile-7 tile guest (Phase 30, plan 30-02).

This module is an independent reference generator. It is authored from the
model policy recorded in docs/tile-profile.md: the one-word PNT (palette
P[6:0], V/H flip, character C[14:0]), the 4bpp cell decode (32 bytes per
character, row-major, high nibble leftmost), the palette index
palette * 16 + dot, integer scroll over the 512x512 plane with modulo wrap,
and BGON bit 0 transparency. It imports only argparse, hashlib, json, pathlib
and sys, shares no code with the emulator, the contract or the runner, never
loads or runs any of them, and reads only the files named on its command line.

Every expected pixel is recomputed from the pinned input record with its own
address arithmetic; no renderer output supplies an expectation. --self-check
mutates one PNT table word and one cell row and requires the recomputed frame
to disagree with the unmutated baseline. The capture layout is 320x224
big-endian RGB555, 143360 bytes, bit 15 clear. This is a software-model
observation, not Saturn hardware evidence.
"""

import argparse
import hashlib
import json
import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
SCRIPT = "tests/fixtures/original-tile-game/oracle.py"
VECTORS = "tests/fixtures/original-tile-game/expected-vectors.json"

WIDTH, HEIGHT = 320, 224
PLANE = 512
FRAME_BYTES = WIDTH * HEIGHT * 2
FILE_LIMIT = 64 * 1024
LITERAL_ROWS = (0, 3, 7, 8, 100, 223)
PNT_ROWS, PNT_COLUMNS = 64, 64
CHARACTER_STRIDE = 0x20
CRAM_ENTRIES = 16
CAPTURE_FORMAT = "big-endian RGB555 with bit 15 clear"

# Pinned input record: the register tuple, one CRAM palette, the two authored
# 4bpp cells at characters 0x100/0x101 and the one-word PNT row 0.  The guest
# writes PNT cells 16..63 (alternating 0x0100/0x0101) and leaves cells 0..15
# zero, so only row 0 is non-zero.  These are authored literals, not outputs.
INPUT = {
    "registers": {"bgon": 0x0001, "pncn0": 0x8000, "scxin0": 0x0000, "scyin0": 0x0000},
    "cram": [0x0000, 0x001F, 0x7C00] + [0x0000] * 13,
    "cells": [
        {"character": 0x100, "words": [0x1111] * 16},
        {"character": 0x101, "words": [0x2222] * 16},
    ],
    "pnt": {
        "rows": PNT_ROWS,
        "columns": PNT_COLUMNS,
        "row0": [0] * 16 + [0x0100 if index % 2 == 0 else 0x0101 for index in range(48)],
    },
}


class OracleError(Exception):
    """A stated formula, policy or file precondition does not hold."""


def require(condition, code):
    if not condition:
        raise OracleError(code)


def is_int(value):
    return type(value) is int


def build_vram(cells):
    """A VRAM byte image with each 4bpp cell at character * 0x20, high byte first."""
    require(isinstance(cells, list) and cells, "cell_list")
    vram = bytearray(0x2040)  # through character 0x101's 32-byte cell
    for record in cells:
        require(isinstance(record, dict) and is_int(record.get("character")), "cell_record")
        character, words = record["character"], record.get("words")
        require(0 <= character < 0x8000, "cell_character")
        require(isinstance(words, list) and len(words) == 16 and
                all(is_int(word) and 0 <= word <= 0xFFFF for word in words), "cell_words")
        base = character * CHARACTER_STRIDE
        require(base + 32 <= len(vram), "cell_range")
        for index, word in enumerate(words):
            vram[base + 2 * index] = (word >> 8) & 0xFF
            vram[base + 2 * index + 1] = word & 0xFF
    return vram


def build_pnt(pnt):
    """A 64x64 one-word PNT byte table with the authored row 0 and zero elsewhere."""
    require(isinstance(pnt, dict), "pnt_record")
    rows, columns, row0 = pnt.get("rows"), pnt.get("columns"), pnt.get("row0")
    require(is_int(rows) and is_int(columns) and rows == PNT_ROWS and columns == PNT_COLUMNS,
            "pnt_shape")
    require(isinstance(row0, list) and len(row0) == columns and
            all(is_int(word) and 0 <= word <= 0xFFFF for word in row0), "pnt_row0")
    table = bytearray(rows * columns * 2)
    for index, word in enumerate(row0):
        table[2 * index] = (word >> 8) & 0xFF
        table[2 * index + 1] = word & 0xFF
    return table


def pnt_fields(word, pncn0):
    """(palette, hflip, vflip, character) of one one-word PNT entry (PNCN0 supplements)."""
    palette = ((word >> 12) & 0x0F) | (((pncn0 >> 5) & 0x07) << 4)
    hflip = (word >> 10) & 1
    vflip = (word >> 11) & 1
    character = (word & 0x03FF) | ((pncn0 & 0x001F) << 10)
    return palette, hflip, vflip, character


def load_plane(data):
    """(bgon, pncn0, cram, vram, pnt) for one input record, with shape and bound checks."""
    require(isinstance(data, dict), "frame_input")
    registers = data.get("registers")
    require(isinstance(registers, dict), "frame_registers")
    bgon, pncn0 = registers.get("bgon"), registers.get("pncn0")
    require(is_int(bgon) and 0 <= bgon <= 0xFFFF, "frame_bgon")
    require(is_int(pncn0) and 0 <= pncn0 <= 0xFFFF, "frame_pncn0")
    cram = data.get("cram")
    require(isinstance(cram, list) and len(cram) >= CRAM_ENTRIES and
            all(is_int(entry) and 0 <= entry <= 0xFFFF for entry in cram), "frame_cram")
    return bgon, pncn0, cram, build_vram(data.get("cells")), build_pnt(data.get("pnt"))


def plane_pixel(bgon, pncn0, cram, vram, pnt, px, py):
    """One plane dot: PNT cell (cy * 64 + cx), cell byte offset character * 0x20, nibble dot."""
    cx, cy, dx, dy = px >> 3, py >> 3, px & 7, py & 7
    offset = (cy * PNT_COLUMNS + cx) * 2
    word = (pnt[offset] << 8) | pnt[offset + 1]
    palette, hflip, vflip, character = pnt_fields(word, pncn0)
    if hflip:
        dx = 7 - dx
    if vflip:
        dy = 7 - dy
    cell_offset = character * CHARACTER_STRIDE + dy * 4 + (dx >> 2) * 2
    require(cell_offset + 2 <= len(vram), "cell_range")
    cell_word = (vram[cell_offset] << 8) | vram[cell_offset + 1]
    dot = (cell_word >> ((3 - (dx & 3)) * 4)) & 0x0F
    if (bgon & 1) and dot != 0:
        index = palette * 16 + dot
        require(index < len(cram), "cram_index")
        return cram[index] & 0x7FFF
    return 0


def plane_row(py, data=None):
    """The full 512-dot plane row at py & 511, independent of any 320-wide window."""
    require(is_int(py), "frame_row")
    bgon, pncn0, cram, vram, pnt = load_plane(INPUT if data is None else data)
    py &= PLANE - 1
    return [plane_pixel(bgon, pncn0, cram, vram, pnt, px, py) for px in range(PLANE)]


def compute_frame(scx, scy=0, data=None):
    """320x224 RGB555 words for integer scroll (scx, scy) over the 512x512 plane."""
    require(is_int(scx) and is_int(scy), "frame_scroll")
    bgon, pncn0, cram, vram, pnt = load_plane(INPUT if data is None else data)
    frame = []
    for y in range(HEIGHT):
        py = (scy + y) & (PLANE - 1)
        frame.append([plane_pixel(bgon, pncn0, cram, vram, pnt, (scx + x) & (PLANE - 1), py)
                      for x in range(WIDTH)])
    return frame


def frame_bytes(frame):
    """The 143360-byte big-endian RGB555 capture of one frame."""
    require(isinstance(frame, list) and len(frame) == HEIGHT and
            all(isinstance(row, list) and len(row) == WIDTH for row in frame), "frame_shape")
    return b"".join(word.to_bytes(2, "big") for row in frame for word in row)


def frame_sha256(frame):
    return hashlib.sha256(frame_bytes(frame)).hexdigest()


def dump_json(value, depth=0):
    """Deterministic JSON text: two-space indent, integer lists on one line."""
    pad = "  " * (depth + 1)
    end = "  " * depth
    if isinstance(value, dict):
        if not value:
            return "{}"
        items = [pad + json.dumps(key) + ": " + dump_json(item, depth + 1) for key, item in value.items()]
        return "{\n" + ",\n".join(items) + "\n" + end + "}"
    if isinstance(value, list):
        if not value:
            return "[]"
        if all(is_int(item) for item in value):
            return json.dumps(value)
        items = [pad + dump_json(item, depth + 1) for item in value]
        return "[\n" + ",\n".join(items) + "\n" + end + "]"
    return json.dumps(value)


def build_vectors():
    """Pinned input plus literal rows, digests and relations for SCX=0, 1 and 511."""
    frames = []
    for name, scx in (("frame0", 0), ("frame1", 1), ("frame511", 511)):
        frame = compute_frame(scx, 0)
        frames.append({
            "name": name,
            "scx": scx,
            "scy": 0,
            "sha256": frame_sha256(frame),
            "literal_rows": {str(y): frame[y] for y in LITERAL_ROWS},
        })
    return {
        "schema_version": 1,
        "fixture": "original-tile-game",
        "generator": SCRIPT,
        "model": ("independent cell-plane arithmetic from docs/tile-profile.md; "
                  "no emulator import and no renderer output"),
        "capture": {"width": WIDTH, "height": HEIGHT, "row_stride_bytes": WIDTH * 2,
                    "bytes": FRAME_BYTES, "pixel_format": CAPTURE_FORMAT},
        "input": INPUT,
        "frames": frames,
        "relations": {
            "shift": "frame1[x] == frame0[x+1] for x in 0..318 (one dot LEFT)",
            "wrap": ("frame511[x] == plane0[(511+x)&511] on the full 512-dot plane row, "
                     "so frame511[x] == frame0[x-1] for x in 1..319 and output x=1 reads plane dot 0"),
        },
        "mutation_control": {
            "pnt": {"path": "pnt.row0[16]", "original": INPUT["pnt"]["row0"][16],
                    "mutated": 0x0101, "expect": "frame0 differs at row 0 columns 128..135"},
            "cell": {"path": "cells[0].words[0]", "original": INPUT["cells"][0]["words"][0],
                     "mutated": 0x0000, "expect": "frame0 differs at row 0 columns 128..131"},
        },
    }


def vectors_text():
    return dump_json(build_vectors()) + "\n"


def read_bounded(path):
    with pathlib.Path(path).open("rb") as stream:
        data = stream.read(FILE_LIMIT + 1)
    require(len(data) <= FILE_LIMIT, "file_too_large")
    return data


def parse_json(data):
    def pairs(items):
        result = {}
        for key, item in items:
            require(key not in result, "duplicate_json_key")
            result[key] = item
        return result

    def constant(name):
        raise OracleError("non_finite_json_number:" + name)

    return json.loads(data.decode("utf-8", errors="strict"), object_pairs_hook=pairs,
                      parse_constant=constant)


def first_difference(committed, expected, path):
    """None when equal (types included), else the dotted path of the first difference."""
    if type(committed) is not type(expected):
        return path
    if isinstance(expected, dict):
        for key in list(expected) + [key for key in committed if key not in expected]:
            if key not in committed or key not in expected:
                return path + "." + key
            differing = first_difference(committed[key], expected[key], path + "." + key)
            if differing is not None:
                return differing
        return None
    if isinstance(expected, list):
        if len(committed) != len(expected):
            return path
        for index, (left, right) in enumerate(zip(committed, expected)):
            differing = first_difference(left, right, path + "." + str(index))
            if differing is not None:
                return differing
        return None
    return None if committed == expected else path


def check_vectors_file(path):
    """None when the file equals the regenerated vectors byte for byte, else the first difference."""
    data = read_bounded(path)
    differing = first_difference(parse_json(data), build_vectors(), "document")
    if differing is None and data != vectors_text().encode("utf-8"):
        differing = "serialization"
    return differing


# Self-check. Every literal below was worked out by hand from the formulas in
# docs/tile-profile.md; none is produced by calling the function under test, so
# an oracle regenerated together with its vectors cannot pass by agreeing with
# itself.

def check_literals():
    frame0 = compute_frame(0, 0)
    frame1 = compute_frame(1, 0)
    frame511 = compute_frame(511, 0)
    require(frame0[0][0] == 0x0000 and frame0[0][127] == 0x0000, "frame0_left")
    require(frame0[0][128] == 0x001F and frame0[0][135] == 0x001F, "frame0_red_run")
    require(frame0[0][136] == 0x7C00 and frame0[0][319] == 0x7C00, "frame0_blue_run")
    require(frame0[7][128] == 0x001F and frame0[8][128] == 0x0000, "frame0_rows")
    require(frame1[0][126] == 0x0000 and frame1[0][127] == 0x001F and
            frame1[0][319] == 0x001F, "frame1_rows")
    require(frame511[0][0] == 0x7C00 and frame511[0][1] == 0x0000 and
            frame511[0][129] == 0x001F, "frame511_wrap")


def check_shift():
    frame0 = compute_frame(0, 0)
    frame1 = compute_frame(1, 0)
    for y in range(HEIGHT):
        for x in range(WIDTH - 1):
            require(frame1[y][x] == frame0[y][x + 1], "shift_relation")


def check_wrap():
    frame0 = compute_frame(0, 0)
    frame511 = compute_frame(511, 0)
    for y in range(HEIGHT):
        plane = plane_row(y)
        for x in range(WIDTH):
            require(frame0[y][x] == plane[x], "plane_window")
            require(frame511[y][x] == plane[(511 + x) & (PLANE - 1)], "wrap_relation")
        for x in range(1, WIDTH):
            require(frame511[y][x] == frame0[y][x - 1], "wrap_window")


def check_input():
    require(INPUT["registers"]["bgon"] == 0x0001 and INPUT["registers"]["pncn0"] == 0x8000,
            "input_registers")
    require(INPUT["cram"][0] == 0x0000 and INPUT["cram"][1] == 0x001F and
            INPUT["cram"][2] == 0x7C00, "input_cram")
    require(INPUT["cells"][0]["character"] == 0x100 and
            INPUT["cells"][0]["words"] == [0x1111] * 16, "input_cell_0x100")
    require(INPUT["cells"][1]["character"] == 0x101 and
            INPUT["cells"][1]["words"] == [0x2222] * 16, "input_cell_0x101")
    require(INPUT["pnt"]["row0"][:16] == [0] * 16 and INPUT["pnt"]["row0"][16] == 0x0100 and
            INPUT["pnt"]["row0"][17] == 0x0101 and INPUT["pnt"]["row0"][63] == 0x0101,
            "input_pnt")


def copy_input():
    return {
        "registers": dict(INPUT["registers"]),
        "cram": list(INPUT["cram"]),
        "cells": [dict(record, words=list(record["words"])) for record in INPUT["cells"]],
        "pnt": {"rows": PNT_ROWS, "columns": PNT_COLUMNS, "row0": list(INPUT["pnt"]["row0"])},
    }


def check_mutation():
    baseline = compute_frame(0, 0)
    mutated_pnt = copy_input()
    mutated_pnt["pnt"]["row0"][16] = 0x0101
    changed = compute_frame(0, 0, mutated_pnt)
    require(changed != baseline, "mutation_pnt_no_disagreement")
    require(changed[0][128] == 0x7C00 and baseline[0][128] == 0x001F, "mutation_pnt_pixel")
    mutated_cell = copy_input()
    mutated_cell["cells"][0]["words"][0] = 0x0000
    changed = compute_frame(0, 0, mutated_cell)
    require(changed != baseline, "mutation_cell_no_disagreement")
    require(changed[0][128] == 0x0000 and baseline[0][128] == 0x001F, "mutation_cell_pixel")


def check_validation():
    for raw in (b'{"a":1,"a":2}', b'{"a":NaN}', b'{"a":Infinity}'):
        try:
            parse_json(raw)
        except OracleError:
            pass
        else:
            raise OracleError("json_validation_accepted")
    bad = copy_input()
    bad["cells"][0]["words"] = [0x1111] * 15
    try:
        compute_frame(0, 0, bad)
    except OracleError:
        pass
    else:
        raise OracleError("cell_shape_accepted")


def check_capture():
    require(FRAME_BYTES == 143360 and WIDTH * HEIGHT == 71680, "capture_size")
    data = frame_bytes(compute_frame(0, 0))
    require(len(data) == FRAME_BYTES, "capture_bytes")
    require(all(data[offset] & 0x80 == 0 for offset in range(0, len(data), 2)),
            "capture_bit15")


def self_check():
    checks = [("literals", check_literals), ("shift", check_shift), ("wrap", check_wrap),
              ("input", check_input), ("mutation", check_mutation), ("validation", check_validation),
              ("capture", check_capture)]
    print("TAP version 13")
    print("1.." + str(len(checks)))
    failed = 0
    for number, (name, check) in enumerate(checks, 1):
        try:
            check()
        except (OracleError, ValueError, KeyError, IndexError, TypeError) as error:
            failed += 1
            print("not ok " + str(number) + " - " + name)
            print("# " + type(error).__name__ + ": " + str(error))
        else:
            print("ok " + str(number) + " - " + name)
    print("# tile oracle self-check: " + ("PASS" if failed == 0 else "FAIL " + str(failed)))
    return 0 if failed == 0 else 1


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--emit-vectors", metavar="PATH", help="write the expected vectors")
    action.add_argument("--check-vectors", metavar="PATH", help="regenerate and compare the vectors")
    action.add_argument("--self-check", action="store_true", help="run the TAP self-check")
    args = parser.parse_args(argv)
    try:
        if args.self_check:
            return self_check()
        if args.emit_vectors:
            pathlib.Path(args.emit_vectors).write_text(vectors_text(), encoding="utf-8")
        elif args.check_vectors:
            differing = check_vectors_file(args.check_vectors)
            if differing is not None:
                print("vectors_mismatch:" + differing, file=sys.stderr)
                return 1
    except OracleError as error:
        print("oracle_error:" + str(error), file=sys.stderr)
        return 1
    except (OSError, UnicodeDecodeError, ValueError) as error:
        print("oracle_input_error:" + type(error).__name__, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
