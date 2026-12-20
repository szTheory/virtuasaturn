#!/usr/bin/env python3
"""Prove the twelve profile-6 interrupt anchors are each falsifiable.

The white-box contract tests/scu_raster_contract.c textual-includes the seven
production translation units, so the illegal-slot precedent of passing a
mutant .c on the command line does not apply. This harness copies the contract,
the seven sources, their private headers and include/ into a scratch tree under
the confined build path (never compiling the real src/*.c in place), applies
exactly one literal replacement per mutant row, recompiles the copied contract
under -Werror, and requires the owning CHECK assertion to fail. The unpatched
copy must pass, which also demonstrates the simultaneous-source rule in
scu_accounting_ist_case (HBlank accepted while Timer 0 remains pending).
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

CONTRACT = "tests/scu_raster_contract.c"
COPY_SOURCES = (
    "src/core.c",
    "src/onchip.c",
    "src/vdp2.c",
    "src/scu.c",
    "src/smpc.c",
    "src/cd.c",
    "src/sh2.c",
    "src/sh2_decode.c",
    "src/scsp.c",
)
COPY_HEADERS = (
    "src/onchip.h",
    "src/vdp2.h",
    "src/scu.h",
    "src/smpc.h",
    "src/cd.h",
    "src/sh2.h",
    "src/sh2_decode.h",
    "src/scsp.h",
    "src/retail.h",
)

# (name, file, old literal, new literal, expected occurrences, owning CHECK text)
MUTANTS = (
    (
        "wrong_vector",
        "src/scu.c",
        "    {0U, 0U, 15U, UINT32_C(0x40)},",
        "    {0U, 0U, 15U, UINT32_C(0x41)},",
        1,
        "cpu->pc == UINT32_C(0x06005000)",
    ),
    (
        "inverted_mask",
        "src/scu.c",
        "(s->ims & (UINT32_C(1) << src->mask_bit)) == 0U",
        "(s->ims & (UINT32_C(1) << src->mask_bit)) != 0U",
        1,
        "cpu->pc == UINT32_C(0x06005000)",
    ),
    (
        "accept_in_slot",
        "src/core.c",
        " || cpu->interrupt_inhibit_next != 0U",
        "",
        1,
        "cpu->pc == SCU_INH + UINT32_C(2)",
    ),
    (
        "missing_inhibit",
        "src/sh2.c",
        "    cpu->interrupt_inhibit_next = sh2_is_interrupt_inhibit_form(insn.form) ?\n"
        "                                  UINT32_C(1) : UINT32_C(0);",
        "    cpu->interrupt_inhibit_next = sh2_is_interrupt_inhibit_form(insn.form) ?\n"
        "                                  UINT32_C(0) : UINT32_C(0);",
        1,
        "cpu->interrupt_inhibit_next == UINT32_C(1)",
    ),
    (
        "t0c_off_by_one",
        "src/scu.c",
        "if (s->timer0_counter == s->t0c)",
        "if (s->timer0_counter == s->t0c + UINT32_C(1))",
        1,
        "first == table[row].first_tick",
    ),
    (
        "no_wake",
        "src/scu.c",
        "if (pending || later) return src->level;",
        "if (pending || later == 2) return src->level;",
        1,
        "vs_scu_wakeable_level(&s, UINT32_C(0)) == mask0_expected[i]",
    ),
    (
        "no_ist_clear",
        "src/scu.c",
        "s->ist &= ~(UINT32_C(1) << scu_sources[source_index].ist_bit);",
        "s->ist |= UINT32_C(0);",
        1,
        "(instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_HBLANK_IN)) == 0U",
    ),
    (
        "wrong_hblank_count",
        "src/scu.c",
        "if (in_line == g.hblank_tick)",
        "if (in_line == g.hblank_tick || in_line == g.hblank_tick + UINT32_C(1))",
        1,
        "instance->scu.raised[VS_SCU_SOURCE_HBLANK_IN] == UINT64_C(263)",
    ),
    (
        "clear_all_ist_bits",
        "src/scu.c",
        "s->ist &= ~(UINT32_C(1) << scu_sources[source_index].ist_bit);",
        "s->ist = 0U;",
        1,
        "(instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_VBLANK_IN)) != 0U",
    ),
    (
        "masked_event_dropped",
        "src/scu.c",
        "s->ist &= (s->ims | UINT32_C(0xffff0000)) |\n"
        "                  (UINT32_C(1) << VS_SCU_SMPC_BIT);",
        "s->ist = 0U;",
        1,
        "(instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_VBLANK_IN)) != 0U",
    ),
    (
        "same_tick_order_reversed",
        "src/scu.c",
        "    for (uint32_t i = 0; i < 6U; ++i) {\n"
        "        const scu_source *src = &scu_sources[i];\n"
        "        if ((s->ist & (UINT32_C(1) << src->ist_bit)) != 0U && /* pending */",
        "    for (uint32_t i = 5U; i < 6U; --i) {\n"
        "        const scu_source *src = &scu_sources[i];\n"
        "        if ((s->ist & (UINT32_C(1) << src->ist_bit)) != 0U && /* pending */",
        1,
        "instance->cpus[0].pc == scu_level_vector_handlers[VS_SCU_SOURCE_VBLANK_IN]",
    ),
    (
        "clear_only_on_mask_change",
        "src/core.c",
        "        vs_scu_accept(&instance->scu, source_index);\n",
        "",
        1,
        "(instance->scu.ist & (UINT32_C(1) << VS_SCU_SOURCE_VBLANK_IN)) == 0U",
    ),
)

# A replacement that cannot compile proves a compile failure is never a pass.
COMPILE_CONTROL = ("src/scu.c", "if (pending || later) return src->level;",
                   "if (pending || later) return (", 1)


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
    """Copy the contract, its textual includes and their headers into scratch."""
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
    # The contract textual-includes core.c, which now calls the SMPC seam, so
    # the copied engine is a second translation unit beside the contract.
    command = [str(compiler), *flags, "-I", str(scratch / "include"),
               str(scratch / CONTRACT), str(scratch / "src" / "smpc.c"),
               str(scratch / "src" / "cd.c"),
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


def contract_diagnostic(stdout: bytes, stderr: bytes) -> str:
    text = (stdout + stderr).decode("utf-8", "replace")
    for line in text.splitlines():
        if line.startswith("scu_raster_contract:"):
            return line[:200]
    return ""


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

        # Compile-failure control: a replacement that cannot compile must be rejected as a
        # ladder failure on every invocation, so a broken mutant can never count as a pass.
        control_relative, control_old, control_new, control_occurrences = COMPILE_CONTROL
        with tempfile.TemporaryDirectory(prefix="profile6-compile-control-", dir=work_dir) as temporary:
            scratch = Path(temporary)
            make_copy_tree(scratch)
            apply_mutant(scratch, "compile_control", control_relative, control_old, control_new,
                         control_occurrences)
            executable = scratch / "scu_raster_contract_control"
            try:
                compile_contract(compiler, flags, scratch, executable, "compile_control")
            except ContractFailure as error:
                if not str(error).endswith(":compile_failed"):
                    raise
            else:
                raise ContractFailure("compile_control:compiled")
        print("profile6_mutant_contract: PASS compile-failure control")

        with tempfile.TemporaryDirectory(prefix="profile6-baseline-", dir=work_dir) as temporary:
            scratch = Path(temporary)
            make_copy_tree(scratch)
            executable = scratch / "scu_raster_contract_baseline"
            compile_contract(compiler, flags, scratch, executable, "baseline")
            status, stdout, stderr = run([str(executable)], timeout=RUN_TIMEOUT)
            if status != 0 or b"scu_raster_contract: ok" not in stdout:
                raise ContractFailure("baseline_contract_failed")

        for name, relative, old, new, occurrences, owning in MUTANTS:
            with tempfile.TemporaryDirectory(prefix="profile6-mutant-", dir=work_dir) as temporary:
                scratch = Path(temporary)
                make_copy_tree(scratch)
                apply_mutant(scratch, name, relative, old, new, occurrences)
                executable = scratch / "scu_raster_contract_mutant"
                compile_contract(compiler, flags, scratch, executable, name)
                status, stdout, stderr = run([str(executable)], timeout=RUN_TIMEOUT)
                diagnostic = contract_diagnostic(stdout, stderr)
                if status == 0:
                    raise ContractFailure(name + ":mutant_survived")
                if owning not in diagnostic:
                    raise ContractFailure(name + ":wrong_assertion:" + diagnostic)

        print("profile6_mutant_contract: PASS baseline and 12 mutants")
        return 0
    except (ContractFailure, OSError, UnicodeError, ValueError) as error:
        code = str(error) if isinstance(error, ContractFailure) else type(error).__name__
        print("profile6_mutant_contract: " + code, file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
