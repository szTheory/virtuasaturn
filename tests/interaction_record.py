#!/usr/bin/env python3
"""Bounded public shared-interaction process evidence (Python standard library)."""
import argparse
import copy
import hashlib
import json
import os
from pathlib import Path
import selectors
import re
import signal
import subprocess
import sys
import tempfile
import time

STREAM_LIMIT = 65536
ROOT = Path(__file__).resolve().parents[1]
FIXTURE_DIR = ROOT / "tests/fixtures/shared-interaction"
SOURCE_SHA = "231025920cac0747e7c2c927a014305e68a148c352bfed798803b0a96ac88a06"
IMAGE_SHA = "9f853bde2d75d21cd4e8ff0e0cbf8ef5834dbc43604d2c1461beb47afcf39823"
ENCODER_SHA = "e0f7196e7f05d6a3032d5125251da9d79f16f968a33fe2fbf62dd555006f8fa4"
MANIFEST_SHA = "d3c919b5fcb94229a86b9ed27402cb57bebeb9b789317bf917b58f20c9d90cdf"
COMPARE_FIELDS = ["profile", "fixture", "input_schedule", "scu_schedule", "semantic",
                  "time", "fault", "outputs", "expectation_override"]
REQUIRED_CONTROLS = {
    "wrong_expectation": "wrong_expectation", "missing_output": "missing_output",
    "malformed_output": "malformed_output", "invalid_utf8": "malformed_output",
    "multiple_json": "malformed_output", "timeout": "timeout", "guest_failure": "guest_failure",
    "crash": "crash", "missing_executable": "harness_failure",
    "validator_exception": "harness_failure", "output_limit": "harness_failure",
    "short_budget": "incomplete", "required_skip": "skipped", "required_absent": "incomplete"
}
VALUES = [7, 32767, 4294934529, 5, 7]
NAMES = ["master_store", "positive_word", "negative_word", "logical_input", "shared_store"]
EXPECTED = [dict(address=512 + 4*i, name=name, value=value)
            for i, (name, value) in enumerate(zip(NAMES, VALUES))]
# Independent reviewed literal listing; no encoder or decoder imports.
MASTER = [0xd11f, 0xd220, 0x2122, 0xd320, 0xe407, 0x2342, 0x001b]
SLAVE = [0x0009, 0x0009, 0x0009, 0xd511, 0x6651, 0xd711, 0x2762,
         0x7502, 0x6651, 0x7704, 0x2762, 0xd80f, 0x6982, 0x7704,
         0x2792, 0xda0a, 0x6ba2, 0x7704, 0x27b2, 0x001b]
LITERALS = [0x06000000, 0x7fff8001, 512, 0x05c00000, 516, 0x01000000]
INPUT = [dict(timestamp=0, buttons=1), dict(timestamp=12, buttons=5)]
SCU = dict(timestamp=3, source_address=0x06000000,
           destination_address=0x05c00000, byte_count=4)


def literal_image():
    return (b"".join(x.to_bytes(2, "big") for x in MASTER).ljust(64, b"\0") +
            b"".join(x.to_bytes(2, "big") for x in SLAVE).ljust(64, b"\0") +
            b"".join(x.to_bytes(4, "big") for x in LITERALS))


def collect(argv, deadline=3):
    """Cap each pipe while draining; kill/reap the isolated group on every exit."""
    result = dict(return_code=None, timed_out=False, error=None,
                  stdout=b"", stderr=b"", stdout_truncated=False,
                  stderr_truncated=False, reaped=False)
    child = None
    streams = selectors.DefaultSelector()
    buffers = {"stdout": bytearray(), "stderr": bytearray()}
    end = time.monotonic() + deadline
    try:
        child = subprocess.Popen(argv, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                 start_new_session=True)
        for name, pipe in (("stdout", child.stdout), ("stderr", child.stderr)):
            os.set_blocking(pipe.fileno(), False)
            streams.register(pipe, selectors.EVENT_READ, name)
        while streams.get_map() or child.poll() is None:
            remaining = end - time.monotonic()
            if remaining <= 0:
                result["timed_out"] = True
                break
            for key, _ in streams.select(min(remaining, 0.05)):
                data = os.read(key.fileobj.fileno(), 8192)
                if not data:
                    streams.unregister(key.fileobj)
                    continue
                name = key.data
                room = STREAM_LIMIT - len(buffers[name])
                buffers[name].extend(data[:room])
                if len(data) > room:
                    result[name + "_truncated"] = True
                    result["error"] = "output_limit"
            if result["error"]:
                break
    except (OSError, ValueError):
        result["error"] = "collector_or_launch"
    finally:
        if child is not None:
            # Also closes descendants holding pipes after the leader exits.
            try:
                os.killpg(child.pid, signal.SIGKILL)
            except ProcessLookupError:
                pass
            child.wait(timeout=1)
            result["return_code"] = child.returncode
            result["reaped"] = True
            for pipe in (child.stdout, child.stderr):
                if pipe is not None:
                    pipe.close()
        streams.close()
        for name in buffers:
            result[name] = bytes(buffers[name])
    return result


