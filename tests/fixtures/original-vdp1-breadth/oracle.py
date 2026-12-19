#!/usr/bin/env python3
"""Independent profile-12 mode-4 decode and call/return oracle for the breadth guest.

This module is an independent reference generator for the Phase 66 profile-12
VDP1 breadth fixture.  It is authored from the frozen contract in
docs/vdp1-breadth-profile.md and the VDP1 user's manual: the 32-byte command
record with CMDCTRL at +0, CMDLINK at +2, CMDPMOD at +4, CMDCOLR at +6,
CMDSRCA at +8, CMDSIZE at +0x0a, CMDXA at +0x0c and CMDYA at +0x0e; END is bit
15 and only exactly 0x8000 with a zero payload terminates; JP is bits 14-12 and
profile 12 admits 000-111; jump next (000) advances +0x20; jump assign (001),
call (010) and skip-call (110) target CMDLINK * 8 on a 0x20 boundary below
0x7FFE0; return (011) and skip-return (111) pop the one resume slot
(call-site + 0x20) and ignore CMDLINK; a nested call or an empty return is a
typed fault; skip modes never draw and only JP 0/1 draw.

It models the exercised colour-mode-4 subset (CMDPMOD bits 5-3 == 4): one
16-bit source word per dot, the dot is the low 8 bits, bits 15-13 carry the
source PR/CC split, a non-zero CC is refused, 0xFF is the end code only under
ECD=0 and the second end code ends the row, 0x00 is transparent, and the
composed surface word is (CMDCOLR & 0x1F00) | (source & 0xE000) | dot.  The
CRAM index is ((word & 0x7FF) + (offset << 8)) & 0x7FF, with the mode-0 mirror
applied at write time.  The per-sprite priority reads SPTYPE 0 (PR1-PR0, bits
15-14), maps it through PRISA-PRISD, and a zero priority is transparent while a
non-zero one wins against a transparent NBG0.  Every scene is an 8x1 row with
SPTYPE 0, so the model resets the end-code count at each row and tests three CC
bits; the emulator does not reset the count after the first row and tests two
CC bits under SPTYPE 1, and this fixture exercises neither difference.

It imports only argparse, hashlib, json, pathlib and sys, shares no helper with
the deterministic core, the public contract or the runner, never loads or runs
any of them, and reads only the files named on its command line.  Every expected
pixel is recomputed from the pinned scene inputs with its own address
arithmetic; no renderer output supplies an expectation.  --self-check mutates
one rule at a time (twelve flips, including the 4-bit dot mask and a disabled
return slot) and requires a differing frame or walk result, and its stale-vector
control flips one literal row in a copy of the committed vectors and requires
the vector comparison to disagree, so neither a copied expectation nor a
self-agreeing oracle can pass.  The capture layout is 320x224 big-endian
RGB555, 143360 bytes, bit 15 clear.  This is a software-model observation, not
hardware evidence.
"""

import argparse
import hashlib
import json
import pathlib
import sys

SCRIPT = "tests/fixtures/original-vdp1-breadth/oracle.py"

WIDTH, HEIGHT = 320, 224
SURFACE_WIDTH, SURFACE_HEIGHT = 512, 256
FRAME_BYTES = WIDTH * HEIGHT * 2
FILE_LIMIT = 64 * 1024
LITERAL_ROWS = (0, 1, 100, 223)
RECORD_BYTES = 32
CMD_WORD_CAP = 4096
CMD_TARGET_MAX = 0x7FFE0
CRAM_WORDS = 2048
CRAM_MIRROR = CRAM_WORDS // 2
CAPTURE_FORMAT = "big-endian RGB555 with bit 15 clear"
SCENES = ("call_return", "alias", "offset", "end_code", "priority")

