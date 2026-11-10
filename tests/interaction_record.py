#!/usr/bin/env python3
"""Bounded public shared-interaction process evidence (Python standard library)."""
import argparse
import copy
import hashlib
import json
import os
from pathlib import Path
import selectors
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
ENCODER_SHA = "8daa79851619163e7c3012ac30b720eacdbc937b57b1c42a2630bb253b4d5e4d"
MANIFEST_SHA = "ae2f34da7bcb149e300cb05a6779aa32d98da6451d57e6c1fa91f22099de4d4d"
COMPARE_FIELDS = ["profile", "fixture", "input_schedule", "scu_schedule", "semantic",
                  "time", "fault", "outputs", "expectation_override"]
RAW_KEYS = {"schema_version", "producer", "build", "profile", "fixture", "input_schedule",
            "scu_schedule", "expectation_override", "semantic", "time", "fault", "outputs",
            "expectation_origin", "qualification_limits"}
PUBLIC_SOURCE_URLS = {
    "https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054696",
    "https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf",
    "https://docs.exodusemulator.com/Archives/SSDDV25/segahtml/faq/prog/p07_10.htm",
    "https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p02_10.htm"
}
PUBLIC_SLASH_LABELS = {
    "tests/fixtures/shared-interaction/program.s",
    "direct diagnostic injection (copied images and bounded SH-2 subset; retail IPL/firmware/disc boot unavailable)",
    "Renesas SH-1/SH-2/SH-DSP Software Manual Rev 5 and Sega SCU/VDP1 manuals",
    "Renesas SH-1/SH-2/SH-DSP Software Manual Rev 5; Sega SCU and VDP1 manuals and Developer FAQ",
    "Synthetic diagnostic scheduling and input latch; not Saturn timing or SMPC",
    "No hardware qualification, SCU MMIO, interrupt resume, firmware or disc boot",
    "No raw video/audio, rendering, retail compatibility or completeness claim"
}
REQUIRED_CONTROLS = {
    "wrong_expectation": "wrong_expectation", "missing_output": "missing_output",
    "malformed_output": "malformed_output", "invalid_utf8": "malformed_output",
    "multiple_json": "malformed_output", "timeout": "timeout", "guest_failure": "guest_failure",
    "crash": "crash", "missing_executable": "harness_failure",
    "validator_exception": "harness_failure", "output_limit": "harness_failure",
    "short_budget": "incomplete", "required_skip": "incomplete", "required_absent": "incomplete",
    "preloaded_guest_failure": "guest_failure"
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
    except Exception:
        result["error"] = "collector_or_launch"
    finally:
        if child is not None:
            # Also closes descendants holding pipes after the leader exits.
            try:
                os.killpg(child.pid, signal.SIGTERM)
            except OSError as error:
                if not isinstance(error, ProcessLookupError):
                    result["error"] = "cleanup_failure"
            try:
                child.wait(timeout=0.2)
            except subprocess.TimeoutExpired:
                pass
            try:
                os.killpg(child.pid, signal.SIGKILL)
            except OSError as error:
                if not isinstance(error, ProcessLookupError):
                    result["error"] = "cleanup_failure"
            try:
                child.wait(timeout=1)
                result["return_code"] = child.returncode
                result["reaped"] = True
            except (OSError, subprocess.TimeoutExpired):
                result["error"] = "cleanup_failure"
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
    def portable(value):
        if isinstance(value, dict):
            for key, child in value.items():
                portable(key)
                portable(child)
        elif isinstance(value, list):
            for child in value:
                portable(child)
        elif isinstance(value, str):
            if value in PUBLIC_SOURCE_URLS or value in PUBLIC_SLASH_LABELS:
                return
            # Reject the whole string; do not guess where a path with spaces,
            # quotes, drive prefixes or UNC segments ends.
            require("/" not in value and "\\" not in value and
                    "Traceback (most recent call last)" not in value, "private_path_or_traceback")
    raw_fields = {key: value for key, value in record.items() if key in RAW_KEYS}
    if type(raw_fields.get("expectation_origin")) is dict:
        raw_fields["expectation_origin"] = {key: value for key, value in raw_fields["expectation_origin"].items()
                                            if key in ("manual", "urls", "listing_reference")}
    portable(raw_fields)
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
    fixture = record["fixture"]
    require(set(fixture) == {"byte_length", "sha256", "sha256_origin"} and
            unsigned(fixture["byte_length"], 4096) and fixture["byte_length"] >= 66 and
            fixture["byte_length"] % 2 == 0 and fixture["sha256"] is None and
            fixture["sha256_origin"] == "host harness", "fixture")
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
    require(type(semantic["pass"]) is bool, "semantic_pass")
    timing = record["time"]
    require(timing["unit"] == "synthetic_shared_machine_tick", "time_unit")
    for field in ("requested", "bound", "requested_by_core", "consumed", "total", "instructions", "scu_transfers"):
        require(unsigned(timing[field], 256), "time_numeric")
    require(timing["bound"] == 128 and timing["requested"] <= 128 and
            timing["consumed"] == timing["total"] <= timing["requested_by_core"] <= timing["requested"] and
            timing["instructions"] <= 2*timing["consumed"] and timing["scu_transfers"] <= 1,
            "time_accounting")
    require(timing["stop_reason"] in ("budget_exhausted", "waiting_for_interrupt", "guest_fault"), "stop")
    complete = (semantic["expected"] == semantic["observed"] and
                timing["stop_reason"] == "waiting_for_interrupt" and timing["consumed"] == 20 and
                timing["total"] == 20 and timing["instructions"] == 27 and timing["scu_transfers"] == 1)
    require(semantic["pass"] == complete, "semantic_pass")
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
    require(record["fixture"]["byte_length"] == 152, "success_fixture_length")
    require(record["semantic"]["expected"] == EXPECTED and
            record["semantic"]["observed"] == EXPECTED and
            record["semantic"]["pass"] is True and not record["expectation_override"], "semantics")
    timing = record["time"]
    require(timing == dict(unit="synthetic_shared_machine_tick", requested=128, bound=128,
                           requested_by_core=24, consumed=20, total=20, instructions=27,
                           scu_transfers=1, stop_reason="waiting_for_interrupt"), "work")


def excerpt(data):
    return "[raw stream omitted]" if data else "[empty stream]"


def classify_attempt(process, success_validator=validate_success, skip_reason=None):
    attempt = dict(classification="harness_failure", return_code=process["return_code"],
                   timed_out=process["timed_out"],
                   stdout_excerpt=excerpt(process["stdout"]),
                   stderr_excerpt=excerpt(process["stderr"]),
                   stdout_truncated=process["stdout_truncated"],
                   stderr_truncated=process["stderr_truncated"],
                   detail=dict(code="unknown"), record=None, required=True, skip_reason=None,
                   fixture_context=dict(fixture_id="virtua-shared-interaction-v1",
                                        baseline_sha256=IMAGE_SHA, profile="shared-machine-diagnostic",
                                        entries=[0, 64], timestamp_bound=128),
                   collection=dict(stdout_bytes=len(process["stdout"]), stderr_bytes=len(process["stderr"]),
                                   stdout_sha256=sha(process["stdout"]), stderr_sha256=sha(process["stderr"]),
                                   digest_scope="retained bytes; capped prefix when truncated",
                                   process_reaped=process["reaped"]))
    def finish(kind, code):
        attempt.update(classification=kind, detail=dict(code=code))
        return attempt
    if skip_reason is not None:
        attempt["skip_reason"] = skip_reason
        return finish("skipped", "required_attempt_skipped")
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
        if record.get("component") == "shared-interaction-aggregation-probe":
            require(set(record) == {"schema_version", "component", "status", "runs", "controls"} and
                    record["schema_version"] == 1, "probe_shape")
            for run in record["runs"]:
                validate_raw(run["record"])
                validate_success(run["record"])
                require(run["return_code"] == 0 and run["classification"] == "pass", "probe_run")
            status, code = aggregate(record["runs"], record["controls"], {"probe": "pass"})
            require(record["status"] == status == "INCOMPLETE" and process["return_code"] == code != 0,
                    "probe_aggregation")
            attempt["probe"] = dict(status=status, semantic_success_runs=len(record["runs"]),
                                     required_controls_present=len(record["controls"]),
                                     skipped_controls=sum(a["classification"] == "skipped"
                                                          for a in record["controls"].values()))
            return finish("incomplete", "required_evidence_incomplete")
        require(set(record) == RAW_KEYS and set(record["build"]) ==
                {"compiler_id", "compiler_version", "configuration", "c_standard"} and
                set(record["profile"]) == {"id", "boot_route"} and
                set(record["time"]) == {"unit", "requested", "bound", "requested_by_core", "consumed",
                                        "total", "instructions", "scu_transfers", "stop_reason"} and
                set(record["expectation_origin"]) == {"manual", "urls", "listing_reference"}, "raw_shape")
        validate_raw(record)
        semantic, timing, fault = record["semantic"], record["time"], record["fault"]
    except Exception:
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


def aggregate(runs, controls, expected=REQUIRED_CONTROLS):
    """One policy for canonical evidence and intentional missing/skip probes."""
    attempts = list(runs) + list(controls.values())
    if len(runs) != 3 or any(name not in controls for name in expected) or any(
            a.get("required", True) and a["classification"] == "skipped" for a in attempts):
        return "INCOMPLETE", 1
    if any(a["classification"] != "pass" for a in runs) or any(
            controls[name]["classification"] != classification for name, classification in expected.items()):
        return "FAIL", 1
    return "PASS", 0


def failure_controls(runner, fixture, runs, manifest, runner_digest, controls, inject_failure=False):
    argv = [runner, "--interaction", str(fixture)]
    def run(name, command, deadline=3, validator=validate_success):
        process = collect(command, deadline)
        attempt = classify_attempt(process, validator)
        attempt["expected_classification"] = REQUIRED_CONTROLS[name]
        controls[name] = attempt
        return process, attempt

    run("wrong_expectation", argv + ["--expect-override", "512", "8"])
    if inject_failure:
        raise ValueError("controlled late failure; exception text is never published")
    # Each wrapper first really executes the runner and checks its return code.
    wrapper = ("import os,subprocess,sys; "
               "p=subprocess.run(sys.argv[1:],stdout=subprocess.DEVNULL,timeout=3); "
               "os.write(2,('wrapped_runner_exit='+str(p.returncode)+'\\n').encode()); "
               "sys.exit(p.returncode) if p.returncode else None; ")
    for name, tail in (("missing_output", ""), ("malformed_output", "os.write(1,b'{broken')"),
                       ("invalid_utf8", "os.write(1,b'\\xff')"),
                       ("multiple_json", "os.write(1,b'{}{}')")):
        process, attempt = run(name, [sys.executable, "-c", wrapper + tail] + argv)
        require(b"wrapped_runner_exit=0" in process["stderr"], "wrapper_runner_failed")

    timeout_program = (
        "import os,signal,subprocess,sys,time\n"
        "child=subprocess.Popen([sys.executable,'-c','import time;time.sleep(30)'])\n"
        "def stop(sig,frame):\n"
        " child.wait(timeout=1)\n"
        " sys.exit(0)\n"
        "signal.signal(signal.SIGTERM,stop)\n"
        "print(child.pid,flush=True)\n"
        "time.sleep(30)\n")
    process, timeout = run("timeout", [sys.executable, "-c", timeout_program], deadline=0.4)
    try:
        descendant = int(process["stdout"].decode().strip())
        require(descendant > 0, "descendant_pid")
        try:
            os.kill(descendant, 0)
        except ProcessLookupError:
            gone = True
        else:
            gone = False
        require(gone and process["reaped"], "timeout_cleanup")
        timeout["cleanup_verified"] = True
        # PIDs are transient process evidence, not portable fixture identity.
    except (UnicodeError, ValueError, OSError):
        timeout.update(classification="harness_failure", detail=dict(code="timeout_cleanup"))

    with tempfile.TemporaryDirectory() as directory:
        changed = bytearray(bounded_read(fixture, 4096))
        changed[:2] = b"\xff\xff"
        bad = Path(directory) / "unsupported-master.bin"
        bad.write_bytes(changed)
        _, attempt = run("guest_failure", [runner, "--interaction", str(bad)])
        if attempt["record"] is not None:
            enrich(attempt["record"], manifest, runner_digest, sha(changed))
            attempt["record"]["fixture"]["controlled_mutation"] = "unsupported opcode at master entry"
            require(attempt["record"]["fault"] == dict(kind="unknown_opcode", cpu=0, pc=0,
                                                        opcode=65535, address=None), "actual_guest_fault")
        preloaded = bytearray(532)
        preloaded[:152] = changed
        for result in EXPECTED:
            preloaded[result["address"]:result["address"]+4] = result["value"].to_bytes(4, "big")
        bad.write_bytes(preloaded)
        _, attempt = run("preloaded_guest_failure", [runner, "--interaction", str(bad)])
        require(attempt["record"] is not None and attempt["return_code"] != 0 and
                attempt["record"]["semantic"]["observed"] == EXPECTED and
                attempt["record"]["semantic"]["pass"] is False and
                attempt["record"]["fault"]["kind"] == "unknown_opcode", "preloaded_guest_fault")
        enrich(attempt["record"], manifest, runner_digest, sha(preloaded))
        attempt["record"]["fixture"]["controlled_mutation"] = "preloaded expected words and unsupported master opcode"
        run("missing_executable", [str(Path(directory) / "absent-executable")])
    run("crash", [sys.executable, "-c", "import os,signal;os.kill(os.getpid(),signal.SIGKILL)"])
    def broken_validator(_):
        raise RuntimeError("controlled validator exception")
    run("validator_exception", argv, validator=broken_validator)
    flood = ("import os,threading\n"
             "def write(fd):\n"
             " while True: os.write(fd,b'x'*8192)\n"
             "t=threading.Thread(target=write,args=(2,));t.start()\n"
             "write(1)\n")
    process, attempt = run("output_limit", [sys.executable, "-c", flood])
    require(len(process["stdout"]) <= STREAM_LIMIT and len(process["stderr"]) <= STREAM_LIMIT and
            process["error"] == "output_limit" and process["reaped"], "bounded_concurrent_collection")
    attempt["cleanup_verified"] = True
    run("short_budget", argv + ["--budget", "4"])
    # Fresh child harnesses run three actual guests and exit nonzero for an
    # intentionally skipped or absent required control. The same classifier
    # checks their actual process return and independently reapplies aggregation.
    for name, mode in (("required_skip", "skip"), ("required_absent", "absent")):
        run(name, [sys.executable, str(Path(__file__)), "--runner", runner, "--fixture", str(fixture),
                   "--aggregate-probe", mode])
    for attempt in controls.values():
        if attempt["record"] is not None and "source_revision" not in attempt["record"]:
            enrich(attempt["record"], manifest, runner_digest)
    return controls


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
                               ("expectation_origin", "expected_values_origin", "observed output"),
                               ("build", "compiler_version", "/private/build/compiler"),
                               ("build", "compiler_version", "C:\\private\\compiler"),
                               ("build", "compiler_version", "Traceback (most recent call last)")):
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
    for mode in ("same", "symlink", "hardlink"):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "program.s"
            original = bounded_read(FIXTURE_DIR / "program.s", 65536)
            source.write_bytes(original)
            output = source if mode == "same" else Path(directory) / "alias.s"
            if mode == "symlink":
                output.symlink_to(source)
            elif mode == "hardlink":
                os.link(source, output)
            process = collect([sys.executable, str(FIXTURE_DIR / "encode.py"),
                               "--source", str(source), "--output", str(output)])
            require(process["return_code"] == 1 and source.read_bytes() == original and
                    output.read_bytes() == original, "encoder_source_alias")
    return {"pass": True, "rejected_mutations": len(cases), "encoder_refusals": len(bad_sources),
            "encoder_source_alias_refusals": 3, "optimized_python": not __debug__}


