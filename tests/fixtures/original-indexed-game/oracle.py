#!/usr/bin/env python3
"""Independent indexed/priority oracle for the original profile-8 guest (Phase 36, plan 36-02).

This module is an independent reference generator for the profile-8 indexed
sprite and NBG0 priority scene. It is authored from the frozen Phase 34 gate
rules: the one-word PNT (palette P[3:0], character C[9:0]), the 4bpp cell decode
(32 bytes per character, row-major, high nibble leftmost), the palette index
palette * 16 + dot, the 8x1 indexed sprite (two pixels per byte, high nibble
left, bank * 16 + code) and the per-pixel priority comparator. It imports only
argparse, hashlib, json, pathlib and sys, shares no code with the emulator, the
contract or the runner, never loads or runs any of them, and reads only the
files named on its command line.

Every expected pixel is recomputed from the pinned input record with its own
address arithmetic; no renderer output supplies an expectation. --self-check
mutates one PNT row word and one sprite source row word and requires the
recomputed frame to disagree with the unmutated baseline. The capture layout is
320x224 big-endian RGB555, 143360 bytes, bit 15 clear. This is a software-model
observation, not Saturn hardware evidence.
"""

import argparse
import hashlib
import json
import pathlib
import sys

SCRIPT = "tests/fixtures/original-indexed-game/oracle.py"

WIDTH, HEIGHT = 320, 224
PLANE = 512
FRAME_BYTES = WIDTH * HEIGHT * 2
FILE_LIMIT = 64 * 1024
LITERAL_ROWS = (0, 1, 100, 223)
PNT_ROWS, PNT_COLUMNS = 64, 64
CHARACTER_STRIDE = 0x20
CRAM_ENTRIES = 18
CAPTURE_FORMAT = "big-endian RGB555 with bit 15 clear"

# Pinned input record: the profile-8 register tuple, four CRAM entries, the
# authored 4bpp cell at character 0x100, the one-word PNT cell 16 and the 8x1
# indexed sprite at (0,0).  The guest writes constants only; these are authored
# literals, not renderer outputs.
INPUT = {
    "registers": {
        "bgon": 0x0001,
        "pncn0": 0x8000,
        "scxin0": 128,
        "scyin0": 0,
        "prisa": 2,
        "spctl": 0x0000,
        "ccctl": 0x0000,
    },
    "priorities": [1, 3],
    "cram": [0x0000, 0x0000, 0x001F, 0x03E0] + [0x0000] * 13 + [0x7C00],
    "tiles": [
        {"character": 0x100, "words": [0x1203] + [0] * 15},
    ],
    "pnt": {
        "rows": PNT_ROWS,
        "columns": PNT_COLUMNS,
        "row0": [0] * 16 + [0x0100] + [0] * 47,
    },
    "sprite": {
        "cmdcolr": 0x0010,
        "cmdmod": 0x0000,
        "cmdsrca": 0x0100,
        "source": [0x1011, 0x0000],
        "width": 8,
        "height": 1,
        "x": 0,
        "y": 0,
    },
}


class OracleError(Exception):
    """A stated formula, policy or file precondition does not hold."""


def require(condition, code):
    if not condition:
        raise OracleError(code)


def is_int(value):
    return type(value) is int


def build_vram(tiles):
    """A VRAM byte image with each 4bpp cell at character * 0x20, high byte first."""
    require(isinstance(tiles, list) and tiles, "tile_list")
    vram = bytearray(0x2040)  # through character 0x101's 32-byte cell
    for record in tiles:
        require(isinstance(record, dict) and is_int(record.get("character")), "tile_record")
        character, words = record["character"], record.get("words")
        require(0 <= character < 0x8000, "tile_character")
        require(isinstance(words, list) and len(words) == 16 and
                all(is_int(word) and 0 <= word <= 0xFFFF for word in words), "tile_words")
        base = character * CHARACTER_STRIDE
        require(base + 32 <= len(vram), "tile_range")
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


