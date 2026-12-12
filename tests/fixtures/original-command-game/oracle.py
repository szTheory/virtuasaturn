#!/usr/bin/env python3
"""Independent command-walk and priority oracle for the original profile-9 guest.

This module is an independent reference generator for the Phase 48 profile-9
command-list control and per-sprite priority scenes. It is authored from the
frozen Phase 38 gate record: the 32-byte command record with CMDCTRL at +0,
CMDLINK at +2, CMDCOLR at +6, CMDSRCA at +8, CMDSIZE at +0x0a, CMDXA at +0x0c
and CMDYA at +0x0e; END is bit 15 and only exactly 0x8000 with a zero payload
terminates; JP is bits 14-12 and profile 9 admits only 000, 001, 100 and 101;
jump next and skip next advance +0x20 and ignore CMDLINK; jump assign and
skip assign target CMDLINK * 8 on a 0x20 boundary below 0x7FFE0; skip modes
never draw; at most 4096 fetched words per list.  It models the list walk
itself instead of replaying any other traversal.  The per-pixel model builds
the sprite surface word as (CMDCOLR & 0xFFF0) | code, reads the SPTYPE 0
(PR1-PR0, bits 15-14) or SPTYPE 1 (PR2-PR0, bits 15-13) priority index, maps
it through the PRISA-PRISD register at 0x0f0 + (pr >> 1) * 2 with the 8-bit
field shift for an odd index, and compares it with PRINA: the larger wins, an
equal priority gives the sprite the tie, and priority 0 is transparent.

It imports only argparse, hashlib, json, pathlib and sys, shares no helper with
the deterministic core, the public contract or the runner, never loads or runs
any of them, and reads only the files named on its command line.  Every
expected pixel is recomputed from the pinned input record with its own address
arithmetic; no renderer output supplies an expectation.  --self-check mutates
one rule at a time (jump-next step, CMDLINK divisor, alignment mask, skip
draws, word cap, type-0 priority shift, priority field shift) and requires a
differing frame or walk result, so a copied expectation cannot agree with
itself.  The capture layout is 320x224 big-endian RGB555, 143360 bytes, bit 15
clear.  This is a software-model observation, not hardware evidence.
"""

import argparse
import hashlib
import json
import pathlib
import sys

SCRIPT = "tests/fixtures/original-command-game/oracle.py"

WIDTH, HEIGHT = 320, 224
SURFACE_WIDTH, SURFACE_HEIGHT = 512, 256
FRAME_BYTES = WIDTH * HEIGHT * 2
FILE_LIMIT = 64 * 1024
LITERAL_ROWS = (0, 1, 100, 223)
RECORD_BYTES = 32
CMD_BASE = 0x05C00000
CMD_WORD_CAP = 4096
CMD_TARGET_MAX = 0x7FFE0
PNT_ROWS, PNT_COLUMNS = 64, 64
CHARACTER_STRIDE = 0x20
CRAM_ENTRIES = 18
CAPTURE_FORMAT = "big-endian RGB555 with bit 15 clear"
SCENES = ("control", "priority_type0", "priority_type1",
          "compare_larger", "compare_tie", "compare_transparent")

# Every rule the walk and the priority model apply.  The self-check flips one
# of these at a time; the committed vectors record the default values.
DEFAULT_RULES = {
    "jump_next_step": RECORD_BYTES,
    "cmdlink_divisor": 8,
    "align_mask": 0x1F,
    "skip_draws": False,
    "word_cap": CMD_WORD_CAP,
    "pr_type0_shift": 14,
    "pr_type0_mask": 0x3,
    "pr_type1_shift": 13,
    "pr_type1_mask": 0x7,
    "pr_field_shift": 8,
}

# The priority register offsets and the scene field each one holds.
PRIORITY_FIELDS = {0x0F0: "prisa", 0x0F2: "prisb", 0x0F4: "prisc", 0x0F6: "prisd"}


class OracleError(Exception):
    """A stated formula, policy or file precondition does not hold."""


def require(condition, code):
    if not condition:
        raise OracleError(code)


def is_int(value):
    return type(value) is int