# Every rule the walk, the mode-4 decode and the priority model apply.  The
# self-check flips one of these at a time; the committed vectors record the
# default values.
DEFAULT_RULES = {
    "jump_next_step": RECORD_BYTES,
    "cmdlink_divisor": 8,
    "align_mask": 0x1F,
    "word_cap": CMD_WORD_CAP,
    "resume_offset": 0x20,
    "slot_disabled": False,
    "cram_index_mask": 0x7FF,
    "sprite_offset_shift": 8,
    "mode4_dot_mask": 0xFF,
    "pr_type0_shift": 14,
    "pr_type0_mask": 0x3,
    "pr_type1_shift": 13,
    "pr_type1_mask": 0x7,
    "pr_field_shift": 8,
    "end_code": 0xFF,
}

PRIORITY_FIELDS = (0x0F0, 0x0F2, 0x0F4, 0x0F6)
PRIORITY_NAMES = ("prisa", "prisb", "prisc", "prisd")


class OracleError(Exception):
    """A stated formula, policy or file precondition does not hold."""


def require(condition, code):
    if not condition:
        raise OracleError(code)


def is_int(value):
    return type(value) is int


def record(ctrl, link=0, pmod=0, colr=0, srca=0, size=0, xa=0, ya=0):
    """One 16-word command record: the eight used words and eight zero words."""
    return [ctrl, link, pmod, colr, srca, size, xa, ya, 0, 0, 0, 0, 0, 0, 0, 0]


def draw(colr, srca=0x0100, size=0x0101, xa=0, ya=0, pmod=0x0020):
    return record(0x0000, pmod=pmod, colr=colr, srca=srca, size=size, xa=xa, ya=ya)


def end_record():
    return record(0x8000)


def scene(name, registers, cram_writes, source_words, commands):
    return {"name": name, "registers": registers, "cram_writes": cram_writes,
            "source_words": source_words, "commands": commands}


# The pinned input record.  The guest writes constants only; these are authored
# literals, not renderer outputs.  Each scene carries the register state, the
# cumulative CRAM writes (the mode-0 mirror is applied at write time), the
# source words at byte 0x800 and the sparse command records for that scene.
INPUT = {
    "registers": {"tvmd": 0x8000, "ramctl": 0x0000, "chctla": 0x0000, "ccctl": 0x0000},
    "erase": {"x": 0, "y": 0, "width": 32, "height": 1, "fill": 0x0000},
    "scenes": [
        scene(
            "call_return",
            {"bgon": 0x0000, "spctl": 0x0000, "prisa": 0x0002, "prina": 0x0001,
             "spcaos_offset": 0x0000},
            [[0x2CD, 0x7C1F], [0x3CD, 0x03E0]],
            [0x00CD] * 8,
            [
                {"offset": 0x000, "words": record(0x2000, link=0x0020)},
                {"offset": 0x020, "words": draw(0x1300, xa=0x0008)},
                {"offset": 0x040, "words": end_record()},
                {"offset": 0x100, "words": draw(0x1200, xa=0x0000)},
                {"offset": 0x120, "words": record(0x3000, link=0x0040)},
            ],
        ),
        scene(
            "alias",
            {"bgon": 0x0000, "spctl": 0x0000, "prisa": 0x0002, "prina": 0x0001,
             "spcaos_offset": 0x0000},
            [[0x2CD, 0x7C1F], [0x3CD, 0x03E0], [0x2CD, 0x001F], [0x6CD, 0x7C1F]],
            [0x00CD] * 8,
            [
                {"offset": 0x000, "words": draw(0x1600, xa=0x0010)},
                {"offset": 0x020, "words": end_record()},
            ],
        ),
        scene(
            "offset",
            {"bgon": 0x0000, "spctl": 0x0000, "prisa": 0x0002, "prina": 0x0001,
             "spcaos_offset": 0x0003},
            [[0x2CD, 0x7C1F], [0x3CD, 0x03E0], [0x2CD, 0x001F], [0x6CD, 0x7C1F],
             [0x2CD, 0x001F], [0x5CD, 0x7C1F]],
            [0x00CD] * 8,
            [
                {"offset": 0x000, "words": draw(0x1200, xa=0x0018)},
                {"offset": 0x020, "words": end_record()},
            ],
        ),
        scene(
            "end_code",
            {"bgon": 0x0000, "spctl": 0x0000, "prisa": 0x0002, "prina": 0x0001,
             "spcaos_offset": 0x0000},
            [[0x2CD, 0x7C1F], [0x3CD, 0x03E0], [0x2CD, 0x001F], [0x6CD, 0x7C1F],
             [0x2CD, 0x001F], [0x5CD, 0x7C1F], [0x2FF, 0x03E0]],
            [0x00CD, 0x00FF, 0x00FF, 0x00CD, 0x00CD, 0x00CD, 0x00CD, 0x00CD],
            [
                {"offset": 0x000, "words": draw(0x1200, xa=0x0000)},
                {"offset": 0x020, "words": end_record()},
            ],
        ),
        scene(
            "priority",
            {"bgon": 0x0001, "spctl": 0x0000, "prisa": 0x0000, "prina": 0x0001,
             "spcaos_offset": 0x0000, "prisb": 0x0300},
            [[0x2CD, 0x7C1F], [0x3CD, 0x03E0], [0x2CD, 0x001F], [0x6CD, 0x7C1F],
             [0x2CD, 0x001F], [0x5CD, 0x7C1F], [0x2FF, 0x03E0]],
            [0xC0CD] * 8,
            [
                {"offset": 0x000, "words": draw(0x1200, xa=0x0000)},
                {"offset": 0x020, "words": end_record()},
            ],
        ),
    ],
}