def load_sprite(sprite):
    """The sprite command fields and a byte image with the source words at cmdsrca * 8."""
    require(isinstance(sprite, dict), "sprite_record")
    cmdcolr = sprite.get("cmdcolr")
    cmdmod = sprite.get("cmdmod")
    cmdsrca = sprite.get("cmdsrca")
    source = sprite.get("source")
    width = sprite.get("width")
    height = sprite.get("height")
    x = sprite.get("x")
    y = sprite.get("y")
    require(is_int(cmdcolr) and (cmdcolr & 0xF80F) == 0 and cmdcolr <= 0x07F0, "sprite_cmdcolr")
    require(cmdmod in (0x0000, 0x0080), "sprite_cmdmod")
    require(is_int(cmdsrca) and 0 <= cmdsrca < 0x8000 and (cmdsrca & 3) == 0, "sprite_cmdsrca")
    require(isinstance(source, list) and 1 <= len(source) <= 64 and
            all(is_int(word) and 0 <= word <= 0xFFFF for word in source), "sprite_source")
    require(is_int(width) and 8 <= width <= 504 and width % 8 == 0, "sprite_width")
    require(is_int(height) and 1 <= height <= 255, "sprite_height")
    require(is_int(x) and is_int(y), "sprite_position")
    require(len(source) * 2 >= height * (width // 2), "sprite_source_span")
    base = cmdsrca * 8
    vram = bytearray(base + len(source) * 2)
    for index, word in enumerate(source):
        vram[base + 2 * index] = (word >> 8) & 0xFF
        vram[base + 2 * index + 1] = word & 0xFF
    return {"cmdcolr": cmdcolr, "width": width, "height": height, "x": x, "y": y,
            "base": base, "vram": vram}


def load_scene(data):
    """(registers, cram, tile VRAM, PNT, sprite) for one input record, with shape and bound checks."""
    require(isinstance(data, dict), "frame_input")
    registers = data.get("registers")
    require(isinstance(registers, dict), "frame_registers")
    bgon, pncn0 = registers.get("bgon"), registers.get("pncn0")
    scxin0, scyin0 = registers.get("scxin0"), registers.get("scyin0")
    prisa, spctl = registers.get("prisa"), registers.get("spctl")
    ccctl = registers.get("ccctl")
    require(is_int(bgon) and 0 <= bgon <= 0xFFFF, "frame_bgon")
    require(is_int(pncn0) and 0 <= pncn0 <= 0xFFFF, "frame_pncn0")
    require(is_int(scxin0) and 0 <= scxin0 <= PLANE - 1, "frame_scxin0")
    require(is_int(scyin0) and 0 <= scyin0 <= PLANE - 1, "frame_scyin0")
    require(is_int(prisa) and 0 <= prisa <= 7, "frame_prisa")
    require(spctl == 0x0000 and ccctl == 0x0000, "frame_tuple")
    cram = data.get("cram")
    require(isinstance(cram, list) and len(cram) >= CRAM_ENTRIES and
            all(is_int(entry) and 0 <= entry <= 0xFFFF for entry in cram), "frame_cram")
    priorities = data.get("priorities")
    require(isinstance(priorities, list) and len(priorities) == 2 and
            all(is_int(value) and 0 <= value <= 7 for value in priorities), "frame_priorities")
    return (registers, cram, build_vram(data.get("tiles")), build_pnt(data.get("pnt")),
            load_sprite(data.get("sprite")))


def tile_pixel(cram, vram, pnt, registers, x, y):
    """One NBG0 dot: PNT cell (cy * 64 + cx), cell byte offset character * 0x20, nibble dot."""
    px = (registers["scxin0"] + x) & (PLANE - 1)
    py = (registers["scyin0"] + y) & (PLANE - 1)
    cx, cy, dx, dy = px >> 3, py >> 3, px & 7, py & 7
    offset = (cy * PNT_COLUMNS + cx) * 2
    word = (pnt[offset] << 8) | pnt[offset + 1]
    palette = (word >> 12) & 0x0F
    character = word & 0x03FF
    cell_offset = character * CHARACTER_STRIDE + dy * 4 + (dx >> 2) * 2
    require(cell_offset + 2 <= len(vram), "cell_range")
    cell_word = (vram[cell_offset] << 8) | vram[cell_offset + 1]
    dot = (cell_word >> ((3 - (dx & 3)) * 4)) & 0x0F
    if dot == 0:
        return 0, 0x0000
    index = palette * 16 + dot
    require(index < len(cram), "cram_index")
    return 1, cram[index] & 0x7FFF


def sprite_pixel(cram, sprite, x, y):
    """One sprite dot: in-surface test, two pixels per byte, high nibble left, bank * 16 + code."""
    sx = x - sprite["x"]
    sy = y - sprite["y"]
    if not (0 <= sx < sprite["width"] and 0 <= sy < sprite["height"]):
        return 0, 0x0000
    offset = sprite["base"] + sy * (sprite["width"] // 2) + (sx // 2)
    require(offset < len(sprite["vram"]), "sprite_source_range")
    packed = sprite["vram"][offset]
    code = (packed & 0x0F) if (sx & 1) else ((packed >> 4) & 0x0F)
    if code == 0:
        return 0, 0x0000
    palette = (sprite["cmdcolr"] >> 4) & 0x7F
    index = palette * 16 + code
    require(index < len(cram), "sprite_cram_index")
    return 1, cram[index] & 0x7FFF


def compute_frame(prina, data=None):
    """320x224 RGB555 words for one PRINA value over the pinned scene.

    A zero 3-bit priority is transparent, so PRINA=0 removes NBG0 from the
    comparison.  A transparent tile does not compete, so the sprite falls
    through when the tile dot is 0.  When both are visible the larger priority
    wins and an equal priority gives the sprite the tie (34-GATE item 3).
    """
    require(is_int(prina) and 0 <= prina <= 7, "frame_prina")
    registers, cram, vram, pnt, sprite = load_scene(INPUT if data is None else data)
    frame = []
    for y in range(HEIGHT):
        row = []
        for x in range(WIDTH):
            tile_opaque, tile_colour = (0, 0x0000)
            if registers["bgon"] & 1:
                tile_opaque, tile_colour = tile_pixel(cram, vram, pnt, registers, x, y)
            sprite_opaque, sprite_colour = sprite_pixel(cram, sprite, x, y)
            sprite_visible = sprite_opaque != 0 and registers["prisa"] != 0
            tile_visible = tile_opaque != 0 and prina != 0
            if sprite_visible and (not tile_visible or registers["prisa"] >= prina):
                colour = sprite_colour
            elif tile_visible:
                colour = tile_colour
            else:
                colour = 0x0000
            row.append(colour & 0x7FFF)
        frame.append(row)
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
    """Pinned input, both frame digests and literal rows, the relation and the mutation controls."""
    frames = []
    for name, prina in (("frame0", INPUT["priorities"][0]), ("frame1", INPUT["priorities"][1])):
        frame = compute_frame(prina)
        frames.append({
            "name": name,
            "prina": prina,
            "sha256": frame_sha256(frame),
            "literal_rows": {str(y): frame[y] for y in LITERAL_ROWS},
        })
    return {
        "schema_version": 1,
        "fixture": "original-indexed-game",
        "generator": SCRIPT,
        "model": ("independent indexed/priority arithmetic from the Phase 34 gate record; "
                  "no emulator import and no renderer output"),
        "capture": {"width": WIDTH, "height": HEIGHT, "row_stride_bytes": WIDTH * 2,
                    "bytes": FRAME_BYTES, "pixel_format": CAPTURE_FORMAT},
        "input": INPUT,
        "frames": frames,
        "relations": {
            "priority": "frame1 differs from frame0 only at row 0 x=0 and x=3",
            "equal_pixels": "frame1[y][x] == frame0[y][x] everywhere else",
        },
        "mutation_control": {
            "pnt": {"path": "pnt.row0[16]", "original": INPUT["pnt"]["row0"][16],
                    "mutated": 0x0101, "expect": "frame0 row 0 x=1 changes 0x001F -> 0x0000"},
            "sprite": {"path": "sprite.source[0]", "original": INPUT["sprite"]["source"][0],
                       "mutated": 0x1111, "expect": "frame0 row 0 x=1 changes 0x001F -> 0x7C00"},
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


# Self-check. Every literal below was worked out by hand from the frozen Phase 34
# gate rules; none is produced by calling the function under test, so an oracle
# regenerated together with its vectors cannot pass by agreeing with itself.

def check_literals():
    frame0 = compute_frame(INPUT["priorities"][0])
    require(frame0[0][0] == 0x7C00 and frame0[0][1] == 0x001F and
            frame0[0][2] == 0x7C00 and frame0[0][3] == 0x7C00, "frame0_row0")
    require(frame0[0][8] == 0x0000 and frame0[0][319] == 0x0000, "frame0_edges")
    for y in (1, 100, 223):
        require(all(word == 0x0000 for word in frame0[y]), "frame0_empty_row")
    frame1 = compute_frame(INPUT["priorities"][1])
    require(frame1[0][0] == 0x0000 and frame1[0][1] == 0x001F and
            frame1[0][2] == 0x7C00 and frame1[0][3] == 0x03E0, "frame1_row0")
    require(frame1[0][8] == 0x0000 and frame1[0][319] == 0x0000, "frame1_edges")
    for y in (1, 100, 223):
        require(all(word == 0x0000 for word in frame1[y]), "frame1_empty_row")


def check_relation():
    frame0 = compute_frame(INPUT["priorities"][0])
    frame1 = compute_frame(INPUT["priorities"][1])
    for y in range(HEIGHT):
        for x in range(WIDTH):
            may_differ = y == 0 and (x == 0 or x == 3)
            if may_differ:
                require(frame0[y][x] != frame1[y][x], "relation_changed_pixel")
            else:
                require(frame0[y][x] == frame1[y][x], "relation_equal_pixel")


def check_input():
    registers = INPUT["registers"]
    require(registers["bgon"] == 0x0001 and registers["pncn0"] == 0x8000 and
            registers["scxin0"] == 128 and registers["scyin0"] == 0 and
            registers["prisa"] == 2 and registers["spctl"] == 0x0000 and
            registers["ccctl"] == 0x0000, "input_registers")
    require(INPUT["priorities"] == [1, 3], "input_priorities")
    require(INPUT["cram"][1] == 0x0000 and INPUT["cram"][2] == 0x001F and
            INPUT["cram"][3] == 0x03E0 and INPUT["cram"][17] == 0x7C00, "input_cram")
    require(INPUT["tiles"][0]["character"] == 0x100 and
            INPUT["tiles"][0]["words"] == [0x1203] + [0] * 15, "input_tile")
    require(INPUT["pnt"]["row0"][:16] == [0] * 16 and INPUT["pnt"]["row0"][16] == 0x0100 and
            INPUT["pnt"]["row0"][17:] == [0] * 47, "input_pnt")
    sprite = INPUT["sprite"]
    require(sprite["cmdcolr"] == 0x0010 and sprite["cmdmod"] == 0x0000 and
            sprite["cmdsrca"] == 0x0100 and sprite["source"] == [0x1011, 0x0000] and
            sprite["width"] == 8 and sprite["height"] == 1 and
            sprite["x"] == 0 and sprite["y"] == 0, "input_sprite")


def copy_input():
    return {
        "registers": dict(INPUT["registers"]),
        "priorities": list(INPUT["priorities"]),
        "cram": list(INPUT["cram"]),
        "tiles": [dict(record, words=list(record["words"])) for record in INPUT["tiles"]],
        "pnt": {"rows": PNT_ROWS, "columns": PNT_COLUMNS, "row0": list(INPUT["pnt"]["row0"])},
        "sprite": dict(INPUT["sprite"], source=list(INPUT["sprite"]["source"])),
    }


def check_comparator():
    # The committed scene pins PRINA in {1,3}, so the tie and zero-priority
    # branches of compute_frame are unreachable from the two guest frames.  These
    # cases reach them directly and fail if the tie-break or a zero-priority
    # guard is removed (34-GATE item 3).
    # Equal priority (PRISA=2 == PRINA=2): the sprite wins both opaque overlaps
    # (x=0 opaque black, x=3 tile green); the tile-only dot at x=1 is unchanged.
    tie = compute_frame(2)
    require(tie[0][0] == 0x7C00 and tie[0][1] == 0x001F and
            tie[0][2] == 0x7C00 and tie[0][3] == 0x7C00, "comparator_tie_sprite_wins")
    # PRINA=0 is transparent: the tile never competes, so the tile-only dot at
    # x=1 is suppressed and the sprite still wins at x=0/x=2/x=3.
    no_nbg0 = compute_frame(0)
    require(no_nbg0[0][0] == 0x7C00 and no_nbg0[0][1] == 0x0000 and
            no_nbg0[0][2] == 0x7C00 and no_nbg0[0][3] == 0x7C00,
            "comparator_prina_zero_transparent")
    # PRISA=0 is transparent: the sprite never competes, so with PRINA=0 too the
    # whole overlap is transparent.  This is the only reachable case where a
    # removed PRISA guard would publish the sprite instead of transparency.
    no_sprite = copy_input()
    no_sprite["registers"]["prisa"] = 0
    hidden = compute_frame(0, no_sprite)
    require(hidden[0][0] == 0x0000 and hidden[0][1] == 0x0000 and
            hidden[0][2] == 0x0000 and hidden[0][3] == 0x0000,
            "comparator_prisa_zero_transparent")


def check_tile_palette():
    # The committed scene uses tile palette 0, so a wrong palette*16 multiplier
    # is invisible there (0 * n == 0).  PNT cell 16 word 0x1100 selects palette
    # 1 and the same cell dots must resolve through CRAM[16+dot] (34-GATE item 2
    # tile rule, item 4 sprite rule).  Hand-derived literals: dot 1 -> 0x041F,
    # dot 2 -> 0x07FF, dot 3 -> 0x7FFF; the sprite keeps CRAM[17] at x=0/x=2.
    data = copy_input()
    data["pnt"]["row0"][16] = 0x1100
    data["cram"] = list(INPUT["cram"]) + [0x07FF, 0x7FFF, 0x0001]
    data["cram"][17] = 0x041F
    frame = compute_frame(3, data)
    require(frame[0][0] == 0x041F and frame[0][1] == 0x07FF and
            frame[0][2] == 0x041F and frame[0][3] == 0x7FFF, "tile_palette_stride")


def check_mutation():
    baseline = compute_frame(INPUT["priorities"][0])
    mutated_pnt = copy_input()
    mutated_pnt["pnt"]["row0"][16] = 0x0101
    changed = compute_frame(INPUT["priorities"][0], mutated_pnt)
    require(changed != baseline, "mutation_pnt_no_disagreement")
    require(changed[0][1] == 0x0000 and baseline[0][1] == 0x001F, "mutation_pnt_pixel")
    mutated_sprite = copy_input()
    mutated_sprite["sprite"]["source"][0] = 0x1111
    changed = compute_frame(INPUT["priorities"][0], mutated_sprite)
    require(changed != baseline, "mutation_sprite_no_disagreement")
    require(changed[0][1] == 0x7C00 and baseline[0][1] == 0x001F, "mutation_sprite_pixel")


def check_validation():
    for raw in (b'{"a":1,"a":2}', b'{"a":NaN}', b'{"a":Infinity}'):
        try:
            parse_json(raw)
        except OracleError:
            pass
        else:
            raise OracleError("json_validation_accepted")
    bad = copy_input()
    bad["tiles"][0]["words"] = [0x1203] + [0] * 14
    try:
        compute_frame(INPUT["priorities"][0], bad)
    except OracleError:
        pass
    else:
        raise OracleError("tile_shape_accepted")
    bad = copy_input()
    bad["cram"] = INPUT["cram"][:17]
    try:
        compute_frame(INPUT["priorities"][0], bad)
    except OracleError:
        pass
    else:
        raise OracleError("cram_shape_accepted")


def check_capture():
    require(FRAME_BYTES == 143360 and WIDTH * HEIGHT == 71680, "capture_size")
    data = frame_bytes(compute_frame(INPUT["priorities"][0]))
    require(len(data) == FRAME_BYTES, "capture_bytes")
    require(all(data[offset] & 0x80 == 0 for offset in range(0, len(data), 2)),
            "capture_bit15")


def self_check():
    checks = [("literals", check_literals), ("relation", check_relation),
              ("input", check_input), ("comparator", check_comparator),
              ("tile_palette", check_tile_palette),
              ("mutation", check_mutation), ("validation", check_validation),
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
    print("# indexed oracle self-check: " + ("PASS" if failed == 0 else "FAIL " + str(failed)))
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
