#!/usr/bin/env python3
"""Independent address-error oracle for the original profile-10 guest.

This module is an independent reference model for the Phase 53 address-error
contract. It is authored from the pinned rules in docs/address-error-contract.md
and the SH-2 manual citations recorded there, not from the C implementation:

  * the vector table address is VBR + 4 x vector, so vector 9 (CPU address
    error) is VBR+0x24;
  * a faulting data access saves the faulting instruction address; a faulting
    fetch saves the faulting fetch address; a fault in a delay slot saves the
    latched branch target (the delay-slot rule wins for both data and fetch
    faults in a slot);
  * the exception frame stores SR at SP-4 and PC at SP-8, the final SP is SP-8,
    and the modeled write order is SR-then-PC;
  * address-error entry saves SR as-is, sets S=1, clears T and leaves IMASK
    unchanged;
  * the handler is read from the vector table at VBR+0x24.

It imports only argparse, hashlib, json, pathlib and sys, shares no helper with
the deterministic core, the public contract or the runner, never loads or runs
any of them, and reads only the files named on its command line.  --self-check
mutates one rule at a time (vector offset, data saved-PC rule, fetch saved-PC
rule, delay-slot precedence, stack offsets, write order, SR transform) and
requires a differing result, so a copied expectation cannot agree with itself.
The write-order rule is checked against the ordered-write trace, not the final
stack words: both orders produce identical final memory.  This is a
software-model observation, not hardware evidence.
"""

import argparse
import hashlib
import json
import pathlib
import sys

SCRIPT = "tests/fixtures/original-address-error/oracle.py"
FILE_LIMIT = 64 * 1024

WIDTH, HEIGHT = 320, 224
ROW_STRIDE = WIDTH * 2
FRAME_BYTES = WIDTH * HEIGHT * 2
CAPTURE_FORMAT = "big-endian RGB555 with bit 15 clear"

VBR = 0x060E0100
STACK_POINTER = 0x060F8000
INITIAL_SR = 0x000000F0
SR_S = 0x00000002
SR_T = 0x00000001
FRAME_SHA256 = "a86ec569c1f0a83ad0e5961bc6e3a3da5068765d59d4c1e51dcc30f7d3fb39e1"
FRAME_ROW0 = (0x0000, 0x001F, 0x0000, 0x03E0)
SCENES = ("data_alignment", "data_range", "fetch")

# Every rule the model applies.  The self-check flips one of these at a time;
# the committed vectors record the default values.
DEFAULT_RULES = {
    "vector_offset": 0x24,
    "data_saved_pc": "instruction",
    "fetch_saved_pc": "fetch_address",
    "delay_slot_precedence": True,
    "sr_offset": 4,
    "pc_offset": 8,
    "write_order": ("sr", "pc"),
    "sr_set_s": True,
    "sr_clear_t": True,
}

# Pinned input: the guest's VBR, bounded stack and initial SR, the three guest
# fault scenes and one modeled delay-slot data fault (the guest does not run it;
# it pins the delay-slot precedence rule independently).  Every address is a
# project-authored literal; the oracle recomputes the expected values from the
# rules, never from the C implementation.
INPUT = {
    "vbr": VBR,
    "stack_pointer": STACK_POINTER,
    "initial_sr": INITIAL_SR,
    "scenes": [
        {"name": "data_alignment", "kind": 1, "fault": "data",
         "saved_pc": 0x0600409C, "delay_slot": False, "latched_target": 0x0600409C},
        {"name": "data_range", "kind": 2, "fault": "data",
         "saved_pc": 0x060040BC, "delay_slot": False, "latched_target": 0x060040BC},
        {"name": "fetch", "kind": 3, "fault": "fetch",
         "saved_pc": 0x060040E1, "delay_slot": False, "latched_target": 0x060040E1,
         "aligned_instruction": 0x060040E0},
    ],
    "delay_slot_scene": {
        "name": "delay_slot_data", "kind": 4, "fault": "data",
        "saved_pc": 0x06004100, "delay_slot": True, "latched_target": 0x06004200,
    },
}


class OracleError(Exception):
    """A stated formula, policy or file precondition does not hold."""


def require(condition, code):
    if not condition:
        raise OracleError(code)


def is_int(value):
    return type(value) is int


def rule_value(rules, name):
    return DEFAULT_RULES[name] if rules is None else rules[name]