def privacy_controls(runner, fixture):
    payloads = ["/example-root/private folder/asset.bin", '"/example-root/quoted folder/quoted.bin"',
                "C:\\example-root\\private folder\\asset.bin", "\\\\examplehost\\private share\\asset.bin"]
    attempts = []
    for payload in payloads:
        data = payload.encode("utf-8")
        process = collect([sys.executable, "-c", "import os;os.write(1," + repr(data) +
                           ");os.write(2," + repr(data) + ")"])
        attempt = classify_attempt(process)
        require(attempt["classification"] == "malformed_output" and
                attempt["collection"]["stdout_sha256"] == sha(data) and
                attempt["collection"]["stderr_sha256"] == sha(data), "private_stream_control")
        attempts.append(attempt)
        wrapper = ("import json,subprocess,sys\n"
                   "p=subprocess.Popen(sys.argv[2:],stdout=subprocess.PIPE,stderr=subprocess.DEVNULL)\n"
                   "data=p.stdout.read(65537)\n"
                   "code=p.wait(timeout=3)\n"
                   "if code or len(data)>65536: sys.exit(2)\n"
                   "record=json.loads(data)\n"
                   "record['build']['compiler_version']=sys.argv[1]\n"
                   "print(json.dumps(record))\n")
        attempt = classify_attempt(collect([sys.executable, "-c", wrapper, payload,
                                            runner, "--interaction", str(fixture)]))
        require(attempt["classification"] == "malformed_output" and attempt["record"] is None,
                "private_structured_control")
        attempts.append(attempt)
    published = json.dumps(attempts)
    require(all(fragment not in published for fragment in
                ("example-root", "private folder", "asset.bin", "quoted folder", "quoted.bin", "examplehost", "private share")),
            "private_components_published")
    return {"pass": True, "actual_child_cases": len(attempts), "attempts": attempts}