def rule_value(rules, name):
    return DEFAULT_RULES[name] if rules is None else rules[name]


def build_command_vram(commands):
    """A sparse byte image with each record's 32 bytes at its offset."""
    require(isinstance(commands, list) and commands, "command_list")
    end = 0
    for entry in commands:
        require(isinstance(entry, dict) and is_int(entry.get("offset")), "command_entry")
        offset = entry["offset"]
        require(offset >= 0 and (offset & 0x1F) == 0, "command_offset")
        words = entry.get("words")
        require(isinstance(words, list) and len(words) == 16 and
                all(is_int(word) and 0 <= word <= 0xFFFF for word in words), "command_record")
        end = max(end, offset + RECORD_BYTES)
    vram = bytearray(end)
    for entry in commands:
        base = entry["offset"]
        for index, word in enumerate(entry["words"]):
            vram[base + 2 * index] = (word >> 8) & 0xFF
            vram[base + 2 * index + 1] = word & 0xFF
    return vram


def read_word(vram, offset):
    """One big-endian word at a byte offset; unwritten command VRAM reads as zero."""
    if offset < 0 or offset + 2 > len(vram):
        return 0
    return (vram[offset] << 8) | vram[offset + 1]


def walk(commands, rules=None):
    """Re-derive the command-list walk from the contract rules.

    Returns the fetched record and word counts and the drawn records.  Raises
    OracleError on a refused JP, a non-zero END payload, a bad CMDLINK target, a
    nested call, an empty return or an exhausted word cap.
    """
    vram = build_command_vram(commands)
    step = rule_value(rules, "jump_next_step")
    divisor = rule_value(rules, "cmdlink_divisor")
    align = rule_value(rules, "align_mask")
    cap = rule_value(rules, "word_cap")
    resume_offset = rule_value(rules, "resume_offset")
    slot_disabled = rule_value(rules, "slot_disabled")
    offset = 0
    words = 0
    drawn = []
    return_address = None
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
        require((ctrl & 0x0FFF) == 0, "command_fault")
        if jp in (1, 5, 2, 6):
            target = command[1] * divisor
            require((target & align) == 0 and target <= CMD_TARGET_MAX, "link_target")
            next_offset = target
        elif jp in (3, 7):
            require(return_address is not None, "return_empty")
            next_offset = return_address
            return_address = None
        else:
            next_offset = offset + step
        require(next_offset <= CMD_TARGET_MAX, "link_target")
        if jp in (2, 6):
            require(return_address is None, "call_nested")
            resume = offset + resume_offset
            require((resume & align) == 0 and resume <= CMD_TARGET_MAX, "link_target")
            # slot_disabled models a call that does not push the resume onto the
            # one return slot; the later JP 3 then takes the empty-return fault.
            if not slot_disabled:
                return_address = resume
        if jp in (0, 1):
            drawn.append(command)
        offset = next_offset


