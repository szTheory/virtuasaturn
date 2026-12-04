#!/usr/bin/env python3
"""Registered contract: the white-box classification sweep matches the recorded baseline.

Usage: cpu_classification_contract.py --runner PATH --baseline PATH [--controls-only]

Runs the sweep executable (tests/cpu_classify_sweep.c, built headless) for profiles 1 to 5 over all
65,536 words, each run writing its text to a file in a per-run directory inside the build tree,
hashes each file with SHA-256 and compares the digest with tests/fixtures/cpu-baseline/classification.json.
A negative control in the same run requires the comparison to reject a baseline copy with one digest
flipped. `--controls-only` runs only that in-process control and starts no child.

Exit status: 0 pass, 1 mismatch or contract failure (`cpu_classification_contract: <code>` on stderr),
2 usage. The only process this script starts is the sweep executable it is given, by argv list, with no
shell, in its own session, under a deadline, with the sanitizer option variables removed.
"""

from __future__ import annotations

import argparse
import copy
import hashlib
import json
import os
from pathlib import Path
import shutil
import signal
import stat
import subprocess
import sys
import re

sys.dont_write_bytecode = True

PROFILES = (1, 2, 3, 4, 5)
WORDS = 65536
SWEEP_DEADLINE_SECONDS = 60.0
SWEEP_OUTPUT_LIMIT = 16 * 1024 * 1024
CACHE_BYTE_LIMIT = 4 * 1024 * 1024
BASELINE_BYTE_LIMIT = 256 * 1024
SANITIZER_OPTION_VARIABLES = ("ASAN_OPTIONS", "UBSAN_OPTIONS", "LSAN_OPTIONS")
ROOT = Path(__file__).resolve().parents[1]


class ContractFailure(Exception):
    def __init__(self, code: str) -> None:
        super().__init__(code)
        self.code = code