def record(ctrl, link=0, pmod=0, colr=0, srca=0, size=0, xa=0, ya=0):
    """One 16-word command record: CMDCTRL, CMDLINK, CMDPMOD, CMDCOLR,
    CMDSRCA, CMDSIZE, CMDXA, CMDYA and eight zero words."""
    return [ctrl, link, pmod, colr, srca, size, xa, ya, 0, 0, 0, 0, 0, 0, 0, 0]


def simple_records(colr):
    return [record(0x0000, colr=colr, srca=0x0100, size=0x0101),
            record(0x8000)]


# The command-list control scene from the original guest: jump next, skip next,
# jump assign through CMDLINK, skip assign through CMDLINK, jump next, END.
CONTROL_RECORDS = [
    record(0x0000, colr=0x2010, srca=0x0100, size=0x0101, xa=0),
    record(0x4000),
    record(0x1000, link=0x0010, colr=0x2010, srca=0x0100, size=0x0101, xa=8),
    record(0x8000),
    record(0x5000, link=0x0018),
    record(0x8000),
    record(0x0000, colr=0x2010, srca=0x0100, size=0x0101, xa=16),
    record(0x8000),
]

# Pinned input record: the profile-9 register tuple, eighteen CRAM entries, the
# authored 4bpp cell at character 0x100, the one-word PNT cell 16, the 8x1
# indexed sprite source at byte 0x800 and six isolated scenes.  The guest writes
# constants only; these are authored literals, not renderer outputs.
INPUT = {
    "registers": {
        "tvmd": 0x8000,
        "bgon": 0x0001,
        "chctla": 0x0000,
        "pncn0": 0x8000,
        "scxin0": 0x0080,
        "scyin0": 0x0000,
    },
    "cram": [0x0000, 0x0000, 0x001F, 0x03E0] + [0x0000] * 13 + [0x7C00],
    "tiles": [
        {"character": 0x100, "words": [0x1203] + [0] * 15},
    ],
    "pnt": {
        "rows": PNT_ROWS,
        "columns": PNT_COLUMNS,
        "row0": [0] * 16 + [0x0100] + [0] * 47,
    },
    "sprite_source": {"cmdsrca": 0x0100, "words": [0x1011, 0x0000]},
    "erase": {"x": 0, "y": 0, "width": 32, "height": 1, "fill": 0x0000},
    "scenes": [
        {"name": "control", "sptype": 1, "prina": 0, "prisa": 0x0100,
         "prisb": 0x0000, "prisc": 0x0000, "prisd": 0x0000,
         "command_words": CONTROL_RECORDS},
        {"name": "priority_type0", "sptype": 0, "prina": 1, "prisa": 0x0000,
         "prisb": 0x0300, "prisc": 0x0000, "prisd": 0x0000,
         "command_words": simple_records(0xE010)},
        {"name": "priority_type1", "sptype": 1, "prina": 1, "prisa": 0x0000,
         "prisb": 0x0000, "prisc": 0x0000, "prisd": 0x0000,
         "command_words": simple_records(0xE010)},
        {"name": "compare_larger", "sptype": 1, "prina": 1, "prisa": 0x0300,
         "prisb": 0x0000, "prisc": 0x0000, "prisd": 0x0000,
         "command_words": simple_records(0x2010)},
        {"name": "compare_tie", "sptype": 1, "prina": 2, "prisa": 0x0000,
         "prisb": 0x0002, "prisc": 0x0000, "prisd": 0x0000,
         "command_words": simple_records(0x4010)},
        {"name": "compare_transparent", "sptype": 1, "prina": 0, "prisa": 0x0000,
         "prisb": 0x0000, "prisc": 0x0000, "prisd": 0x0000,
         "command_words": simple_records(0x0010)},
    ],
}


def rule_value(rules, name):
    return DEFAULT_RULES[name] if rules is None else rules[name]


def build_tile_vram(tiles):
    """A VRAM byte image with each 4bpp cell at character * 0x20, high byte first."""
    require(isinstance(tiles, list) and tiles, "tile_list")
    vram = bytearray(0x2040)
    for entry in tiles:
        require(isinstance(entry, dict) and is_int(entry.get("character")), "tile_record")
        character, words = entry["character"], entry.get("words")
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


