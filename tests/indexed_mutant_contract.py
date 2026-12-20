#!/usr/bin/env python3
"""Prove the profile-8 indexed/priority/clipping rules are each falsifiable.

tests/sprite_profile_contract.c links the public library and the private
src/vdp2.h seam, so a mutant cannot be compiled by passing a patched .c on the
command line without also rebuilding the library sources. This harness copies
the contract, the six library sources, their private headers and include/ into
a scratch tree under the confined build path (never compiling the real src/*.c
in place), applies exactly one literal replacement per mutant row, recompiles
the copied contract together with the copied sources under -Werror, runs the
contract, and requires the owning TAP case to fail. The unpatched copy must
pass first. A mutant that fails to compile, or a child that times out, is a
ladder failure, never a pass.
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

CONTRACT = "tests/sprite_profile_contract.c"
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
        "cmdmod_mode_admission",
        "src/core.c",
        "(c[2] & UINT16_C(0xFF7F)) != 0",
        "(c[2] & UINT16_C(0xFF77)) != 0",
        1,
        "indexed_cmdmod_fault",
    ),
    (
        "cmdcolr_mask",
        "src/core.c",
        "(c[3] & UINT16_C(0xF80F)) != 0",
        "(c[3] & UINT16_C(0xF80E)) != 0",
        1,
        "indexed_cmdcolr_fault",
    ),
    (
        "nibble_order",
        "src/core.c",
        "(m->vdp1_pixel & 1U) ? (packed & 0x0fU) : (packed >> 4U)",
        "(m->vdp1_pixel & 1U) ? (packed >> 4U) : (packed & 0x0fU)",
        1,
        "indexed_literal_pixel",
    ),
    (
        "sprite_code0_opacity",
        "src/core.c",
        "(sprite & UINT16_C(0x000F)) != 0U",
        "(sprite & UINT16_C(0x000F)) == 0U",
        1,
        "indexed_transparency",
    ),
    (
        "end_code_literal",
        "src/core.c",
        "if (ecd == 0U && code == 0x0fU)",
        "if (ecd == 0U && code == 0x0eU)",
        1,
        "indexed_end_code",
    ),
    (
        "end_code_second",
        "src/core.c",
        "if (++m->vdp1_end_codes == 2)",
        "if (++m->vdp1_end_codes == 1)",
        1,
        "indexed_end_code",
    ),
    (
        "ecd_extraction",
        "src/core.c",
        "((uint32_t)m->vdp1_command[2] >> 7U) & 1U",
        "((uint32_t)m->vdp1_command[2] >> 6U) & 1U",
        1,
        "indexed_ecd",
    ),
    (
        "spd_admission",
        "src/core.c",
        "(c[2] & UINT16_C(0xFF7F)) != 0",
        "(c[2] & UINT16_C(0xFFBF)) != 0",
        1,
        "indexed_spd_fault",
    ),
    (
        "cram_index_stride",
        "src/core.c",
        "((sprite >> 4U) & UINT16_C(0x007F)) * 16U +",
        "((sprite >> 4U) & UINT16_C(0x007F)) * 15U +",
        1,
        "indexed_literal_pixel",
    ),
    (
        "priority_zero",
        "src/vdp2.c",
        "const int sprite_visible = sprite_opaque != 0 && sprite_field != 0U;",
        "const int sprite_visible = sprite_opaque != 0;",
        1,
        "priority_helper_truth_table",
    ),
    (
        "priority_tie",
        "src/vdp2.c",
        "return sprite_field >= nbg0_field;",
        "return sprite_field > nbg0_field;",
        1,
        "priority_helper_truth_table",
    ),
    (
        "prina_admission",
        "src/core.c",
        "0x0f8U) > UINT16_C(7)",
        "0x0f8U) > UINT16_C(0x0010)",
        3,
        "indexed_priority_reserved_prina_fault",
    ),
    (
        "prina_latch",
        "src/core.c",
        "m->graphics_prina = vdp2_register_word(m, 0x0f8U) & UINT16_C(7);",
        "m->graphics_prina = vdp2_register_word(m, 0x0f8U) & UINT16_C(0);",
        1,
        "indexed_priority_literals",
    ),
    (
        "clip_x_bound",
        "src/core.c",
        "if (x < 0 || x > 511 || y < 0 || y > 255) return 0;",
        "if (x < 0 || x > 512 || y < 0 || y > 255) return 0;",
        1,
        "indexed_clip_oversurface",
    ),
    (
        "tile_marker_not_set",
        "src/vdp2.c",
        "if (marked) rgb |= UINT16_C(0x8000);",
        "if (!marked) rgb |= UINT16_C(0x8000);",
        1,
        "tile_marker_leak",
    ),
    (
        "tile_marker_mask_removed",
        "src/core.c",
        "(word & UINT16_C(0x8000)) == 0U",
        "(word & UINT16_C(0x8000)) != 0U",
        1,
        "indexed_priority_literals",
    ),
    # Profile-12 breadth decode. Each anchor is the exact source expression the
    # case pins; the owning case must be the one that reports "not ok".
    (
        "breadth_dot_mask",
        "src/core.c",
        "word & UINT16_C(0x00FF)",
        "word & UINT16_C(0x000F)",
        1,
        "breadth_transparency",
    ),
    (
        "breadth_offset_shift",
        "src/core.c",
        "((uint32_t)m->graphics_sprite_offset << 8U)",
        "((uint32_t)m->graphics_sprite_offset)",
        1,
        "breadth_offset",
    ),
    (
        "breadth_index_mask",
        "src/core.c",
        "UINT32_C(0x7FF)]",
        "UINT32_C(0x3FF)]",
        1,
        "breadth_cram_alias",
    ),
    (
        "breadth_bank_bits",
        "src/core.c",
        "(m->vdp1_command[3] & UINT16_C(0x1F00))",
        "(m->vdp1_command[3] & UINT16_C(0x0F00))",
        1,
        "breadth_literal_pixel",
    ),
    (
        "breadth_source_span",
        "src/core.c",
        "pixels*2U",
        "pixels/2U",
        1,
        "breadth_stride",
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
        with tempfile.TemporaryDirectory(prefix="indexed-compile-control-", dir=work_dir) as temporary:
            scratch = Path(temporary)
            make_copy_tree(scratch)
            apply_mutant(scratch, "compile_control", control_relative, control_old, control_new,
                         control_occurrences)
            executable = scratch / "sprite_profile_contract_control"
            try:
                compile_contract(compiler, flags, scratch, executable, "compile_control")
            except ContractFailure as error:
                if not str(error).endswith(":compile_failed"):
                    raise
            else:
                raise ContractFailure("compile_control:compiled")
        print("indexed_mutant_contract: PASS compile-failure control")

        with tempfile.TemporaryDirectory(prefix="indexed-baseline-", dir=work_dir) as temporary:
            scratch = Path(temporary)
            make_copy_tree(scratch)
            executable = scratch / "sprite_profile_contract_baseline"
            compile_contract(compiler, flags, scratch, executable, "baseline")
            status, stdout, stderr = run([str(executable)], timeout=RUN_TIMEOUT)
            if status != 0 or b"sprite_profile_contract: PASS" not in stdout:
                raise ContractFailure("baseline_contract_failed")

        for name, relative, old, new, occurrences, owning in MUTANTS:
            with tempfile.TemporaryDirectory(prefix="indexed-mutant-", dir=work_dir) as temporary:
                scratch = Path(temporary)
                make_copy_tree(scratch)
                apply_mutant(scratch, name, relative, old, new, occurrences)
                executable = scratch / "sprite_profile_contract_mutant"
                compile_contract(compiler, flags, scratch, executable, name)
                status, stdout, stderr = run([str(executable)], timeout=RUN_TIMEOUT)
                if status == 0:
                    raise ContractFailure(name + ":mutant_survived")
                if not owning_case_failed(stdout, stderr, owning):
                    raise ContractFailure(name + ":wrong_assertion")

        if len(MUTANTS) != 21:
            raise ContractFailure("mutant_count")
        print("indexed_mutant_contract: PASS baseline, 21 mutants and compile-failure control")
        return 0
    except (ContractFailure, OSError, UnicodeError, ValueError) as error:
        code = str(error) if isinstance(error, ContractFailure) else type(error).__name__
        print("indexed_mutant_contract: " + code, file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
