#!/usr/bin/env python3
"""Bounded original profile-10 address-error contract, admission and failure controls."""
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
SCENES = 3
# Pinned from the first successful observation run; the builder validates the
# same values against the built ELF symbols.
VECTOR_ADDRESS = 0x060E0124
HANDLER_ADDRESS = 0x06004548
EXPECTED_SCENES = [
    {"index": 0, "kind": 1, "saved_pc": 0x0600409C, "stacked_sr": 0xF0, "live_sr": 0xF2},
    {"index": 1, "kind": 2, "saved_pc": 0x060040BC, "stacked_sr": 0xF0, "live_sr": 0xF2},
    {"index": 2, "kind": 3, "saved_pc": 0x060040E1, "stacked_sr": 0xF0, "live_sr": 0xF2},
]
FRAME = {"frame_id": 1, "width": 320, "height": 224, "row_stride_bytes": 640,
         "rgb555_sha256": "a86ec569c1f0a83ad0e5961bc6e3a3da5068765d59d4c1e51dcc30f7d3fb39e1"}
ROW0 = (0x0000, 0x001F, 0x0000, 0x03E0)
PROGRESS = 3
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


def record(process: dict) -> dict:
    validate_process(process)
    require(type(process["return_code"]) is int and process["return_code"] >= 0, "child_crash")
    require(not process["stderr"], "unexpected_stderr")
    return decode(process["stdout"])


def validate_scenes(r: dict) -> None:
    scenes = r.get("scenes")
    require(isinstance(scenes, list) and len(scenes) == SCENES,
            "original_address_error_scenes")
    for index, scene in enumerate(scenes):
        require(isinstance(scene, dict) and
                set(scene) == {"index", "kind", "saved_pc", "stacked_sr", "live_sr"},
                "original_address_error_scene_schema")
        for field in ("index", "kind", "saved_pc", "stacked_sr", "live_sr"):
            integer(scene.get(field), EXPECTED_SCENES[index][field])


def validate_record(r: dict, manifest: dict) -> None:
    require(r.get("status") == "pass", "original_address_error_status")
    integer(r.get("profile"), 10)
    integer(r.get("vector_address"), VECTOR_ADDRESS)
    integer(r.get("handler_address"), HANDLER_ADDRESS)
    validate_scenes(r)
    frame = r.get("frame")
    require(isinstance(frame, dict) and
            set(frame) == {"frame_id", "width", "height", "row_stride_bytes", "rgb555_sha256"},
            "original_address_error_frame_schema")
    for field in ("frame_id", "width", "height", "row_stride_bytes"):
        integer(frame.get(field), FRAME[field])
    digest = frame.get("rgb555_sha256")
    require(isinstance(digest, str) and len(digest) == 64 and
            all(character in "0123456789abcdef" for character in digest),
            "original_address_error_frame_digest")
    require(r.get("stop_reason") == "waiting_for_interrupt", "original_address_error_stop")
    integer(r.get("fault_kind"), 0)
    integer(r.get("progress"), PROGRESS)
    observed = manifest.get("observed_measurements")
    require(observed == {"frame_id": FRAME["frame_id"]}, "manifest_measurements")


def validate_captures(captures: dict[int, bytes], r: dict) -> None:
    data = captures[0]
    require(len(data) == FRAME_BYTES, "capture_bytes")
    require(hashlib.sha256(data).hexdigest() == r["frame"]["rgb555_sha256"], "capture_digest")
    require(all(data[offset] & 0x80 == 0 for offset in range(0, len(data), 2)),
            "capture_bit15")
    for x, expected in enumerate(ROW0):
        require(word(data, x, 0) == expected, "original_address_error_literal")
    require(hashlib.sha256(data).hexdigest() == FRAME["rgb555_sha256"],
            "original_address_error_frame_marker")


def validate_contract(r: dict, captures: dict[int, bytes], manifest: dict) -> None:
    validate_record(r, manifest)
    validate_captures(captures, r)


def validate_admission(admission: dict, manifest: dict, fixture: bytes) -> None:
    require(admission.get("status") == "admitted" and
            admission.get("fixture") == "original-address-error", "admission_identity")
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
    return {0: bounded_read(directory / "frame0.rgb555", FRAME_BYTES)}


def controls(correct: dict, r: dict, captures: dict[int, bytes], manifest: dict,
             admission: dict) -> None:
    altered = copy.deepcopy(r)
    altered["status"] = "fail"
    expect_rejected(lambda: validate_contract(altered, captures, manifest),
                    "original_address_error_status")

    altered = copy.deepcopy(r)
    altered["frame"]["rgb555_sha256"] = "0" * 64
    expect_rejected(lambda: validate_contract(altered, captures, manifest), "capture_digest")

    wrong_pixel = dict(captures)
    frame0 = bytearray(captures[0])
    frame0[0] = 0x00
    frame0[1] = 0x01
    wrong_pixel[0] = bytes(frame0)
    altered = copy.deepcopy(r)
    altered["frame"]["rgb555_sha256"] = hashlib.sha256(wrong_pixel[0]).hexdigest()
    expect_rejected(lambda: validate_contract(altered, wrong_pixel, manifest),
                    "original_address_error_literal")

    altered = copy.deepcopy(r)
    altered["scenes"][0]["saved_pc"] = 0x06004000
    expect_rejected(lambda: validate_contract(altered, captures, manifest),
                    "integer_field")

    altered = copy.deepcopy(r)
    altered["scenes"][1]["live_sr"] = 0xF0
    expect_rejected(lambda: validate_contract(altered, captures, manifest),
                    "integer_field")

    altered = copy.deepcopy(r)
    altered["stop_reason"] = "budget_exhausted"
    expect_rejected(lambda: validate_contract(altered, captures, manifest),
                    "original_address_error_stop")

    mutated_manifest = copy.deepcopy(manifest)
    mutated_manifest["observed_measurements"] = {"frame_id": 2}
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
    process = collect(["/nonexistent/original-address-error-control"], deadline=0.25)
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
        require(manifest.get("observed_measurements") == {"frame_id": FRAME["frame_id"]},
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
        controls(correct, r, captures, manifest, admission)
        evidence = dict(schema_version=1, status="pass",
                        measurements=manifest["observed_measurements"],
                        successful_child_seconds=child_seconds,
                        total_seconds=time.monotonic() - start,
                        captures={index: hashlib.sha256(data).hexdigest()
                                  for index, data in captures.items()},
                        observation=r,
                        controls="actual_api_and_expectation_failures_plus_process_rejections")
        (args.capture_dir / "evidence.json").write_text(json.dumps(evidence, indent=2) + "\n")
        print("Original address-error contract passed; the three recovered faults, the "
              "sentinels, the post-recovery frame, admission and bounded controls verified.")
        return 0
    except (Rejected, OSError, KeyError, TypeError, ValueError) as error:
        print("Original address-error runner: " + str(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
