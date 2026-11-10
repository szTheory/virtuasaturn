#!/usr/bin/env python3
"""Run the public VDP2 contract plus its wrong-pixel negative control."""

from __future__ import annotations

import argparse
from pathlib import Path
import sys

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from interaction_record import collect, excerpt


def require(condition: bool, code: str, process: dict | None = None) -> None:
    if condition:
        return
    print("vdp2 frame contract runner: " + code, file=sys.stderr)
    if process is not None:
        print("stdout: " + excerpt(process["stdout"]), file=sys.stderr)
        print("stderr: " + excerpt(process["stderr"]), file=sys.stderr)
    raise SystemExit(1)


def run_contract(runner: str, fixture: str, *, wrong_pixel: bool) -> dict:
    command = [runner, "--fixture", fixture]
    if wrong_pixel:
        command.append("--wrong-pixel")
    process = collect(command, deadline=20)
    require(process["reaped"] and not process["timed_out"] and process["error"] is None,
            "child_process_failure", process)
    require(not process["stdout_truncated"] and not process["stderr_truncated"],
            "child_output_limit", process)
    return process


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner", required=True)
    parser.add_argument("--fixture", required=True)
    args = parser.parse_args()

    correct = run_contract(args.runner, args.fixture, wrong_pixel=False)
    require(correct["return_code"] == 0 and
            b"ok 2 - assembled bitmap fixture matches independent crop literals" in
            correct["stdout"], "assembled_contract_failed", correct)
    negative = run_contract(args.runner, args.fixture, wrong_pixel=True)
    require(negative["return_code"] == 1 and
            b"not ok 2 - assembled bitmap fixture matches independent crop literals" in
            negative["stdout"], "wrong_pixel_negative_control_not_rejected", negative)
    require(b"check failed" in negative["stderr"],
            "wrong_pixel_did_not_fail_on_literal_assertion", negative)
    print("VDP2 public frame contract passed; wrong-pixel expectation was rejected.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
