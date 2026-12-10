#!/usr/bin/env python3
"""Bounded original indexed/priority contract, admission and failure controls."""
from __future__ import annotations

import argparse
import copy
import hashlib
import json
from pathlib import Path
import sys
import time

sys.dont_write_bytecode = True
from interaction_record import collect, bounded_read
from vdp1_diagnostic_contract_runner import Rejected, require, validate_process, expect_rejected

FRAME_BYTES = 143360
MEASUREMENTS = {"first_frame_tick": 401408, "second_frame_tick": 471816}
PRIORITY = [1, 3]
LITERAL_ROWS = (0, 1, 100, 223)
ROW0 = {1: [0x7C00, 0x001F, 0x7C00, 0x7C00], 3: [0x0000, 0x001F, 0x7C00, 0x03E0]}
ADMISSION_CONTROLS = {
    "reject_changed_source",
    "reject_changed_linker",
    "reject_changed_product_identity",
    "reject_changed_expected_layout",
    "reject_changed_observed_measurements",
    "reject_changed_recipe",
    "reject_malformed_tool_identity",
}


def pairs(items):
    result = {}
    for key, value in items:
        require(key not in result, "duplicate_json_key")
        result[key] = value
    return result


def decode(data: bytes) -> dict:
    require(0 < len(data) <= 65536, "record_size")
    try:
        value = json.loads(data.decode("utf-8"), object_pairs_hook=pairs,
            parse_constant=lambda _: (_ for _ in ()).throw(Rejected("nonfinite_json")))
    except Rejected:
        raise
    except (ValueError, UnicodeError) as error:
        raise Rejected("malformed_json") from error
    require(isinstance(value, dict), "record_object")
    return value


def integer(value, expected=None):
    require(type(value) is int and value >= 0 and (expected is None or value == expected),
            "integer_field")


def word(data: bytes, x: int, y: int) -> int:
    offset = 2 * (y * 320 + x)
    return (data[offset] << 8) | data[offset + 1]


def literal_pixel(x: int, y: int, prina: int) -> int:
    """Independent literal arithmetic from the Phase 34 gate record.

    Tile: SCX=128, SCY=0, PNT cell 16 -> character 0x100; only cell word 0 is
    written (0x1203, dots 0..3 = 1,2,0,3); CRAM[1]=0x0000, CRAM[2]=0x001f,
    CRAM[3]=0x03e0.  Sprite: 8x1 at (0,0), bank 1, source 0x1011 (codes
    1,0,1,1), CRAM[17]=0x7c00.  Sprite priority 2 versus PRINA; the larger wins,
    a tie gives the sprite the pixel, PRINA=0 or code/dot 0 is transparent.
    """
    cram_dot = (0x0000, 0x0000, 0x001F, 0x03E0)
    codes = (1, 0, 1, 1)
    px = (128 + x) & 511
    py = y & 511
    cx, cy = px // 8, py // 8
    dx, dy = px & 7, py & 7
    tile_opaque = False
    tile_colour = 0
    if prina != 0 and cy == 0 and cx == 16:
        # Row 0 holds two words; only word 0 is written (0x1203).
        cell_word = 0x1203 if (dy == 0 and dx < 4) else 0x0000
        dot = (cell_word >> ((3 - (dx & 3)) * 4)) & 0x0F
        if dot != 0:
            tile_opaque = True
            tile_colour = cram_dot[dot & 3]
    sprite_opaque = False
    sprite_colour = 0
    if y == 0 and x < 8:
        code = codes[x] if x < 4 else 0
        if code != 0:
            sprite_opaque = True
            sprite_colour = 0x7C00
    if tile_opaque and sprite_opaque:
        return tile_colour if prina > 2 else sprite_colour
    if tile_opaque:
        return tile_colour
    if sprite_opaque:
        return sprite_colour
    return 0


def record(process: dict) -> dict:
    validate_process(process)
    require(type(process["return_code"]) is int and process["return_code"] >= 0, "child_crash")
    require(not process["stderr"], "unexpected_stderr")
    return decode(process["stdout"])


