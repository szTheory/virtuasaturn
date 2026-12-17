#!/usr/bin/env python3
"""Independent dual-plane oracle for the original profile-11 NBG1 guest.

This module is an independent reference generator for the original guest in
this directory. It is authored from the pinned model policy in
docs/nbg1-profile.md: the one-word PNT (palette P[6:0], V/H flip, character
C[14:0]), the 4bpp cell decode (32 bytes per character, row-major, high nibble
leftmost), the palette index palette * 16 + dot, the NBG1 map base
((MPABN1 map number + MPOFN offset) x 0x2000), independent SCXIN1/SCYIN1
scroll over the 512x512 plane with modulo wrap, the BGON N0ON/N1ON enable
bits, the PRINA field split (bits 10-8 NBG1, bits 2-0 NBG0), the pinned tie
order Sprite > NBG0 > NBG1 with the larger 3-bit value winning, and priority 0
transparent.

It imports only argparse, hashlib, json, pathlib and sys, shares no code with
the emulator, the contract or the runner, never loads or runs any of them, and
reads only the files named on its command line.

Every expected pixel is recomputed from the pinned input record with its own
address arithmetic; no renderer output supplies an expectation. The marked
per-plane frames OR an internal bit 15 onto every opaque dot, so an opaque
black entry is distinguishable from a transparent dot, and the composed frame
clears it. --self-check runs hand-worked literals, seven rule mutations that
must each disagree, and a stale-vector control. The capture layout is 320x224
big-endian RGB555, 143360 bytes. This is a software-model observation, not
Saturn hardware evidence.
"""

import argparse
import hashlib
import json
import pathlib
import sys

SCRIPT = "tests/fixtures/original-nbg1-game/oracle.py"

WIDTH, HEIGHT = 320, 224
PLANE = 512
FRAME_BYTES = WIDTH * HEIGHT * 2
PNT_ROWS, PNT_COLUMNS = 64, 64
CHARACTER_STRIDE = 0x20
CRAM_ENTRIES = 16
FILE_LIMIT = 64 * 1024
VRAM_BYTES = 0x10000  # one shared VRAM image: eight 0x2000 map units and the cells
PNT_MAP_UNIT = 0x2000
PNCN = 0x8000  # the admitted one-word PNT supplement, all fields zero
MARKED_BIT = 0x8000
CAPTURE_FORMAT = "big-endian RGB555 with bit 15 clear"
LITERAL_ROWS = (0, 7, 223)

SCENES = ("map_base_1", "map_base_3", "scroll_0", "scroll_8",
          "priority_tie", "n1on_off", "priority_nbg1")
FINAL_SCENE = "priority_nbg1"

# The seven named rules the guest exercises.  A rule flip must make the oracle
# disagree; a self-check that cannot fail is not evidence.
DEFAULT_RULES = {
    "map_unit": PNT_MAP_UNIT,
    "nbg1_scroll": "scxin1",
    "nbg0_priority_shift": 0,
    "nbg1_priority_shift": 8,
    "nbg1_enable_mask": 0x0002,
    "nbg1_tie_wins": False,
    "publication_mask": 0x7FFF,
}

MUTATIONS = (
    {"rule": "map_unit", "original": PNT_MAP_UNIT, "mutated": 0x4000,
     "expect": "priority_nbg1 x=2 differs because the NBG1 plane reads an empty map"},
    {"rule": "nbg1_scroll", "original": "scxin1", "mutated": "scxin0",
     "expect": "scroll_8 x=2 differs because NBG1 no longer shifts off the zeroed cell"},
    {"rule": "nbg1_priority_shift", "original": 8, "mutated": 0,
     "expect": "priority_nbg1 x=1 differs because NBG1 reads the NBG0 priority field"},
    {"rule": "nbg0_priority_shift", "original": 0, "mutated": 8,
     "expect": "priority_nbg1 x=1 differs because NBG0 reads the NBG1 priority field"},
    {"rule": "nbg1_enable_mask", "original": 0x0002, "mutated": 0x0004,
     "expect": "priority_nbg1 x=2 differs because N1ON never enables the plane"},
    {"rule": "nbg1_tie_wins", "original": False, "mutated": True,
     "expect": "map_base_1 x=1 differs because the tie goes to NBG1"},
    {"rule": "publication_mask", "original": 0x7FFF, "mutated": 0xFFFF,
     "expect": "priority_nbg1 differs because the internal marked bit is published"},
)