def run_evidence(runner, fixture, inject_control_failure=False, check_late_failure=True):
    # Own mutable evidence before any work. A later refusal/cleanup/assertion
    # preserves every observed attempt rather than replacing it with emptiness.
    report = dict(schema_version=1, component="shared-interaction-evidence", status="FAIL", runs=[], controls={},
                  repeatability={"pass": False, "fields_compared": COMPARE_FIELDS}, admission_checks={},
                  qualification_limits=["Local evidence unavailable; no hardware qualification"])
    stage = "fixture_admission"
    try:
        manifest = admit_fixture(fixture)
        report["qualification_limits"] = manifest["qualification_limits"]
        stage = "runner_identity"
        runner_digest = sha(bounded_read(Path(runner), 64 * 1024 * 1024))
        stage = "guest_runs"
        for _ in range(3):
            attempt = classify_attempt(collect([runner, "--interaction", str(fixture)]))
            report["runs"].append(attempt)
            if attempt["record"] is not None:
                enrich(attempt["record"], manifest, runner_digest)
            if attempt["classification"] == "pass":
                validate_enriched(attempt["record"], manifest, runner_digest)
        runs = report["runs"]
        repeat = all(a["classification"] == "pass" for a in runs) and all(
            all(a["record"][key] == runs[0]["record"][key] for key in COMPARE_FIELDS) for a in runs[1:])
        report["repeatability"]["pass"] = repeat
        stage = "admission_controls"
        if repeat:
            report["admission_checks"] = admission_controls(manifest, runs[0]["record"], runner_digest)
        stage = "failure_controls"
        failure_controls(runner, fixture, runs, manifest, runner_digest, report["controls"], inject_control_failure)
        stage = "privacy_controls"
        report["privacy_checks"] = privacy_controls(runner, fixture)
        if check_late_failure:
            stage = "partial_evidence_control"
            report["partial_evidence_check"] = late_failure_control(runner, fixture)
        stage = "aggregation"
        report["status"], _ = aggregate(runs, report["controls"])
        if not repeat:
            report["status"] = "FAIL"
        require(all(fragment not in json.dumps(report) for fragment in
                    ("example-root", "private folder", "asset.bin", "quoted folder", "quoted.bin",
                     "examplehost", "private share")), "private_components_in_final_report")
        report["privacy_checks"]["final_report_checked"] = True
    except Exception as error:
        kind = "validation_error" if isinstance(error, (ValueError, KeyError, TypeError)) else (
            "io_error" if isinstance(error, OSError) else "unexpected_error")
        report["status"] = "FAIL"
        report["harness_error"] = dict(classification="harness_failure", stage=stage, kind=kind,
                                        code="host_stage_failed")
    return report


