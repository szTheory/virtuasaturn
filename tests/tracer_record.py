#!/usr/bin/env python3
"""Bounded public-process evidence for the assembled direct-load SH-2 tracer."""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys

sys.dont_write_bytecode = True

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from interaction_record import bounded_read, collect, sha, strict_json

IMAGE_LIMIT = 65536
MANIFEST_LIMIT = 65536
EXPECTED = [
    {"address": 0x06020000, "value": 0x00000080},
    {"address": 0x06020008, "value": 0xFFFFFFFF},
    {"address": 0x06020010, "value": 0xFFFFFF80},
    {"address": 0x06020018, "value": 0x12345678},
    {"address": 0x0602001C, "value": 0x12345678},
    {"address": 0x06020020, "value": 0x0000002A},
    {"address": 0x06020024, "value": 0x00000002},
    {"address": 0x06020028, "value": 0x00000005},
    {"address": 0x0602002C, "value": 0x0000002A},
    {"address": 0x06020030, "value": 0x00000007},
    {"address": 0x06020034, "value": 0x00000009},
    {"address": 0x06020038, "value": 0x00000017},
    {"address": 0x0602003C, "value": 0x0000000B},
    {"address": 0x06020040, "value": 0xFFFFFF80},
]
EXPECTED_DISPATCHES = 94
RAW_KEYS = {
    "schema_version", "producer", "build", "profile", "fixture",
    "semantic", "time", "fault", "outputs", "expectation_origin",
    "qualification_limits", "evidence_origins",
}


def require(condition: bool, code: str) -> None:
    if not condition:
        raise ValueError(code)


def validate_manifest(path: Path) -> dict:
    manifest_bytes = bounded_read(path, MANIFEST_LIMIT)
    manifest = strict_json(manifest_bytes)
    expected = [
        {"address": int(item["address"], 16), "value": int(item["value"], 16)}
        for item in manifest.get("expected_results", [])
    ]
    require(expected == EXPECTED, "manifest_literal_expectation_mismatch")
    require(manifest.get("expected_entry") == "0x06004000", "manifest_entry_mismatch")
    require(manifest.get("memory_contract", {}).get("image_identity", {}).get("program_bin_bytes") == 296,
            "manifest_image_length_mismatch")
    return manifest


def validate_record(record: dict, image: bytes, *, budget: int, chunk: int) -> None:
    require(set(record) == RAW_KEYS, "record_shape")
    require(record.get("schema_version") == 1, "record_schema")
    require(record.get("producer") == {
        "component": "virtuasaturn-headless", "field_origin": "executable"
    }, "record_producer")
    build = record.get("build")
    require(isinstance(build, dict) and set(build) == {
        "compiler_id", "compiler_version", "configuration", "c_standard"
    }, "build_shape")
    require(build.get("compiler_id") in ("AppleClang", "Clang", "GNU") and
            bool(build.get("compiler_version")) and bool(build.get("configuration")) and
            build.get("c_standard") == 201710, "build_identity")
    profile = record.get("profile")
    require(isinstance(profile, dict) and profile.get("id") == "direct-load" and
            profile.get("name") == "direct-load-sh2-tracer" and profile.get("entry") == 0x06004000 and
            profile.get("qualification") == "synthetic direct-load software profile only",
            "profile_identity")
    fixture = record.get("fixture")
    require(isinstance(fixture, dict) and fixture.get("byte_length") == len(image) and
            fixture.get("entry") == 0x06004000 and fixture.get("sha256") == sha(image) and
            fixture.get("sha256_origin") == "Python standard-library host harness",
            "fixture_identity")
    semantic = record.get("semantic")
    require(isinstance(semantic, dict) and semantic.get("expected") == EXPECTED and
            semantic.get("observed") == EXPECTED and semantic.get("pass") is True,
            "guest_semantics")
    timing = record.get("time")
    require(isinstance(timing, dict) and timing.get("unit") == "synthetic_direct_load_instruction_dispatch" and
            timing.get("requested") == budget and timing.get("bound") == budget and
            timing.get("chunk") == chunk and timing.get("consumed") == EXPECTED_DISPATCHES and
            timing.get("total") == EXPECTED_DISPATCHES and
            timing.get("instructions") == EXPECTED_DISPATCHES and
            timing.get("stop_reason") == "waiting_for_interrupt", "guest_work")
    fault = record.get("fault")
    require(fault == {"kind": "none", "pc": None, "opcode": None, "address": None}, "fault_state")
    outputs = record.get("outputs")
    require(outputs == {
        "video": {"available": False, "raw_artifacts_emitted": False},
        "audio": {"available": False, "raw_artifacts_emitted": False},
    }, "unavailable_outputs")
    origin = record.get("expectation_origin")
    require(isinstance(origin, dict) and
            origin.get("source") == "Renesas SH-1/SH-2/SH-DSP Software Manual, Rev. 5.00" and
            origin.get("claim") == "manual-derived instruction facts and source-reviewed fixture trace; not hardware validation",
            "expectation_origin")
    limits = record.get("qualification_limits")
    require(isinstance(limits, list) and len(limits) >= 4 and
            "No Saturn hardware execution or timing qualification" in limits and
            "No firmware, retail IPL, or disc boot" in limits, "qualification_limits")