# Pinned input record: five CRAM entries, three authored 4bpp cells, the
# one-word PNT row 0 of maps 0, 1 and 3, a transparent VDP1 layer and the seven
# ordered scene records.  These are authored literals, not outputs.  A scene's
# PNT writes are applied in scene order, exactly as the guest writes them.
INPUT = {
    "cram": ([0x0000, 0x001F, 0x03E0, 0x7C00] + [0x0000] * 14 + [0x03FF] +
             [0x0000] * 16 + [0x7C1F] + [0x0000] * 28),
    "cells": [
        {"character": 0x200, "words": [0x1203] + [0x0000] * 15},
        {"character": 0x201, "words": [0x0220] + [0x0000] * 15},
        {"character": 0x202, "words": [0x3333] + [0x0000] * 15},
    ],
    "pnt": {
        "rows": PNT_ROWS,
        "columns": PNT_COLUMNS,
        "maps": {
            "0": [0x0200] + [0x0000] * 63,
            "1": [0x1201, 0x1201] + [0x0000] * 62,
            "3": [0x2202] + [0x0000] * 63,
        },
    },
    "vdp1": {"ewdr": 0x0000, "erase_fill": 0x0000, "commands": "END only"},
    "scenes": [
        {"index": 0, "name": "map_base_1",
         "registers": {"bgon": 0x0003, "mpabn1": 0x0001, "mpofn": 0x0000,
                       "prina": 0x0101, "scxin0": 0x0000, "scyin0": 0x0000,
                       "scxin1": 0x0000, "scyin1": 0x0000},
         "pnt_writes": []},
        {"index": 1, "name": "map_base_3",
         "registers": {"bgon": 0x0003, "mpabn1": 0x0003, "mpofn": 0x0000,
                       "prina": 0x0101, "scxin0": 0x0000, "scyin0": 0x0000,
                       "scxin1": 0x0000, "scyin1": 0x0000},
         "pnt_writes": []},
        {"index": 2, "name": "scroll_0",
         "registers": {"bgon": 0x0003, "mpabn1": 0x0001, "mpofn": 0x0000,
                       "prina": 0x0101, "scxin0": 0x0000, "scyin0": 0x0000,
                       "scxin1": 0x0000, "scyin1": 0x0000},
         "pnt_writes": [{"map": 1, "cell": 0, "word": 0x0000}]},
        {"index": 3, "name": "scroll_8",
         "registers": {"bgon": 0x0003, "mpabn1": 0x0001, "mpofn": 0x0000,
                       "prina": 0x0101, "scxin0": 0x0000, "scyin0": 0x0000,
                       "scxin1": 0x0008, "scyin1": 0x0000},
         "pnt_writes": []},
        {"index": 4, "name": "priority_tie",
         "registers": {"bgon": 0x0003, "mpabn1": 0x0001, "mpofn": 0x0000,
                       "prina": 0x0101, "scxin0": 0x0000, "scyin0": 0x0000,
                       "scxin1": 0x0000, "scyin1": 0x0000},
         "pnt_writes": [{"map": 1, "cell": 0, "word": 0x1201}]},
        {"index": 5, "name": "n1on_off",
         "registers": {"bgon": 0x0001, "mpabn1": 0x003F, "mpofn": 0x0000,
                       "prina": 0x0001, "scxin0": 0x0080, "scyin0": 0x0000,
                       "scxin1": 0x0000, "scyin1": 0x0000},
         "pnt_writes": [{"map": 0, "cell": 16, "word": 0x0200}]},
        {"index": 6, "name": "priority_nbg1",
         "registers": {"bgon": 0x0003, "mpabn1": 0x0001, "mpofn": 0x0000,
                       "prina": 0x0201, "scxin0": 0x0000, "scyin0": 0x0000,
                       "scxin1": 0x0000, "scyin1": 0x0000},
         "pnt_writes": [{"map": 1, "cell": 0, "word": 0x1201}]},
    ],
}


