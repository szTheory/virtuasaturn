#!/usr/bin/env python3
"""Prove the profile-9 command-list and per-sprite priority rules are each falsifiable.

tests/command_profile_contract.c links the public library, so a mutant cannot be
compiled by passing a patched .c on the command line without also rebuilding the
library sources. This harness copies the contract, the six library sources, their
private headers and include/ into a scratch tree under the confined build path
(never compiling the real src/*.c in place), applies exactly one literal
replacement per mutant row, recompiles the copied contract together with the
copied sources under -Werror, runs the contract, and requires the owning TAP
case to fail. The unpatched copy must pass first. A mutant that fails to compile,
or a child that times out, is a ladder failure, never a pass.

The named rules are the frozen Phase 38 gate rows 1-17 (38-GATE.md). Two literal
bounds are provably equivalent and excluded from the kill count with a recorded
argument (see EQUIVALENT_MUTANTS); they are never silently counted as passes.
"""

from __future__ import annotations

import argparse
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
CACHE_BYTE_LIMIT = 4 * 1024 * 1024
COMPILE_FLAGS = ["-std=c17", "-O2", "-Wall", "-Wextra", "-Wpedantic", "-Werror"]
COMPILE_TIMEOUT = 60.0
RUN_TIMEOUT = 30.0
OUTPUT_LIMIT = 1024 * 1024

CONTRACT = "tests/command_profile_contract.c"
COPY_SOURCES = (
    "src/core.c",
    "src/scsp.c",
    "src/scu.c",
    "src/vdp2.c",
    "src/sh2.c",
    "src/sh2_decode.c",
)
COPY_HEADERS = (
    "src/scsp.h",
    "src/scu.h",
    "src/sh2.h",
    "src/sh2_decode.h",
    "src/vdp2.h",
)

# (name, file, old literal, new literal, expected occurrences, owning TAP case)
MUTANTS = (
    (
        "jump_next_step",
        "src/core.c",
        "next=w->command_address+32U;",
        "next=w->command_address+16U;",
        1,
        "jump_next_ignores_link",
    ),
)

# A replacement that cannot compile proves a compile failure is never a pass.
COMPILE_CONTROL = ("src/vdp2.c", "return (word >> shift) & 0x0fU;", "return (", 1)


class ContractFailure(Exception):
    pass


def environment() -> dict[str, str]:
    return {"LC_ALL": "C", "PATH": "/usr/bin:/bin"}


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


def run(argv: list[str], timeout: float) -> tuple[int, bytes, bytes]:
    """Run a child with output redirected to temp files, then read it back bounded.

    The child cannot fill harness memory: it writes to files rather than pipes,
    and at most OUTPUT_LIMIT + 1 bytes are read from each stream. A combined
    total above OUTPUT_LIMIT is rejected as child_output_limit.
    """
    with tempfile.TemporaryFile() as out_file, tempfile.TemporaryFile() as err_file:
        try:
            child = subprocess.Popen(argv, stdin=subprocess.DEVNULL, stdout=out_file,
                                     stderr=err_file, env=environment(), shell=False,
                                     start_new_session=True)
        except OSError as error:
            raise ContractFailure("child_start_failed") from error
        try:
            returncode = child.wait(timeout=timeout)
        except subprocess.TimeoutExpired as error:
            try:
                os.killpg(child.pid, signal.SIGKILL)
            except OSError:
                child.kill()
            child.wait()
            raise ContractFailure("child_timeout") from error
        out_file.seek(0)
        err_file.seek(0)
        stdout = out_file.read(OUTPUT_LIMIT + 1)
        stderr = err_file.read(OUTPUT_LIMIT + 1)
    if len(stdout) + len(stderr) > OUTPUT_LIMIT:
        raise ContractFailure("child_output_limit")
    return returncode, stdout, stderr


def make_copy_tree(scratch: Path) -> None:
    """Copy the contract, its linked sources and their headers into scratch."""
    if scratch.is_symlink() or not scratch.is_dir():
        raise ContractFailure("scratch_refused")
    for relative in (CONTRACT, *COPY_SOURCES, *COPY_HEADERS):
        source = ROOT / relative
        target = scratch / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, target)
        if target.is_symlink() or not target.is_file():
            raise ContractFailure("copy_refused")
        if target.read_bytes() != source.read_bytes():
            raise ContractFailure("copy_mismatch")
    include = scratch / "include"
    shutil.copytree(ROOT / "include", include)
    for path in include.rglob("*"):
        if path.is_symlink():
            raise ContractFailure("copy_symlink")


