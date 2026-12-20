#!/usr/bin/env python3
"""Prove each named NBG1 dual-plane rule is falsifiable.

tests/sprite_profile_contract.c links the public library, so a mutant cannot be
compiled by passing a patched .c on the command line without also rebuilding the
library sources. This harness copies the contract, the six library sources, their
private headers and include/ into a scratch tree under the confined build path
(never compiling the real src/*.c in place), applies exactly one literal
replacement per mutant row, recompiles the copied contract together with the
copied sources under -Werror, runs the contract, and requires the owning TAP
case to fail. The unpatched copy must pass first. A mutant that fails to compile,
or a child that times out, is a ladder failure, never a pass.

The twelve named rules are the dual-plane proof rows: the map unit, the NBG1 PNT
base, the independent scroll source and its y word, the two PRINA field shifts,
the N1ON enable latch, the NBG0/NBG1 and Sprite/NBG0 tie order, the scoped PRINA
exception, and the two typed refusals. Every row changes behavior on the owning
case's actual execution path.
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
#
# One row per named NBG1 rule. Each row changes exactly one literal with an exact
# occurrence count, and the owning TAP case must fail. Rows 3 and 4 share the
# scroll-source anchor; each runs in a fresh scratch tree, so the shared text is
# never mutated twice in one copy. A mutant that fails to compile or times out is
# a ladder failure.
MUTANTS = (
    # The map unit is 0x2000. Doubling it moves every NBG1 PNT address, so the
    # map-base case reads the wrong cell and x=2 loses the map-3 magenta.
    (
        "nbg1_map_unit",
        "src/core.c",
        "return (map + offset) * UINT32_C(0x2000);",
        "return (map + offset) * UINT32_C(0x4000);",
        1,
        "nbg1_map_base",
    ),
    # The NBG1 pre-render reads its own PNT base. Forcing it to zero makes the
    # plane read map 0, so the dual-plane literal's x=2 cyan disappears. The
    # multiplication keeps the static helper referenced: a bare 0U would leave
    # nbg1_pnt_base unused and fail -Werror instead of the owning case.
    (
        "nbg1_pnt_base_zero",
        "src/core.c",
        "nbg1_pnt_base(m),",
        "(nbg1_pnt_base(m) * 0U),",
        1,
        "nbg1_dual_plane_literal",
    ),
    # The pre-render reads SCXIN1/SCYIN1 (0x080/0x084). Reading the NBG0 pair
    # instead makes SCXIN1=8 inert, so the scroll case sees no shift.
    (
        "nbg1_scroll_source",
        "src/core.c",
        "vdp2_register_word(m, 0x080U), vdp2_register_word(m, 0x084U),",
        "vdp2_register_word(m, 0x070U), vdp2_register_word(m, 0x074U),",
        1,
        "nbg1_independent_scroll",
    ),
    # The y word must be SCYIN1 (0x084), not a second copy of SCXIN1. With
    # SCXIN1=8 the y scroll would also read 8 and miss the plane's row 0.
    (
        "nbg1_scroll_y_from_x",
        "src/core.c",
        "vdp2_register_word(m, 0x080U), vdp2_register_word(m, 0x084U),",
        "vdp2_register_word(m, 0x080U), vdp2_register_word(m, 0x080U),",
        1,
        "nbg1_independent_scroll",
    ),
    # The NBG1 priority field is PRINA bits 10-8. Shifting by 0 reads the NBG0
    # field instead, so PRINA 0x0100 yields priority 0 and the plane vanishes.
    (
        "nbg1_prina_nbg1_field",
        "src/core.c",
        "(vdp2_register_word(m, 0x0f8U) >> 8U) & UINT16_C(7)",
        "(vdp2_register_word(m, 0x0f8U) >> 0U) & UINT16_C(7)",
        1,
        "nbg1_priority_literals",
    ),
    # The NBG0 priority is PRINA bits 2-0. Masking 0x0700 instead makes every
    # PRINA 0x0101 frame's NBG0 priority 0, so the equal-priority tie flips.
    (
        "nbg1_prina_nbg0_field",
        "src/core.c",
        "m->graphics_prina = vdp2_register_word(m, 0x0f8U) & UINT16_C(7);",
        "m->graphics_prina = vdp2_register_word(m, 0x0f8U) & UINT16_C(0x0700);",
        1,
        "nbg1_priority_literals",
    ),
    # The NBG1 enable is BGON bit 1 (N1ON). Latching bit 0 instead enables the
    # plane on the N1ON=0 tile tuple, whose out-of-range MPABN1 then faults.
    (
        "nbg1_enable_latch",
        "src/core.c",
        "(vdp2_register_word(m, 0x020U) & UINT16_C(0x0002)) != 0U",
        "(vdp2_register_word(m, 0x020U) & UINT16_C(0x0001)) != 0U",
        1,
        "nbg1_n1on_off_no_fault",
    ),
    # Equal priorities put NBG0 above NBG1. A strict comparison hands the tie to
    # NBG1, so the PRINA 0x0101 overlap at x=1 shows cyan instead of green.
    (
        "nbg1_tie_nbg0",
        "src/vdp2.c",
        "nbg0_pr >= nbg1_pr",
        "nbg0_pr > nbg1_pr",
        1,
        "nbg1_priority_literals",
    ),
    # Equal priorities put the sprite above NBG0. A strict comparison drops the
    # sprite below the plane at the three-way tie, so x=0 loses the sprite colour.
    (
        "nbg1_tie_sprite",
        "src/vdp2.c",
        "sprite_pr >= nbg0_pr",
        "sprite_pr > nbg0_pr",
        1,
        "nbg1_priority_literals",
    ),
    # The admitted PRINA exception covers only the two 3-bit fields (0x0707).
    # Widening it to 0x0007 admits the reserved bits, so 0x0707 composes instead
    # of being refused at the trigger.
    (
        "nbg1_prina_exception_scope",
        "src/core.c",
        "& (uint16_t)~UINT16_C(0x0707)) == 0U",
        "& (uint16_t)~UINT16_C(0x0007)) == 0U",
        1,
        "nbg1_prina_admission",
    ),
    # An unsupported NBG1 mode is a typed refusal. Disabling the check lets the
    # trigger fall through to a configuration fault, so the mode case sees the
    # wrong kind.
    (
        "nbg1_mode_refusal",
        "src/core.c",
        "        if ((bg & UINT16_C(0x0200)) != 0U || (chctla & UINT16_C(0x3f00)) != 0U)\n"
        "            return VS_GUEST_FAULT_GRAPHICS_NBG1_MODE;",
        "        if (0)\n"
        "            return VS_GUEST_FAULT_GRAPHICS_NBG1_MODE;",
        1,
        "nbg1_mode_refusals",
    ),
    # A display conflict is a distinct typed refusal. Disabling the check lets
    # the trigger fall through to a configuration fault, so the conflict case
    # sees the wrong kind.
    (
        "nbg1_conflict_refusal",
        "src/core.c",
        "        if ((chctla & UINT16_C(0x0030)) == UINT16_C(0x0030))\n"
        "            return VS_GUEST_FAULT_GRAPHICS_NBG1_CONFLICT;",
        "        if (0)\n"
        "            return VS_GUEST_FAULT_GRAPHICS_NBG1_CONFLICT;",
        1,
        "nbg1_conflict_refusal",
    ),
)

# A replacement that cannot compile proves a compile failure is never a pass.
# One shared control suffices because every mutant is compiled by the same
# compile_contract path: the control proves that path rejects a broken patch.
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
        with tempfile.TemporaryDirectory(prefix="nbg1-compile-control-", dir=work_dir) as temporary:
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
        print("nbg1_mutant_contract: PASS compile-failure control")

        with tempfile.TemporaryDirectory(prefix="nbg1-baseline-", dir=work_dir) as temporary:
            scratch = Path(temporary)
            make_copy_tree(scratch)
            executable = scratch / "sprite_profile_contract_baseline"
            compile_contract(compiler, flags, scratch, executable, "baseline")
            status, stdout, stderr = run([str(executable)], timeout=RUN_TIMEOUT)
            if status != 0 or b"sprite_profile_contract: PASS\n" not in stdout:
                raise ContractFailure("baseline_contract_failed")

        for name, relative, old, new, occurrences, owning in MUTANTS:
            with tempfile.TemporaryDirectory(prefix="nbg1-mutant-", dir=work_dir) as temporary:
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

        if len(MUTANTS) != 12:
            raise ContractFailure("mutant_count")
        print("nbg1_mutant_contract: PASS baseline, 12 mutants and compile-failure control")
        return 0
    except (ContractFailure, OSError, UnicodeError, ValueError) as error:
        code = str(error) if isinstance(error, ContractFailure) else type(error).__name__
        print("nbg1_mutant_contract: " + code, file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