def require(condition, code):
    if not condition:
        raise ValueError(code)


def bounded_read(path, limit):
    with path.open("rb") as stream:
        data = stream.read(limit + 1)
    require(len(data) <= limit, "file_limit")
    return data


def sha(data):
    return hashlib.sha256(data).hexdigest()


def strict_json(data):
    def pairs(items):
        result = {}
        for key, value in items:
            require(key not in result, "duplicate_json_key")
            result[key] = value
        return result
    def constant(_):
        raise ValueError("nonfinite_json")
    result = json.loads(data.decode("utf-8", "strict"), object_pairs_hook=pairs,
                        parse_constant=constant)
    require(type(result) is dict, "json_object_required")
    return result


def unsigned(value, maximum=0xffffffff):
    return type(value) is int and 0 <= value <= maximum


def text(value):
    return type(value) is str and 0 < len(value) <= 4096


def validate_results(results):
    require(type(results) is list and len(results) == 5, "results")
    for i, result in enumerate(results):
        require(type(result) is dict and set(result) == {"address", "name", "value"}, "result_shape")
        require(type(result["address"]) is int and result["address"] == 512 + 4*i and
                result["name"] == NAMES[i] and unsigned(result["value"]), "result_value")


def validate_raw(record):
    require(type(record["schema_version"]) is int and record["schema_version"] == 2, "schema")
    require(record["producer"] == {"component": "virtuasaturn-headless"}, "producer")
    build = record["build"]
    require(build["compiler_id"] in ("GNU", "Clang", "AppleClang") and
            text(build["compiler_version"]) and text(build["configuration"]) and
            build["configuration"] != "unknown" and build["compiler_version"] != "unknown" and
            type(build["c_standard"]) is int and build["c_standard"] == 201710, "build")
    require(record["profile"]["id"] == "shared-machine-diagnostic" and
            record["profile"]["boot_route"] ==
            "direct diagnostic injection (copied images and bounded SH-2 subset; retail IPL/firmware/disc boot unavailable)", "profile")
    require(record["fixture"] == dict(byte_length=152, sha256=None, sha256_origin="host harness") and
            type(record["fixture"]["byte_length"]) is int, "fixture")
    require(record["input_schedule"] == INPUT and record["scu_schedule"] == SCU, "schedule")
    for event in record["input_schedule"]:
        require(set(event) == {"timestamp", "buttons"} and unsigned(event["timestamp"], 128) and
                unsigned(event["buttons"], 0x1fff), "input_shape")
    require(set(record["scu_schedule"]) == set(SCU) and
            all(unsigned(v) for v in record["scu_schedule"].values()), "scu_shape")
    semantic = record["semantic"]
    require(set(semantic) == {"expected", "observed", "pass"}, "semantic_shape")
    validate_results(semantic["expected"])
    validate_results(semantic["observed"])
    require(type(record["expectation_override"]) is bool, "override_type")
    if not record["expectation_override"]:
        require(semantic["expected"] == EXPECTED, "expected_literals")
    else:
        differences = sum(a != b for a, b in zip(semantic["expected"], EXPECTED))
        require(differences <= 1, "override_shape")
    require(type(semantic["pass"]) is bool and
            semantic["pass"] == (semantic["expected"] == semantic["observed"]), "semantic_pass")
    timing = record["time"]
    require(timing["unit"] == "synthetic_shared_machine_tick", "time_unit")
    for field in ("requested", "bound", "requested_by_core", "consumed", "total", "instructions", "scu_transfers"):
        require(unsigned(timing[field], 256), "time_numeric")
    require(timing["bound"] == 128 and timing["requested"] <= 128 and
            timing["consumed"] == timing["total"] <= timing["requested_by_core"] <= timing["requested"] and
            timing["instructions"] <= 2*timing["consumed"] and timing["scu_transfers"] <= 1,
            "time_accounting")
    require(timing["stop_reason"] in ("budget_exhausted", "waiting_for_interrupt", "guest_fault"), "stop")
    fault = record["fault"]
    require(set(fault) == {"kind", "cpu", "pc", "opcode", "address"}, "fault_shape")
    kinds = ("none", "fetch_alignment", "fetch_range", "data_alignment", "data_range", "unknown_opcode")
    require(fault["kind"] in kinds, "fault_kind")
    for field in ("cpu", "pc", "opcode", "address"):
        require(fault[field] is None or unsigned(fault[field]), "fault_value")
    if fault["kind"] == "none":
        require(all(fault[field] is None for field in ("cpu", "pc", "opcode", "address")) and
                timing["stop_reason"] != "guest_fault", "fault_none")
    else:
        require(unsigned(fault["cpu"], 1) and unsigned(fault["pc"]) and
                timing["stop_reason"] == "guest_fault", "fault_stop")
        require(fault["opcode"] is None or unsigned(fault["opcode"], 65535), "fault_opcode")
    require(set(record["outputs"]) == {"video", "audio"}, "outputs")
    for output in record["outputs"].values():
        require(set(output) == {"available", "raw_artifacts_emitted"} and
                output["available"] is False and output["raw_artifacts_emitted"] is False, "raw_outputs")
    origin = record["expectation_origin"]
    require(text(origin["manual"]) and type(origin["urls"]) is list and len(origin["urls"]) >= 2 and
            all(text(url) and url.startswith("https://") for url in origin["urls"]) and
            origin["listing_reference"] == "tests/fixtures/shared-interaction/program.s", "origin")
    require(type(record["qualification_limits"]) is list and len(record["qualification_limits"]) >= 3 and
            all(text(item) for item in record["qualification_limits"]), "limits")