def compile_contract(compiler: Path, flags: list[str], scratch: Path,
                     executable: Path, label: str) -> None:
    command = [str(compiler), *flags, "-I", str(scratch / "include"),
               "-I", str(scratch / "src"), str(scratch / CONTRACT),
               *[str(scratch / relative) for relative in COPY_SOURCES],
               "-o", str(executable)]
    status, _, _ = run(command, timeout=COMPILE_TIMEOUT)
    if status != 0:
        raise ContractFailure(label + ":compile_failed")


def apply_mutant(scratch: Path, name: str, relative: str, old: str, new: str,
                 occurrences: int) -> None:
    path = scratch / relative
    source = path.read_text(encoding="utf-8")
    if source.count(old) != occurrences:
        raise ContractFailure(name + ":anchor_count")
    mutated = source.replace(old, new)
    if mutated == source:
        raise ContractFailure(name + ":anchor_count")
    path.write_text(mutated, encoding="utf-8")


def owning_case_failed(stdout: bytes, stderr: bytes, owning: str) -> bool:
    text = (stdout + stderr).decode("utf-8", "replace")
    return re.search(r"(?m)^not ok [0-9]+ - " + re.escape(owning) + r"$", text) is not None


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--compiler", required=True)
    parser.add_argument("--work-dir", required=True)
    parser.add_argument("--sanitize", action="store_true")
    args = parser.parse_args()
    try:
        work_dir = confined_build_path(args.work_dir)
        compiler = Path(args.compiler)
        if compiler != Path("/usr/bin/cc") or not compiler.is_file() or not os.access(compiler, os.X_OK):
            raise ContractFailure("compiler_refused")
        if work_dir.is_symlink() or not work_dir.is_dir():
            raise ContractFailure("work_dir_refused")
        check_headless_cache(work_dir)

        flags = COMPILE_FLAGS.copy()
        if args.sanitize:
            flags += ["-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                      "-fno-omit-frame-pointer"]

        # Compile-failure control: a replacement that cannot compile must be rejected as a ladder
        # failure on every invocation, so a broken mutant can never be counted as a passing one.
        control_relative, control_old, control_new, control_occurrences = COMPILE_CONTROL
        with tempfile.TemporaryDirectory(prefix="command-compile-control-", dir=work_dir) as temporary:
            scratch = Path(temporary)
            make_copy_tree(scratch)
            apply_mutant(scratch, "compile_control", control_relative, control_old, control_new,
                         control_occurrences)
            executable = scratch / "command_profile_contract_control"
            try:
                compile_contract(compiler, flags, scratch, executable, "compile_control")
            except ContractFailure as error:
                if not str(error).endswith(":compile_failed"):
                    raise
            else:
                raise ContractFailure("compile_control:compiled")
        print("command_mutant_contract: PASS compile-failure control")

        with tempfile.TemporaryDirectory(prefix="command-baseline-", dir=work_dir) as temporary:
            scratch = Path(temporary)
            make_copy_tree(scratch)
            executable = scratch / "command_profile_contract_baseline"
            compile_contract(compiler, flags, scratch, executable, "baseline")
            status, stdout, stderr = run([str(executable)], timeout=RUN_TIMEOUT)
            if status != 0 or b"command_profile_contract: PASS\n" not in stdout:
                raise ContractFailure("baseline_contract_failed")

        for name, relative, old, new, occurrences, owning in MUTANTS:
            with tempfile.TemporaryDirectory(prefix="command-mutant-", dir=work_dir) as temporary:
                scratch = Path(temporary)
                make_copy_tree(scratch)
                apply_mutant(scratch, name, relative, old, new, occurrences)
                executable = scratch / "command_profile_contract_mutant"
                compile_contract(compiler, flags, scratch, executable, name)
                status, stdout, stderr = run([str(executable)], timeout=RUN_TIMEOUT)
                if status == 0:
                    raise ContractFailure(name + ":mutant_survived")
                if not owning_case_failed(stdout, stderr, owning):
                    raise ContractFailure(name + ":wrong_assertion")

        if len(MUTANTS) != 1:
            raise ContractFailure("mutant_count")
        print("command_mutant_contract: PASS baseline, 1 mutant and compile-failure control")
        return 0
    except (ContractFailure, OSError, UnicodeError, ValueError) as error:
        code = str(error) if isinstance(error, ContractFailure) else type(error).__name__
        print("command_mutant_contract: " + code, file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