class OracleError(Exception):
    """A stated formula, policy or file precondition does not hold."""


def require(condition, code):
    if not condition:
        raise OracleError(code)


def is_int(value):
    return type(value) is int


def build_vram(cells):
    """A VRAM byte image with each 4bpp cell at character * 0x20, high byte first.

    Character 0 therefore aliases the map-0 PNT at offset 0, exactly as in the
    shared VRAM image the guest writes.
    """
    require(isinstance(cells, list) and cells, "cell_list")
    vram = bytearray(VRAM_BYTES)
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
    """A VRAM byte image with each authored map's 64x64 one-word row 0 at map * 0x2000."""
    require(isinstance(pnt, dict), "pnt_record")
    rows, columns, maps = pnt.get("rows"), pnt.get("columns"), pnt.get("maps")
    require(is_int(rows) and is_int(columns) and rows == PNT_ROWS and columns == PNT_COLUMNS,
            "pnt_shape")
    require(isinstance(maps, dict) and maps, "pnt_maps")
    table = bytearray(VRAM_BYTES)
    for name, row0 in maps.items():
        require(isinstance(name, str) and name.isdigit(), "pnt_map_name")
        number = int(name)
        require(0 <= number < VRAM_BYTES // PNT_MAP_UNIT, "pnt_map_number")
        require(isinstance(row0, list) and len(row0) == columns and
                all(is_int(word) and 0 <= word <= 0xFFFF for word in row0), "pnt_row0")
        base = number * PNT_MAP_UNIT
        for index, word in enumerate(row0):
            table[base + 2 * index] = (word >> 8) & 0xFF
            table[base + 2 * index + 1] = word & 0xFF
    return table


def pnt_fields(word, pncn):
    """(palette, hflip, vflip, character) of one one-word PNT entry (PNCN supplements)."""
    palette = ((word >> 12) & 0x0F) | (((pncn >> 5) & 0x07) << 4)
    hflip = (word >> 10) & 1
    vflip = (word >> 11) & 1
    character = (word & 0x03FF) | ((pncn & 0x001F) << 10)
    return palette, hflip, vflip, character


def vram_image(data, scene_index):
    """The single VRAM byte image at one scene: authored cells, PNT rows, ordered writes.

    The guest writes the cells before the PNT rows and each scene's PNT writes
    in scene order, so the merge follows that order: a PNT row overwrites the
    cells' region byte for byte and each scene write lands last.
    """
    require(is_int(scene_index), "pnt_scene")
    vram = build_vram(data.get("cells"))
    pnt = data.get("pnt")
    rows = build_pnt(pnt)
    for name in pnt["maps"]:
        base = int(name) * PNT_MAP_UNIT
        vram[base:base + PNT_COLUMNS * 2] = rows[base:base + PNT_COLUMNS * 2]
    scenes = data.get("scenes")
    require(isinstance(scenes, list) and 0 <= scene_index < len(scenes), "pnt_scene")
    for record in scenes[:scene_index + 1]:
        writes = record.get("pnt_writes")
        require(writes is None or isinstance(writes, list), "pnt_writes")
        for write in writes or []:
            require(isinstance(write, dict), "pnt_write")
            number, cell, word = write.get("map"), write.get("cell"), write.get("word")
            require(is_int(number) and 0 <= number < VRAM_BYTES // PNT_MAP_UNIT and
                    is_int(cell) and 0 <= cell < PNT_COLUMNS and
                    is_int(word) and 0 <= word <= 0xFFFF, "pnt_write")
            offset = number * PNT_MAP_UNIT + cell * 2
            require(offset + 2 <= len(vram), "pnt_write_range")
            vram[offset] = (word >> 8) & 0xFF
            vram[offset + 1] = word & 0xFF
    return vram


def plane_pixel(cram, vram, enabled, pnt_base, scx, scy, px, py, marked=False):
    """One plane dot at window (px, py): PNT cell, cell byte offset, nibble, CRAM entry.

    The plane's enable bit clear makes every dot transparent; dot 0 is the
    N0TPON=0/N1TPON=0 transparent code.  The marked form ORs an internal bit 15
    onto an opaque dot so an opaque black entry stays distinguishable.
    """
    if not enabled:
        return 0
    px = (scx + px) & (PLANE - 1)
    py = (scy + py) & (PLANE - 1)
    cx, cy, dx, dy = px >> 3, py >> 3, px & 7, py & 7
    offset = pnt_base + (cy * PNT_COLUMNS + cx) * 2
    require(0 <= offset and offset + 2 <= len(vram), "pnt_range")
    word = (vram[offset] << 8) | vram[offset + 1]
    palette, hflip, vflip, character = pnt_fields(word, PNCN)
    if hflip:
        dx = 7 - dx
    if vflip:
        dy = 7 - dy
    cell_offset = character * CHARACTER_STRIDE + dy * 4 + (dx >> 2) * 2
    require(cell_offset + 2 <= len(vram), "cell_range")
    cell_word = (vram[cell_offset] << 8) | vram[cell_offset + 1]
    dot = (cell_word >> ((3 - (dx & 3)) * 4)) & 0x0F
    if dot != 0:
        index = palette * CRAM_ENTRIES + dot
        require(index < len(cram), "cram_index")
        value = cram[index] & 0x7FFF
        return value | MARKED_BIT if marked else value
    return 0


def scene_record(data, scene):
    """The named or indexed scene record, with the seven pinned scene names checked."""
    scenes = data.get("scenes")
    require(isinstance(scenes, list) and len(scenes) == len(SCENES), "scene_count")
    for index, record in enumerate(scenes):
        require(isinstance(record, dict) and isinstance(record.get("name"), str), "scene_record")
        require(record.get("index") == index, "scene_index_field")
    require(tuple(record["name"] for record in scenes) == SCENES, "scene_names")
    if is_int(scene):
        require(0 <= scene < len(scenes), "scene_lookup")
        return scenes[scene]
    require(isinstance(scene, str), "scene_lookup")
    for record in scenes:
        if record["name"] == scene:
            return record
    raise OracleError("scene_lookup")


def render_plane_marked(record, plane, data=None, rules=None):
    """The 320x224 marked plane for one scene record; every opaque dot carries bit 15.

    NBG0 reads PNT base 0 with N0ON (BGON bit 0) and SCXIN0/SCYIN0.  NBG1 reads
    ((MPABN1 map number + MPOFN offset) x map unit) with N1ON (BGON bit 1) and
    its own SCXIN1/SCYIN1.  A disabled plane is transparent everywhere and is
    never fetched.
    """
    require(isinstance(record, dict), "plane_record")
    source = INPUT if data is None else data
    rules = DEFAULT_RULES if rules is None else rules
    registers = record.get("registers")
    require(isinstance(registers, dict), "plane_registers")
    bgon = registers.get("bgon")
    require(is_int(bgon) and 0 <= bgon <= 0xFFFF, "plane_bgon")
    if plane == "nbg0":
        pnt_base = 0
        enabled = (bgon & 0x0001) != 0
        scx, scy = registers.get("scxin0"), registers.get("scyin0")
    elif plane == "nbg1":
        mpabn1, mpofn = registers.get("mpabn1"), registers.get("mpofn")
        require(is_int(mpabn1) and 0 <= mpabn1 <= 0xFFFF and is_int(mpofn) and 0 <= mpofn <= 0xFFFF,
                "plane_map")
        pnt_base = ((mpabn1 & 0x3F) + ((mpofn >> 4) & 7)) * rules["map_unit"]
        enabled = (bgon & rules["nbg1_enable_mask"]) != 0
        if rules["nbg1_scroll"] == "scxin1":
            scx, scy = registers.get("scxin1"), registers.get("scyin1")
        else:
            scx, scy = registers.get("scxin0"), registers.get("scyin0")
    else:
        raise OracleError("plane_name")
    require(is_int(scx) and is_int(scy), "plane_scroll")
    if not enabled:
        return [[0] * WIDTH for _ in range(HEIGHT)]
    cram = source.get("cram")
    require(isinstance(cram, list) and len(cram) >= CRAM_ENTRIES and
            all(is_int(entry) and 0 <= entry <= 0xFFFF for entry in cram), "plane_cram")
    vram = vram_image(source, record.get("index"))
    return [[plane_pixel(cram, vram, True, pnt_base, scx, scy, x, y, True)
             for x in range(WIDTH)] for y in range(HEIGHT)]


def compose_frame(scene, data=None, rules=None):
    """320x224 RGB555 words for one scene: the larger 3-bit priority wins.

    The VDP1 layer is transparent in this guest (no drawn command and a zero
    erase fill), so the pick reduces to NBG0 against NBG1.  On an equal priority
    the pinned order is Sprite > NBG0 > NBG1; a zero priority is transparent;
    the published frame clears the internal marked bit.
    """
    source = INPUT if data is None else data
    rules = DEFAULT_RULES if rules is None else rules
    record = scene_record(source, scene)
    registers = record.get("registers")
    prina = registers.get("prina")
    require(is_int(prina) and 0 <= prina <= 0xFFFF, "frame_prina")
    nbg0 = render_plane_marked(record, "nbg0", source, rules)
    nbg1 = render_plane_marked(record, "nbg1", source, rules)
    nbg0_priority = (prina >> rules["nbg0_priority_shift"]) & 7
    nbg1_priority = (prina >> rules["nbg1_priority_shift"]) & 7
    frame = []
    for y in range(HEIGHT):
        row = []
        for x in range(WIDTH):
            word0, word1 = nbg0[y][x], nbg1[y][x]
            nbg0_visible = (word0 & MARKED_BIT) != 0 and nbg0_priority != 0
            nbg1_visible = (word1 & MARKED_BIT) != 0 and nbg1_priority != 0
            if nbg0_visible and nbg1_visible:
                if nbg0_priority > nbg1_priority:
                    colour = word0
                elif nbg1_priority > nbg0_priority:
                    colour = word1
                else:
                    colour = word1 if rules["nbg1_tie_wins"] else word0
            elif nbg0_visible:
                colour = word0
            elif nbg1_visible:
                colour = word1
            else:
                colour = 0
            row.append(colour & rules["publication_mask"])
        frame.append(row)
    return frame


def compute_frame(scene, data=None, rules=None):
    """The composed 320x224 RGB555 frame for one scene (see compose_frame)."""
    return compose_frame(scene, data, rules)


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
    """Pinned input, every scene digest and literal rows, the marked planes and the controls."""
    frames = []
    for name in SCENES:
        frame = compute_frame(name)
        frames.append({
            "name": name,
            "sha256": frame_sha256(frame),
            "literal_rows": {str(y): frame[y] for y in LITERAL_ROWS},
        })
    record = scene_record(INPUT, FINAL_SCENE)
    nbg0 = render_plane_marked(record, "nbg0")
    nbg1 = render_plane_marked(record, "nbg1")
    return {
        "schema_version": 1,
        "fixture": "original-nbg1-game",
        "generator": SCRIPT,
        "model": ("independent dual-plane cell-plane arithmetic from docs/nbg1-profile.md; "
                  "no emulator import and no renderer output"),
        "capture": {"width": WIDTH, "height": HEIGHT, "row_stride_bytes": WIDTH * 2,
                    "bytes": FRAME_BYTES, "pixel_format": CAPTURE_FORMAT},
        "input": INPUT,
        "frames": frames,
        "planes": {
            "scene": FINAL_SCENE,
            "nbg0_marked": {
                "sha256": frame_sha256(nbg0),
                "literal_rows": {str(y): nbg0[y] for y in LITERAL_ROWS},
            },
            "nbg1_marked": {
                "sha256": frame_sha256(nbg1),
                "literal_rows": {str(y): nbg1[y] for y in LITERAL_ROWS},
            },
        },
        "relations": {
            "map_base": ("map_base_3 reads PNT map 3 (base 0x6000) instead of map 1 "
                         "(base 0x2000), so output x=2 changes from 0x03FF to 0x7C1F"),
            "independent_scroll": ("scroll_8 moves only NBG1 by eight dots (SCXIN1), so "
                                   "output x=2 reads map-1 cell 1 and the NBG0 dots do not move"),
            "priority_field_split": ("PRINA 0x0101 gives both planes priority 1 and NBG0 wins "
                                     "the tie; PRINA 0x0201 gives NBG1 priority 2, so output "
                                     "x=1 changes from 0x03E0 to 0x03FF"),
            "tie_order": ("priority_tie restores the map_base_1 state, so frames 1 and 5 are "
                          "byte-identical and x=1 stays the NBG0 green dot"),
            "n1on_off": "n1on_off clears N1ON, so only the NBG0 plane composes",
        },
        "final_frame": FINAL_SCENE,
        "mutation_control": [dict(mutation) for mutation in MUTATIONS],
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


# Self-check.  Every literal below was worked out by hand from the formulas in
# docs/nbg1-profile.md; none is produced by calling the function under test, so
# an oracle regenerated together with its vectors cannot pass by agreeing with
# itself.

def check_literals(frames):
    require(frames["map_base_1"][0][:4] == [0x001F, 0x03E0, 0x03FF, 0x7C00],
            "literal_map_base_1_row0")
    require(frames["map_base_3"][0][2] == 0x7C1F, "literal_map_base_3_x2")
    require(frames["scroll_0"][0][2] == 0x0000, "literal_scroll_0_x2")
    require(frames["scroll_8"][0][2] == 0x03FF, "literal_scroll_8_x2")
    require(frames["priority_tie"][0][1] == 0x03E0, "literal_priority_tie_x1")
    require(frames["priority_nbg1"][0][1] == 0x03FF, "literal_priority_nbg1_x1")
    require(frames["n1on_off"][0][:4] == [0x001F, 0x03E0, 0x0000, 0x7C00],
            "literal_n1on_off_row0")
    for name in SCENES:
        for y in (1, 7, 100, 223):
            require(all(word == 0x0000 for word in frames[name][y]), "literal_empty_row")


def check_relations(frames):
    require(frames["map_base_1"][0][2] == 0x03FF and frames["map_base_3"][0][2] == 0x7C1F,
            "relation_map_base")
    require(frame_bytes(frames["map_base_1"]) == frame_bytes(frames["priority_tie"]),
            "relation_tie_identity")
    zero, eight = frames["scroll_0"], frames["scroll_8"]
    require(zero[0][0] == eight[0][0] and zero[0][3] == eight[0][3],
            "relation_nbg0_unchanged")
    require(zero[0][2] == 0x0000 and eight[0][2] == 0x03FF, "relation_nbg1_scroll")
    require(frames["map_base_1"][0][1] == 0x03E0 and
            frames["priority_nbg1"][0][1] == 0x03FF, "relation_priority_split")


def check_marked(frames):
    record = scene_record(INPUT, FINAL_SCENE)
    nbg0 = render_plane_marked(record, "nbg0")
    nbg1 = render_plane_marked(record, "nbg1")
    require(nbg0[0][:4] == [0x801F, 0x83E0, 0x0000, 0xFC00], "marked_nbg0_row0")
    require(nbg1[0][:4] == [0x0000, 0x83FF, 0x83FF, 0x0000], "marked_nbg1_row0")
    require(frames[FINAL_SCENE][0][:4] == [0x001F, 0x03FF, 0x03FF, 0x7C00],
            "marked_composed_row0")
    require(all((word & MARKED_BIT) == 0 for row in frames[FINAL_SCENE] for word in row),
            "marked_composed_clear")


def copy_input():
    return {
        "cram": list(INPUT["cram"]),
        "cells": [dict(record, words=list(record["words"])) for record in INPUT["cells"]],
        "pnt": {"rows": PNT_ROWS, "columns": PNT_COLUMNS,
                "maps": {name: list(row) for name, row in INPUT["pnt"]["maps"].items()}},
        "vdp1": dict(INPUT["vdp1"]),
        "scenes": [dict(record, registers=dict(record["registers"]),
                        pnt_writes=[dict(write) for write in record["pnt_writes"]])
                   for record in INPUT["scenes"]],
    }


def check_input():
    cram = INPUT["cram"]
    require(len(cram) == 64 and cram[1] == 0x001F and cram[2] == 0x03E0 and
            cram[3] == 0x7C00 and cram[18] == 0x03FF and cram[35] == 0x7C1F, "input_cram")
    require(INPUT["cells"][0]["character"] == 0x200 and
            INPUT["cells"][0]["words"] == [0x1203] + [0] * 15, "input_cell_0x200")
    require(INPUT["cells"][1]["character"] == 0x201 and
            INPUT["cells"][1]["words"] == [0x0220] + [0] * 15, "input_cell_0x201")
    require(INPUT["cells"][2]["character"] == 0x202 and
            INPUT["cells"][2]["words"] == [0x3333] + [0] * 15, "input_cell_0x202")
    maps = INPUT["pnt"]["maps"]
    require(maps["0"][0] == 0x0200 and maps["1"][0] == 0x1201 and maps["1"][1] == 0x1201 and
            maps["3"][0] == 0x2202, "input_pnt")
    require(INPUT["vdp1"]["ewdr"] == 0x0000 and INPUT["vdp1"]["erase_fill"] == 0x0000,
            "input_vdp1")
    require([scene["name"] for scene in INPUT["scenes"]] == list(SCENES), "input_scenes")
    require(INPUT["scenes"][2]["pnt_writes"] == [{"map": 1, "cell": 0, "word": 0x0000}],
            "input_write")


def check_mutation(frames=None):
    """Flip one rule at a time and require a differing frame; the flips are the seven controls."""
    if frames is None:
        frames = {name: compute_frame(name)
                  for name in (FINAL_SCENE, "scroll_8", "map_base_1")}
    for mutation in MUTATIONS:
        rules = dict(DEFAULT_RULES)
        rules[mutation["rule"]] = mutation["mutated"]
        scene = FINAL_SCENE
        if mutation["rule"] == "nbg1_scroll":
            scene = "scroll_8"
        elif mutation["rule"] == "nbg1_tie_wins":
            scene = "map_base_1"
        require(compute_frame(scene, None, rules) != frames[scene],
                "mutation_" + mutation["rule"])
    return len(MUTATIONS)


def check_validation():
    for raw in (b'{"a":1,"a":2}', b'{"a":NaN}', b'{"a":Infinity}'):
        try:
            parse_json(raw)
        except OracleError:
            pass
        else:
            raise OracleError("json_validation_accepted")
    bad = copy_input()
    bad["cells"][0]["words"] = [0x1203] + [0] * 14
    try:
        compute_frame("map_base_1", bad)
    except OracleError:
        pass
    else:
        raise OracleError("cell_shape_accepted")


def check_capture(frames):
    require(FRAME_BYTES == 143360 and WIDTH * HEIGHT == 71680, "capture_size")
    data = frame_bytes(frames[FINAL_SCENE])
    require(len(data) == FRAME_BYTES, "capture_bytes")
    require(all(data[offset] & 0x80 == 0 for offset in range(0, len(data), 2)),
            "capture_bit15")


def self_check():
    frames = {name: compute_frame(name) for name in SCENES}
    checks = [("literals", lambda: check_literals(frames)),
              ("relations", lambda: check_relations(frames)),
              ("marked", lambda: check_marked(frames)),
              ("input", check_input),
              ("mutation", lambda: check_mutation(frames)),
              ("validation", check_validation),
              ("capture", lambda: check_capture(frames))]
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
    print("# nbg1 oracle self-check: " + ("PASS" if failed == 0 else "FAIL " + str(failed)))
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