def validate_success(record):
    require(record["semantic"]["expected"] == EXPECTED and
            record["semantic"]["observed"] == EXPECTED and
            record["semantic"]["pass"] is True and not record["expectation_override"], "semantics")
    timing = record["time"]
    require(timing == dict(unit="synthetic_shared_machine_tick", requested=128, bound=128,
                           requested_by_core=24, consumed=20, total=20, instructions=27,
                           scu_transfers=1, stop_reason="waiting_for_interrupt"), "work")


def excerpt(data):
    value = data[:1024].decode("utf-8", "replace")
    value = re.sub(r'(?<![\w:])/(?:[^\s"<>]+)', "[path]", value)
    return value.encode("utf-8")[:1024].decode("utf-8", "ignore")


def classify_attempt(process, success_validator=validate_success):
    attempt = dict(classification="harness_failure", return_code=process["return_code"],
                   timed_out=process["timed_out"],
                   stdout_excerpt=excerpt(process["stdout"]),
                   stderr_excerpt=excerpt(process["stderr"]),
                   stdout_truncated=process["stdout_truncated"],
                   stderr_truncated=process["stderr_truncated"],
                   detail=dict(code="unknown"), record=None, required=True, skip_reason=None,
                   collection=dict(stdout_bytes=len(process["stdout"]), stderr_bytes=len(process["stderr"]),
                                   process_reaped=process["reaped"]))
    def finish(kind, code):
        attempt.update(classification=kind, detail=dict(code=code))
        return attempt
    if process["error"]:
        return finish("harness_failure", process["error"])
    if process["timed_out"]:
        return finish("timeout", "deadline")
    if process["return_code"] is not None and process["return_code"] < 0:
        return finish("crash", "signal")
    if not process["stdout"].strip():
        return finish("missing_output", "empty_stdout")
    try:
        record = strict_json(process["stdout"])
        validate_raw(record)
        semantic, timing, fault = record["semantic"], record["time"], record["fault"]
    except (UnicodeError, ValueError, KeyError, TypeError, RecursionError, OverflowError):
        return finish("malformed_output", "invalid_record")
    attempt["record"] = record
    if fault["kind"] != "none" and process["return_code"] != 0:
        return finish("guest_failure", "typed_guest_fault")
    if timing["stop_reason"] == "budget_exhausted":
        return finish("incomplete", "short_budget")
    if semantic["expected"] != semantic["observed"] and process["return_code"] != 0:
        return finish("wrong_expectation", "semantic_mismatch")
    try:
        success_validator(record)
        require(process["return_code"] == 0, "exit")
    except Exception:  # Validator failures are host failures, never semantic passes.
        return finish("harness_failure", "success_validation")
    return finish("pass", "complete")


