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
# One row per named profile-9 rule (38-GATE.md rows 1-17). Each row changes
# exactly one literal with an exact occurrence count, and the owning TAP case
# must fail. Gate rows 18-19 (8bpp, call/return) are out of profile 9 and are not
# mutated; row 19's refusal is falsified by jp_admission.
MUTANTS = (
    # Row 6/19: profiles 9/10/11 admit only 0/1/4/5; admitting JP=6 (jump call)
    # unconditionally lets a refused record follow its zero CMDLINK target and
    # fault CALL_NESTED instead of refusing the record at admission.
    (
        "jp_admission",
        "src/core.c",
        "!(jp==0U||jp==1U||jp==4U||jp==5U||breadth_jp)",
        "!(jp==0U||jp==1U||jp==4U||jp==5U||breadth_jp||jp==6U)",
        1,
        "jp_call_rejected",
    ),
    # Row 7: jump next advances +0x20 and ignores CMDLINK.
    (
        "jump_next_step",
        "src/core.c",
        "next=w->command_address+32U;",
        "next=w->command_address+16U;",
        1,
        "jump_next_ignores_link",
    ),
    # Row 12: CMDLINK is a VRAM address divided by 8.
    (
        "cmdlink_divisor",
        "src/core.c",
        "(uint32_t)c[1]*8U",
        "(uint32_t)c[1]*4U",
        1,
        "jump_assign",
    ),
    # Row 12: the command table is 0x20-aligned; a stricter 0x3F mask wrongly
    # rejects the valid 32-aligned 0x05c00020 target.
    (
        "alignment_mask",
        "src/core.c",
        "(target&UINT32_C(0x1F))!=0U",
        "(target&UINT32_C(0x3F))!=0U",
        1,
        "invalid_link_strict_alignment",
    ),
    # Rows 13/14: a sequential advance from 0x7FFE0 lands at 0x80000 and faults;
    # a smaller bound wrongly faults the valid 0x7FFE0 record.
    (
        "sequential_overflow_bound",
        "src/core.c",
        "(next-UINT32_C(0x05C00000))>UINT32_C(0x7FFE0)",
        "(next-UINT32_C(0x05C00000))>UINT32_C(0x7FFC0)",
        1,
        "sequential_overflow",
    ),
    # Rows 9/10: skip-next and skip-assign never draw; letting JP=5 draw breaks
    # skip-assign. The call/return values join the same short-circuit.
    (
        "skip_modes_draw",
        "src/core.c",
        "if (jp==2U||jp==3U||jp==4U||jp==5U||jp==6U||jp==7U)",
        "if (jp==2U||jp==3U||jp==4U||jp==6U||jp==7U)",
        1,
        "skip_assign",
    ),
    # Rows 6/13: END exactness requires a zero payload at every word, not only
    # CMDLINK at i=1.
    (
        "end_payload_exactness",
        "src/core.c",
        "if (c[i]) goto command_fault;",
        "if (c[i] && i==1) goto command_fault;",
        1,
        "end_payload_after_link_rejected",
    ),
    # Row 15: the 4096-word fetched-word cap is the sole enforced list bound.
    (
        "fetch_word_cap",
        "include/virtuasaturn/core.h",
        "VS_GRAPHICS_COMMAND_WORDS_PER_LIST UINT64_C(4096)",
        "VS_GRAPHICS_COMMAND_WORDS_PER_LIST UINT64_C(8192)",
        1,
        "list_exhausted",
    ),
    # Row 1: SPTYPE 0 reads PR1-PR0 from bits 15-14, not 14-13.
    (
        "sptype0_pr_bits",
        "src/core.c",
        "((uint32_t)sprite >> 14U) & UINT32_C(0x3)",
        "((uint32_t)sprite >> 13U) & UINT32_C(0x3)",
        1,
        "priority_type0_narrow_bits",
    ),
    # Row 2: SPTYPE 1 reads PR2-PR0 from bits 15-13, not 15-14.
    (
        "sptype1_pr_bits",
        "src/core.c",
        "((uint32_t)sprite >> 13U) & UINT32_C(0x7)",
        "((uint32_t)sprite >> 14U) & UINT32_C(0x7)",
        1,
        "priority_type1_same_word_differs",
    ),
    # Row 5: PR2-PR0 select registers 0-7 at 0x0f0 + (pr>>1)*2.
    (
        "pr_index_register",
        "src/core.c",
        "0x0f0U + (size_t)(pr >> 1U) * 2U",
        "(pr >> 2U)",
        1,
        "priority_prisd_high",
    ),
    # Rows 4/5: an odd PR index reads the high 3-bit field (shift 8).
    (
        "pr_field_shift",
        "src/core.c",
        "(pr & 1U) ? 8U : 0U",
        "(pr & 1U) ? 0U : 8U",
        1,
        "priority_prisc_high",
    ),
    # Row 3: only SPTYPE 0 and 1 are admitted; admitting types 2-7 breaks the
    # refusal at the FBCR=3 trigger.
    (
        "sptype_admission",
        "src/core.c",
        "spctl <= UINT16_C(0x0001)",
        "spctl <= UINT16_C(0x0007)",
        1,
        "sptype_fault",
    ),
    # Row 16: the larger priority wins; a strict > loses the sprite tie.
    (
        "priority_larger_wins",
        "src/vdp2.c",
        "return sprite_field >= nbg0_field;",
        "return sprite_field > nbg0_field;",
        1,
        "priority_tie_sprite",
    ),
    # Row 16: sprite priority 0 is transparent even when the sprite is opaque.
    (
        "sprite_priority_zero",
        "src/vdp2.c",
        "sprite_opaque != 0 && sprite_field != 0U",
        "sprite_opaque != 0",
        1,
        "priority_zero_tie_transparent",
    ),
    # Row 16: NBG0 priority 0 is transparent; dropping the field test publishes
    # the tile.
    (
        "nbg0_priority_zero",
        "src/core.c",
        "else if (nbg0_raw_opaque && nbg0_priority != 0U) {",
        "else if (nbg0_raw_opaque) {",
        1,
        "priority_zero_tie_transparent",
    ),
    # Row 17: CMDCOLR carries no priority; the profile-9 mask still refuses CC
    # bits 12-11 and low bits 3-0.
    (
        "cmdcolr_mask",
        "src/core.c",
        "(c[3] & UINT16_C(0x180F)) != 0",
        "(c[3] & UINT16_C(0x100F)) != 0",
        1,
        "cmdcolr_reserved_refused",
    ),
    # Profile 12 breadth rows. The admission gate must require colour mode 4
    # exactly: admitting mode 0 lets the inherited 4bpp decode through.
    (
        "breadth_mode_admission",
        "src/core.c",
        "((c[2] >> 3U) & 7U) != 4U",
        "((c[2] >> 3U) & 7U) != 0U",
        1,
        "breadth_admission",
    ),
    # Profile 12 refuses CMDCOLR bits 7-0; a 0x000F mask lets bits 7-4 through
    # and the dot no longer supplies the whole composed low byte.
    (
        "breadth_cmdcolr_low_byte",
        "src/core.c",
        "(c[3] & UINT16_C(0x00FF)) != 0",
        "(c[3] & UINT16_C(0x000F)) != 0",
        1,
        "breadth_admission",
    ),
    # A call pushes the call-site + 0x20H resume; + 0x10H is a misaligned
    # resume that fails the 0x20 boundary check and faults GRAPHICS_LINK_TARGET
    # at the call instead of resuming.
    (
        "breadth_call_resume",
        "src/core.c",
        "const uint32_t resume=w->command_address+32U;",
        "const uint32_t resume=w->command_address+16U;",
        1,
        "call_return_tracer",
    ),
    # A return pops the pushed resume; advancing +0x20H skips the resume record.
    (
        "breadth_return_target",
        "src/core.c",
        "next=m->vdp1_return_address;",
        "next=m->vdp1_return_address+32U;",
        1,
        "call_return_tracer",
    ),
    # A return ignores CMDLINK; routing JP 3 through the link-validation branch
    # faults the misaligned link the return must ignore.
    (
        "breadth_return_link",
        "src/core.c",
        "if (jp==1U||jp==5U||jp==2U||jp==6U) {",
        "if (jp==1U||jp==5U||jp==2U||jp==6U||jp==3U) {",
        1,
        "return_ignores_link",
    ),
    # The slot is tested before it is written; dropping the test overwrites the
    # held resume on a nested call instead of faulting CALL_NESTED.
    (
        "breadth_nested_slot",
        "src/core.c",
        "if (m->vdp1_return_valid) {",
        "if (0) {",
        1,
        "call_nested",
    ),
    # An empty-slot return must fault RETURN_EMPTY; dropping the test pops a
    # stale target instead.
    (
        "breadth_empty_return",
        "src/core.c",
        "if (!m->vdp1_return_valid) {",
        "if (0) {",
        1,
        "return_empty",
    ),
)

