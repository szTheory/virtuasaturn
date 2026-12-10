#!/usr/bin/env python3
"""Bounded original tile-game contract, admission and failure controls."""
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
MEASUREMENTS = dict(readiness_tick=475136, scroll_tick=475136, final_tick=615318)
SCROLL = dict(scx=0, next_scx=1, shift="left", wrap=512)
SHIFT_ROWS = (0, 3, 7)
LITERAL_ROWS = (0, 3, 7, 8, 100, 223)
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


def literal_pixel(x: int, y: int, scx: int) -> int:
    """Independent literal arithmetic from docs/tile-profile.md.

    PNT cell = plane dot / 8; only PNT row 0 and cells 16..63 are written.  The
    two authored 4bpp cells are uniform (0x1111 / 0x2222), the dot is the
    high-nibble-leftmost nibble, and CRAM[1]/CRAM[2] are 0x001f / 0x7c00.
    """
    px = (scx + x) & 511
    py = y & 511
    cx, cy = px // 8, py // 8
    if cy != 0 or cx < 16:
        return 0
    character = 0x100 if cx % 2 == 0 else 0x101
    dx = px & 7
    cell_word = 0x1111 if character == 0x100 else 0x2222
    dot = (cell_word >> ((3 - (dx & 3)) * 4)) & 0x0F
    if dot == 1:
        return 0x001F
    if dot == 2:
        return 0x7C00
    return 0


def record(process: dict) -> dict:
    validate_process(process)
    require(type(process["return_code"]) is int and process["return_code"] >= 0, "child_crash")
    require(not process["stderr"], "unexpected_stderr")
    return decode(process["stdout"])


def validate_record(r: dict, manifest: dict) -> None:
    require(r.get("status") == "pass", "original_tile_game_status")
    frames = r.get("frames")
    require(isinstance(frames, list) and len(frames) == 2, "original_tile_game_frames")
    for index, frame in enumerate(frames):
        require(isinstance(frame, dict) and
                set(frame) == {"capture_index", "rgb555_sha256"}, "original_tile_game_frame_schema")
        integer(frame.get("capture_index"), index)
        digest = frame.get("rgb555_sha256")
        require(isinstance(digest, str) and len(digest) == 64 and
                all(character in "0123456789abcdef" for character in digest),
                "original_tile_game_frame_digest")
    require(r.get("scroll") == SCROLL, "original_tile_game_scroll")
    require(type(r.get("vblank_in")) is int and r["vblank_in"] > 0, "original_tile_game_vblank")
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
    for y in SHIFT_ROWS:
        for x in range(319):
            require(word(captures[1], x, y) == word(captures[0], x + 1, y),
                    "original_tile_game_shift")
    for index, scx in ((0, 0), (1, 1)):
        for y in LITERAL_ROWS:
            for x in range(320):
                require(word(captures[index], x, y) == literal_pixel(x, y, scx),
                        "original_tile_game_literal")


def validate_contract(r: dict, captures: dict[int, bytes], manifest: dict) -> None:
    validate_record(r, manifest)
    validate_captures(captures, r)


def validate_admission(admission: dict, manifest: dict, fixture: bytes) -> None:
    require(admission.get("status") == "admitted" and
            admission.get("fixture") == "original-tile-game", "admission_identity")
    identity = manifest.get("source_identity")
    require(isinstance(identity, dict), "manifest_identity")
    require(admission.get("source_sha256") == identity.get("program_sha256") and
            admission.get("linker_script_sha256") == identity.get("linker_script_sha256"),
            "admission_source")
    image = manifest["memory_contract"]["image_identity"]
    require(len(fixture) == image["program_bin_bytes"] and
            hashlib.sha256(fixture).hexdigest() == image["program_bin_sha256"],
            "fixture_identity")
    for build in ("primary", "repeat"):
        entry = admission.get(build)
        require(isinstance(entry, dict) and
                entry.get("binary_size") == image["program_bin_bytes"] and
                entry.get("binary_sha256") == image["program_bin_sha256"] and
                entry.get("elf_sha256") == image["program_elf_sha256"],
                "admission_identity")
    require(ADMISSION_CONTROLS <= set(admission.get("negative_admission_tests") or []),
            "admission_controls")