def load_baseline(path: Path) -> dict[str, object]:
    try:
        if path.stat().st_size > BASELINE_BYTE_LIMIT:
            raise ContractFailure("baseline_too_large")
        data = json.loads(path.read_bytes().decode("utf-8", errors="strict"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as error:
        raise ContractFailure("baseline_unreadable") from error
    if not isinstance(data, dict) or not isinstance(data.get("profiles"), dict):
        raise ContractFailure("baseline_malformed")
    return data


def recorded_digests(baseline: dict[str, object]) -> dict[int, str]:
    profiles = baseline["profiles"]
    digests: dict[int, str] = {}
    for profile in PROFILES:
        entry = profiles.get(str(profile)) if isinstance(profiles, dict) else None
        digest = entry.get("sha256") if isinstance(entry, dict) else None
        if not isinstance(digest, str) or len(digest) != 64:
            raise ContractFailure("baseline_malformed")
        digests[profile] = digest
    return digests


def first_mismatch(actual: dict[int, str], baseline: dict[str, object]) -> int | None:
    """The first profile whose digest differs from the baseline, or None when all agree."""
    recorded = recorded_digests(baseline)
    for profile in PROFILES:
        if actual.get(profile) != recorded[profile]:
            return profile
    return None


def negative_control(baseline: dict[str, object]) -> None:
    """The comparison must accept the recorded digests and reject a copy with one digest flipped."""
    recorded = recorded_digests(baseline)
    if first_mismatch(dict(recorded), baseline) is not None:
        raise ContractFailure("control_rejected_the_recorded_digests")
    flipped = copy.deepcopy(baseline)
    entry = flipped["profiles"]["3"]
    digest = entry["sha256"]
    entry["sha256"] = ("1" if digest[0] != "1" else "2") + digest[1:]
    if first_mismatch(dict(recorded), flipped) != 3:
        raise ContractFailure("control_accepted_a_flipped_digest")


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with open(path, "rb") as stream:
        while True:
            chunk = stream.read(1 << 20)
            if not chunk:
                break
            digest.update(chunk)
    return digest.hexdigest()


def stop_group(child: subprocess.Popen) -> None:
    try:
        os.killpg(child.pid, signal.SIGKILL)
    except (ProcessLookupError, PermissionError):
        pass
    try:
        child.wait(timeout=5.0)
    except subprocess.TimeoutExpired:
        pass


def sweep_digest(runner: Path, profile: int, run_dir: Path) -> str:
    """One sweep: text to a file, bounded by a deadline, then hashed."""
    text_path = run_dir / ("profile-%d.txt" % profile)
    error_path = run_dir / ("profile-%d.err" % profile)
    environment = {key: value for key, value in os.environ.items() if key not in SANITIZER_OPTION_VARIABLES}
    argv = [str(runner), "--profile", str(profile), "--first", "0", "--count", str(WORDS),
            "--out", str(text_path)]
    with open(error_path, "wb") as errors:
        child = subprocess.Popen(argv, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=errors,
                                 env=environment, shell=False, start_new_session=True)
        try:
            status = child.wait(timeout=SWEEP_DEADLINE_SECONDS)
        except subprocess.TimeoutExpired as error:
            stop_group(child)
            raise ContractFailure("sweep_deadline profile=%d" % profile) from error
        finally:
            if child.poll() is None:
                stop_group(child)
    if status != 0:
        raise ContractFailure("sweep_failed profile=%d status=%d" % (profile, status))
    try:
        info = text_path.lstat()
    except OSError as error:
        raise ContractFailure("sweep_no_output profile=%d" % profile) from error
    if not stat.S_ISREG(info.st_mode) or info.st_size > SWEEP_OUTPUT_LIMIT:
        raise ContractFailure("sweep_no_output profile=%d" % profile)
    return sha256_file(text_path)


def check_runner(value: str) -> Path:
    runner = Path(value)
    if not runner.is_absolute():
        runner = ROOT / runner
    runner = Path(os.path.abspath(runner))
    build = ROOT / "build"
    if build.is_symlink() or not build.is_dir():
        raise ContractFailure("runner_build_root")
    try:
        relative = runner.relative_to(build)
    except ValueError as error:
        raise ContractFailure("runner_outside_build") from error
    current = build
    for part in relative.parts:
        current = current / part
        if current.is_symlink():
            raise ContractFailure("runner_symlink")
    if runner.name != "cpu_classification_sweep":
        raise ContractFailure("runner_name")
    try:
        info = runner.resolve(strict=True).stat()
    except OSError as error:
        raise ContractFailure("runner_missing") from error
    if not stat.S_ISREG(info.st_mode) or not os.access(runner, os.X_OK):
        raise ContractFailure("runner_not_executable")
    cache = runner.parent / "CMakeCache.txt"
    if cache.is_symlink() or not cache.is_file() or cache.stat().st_size > CACHE_BYTE_LIMIT:
        raise ContractFailure("runner_cache_missing")
    cache_text = cache.read_text(encoding="utf-8", errors="strict")
    for key in ("VS_ENABLE_APPKIT", "VS_ENABLE_NATIVE_TESTS"):
        if re.findall(r"(?m)^%s:BOOL=(ON|OFF)$" % key, cache_text) != ["OFF"]:
            raise ContractFailure("runner_cache_not_headless")
    return runner.resolve(strict=True)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--runner", required=True, help="the cpu_classification_sweep executable")
    parser.add_argument("--baseline", required=True, help="classification.json to compare with")
    parser.add_argument("--controls-only", action="store_true", help="run the in-process control only")
    args = parser.parse_args(argv)
    try:
        baseline = load_baseline(Path(args.baseline))
        negative_control(baseline)
        if args.controls_only:
            print("cpu_classification_contract: controls pass")
            return 0
        runner = check_runner(args.runner)
        run_dir = runner.parent / ("cpu-classification-run-%d" % os.getpid())
        run_dir.mkdir(parents=True, exist_ok=False)
        try:
            actual: dict[int, str] = {}
            for profile in PROFILES:
                actual[profile] = sweep_digest(runner, profile, run_dir)
                recorded = recorded_digests(baseline)
                if actual[profile] != recorded[profile]:
                    raise ContractFailure("classification_mismatch profile=%d" % profile)
        finally:
            shutil.rmtree(run_dir, ignore_errors=True)
        if first_mismatch(actual, baseline) is not None:
            raise ContractFailure("classification_mismatch")
    except ContractFailure as failure:
        print("cpu_classification_contract: " + failure.code, file=sys.stderr)
        return 1
    print("cpu_classification_contract: classification matches the baseline for profiles 1 to 5")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