def tracer(runner, fixture):
    passed = classify_attempt(collect([runner, "--interaction", str(fixture)]))
    wrong = classify_attempt(collect([runner, "--interaction", str(fixture),
                                     "--expect-override", "512", "8"]))
    checks = [(passed["classification"] == "pass", "public interaction semantics and work"),
              (wrong["classification"] == "wrong_expectation" and wrong["return_code"] != 0,
               "real override detects wrong expectation")]
    print("TAP version 13\n1..2")
    for i, (ok, name) in enumerate(checks, 1):
        print(("ok" if ok else "not ok") + f" {i} - {name}")
    return 0 if all(ok for ok, _ in checks) else 1


def validate_manifest(manifest):
    require(manifest["schema_version"] == 1 and manifest["fixture_id"] == "virtua-shared-interaction-v1" and
            manifest["profile"] == "shared-machine-diagnostic" and text(manifest["source_revision"]), "manifest_identity")
    image = manifest["image"]
    require(image["source"] == "program.s" and image["source_sha256"] == SOURCE_SHA and
            image["generated_sha256"] == IMAGE_SHA and image["generated_length_bytes"] == 152 and
            image["load_address"] == 0 and image["master_entry"] == 0 and image["slave_entry"] == 64 and
            image["result_layout"] == EXPECTED, "manifest_image")
    validate_results(image["result_layout"])
    require(manifest["input_schedule"] == INPUT and manifest["scu_schedule"] == SCU and
            manifest["expected_time"] == dict(timestamps=20, instructions=27, scu_transfers=1,
                                               stop_reason="waiting_for_interrupt"), "manifest_policy")
    recipe = manifest["recipe"]
    require(recipe["encoder_sha256"] == ENCODER_SHA and recipe["language"] == "Python standard library only" and
            text(recipe["command"]) and not recipe["command"].startswith("/") and
            text(recipe["recorded_python_version"]) and text(recipe["encoding"]), "recipe")
    rights = manifest["provenance_and_rights"]
    require(set(rights) == {"source_origin", "local_execution_authority", "project_license", "public_redistribution"} and
            all(text(v) for v in rights.values()) and rights["project_license"] == "Undecided." and
            rights["public_redistribution"].startswith("Not granted"), "rights")
    origin = manifest["expectation_origin"]
    require(text(origin["manual"]) and text(origin["expected_values_origin"]) and
            origin["reviewed_listing"] == "tests/fixtures/shared-interaction/program.s" and
            origin["reviewed_master_words"] == [f"{w:04x}" for w in MASTER] and
            origin["reviewed_slave_words"] == [f"{w:04x}" for w in SLAVE] and
            origin["reviewed_long_literals"] == LITERALS and
            type(origin["urls"]) is list and len(origin["urls"]) == 4 and
            all(text(u) and u.startswith("https://") for u in origin["urls"]) and
            type(origin["rationale"]) is list and len(origin["rationale"]) == 5 and
            all(text(item) for item in origin["rationale"]), "manifest_origin")
    for field in ("prerequisites", "qualification_limits"):
        require(type(manifest[field]) is list and len(manifest[field]) >= 3 and
                all(text(item) for item in manifest[field]), "manifest_limits")


def admit_fixture(fixture):
    data = bounded_read(fixture, 4096)
    require(data == literal_image() and sha(data) == IMAGE_SHA, "fixture_identity")
    source = bounded_read(FIXTURE_DIR / "program.s", 65536)
    require(sha(source) == SOURCE_SHA, "source_identity")
    require(sha(bounded_read(FIXTURE_DIR / "encode.py", 65536)) == ENCODER_SHA, "encoder_identity")
    manifest_data = bounded_read(FIXTURE_DIR / "manifest.json", 65536)
    require(sha(manifest_data) == MANIFEST_SHA, "manifest_identity")
    manifest = strict_json(manifest_data)
    validate_manifest(manifest)
    for _ in range(2):
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / "program.bin"
            process = collect([sys.executable, str(FIXTURE_DIR / "encode.py"), "--output", str(output)])
            require(process["error"] is None and not process["timed_out"] and process["return_code"] == 0,
                    "fixture_rebuild")
            require(bounded_read(output, 4096) == data, "fixture_rebuild_identity")
    return manifest