def late_failure_control(runner, fixture):
    process = collect([sys.executable, str(Path(__file__)), "--runner", runner, "--fixture", str(fixture),
                       "--inject-control-failure"], deadline=5)
    report = strict_json(process["stdout"])
    require(process["return_code"] != 0 and report["status"] == "FAIL" and len(report["runs"]) == 3 and
            all(a["classification"] == "pass" for a in report["runs"]) and
            report["controls"]["wrong_expectation"]["classification"] == "wrong_expectation" and
            report["harness_error"] == dict(classification="harness_failure", stage="failure_controls",
                                             kind="validation_error", code="host_stage_failed"),
            "late_partial_evidence")
    return {"pass": True, "return_code": process["return_code"], "retained_runs": len(report["runs"]),
            "retained_controls": len(report["controls"]), "harness_error": report["harness_error"],
            "stdout_sha256": sha(process["stdout"]), "stdout_bytes": len(process["stdout"])}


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


def review_repair_tests(runner):
    checks = []
    source_bytes = bounded_read(FIXTURE_DIR / "program.s", 65536)
    for mode in ("same", "symlink", "hardlink"):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "program.s"
            source.write_bytes(source_bytes)
            output = source if mode == "same" else Path(directory) / "alias.s"
            if mode == "symlink":
                output.symlink_to(source)
            elif mode == "hardlink":
                os.link(source, output)
            process = collect([sys.executable, str(FIXTURE_DIR / "encode.py"),
                               "--source", str(source), "--output", str(output)])
            checks.append((process["return_code"] != 0 and source.read_bytes() == source_bytes,
                           "encoder preserves " + mode + " source alias"))
    with tempfile.TemporaryDirectory() as directory:
        data = bytearray(532)
        data[:152] = literal_image()
        data[:2] = b"\xff\xff"
        for result in EXPECTED:
            data[result["address"]:result["address"]+4] = result["value"].to_bytes(4, "big")
        path = Path(directory) / "preloaded-fault.bin"
        path.write_bytes(data)
        process = collect([runner, "--interaction", str(path)])
        record = strict_json(process["stdout"])
        checks.append((process["return_code"] != 0 and record["fault"]["kind"] == "unknown_opcode" and
                       record["semantic"]["observed"] == EXPECTED and record["semantic"]["pass"] is False,
                       "preloaded expected words do not pass a faulted guest"))
    print("TAP version 13\n1..4")
    for i, (ok, name) in enumerate(checks, 1):
        print(("ok" if ok else "not ok") + f" {i} - {name}")
    return 0 if all(ok for ok, _ in checks) else 1