def compute_scene(scene, input_record=None, rules=None):
    """Re-derive one scene's saved PC, frame words, SR and ordered-write trace."""
    record = INPUT if input_record is None else input_record
    require(isinstance(scene, dict) and isinstance(record, dict), "scene_input")
    vbr = record["vbr"]
    sp = record["stack_pointer"]
    sr = record["initial_sr"]
    require(is_int(vbr) and is_int(sp) and is_int(sr), "input_integer")
    require(scene["fault"] in ("data", "fetch"), "scene_fault")

    vector_address = vbr + rule_value(rules, "vector_offset")
    if scene["delay_slot"] and rule_value(rules, "delay_slot_precedence"):
        saved_pc = scene["latched_target"]
    elif scene["fault"] == "data":
        saved_pc = (scene["saved_pc"] if rule_value(rules, "data_saved_pc") == "instruction"
                    else scene["saved_pc"] + 2)
    else:
        saved_pc = (scene["saved_pc"] if rule_value(rules, "fetch_saved_pc") == "fetch_address"
                    else scene["saved_pc"] + 2)

    pc_address = sp - rule_value(rules, "pc_offset")
    sr_address = sp - rule_value(rules, "sr_offset")
    live_sr = sr
    if rule_value(rules, "sr_set_s"):
        live_sr |= SR_S
    if rule_value(rules, "sr_clear_t"):
        live_sr &= ~SR_T

    write_trace = []
    for item in rule_value(rules, "write_order"):
        if item == "sr":
            write_trace.append([sr_address, sr])
        elif item == "pc":
            write_trace.append([pc_address, saved_pc])
        else:
            raise OracleError("write_order_item")

    return {
        "name": scene["name"],
        "kind": scene["kind"],
        "fault": scene["fault"],
        "vector_address": vector_address,
        "saved_pc": saved_pc,
        "stacked_sr": sr,
        "live_sr": live_sr,
        "stack_pc_address": pc_address,
        "stack_sr_address": sr_address,
        "final_sp": sp - 8,
        "delay_slot_target": scene["latched_target"],
        "write_order": list(rule_value(rules, "write_order")),
        "write_trace": write_trace,
    }


def walk(scenes, input_record=None, rules=None):
    """The ordered per-scene model results."""
    require(isinstance(scenes, list) and scenes, "scene_list")
    return [compute_scene(scene, input_record, rules) for scene in scenes]


def build_vectors():
    """The pinned input, the three guest scenes, the delay-slot vector and the frame marker."""
    scenes = walk(INPUT["scenes"])
    delay_slot = compute_scene(INPUT["delay_slot_scene"])
    return {
        "schema_version": 1,
        "fixture": "original-address-error",
        "generator": SCRIPT,
        "model": ("independent address-error arithmetic from the pinned contract; "
                  "no emulator import and no C implementation"),
        "capture": {"width": WIDTH, "height": HEIGHT, "row_stride_bytes": ROW_STRIDE,
                    "bytes": FRAME_BYTES, "pixel_format": CAPTURE_FORMAT},
        "input": INPUT,
        "scenes": scenes,
        "delay_slot": delay_slot,
        "frame_marker": {"width": WIDTH, "height": HEIGHT, "row_stride_bytes": ROW_STRIDE,
                         "rgb555_sha256": FRAME_SHA256, "row0": list(FRAME_ROW0)},
        "relations": {
            "vector_address": "every scene enters at VBR+0x24 = 0x060e0124",
            "data_saved_pc": "a faulting data access saves the faulting instruction address",
            "fetch_saved_pc": "a faulting fetch saves the faulting fetch address",
            "delay_slot": "a fault in a delay slot saves the latched branch target",
            "stack_frame": "SR at SP-4, PC at SP-8, final SP = SP-8, write order SR-then-PC",
            "sr_policy": "address-error entry saves SR as-is, sets S=1 and clears T",
        },
        "mutation_control": {
            "vector_offset": {"rule": "vector_offset", "original": 0x24, "mutated": 0x20,
                              "expect": "vector address differs"},
            "data_saved_pc": {"rule": "data_saved_pc", "original": "instruction",
                              "mutated": "next", "expect": "data saved PC differs"},
            "fetch_saved_pc": {"rule": "fetch_saved_pc", "original": "fetch_address",
                               "mutated": "next", "expect": "fetch saved PC differs"},
            "delay_slot_precedence": {"rule": "delay_slot_precedence", "original": True,
                                      "mutated": False, "expect": "delay-slot saved PC differs"},
            "stack_offsets": {"rule": "sr_offset", "original": 4, "mutated": 8,
                              "expect": "stack address differs"},
            "write_order": {"rule": "write_order", "original": ["sr", "pc"],
                            "mutated": ["pc", "sr"], "expect": "write trace differs"},
            "sr_transform": {"rule": "sr_set_s", "original": True, "mutated": False,
                             "expect": "live SR differs"},
        },
    }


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


