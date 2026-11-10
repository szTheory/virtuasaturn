#!/usr/bin/env python3
"""Bounded original-game evidence through the public consumer and real children."""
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
        require(record["schema_version"] == 1 and record["component"] == "original-game", "schema")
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
    parser.add_argument("--fixture", required=True, type=Path)
    parser.add_argument("--manifest", required=True, type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    start = time.monotonic()
    report = dict(schema_version=1, component="original-game-evidence", status="fail", runs=[], controls={})

    def attempt(name, command, expected, deadline=8):
        p = collect(command, deadline)
        classification, record = classify(p)
        item = dict(classification=classification, expected=expected, return_code=p["return_code"],
                    reaped=p["reaped"], timed_out=p["timed_out"], collector_error=p["error"], record=record)
        if name == "success":
            report["runs"].append(item)
        else:
            report["controls"][name] = item
        require(classification == expected, "control_" + name)
        return p, record

    try:
        image = bounded_read(args.fixture, 65536)
        manifest_bytes = bounded_read(args.manifest, 65536)
        manifest = json.loads(manifest_bytes)
        identity = manifest["memory_contract"]["image_identity"]
        require(len(image) == identity["program_bin_bytes"] and
                hashlib.sha256(image).hexdigest() == identity["program_bin_sha256"], "image_identity")
        report["identities"] = dict(image_sha256=hashlib.sha256(image).hexdigest(),
            manifest_sha256=hashlib.sha256(manifest_bytes).hexdigest(),
            runner_sha256=hashlib.sha256(bounded_read(Path(args.runner), 16*1024*1024)).hexdigest())
        command = [args.runner, "--fixture", str(args.fixture)]
        _, good = attempt("success", command, "pass")
        require(good["split_invariance"] and good["completed_checkpoints"] == 49 and
                good["consumed_ticks"] == good["requested_ticks"] == 1998848 and
                good["profile"] == 3 and good["readiness_tick"] <= 393216 and
                len(good["observations"]) == 50, "success_contract")
        for i, observed in enumerate(good["observations"]):
            require(observed["semantic_pass"] and observed["pixel_pass"] and observed["split_pass"] and
                    observed["tick"] == 393216+i*32768 and
                    observed["frame"] == dict(width=320,height=224,stride=640,id=observed["tick"]//1024),
                    "checkpoint_contract")
        for control, detail in (("wrong-semantic", "initial_semantics"), ("wrong-pixel", "initial_pixels"),
                ("no-input", "game_semantics"), ("missing-frame", "frame_unavailable"),
                ("truncated-frame", "frame_capacity"), ("malformed-frame", "frame_geometry"),
                ("unsupported-profile", "load")):
            attempt(control, command + ["--" + control], detail)
        with tempfile.TemporaryDirectory() as directory:
            bad = Path(directory) / "malformed.bin"
            bad.write_bytes(b"\xff\xff" + image[2:])
            _, fault = attempt("guest-fault", [args.runner, "--fixture", str(bad)], "guest_fault")
            require(fault["fault_kind"] == 5 and fault["consumed_ticks"] == 1, "actual_guest_fault")
            attempt("launch", [str(Path(directory) / "absent-executable")], "harness_failure")
        # A real parent and descendant share the isolated group; parent reaps on TERM.
        hang = ("import os,signal,subprocess,sys,time\n"
                "p=subprocess.Popen([sys.executable,'-c','import time;time.sleep(30)'])\n"
                "def stop(sig,frame):\n p.wait(timeout=1)\n sys.exit(0)\n"
                "signal.signal(signal.SIGTERM,stop)\nprint(p.pid,flush=True)\ntime.sleep(30)\n")
        p, _ = attempt("timeout", [sys.executable, "-c", hang], "timeout", .3)
        descendant = int(p["stdout"].decode().strip())
        try:
            os.kill(descendant, 0)
        except ProcessLookupError:
            gone = True
        else:
            gone = False
        require(gone and p["reaped"], "descendant_reap")
        report["controls"]["timeout"]["descendant_reaped"] = True
        attempt("crash", [sys.executable, "-c", "import os,signal;os.kill(os.getpid(),signal.SIGKILL)"], "crash")
        # Exercise the actual helper's cleanup-error path on a real completed child.
        # Only the signal syscall seam is refused; no result dictionary is fabricated.
        original_killpg = os.killpg
        def refuse_signal(pid, sig):
            raise PermissionError("controlled signal refusal")
        try:
            os.killpg = refuse_signal
            attempt("cleanup-refusal", [sys.executable, "-c", "print('{}')"], "cleanup_failure")
        finally:
            os.killpg = original_killpg
        require(all(x["reaped"] for x in report["controls"].values()
                    if x["classification"] != "harness_failure"), "required_reap")
        report["status"] = "pass"
    except (ValueError, OSError, KeyError, TypeError):
        report["failure"] = "required_observation_failed"
    report["elapsed_seconds"] = round(time.monotonic()-start, 6)
    payload = json.dumps(report, indent=2, allow_nan=False) + "\n"
    if args.output:
        args.output.write_text(payload)
    print(payload)
    return 0 if report["status"] == "pass" else 1


if __name__ == "__main__":
    raise SystemExit(main())
