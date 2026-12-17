#!/usr/bin/env python3
"""Bounded original profile-11 dual-plane NBG1 contract, admission and failure controls."""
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
SCENES = 7
# Pinned from the first successful observation run; the builder validates the
# same frame digests against its own contract run.
FRAME_TICKS = [73728, 155648, 237568, 319488, 401408, 483328, 565248]
DIGESTS = [
    "3046a3342ddf07ccc40d37a85e3b9196c30fad880fafe503c8726319f0743b8a",
    "8aae69cb713f411fbe99b1c727d41a59c2b4221dbad59e25bb3dbe0060419734",
    "1e347b2b8ad2bde88176d2da0fe2d314b65d1a0af67aec904056902187c521f9",
    "ea1d1c8789a40d9896a50a166df2a472e4a4f1a1c52d8d297f937c1302a5bfc4",
    "3046a3342ddf07ccc40d37a85e3b9196c30fad880fafe503c8726319f0743b8a",
    "c7947903f8caddf7783f917171fcf7eb33cbacbfaa960172c21e1ab30366878e",
    "2d38cac0e94516076de252e3abfa98bb6bfd0123c63f7cd029ebcf1a69cd15ac",
]
# The independent row-0 literals: NBG0 (characters 0x200 dots 1,2,0,3) composed
# with NBG1 (characters 0x201/0x202) under the per-scene priority and scroll.
ROW0 = [
    (0x001F, 0x03E0, 0x03FF, 0x7C00),
    (0x001F, 0x03E0, 0x7C1F, 0x7C00),
    (0x001F, 0x03E0, 0x0000, 0x7C00),
    (0x001F, 0x03E0, 0x03FF, 0x7C00),
    (0x001F, 0x03E0, 0x03FF, 0x7C00),
    (0x001F, 0x03E0, 0x0000, 0x7C00),
    (0x001F, 0x03FF, 0x03FF, 0x7C00),
]
FIRST_FRAME_TICK = FRAME_TICKS[0]
MEASUREMENTS = {"frame_count": 7, "final_frame_id": 7}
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


def integer(value, expected=None, code="integer_field"):
    require(type(value) is int and value >= 0 and (expected is None or value == expected), code)


def word(data: bytes, x: int, y: int) -> int:
    offset = 2 * (y * 320 + x)
    return (data[offset] << 8) | data[offset + 1]


def digest(value) -> None:
    require(isinstance(value, str) and len(value) == 64 and
            all(character in "0123456789abcdef" for character in value),
            "original_nbg1_game_frame_digest")


def record(process: dict) -> dict:
    validate_process(process)
    require(type(process["return_code"]) is int and process["return_code"] >= 0, "child_crash")
    require(not process["stderr"], "unexpected_stderr")
    return decode(process["stdout"])


def validate_frames(r: dict) -> None:
    frames = r.get("frames")
    require(isinstance(frames, list) and len(frames) == SCENES, "original_nbg1_game_frames")
    for index, frame in enumerate(frames):
        require(isinstance(frame, dict) and
                set(frame) == {"capture_index", "rgb555_sha256"},
                "original_nbg1_game_frame_schema")
        integer(frame.get("capture_index"), index, "original_nbg1_game_frame_index")
        digest(frame.get("rgb555_sha256"))


def validate_scenes(r: dict) -> None:
    scenes = r.get("scenes")
    require(isinstance(scenes, list) and len(scenes) == SCENES,
            "original_nbg1_game_scenes")
    for index, scene in enumerate(scenes):
        require(isinstance(scene, dict) and
                set(scene) == {"frame_id", "capture_index", "tick"},
                "original_nbg1_game_scene_schema")
        integer(scene.get("frame_id"), index + 1, "original_nbg1_game_frame_id")
        integer(scene.get("capture_index"), index, "original_nbg1_game_scene_index")
        integer(scene.get("tick"), FRAME_TICKS[index], "original_nbg1_game_tick")
    for index in range(1, SCENES):
        require(scenes[index]["tick"] > scenes[index - 1]["tick"],
                "original_nbg1_game_tick_order")


def validate_record(r: dict, manifest: dict) -> None:
    require(r.get("status") == "pass", "original_nbg1_game_status")
    integer(r.get("profile"), 11, "original_nbg1_game_profile")
    validate_frames(r)
    validate_scenes(r)
    integer(r.get("first_frame_tick"), FIRST_FRAME_TICK, "original_nbg1_game_first_tick")
    require(r.get("stop_reason") == "waiting_for_interrupt", "original_nbg1_game_stop")
    integer(r.get("fault_kind"), 0, "original_nbg1_game_fault")
    require(manifest.get("observed_measurements") == MEASUREMENTS, "manifest_measurements")


