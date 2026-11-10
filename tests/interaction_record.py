#!/usr/bin/env python3
"""Bounded public shared-interaction process evidence (Python standard library)."""
import argparse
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


def classify_attempt(process):
    attempt = dict(classification="harness_failure", return_code=process["return_code"],
                   timed_out=process["timed_out"],
                   stdout_excerpt=process["stdout"][:1024].decode("utf-8", "replace"),
                   stderr_excerpt=process["stderr"][:1024].decode("utf-8", "replace"),
                   stdout_truncated=process["stdout_truncated"],
                   stderr_truncated=process["stderr_truncated"],
                   detail=dict(code="unknown"), record=None, required=True, skip_reason=None)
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
        record = json.loads(process["stdout"].decode("utf-8"))
        require(record["schema_version"] == 2, "schema")
        require(record["producer"]["component"] == "virtuasaturn-headless", "producer")
        require(record["profile"]["id"] == "shared-machine-diagnostic", "profile")
        semantic, timing, fault = record["semantic"], record["time"], record["fault"]
        require(len(semantic["observed"]) == 5, "result_shape")
    except (UnicodeError, ValueError, KeyError, TypeError):
        return finish("malformed_output", "invalid_record")
    attempt["record"] = record
    if fault["kind"] != "none":
        return finish("guest_failure", "typed_guest_fault")
    if timing["stop_reason"] == "budget_exhausted":
        return finish("incomplete", "short_budget")
    if semantic["expected"] != semantic["observed"]:
        return finish("wrong_expectation", "semantic_mismatch")
    try:
        require(semantic["expected"] == EXPECTED and semantic["pass"] is True, "semantics")
        require(timing["total"] == 20 and timing["instructions"] == 27 and
                timing["scu_transfers"] == 1, "work")
        require(process["return_code"] == 0, "exit")
    except ValueError:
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


def run_evidence(runner, fixture):
    return dict(runs=[classify_attempt(collect([runner, "--interaction", str(fixture)]))])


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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner", required=True)
    parser.add_argument("--fixture", type=Path)
    parser.add_argument("--test-provenance", action="store_true")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as directory:
        fixture = args.fixture or Path(directory) / "program.bin"
        if args.fixture is None:
            fixture.write_bytes(literal_image())
        return (provenance_test if args.test_provenance else tracer)(args.runner, fixture)


if __name__ == "__main__":
    raise SystemExit(main())