def read_captures(directory: Path) -> dict[int, bytes]:
    captures = {}
    for index, name in ((0, "frame0"), (1, "frame1")):
        captures[index] = bounded_read(directory / (name + ".rgb555"), FRAME_BYTES)
    return captures


def controls(correct: dict, r: dict, captures: dict[int, bytes], manifest: dict,
             admission: dict) -> None:
    altered = copy.deepcopy(r)
    altered["scroll"]["next_scx"] = 2
    expect_rejected(lambda: validate_contract(altered, captures, manifest),
                    "original_tile_game_scroll")

    altered = copy.deepcopy(r)
    altered["status"] = "fail"
    expect_rejected(lambda: validate_contract(altered, captures, manifest),
                    "original_tile_game_status")

    altered = copy.deepcopy(r)
    altered["frames"][0]["rgb555_sha256"] = "0" * 64
    expect_rejected(lambda: validate_contract(altered, captures, manifest),
                    "capture_digest")

    wrong_pixel = dict(captures)
    frame0 = bytearray(captures[0])
    offset = 2 * (0 * 320 + 128)
    frame0[offset] = 0x00
    frame0[offset + 1] = 0x00
    wrong_pixel[0] = bytes(frame0)
    altered = copy.deepcopy(r)
    altered["frames"][0]["rgb555_sha256"] = hashlib.sha256(wrong_pixel[0]).hexdigest()
    expect_rejected(lambda: validate_contract(altered, wrong_pixel, manifest),
                    "original_tile_game_shift")

    wrong_scroll = dict(captures)
    wrong_scroll[1] = captures[0]
    altered = copy.deepcopy(r)
    altered["frames"][1]["rgb555_sha256"] = hashlib.sha256(captures[0]).hexdigest()
    expect_rejected(lambda: validate_contract(altered, wrong_scroll, manifest),
                    "original_tile_game_shift")

    wrong_colour = {index: bytes(data) for index, data in captures.items()}
    for index in (0, 1):
        mutated = bytearray(wrong_colour[index])
        for y in LITERAL_ROWS:
            for x in range(320):
                current = word(mutated, x, y)
                replacement = 0x001F if current == 0x7C00 else 0x7C00 if current == 0x001F else 0
                offset = 2 * (y * 320 + x)
                mutated[offset] = (replacement >> 8) & 0xFF
                mutated[offset + 1] = replacement & 0xFF
        wrong_colour[index] = bytes(mutated)
    altered = copy.deepcopy(r)
    for index in (0, 1):
        altered["frames"][index]["rgb555_sha256"] = hashlib.sha256(wrong_colour[index]).hexdigest()
    expect_rejected(lambda: validate_contract(altered, wrong_colour, manifest),
                    "original_tile_game_literal")

    mutated_manifest = copy.deepcopy(manifest)
    mutated_manifest["observed_measurements"]["readiness_tick"] += 1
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
    process = collect(["/nonexistent/original-tile-game-control"], deadline=0.25)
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
        require(irregular["frames"] == r["frames"] and irregular["scroll"] == r["scroll"] and
                irregular["vblank_in"] == r["vblank_in"], "partition_invariance")

        controls(correct, r, captures, manifest, admission)
        evidence = dict(schema_version=1, status="pass", measurements=MEASUREMENTS,
                        successful_child_seconds=child_seconds,
                        total_seconds=time.monotonic() - start,
                        captures={index: hashlib.sha256(data).hexdigest()
                                  for index, data in captures.items()},
                        observation=r,
                        controls="actual_api_and_expectation_failures_plus_process_rejections")
        (args.capture_dir / "evidence.json").write_text(json.dumps(evidence, indent=2) + "\n")
        print("Original tile game contract passed; two literal frames, the one-dot left "
              "relation, admission and bounded controls verified.")
        return 0
    except (Rejected, OSError, KeyError, TypeError, ValueError) as error:
        print("Original tile game runner: " + str(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