def validate_record(r: dict, manifest: dict) -> None:
    require(r.get("status") == "pass", "original_indexed_game_status")
    frames = r.get("frames")
    require(isinstance(frames, list) and len(frames) == 2, "original_indexed_game_frames")
    for index, frame in enumerate(frames):
        require(isinstance(frame, dict) and
                set(frame) == {"capture_index", "rgb555_sha256"},
                "original_indexed_game_frame_schema")
        integer(frame.get("capture_index"), index)
        digest = frame.get("rgb555_sha256")
        require(isinstance(digest, str) and len(digest) == 64 and
                all(character in "0123456789abcdef" for character in digest),
                "original_indexed_game_frame_digest")
    require(r.get("priority") == PRIORITY, "original_indexed_game_priority")
    integer(r.get("first_frame_tick"), MEASUREMENTS["first_frame_tick"])
    integer(r.get("second_frame_tick"), MEASUREMENTS["second_frame_tick"])
    require(r["second_frame_tick"] > r["first_frame_tick"],
            "original_indexed_game_tick_order")
    observed = manifest.get("observed_measurements")
    require(observed == MEASUREMENTS and all(type(value) is int for value in observed.values()),
            "manifest_measurements")


def validate_captures(captures: dict[int, bytes], r: dict) -> None:
    for index in (0, 1):
        data = captures[index]
        require(len(data) == FRAME_BYTES, "capture_bytes")
        require(hashlib.sha256(data).hexdigest() == r["frames"][index]["rgb555_sha256"],
                "capture_digest")
        require(all(data[offset] & 0x80 == 0 for offset in range(0, len(data), 2)),
                "capture_bit15")
    for index, prina in ((0, 1), (1, 3)):
        for y in LITERAL_ROWS:
            for x in range(320):
                require(word(captures[index], x, y) == literal_pixel(x, y, prina),
                        "original_indexed_game_literal")
        row0 = [word(captures[index], x, 0) for x in range(4)]
        require(row0 == ROW0[prina], "original_indexed_game_row0")
        require(word(captures[index], 8, 0) == 0 and word(captures[index], 319, 0) == 0,
                "original_indexed_game_row0_edges")
    # The two frames differ only where the priority comparator changes the owner
    # of an opaque pixel: row 0 x=0 (opaque black vs sprite blue) and x=3
    # (tile green vs sprite blue).
    for y in LITERAL_ROWS:
        for x in range(320):
            if y == 0 and x in (0, 3):
                continue
            require(word(captures[0], x, y) == word(captures[1], x, y),
                    "original_indexed_game_frame_relation")


def validate_contract(r: dict, captures: dict[int, bytes], manifest: dict) -> None:
    validate_record(r, manifest)
    validate_captures(captures, r)


def validate_admission(admission: dict, manifest: dict, fixture: bytes) -> None:
    require(admission.get("status") == "admitted" and
            admission.get("fixture") == "original-indexed-game", "admission_identity")
    identity = manifest.get("source_identity")
    require(isinstance(identity, dict), "manifest_identity")
    require(admission.get("source_sha256") == identity.get("program_sha256") and
            admission.get("linker_script_sha256") == identity.get("linker_script_sha256"),
            "admission_source")
    for build in ("primary", "repeat"):
        entry = admission.get(build)
        require(isinstance(entry, dict) and
                entry.get("binary_size") == len(fixture) and
                entry.get("binary_sha256") == hashlib.sha256(fixture).hexdigest(),
                "fixture_identity")
    require(admission["primary"] == admission["repeat"], "admission_reproducibility")
    require(ADMISSION_CONTROLS <= set(admission.get("negative_admission_tests") or []),
            "admission_controls")


def read_captures(directory: Path) -> dict[int, bytes]:
    return {0: bounded_read(directory / "frame0.rgb555", FRAME_BYTES),
            1: bounded_read(directory / "frame1.rgb555", FRAME_BYTES)}