def build_sprite_vram(source):
    """A byte image with the authored sprite source words at cmdsrca * 8."""
    require(isinstance(source, dict), "sprite_record")
    cmdsrca, words = source.get("cmdsrca"), source.get("words")
    require(is_int(cmdsrca) and 0 <= cmdsrca < 0x8000 and (cmdsrca & 3) == 0, "sprite_cmdsrca")
    require(isinstance(words, list) and 1 <= len(words) <= 64 and
            all(is_int(word) and 0 <= word <= 0xFFFF for word in words), "sprite_source")
    base = cmdsrca * 8
    vram = bytearray(base + len(words) * 2)
    for index, word in enumerate(words):
        vram[base + 2 * index] = (word >> 8) & 0xFF
        vram[base + 2 * index + 1] = word & 0xFF
    return vram


def build_command_vram(records):
    """A byte image of the command list, 32 bytes per record, high byte first."""
    require(isinstance(records, list) and records, "command_list")
    vram = bytearray(len(records) * RECORD_BYTES)
    for index, words in enumerate(records):
        require(isinstance(words, list) and len(words) == 16 and
                all(is_int(word) and 0 <= word <= 0xFFFF for word in words), "command_record")
        base = index * RECORD_BYTES
        for offset, word in enumerate(words):
            vram[base + 2 * offset] = (word >> 8) & 0xFF
            vram[base + 2 * offset + 1] = word & 0xFF
    return vram


def read_word(vram, offset):
    """One big-endian word at a byte offset; unwritten command VRAM reads as zero."""
    if offset < 0 or offset + 2 > len(vram):
        return 0
    return (vram[offset] << 8) | vram[offset + 1]