def enrich(record, manifest, runner_digest, fixture_digest=IMAGE_SHA):
    record["build"]["runner_sha256"] = runner_digest
    record["source_revision"] = dict(source_sha256=SOURCE_SHA, manifest_sha256=MANIFEST_SHA,
                                      revision=manifest["source_revision"])
    record["fixture"]["sha256"] = fixture_digest
    record["provenance_and_rights"] = copy.deepcopy(manifest["provenance_and_rights"])
    record["recipe"] = dict(manifest["recipe"], observed_python_version=sys.version.split()[0])
    record["expectation_origin"].update(copy.deepcopy(manifest["expectation_origin"]))
    record["evidence_origins"] = dict(execution="real executable using public C API",
        identity="host SHA-256 of bounded source/manifest/image and runner",
        expected_values="independent reviewed literal listing and cited primary manuals",
        schedule="chosen diagnostic model policy; no hardware measurement",
        rights="original authorship and local owner authority; public grant undecided")
    return record


def validate_enriched(record, manifest, runner_digest):
    raw = copy.deepcopy(record)
    raw["fixture"]["sha256"] = None
    validate_raw(raw)
    validate_success(raw)
    require(record["fixture"]["sha256"] == IMAGE_SHA and
            record["build"]["runner_sha256"] == runner_digest and
            record["source_revision"] == dict(source_sha256=SOURCE_SHA, manifest_sha256=MANIFEST_SHA,
                                                revision=manifest["source_revision"]), "enriched_identity")
    require(record["provenance_and_rights"] == manifest["provenance_and_rights"] and
            record["recipe"] == dict(manifest["recipe"], observed_python_version=sys.version.split()[0]) and
            record["evidence_origins"] == enrich(copy.deepcopy(raw), manifest, runner_digest)["evidence_origins"],
            "enriched_provenance")
    require(all(record["expectation_origin"][key] == value for key, value in
                manifest["expectation_origin"].items()), "enriched_origin")


def admission_controls(manifest, record, runner_digest):
    cases = []
    for field in ("source_revision", "provenance_and_rights", "recipe", "evidence_origins", "expectation_origin"):
        changed = copy.deepcopy(record)
        del changed[field]
        cases.append((lambda r=changed: validate_enriched(r, manifest, runner_digest)))
    for parent, key, value in (("fixture", "sha256", "0"*64), ("build", "runner_sha256", "0"*64),
                               ("recipe", "recorded_python_version", ""),
                               ("expectation_origin", "expected_values_origin", "observed output")):
        changed = copy.deepcopy(record)
        changed[parent][key] = value
        cases.append(lambda r=changed: validate_enriched(r, manifest, runner_digest))
    for field in ("image", "recipe", "provenance_and_rights", "expectation_origin", "prerequisites"):
        changed = copy.deepcopy(manifest)
        del changed[field]
        cases.append(lambda m=changed: validate_manifest(m))
    for field in ("input_schedule", "semantic", "time", "fault", "build", "outputs"):
        changed = copy.deepcopy(record)
        del changed[field]
        cases.append(lambda r=changed: validate_raw(r))
    for value in (-1, 0x100000000, True, "7", None):
        changed = copy.deepcopy(record)
        changed["semantic"]["observed"][0]["value"] = value
        cases.append(lambda r=changed: validate_raw(r))
    for field, value in (("schema_version", True), ("input_schedule", INPUT[::-1]),
                         ("scu_schedule", dict(SCU, byte_count=8))):
        changed = copy.deepcopy(record)
        changed[field] = value
        cases.append(lambda r=changed: validate_raw(r))
    for data in (b'{"a":1,"a":2}', b'{"a":NaN}', b'{}{}', b'\xff', b'[]'):
        cases.append(lambda d=data: strict_json(d))
    for action in cases:
        try:
            action()
        except (ValueError, KeyError, TypeError):
            continue
        raise ValueError("mutation_admitted")
    # Exercise the actual encoder as a process and ensure refusal never writes output.
    bad_sources = (".byte 1", ".word -1", ".word 65536", ".long 4294967296",
                   ".org 4096\n.word 1", ".word 1\n.org 0", ".org 3", ".word 1\n.long 1")
    with tempfile.TemporaryDirectory() as directory:
        source, output = Path(directory) / "bad.s", Path(directory) / "program.bin"
        for content in bad_sources:
            source.write_text(content, encoding="utf-8")
            output.write_bytes(b"preserve")
            process = collect([sys.executable, str(FIXTURE_DIR / "encode.py"),
                               "--source", str(source), "--output", str(output)])
            require(process["return_code"] == 1 and not process["error"] and
                    not process["timed_out"] and output.read_bytes() == b"preserve", "encoder_refusal")
    return {"pass": True, "rejected_mutations": len(cases), "encoder_refusals": len(bad_sources),
            "optimized_python": not __debug__}