def validate_captures(captures: dict[int, bytes], r: dict) -> None:
    require(set(captures) == set(range(SCENES)), "capture_set")
    for index in range(SCENES):
        data = captures[index]
        require(len(data) == FRAME_BYTES, "capture_bytes")
        require(hashlib.sha256(data).hexdigest() ==
                r["frames"][index]["rgb555_sha256"], "capture_digest")
        require(all(data[offset] & 0x80 == 0 for offset in range(0, len(data), 2)),
                "capture_bit15")
        for x, expected in enumerate(ROW0[index]):
            require(word(data, x, 0) == expected, "original_nbg1_game_literal")
        require(hashlib.sha256(data).hexdigest() == DIGESTS[index],
                "original_nbg1_game_scene_digest")


def validate_contract(r: dict, captures: dict[int, bytes], manifest: dict) -> None:
    validate_record(r, manifest)
    validate_captures(captures, r)


def validate_admission(admission: dict, manifest: dict, fixture: bytes) -> None:
    require(admission.get("status") == "admitted" and
            admission.get("fixture") == "original-nbg1-game", "admission_identity")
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
    product = manifest.get("memory_contract", {}).get("image_identity")
    if isinstance(product, dict) and product.get("program_bin_bytes"):
        require(admission.get("image_identity") == product, "manifest_product_identity")


def read_captures(directory: Path) -> dict[int, bytes]:
    return {index: bounded_read(directory / ("frame%d.rgb555" % index), FRAME_BYTES)
            for index in range(SCENES)}


def controls(r: dict, captures: dict[int, bytes], manifest: dict,
             admission: dict) -> None:
    altered = copy.deepcopy(r)
    altered["status"] = "fail"
    expect_rejected(lambda: validate_contract(altered, captures, manifest),
                    "original_nbg1_game_status")

    altered = copy.deepcopy(r)
    altered["frames"][0]["rgb555_sha256"] = "0" * 64
    expect_rejected(lambda: validate_contract(altered, captures, manifest), "capture_digest")

    wrong_pixel = dict(captures)
    frame0 = bytearray(captures[0])
    frame0[0] = 0x00
    frame0[1] = 0x01
    wrong_pixel[0] = bytes(frame0)
    altered = copy.deepcopy(r)
    altered["frames"][0]["rgb555_sha256"] = hashlib.sha256(wrong_pixel[0]).hexdigest()
    expect_rejected(lambda: validate_contract(altered, wrong_pixel, manifest),
                    "original_nbg1_game_literal")

    altered = copy.deepcopy(r)
    altered["scenes"][0]["frame_id"] = 7
    expect_rejected(lambda: validate_contract(altered, captures, manifest),
                    "original_nbg1_game_frame_id")

    altered = copy.deepcopy(r)
    altered["scenes"][1]["tick"] = 0
    expect_rejected(lambda: validate_contract(altered, captures, manifest),
                    "original_nbg1_game_tick")

    altered = copy.deepcopy(r)
    altered["stop_reason"] = "budget_exhausted"
    expect_rejected(lambda: validate_contract(altered, captures, manifest),
                    "original_nbg1_game_stop")

    mutated_manifest = copy.deepcopy(manifest)
    mutated_manifest["observed_measurements"] = {"frame_count": 6, "final_frame_id": 6}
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
    process = collect(["/nonexistent/original-nbg1-game-control"], deadline=0.25)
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
                           "--capture-dir", str(args.capture_dir)], deadline=10)
        child_seconds = time.monotonic() - child_start
        validate_process(correct)
        require(correct["return_code"] == 0 and not correct["stderr"], "child_exit")
        r = decode(correct["stdout"])
        captures = read_captures(args.capture_dir)
        validate_contract(r, captures, manifest)
        controls(r, captures, manifest, admission)
        evidence = dict(schema_version=1, status="pass",
                        measurements=manifest["observed_measurements"],
                        successful_child_seconds=child_seconds,
                        total_seconds=time.monotonic() - start,
                        captures={index: hashlib.sha256(data).hexdigest()
                                  for index, data in captures.items()},
                        observation=r,
                        controls="actual_api_and_expectation_failures_plus_process_rejections")
        (args.capture_dir / "evidence.json").write_text(json.dumps(evidence, indent=2) + "\n")
        print("Original NBG1 game contract passed; the seven dual-plane frames, admission "
              "and bounded controls verified.")
        return 0
    except (Rejected, OSError, KeyError, TypeError, ValueError) as error:
        print("Original NBG1 game runner: " + str(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