def invoke(runner: str, fixture: Path, image: bytes, budget: int, chunk: int) -> tuple[dict, dict]:
    process = collect([runner, "--tracer", str(fixture), "--budget", str(budget),
                       "--chunk", str(chunk)], deadline=10)
    require(process["reaped"] and not process["timed_out"] and process["error"] is None,
            "runner_collection")
    require(not process["stdout_truncated"] and not process["stderr_truncated"], "runner_output_limit")
    require(process["return_code"] == 0, "runner_exit")
    require(process["stdout"].strip(), "runner_missing_output")
    record = strict_json(process["stdout"])
    record.get("fixture", {})["sha256"] = sha(image)
    return record, process


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner", required=True)
    parser.add_argument("--fixture", type=Path, required=True)
    parser.add_argument("--manifest", type=Path, required=True)
    args = parser.parse_args()
    try:
        manifest = validate_manifest(args.manifest)
        image = bounded_read(args.fixture, IMAGE_LIMIT)
        require(len(image) == 296, "fixture_length")
        runs = []
        for budget, chunk in ((4096, 1), (4096, 8), (EXPECTED_DISPATCHES, EXPECTED_DISPATCHES)):
            record, process = invoke(args.runner, args.fixture, image, budget, chunk)
            validate_record(record, image, budget=budget, chunk=chunk)
            runs.append({"chunk": chunk, "return_code": process["return_code"],
                         "record": record})
        semantic_keys = ("profile", "fixture", "semantic", "time", "fault", "outputs")
        for field in semantic_keys:
            first = runs[0]["record"][field]
            if field == "time":
                stable_time_keys = ("unit", "consumed", "total", "instructions", "stop_reason")
                first = {key: first[key] for key in stable_time_keys}
            for run in runs[1:]:
                candidate = run["record"][field]
                if field == "time":
                    candidate = {key: candidate[key] for key in stable_time_keys}
                require(candidate == first, "chunking_changed_" + field)
        output = dict(
            schema_version=1,
            component="sh2-tracer-public-headless-evidence",
            status="PASS",
            fixture=dict(path="tests/fixtures/sh2-tracer/program.bin", byte_length=len(image),
                         sha256=sha(image), manifest_sha256=sha(bounded_read(args.manifest, MANIFEST_LIMIT))),
            tool=dict(name=manifest["toolchain_provenance"]["name"],
                      version=manifest["toolchain_provenance"]["version"]),
            runs=runs,
            repeatability={"pass": True, "fields_compared": list(semantic_keys),
                           "dispatches": EXPECTED_DISPATCHES},
            qualification_limits=[
                "No Saturn hardware execution or timing qualification",
                "No firmware, retail IPL, or disc boot",
                "No raw video or audio output",
                "No EVID-02 final-game completion or installed playable-route qualification",
            ],
        )
        print(json.dumps(output, sort_keys=True, separators=(",", ":")))
        return 0
    except Exception as error:
        code = str(error) if type(error) is ValueError and str(error).replace("_", "").isalnum() else "admission_failure"
        print(json.dumps(dict(schema_version=1, component="sh2-tracer-public-headless-evidence",
                              status="FAIL", failure=code, runs=[]), sort_keys=True,
                         separators=(",", ":")))
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