# Self-check.  Every literal below was worked out by hand from the pinned
# contract; none is produced by calling the function under test, so an oracle
# regenerated together with its vectors cannot pass by agreeing with itself.

def check_literals():
    scenes = walk(INPUT["scenes"])
    require([scene["name"] for scene in scenes] == list(SCENES), "literal_names")
    require(scenes[0]["vector_address"] == 0x060E0124, "literal_vector")
    require(scenes[0]["saved_pc"] == 0x0600409C, "literal_data_alignment")
    require(scenes[1]["saved_pc"] == 0x060040BC, "literal_data_range")
    require(scenes[2]["saved_pc"] == 0x060040E1, "literal_fetch")
    require([scene["kind"] for scene in scenes] == [1, 2, 3], "literal_kinds")


def check_stack():
    scene = walk(INPUT["scenes"])[0]
    require(scene["stack_pc_address"] == 0x060F7FF8, "stack_pc_address")
    require(scene["stack_sr_address"] == 0x060F7FFC, "stack_sr_address")
    require(scene["final_sp"] == 0x060F7FF8, "stack_final_sp")
    require(scene["write_order"] == ["sr", "pc"], "stack_write_order")
    require(scene["write_trace"] == [[0x060F7FFC, 0x000000F0],
                                     [0x060F7FF8, 0x0600409C]], "stack_write_trace")


def check_sr():
    for scene in walk(INPUT["scenes"]):
        require(scene["stacked_sr"] == 0x000000F0, "sr_stacked")
        require(scene["live_sr"] == 0x000000F2, "sr_live")


def check_delay_slot():
    scene = compute_scene(INPUT["delay_slot_scene"])
    require(scene["delay_slot_target"] == 0x06004200, "delay_slot_target")
    require(scene["saved_pc"] == 0x06004200, "delay_slot_saved_pc")
    flipped = compute_scene(INPUT["delay_slot_scene"],
                            rules=dict(DEFAULT_RULES, delay_slot_precedence=False))
    require(flipped["saved_pc"] == 0x06004100, "delay_slot_precedence")


def check_input():
    require(INPUT["vbr"] == 0x060E0100 and INPUT["stack_pointer"] == 0x060F8000 and
            INPUT["initial_sr"] == 0x000000F0, "input_tuple")
    require([scene["name"] for scene in INPUT["scenes"]] == list(SCENES), "input_scenes")
    require(INPUT["delay_slot_scene"]["delay_slot"] is True and
            INPUT["delay_slot_scene"]["latched_target"] == 0x06004200, "input_delay_slot")


def check_capture():
    require(FRAME_BYTES == 143360 and WIDTH * HEIGHT == 71680, "capture_size")
    require(len(FRAME_SHA256) == 64 and len(FRAME_ROW0) == 4, "capture_marker")


def check_mutation():
    """Flip one rule at a time and require a differing scene result or write trace."""
    def signature(rules):
        return (walk(INPUT["scenes"], rules=rules),
                compute_scene(INPUT["delay_slot_scene"], rules=rules))

    baseline = signature(DEFAULT_RULES)
    flips = [
        ("mutation_vector_offset", dict(DEFAULT_RULES, vector_offset=0x20)),
        ("mutation_data_saved_pc", dict(DEFAULT_RULES, data_saved_pc="next")),
        ("mutation_fetch_saved_pc", dict(DEFAULT_RULES, fetch_saved_pc="next")),
        ("mutation_delay_slot_precedence", dict(DEFAULT_RULES, delay_slot_precedence=False)),
        ("mutation_stack_offsets", dict(DEFAULT_RULES, sr_offset=8)),
        ("mutation_write_order", dict(DEFAULT_RULES, write_order=("pc", "sr"))),
        ("mutation_sr_transform", dict(DEFAULT_RULES, sr_set_s=False)),
    ]
    for code, rules in flips:
        require(signature(rules) != baseline, code)
    return len(flips)


def self_check():
    checks = [("literals", check_literals), ("stack", check_stack), ("sr", check_sr),
              ("delay_slot", check_delay_slot), ("input", check_input),
              ("mutation", check_mutation), ("capture", check_capture)]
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
    print("# address error oracle self-check: " + ("PASS" if failed == 0 else "FAIL " + str(failed)))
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