# Provably equivalent mutants are excluded from the kill count, never silently
# counted as passes. Both are upper bounds subsumed by an earlier check.
EQUIVALENT_MUTANTS = (
    (
        "jump_assign_target_bound",
        "src/core.c",
        "target>UINT32_C(0x7FFE0)",
        "Subsumed by the 0x20 alignment check for a 16-bit CMDLINK: the largest "
        "aligned representable target is 0x7FFE0, so any target above it is also "
        "misaligned. A changed bound cannot be isolated by a 16-bit CMDLINK value.",
    ),
    (
        "fetch_site_bound",
        "src/core.c",
        "offset > UINT32_C(0x7FFE0)",
        "The fetch-site guard is reached only after decode-time validation, so "
        "the jump-assign and sequential-advance checks always admit a target "
        "below 0x7FFE0 first. A changed fetch-site bound is unreachable.",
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

        if len(MUTANTS) != 24 or len(EQUIVALENT_MUTANTS) != 2:
            raise ContractFailure("mutant_count")
        print("command_mutant_contract: PASS baseline, 24 mutants and compile-failure control")
        print("command_mutant_contract: 2 equivalent mutants excluded: " +
              ", ".join(name for name, _, _, _ in EQUIVALENT_MUTANTS))
        return 0
    except (ContractFailure, OSError, UnicodeError, ValueError) as error:
        code = str(error) if isinstance(error, ContractFailure) else type(error).__name__
        print("command_mutant_contract: " + code, file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