def run_evidence(runner, fixture):
    manifest = admit_fixture(fixture)
    runner_digest = sha(bounded_read(Path(runner), 64 * 1024 * 1024))
    runs = []
    for _ in range(3):
        attempt = classify_attempt(collect([runner, "--interaction", str(fixture)]))
        if attempt["record"] is not None:
            enrich(attempt["record"], manifest, runner_digest)
        if attempt["classification"] == "pass":
            try:
                validate_enriched(attempt["record"], manifest, runner_digest)
            except (ValueError, KeyError, TypeError):
                attempt.update(classification="harness_failure", detail=dict(code="enriched_validation"))
        runs.append(attempt)
    repeat = all(a["classification"] == "pass" for a in runs) and all(
        all(a["record"][key] == runs[0]["record"][key] for key in COMPARE_FIELDS) for a in runs[1:])
    admissions = admission_controls(manifest, runs[0]["record"], runner_digest) if repeat else {}
    return dict(schema_version=1, component="shared-interaction-evidence",
                status="PASS" if repeat else "FAIL", runs=runs, controls={},
                repeatability={"pass": repeat, "fields_compared": COMPARE_FIELDS},
                admission_checks=admissions, qualification_limits=manifest["qualification_limits"])


def provenance_test(runner, fixture):
    report = run_evidence(runner, fixture)
    records = [attempt["record"] for attempt in report["runs"]]
    complete = len(records) == 3 and all(
        record is not None and all(key in record for key in
        ("source_revision", "provenance_and_rights", "recipe", "evidence_origins"))
        for record in records)
    print("TAP version 13\n1..1")
    print(("ok" if complete else "not ok") + " 1 - three fresh records carry complete provenance")
    return 0 if complete else 1


def controls_test(runner, fixture):
    report = run_evidence(runner, fixture)
    controls = report["controls"]
    complete = all(name in controls and controls[name]["classification"] == expected
                   for name, expected in REQUIRED_CONTROLS.items()) and report["status"] == "PASS"
    print("TAP version 13\n1..1")
    print(("ok" if complete else "not ok") + " 1 - actual failure controls and required incomplete aggregation")
    return 0 if complete else 1


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner", required=True)
    parser.add_argument("--fixture", type=Path)
    parser.add_argument("--test-provenance", action="store_true")
    parser.add_argument("--test-controls", action="store_true")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as directory:
        fixture = args.fixture or Path(directory) / "program.bin"
        if args.fixture is None:
            fixture.write_bytes(literal_image())
        if args.test_provenance:
            return provenance_test(args.runner, fixture)
        if args.test_controls:
            return controls_test(args.runner, fixture)
        try:
            report = run_evidence(args.runner, fixture)
            serialized = json.dumps(report, ensure_ascii=True, allow_nan=False)
            require(len(serialized.encode()) <= 512*1024, "report_limit")
            print(serialized)
            return 0 if report["status"] == "PASS" else 1
        except (OSError, ValueError, KeyError, TypeError, RecursionError):
            print(json.dumps(dict(schema_version=1, component="shared-interaction-evidence",
                                  status="FAIL", detail=dict(code="host_admission"))))
            return 1


if __name__ == "__main__":
    raise SystemExit(main())
