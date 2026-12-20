#!/usr/bin/env python3
"""Prove the profile-7 tile rules are each falsifiable by a one-line source mutant.

tests/tile_plane_contract.c links the public library and the private src/vdp2.h
seam, so a mutant cannot be compiled by passing a patched .c on the command
line without also rebuilding the library sources. This harness copies the
contract, the six library sources, their private headers and include/ into a
scratch tree under the confined build path (never compiling the real src/*.c in
place), applies exactly one literal replacement per mutant row, recompiles the
copied contract together with the copied sources under -Werror, runs the
contract, and requires the owning TAP case to fail. The unpatched copy must
pass first. A mutant that fails to compile is a ladder failure, never a pass.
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

CONTRACT = "tests/tile_plane_contract.c"
COPY_SOURCES = (
    "src/core.c",
    "src/onchip.c",
    "src/scsp.c",
    "src/scu.c",
    "src/smpc.c",
    "src/cd.c",
    "src/vdp2.c",
    "src/sh2.c",
    "src/sh2_decode.c",
)
COPY_HEADERS = (
    "src/onchip.h",
    "src/scsp.h",
    "src/scu.h",
    "src/smpc.h",
    "src/cd.h",
    "src/sh2.h",
    "src/sh2_decode.h",
    "src/vdp2.h",
    "src/retail.h",
)

# (name, file, old literal, new literal, expected occurrences, owning TAP case)
MUTANTS = (
    (
        "nibble_order",
        "src/vdp2.c",
        "(3U - (x & 3U)) * 4U",
        "(x & 3U) * 4U",
        1,
        "cell_decode",
    ),
    (
        "pnt_palette_supplement",
        "src/vdp2.c",
        "(((uint32_t)pncn0 >> 5U) & 0x07U) << 4U",
        "(((uint32_t)pncn0 >> 4U) & 0x07U) << 4U",
        1,
        "pnt_decode",
    ),
    (
        "pnt_hflip_field",
        "src/vdp2.c",
        "((uint32_t)pnt >> 10U) & 1U;",
        "((uint32_t)pnt >> 10U) & 0U;",
        1,
        "pnt_decode",
    ),
    (
        "pnt_character_supplement",
        "src/vdp2.c",
        "(((uint32_t)pncn0 & 0x1fU) << 10U)",
        "(((uint32_t)pncn0 & 0x0fU) << 10U)",
        1,
        "pnt_decode",
    ),
    (
        "palette_index_stride",
        "src/vdp2.c",
        "(palette & 0x7fU) * 16U + (dot & 0x0fU)",
        "(palette & 0x7fU) * 17U + (dot & 0x0fU)",
        1,
        "palette_index",
    ),
    (
        "dot0_transparency",
        "src/vdp2.c",
        "if ((bgon & enable_mask) != 0U && dot != 0U)",
        "if ((bgon & enable_mask) != 0U)",
        1,
        "literal_pixel",
    ),
    (
        "scroll_wrap_scx",
        "src/vdp2.c",
        "const uint32_t px = ((uint32_t)scx + x) & 511U;",
        "const uint32_t px = ((uint32_t)scx + x) & 0xffffU;",
        1,
        "render_scroll",
    ),
    (
        "scroll_wrap_scy",
        "src/vdp2.c",
        "const uint32_t py = ((uint32_t)scy + y) & 511U;",
        "const uint32_t py = ((uint32_t)scy + y) & 0xffffU;",
        1,
        "render_scroll",
    ),
    (
        "per_cell_hflip",
        "src/vdp2.c",
        "if (hflip != 0U) dx = 7U - dx;",
        "if (hflip == 0U) dx = 7U - dx;",
        1,
        "render_flip",
    ),
    (
        "per_cell_vflip",
        "src/vdp2.c",
        "if (vflip != 0U) dy = 7U - dy;",
        "if (vflip == 0U) dy = 7U - dy;",
        1,
        "render_flip",
    ),
    (
        "chctla_tile_latch",
        "src/core.c",
        "vdp2_register_word(m, 0x028U) == 0x0000U);",
        "vdp2_register_word(m, 0x028U) == 0x0002U);",
        1,
        "literal_pixel",
    ),
    (
        "tuple_plsz_admission",
        "src/core.c",
        "        {0x03aU, UINT16_C(0x0000)}, /* PLSZ: 1x1 page */\n",
        "",
        1,
        "tuple_refusals",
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
        with tempfile.TemporaryDirectory(prefix="tile-compile-control-", dir=work_dir) as temporary:
            scratch = Path(temporary)
            make_copy_tree(scratch)
            apply_mutant(scratch, "compile_control", control_relative, control_old, control_new,
                         control_occurrences)
            executable = scratch / "tile_plane_contract_control"
            try:
                compile_contract(compiler, flags, scratch, executable, "compile_control")
            except ContractFailure as error:
                if not str(error).endswith(":compile_failed"):
                    raise
            else:
                raise ContractFailure("compile_control:compiled")
        print("tile_mutant_contract: PASS compile-failure control")

        with tempfile.TemporaryDirectory(prefix="tile-baseline-", dir=work_dir) as temporary:
            scratch = Path(temporary)
            make_copy_tree(scratch)
            executable = scratch / "tile_plane_contract_baseline"
            compile_contract(compiler, flags, scratch, executable, "baseline")
            status, stdout, stderr = run([str(executable)], timeout=RUN_TIMEOUT)
            if status != 0 or b"tile_plane_contract: PASS" not in stdout:
                raise ContractFailure("baseline_contract_failed")

        for name, relative, old, new, occurrences, owning in MUTANTS:
            with tempfile.TemporaryDirectory(prefix="tile-mutant-", dir=work_dir) as temporary:
                scratch = Path(temporary)
                make_copy_tree(scratch)
                apply_mutant(scratch, name, relative, old, new, occurrences)
                executable = scratch / "tile_plane_contract_mutant"
                compile_contract(compiler, flags, scratch, executable, name)
                status, stdout, stderr = run([str(executable)], timeout=RUN_TIMEOUT)
                if status == 0:
                    raise ContractFailure(name + ":mutant_survived")
                if not owning_case_failed(stdout, stderr, owning):
                    raise ContractFailure(name + ":wrong_assertion")

        print(f"tile_mutant_contract: PASS baseline, {len(MUTANTS)} mutants and compile-failure control")
        return 0
    except (ContractFailure, OSError, UnicodeError, ValueError) as error:
        code = str(error) if isinstance(error, ContractFailure) else type(error).__name__
        print("tile_mutant_contract: " + code, file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