def walk_outcome(commands, rules=None):
    """A stable string for one walk: 'ok:records:words:drawn' or 'error:<code>'."""
    try:
        result = walk(commands, rules)
    except OracleError as error:
        return "error:" + str(error)
    return "ok:%d:%d:%d" % (result["records"], result["words"], len(result["drawn"]))


def signed16(value):
    return value - 0x10000 if value >= 0x8000 else value


def build_source_vram(words):
    """A byte image of the authored source words starting at byte 0x800."""
    require(isinstance(words, list) and 1 <= len(words) <= 64 and
            all(is_int(word) and 0 <= word <= 0xFFFF for word in words), "sprite_source")
    vram = bytearray(0x800 + len(words) * 2)
    for index, word in enumerate(words):
        vram[0x800 + 2 * index] = (word >> 8) & 0xFF
        vram[0x800 + 2 * index + 1] = word & 0xFF
    return vram


def build_cram(writes):
    """Apply the ordered CRAM writes with the mode-0 mirror at write time."""
    require(isinstance(writes, list), "cram_writes")
    cram = {}
    for entry in writes:
        require(isinstance(entry, list) and len(entry) == 2 and
                all(is_int(value) for value in entry), "cram_write")
        index, value = entry
        require(0 <= index < CRAM_WORDS and 0 <= value <= 0xFFFF, "cram_write")
        cram[index] = value
        if index < CRAM_MIRROR:
            cram[index + CRAM_MIRROR] = value
    return cram


def draw_sprites(scene_record, rules=None):
    """The 512x256 sprite surface after the erase and every drawn record."""
    source_vram = build_source_vram(scene_record["source_words"])
    surface = bytearray(SURFACE_WIDTH * SURFACE_HEIGHT * 2)
    erase = scene_record["erase"]
    for row in range(erase["y"], erase["y"] + erase["height"]):
        for column in range(erase["x"], erase["x"] + erase["width"]):
            if 0 <= row < SURFACE_HEIGHT and 0 <= column < SURFACE_WIDTH:
                offset = (row * SURFACE_WIDTH + column) * 2
                surface[offset] = (erase["fill"] >> 8) & 0xFF
                surface[offset + 1] = erase["fill"] & 0xFF
    dot_mask = rule_value(rules, "mode4_dot_mask")
    end_code = rule_value(rules, "end_code")
    result = walk(scene_record["commands"], rules)
    for command in result["drawn"]:
        pmod, colr, srca, size = command[2], command[3], command[4], command[5]
        require((pmod & 0xFF5F) == 0 and ((pmod >> 3) & 7) == 4, "command_pmod")
        require((colr & 0x00FF) == 0, "command_cmdcolr")
        require((srca & 3) == 0, "command_cmdsrca")
        require((size & 0xC000) == 0, "command_cmdsize")
        width = ((size >> 8) & 63) * 8
        height = size & 255
        pixels = width * height
        if pixels == 0:
            continue
        span = pixels * 2
        base = srca * 8
        require(base + span <= len(source_vram), "sprite_source_range")
        x = signed16(command[6])
        y = signed16(command[7])
        ecd = (pmod >> 7) & 1
        end_codes = 0
        pixel = 0
        while pixel < pixels:
            if pixel % width == 0:
                end_codes = 0
            word = read_word(source_vram, base + pixel * 2)
            dot = word & dot_mask
            require(((word >> 11) & 7) == 0, "command_source_cc")
            if ecd == 0 and dot == end_code:
                end_codes += 1
                if end_codes == 2:
                    pixel += width - 1 - pixel % width
            elif dot != 0:
                sw = (colr & 0x1F00) | (word & 0xE000) | dot
                sx = x + pixel % width
                sy = y + pixel // width
                if 0 <= sx < SURFACE_WIDTH and 0 <= sy < SURFACE_HEIGHT:
                    offset = (sy * SURFACE_WIDTH + sx) * 2
                    surface[offset] = (sw >> 8) & 0xFF
                    surface[offset + 1] = sw & 0xFF
            pixel += 1
    return surface


