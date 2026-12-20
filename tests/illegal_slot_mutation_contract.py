#!/usr/bin/env python3
"""Prove the public delay-slot contract rejects a changed illegal-slot rule."""

from __future__ import annotations

import argparse
import os
from pathlib import Path
import re
import signal
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
MUTATION_FROM = "    case VS_SH2_FORM_BT_DISP:\n"
MUTATION_TO = ""
CACHE_BYTE_LIMIT = 4 * 1024 * 1024
COMPILE_FLAGS = ["-std=c17", "-O2", "-Wall", "-Wextra", "-Wpedantic", "-Werror"]


class ContractFailure(Exception):
    pass


def environment() -> dict[str, str]:
    return {"LC_ALL": "C"}


def confined_build_path(value: str) -> Path:
    build = ROOT / "build"
    if build.is_symlink() or not build.is_dir():
        raise ContractFailure("build_root")
    candidate = Path(value)
    if not candidate.is_absolute():
        candidate = Path.cwd() / candidate
    candidate = Path(os.path.abspath(candidate))
    try:
        relative = candidate.relative_to(build)
    except ValueError as error:
        raise ContractFailure("path_outside_build") from error
    current = build
    for part in relative.parts:
        current = current / part
        if current.is_symlink():
            raise ContractFailure("symlinked_build_path")
    return candidate


def check_headless_cache(directory: Path) -> None:
    cache = directory / "CMakeCache.txt"
    if cache.is_symlink() or not cache.is_file() or cache.stat().st_size > CACHE_BYTE_LIMIT:
        raise ContractFailure("cache_missing")
    text = cache.read_text(encoding="utf-8", errors="strict")
    for key in ("VS_ENABLE_APPKIT", "VS_ENABLE_NATIVE_TESTS"):
        if re.findall(r"(?m)^%s:BOOL=(ON|OFF)$" % key, text) != ["OFF"]:
            raise ContractFailure("cache_not_headless")


def run(argv: list[str], timeout: float = 8.0) -> tuple[int, bytes, bytes]:
    try:
        child = subprocess.Popen(argv, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                 stderr=subprocess.PIPE, env=environment(), shell=False,
                                 start_new_session=True)
    except OSError as error:
        raise ContractFailure("child_start_failed") from error
    try:
        stdout, stderr = child.communicate(timeout=timeout)
    except subprocess.TimeoutExpired as error:
        try:
            os.killpg(child.pid, signal.SIGKILL)
        except OSError:
            child.kill()
        child.communicate()
        raise ContractFailure("child_timeout") from error
    if len(stdout) + len(stderr) > 1024 * 1024:
        raise ContractFailure("child_output_limit")
    return child.returncode, stdout, stderr


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--baseline", required=True)
    parser.add_argument("--compiler", required=True)
    parser.add_argument("--work-dir", required=True)
    parser.add_argument("--sanitize", action="store_true")
    args = parser.parse_args()
    try:
        baseline = confined_build_path(args.baseline)
        work_dir = confined_build_path(args.work_dir)
        compiler = Path(args.compiler)
        if compiler != Path("/usr/bin/cc") or not compiler.is_file() or not os.access(compiler, os.X_OK):
            raise ContractFailure("compiler_refused")
        if baseline.name != "direct_load_contract" or baseline.is_symlink() or not os.access(baseline, os.X_OK):
            raise ContractFailure("baseline_refused")
        check_headless_cache(baseline.parent)
        if work_dir.is_symlink() or not work_dir.is_dir():
            raise ContractFailure("work_dir_refused")

        status, stdout, stderr = run([str(baseline)])
        if status != 0 or b"direct-load contract passed" not in stdout:
            raise ContractFailure("baseline_contract_failed")

        source_path = ROOT / "src/sh2.c"
        source = source_path.read_text(encoding="utf-8")
        start = source.index("static int sh2_is_direct_control")
        end = source.index("/* Control forms the direct-load profiles refuse outright", start)
        function = source[start:end]
        if function.count(MUTATION_FROM) != 1:
            raise ContractFailure("mutation_anchor")
        mutated = source[:start] + function.replace(MUTATION_FROM, MUTATION_TO, 1) + source[end:]

        with tempfile.TemporaryDirectory(prefix="illegal-slot-mutation-", dir=work_dir) as temporary:
            scratch = Path(temporary)
            mutant_source = scratch / "sh2-mutant.c"
            executable = scratch / "direct-load-mutant"
            mutant_source.write_text(mutated, encoding="utf-8")
            flags = COMPILE_FLAGS.copy()
            if args.sanitize:
                flags += ["-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                          "-fno-omit-frame-pointer"]
            command = [str(compiler), *flags, "-I", str(ROOT / "include"),
                       "-I", str(ROOT / "src"),
                       str(ROOT / "tests/direct_load_contract.c"), str(ROOT / "src/core.c"),
                       str(ROOT / "src/onchip.c"),
                       str(ROOT / "src/scsp.c"), str(ROOT / "src/scu.c"),
                       str(ROOT / "src/smpc.c"), str(ROOT / "src/cd.c"),
                       str(ROOT / "src/vdp2.c"),
                       str(mutant_source),
                       str(ROOT / "src/sh2_decode.c"),
                       "-o", str(executable)]
            status, _, _ = run(command)
            if status != 0:
                raise ContractFailure("mutant_compile_failed")
            status, mutant_stdout, mutant_stderr = run([str(executable)])
            diagnostic = mutant_stdout + mutant_stderr
            if status != 1 or b"check failed: expect_direct_fault(branch_in_slot," not in diagnostic:
                raise ContractFailure("mutated_rule_not_detected")
        print("direct_load_contract: PASS baseline and illegal-slot mutation control")
        return 0
    except (ContractFailure, OSError, UnicodeError, ValueError) as error:
        code = str(error) if isinstance(error, ContractFailure) else type(error).__name__
        print("illegal_slot_mutation_contract: " + code, file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
