#!/usr/bin/env python3
"""Bounded public-process evidence for the assembled direct-load SH-2 tracer."""

from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import sys
import tempfile

sys.dont_write_bytecode = True

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from interaction_record import bounded_read, classify_attempt, collect, sha, strict_json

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
    "semantic", "time", "fault", "fault_history", "outputs", "expectation_origin",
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
    history = record.get("fault_history")
    require(isinstance(history, list) and history == [], "fault_history_empty")
    outputs = record.get("outputs")
    require(outputs == {
        "video": {"available": True, "raw_artifacts_emitted": False},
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


def validate_failure_record(record: dict, image: bytes, *, budget: int, chunk: int) -> None:
    require(set(record) == RAW_KEYS and record.get("schema_version") == 1, "failure_record_shape")
    require(record.get("producer", {}).get("component") == "virtuasaturn-headless", "failure_producer")
    build = record.get("build")
    require(isinstance(build, dict) and build.get("c_standard") == 201710 and
            build.get("compiler_id") in ("AppleClang", "Clang", "GNU"), "failure_build")
    profile = record.get("profile")
    require(isinstance(profile, dict) and profile.get("id") == "direct-load" and
            profile.get("name") == "direct-load-sh2-tracer" and
            profile.get("entry") == 0x06004000, "failure_profile")
    fixture = record.get("fixture")
    require(isinstance(fixture, dict) and fixture.get("byte_length") == len(image) and
            fixture.get("sha256") == sha(image) and fixture.get("entry") == 0x06004000,
            "failure_fixture")
    semantic = record.get("semantic")
    require(isinstance(semantic, dict) and semantic.get("pass") is False and
            isinstance(semantic.get("expected"), list) and
            isinstance(semantic.get("observed"), list) and
            len(semantic["expected"]) == len(EXPECTED) and
            len(semantic["observed"]) == len(EXPECTED), "failure_semantic_shape")
    require([item.get("address") for item in semantic["expected"]] ==
            [item["address"] for item in EXPECTED] and
            [item.get("address") for item in semantic["observed"]] ==
            [item["address"] for item in EXPECTED], "failure_semantic_addresses")
    time_record = record.get("time")
    require(isinstance(time_record, dict) and
            time_record.get("unit") == "synthetic_direct_load_instruction_dispatch" and
            time_record.get("requested") == budget and time_record.get("bound") == budget and
            time_record.get("chunk") == chunk and
            0 <= time_record.get("consumed", -1) <= budget and
            time_record.get("total", -1) >= time_record.get("consumed", 0) and
            time_record.get("instructions", -1) >= 0, "failure_time_shape")
    fault = record.get("fault")
    require(isinstance(fault, dict) and set(fault) == {"kind", "pc", "opcode", "address"} and
            isinstance(fault.get("kind"), str), "failure_fault_shape")
    require(isinstance(record.get("fault_history"), list), "failure_fault_history_shape")
    require(record.get("outputs") == {
        "video": {"available": True, "raw_artifacts_emitted": False},
        "audio": {"available": False, "raw_artifacts_emitted": False},
    }, "failure_outputs")


def classify_tracer_process(process: dict, image: bytes, *, budget: int,
                            chunk: int) -> dict:
    attempt = dict(classification="harness_failure", expected_classification=None,
                   return_code=process["return_code"], timed_out=process["timed_out"],
                   reaped=process["reaped"], error=process["error"],
                   stdout_bytes=len(process["stdout"]), stderr_bytes=len(process["stderr"]),
                   stdout_truncated=process["stdout_truncated"],
                   stderr_truncated=process["stderr_truncated"], record=None)
    if process["error"]:
        attempt["detail"] = "collection_error"
        return attempt
    if process["timed_out"]:
        attempt.update(classification="timeout", detail="deadline")
        return attempt
    if process["return_code"] is not None and process["return_code"] < 0:
        attempt.update(classification="crash", detail="signal")
        return attempt
    if not process["reaped"]:
        attempt["detail"] = "process_not_reaped"
        return attempt
    if process["stdout_truncated"] or process["stderr_truncated"]:
        attempt["detail"] = "output_limit"
        return attempt
    if not process["stdout"].strip():
        attempt.update(classification="missing_output", detail="empty_stdout")
        return attempt
    try:
        record = strict_json(process["stdout"])
        record.get("fixture", {})["sha256"] = sha(image)
        validate_failure_record(record, image, budget=budget, chunk=chunk)
    except Exception:
        attempt.update(classification="malformed_output", detail="invalid_record")
        return attempt
    attempt["record"] = record
    fault = record["fault"]
    semantic = record["semantic"]
    timing = record["time"]
    if fault["kind"] != "none":
        if process["return_code"] != 0 and timing["stop_reason"] == "guest_fault":
            attempt.update(classification="guest_failure", detail="typed_guest_fault")
        else:
            attempt["detail"] = "fault_exit_mismatch"
        return attempt
    if timing["stop_reason"] == "budget_exhausted":
        if process["return_code"] != 0 and semantic["pass"] is False:
            attempt.update(classification="incomplete", detail="budget_exhausted")
        else:
            attempt["detail"] = "budget_exit_mismatch"
        return attempt
    if semantic["expected"] != semantic["observed"]:
        if process["return_code"] != 0 and semantic["pass"] is False:
            attempt.update(classification="wrong_expectation", detail="semantic_mismatch")
        else:
            attempt["detail"] = "semantic_exit_mismatch"
        return attempt
    if process["return_code"] == 0:
        try:
            validate_record(record, image, budget=budget, chunk=chunk)
        except Exception:
            attempt["detail"] = "success_validation"
            return attempt
        attempt.update(classification="pass", detail="complete")
        return attempt
    attempt["detail"] = "unexpected_nonzero_exit"
    return attempt


def safe_process_summary(process: dict) -> dict:
    return dict(return_code=process["return_code"], timed_out=process["timed_out"],
                error=process["error"], reaped=process["reaped"],
                stdout_bytes=len(process["stdout"]), stderr_bytes=len(process["stderr"]),
                stdout_sha256=sha(process["stdout"]), stderr_sha256=sha(process["stderr"]),
                stdout_truncated=process["stdout_truncated"],
                stderr_truncated=process["stderr_truncated"])


def path_identity(path: Path, limit: int) -> dict:
    resolved = path.resolve()
    relative = resolved.relative_to(ROOT).as_posix()
    data = bounded_read(resolved, limit)
    return dict(path=relative, byte_length=len(data), sha256=sha(data))


def fixture_provenance(fixture: Path, manifest_path: Path) -> dict:
    source_path = ROOT / "tests/fixtures/sh2-tracer/program.s"
    linker_path = ROOT / "tests/fixtures/sh2-tracer/workram-h.ld"
    builder_path = ROOT / "scripts/build_sh2_tracer.py"
    manifest = validate_manifest(manifest_path)
    source = path_identity(source_path, 65536)
    linker = path_identity(linker_path, 65536)
    builder = path_identity(builder_path, 65536)
    builder_support = path_identity(ROOT / "scripts/sh2_admission.py", 65536)
    builder_sources = {
        identity["path"]: {key: identity[key] for key in ("byte_length", "sha256")}
        for identity in (builder, builder_support)
    }
    manifest_identity = path_identity(manifest_path, MANIFEST_LIMIT)
    require(source["sha256"] == manifest["source_identity"]["program_sha256"],
            "provenance_source_digest")
    require(linker["sha256"] == manifest["source_identity"]["linker_script_sha256"],
            "provenance_linker_digest")
    generated_dir = fixture.resolve().parent
    generated_names = {
        "raw_image": ("program.bin", IMAGE_LIMIT),
        "elf": ("program.elf", 4 * 1024 * 1024),
        "map": ("program.map", 1024 * 1024),
        "listing": ("program.lst", 1024 * 1024),
        "sections": ("sections.txt", 1024 * 1024),
        "readelf": ("readelf.txt", 1024 * 1024),
        "build_evidence": ("build-evidence.json", 1024 * 1024),
    }
    generated = {name: path_identity(generated_dir / filename, limit)
                 for name, (filename, limit) in generated_names.items()}
    evidence = strict_json(bounded_read(generated_dir / "build-evidence.json", 1024 * 1024))
    image_identity = manifest["memory_contract"]["image_identity"]
    tools = manifest["toolchain_provenance"]
    require(evidence.get("status") == "admitted", "provenance_build_not_admitted")
    require(evidence.get("builder_sources") == builder_sources,
            "provenance_builder_sources")
    require(evidence.get("source_sha256") == source["sha256"] and
            evidence.get("linker_script_sha256") == linker["sha256"],
            "provenance_build_source_identity")
    require(evidence.get("primary", {}).get("binary_sha256") == generated["raw_image"]["sha256"] and
            evidence.get("primary", {}).get("elf_sha256") == generated["elf"]["sha256"],
            "provenance_build_artifact_identity")
    require(generated["raw_image"]["sha256"] == image_identity["program_bin_sha256"] and
            generated["raw_image"]["byte_length"] == image_identity["program_bin_bytes"] and
            generated["elf"]["sha256"] == image_identity["program_elf_sha256"],
            "provenance_manifest_artifact_identity")
    require(evidence.get("tool_versions") == evidence.get("primary", {}).get("versions") and
            set(evidence.get("tool_versions", {}).values()) == {tools["version"]},
            "provenance_tool_identity")
    require(tools.get("signature_trust", {}).get("local_key_trust") == "unknown",
            "provenance_signature_limit")
    require(generated["raw_image"]["sha256"] == sha(bounded_read(fixture, IMAGE_LIMIT)),
            "provenance_fixture_identity")
    return dict(source=source, linker_script=linker, builder=builder,
                builder_sources=builder_sources,
                manifest=manifest_identity, generated=generated,
                toolchain=dict(name=tools["name"], version=tools["version"],
                               source_archive=tools["source_archive"],
                               archive_sha256=tools["archive_sha256"],
                               signer_fingerprint=tools["signature_trust"]["signer_fingerprint"],
                               local_key_trust=tools["signature_trust"]["local_key_trust"],
                               local_use=tools["local_use"]))


def run_recovery(runner: str, fixture: Path, image: bytes, case: str) -> dict:
    record, process = invoke(runner, fixture, image, 4096, 8)
    validate_record(record, image, budget=4096, chunk=8)
    return dict(after=case, classification="pass", return_code=process["return_code"],
                dispatches=record["time"]["consumed"])


def run_runner_control(runner: str, fixture: Path, image: bytes, name: str,
                       args: list[str], expected_classification: str,
                       *, budget: int = 4096, chunk: int = 8) -> dict:
    process = collect([runner, "--tracer", str(fixture), *args], deadline=10)
    attempt = classify_tracer_process(process, image, budget=budget, chunk=chunk)
    attempt["expected_classification"] = expected_classification
    require(attempt["classification"] == expected_classification, "control_" + name)
    return attempt


def run_input_rejection(runner: str, fixture: Path, name: str, args: list[str],
                        expected_exit: int, *, deadline: float = 3,
                        expected_error: bytes | None = None) -> dict:
    process = collect([runner, "--tracer", str(fixture), *args], deadline=deadline)
    require(process["reaped"] and not process["timed_out"] and process["error"] is None,
            "input_control_collection_" + name)
    require(process["return_code"] == expected_exit and not process["stdout"].strip(),
            "input_control_" + name)
    if expected_error is not None:
        require(expected_error in process["stderr"], "input_control_error_" + name)
    return dict(classification="input_rejected", expected_classification="input_rejected",
                name=name, process=safe_process_summary(process))


def run_host_process_control(name: str, command: list[str], expected: str,
                             *, deadline: float = 3) -> dict:
    process = collect(command, deadline=deadline)
    # Reuse the established fail-closed process classifier for transport and
    # harness failures before interpreting tracer-specific semantic records.
    classified = classify_attempt(process)
    result = dict(classification=classified["classification"],
                  expected_classification=expected,
                  detail=classified.get("detail", {}).get("code"),
                  process=safe_process_summary(process))
    require(result["classification"] == expected, "host_process_control_" + name)
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner", required=True)
    parser.add_argument("--fixture", type=Path, required=True)
    parser.add_argument("--manifest", type=Path, required=True)
    args = parser.parse_args()
    try:
        manifest = validate_manifest(args.manifest)
        runner_path = Path(args.runner).resolve()
        fixture_path = args.fixture.resolve()
        runner = str(runner_path)
        args.fixture = fixture_path
        image = bounded_read(args.fixture, IMAGE_LIMIT)
        require(len(image) == 296, "fixture_length")
        provenance = fixture_provenance(args.fixture, args.manifest)
        runs = []
        for budget, chunk in ((4096, 1), (4096, 8), (EXPECTED_DISPATCHES, EXPECTED_DISPATCHES)):
            record, process = invoke(runner, args.fixture, image, budget, chunk)
            validate_record(record, image, budget=budget, chunk=chunk)
            runs.append({"chunk": chunk, "return_code": process["return_code"],
                         "record": record})
        # A missing or non-list fault_history must fail the successful-record
        # validator, so the tracer printer cannot be removed silently.
        for malformed in (None, 42):
            mutated = json.loads(json.dumps(runs[0]["record"]))
            if malformed is None:
                del mutated["fault_history"]
            else:
                mutated["fault_history"] = malformed
            try:
                validate_record(mutated, image, budget=4096, chunk=1)
            except ValueError:
                pass
            else:
                raise ValueError("fault_history_mutation_accepted")
        semantic_keys = ("profile", "fixture", "semantic", "time", "fault", "fault_history", "outputs")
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

        controls: dict[str, dict] = {}
        recoveries: list[dict] = []

        controls["wrong_expectation"] = run_runner_control(
            runner, args.fixture, image, "wrong_expectation",
            ["--expect-override", "0x06020000", "129"], "wrong_expectation")
        wrong_record = controls["wrong_expectation"]["record"]
        require(wrong_record["semantic"]["expected"][0]["value"] == 129 and
                wrong_record["semantic"]["observed"][0]["value"] == 128 and
                controls["wrong_expectation"]["return_code"] != 0,
                "wrong_expectation_control_assertion")
        recoveries.append(run_recovery(runner, args.fixture, image, "wrong_expectation"))

        with tempfile.TemporaryDirectory(prefix="tracer-controls-", dir=args.fixture.parent) as directory:
            temp = Path(directory)
            provenance_dir = temp / "provenance"
            provenance_dir.mkdir()
            for identity in provenance["generated"].values():
                original = ROOT / identity["path"]
                (provenance_dir / original.name).write_bytes(
                    bounded_read(original, identity["byte_length"]))
            admission_path = provenance_dir / "build-evidence.json"
            admission_bytes = bounded_read(admission_path, 1024 * 1024)
            source_controls = {}
            for case in ("missing_support", "stale_support", "extra_source"):
                changed = strict_json(admission_bytes)
                sources = changed["builder_sources"]
                if case == "missing_support":
                    del sources["scripts/sh2_admission.py"]
                elif case == "stale_support":
                    sources["scripts/sh2_admission.py"]["sha256"] = "0" * 64
                else:
                    sources["unexpected.py"] = dict(byte_length=0, sha256="0" * 64)
                admission_path.write_text(json.dumps(changed), encoding="utf-8")
                try:
                    fixture_provenance(provenance_dir / "program.bin", args.manifest)
                except ValueError as rejected:
                    require(str(rejected) == "provenance_builder_sources",
                            "wrong_builder_provenance_predicate")
                    source_controls[case] = "provenance_builder_sources"
                else:
                    raise ValueError("invalid_builder_provenance_accepted")
            admission_path.write_bytes(admission_bytes)
            require(fixture_provenance(provenance_dir / "program.bin", args.manifest)[
                "builder_sources"] == provenance["builder_sources"], "builder_provenance_recovery")
            controls["builder_provenance"] = source_controls
            mutated = bytearray(image)
            mutated[0:2] = b"\xff\xff"
            mutated_path = temp / "mutated-first-opcode.bin"
            mutated_path.write_bytes(mutated)
            controls["actual_guest_fault"] = run_runner_control(
                runner, mutated_path, bytes(mutated), "actual_guest_fault", [], "guest_failure")
            fault_record = controls["actual_guest_fault"]["record"]
            require(fault_record["fault"] == {
                "kind": "unknown_opcode", "pc": 0x06004000,
                "opcode": 0xFFFF, "address": None
            } and fault_record["time"]["stop_reason"] == "guest_fault" and
                fault_record["time"]["consumed"] == 1,
                "actual_guest_fault_control_assertion")
            require(fault_record["fault_history"] == [{
                "tick": 0, "kind": "unknown_opcode", "stage": "fetch",
                "pc": 0x06004000, "address": None,
            }], "actual_guest_fault_history_control_assertion")
            recoveries.append(run_recovery(runner, args.fixture, image, "actual_guest_fault"))

            controls["short_budget"] = run_runner_control(
                runner, args.fixture, image, "short_budget", ["--budget", "1"],
                "incomplete", budget=1)
            short_record = controls["short_budget"]["record"]
            require(short_record["time"]["stop_reason"] == "budget_exhausted" and
                    short_record["time"]["consumed"] == 1,
                    "short_budget_control_assertion")
            recoveries.append(run_recovery(runner, args.fixture, image, "short_budget"))

            missing = temp / "missing.bin"
            empty = temp / "empty.bin"
            empty.write_bytes(b"")
            oversized = temp / "oversized.bin"
            oversized.write_bytes(b"\0" * (IMAGE_LIMIT + 1))
            input_cases = [
                ("missing_image", missing, [], 1),
                ("empty_image", empty, [], 1),
                ("oversized_image", oversized, [], 1),
            ]
            input_controls = {}
            for name, path, extra, expected_exit in input_cases:
                input_controls[name] = run_input_rejection(runner, path, name, extra, expected_exit)
                recoveries.append(run_recovery(runner, args.fixture, image, name))
            if os.name == "posix" and hasattr(os, "mkfifo"):
                fifo = temp / "kept-open.fifo"
                os.mkfifo(fifo)
                fifo_writer = os.open(fifo, os.O_RDWR | getattr(os, "O_NONBLOCK", 0))
                try:
                    input_controls["kept_open_fifo"] = run_input_rejection(
                        runner, fifo, "kept_open_fifo", [], 1, deadline=1,
                        expected_error=b"tracer image must be a regular file")
                finally:
                    os.close(fifo_writer)
                recoveries.append(run_recovery(
                    runner, args.fixture, image, "kept_open_fifo"))
            controls["input_rejection"] = input_controls

        invalid_arguments = [
            ("duplicate_budget", ["--budget", "1", "--budget", "2"]),
            ("missing_chunk_value", ["--chunk"]),
            ("unknown_option", ["--not-a-runner-option"]),
            ("budget_above_cap", ["--budget", "4097"]),
            ("chunk_zero", ["--chunk", "0"]),
            ("integer_overflow", ["--budget", "18446744073709551616"]),
            ("override_missing_value", ["--expect-override", "0x06020000"]),
            ("override_value_overflow", ["--expect-override", "0x06020000", "4294967296"]),
            ("duplicate_override", ["--expect-override", "0x06020000", "128",
                                    "--expect-override", "0x06020008", "4294967295"]),
        ]
        invalid_controls = {}
        for name, extra in invalid_arguments:
            invalid_controls[name] = run_input_rejection(runner, args.fixture, name, extra, 2)
            recoveries.append(run_recovery(runner, args.fixture, image, name))
        controls["invalid_arguments"] = invalid_controls

        helpers = [
            ("missing_output", [sys.executable, "-c", "pass"], "missing_output", 3),
            ("malformed_output", [sys.executable, "-c", "import os;os.write(1,b'{bad-json}')"],
             "malformed_output", 3),
            ("timeout", [sys.executable, "-c", "import time;time.sleep(5)"], "timeout", 0.1),
            ("crash", [sys.executable, "-c", "import os,signal;os.kill(os.getpid(),signal.SIGKILL)"],
             "crash", 3),
            ("spawn_failure", [str(ROOT / "build" / "no-such-tracer-control" )],
             "harness_failure", 3),
            ("output_limit", [sys.executable, "-c", "import os;os.write(1,b'x'*131072)"],
             "harness_failure", 3),
        ]
        process_controls = {}
        for name, command, expected_classification, deadline in helpers:
            process_controls[name] = run_host_process_control(
                name, command, expected_classification, deadline=deadline)
            recoveries.append(run_recovery(runner, args.fixture, image, name))
        controls["host_process_failures"] = process_controls

        required_control_classifications = {
            "wrong_expectation": "wrong_expectation",
            "actual_guest_fault": "guest_failure",
            "short_budget": "incomplete",
        }
        for name, expected_classification in required_control_classifications.items():
            require(controls[name]["classification"] == expected_classification,
                    "required_control_classification_" + name)
        require(all(item["classification"] == "input_rejected"
                    for item in controls["input_rejection"].values()), "input_controls")
        require(all(item["classification"] == "input_rejected"
                    for item in controls["invalid_arguments"].values()), "argument_controls")
        require(all(item["classification"] == item["expected_classification"]
                    for item in controls["host_process_failures"].values()), "process_controls")
        require(len(recoveries) == 22 and all(item["classification"] == "pass"
                                             for item in recoveries), "recovery_controls")

        output = dict(
            schema_version=1,
            component="sh2-tracer-public-headless-evidence",
            status="PASS",
            fixture=dict(image=path_identity(args.fixture, IMAGE_LIMIT),
                         provenance=provenance),
            runner=path_identity(runner_path, 64 * 1024 * 1024),
            tool=dict(name=manifest["toolchain_provenance"]["name"],
                      version=manifest["toolchain_provenance"]["version"]),
            runs=runs,
            repeatability={"pass": True, "fields_compared": list(semantic_keys),
                           "dispatches": EXPECTED_DISPATCHES},
            controls=controls,
            recovery_controls=recoveries,
            required_controls={
                "wrong_result": "wrong_expectation/nonzero exit",
                "actual_guest_fault": "typed unknown-opcode fault after real guest execution",
                "budget": "incomplete/nonzero exit",
                "missing_or_malformed_output": "classified nonpassing",
                "timeout_or_crash": "classified nonpassing and reaped",
                "spawn_or_output_limit": "classified harness failure",
                "input_and_cli_refusals": "bounded rejection without JSON success record",
                "kept_open_fifo": "rejected on POSIX hosts with FIFO support",
                "skips": 0,
            },
            qualification_limits=[
                "No Saturn hardware execution or timing qualification",
                "No firmware, retail IPL, or disc boot",
                "No raw video or audio output",
                "No EVID-02 final-game completion or installed playable-route qualification",
            ],
        )
        serialized = json.dumps(output, sort_keys=True, separators=(",", ":"), allow_nan=False)
        require(len(serialized.encode("utf-8")) <= 512 * 1024, "report_size_limit")
        print(serialized)
        return 0
    except Exception as error:
        code = str(error) if type(error) is ValueError and str(error).replace("_", "").isalnum() else "admission_failure"
        print(json.dumps(dict(schema_version=1, component="sh2-tracer-public-headless-evidence",
                              status="FAIL", failure=code, runs=[]), sort_keys=True,
                         separators=(",", ":")))
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