def walk(records, rules=None):
    """Re-derive the command-list walk from the gate rules.

    Returns the fetched record and word counts and the drawn records.  Raises
    OracleError on a refused jump code, a non-zero END payload, a bad CMDLINK
    target or an exhausted word cap.
    """
    vram = build_command_vram(records)
    step = rule_value(rules, "jump_next_step")
    divisor = rule_value(rules, "cmdlink_divisor")
    align = rule_value(rules, "align_mask")
    cap = rule_value(rules, "word_cap")
    skip_draws = rule_value(rules, "skip_draws")
    offset = 0
    words = 0
    drawn = []
    while True:
        if words >= cap:
            raise OracleError("list_exhausted")
        command = [read_word(vram, offset + 2 * index) for index in range(16)]
        words += 16
        ctrl = command[0]
        if ctrl & 0x8000:
            require(ctrl == 0x8000, "end_payload")
            require(all(word == 0 for word in command[1:]), "end_payload")
            return {"records": words // 16, "words": words, "drawn": drawn}
        jp = (ctrl >> 12) & 7
        require((ctrl & 0x0FFF) == 0 and jp in (0, 1, 4, 5), "command_fault")
        if jp in (1, 5):
            target = command[1] * divisor
            require((target & align) == 0 and target <= CMD_TARGET_MAX, "link_target")
            next_offset = target
        else:
            next_offset = offset + step
        require(next_offset <= CMD_TARGET_MAX, "link_target")
        if jp not in (4, 5) or skip_draws:
            drawn.append(command)
        offset = next_offset


def walk_outcome(records, rules=None):
    """A stable string for one walk: 'ok:records:words:drawn' or 'error:<code>'."""
    try:
        result = walk(records, rules)
    except OracleError as error:
        return "error:" + str(error)
    return "ok:%d:%d:%d" % (result["records"], result["words"], len(result["drawn"]))


def signed16(value):
    return value - 0x10000 if value >= 0x8000 else value


def draw_sprites(scene, source_vram, rules=None):
    """The 512x256 sprite surface after the erase and every drawn record."""
    surface = bytearray(SURFACE_WIDTH * SURFACE_HEIGHT * 2)
    erase = scene["erase"]
    for row in range(erase["y"], erase["y"] + erase["height"]):
        for column in range(erase["x"], erase["x"] + erase["width"]):
            if 0 <= row < SURFACE_HEIGHT and 0 <= column < SURFACE_WIDTH:
                offset = (row * SURFACE_WIDTH + column) * 2
                surface[offset] = (erase["fill"] >> 8) & 0xFF
                surface[offset + 1] = erase["fill"] & 0xFF
    result = walk(scene["command_words"], rules)
    for command in result["drawn"]:
        pmod, colr, srca, size = command[2], command[3], command[4], command[5]
        require((pmod & 0xFF7F) == 0, "command_pmod")
        require((colr & 0x180F) == 0, "command_cmdcolr")
        require((srca & 3) == 0, "command_cmdsrca")
        require((size & 0xC000) == 0, "command_cmdsize")
        width = ((size >> 8) & 63) * 8
        height = size & 255
        pixels = width * height
        if pixels == 0:
            continue
        span = pixels // 2
        base = srca * 8
        require(base + span <= len(source_vram), "sprite_source_range")
        x = signed16(command[6])
        y = signed16(command[7])
        for pixel in range(pixels):
            sx = x + pixel % width
            sy = y + pixel // width
            if not (0 <= sx < SURFACE_WIDTH and 0 <= sy < SURFACE_HEIGHT):
                continue
            packed = source_vram[base + pixel // 2]
            code = (packed & 0x0F) if (pixel & 1) else ((packed >> 4) & 0x0F)
            if code == 0:
                continue
            word = (colr & 0xFFF0) | code
            offset = (sy * SURFACE_WIDTH + sx) * 2
            surface[offset] = (word >> 8) & 0xFF
            surface[offset + 1] = word & 0xFF
    return surface


def render_tile_marked(input_record, registers):
    """The 320x224 marked tile background: opaque dots carry an internal bit 15."""
    vram = build_tile_vram(input_record["tiles"])
    pnt = build_pnt(input_record["pnt"])
    cram = input_record["cram"]
    bgon = registers["bgon"]
    scx, scy = registers["scxin0"], registers["scyin0"]
    pncn0 = registers["pncn0"]
    frame = bytearray(WIDTH * HEIGHT * 2)
    for y in range(HEIGHT):
        for x in range(WIDTH):
            px = (scx + x) & 511
            py = (scy + y) & 511
            cx, cy, dx, dy = px >> 3, py >> 3, px & 7, py & 7
            pnt_offset = (cy * PNT_COLUMNS + cx) * 2
            pnt_word = (pnt[pnt_offset] << 8) | pnt[pnt_offset + 1]
            palette = ((pnt_word >> 12) & 0x0F) | (((pncn0 >> 5) & 0x07) << 4)
            character = (pnt_word & 0x03FF) | ((pncn0 & 0x1F) << 10)
            if (pnt_word >> 10) & 1:
                dx = 7 - dx
            if (pnt_word >> 11) & 1:
                dy = 7 - dy
            cell_offset = character * CHARACTER_STRIDE + dy * 4 + (dx >> 2) * 2
            cell_word = (vram[cell_offset] << 8) | vram[cell_offset + 1]
            dot = (cell_word >> ((3 - (dx & 3)) * 4)) & 0x0F
            word = 0
            if (bgon & 1) and dot != 0:
                entry = cram[palette * 16 + dot]
                rgb = (((entry >> 10) & 0x1F) << 10) | (((entry >> 5) & 0x1F) << 5) | (entry & 0x1F)
                word = rgb | 0x8000
            offset = (y * WIDTH + x) * 2
            frame[offset] = (word >> 8) & 0xFF
            frame[offset + 1] = word & 0xFF
    return frame


def priority_from_surface(surface, sptype, scene, rules=None):
    """The 3-bit priority a sprite surface word selects through PRISA-PRISD."""
    if sptype == 0:
        pr = (surface >> rule_value(rules, "pr_type0_shift")) & rule_value(rules, "pr_type0_mask")
    else:
        pr = (surface >> rule_value(rules, "pr_type1_shift")) & rule_value(rules, "pr_type1_mask")
    field = PRIORITY_FIELDS[0x0F0 + (pr >> 1) * 2]
    shift = rule_value(rules, "pr_field_shift") if (pr & 1) else 0
    return (scene[field] >> shift) & 7


def load_scene(data, scene):
    """The named scene record and the validated global input."""
    require(isinstance(data, dict), "frame_input")
    registers = data.get("registers")
    require(isinstance(registers, dict), "frame_registers")
    require(registers.get("tvmd") == 0x8000 and registers.get("chctla") == 0x0000,
            "frame_tuple")
    require(registers.get("bgon") in (0x0000, 0x0001), "frame_bgon")
    require(is_int(registers.get("pncn0")) and 0 <= registers["pncn0"] <= 0xFFFF, "frame_pncn0")
    for name in ("scxin0", "scyin0"):
        require(is_int(registers.get(name)) and 0 <= registers[name] <= 511, "frame_scroll")
    cram = data.get("cram")
    require(isinstance(cram, list) and len(cram) >= CRAM_ENTRIES and
            all(is_int(entry) and 0 <= entry <= 0xFFFF for entry in cram), "frame_cram")
    scenes = data.get("scenes")
    require(isinstance(scenes, list) and len(scenes) == len(SCENES), "frame_scenes")
    names = []
    for item in scenes:
        require(isinstance(item, dict) and isinstance(item.get("name"), str), "frame_scene")
        names.append(item["name"])
        require(item["sptype"] in (0, 1), "frame_sptype")
        require(is_int(item.get("prina")) and 0 <= item["prina"] <= 7, "frame_prina")
        for field in ("prisa", "prisb", "prisc", "prisd"):
            require(is_int(item.get(field)) and 0 <= item[field] <= 0xFFFF, "frame_priority")
        require(isinstance(item.get("command_words"), list), "frame_command_list")
    require(sorted(names) == sorted(SCENES) and len(set(names)) == len(names), "frame_scene_names")
    if is_int(scene):
        require(0 <= scene < len(scenes), "frame_scene_index")
        record_scene = scenes[scene]
    else:
        require(isinstance(scene, str), "frame_scene_name")
        matches = [item for item in scenes if item["name"] == scene]
        require(len(matches) == 1, "frame_scene_name")
        record_scene = matches[0]
    erase = data.get("erase")
    require(isinstance(erase, dict) and is_int(erase.get("x")) and is_int(erase.get("y")) and
            is_int(erase.get("width")) and is_int(erase.get("height")) and
            is_int(erase.get("fill")) and erase["width"] > 0 and erase["height"] > 0,
            "frame_erase")
    return registers, cram, record_scene


def compute_frame(scene, data=None, rules=None):
    """320x224 RGB555 words for one pinned scene, from the gate rules.

    The sprite surface word is (CMDCOLR & 0xFFF0) | code; the SPTYPE-selected
    priority index maps through PRISA-PRISD.  A zero priority is transparent,
    the larger priority wins and an equal priority gives the sprite the tie.
    """
    input_record = INPUT if data is None else data
    registers, cram, record_scene = load_scene(input_record, scene)
    source_vram = build_sprite_vram(input_record["sprite_source"])
    sprite_surface = draw_sprites(dict(record_scene, erase=input_record["erase"]),
                                  source_vram, rules)
    tile_frame = render_tile_marked(input_record, registers)
    prina = record_scene["prina"]
    sptype = record_scene["sptype"]
    frame = []
    for y in range(HEIGHT):
        row = []
        for x in range(WIDTH):
            sprite_index = (y * SURFACE_WIDTH + x) * 2
            tile_index = (y * WIDTH + x) * 2
            surface = (sprite_surface[sprite_index] << 8) | sprite_surface[sprite_index + 1]
            nbg0_word = (tile_frame[tile_index] << 8) | tile_frame[tile_index + 1]
            sprite_priority = priority_from_surface(surface, sptype, record_scene, rules)
            sprite_visible = (surface & 0x000F) != 0 and sprite_priority != 0
            nbg0_visible = (nbg0_word & 0x8000) != 0 and prina != 0
            if sprite_visible and (not nbg0_visible or sprite_priority >= prina):
                colour = cram[((surface >> 4) & 0x7F) * 16 + (surface & 0x0F)]
            elif nbg0_visible:
                colour = nbg0_word & 0x7FFF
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
    """Pinned input, every scene digest and literal rows, the relations and the mutation controls."""
    frames = []
    for name in SCENES:
        frame = compute_frame(name)
        frames.append({
            "name": name,
            "sha256": frame_sha256(frame),
            "literal_rows": {str(y): frame[y] for y in LITERAL_ROWS},
        })
    return {
        "schema_version": 1,
        "fixture": "original-command-game",
        "generator": SCRIPT,
        "model": ("independent profile-9 command-walk and per-pixel priority arithmetic from the "
                  "Phase 38 gate record; no emulator import and no renderer output"),
        "capture": {"width": WIDTH, "height": HEIGHT, "row_stride_bytes": WIDTH * 2,
                    "bytes": FRAME_BYTES, "pixel_format": CAPTURE_FORMAT},
        "input": INPUT,
        "frames": frames,
        "relations": {
            "larger_wins": "compare_larger draws the sprite over the tile because priority 3 is larger than PRINA 1",
            "equal_gives_sprite": "compare_tie draws the sprite over the tile because equal priority 2 gives the sprite the tie",
            "priority_zero_transparent": "compare_transparent publishes 0x0000 everywhere because both priorities are 0",
            "sptype_bit_width": "the same 0xE011 surface word selects priority 3 under SPTYPE 0 and priority 0 under SPTYPE 1",
            "control_walk": "the control scene fetches six records, draws three sprites and ends at 0x8000",
        },
        "mutation_control": {
            "jump_next_step": {"rule": "jump_next_step", "original": 32, "mutated": 16,
                               "expect": "walk differs"},
            "cmdlink_divisor": {"rule": "cmdlink_divisor", "original": 8, "mutated": 4,
                                "expect": "walk differs"},
            "alignment_mask": {"rule": "align_mask", "original": 31, "mutated": 15,
                               "expect": "walk differs"},
            "skip_draws": {"rule": "skip_draws", "original": False, "mutated": True,
                           "expect": "walk differs"},
            "word_cap": {"rule": "word_cap", "original": 4096, "mutated": 64,
                         "expect": "walk differs"},
            "pr_type0_shift": {"rule": "pr_type0_shift", "original": 14, "mutated": 13,
                               "expect": "frame differs"},
            "pr_field_shift": {"rule": "pr_field_shift", "original": 8, "mutated": 0,
                               "expect": "frame differs"},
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


# Self-check. Every literal below was worked out by hand from the frozen Phase
# 38 gate rules; none is produced by calling the function under test, so an
# oracle regenerated together with its vectors cannot pass by agreeing with itself.

def check_literals():
    control = compute_frame("control")
    require(control[0][:4] == [0x7C00, 0x0000, 0x7C00, 0x7C00], "literal_control_row0")
    require(control[0][8:12] == [0x7C00, 0x0000, 0x7C00, 0x7C00], "literal_control_x8")
    require(control[0][16:20] == [0x7C00, 0x0000, 0x7C00, 0x7C00], "literal_control_x16")
    require(all(word == 0x0000 for word in control[0][24:]), "literal_control_tail")
    type0 = compute_frame("priority_type0")
    require(type0[0][:4] == [0x7C00, 0x001F, 0x7C00, 0x7C00], "literal_type0")
    type1 = compute_frame("priority_type1")
    require(type1[0][:4] == [0x0000, 0x001F, 0x0000, 0x03E0], "literal_type1")
    larger = compute_frame("compare_larger")
    require(larger[0][:4] == [0x7C00, 0x001F, 0x7C00, 0x7C00], "literal_larger")
    tie = compute_frame("compare_tie")
    require(tie[0][:4] == [0x7C00, 0x001F, 0x7C00, 0x7C00], "literal_tie")
    transparent = compute_frame("compare_transparent")
    require(transparent[0][:4] == [0x0000, 0x0000, 0x0000, 0x0000], "literal_transparent")
    # Every pinned scene places its sprites at y=0, where the 512-wide sprite
    # surface and the 320-wide tile frame share a stride.  Move the type-0
    # sprite to y=1 so the two strides disagree: the sprite source publishes
    # codes 1, 0, 1, 1, so row 1 carries the sprite at x=0, 2 and 3 while the
    # tile cell's second row is empty, and a 320-stride sprite read would lose
    # the sprite entirely.
    shifted = copy_input()
    for scene in shifted["scenes"]:
        if scene["name"] == "priority_type0":
            scene["command_words"][0][7] = 1
    sprite_row = compute_frame("priority_type0", shifted)
    require(sprite_row[0][:4] == [0x0000, 0x001F, 0x0000, 0x03E0], "literal_sprite_above_y0")
    require(sprite_row[1][:4] == [0x7C00, 0x0000, 0x7C00, 0x7C00], "literal_sprite_at_y1")
    for name in SCENES:
        frame = compute_frame(name)
        for y in (1, 100, 223):
            require(all(word == 0x0000 for word in frame[y]), "literal_empty_row")
        require(all(word == 0x0000 for word in frame[0][24:]), "literal_tail")


def check_relation():
    larger = compute_frame("compare_larger")
    tie = compute_frame("compare_tie")
    for y in range(HEIGHT):
        for x in range(WIDTH):
            require(larger[y][x] == tie[y][x], "relation_larger_tie_equal")
    transparent = compute_frame("compare_transparent")
    for row in transparent:
        require(all(word == 0x0000 for word in row), "relation_transparent_zero")
    type0 = compute_frame("priority_type0")
    type1 = compute_frame("priority_type1")
    require(type0[0][0] == 0x7C00 and type1[0][0] == 0x0000, "relation_sptype_width")


def check_walk():
    control = walk(CONTROL_RECORDS)
    require(control["records"] == 6 and control["words"] == 96 and len(control["drawn"]) == 3,
            "walk_control")
    simple = walk(simple_records(0x2010))
    require(simple["records"] == 2 and simple["words"] == 32 and len(simple["drawn"]) == 1,
            "walk_simple")
    for records, code in (([[0x2000] + [0] * 15], "command_fault"),
                          ([[0x8001] + [0] * 15], "end_payload"),
                          ([[0x1000, 0x0002] + [0] * 14], "link_target")):
        try:
            walk(records)
        except OracleError as error:
            require(str(error) == code, "walk_refusal")
        else:
            raise OracleError("walk_refusal_accepted")
    try:
        walk(CONTROL_RECORDS, dict(DEFAULT_RULES, word_cap=64))
    except OracleError as error:
        require(str(error) == "list_exhausted", "walk_cap")
    else:
        raise OracleError("walk_cap_accepted")


def check_input():
    registers = INPUT["registers"]
    require(registers == {"tvmd": 0x8000, "bgon": 0x0001, "chctla": 0x0000,
                          "pncn0": 0x8000, "scxin0": 0x0080, "scyin0": 0x0000},
            "input_registers")
    require(INPUT["cram"][1] == 0x0000 and INPUT["cram"][2] == 0x001F and
            INPUT["cram"][3] == 0x03E0 and INPUT["cram"][17] == 0x7C00, "input_cram")
    require(INPUT["tiles"][0]["character"] == 0x100 and
            INPUT["tiles"][0]["words"] == [0x1203] + [0] * 15, "input_tile")
    require(INPUT["pnt"]["row0"][:16] == [0] * 16 and INPUT["pnt"]["row0"][16] == 0x0100 and
            INPUT["pnt"]["row0"][17:] == [0] * 47, "input_pnt")
    source = INPUT["sprite_source"]
    require(source["cmdsrca"] == 0x0100 and source["words"] == [0x1011, 0x0000], "input_sprite")
    require(INPUT["erase"] == {"x": 0, "y": 0, "width": 32, "height": 1, "fill": 0x0000},
            "input_erase")
    require([scene["name"] for scene in INPUT["scenes"]] == list(SCENES), "input_scenes")
    require(CONTROL_RECORDS[0][3] == 0x2010 and CONTROL_RECORDS[2][1] == 0x0010 and
            CONTROL_RECORDS[4][1] == 0x0018, "input_control_links")


def copy_input():
    return {
        "registers": dict(INPUT["registers"]),
        "cram": list(INPUT["cram"]),
        "tiles": [dict(entry, words=list(entry["words"])) for entry in INPUT["tiles"]],
        "pnt": {"rows": PNT_ROWS, "columns": PNT_COLUMNS, "row0": list(INPUT["pnt"]["row0"])},
        "sprite_source": dict(INPUT["sprite_source"], words=list(INPUT["sprite_source"]["words"])),
        "erase": dict(INPUT["erase"]),
        "scenes": [dict(scene, command_words=[list(words) for words in scene["command_words"]])
                   for scene in INPUT["scenes"]],
    }


def check_mutation():
    """Flip one rule at a time and require a differing frame or walk result."""
    baseline = walk_outcome(CONTROL_RECORDS)
    changed = dict(DEFAULT_RULES, jump_next_step=16)
    require(walk_outcome(CONTROL_RECORDS, changed) != baseline, "mutation_jump_next_step")
    changed = dict(DEFAULT_RULES, cmdlink_divisor=4)
    require(walk_outcome(CONTROL_RECORDS, changed) != baseline, "mutation_cmdlink_divisor")
    misaligned = [[0x1000, 0x0002] + [0] * 14]
    require(walk_outcome(misaligned) != walk_outcome(misaligned, dict(DEFAULT_RULES, align_mask=0x0F)),
            "mutation_align_mask")
    changed = dict(DEFAULT_RULES, skip_draws=True)
    require(len(walk(CONTROL_RECORDS, changed)["drawn"]) != len(walk(CONTROL_RECORDS)["drawn"]),
            "mutation_skip_draws")
    changed = dict(DEFAULT_RULES, word_cap=64)
    require(walk_outcome(CONTROL_RECORDS, changed) != baseline, "mutation_word_cap")
    # The control surface word 0x2011 reads priority 0 under type 0 (bits 15-14)
    # and priority 1 under the flipped bits 14-13; PRINA is 0, so only the
    # flipped rule publishes the sprite.
    data = copy_input()
    for scene in data["scenes"]:
        if scene["name"] == "control":
            scene["sptype"] = 0
    before = compute_frame("control", data)
    after = compute_frame("control", data, dict(DEFAULT_RULES, pr_type0_shift=13))
    require(before != after, "mutation_pr_type0_shift")
    # The control priority index is 1 (odd), so the field shift selects PRISA.
    before = compute_frame("control")
    after = compute_frame("control", None, dict(DEFAULT_RULES, pr_field_shift=0))
    require(before != after, "mutation_pr_field_shift")
    return 7


def check_validation():
    for raw in (b'{"a":1,"a":2}', b'{"a":NaN}', b'{"a":Infinity}'):
        try:
            parse_json(raw)
        except OracleError:
            pass
        else:
            raise OracleError("json_validation_accepted")
    bad = copy_input()
    bad["scenes"][0]["command_words"][0] = [0] * 15
    try:
        compute_frame("control", bad)
    except OracleError:
        pass
    else:
        raise OracleError("command_record_accepted")
    bad = copy_input()
    bad["cram"] = INPUT["cram"][:17]
    try:
        compute_frame("control", bad)
    except OracleError:
        pass
    else:
        raise OracleError("cram_shape_accepted")
    bad = copy_input()
    bad["scenes"] = bad["scenes"][:5]
    try:
        compute_frame("control", bad)
    except OracleError:
        pass
    else:
        raise OracleError("scene_count_accepted")


def check_capture():
    require(FRAME_BYTES == 143360 and WIDTH * HEIGHT == 71680, "capture_size")
    for name in SCENES:
        data = frame_bytes(compute_frame(name))
        require(len(data) == FRAME_BYTES, "capture_bytes")
        require(all(data[offset] & 0x80 == 0 for offset in range(0, len(data), 2)),
                "capture_bit15")


def self_check():
    checks = [("literals", check_literals), ("relation", check_relation),
              ("walk", check_walk), ("input", check_input),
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
    print("# command oracle self-check: " + ("PASS" if failed == 0 else "FAIL " + str(failed)))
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
