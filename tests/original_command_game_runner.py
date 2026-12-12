#!/usr/bin/env python3
"""Bounded original profile-9 command-list contract, admission and failure controls."""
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
SCENES = 6
LITERAL_ROWS = (0, 1, 100, 223)
# Measured from the first successful regular observation run; the builder and the
# fixture manifest pin the same values.
FIRST_FRAME_TICK = 401408
FRAME_TICKS = [401408, 483328, 569344, 651264, 733184, 815104]
# Per-scene work info.  Scene 0 is the command-list control (six fetched
# records, three drawn 8x1 sprites); scenes 1-5 are one drawn 8x1 sprite plus
# END.  The EDSR bit-1 reset preserves the prior latch as bit 0, so every scene
# after the first reports edsr 3.
WORK = [
    {"command_records": 6, "command_words": 96, "source_reads": 24,
     "drawing_writes": 9, "edsr": 2},
    {"command_records": 2, "command_words": 32, "source_reads": 8,
     "drawing_writes": 3, "edsr": 3},
    {"command_records": 2, "command_words": 32, "source_reads": 8,
     "drawing_writes": 3, "edsr": 3},
    {"command_records": 2, "command_words": 32, "source_reads": 8,
     "drawing_writes": 3, "edsr": 3},
    {"command_records": 2, "command_words": 32, "source_reads": 8,
     "drawing_writes": 3, "edsr": 3},
    {"command_records": 2, "command_words": 32, "source_reads": 8,
     "drawing_writes": 3, "edsr": 3},
]
MEASUREMENTS = {"first_frame_tick": FIRST_FRAME_TICK, "scene_ticks": FRAME_TICKS}
# The negative scene's jump-call record (JP=2) stops the machine with
# VS_GUEST_FAULT_GRAPHICS_COMMAND at the command address.
REFUSAL = {"present": 1, "kind": 8, "stop_reason": 3, "address": 0x05C00000,
           "address_valid": 1, "pc_valid": 0}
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