def host_review_tests(runner, fixture):
    payload = b'/example-root/private folder/asset.bin and "quoted fragment"'
    process = collect([sys.executable, "-c", "import os;os.write(1," + repr(payload) +
                       ");os.write(2," + repr(payload) + ")"])
    attempt = classify_attempt(process)
    published = json.dumps(attempt)
    privacy = all(part not in published for part in ("example-root", "private folder", "asset.bin", "quoted fragment"))
    with tempfile.TemporaryDirectory() as directory:
        output = Path(directory) / "late-report.json"
        wrapper = ("import subprocess,sys\nwith open(sys.argv[1],'wb') as stream:\n"
                   " p=subprocess.run(sys.argv[2:],stdout=stream,stderr=subprocess.DEVNULL,timeout=5)\n"
                   "sys.exit(p.returncode)\n")
        process = collect([sys.executable, "-c", wrapper, str(output), sys.executable, str(Path(__file__)),
                           "--runner", runner, "--fixture", str(fixture), "--inject-control-failure"], deadline=6)
        report = strict_json(bounded_read(output, 512*1024))
    retained = (process["return_code"] != 0 and report["status"] != "PASS" and
                len(report["runs"]) == 3 and "wrong_expectation" in report["controls"] and
                "harness_error" in report)
    checks = [(privacy, "publish no private path fragments from actual child streams"),
              (retained, "retain real runs and controls after late harness failure")]
    print("TAP version 13\n1..2")
    for i, (ok, name) in enumerate(checks, 1):
        print(("ok" if ok else "not ok") + f" {i} - {name}")
    return 0 if all(ok for ok, _ in checks) else 1


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner", required=True)
    parser.add_argument("--fixture", type=Path)
    parser.add_argument("--test-provenance", action="store_true")
    parser.add_argument("--test-controls", action="store_true")
    parser.add_argument("--aggregate-probe", choices=("skip", "absent"))
    parser.add_argument("--test-review-repairs", action="store_true")
    parser.add_argument("--test-host-review", action="store_true")
    parser.add_argument("--inject-control-failure", action="store_true")
    args = parser.parse_args()
    if args.test_review_repairs:
        return review_repair_tests(args.runner)
    with tempfile.TemporaryDirectory() as directory:
        fixture = args.fixture or Path(directory) / "program.bin"
        if args.fixture is None:
            fixture.write_bytes(literal_image())
        if args.test_host_review:
            return host_review_tests(args.runner, fixture)
        if args.aggregate_probe:
            runs = [classify_attempt(collect([args.runner, "--interaction", str(fixture)])) for _ in range(3)]
            controls = {}
            if args.aggregate_probe == "skip":
                empty = dict(return_code=None, timed_out=False, error=None, stdout=b"", stderr=b"",
                             stdout_truncated=False, stderr_truncated=False, reaped=False)
                controls["probe"] = classify_attempt(empty, skip_reason="intentional required-skip probe")
            status, code = aggregate(runs, controls, {"probe": "pass"})
            print(json.dumps(dict(schema_version=1, component="shared-interaction-aggregation-probe",
                                  status=status, runs=runs, controls=controls)))
            return code
        if args.test_provenance:
            return provenance_test(args.runner, fixture)
        if args.test_controls:
            return controls_test(args.runner, fixture)
        try:
            report = run_evidence(args.runner, fixture, args.inject_control_failure,
                                  check_late_failure=not args.inject_control_failure)
            serialized = json.dumps(report, ensure_ascii=True, allow_nan=False)
            require(len(serialized.encode()) <= 512*1024, "report_limit")
            print(serialized)
            return 0 if report["status"] == "PASS" else 1
        except Exception:
            print(json.dumps(dict(schema_version=1, component="shared-interaction-evidence",
                                  status="FAIL", runs=[], controls={},
                                  repeatability={"pass": False, "fields_compared": COMPARE_FIELDS},
                                  qualification_limits=["Local evidence unavailable; no hardware qualification"],
                                  detail=dict(code="host_admission"))))
            return 1


if __name__ == "__main__":
    raise SystemExit(main())