def priority_index(surface_word, sptype, rules=None):
    if sptype == 0:
        return (surface_word >> rule_value(rules, "pr_type0_shift")) & \
            rule_value(rules, "pr_type0_mask")
    return (surface_word >> rule_value(rules, "pr_type1_shift")) & \
        rule_value(rules, "pr_type1_mask")


def priority_value(scene_record, pr, rules=None):
    registers = scene_record["registers"]
    field = PRIORITY_NAMES[pr >> 1]
    value = registers.get(field, 0x0000)
    shift = rule_value(rules, "pr_field_shift") if (pr & 1) else 0
    return (value >> shift) & 7


def compute_frame(name, data=None, rules=None):
    """320x224 RGB555 words for one pinned scene, from the contract rules.

    The sprite is opaque when its low 8-bit dot is non-zero; a non-zero priority
    wins against a transparent NBG0.  The CRAM index is
    ((word & 0x7FF) + (offset << 8)) & 0x7FF.  No tile data is authored, so the
    NBG0 plane is transparent in every scene.
    """
    input_record = INPUT if data is None else data
    scenes = input_record["scenes"]
    require(isinstance(scenes, list) and len(scenes) == len(SCENES), "frame_scenes")
    matches = [item for item in scenes if item["name"] == name]
    require(len(matches) == 1, "frame_scene_name")
    scene_record = matches[0]
    registers = dict(input_record["registers"])
    registers.update(scene_record["registers"])
    require(registers["tvmd"] == 0x8000 and registers["chctla"] == 0x0000, "frame_tuple")
    require(registers["bgon"] in (0x0000, 0x0001), "frame_bgon")
    require(0 <= registers["spctl"] <= 0x0001, "frame_spctl")
    require(0 <= registers["prina"] <= 7, "frame_prina")
    require(0 <= registers["spcaos_offset"] <= 7, "frame_spcaos_offset")
    cram = build_cram(scene_record["cram_writes"])
    surface = draw_sprites(dict(scene_record, erase=input_record["erase"]), rules)
    sptype = registers["spctl"] & 0x0F
    offset_shift = rule_value(rules, "sprite_offset_shift")
    index_mask = rule_value(rules, "cram_index_mask")
    frame = []
    for y in range(HEIGHT):
        row = []
        for x in range(WIDTH):
            index = (y * SURFACE_WIDTH + x) * 2
            surface_word = (surface[index] << 8) | surface[index + 1]
            colour = 0
            if (surface_word & 0x00FF) != 0:
                priority = priority_value(scene_record, priority_index(surface_word, sptype, rules),
                                          rules)
                if priority != 0:
                    cram_index = ((surface_word & index_mask) +
                                  (registers["spcaos_offset"] << offset_shift)) & index_mask
                    colour = cram.get(cram_index, 0x0000)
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
        items = [pad + json.dumps(key) + ": " + dump_json(item, depth + 1)
                 for key, item in value.items()]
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
        "fixture": "original-vdp1-breadth",
        "generator": SCRIPT,
        "model": ("independent profile-12 mode-4 decode, command walk and call/return arithmetic "
                  "from the VDP1 breadth contract; no emulator import and no renderer output"),
        "capture": {"width": WIDTH, "height": HEIGHT, "row_stride_bytes": WIDTH * 2,
                    "bytes": FRAME_BYTES, "pixel_format": CAPTURE_FORMAT},
        "input": INPUT,
        "frames": frames,
        "relations": {
            "call_return": "the call scene draws record 8 through the JP 2 call and record 1 through the JP 3 return to the call-site + 0x20 resume slot",
            "alias": "the alias scene reads CRAM[0x6cd] because the 0x6cd store is above the mode-0 mirror boundary; a 0x3ff mask would read CRAM[0x2cd]",
            "offset": "SPCAOS bits 6-4 = 3 add 0x300 to the CRAM index, so the offset scene reads CRAM[0x5cd]",
            "end_code": "the second 0x00ff dot ends the row under ECD=0, so the 0x2ff entry is never published",
            "priority": "the type-0 source word's PR bits 15-14 = 3 select PRISB's high field (priority 3) over PRINA 1",
        },
        "mutation_control": {
            "jump_next_step": {"rule": "jump_next_step", "original": 32, "mutated": 16,
                               "expect": "walk differs"},
            "cmdlink_divisor": {"rule": "cmdlink_divisor", "original": 8, "mutated": 4,
                                "expect": "walk differs"},
            "align_mask": {"rule": "align_mask", "original": 31, "mutated": 7,
                           "expect": "walk differs"},
            "word_cap": {"rule": "word_cap", "original": 4096, "mutated": 16,
                         "expect": "walk differs"},
            "resume_offset": {"rule": "resume_offset", "original": 32, "mutated": 0,
                              "expect": "walk differs"},
            "cram_index_mask": {"rule": "cram_index_mask", "original": 2047, "mutated": 1023,
                                "expect": "frame differs"},
            "sprite_offset_shift": {"rule": "sprite_offset_shift", "original": 8, "mutated": 0,
                                    "expect": "frame differs"},
            "pr_type0_shift": {"rule": "pr_type0_shift", "original": 14, "mutated": 13,
                               "expect": "frame differs"},
            "pr_field_shift": {"rule": "pr_field_shift", "original": 8, "mutated": 0,
                               "expect": "frame differs"},
            "end_code": {"rule": "end_code", "original": 255, "mutated": 0,
                         "expect": "frame differs"},
            "mode4_dot_mask": {"rule": "mode4_dot_mask", "original": 255, "mutated": 15,
                               "expect": "frame differs"},
            "slot_disabled": {"rule": "slot_disabled", "original": False, "mutated": True,
                              "expect": "walk differs"},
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


# Self-check. Every literal below was worked out by hand from the VDP1 breadth
# contract; none is produced by calling the function under test, so an oracle
# regenerated together with its vectors cannot pass by agreeing with itself.

def check_literals():
    call = compute_frame("call_return")
    require(call[0][:4] == [0x7C1F, 0x7C1F, 0x7C1F, 0x7C1F], "literal_call_x0")
    require(call[0][8:12] == [0x03E0, 0x03E0, 0x03E0, 0x03E0], "literal_call_x8")
    require(all(word == 0x0000 for word in call[0][16:]), "literal_call_tail")
    alias = compute_frame("alias")
    require(alias[0][:4] == [0x0000, 0x0000, 0x0000, 0x0000], "literal_alias_x0")
    require(alias[0][16:20] == [0x7C1F, 0x7C1F, 0x7C1F, 0x7C1F], "literal_alias_x16")
    require(alias[0][0] != alias[0][16], "literal_alias_discriminator")
    offset = compute_frame("offset")
    require(offset[0][24:28] == [0x7C1F, 0x7C1F, 0x7C1F, 0x7C1F], "literal_offset_x24")
    require(all(word == 0x0000 for word in offset[0][:24]), "literal_offset_before")
    end_code = compute_frame("end_code")
    require(end_code[0][:4] == [0x001F, 0x0000, 0x0000, 0x0000], "literal_end_code")
    require(all(word == 0x0000 for word in end_code[0][1:]), "literal_end_code_row")
    priority = compute_frame("priority")
    require(priority[0][:4] == [0x001F, 0x001F, 0x001F, 0x001F], "literal_priority")
    for name in SCENES:
        frame = compute_frame(name)
        for y in (1, 100, 223):
            require(all(word == 0x0000 for word in frame[y]), "literal_empty_row")
        require(all(word == 0x0000 for word in frame[0][32:]), "literal_tail")


def check_relation():
    alias = compute_frame("alias")
    # A 0x3ff-masking decoder reads CRAM[0x2cd] = 0x001F; the correct 11-bit
    # index reads CRAM[0x6cd] = 0x7C1F.  The assertion is two-sided.
    require(alias[0][16] == 0x7C1F and alias[0][16] != 0x001F, "relation_alias")
    call = compute_frame("call_return")
    require(call[0][0] == 0x7C1F and call[0][8] == 0x03E0, "relation_call_two_colours")
    offset = compute_frame("offset")
    require(offset[0][24] == 0x7C1F and offset[0][0] == 0x0000, "relation_offset")
    end_code = compute_frame("end_code")
    require(end_code[0][0] == 0x001F and end_code[0][1] == 0x0000, "relation_end_code")
    priority = compute_frame("priority")
    require(priority[0][0] == 0x001F, "relation_priority")


def check_walk():
    call = walk(INPUT["scenes"][0]["commands"])
    require(call["records"] == 5 and call["words"] == 80 and len(call["drawn"]) == 2,
            "walk_call")
    simple = walk(INPUT["scenes"][1]["commands"])
    require(simple["records"] == 2 and simple["words"] == 32 and len(simple["drawn"]) == 1,
            "walk_simple")
    for commands, code in (
            ([{"offset": 0, "words": record(0x9000)}], "end_payload"),
            ([{"offset": 0, "words": record(0x1000, link=0x0002)}], "link_target"),
            ([{"offset": 0, "words": record(0x3000)}], "return_empty")):
        try:
            walk(commands)
        except OracleError as error:
            require(str(error) == code, "walk_refusal")
        else:
            raise OracleError("walk_refusal_accepted")
    # A nested call holds one resume slot; a second call without a return faults.
    nested = [{"offset": 0x00, "words": record(0x2000, link=0x0004)},
              {"offset": 0x20, "words": record(0x2000, link=0x0008)}]
    try:
        walk(nested)
    except OracleError as error:
        require(str(error) == "call_nested", "walk_nested")
    else:
        raise OracleError("walk_nested_accepted")


def check_input():
    require(INPUT["registers"] == {"tvmd": 0x8000, "ramctl": 0x0000, "chctla": 0x0000,
                                   "ccctl": 0x0000}, "input_registers")
    require(INPUT["erase"] == {"x": 0, "y": 0, "width": 32, "height": 1, "fill": 0x0000},
            "input_erase")
    require([scene["name"] for scene in INPUT["scenes"]] == list(SCENES), "input_scenes")
    call = INPUT["scenes"][0]
    require(call["commands"][0]["words"][0] == 0x2000 and
            call["commands"][0]["words"][1] == 0x0020, "input_call")
    require(call["commands"][4]["words"][0] == 0x3000 and
            call["commands"][4]["words"][1] == 0x0040, "input_return")


def copy_input():
    return json.loads(json.dumps(INPUT))


def check_mutation():
    """Flip one rule at a time and require a differing frame or walk result."""
    call_commands = INPUT["scenes"][0]["commands"]
    baseline = walk_outcome(call_commands)
    require(walk_outcome(call_commands, dict(DEFAULT_RULES, jump_next_step=16)) != baseline,
            "mutation_jump_next_step")
    require(walk_outcome(call_commands, dict(DEFAULT_RULES, cmdlink_divisor=4)) != baseline,
            "mutation_cmdlink_divisor")
    misaligned = [{"offset": 0, "words": record(0x1000, link=0x0003)}]
    require(walk_outcome(misaligned) !=
            walk_outcome(misaligned, dict(DEFAULT_RULES, align_mask=0x07)),
            "mutation_align_mask")
    require(walk_outcome(call_commands, dict(DEFAULT_RULES, word_cap=16)) != baseline,
            "mutation_word_cap")
    require(walk_outcome(call_commands, dict(DEFAULT_RULES, resume_offset=0x00)) != baseline,
            "mutation_resume_offset")
    alias = compute_frame("alias")
    require(alias != compute_frame("alias", None, dict(DEFAULT_RULES, cram_index_mask=0x3FF)),
            "mutation_cram_index_mask")
    offset = compute_frame("offset")
    require(offset != compute_frame("offset", None, dict(DEFAULT_RULES, sprite_offset_shift=0)),
            "mutation_sprite_offset_shift")
    priority = compute_frame("priority")
    require(priority != compute_frame("priority", None, dict(DEFAULT_RULES, pr_type0_shift=13)),
            "mutation_pr_type0_shift")
    require(priority != compute_frame("priority", None, dict(DEFAULT_RULES, pr_field_shift=0)),
            "mutation_pr_field_shift")
    end_code = compute_frame("end_code")
    require(end_code != compute_frame("end_code", None, dict(DEFAULT_RULES, end_code=0x00)),
            "mutation_end_code")
    # A 4-bit dot mask is the inherited decode profile 12 replaces: the golden
    # dot 0xCD would resolve 0x0D and a different CRAM entry, so the frame moves.
    call = compute_frame("call_return")
    require(call != compute_frame("call_return", None,
                                  dict(DEFAULT_RULES, mode4_dot_mask=0x0F)),
            "mutation_mode4_dot_mask")
    # A JP 2 call that does not push the resume leaves the JP 3 return empty, so
    # the walk faults instead of resuming at call-site + 0x20.
    require(walk_outcome(call_commands, dict(DEFAULT_RULES, slot_disabled=True)) != baseline,
            "mutation_slot_disabled")
    return 12


def check_stale_vector():
    """A copied expectation must not agree with itself.

    Load the committed vectors beside this oracle, confirm they equal a fresh
    build (so the control is not vacuous), then flip one literal row value in an
    in-memory copy and require the same first_difference comparison that
    --check-vectors uses to report a mismatch. The committed file is read only.
    """
    path = pathlib.Path(__file__).resolve().parent / "expected-vectors.json"
    committed = parse_json(read_bounded(path))
    require(first_difference(committed, build_vectors(), "document") is None,
            "stale_baseline")
    row = committed["frames"][0]["literal_rows"][str(LITERAL_ROWS[0])]
    require(isinstance(row, list) and row and is_int(row[0]), "stale_row")
    row[0] ^= 1
    require(first_difference(committed, build_vectors(), "document") is not None,
            "stale_vectors_agreed")


def check_validation():
    for raw in (b'{"a":1,"a":2}', b'{"a":NaN}', b'{"a":Infinity}'):
        try:
            parse_json(raw)
        except OracleError:
            pass
        else:
            raise OracleError("json_validation_accepted")
    bad = copy_input()
    bad["scenes"][0]["commands"][0]["words"] = [0] * 15
    try:
        compute_frame("call_return", bad)
    except OracleError:
        pass
    else:
        raise OracleError("command_record_accepted")
    bad = copy_input()
    bad["scenes"][0]["commands"][3]["words"][2] = 0x0000
    try:
        compute_frame("call_return", bad)
    except OracleError:
        pass
    else:
        raise OracleError("mode0_accepted")
    bad = copy_input()
    bad["scenes"] = bad["scenes"][:4]
    try:
        compute_frame("call_return", bad)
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
              ("mutation", check_mutation), ("stale_vector", check_stale_vector),
              ("validation", check_validation), ("capture", check_capture)]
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
    print("# original-vdp1-breadth oracle self-check: " + ("PASS" if failed == 0 else "FAIL " + str(failed)))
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
