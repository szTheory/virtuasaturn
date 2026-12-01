#!/usr/bin/env python3
"""Mode-aware runner for the sanitizer must-fail control (Phase 19 D-09, VER-03).

Starts only the one --runner binary (tests/sanitizer_halt_control.c) through the bounded collector.
In --sanitize mode a halting build must stop at the signed overflow: the second marker never appears,
the exit is non-zero, the collector reports sanitizer_report and stderr names the overflow. A build
that only reports (recover mode) or has no sanitizer prints the second marker and is rejected. In plain
mode only the clean run executes and the halting check is vacuous by design. This runner never changes
sanitizer option variables; scripts/check.py removes them before any child starts. A success prints
nothing from the child, because the CTest failure patterns apply to this test too.
"""

from __future__ import annotations

import argparse
from pathlib import Path
import sys

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from interaction_record import collect, excerpt

DEADLINE = 5
BEFORE = b"before"
AFTER = b"after"
OVERFLOW_MESSAGE = b"signed integer overflow"


def require(condition: bool, code: str, process: dict | None = None) -> None:
    if condition:
        return
    print("sanitizer halt contract: " + code, file=sys.stderr)
    if process is not None:
        print("stdout: " + excerpt(process["stdout"]), file=sys.stderr)
        print("stderr: " + excerpt(process["stderr"]), file=sys.stderr)
    raise SystemExit(1)


def run_control(runner: str, *arguments: str) -> dict:
    """The control binary only, bounded and reaped; a missing binary or a harness fault fails the runner."""
    process = collect([runner, *arguments], deadline=DEADLINE)
    require(process["reaped"] and not process["timed_out"] and process["error"] in (None, "sanitizer_report"),
            "child_process_failure", process)
    require(not process["stdout_truncated"] and not process["stderr_truncated"], "child_output_limit", process)
    return process


def markers(process: dict) -> set[bytes]:
    return set(process["stdout"].split(b"\n"))


def clean_run(runner: str) -> None:
    process = run_control(runner)
    found = markers(process)
    require(process["return_code"] == 0 and process["error"] is None and BEFORE in found and AFTER in found,
            "clean_run_failed", process)


def overflow_run(runner: str) -> None:
    process = run_control(runner, "--overflow")
    found = markers(process)
    # Checked in this order so each failure names the first thing that went wrong.
    require(AFTER not in found and process["return_code"] != 0, "halt_not_observed", process)
    require(process["error"] == "sanitizer_report", "report_missing", process)
    require(BEFORE in found and OVERFLOW_MESSAGE in process["stderr"], "wrong_failure", process)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner", required=True)
    parser.add_argument("--sanitize", action="store_true")
    args = parser.parse_args()

    clean_run(args.runner)
    if not args.sanitize:
        print("sanitizer halt contract passed (plain mode: the halting check is vacuous here)")
        return 0
    overflow_run(args.runner)
    print("sanitizer halt contract passed (sanitize mode: the overflow run halted)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