def literal_pixel(x: int, y: int, scene: int) -> int:
    """Independent literal arithmetic from the frozen Phase 38 gate record.

    Scene 0 (control): PRINA=0, SPTYPE 1, PRISA register 1 = priority 1.  Three
    8x1 indexed sprites at x=0, 8, 16 on row 0 with source codes 1,0,1,1;
    CMDCOLR 0x2010 resolves CRAM[17]=0x7c00.  Scenes 1-5 latch the same tile
    (row-0 dots 1,2,0,3 resolve CRAM[1]=0x0000, CRAM[2]=0x001f, transparent,
    CRAM[3]=0x03e0) and one 8x1 sprite (codes 1,0,1,1, palette 1 =
    CRAM[17]=0x7c00).  The first four row-0 pixels are the pinned literals below;
    every other pixel is transparent.
    """
    if y != 0 or not 0 <= scene < SCENES:
        return 0
    if scene == 0:
        codes = (1, 0, 1, 1, 0, 0, 0, 0)
        if x < 24:
            base = (x // 8) * 8
            if codes[x - base]:
                return 0x7C00
        return 0
    row0 = (
        (0x7C00, 0x0000, 0x7C00, 0x7C00),
        (0x7C00, 0x001F, 0x7C00, 0x7C00),
        (0x0000, 0x001F, 0x0000, 0x03E0),
        (0x7C00, 0x001F, 0x7C00, 0x7C00),
        (0x7C00, 0x001F, 0x7C00, 0x7C00),
        (0x0000, 0x0000, 0x0000, 0x0000),
    )
    return row0[scene][x] if x < 4 else 0


def record(process: dict) -> dict:
    validate_process(process)
    require(type(process["return_code"]) is int and process["return_code"] >= 0, "child_crash")
    require(not process["stderr"], "unexpected_stderr")
    return decode(process["stdout"])


def validate_scenes(r: dict) -> None:
    scenes = r.get("scenes")
    require(isinstance(scenes, list) and len(scenes) == SCENES, "original_command_game_scenes")
    for index, scene in enumerate(scenes):
        require(isinstance(scene, dict) and
                set(scene) == {"frame_id", "capture_index", "tick", "work"},
                "original_command_game_scene_schema")
        integer(scene.get("frame_id"), index + 1)
        integer(scene.get("capture_index"), index)
        integer(scene.get("tick"), FRAME_TICKS[index])
        work = scene.get("work")
        require(isinstance(work, dict) and
                set(work) == {"command_records", "command_words", "source_reads",
                              "drawing_writes", "edsr"},
                "original_command_game_work_schema")
        require(work == WORK[index], "original_command_game_work")
    for index in range(1, SCENES):
        require(scenes[index]["tick"] > scenes[index - 1]["tick"],
                "original_command_game_tick_order")


def validate_refusal(r: dict) -> None:
    refusal = r.get("refusal")
    require(isinstance(refusal, dict) and
            set(refusal) == {"present", "kind", "stop_reason", "address",
                             "address_valid", "pc_valid"},
            "original_command_game_refusal_schema")
    require(refusal == REFUSAL, "original_command_game_refusal")


def validate_record(r: dict, manifest: dict) -> None:
    require(r.get("status") == "pass", "original_command_game_status")
    frames = r.get("frames")
    require(isinstance(frames, list) and len(frames) == SCENES, "original_command_game_frames")
    for index, frame in enumerate(frames):
        require(isinstance(frame, dict) and
                set(frame) == {"capture_index", "rgb555_sha256"},
                "original_command_game_frame_schema")
        integer(frame.get("capture_index"), index)
        digest = frame.get("rgb555_sha256")
        require(isinstance(digest, str) and len(digest) == 64 and
                all(character in "0123456789abcdef" for character in digest),
                "original_command_game_frame_digest")
    validate_scenes(r)
    validate_refusal(r)
    integer(r.get("first_frame_tick"), FIRST_FRAME_TICK)
    observed = manifest.get("observed_measurements")
    require(observed == MEASUREMENTS, "manifest_measurements")


def validate_captures(captures: dict[int, bytes], r: dict) -> None:
    for index in range(SCENES):
        data = captures[index]
        require(len(data) == FRAME_BYTES, "capture_bytes")
        require(hashlib.sha256(data).hexdigest() == r["frames"][index]["rgb555_sha256"],
                "capture_digest")
        require(all(data[offset] & 0x80 == 0 for offset in range(0, len(data), 2)),
                "capture_bit15")
        for y in LITERAL_ROWS:
            for x in range(320):
                require(word(data, x, y) == literal_pixel(x, y, index),
                        "original_command_game_literal")


def validate_contract(r: dict, captures: dict[int, bytes], manifest: dict) -> None:
    validate_record(r, manifest)
    validate_captures(captures, r)


def validate_admission(admission: dict, manifest: dict, fixture: bytes) -> None:
    require(admission.get("status") == "admitted" and
            admission.get("fixture") == "original-command-game", "admission_identity")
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
    return {index: bounded_read(directory / f"frame{index}.rgb555", FRAME_BYTES)
            for index in range(SCENES)}


def controls(correct: dict, r: dict, captures: dict[int, bytes], manifest: dict,
             admission: dict) -> None:
    altered = copy.deepcopy(r)
    altered["status"] = "fail"
    expect_rejected(lambda: validate_contract(altered, captures, manifest),
                    "original_command_game_status")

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
                    "original_command_game_literal")

    altered = copy.deepcopy(r)
    altered["scenes"][0]["work"]["command_records"] = 1
    expect_rejected(lambda: validate_contract(altered, captures, manifest),
                    "original_command_game_work")

    altered = copy.deepcopy(r)
    altered["refusal"]["kind"] = 1
    expect_rejected(lambda: validate_contract(altered, captures, manifest),
                    "original_command_game_refusal")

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
    process = collect(["/nonexistent/original-command-game-control"], deadline=0.25)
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
        require(irregular["frames"] == r["frames"], "partition_invariance")
        # The observed tick is chunk-quantized and differs between partitions;
        # the frame identity and work info must agree exactly.
        require([(scene["frame_id"], scene["work"]) for scene in irregular["scenes"]] ==
                [(scene["frame_id"], scene["work"]) for scene in r["scenes"]],
                "partition_invariance_scenes")

        controls(correct, r, captures, manifest, admission)
        evidence = dict(schema_version=1, status="pass", measurements=manifest["observed_measurements"],
                        successful_child_seconds=child_seconds,
                        total_seconds=time.monotonic() - start,
                        captures={index: hashlib.sha256(data).hexdigest()
                                  for index, data in captures.items()},
                        observation=r,
                        controls="actual_api_and_expectation_failures_plus_process_rejections")
        (args.capture_dir / "evidence.json").write_text(json.dumps(evidence, indent=2) + "\n")
        print("Original command game contract passed; the command-list control frame, its "
              "work info, admission and bounded controls verified.")
        return 0
    except (Rejected, OSError, KeyError, TypeError, ValueError) as error:
        print("Original command game runner: " + str(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
