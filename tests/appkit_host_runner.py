#!/usr/bin/env python3
"""Bounded real AppKit evidence and fail-closed process controls."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import signal
import sys
import tempfile
import time

sys.dont_write_bytecode = True
from interaction_record import bounded_read, collect


def require(condition, code):
    if not condition:
        raise ValueError(code)


def classify(process):
    if process["error"] == "cleanup_failure" or not process["reaped"] and process["error"] is None:
        return "cleanup_failure", None
    if process["timed_out"]:
        return "timeout", None
    if process["error"] or process["stdout_truncated"] or process["stderr_truncated"]:
        return "harness_failure", None
    if process["return_code"] < 0:
        return "crash", None
    try:
        record = json.loads(process["stdout"].decode("utf-8"))
        require(record["schema_version"] == 3 and record["component"] == "appkit-background", "schema")
        require(record["status"] in ("pass", "fail"), "status")
    except (ValueError, KeyError, TypeError, UnicodeError):
        return "malformed_output", None
    if process["return_code"] == 0 and record["status"] == "pass":
        return "pass", record
    if process["return_code"] != 0 and record["status"] == "fail":
        return record["detail"], record
    return "inconsistent_exit", record


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner", required=True)
    parser.add_argument("--app", required=True)
    parser.add_argument("--fixture", required=True, type=Path)
    parser.add_argument("--manifest", required=True, type=Path)
    parser.add_argument("--legacy-fixture", required=True, type=Path)
    parser.add_argument("--legacy-manifest", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    start = time.monotonic()
    report = dict(schema_version=1, component="appkit-evidence", status="fail", controls={})

    def attempt(name, command, expected, deadline=2):
        remaining = 14 - (time.monotonic()-start)
        require(remaining > 0, "overall_deadline")
        then = time.monotonic()
        process = collect(command, min(deadline, remaining))
        classification, record = classify(process)
        item = dict(classification=classification, expected=expected, return_code=process["return_code"],
                    reaped=process["reaped"], timed_out=process["timed_out"], collector_error=process["error"],
                    elapsed_seconds=round(time.monotonic()-then, 6), record=record)
        report.setdefault("runs" if name == "success" else "controls", {})[name] = item
        require(classification == expected, "control_"+name)
        return process, record

    try:
        image = bounded_read(args.fixture, 65536)
        manifest_bytes = bounded_read(args.manifest, 65536)
        manifest = json.loads(manifest_bytes)
        identity = manifest["memory_contract"]["image_identity"]
        require(len(image) == identity["program_bin_bytes"] and
                hashlib.sha256(image).hexdigest() == identity["program_bin_sha256"], "image_identity")
        legacy = bounded_read(args.legacy_fixture, 65536)
        legacy_manifest_bytes = bounded_read(args.legacy_manifest, 65536)
        legacy_identity = json.loads(legacy_manifest_bytes)["memory_contract"]["image_identity"]
        require(len(legacy) == legacy_identity["program_bin_bytes"] and
                hashlib.sha256(legacy).hexdigest() == legacy_identity["program_bin_sha256"], "legacy_identity")
        report["identities"] = dict(image_sha256=hashlib.sha256(image).hexdigest(),
            manifest_sha256=hashlib.sha256(manifest_bytes).hexdigest(),
            legacy_image_sha256=hashlib.sha256(legacy).hexdigest(),
            legacy_manifest_sha256=hashlib.sha256(legacy_manifest_bytes).hexdigest(),
            runner_sha256=hashlib.sha256(bounded_read(Path(args.runner), 32*1024*1024)).hexdigest(),
            app_sha256=hashlib.sha256(bounded_read(Path(args.app), 32*1024*1024)).hexdigest())
        captures = args.output.parent / "appkit-captures"
        captures.mkdir(exist_ok=True)
        expected_captures = {state+".png" for state in ("initial", "win", "replay", "fault", "legacy-initial")}
        for name in expected_captures:
            (captures/name).unlink(missing_ok=True)
        command = [args.runner, "--fixture", str(args.fixture), "--profile", "graphics", "--automation-background"]
        _, good = attempt("success", command+["--legacy-fixture", str(args.legacy_fixture),
                         "--captures", str(captures)], "pass", 11)
        require(good["profile"] == 4 and good["lifecycle_pass"] and
                len(good["observations"]) == 12 and good["timer_callbacks"] > 0, "native_success_contract")
        counters = ("activation_requests", "window_requests", "key_requests", "order_requests", "responder_requests",
                    "policy_requests", "active_notifications", "key_notifications", "main_notifications")

        def safe_record(record):
            require(all(record[key] == 0 for key in counters) and record["safety"] and
                    all(item["safe"] and item["policy"] == 2 and not item["active"] and
                        item["windows"] == 0 and not item["has_responder"] for item in record["safety"]),
                    "background_safety")

        safe_record(good)
        # Literal software expectations, independent of the manifest and guest assembler.
        cells = [1, 0, 0, 1, 1, 2, 2, 3, 3, 1, 1, 1]
        masks = [0, 1, 1, 1, 1, 5, 5, 13, 13, 0, 0, 0]
        counts = [0, 1, 1, 1, 1, 2, 2, 3, 3, 0, 0, 0]
        identities = [1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 384]
        for index, observed in enumerate(good["observations"]):
            tick = 393216 if index == 11 else 2097152+min(index, 9)*524288
            profile = 3 if index == 11 else 4
            require(observed["profile"] == profile and observed["tick"] == tick and
                    observed["frame_id"] == identities[index] and observed["cell"] == cells[index] and
                    observed["mask"] == masks[index] and observed["count"] == counts[index] and
                    observed["won"] == (1 if index in (7, 8) else 0) and
                    observed["raw_and_semantic_pass"] and observed["capture_pass"] and observed["shell_pass"] and
                    observed["literal_samples"] == 16 and
                    observed["capture_width"] > 0 and observed["capture_height"] > 0 and
                    observed["capture_width"] <= 1600 and observed["capture_height"] <= 1120,
                    "native_checkpoint_contract")
        _, rejected = attempt("native-failures", command+["--control", "native-failures"], "pass", 4)
        safe_record(rejected)
        expected = {"wrong-semantic":"semantic", "wrong-pixel":"capture_pixel", "no-input":"semantic",
                    "missing-frame":"raw_frame", "malformed-frame":"frame_geometry", "missing-capture":"capture_missing"}
        require(len(rejected["negative_controls"]) == len(expected) and
                {item["control"]:item["detail"] for item in rejected["negative_controls"]} == expected and
                all(item["observed_success"] is False for item in rejected["negative_controls"]), "native_failure_controls")
        with tempfile.TemporaryDirectory() as directory:
            bad = Path(directory)/"bad.bin"
            bad.write_bytes(b"\xff\xff"+image[2:])
            _, fault = attempt("guest-fault", [args.runner, "--fixture", str(bad), "--profile", "graphics",
                                              "--automation-background"], "guest_time_or_fault")
            safe_record(fault)
            attempt("launch", [str(Path(directory)/"absent-executable")], "harness_failure")
        attempt("malformed-output", [sys.executable, "-c", "print('invalid-json')"], "malformed_output")
        hang = ("import signal,subprocess,sys,time\n"
                "p=subprocess.Popen([sys.executable,'-c','import time;time.sleep(30)'])\n"
                "def stop(sig,frame):\n p.wait(timeout=1)\n sys.exit(0)\n"
                "signal.signal(signal.SIGTERM,stop)\nprint(p.pid,flush=True)\ntime.sleep(30)\n")
        process, _ = attempt("timeout", [sys.executable, "-c", hang], "timeout", .3)
        descendant = int(process["stdout"].decode().strip())
        try:
            os.kill(descendant, 0)
        except ProcessLookupError:
            gone = True
        else:
            gone = False
        require(gone and process["reaped"], "descendant_reap")
        report["controls"]["timeout"]["descendant_reaped"] = True
        attempt("crash", [sys.executable, "-c", "import os,signal;os.kill(os.getpid(),signal.SIGKILL)"], "crash")
        original_killpg = os.killpg
        def refuse_signal(pid, sig):
            raise PermissionError("controlled signal refusal")
        try:
            os.killpg = refuse_signal
            attempt("cleanup-refusal", [sys.executable, "-c", "print('{}')"], "cleanup_failure")
        finally:
            os.killpg = original_killpg
        then = time.monotonic()
        remaining = 14-(time.monotonic()-start)
        require(remaining > 0, "overall_deadline")
        production = collect([args.app, "--image", str(args.fixture), "--profile", "graphics",
                              "--automation-background", "--close-after", ".2"], min(2, remaining))
        require(production["reaped"] and not production["timed_out"] and not production["error"] and
                production["return_code"] == 0 and not production["stdout_truncated"] and
                not production["stderr_truncated"], "production_launch_close")
        report["production"] = dict(explicit_image_argument=True, background_close=True, profile=4,
            return_code=0, reaped=True, elapsed_seconds=round(time.monotonic()-then, 6))
        report["captures"] = {name:dict(bytes=(captures/name).stat().st_size,
            sha256=hashlib.sha256(bounded_read(captures/name,2*1024*1024)).hexdigest())
            for name in sorted(expected_captures)}
        report["status"] = "pass"
    except (ValueError, OSError, KeyError, TypeError):
        report["failure"] = "required_native_observation_failed"
    report["elapsed_seconds"] = round(time.monotonic()-start, 6)
    payload = json.dumps(report, indent=2, allow_nan=False)+"\n"
    args.output.write_text(payload)
    print(payload)
    return 0 if report["status"] == "pass" else 1


if __name__ == "__main__":
    raise SystemExit(main())