def controls(correct: dict, r: dict, captures: dict[int, bytes], manifest: dict,
             admission: dict) -> None:
    altered = copy.deepcopy(r)
    altered["status"] = "fail"
    expect_rejected(lambda: validate_contract(altered, captures, manifest),
                    "original_indexed_game_status")

    altered = copy.deepcopy(r)
    altered["frames"][0]["rgb555_sha256"] = "0" * 64
    expect_rejected(lambda: validate_contract(altered, captures, manifest), "capture_digest")

    wrong_pixel = dict(captures)
    frame0 = bytearray(captures[0])
    offset = 2 * (0 * 320 + 0)
    frame0[offset] = 0x00
    frame0[offset + 1] = 0x00
    wrong_pixel[0] = bytes(frame0)
    altered = copy.deepcopy(r)
    altered["frames"][0]["rgb555_sha256"] = hashlib.sha256(wrong_pixel[0]).hexdigest()
    expect_rejected(lambda: validate_contract(altered, wrong_pixel, manifest),
                    "original_indexed_game_literal")

    wrong_priority = copy.deepcopy(r)
    wrong_priority["priority"] = [1, 2]
    expect_rejected(lambda: validate_contract(wrong_priority, captures, manifest),
                    "original_indexed_game_priority")

    mutated_manifest = copy.deepcopy(manifest)
    mutated_manifest["observed_measurements"] = {"first_frame_tick": 1}
    expect_rejected(lambda: validate_contract(r, captures, mutated_manifest),
                    "manifest_measurements")

    mutated_admission = copy.deepcopy(admission)
    mutated_admission["status"] = "built_not_admitted"
    expect_rejected(lambda: validate_admission(mutated_admission, manifest, b""),
                    "admission_identity")
    mutated_admission = copy.deepcopy(admission)
    mutated_admission["primary"]["binary_sha256"] = "0" * 64
    expect_rejected(lambda: validate_admission(mutated_admission, manifest, b""),
                    "fixture_identity")

    for code, expected in (("import time; time.sleep(2)", "child_timeout"),
                           ("import sys; sys.stdout.write('x'*70000)", "child_output_limit")):
        process = collect([sys.executable, "-c", code], deadline=0.25)
        require(process["reaped"], "control_not_reaped")
        expect_rejected(lambda: validate_process(process), expected)
    process = collect(["/nonexistent/original-indexed-game-control"], deadline=0.25)
    expect_rejected(lambda: validate_process(process), "harness_failure")
    process = collect([sys.executable, "-c", "import os,signal; os.kill(os.getpid(),signal.SIGTERM)"],
                      deadline=1)
    expect_rejected(lambda: record(process), "child_crash")
    for raw, expected in ((b"", "record_size"), (b"{}\n{}", "malformed_json"),
                          (b'{"status":"fail","status":"pass"}', "duplicate_json_key")):
        expect_rejected(lambda: decode(raw), expected)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner", required=True)
    parser.add_argument("--fixture", type=Path, required=True)
    parser.add_argument("--manifest", type=Path, required=True)
    parser.add_argument("--admission", type=Path, required=True)
    parser.add_argument("--capture-dir", type=Path, required=True)
    args = parser.parse_args()
    start = time.monotonic()
    try:
        manifest = decode(bounded_read(args.manifest, 65536))
        admission = decode(bounded_read(args.admission, 65536))
        fixture = bounded_read(args.fixture, 65536)
        validate_admission(admission, manifest, fixture)
        require(manifest.get("observed_measurements") == MEASUREMENTS,
                "manifest_measurements")
        args.capture_dir.mkdir(parents=True, exist_ok=True)
        child_start = time.monotonic()
        correct = collect([args.runner, "--fixture", str(args.fixture),
                           "--capture-dir", str(args.capture_dir),
                           "--partition", "regular"], deadline=10)
        child_seconds = time.monotonic() - child_start
        validate_process(correct)
        require(correct["return_code"] == 0 and not correct["stderr"], "child_exit")
        r = decode(correct["stdout"])
        captures = read_captures(args.capture_dir)
        validate_contract(r, captures, manifest)

        irregular_process = collect([args.runner, "--fixture", str(args.fixture),
                                     "--partition", "irregular"], deadline=10)
        validate_process(irregular_process)
        require(irregular_process["return_code"] == 0 and not irregular_process["stderr"],
                "irregular_child_exit")
        irregular = decode(irregular_process["stdout"])
        require(irregular.get("status") == "pass", "irregular_status")
        require(irregular["frames"] == r["frames"] and irregular["priority"] == r["priority"],
                "partition_invariance")

        controls(correct, r, captures, manifest, admission)
        evidence = dict(schema_version=1, status="pass", measurements=MEASUREMENTS,
                        successful_child_seconds=child_seconds,
                        total_seconds=time.monotonic() - start,
                        captures={index: hashlib.sha256(data).hexdigest()
                                  for index, data in captures.items()},
                        observation=r,
                        controls="actual_api_and_expectation_failures_plus_process_rejections")
        (args.capture_dir / "evidence.json").write_text(json.dumps(evidence, indent=2) + "\n")
        print("Original indexed game contract passed; the PRINA=1 and PRINA=3 literal frames, "
              "their priority relation, admission and bounded controls verified.")
        return 0
    except (Rejected, OSError, KeyError, TypeError, ValueError) as error:
        print("Original indexed game runner: " + str(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
