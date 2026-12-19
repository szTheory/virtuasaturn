#!/usr/bin/env python3
"""Build original SH-2 guest kernels with the pinned local compiler and verify them.

Modes (exactly one): --verify, --host-only, --regenerate, --self-test, and the
first-failure record mode.
Exit status: 0 pass, 1 real failure, 2 usage error, 77 incomplete (a missing,
wrong-version, relocated or digest-changed compiler or tool; never a pass).
Only --regenerate and the record mode write committed files (tests/kernels expected
vectors and provenance; the single record file). Everything else is written under
build/ only.

First-failing-run record (Phase 20 D-13). One JSON file in the phase directory,
.planning/phases/20-cpu-seam-and-oracles/20-FIRST-FAILING-RUNS.json, holds per kernel the
stop reason, the typed fault tuple, the runner process exit status, the image SHA-256 and the
source SHA-256, plus the commit and the profile 6 = profile 4 classification equality. The
record mode writes it once by exclusive creation and never overwrites it. The verify mode with
--runner compares rebuilt digests to it and, while the record's outcome_pinned flag is true,
fresh runner outcomes too. Verification and regeneration pin the canonical record body,
normalizing only outcome_pinned to false. The first plan of Phase 21 that makes any form executable on
profile 6 must set outcome_pinned to false in the same commit, editing only that one key of
the record and leaving the record body unchanged; after that the digests are still compared
and the outcomes are not.

Runner rule: --runner must resolve exactly to build/headless/kernel_runner or
build/headless-sanitize/kernel_runner under the project root (the headless-built trees), be a
regular executable file and sit beside a CMakeCache.txt that does not enable the native
targets. The only other admitted path is a scratch executable under build/ and only inside the
internal controls of the hermetic self-test (SELF-TEST ONLY; never a command-line option).
The script starts only the toolchain by absolute path, host binaries it built, itself as a
child in the self-test, and in the two runner modes that one executable; never git.
"""

from __future__ import annotations

import argparse
import concurrent.futures
import contextlib
import hashlib
import io
import json
import os
from pathlib import Path
import re
import selectors
import shutil
import stat
import struct
import subprocess
import sys
import tempfile
import time
import unittest

sys.dont_write_bytecode = True

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
from scripts.build_sh2_tracer import TOOL_ADMISSION_POLICY
from scripts.sh2_admission import EXPECTED_VERSION, kill_process_group, validate_tool_version

SCRIPT_PATH = Path(__file__).resolve()
KERNEL_DIR = ROOT / "tests/kernels"
LINKER = ROOT / "tests/fixtures/sh2-tracer/workram-h.ld"
DEFAULT_GCC_ROOT = ROOT / "build/research-sh2-gcc/work/gcc"
DEFAULT_HOST_CC = Path("/usr/bin/cc")
DEFAULT_AS_WRAPPER_TARGET = ROOT / "build/research-sh2-gcc/tools/sh-elf-as"
BINUTILS_ROOT = ROOT / "build/research-sh2-toolchain/work/sh-elf"
DEFAULT_PROVENANCE = KERNEL_DIR / "provenance.json"
DEFAULT_VECTORS = KERNEL_DIR / "expected-vectors.json"
PROFILE6_PROOF_SOURCE = ROOT / "tests/fixtures/profile6-exception/program.s"
PROFILE6_PROOF_EXPECTED = ROOT / "tests/fixtures/profile6-exception/expected.json"

KERNELS = ("arith_logic", "shifts_rotates", "multiply_divide", "narrow_memory",
           "compare_test", "call_chain", "dense_switch")
CURRENT_KERNELS = ("noncontrol_results",)
ALL_KERNELS = KERNELS + CURRENT_KERNELS
# Host-only program that must halt under the expectation flags (never built for the target).
UB_PROBE = "tests/kernels/probe/ub_probe.c"
RESULT_WORDS = 17
IMAGE_BASE = 0x06004000
# Final `objcopy -O binary` size including the libgcc members linked in, measured at
# the tracer build and held; a larger image stops the task for a report and the bound
# is never raised.
IMAGE_MAX_BYTES = 4096
# Mnemonics the core executes today (plan 20-04); data pseudo-ops are listed because
# objdump shows literal pools that way.
EXECUTED_MNEMONICS = frozenset({
    "mov", "mov.b", "mov.w", "mov.l", "add", "cmp/eq", "cmp/ge", "tst", "bt", "bf",
    "bra", "bsr", "jsr", "rts", "nop", "sleep", ".word", ".long", ".short", ".byte",
})
GCC_VERSION_LINE = "xgcc (GCC) 16.2.0"
GCC_ARCHIVE_SHA256 = "e6738e29597f733270731aa90600f37ffdc045079dfc27ec7e8192cc81085c3e"
GCC_KEY_FINGERPRINT = "7F74F97C103468EE5D750B583AB00996FC26A641"
LIBGCC_LICENSE = (
    "libgcc.a is GPLv3 plus the GCC Runtime Library Exception; no image carrying it is "
    "committed until a license review is recorded."
)
TOOL_BYTE_LIMIT = 64 * 1024 * 1024
OUTPUT_BYTE_LIMIT = 1024 * 1024
BUILD_TIMEOUT_SECONDS = 120.0
RUN_TIMEOUT_SECONDS = 30.0
CHILD_ENV = {"LC_ALL": "C", "PATH": "/usr/bin:/bin"}
SANITIZER_OPTION_VARIABLES = ("ASAN_OPTIONS", "UBSAN_OPTIONS", "LSAN_OPTIONS")
# The registered oracle CTest limit is 10 seconds. Leave three seconds for
# child-session kill/reap plus Python cleanup before CTest can terminate it.
ORACLE_CHILD_WALL_SECONDS = 7.0
CHILD_WALL_DEADLINE: float | None = None


def check_kernel_result_set(names: list[str]) -> None:
    """Require one successful result for each declared kernel."""
    observed = list(names)
    duplicates = sorted({name for name in observed if observed.count(name) > 1})
    if duplicates:
        raise ValueError("kernel_result_set_duplicate:" + ",".join(duplicates))
    unexpected = sorted(set(observed) - set(ALL_KERNELS))
    if unexpected:
        raise ValueError("kernel_result_set_unexpected:" + ",".join(unexpected))
    missing = [name for name in ALL_KERNELS if name not in observed]
    if missing:
        raise ValueError("kernel_result_set_missing:" + ",".join(missing))


def validate_trace_form_ids(ids: object) -> list[int]:
    """Validate unique numeric decoder form IDs from a trace receipt."""
    if not isinstance(ids, list) or len(ids) > 142 or not all(_is_int(form_id) for form_id in ids):
        raise ValueError("kernel_trace_malformed")
    if any(form_id < 1 or form_id > 142 for form_id in ids):
        raise ValueError("kernel_trace_form_id")
    if len(ids) != len(set(ids)):
        duplicates = sorted({form_id for form_id in ids if ids.count(form_id) > 1})
        raise ValueError("kernel_trace_duplicate_form_id:" + ",".join(str(form_id) for form_id in duplicates))
    if ids != sorted(ids):
        raise ValueError("kernel_trace_order")
    return list(ids)


def canonical_form_names() -> list[str]:
    """Read the canonical enum order from the decoder macro, excluding INVALID."""
    try:
        header = (ROOT / "src/sh2_decode.h").read_text(encoding="ascii")
    except (OSError, UnicodeError) as error:
        raise Failure("kernel_semantic_domain_unreadable") from error
    match = re.search(r"(?ms)^#define VS_SH2_FORM_LIST\(X\) \\\n(.*?)(?=^#define VS_SH2_FORM_ENUM_ITEM)", header)
    if match is None:
        raise Failure("kernel_semantic_domain_unreadable")
    names = re.findall(r"X\(([A-Z0-9_]+)\)", match.group(1))
    if len(names) != 143 or names[0] != "INVALID" or len(set(names)) != len(names):
        raise Failure("kernel_semantic_domain_changed")
    return names[1:]


def build_oracle_coverage(form_names: list[str], manual_forms: set[str],
                          traced_by_form: dict[str, list[str]]) -> dict[str, object]:
    """Combine independent manual vectors with forms observed in actual guest dispatches."""
    if len(form_names) != len(set(form_names)) or any(not isinstance(name, str) for name in form_names):
        raise ValueError("kernel_semantic_domain_malformed")
    known = set(form_names)
    if not manual_forms <= known or set(traced_by_form) - known:
        raise ValueError("kernel_semantic_inventory_unexpected")
    forms = []
    missing = []
    for form in form_names:
        kernels = traced_by_form.get(form, [])
        if not isinstance(kernels, list) or len(kernels) != len(set(kernels)) or \
                not set(kernels) <= set(ALL_KERNELS):
            raise ValueError("kernel_semantic_trace_set:" + form)
        ordered_kernels = [kernel for kernel in ALL_KERNELS if kernel in kernels]
        manual_vector = form in manual_forms
        if not manual_vector:
            missing.append(form)
        forms.append({"form": form, "manual_vector": manual_vector, "traced_kernels": ordered_kernels})
    return {"schema_version": 1, "forms": forms,
            "forms_without_semantic_check": sorted(missing)}


def validate_semantic_inventory(value: object, expected_forms: list[str]) -> set[str]:
    """Validate the companion's exact 142-form and manual-vector receipt."""
    if not isinstance(value, dict) or set(value) != {"all_forms", "manual_vector_forms"}:
        raise ValueError("kernel_semantic_inventory_malformed")
    all_forms = value["all_forms"]
    manual = value["manual_vector_forms"]
    if not isinstance(all_forms, list) or not all(isinstance(name, str) for name in all_forms) or \
            len(all_forms) != len(set(all_forms)) or all_forms != expected_forms:
        raise ValueError("kernel_semantic_domain_mismatch")
    if not isinstance(manual, list) or not all(isinstance(name, str) for name in manual) or \
            len(manual) != len(set(manual)):
        raise ValueError("kernel_semantic_manual_malformed")
    manual_set = set(manual)
    unexpected = sorted(manual_set - set(expected_forms))
    missing = sorted(set(expected_forms) - manual_set)
    if unexpected:
        raise ValueError("kernel_semantic_manual_unexpected:" + ",".join(unexpected))
    if missing:
        raise ValueError("kernel_semantic_manual_missing:" + ",".join(missing))
    return manual_set


class KernelResultSetTests(unittest.TestCase):
    def test_complete_kernel_set_is_accepted(self) -> None:
        self.assertIsNone(check_kernel_result_set(list(ALL_KERNELS)))

    def test_withheld_kernel_is_named(self) -> None:
        missing = ALL_KERNELS[-1]
        with self.assertRaisesRegex(ValueError, "kernel_result_set_missing:" + missing):
            check_kernel_result_set(list(ALL_KERNELS[:-1]))

    def test_duplicate_kernel_is_rejected(self) -> None:
        with self.assertRaisesRegex(ValueError, "kernel_result_set_duplicate:"):
            check_kernel_result_set(list(ALL_KERNELS) + [ALL_KERNELS[0]])

    def test_unexpected_kernel_is_rejected(self) -> None:
        with self.assertRaisesRegex(ValueError, "kernel_result_set_unexpected:"):
            check_kernel_result_set(list(ALL_KERNELS) + ["surprise"])

    def test_duplicate_trace_form_ids_are_rejected(self) -> None:
        with self.assertRaisesRegex(ValueError, "kernel_trace_duplicate_form_id:"):
            validate_trace_form_ids([1, 1])

    def test_malformed_trace_form_ids_are_rejected(self) -> None:
        for value in (None, [True], [0], [143], "1"):
            with self.subTest(value=value), self.assertRaises(ValueError):
                validate_trace_form_ids(value)

    def test_missing_manual_semantics_are_named(self) -> None:
        report = build_oracle_coverage(["ADD_RM_RN", "ADD_IMM_RN"], {"ADD_RM_RN"},
                                       {"ADD_IMM_RN": ["arith_logic"]})
        self.assertEqual(report["forms_without_semantic_check"], ["ADD_IMM_RN"])

    def test_manual_inventory_names_missing_form(self) -> None:
        with self.assertRaisesRegex(ValueError, "kernel_semantic_manual_missing:ADD_IMM_RN"):
            validate_semantic_inventory({"all_forms": ["ADD_RM_RN", "ADD_IMM_RN"],
                                         "manual_vector_forms": ["ADD_RM_RN"]},
                                        ["ADD_RM_RN", "ADD_IMM_RN"])

# First-failing-run record (D-13): one file in the phase directory, a ROOT-relative constant.
FIRST_FAILURE_RECORD_RELATIVE = ".planning/milestones/v1.4-phases/20-cpu-seam-and-oracles/20-FIRST-FAILING-RUNS.json"
FIRST_FAILURE_RECORD = ROOT / FIRST_FAILURE_RECORD_RELATIVE
CLASSIFICATION_BASELINE = ROOT / "tests/fixtures/cpu-baseline/classification.json"
RECORD_SCHEMA_VERSION = 1
RECORD_BYTE_LIMIT = 65536
RUNNER_LINE_LIMIT = 65536
CACHE_BYTE_LIMIT = 4 * 1024 * 1024
RUNNER_DEADLINE_SECONDS = 30.0
RECORD_PROFILE = 6
BASELINE_PROFILE = "4"
CLASSIFICATION_KEYS = frozenset(("profile_6_whitebox_sha256", "profile_4_baseline_sha256", "statement"))
CLASSIFICATION_STATEMENT = (
    "the profile 6 white-box classification digest equals the recorded profile 4 digest"
)
# Runner trees admitted in production (relative to the project root).
RUNNER_PATHS = ("build/headless/kernel_runner", "build/headless-sanitize/kernel_runner")
PROFILE6_PUBLIC_RUNNER_PATHS = (
    "build/headless/virtuasaturn-sh2-run",
    "build/headless-sanitize/virtuasaturn-sh2-run",
)
REJECTED_TREE_MARKERS = ("build/native/", "build/sanitize/")
HEADLESS_CACHE_OFF = ("VS_ENABLE_APPKIT:BOOL=OFF", "VS_ENABLE_NATIVE_TESTS:BOOL=OFF")
RUNNER_KEYS = ("profile", "load_status", "stop_reason", "fault_kind", "fault_pc", "fault_opcode",
               "fault_address", "fault_pc_valid", "fault_opcode_valid", "fault_address_valid",
               "ticks", "instructions", "results")
FAULT_FIELDS = ("kind", "pc", "opcode", "address", "pc_valid", "opcode_valid", "address_valid")
OUTCOME_FIELDS = ("stop_reason", "fault", "load_status", "ticks", "instructions", "runner_exit_status")
ENTRY_KEYS = frozenset(("name",) + OUTCOME_FIELDS + ("image_sha256", "source_sha256"))
RECORD_KEYS = frozenset(("schema_version", "commit", "classification", "outcome_pinned", "kernels"))
FIRST_FAILURE_RECORD_BODY_SHA256 = "387d5415a476d589910232ab7503e82f5d2b9ad07f0b67fbad22cea1dcf1dfbb"
HEX40 = re.compile(r"[0-9a-f]{40}")
HEX64 = re.compile(r"[0-9a-f]{64}")

# Admitted compiler-tree files (relative to --gcc-root) and binutils tools.
GCC_FILES = {"xgcc": "xgcc", "cc1": "cc1", "libgcc.a": "libgcc.a"}
BINUTILS_FILES = {
    "as-new": ("assembler", "gas/as-new"),
    "ld-new": ("linker", "ld/ld-new"),
    "objcopy": ("objcopy", "binutils/objcopy"),
    "objdump": ("objdump", "binutils/objdump"),
}
COMPILE_FLAGS = ["-m2", "-mb", "-O2", "-ffreestanding", "-fno-builtin", "-fno-pic",
                 "-fno-asynchronous-unwind-tables", "-fno-ident"]
LINK_FLAGS = ["-nostdlib", "--no-warn-rwx-segments", "--no-undefined"]
HOST_FLAGS = ["-std=c17", "-O2", "-Wall", "-Wextra", "-Wpedantic", "-Werror",
              "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-DVS_KERNEL_HOST"]
MAX_WORKERS = 4
IMAGE_LINKER_MAX_BYTES = 65536
EXPECTED_SECTIONS = frozenset({".text", ".rodata"})
PROFILE6_PROOF_TICK_LIMIT = 200000
PROFILE6_PROOF_RESULT_ADDRESS = 0x06020000
PROFILE6_PROOF_RESULT_WORDS = 17
PROFILE6_PROOF_RESULT_BYTES = PROFILE6_PROOF_RESULT_WORDS * 4
PROFILE6_PROOF_CHILD_SECONDS = 7.0
PROFILE6_PROOF_WORD_ORDER = (
    "trap_handler", "trap_saved_pc", "trap_saved_sr", "trap_return",
    "general_handler", "general_saved_pc", "general_saved_sr", "general_return",
    "slot_handler", "slot_saved_pc", "slot_saved_sr", "slot_return",
    "final_marker", "reserved_13", "reserved_14", "reserved_15", "reserved_16",
)
PROFILE6_PROOF_SYMBOLS = (
    "_start", "_trap_site", "_trap_return", "_general_fault", "_general_resume",
    "_slot_branch", "_slot_bad_slot", "_slot_fallthrough", "_slot_target", "_after_sleep",
    "__vector_base", "_trap_handler", "_general_illegal_handler", "_slot_illegal_handler",
)
PROFILE6_PROOF_SOURCE_REFERENCE_KEYS = frozenset((
    "general_illegal_word", "general_and_slot_vectors", "exception_frames", "trap_instruction",
    "hardware_manual_url", "software_manual_url", "project_model",
))
PROFILE6_INTERRUPT_SOURCE = ROOT / "tests/fixtures/profile6-interrupt/program.s"
PROFILE6_INTERRUPT_EXPECTED = ROOT / "tests/fixtures/profile6-interrupt/expected.json"
PROFILE6_INTERRUPT_RESULT_ADDRESS = 0x06020000
PROFILE6_INTERRUPT_RESULT_WORDS = 17
PROFILE6_INTERRUPT_RESULT_BYTES = PROFILE6_INTERRUPT_RESULT_WORDS * 4
PROFILE6_INTERRUPT_ADVANCE_BUDGET = 4096
PROFILE6_INTERRUPT_CHILD_SECONDS = 7.0
PROFILE6_CONTRACT_PATHS = (
    "build/headless/profile6_interrupt_contract",
    "build/headless-sanitize/profile6_interrupt_contract",
)
PROFILE6_INTERRUPT_WORD_ORDER = (
    "hblank_count", "vblank_out_count", "timer0_count", "completion_marker", "done_word",
    "timer_marker", "hblank_marker", "error_marker", "reserved_8", "reserved_9",
    "reserved_10", "reserved_11", "reserved_12", "reserved_13", "reserved_14",
    "reserved_15", "reserved_16",
)
PROFILE6_INTERRUPT_REQUIRED_SYMBOLS = frozenset((
    "_start", "__vector_base", "_vblank_in_handler", "_vblank_out_handler",
    "_hblank_handler", "_timer0_handler",
))
PROFILE6_INTERRUPT_VECTORS = (
    (0x40, "_vblank_in_handler"),
    (0x41, "_vblank_out_handler"),
    (0x42, "_hblank_handler"),
    (0x43, "_timer0_handler"),
)
PROFILE6_INTERRUPT_REQUIRED_KEYS = frozenset((
    "schema_version", "guest_source", "guest_source_sha256", "source_references",
    "layout", "word_order", "words",
))
PROFILE6_INTERRUPT_OPTIONAL_KEYS = frozenset(("final_cpu", "work", "contract", "runner"))
ORIGINAL_TILE_GAME_SOURCE = ROOT / "tests/fixtures/original-tile-game/program.s"
ORIGINAL_TILE_GAME_MANIFEST = ROOT / "tests/fixtures/original-tile-game/manifest.json"
ORIGINAL_TILE_GAME_EXPECTED = ROOT / "tests/fixtures/original-tile-game/expected.json"
ORIGINAL_TILE_GAME_CONTRACT_PATHS = (
    "build/headless/original_tile_game_contract",
    "build/headless-sanitize/original_tile_game_contract",
)
ORIGINAL_TILE_GAME_CHILD_SECONDS = 10.0
ORIGINAL_TILE_GAME_TILE_TUPLE = {
    "tvmd": "0x8000", "ramctl": "0x0000", "cyca0l": "0x04ef", "cyca0u": "0xffff",
    "cycb0l": "0xffff", "cycb0u": "0xffff", "bgon": "0x0001", "chctla": "0x0000",
    "pncn0": "0x8000", "plsz": "0x0000", "mpofn": "0x0000", "mpabn0": "0x0000",
    "mpcdn0": "0x0000", "craofa": "0x0000", "prina": "0x0001",
    "zmxin0": "0x0001", "zmxdn0": "0x0000", "zmyin0": "0x0001", "zmydn0": "0x0000",
    "prisa": "0x0002", "spctl": "0x0020", "ccctl": "0x0000",
}
ORIGINAL_TILE_GAME_VDP2_CONFIGURATION = dict(
    ORIGINAL_TILE_GAME_TILE_TUPLE, scxin0="0x0000", scyin0="0x0000")
# The manifest recipe the builder actually runs. The assembler, linker and
# objcopy argv are derived from this constant, so a descriptive-only manifest
# cannot drift from those three build steps without the control failing. The
# inspection objdump invocations are fixed in the builder and validated by
# name only.
ORIGINAL_TILE_GAME_RECIPE = {
    "assembler": [
        "xgcc", "-B<build>/tools/", "-m2", "-mb", "-c",
        "tests/fixtures/original-tile-game/program.s", "-o", "program.o",
    ],
    "linker": [
        "ld-new", "-T", "tests/fixtures/sh2-tracer/workram-h.ld", "-nostdlib",
        "--no-warn-rwx-segments", "--no-undefined", "-o", "program.elf", "program.o",
    ],
    "raw_image": ["objcopy", "-O", "binary", "program.elf", "program.bin"],
    "inspection": ["objdump -f", "objdump -h", "objdump -t"],
    "offline_reproducibility": (
        "The builder assembles and links twice in separate output subdirectories and "
        "requires identical ELF and raw-image digests."),
}
# Filled from the public-API observation run in plan 30-01 Task 2; the builder
# and the Python runner pin the same values.
ORIGINAL_TILE_GAME_MEASUREMENTS = {
    "readiness_tick": 475136,
    "scroll_tick": 475136,
    "final_tick": 615318,
}
ORIGINAL_TILE_GAME_NEGATIVE_CONTROLS = (
    "reject_changed_source",
    "reject_changed_linker",
    "reject_changed_product_identity",
    "reject_changed_expected_layout",
    "reject_changed_observed_measurements",
    "reject_changed_recipe",
    "reject_malformed_tool_identity",
)
ORIGINAL_INDEXED_GAME_SOURCE = ROOT / "tests/fixtures/original-indexed-game/program.s"
ORIGINAL_INDEXED_GAME_MANIFEST = ROOT / "tests/fixtures/original-indexed-game/manifest.json"
ORIGINAL_INDEXED_GAME_EXPECTED = ROOT / "tests/fixtures/original-indexed-game/expected.json"
ORIGINAL_INDEXED_GAME_CONTRACT_PATHS = (
    "build/headless/original_indexed_game_contract",
    "build/headless-sanitize/original_indexed_game_contract",
)
ORIGINAL_INDEXED_GAME_CHILD_SECONDS = 10.0
ORIGINAL_INDEXED_GAME_TUPLE = {
    "tvmd": "0x8000", "ramctl": "0x0000", "cyca0l": "0x04ef", "cyca0u": "0xffff",
    "cycb0l": "0xffff", "cycb0u": "0xffff", "bgon": "0x0001", "chctla": "0x0000",
    "pncn0": "0x8000", "plsz": "0x0000", "mpofn": "0x0000", "mpabn0": "0x0000",
    "mpcdn0": "0x0000", "craofa": "0x0000", "prina": "0x0001",
    "scxin0": "0x0080", "scyin0": "0x0000",
    "zmxin0": "0x0001", "zmxdn0": "0x0000", "zmyin0": "0x0001", "zmydn0": "0x0000",
    "prisa": "0x0002", "spctl": "0x0000", "ccctl": "0x0000",
}
ORIGINAL_INDEXED_GAME_VDP2_CONFIGURATION = dict(ORIGINAL_INDEXED_GAME_TUPLE)
ORIGINAL_INDEXED_GAME_CRAM = {
    "1": "0x0000", "2": "0x001f", "3": "0x03e0", "17": "0x7c00",
}
ORIGINAL_INDEXED_GAME_TILE = {
    "character": "0x0100", "word0": "0x1203", "pnt_cell": 16,
    "pnt_word": "0x0100", "scxin0": 128,
}
ORIGINAL_INDEXED_GAME_SPRITE = {
    "cmdmod": "0x0000", "cmdcolr": "0x0010", "cmdsrca": "0x0100",
    "cmdsize": "0x0101", "source_words": ["0x1011", "0x0000"],
    "codes": [1, 0, 1, 1], "priority": 2,
}
# The two literal frames are published at these PRINA values, in order.
ORIGINAL_INDEXED_GAME_FRAME_PRINAS = (1, 3)
ORIGINAL_INDEXED_GAME_FRAME_LITERALS = (
    {"prina": 1, "frame_id": 1,
     "row0": ["0x7c00", "0x001f", "0x7c00", "0x7c00"]},
    {"prina": 3, "frame_id": 2,
     "row0": ["0x0000", "0x001f", "0x7c00", "0x03e0"]},
)
ORIGINAL_INDEXED_GAME_RECIPE = {
    "assembler": [
        "xgcc", "-B<build>/tools/", "-m2", "-mb", "-c",
        "tests/fixtures/original-indexed-game/program.s", "-o", "program.o",
    ],
    "linker": [
        "ld-new", "-T", "tests/fixtures/sh2-tracer/workram-h.ld", "-nostdlib",
        "--no-warn-rwx-segments", "--no-undefined", "-o", "program.elf", "program.o",
    ],
    "raw_image": ["objcopy", "-O", "binary", "program.elf", "program.bin"],
    "inspection": ["objdump -f", "objdump -h", "objdump -t"],
    "offline_reproducibility": (
        "The builder assembles and links twice in separate output subdirectories and "
        "requires identical ELF and raw-image digests."),
}
# Filled from the public-API observation run in plan 36-01 Task 2; the builder
# and the Python runner pin the same values.
ORIGINAL_INDEXED_GAME_MEASUREMENTS: dict[str, int] = {
    "first_frame_tick": 401408,
    "second_frame_tick": 471816,
}
ORIGINAL_INDEXED_GAME_NEGATIVE_CONTROLS = (
    "reject_changed_source",
    "reject_changed_linker",
    "reject_changed_product_identity",
    "reject_changed_expected_layout",
    "reject_changed_observed_measurements",
    "reject_changed_recipe",
    "reject_malformed_tool_identity",
)
ORIGINAL_COMMAND_GAME_SOURCE = ROOT / "tests/fixtures/original-command-game/program.s"
ORIGINAL_COMMAND_GAME_MANIFEST = ROOT / "tests/fixtures/original-command-game/manifest.json"
ORIGINAL_COMMAND_GAME_EXPECTED = ROOT / "tests/fixtures/original-command-game/expected.json"
ORIGINAL_COMMAND_GAME_CONTRACT_PATHS = (
    "build/headless/original_command_game_contract",
    "build/headless-sanitize/original_command_game_contract",
)
ORIGINAL_COMMAND_GAME_CHILD_SECONDS = 10.0
ORIGINAL_COMMAND_GAME_TUPLE = {
    "tvmd": "0x8000", "ramctl": "0x0000", "cyca0l": "0x04ef", "cyca0u": "0xffff",
    "cycb0l": "0xffff", "cycb0u": "0xffff", "bgon": "0x0001", "chctla": "0x0000",
    "pncn0": "0x8000", "plsz": "0x0000", "mpofn": "0x0000", "mpabn0": "0x0000",
    "mpcdn0": "0x0000", "craofa": "0x0000", "prina": "0x0000",
    "scxin0": "0x0080", "scyin0": "0x0000",
    "zmxin0": "0x0001", "zmxdn0": "0x0000", "zmyin0": "0x0001", "zmydn0": "0x0000",
    "spctl": "0x0001", "prisa": "0x0100", "prisb": "0x0000", "prisc": "0x0000",
    "prisd": "0x0000", "ccctl": "0x0000",
}
ORIGINAL_COMMAND_GAME_SCENES = {
    "control": {
        "spctl": "0x0001", "prina": "0x0000", "prisa": "0x0100",
        "prisb": "0x0000", "prisc": "0x0000", "prisd": "0x0000",
        "cmdcolr": "0x2010", "cmdsrca": "0x0100", "cmdsize": "0x0101",
        "sprite_x": [0, 8, 16], "sprite_codes": [1, 0, 1, 1, 0, 0, 0, 0],
        "command_flow": ["jump_next", "skip_next", "jump_assign", "skip_assign",
                         "jump_next", "end"],
        "work": {"command_records": 6, "command_words": 96, "source_reads": 24,
                 "drawing_writes": 9, "edsr": 2},
    },
    "priority_type0": {
        "spctl": "0x0000", "prina": "0x0001", "prisa": "0x0000",
        "prisb": "0x0300", "prisc": "0x0000", "prisd": "0x0000",
        "cmdcolr": "0xE010", "cmdsrca": "0x0100", "cmdsize": "0x0101",
        "sprite_x": [0], "sprite_codes": [1, 0, 1, 1, 0, 0, 0, 0],
        "work": {"command_records": 2, "command_words": 32, "source_reads": 8,
                 "drawing_writes": 3, "edsr": 3},
    },
    "priority_type1": {
        "spctl": "0x0001", "prina": "0x0001", "prisa": "0x0000",
        "prisb": "0x0000", "prisc": "0x0000", "prisd": "0x0000",
        "cmdcolr": "0xE010", "cmdsrca": "0x0100", "cmdsize": "0x0101",
        "sprite_x": [0], "sprite_codes": [1, 0, 1, 1, 0, 0, 0, 0],
        "work": {"command_records": 2, "command_words": 32, "source_reads": 8,
                 "drawing_writes": 3, "edsr": 3},
    },
    "compare_larger": {
        "spctl": "0x0001", "prina": "0x0001", "prisa": "0x0300",
        "prisb": "0x0000", "prisc": "0x0000", "prisd": "0x0000",
        "cmdcolr": "0x2010", "cmdsrca": "0x0100", "cmdsize": "0x0101",
        "sprite_x": [0], "sprite_codes": [1, 0, 1, 1, 0, 0, 0, 0],
        "work": {"command_records": 2, "command_words": 32, "source_reads": 8,
                 "drawing_writes": 3, "edsr": 3},
    },
    "compare_tie": {
        "spctl": "0x0001", "prina": "0x0002", "prisa": "0x0000",
        "prisb": "0x0002", "prisc": "0x0000", "prisd": "0x0000",
        "cmdcolr": "0x4010", "cmdsrca": "0x0100", "cmdsize": "0x0101",
        "sprite_x": [0], "sprite_codes": [1, 0, 1, 1, 0, 0, 0, 0],
        "work": {"command_records": 2, "command_words": 32, "source_reads": 8,
                 "drawing_writes": 3, "edsr": 3},
    },
    "compare_transparent": {
        "spctl": "0x0001", "prina": "0x0000", "prisa": "0x0000",
        "prisb": "0x0000", "prisc": "0x0000", "prisd": "0x0000",
        "cmdcolr": "0x0010", "cmdsrca": "0x0100", "cmdsize": "0x0101",
        "sprite_x": [0], "sprite_codes": [1, 0, 1, 1, 0, 0, 0, 0],
        "work": {"command_records": 2, "command_words": 32, "source_reads": 8,
                 "drawing_writes": 3, "edsr": 3},
    },
}
ORIGINAL_COMMAND_GAME_FRAMES = (
    {"frame_id": 1, "scene": "control",
     "row0": ["0x7c00", "0x0000", "0x7c00", "0x7c00"]},
    {"frame_id": 2, "scene": "priority_type0",
     "row0": ["0x7c00", "0x001f", "0x7c00", "0x7c00"]},
    {"frame_id": 3, "scene": "priority_type1",
     "row0": ["0x0000", "0x001f", "0x0000", "0x03e0"]},
    {"frame_id": 4, "scene": "compare_larger",
     "row0": ["0x7c00", "0x001f", "0x7c00", "0x7c00"]},
    {"frame_id": 5, "scene": "compare_tie",
     "row0": ["0x7c00", "0x001f", "0x7c00", "0x7c00"]},
    {"frame_id": 6, "scene": "compare_transparent",
     "row0": ["0x0000", "0x0000", "0x0000", "0x0000"]},
)
ORIGINAL_COMMAND_GAME_WORK = (
    {"command_records": 6, "command_words": 96, "source_reads": 24,
     "drawing_writes": 9, "edsr": 2},
    {"command_records": 2, "command_words": 32, "source_reads": 8,
     "drawing_writes": 3, "edsr": 3},
    {"command_records": 2, "command_words": 32, "source_reads": 8,
     "drawing_writes": 3, "edsr": 3},
    {"command_records": 2, "command_words": 32, "source_reads": 8,
     "drawing_writes": 3, "edsr": 3},
    {"command_records": 2, "command_words": 32, "source_reads": 8,
     "drawing_writes": 3, "edsr": 3},
    {"command_records": 2, "command_words": 32, "source_reads": 8,
     "drawing_writes": 3, "edsr": 3},
)
# Filled from the public-API observation run in plan 48-01 Task 2; the builder
# and the Python runner pin the same values.
ORIGINAL_COMMAND_GAME_MEASUREMENTS: dict[str, object] = {
    "first_frame_tick": 401408,
    "scene_ticks": [401408, 483328, 569344, 651264, 733184, 815104],
}
# The negative scene's jump-call record (JP=2) stops the machine with
# VS_GUEST_FAULT_GRAPHICS_COMMAND at the command address.
ORIGINAL_COMMAND_GAME_REFUSAL = {
    "present": 1, "kind": 8, "stop_reason": 3, "address": 0x05C00000,
    "address_valid": 1, "pc_valid": 0,
}
ORIGINAL_COMMAND_GAME_RECIPE = {
    "assembler": [
        "xgcc", "-B<build>/tools/", "-m2", "-mb", "-c",
        "tests/fixtures/original-command-game/program.s", "-o", "program.o",
    ],
    "linker": [
        "ld-new", "-T", "tests/fixtures/sh2-tracer/workram-h.ld", "-nostdlib",
        "--no-warn-rwx-segments", "--no-undefined", "-o", "program.elf", "program.o",
    ],
    "raw_image": ["objcopy", "-O", "binary", "program.elf", "program.bin"],
    "inspection": ["objdump -f", "objdump -h", "objdump -t"],
    "offline_reproducibility": (
        "The builder assembles and links twice in separate output subdirectories and "
        "requires identical ELF and raw-image digests."),
}
ORIGINAL_COMMAND_GAME_NEGATIVE_CONTROLS = (
    "reject_changed_source",
    "reject_changed_linker",
    "reject_changed_product_identity",
    "reject_changed_expected_layout",
    "reject_changed_observed_measurements",
    "reject_changed_recipe",
    "reject_malformed_tool_identity",
)

ORIGINAL_VDP1_BREADTH_SOURCE = ROOT / "tests/fixtures/original-vdp1-breadth/program.s"
ORIGINAL_VDP1_BREADTH_MANIFEST = ROOT / "tests/fixtures/original-vdp1-breadth/manifest.json"
ORIGINAL_VDP1_BREADTH_EXPECTED = ROOT / "tests/fixtures/original-vdp1-breadth/expected.json"
ORIGINAL_VDP1_BREADTH_TUPLE = {
    "tvmd": "0x8000", "ramctl": "0x0000", "bgon": "0x0000", "chctla": "0x0000",
    "spctl": "0x0000", "prisa": "0x0002", "prina": "0x0001", "ccctl": "0x0000",
}
ORIGINAL_VDP1_BREADTH_SCENES = {
    "call_return": {
        "spctl": "0x0000", "prisa": "0x0002", "prina": "0x0001", "spcaos_offset": "0x0000",
        "bgon": "0x0000", "cmdcolr": ["0x1200", "0x1300"], "cmdsrca": "0x0100",
        "cmdsize": "0x0101", "sprite_x": [0, 8],
        "command_flow": ["jump_call", "jump_next", "jump_return", "jump_next", "end"],
    },
    "alias": {
        "spctl": "0x0000", "prisa": "0x0002", "prina": "0x0001", "spcaos_offset": "0x0000",
        "bgon": "0x0000", "cmdcolr": ["0x1600"], "cmdsrca": "0x0100",
        "cmdsize": "0x0101", "sprite_x": [16],
        "command_flow": ["jump_next", "end"],
    },
    "offset": {
        "spctl": "0x0000", "prisa": "0x0002", "prina": "0x0001", "spcaos_offset": "0x0003",
        "bgon": "0x0000", "cmdcolr": ["0x1200"], "cmdsrca": "0x0100",
        "cmdsize": "0x0101", "sprite_x": [24],
        "command_flow": ["jump_next", "end"],
    },
    "end_code": {
        "spctl": "0x0000", "prisa": "0x0002", "prina": "0x0001", "spcaos_offset": "0x0000",
        "bgon": "0x0000", "cmdcolr": ["0x1200"], "cmdsrca": "0x0100",
        "cmdsize": "0x0101", "sprite_x": [0],
        "command_flow": ["jump_next", "end"],
    },
    "priority": {
        "spctl": "0x0000", "prisa": "0x0000", "prina": "0x0001", "spcaos_offset": "0x0000",
        "bgon": "0x0001", "prisb": "0x0300", "cmdcolr": ["0x1200"], "cmdsrca": "0x0100",
        "cmdsize": "0x0101", "sprite_x": [0],
        "command_flow": ["jump_next", "end"],
    },
}
ORIGINAL_VDP1_BREADTH_FRAMES = (
    {"frame_id": 1, "scene": "call_return",
     "row0": ["0x7c1f"] * 8 + ["0x03e0"] * 8 + ["0x0000"] * 16},
    {"frame_id": 2, "scene": "alias",
     "row0": ["0x0000"] * 16 + ["0x7c1f"] * 8 + ["0x0000"] * 8},
    {"frame_id": 3, "scene": "offset",
     "row0": ["0x0000"] * 24 + ["0x7c1f"] * 8},
    {"frame_id": 4, "scene": "end_code",
     "row0": ["0x001f"] + ["0x0000"] * 31},
    {"frame_id": 5, "scene": "priority",
     "row0": ["0x001f"] * 8 + ["0x0000"] * 24},
)
ORIGINAL_VDP1_BREADTH_MEASUREMENTS: dict[str, int] = {"first_frame_tick": 401408}
ORIGINAL_VDP1_BREADTH_RECIPE = {
    "assembler": [
        "xgcc", "-B<build>/tools/", "-m2", "-mb", "-c",
        "tests/fixtures/original-vdp1-breadth/program.s", "-o", "program.o",
    ],
    "linker": [
        "ld-new", "-T", "tests/fixtures/sh2-tracer/workram-h.ld", "-nostdlib",
        "--no-warn-rwx-segments", "--no-undefined", "-o", "program.elf", "program.o",
    ],
    "raw_image": ["objcopy", "-O", "binary", "program.elf", "program.bin"],
    "inspection": ["objdump -f", "objdump -h", "objdump -t"],
    "offline_reproducibility": (
        "The builder assembles and links twice in separate output subdirectories and "
        "requires identical ELF and raw-image digests."),
}
ORIGINAL_VDP1_BREADTH_NEGATIVE_CONTROLS = (
    "reject_changed_source",
    "reject_changed_linker",
    "reject_changed_product_identity",
    "reject_changed_expected_layout",
    "reject_changed_observed_measurements",
    "reject_changed_recipe",
    "reject_malformed_tool_identity",
)

ORIGINAL_ADDRESS_ERROR_SOURCE = ROOT / "tests/fixtures/original-address-error/program.s"
ORIGINAL_ADDRESS_ERROR_MANIFEST = ROOT / "tests/fixtures/original-address-error/manifest.json"
ORIGINAL_ADDRESS_ERROR_EXPECTED = ROOT / "tests/fixtures/original-address-error/expected.json"
ORIGINAL_ADDRESS_ERROR_CONTRACT_PATHS = (
    "build/headless/original_address_error_contract",
    "build/headless-sanitize/original_address_error_contract",
)
ORIGINAL_ADDRESS_ERROR_CHILD_SECONDS = 10.0
ORIGINAL_ADDRESS_ERROR_RECIPE = {
    "assembler": [
        "xgcc", "-B<build>/tools/", "-m2", "-mb", "-c",
        "tests/fixtures/original-address-error/program.s", "-o", "program.o",
    ],
    "linker": [
        "ld-new", "-T", "tests/fixtures/sh2-tracer/workram-h.ld", "-nostdlib",
        "--no-warn-rwx-segments", "--no-undefined", "-o", "program.elf", "program.o",
    ],
    "raw_image": ["objcopy", "-O", "binary", "program.elf", "program.bin"],
    "inspection": ["objdump -f", "objdump -h", "objdump -t"],
    "offline_reproducibility": (
        "The builder assembles and links twice in separate output subdirectories and "
        "requires identical ELF and raw-image digests."),
}
ORIGINAL_ADDRESS_ERROR_NEGATIVE_CONTROLS = (
    "reject_changed_source",
    "reject_changed_linker",
    "reject_changed_product_identity",
    "reject_changed_expected_layout",
    "reject_changed_observed_measurements",
    "reject_changed_recipe",
    "reject_malformed_tool_identity",
)
# Pinned from the first successful public-API observation run; the builder and
# the Python runner pin the same values.
ORIGINAL_ADDRESS_ERROR_VECTOR_ADDRESS = 0x060E0124
ORIGINAL_ADDRESS_ERROR_STACKED_SR = 0x000000F0
ORIGINAL_ADDRESS_ERROR_LIVE_SR = 0x000000F2
ORIGINAL_ADDRESS_ERROR_MEASUREMENTS: dict[str, int] = {"frame_id": 1}

ORIGINAL_NBG1_GAME_SOURCE = ROOT / "tests/fixtures/original-nbg1-game/program.s"
ORIGINAL_NBG1_GAME_MANIFEST = ROOT / "tests/fixtures/original-nbg1-game/manifest.json"
ORIGINAL_NBG1_GAME_EXPECTED = ROOT / "tests/fixtures/original-nbg1-game/expected.json"
ORIGINAL_NBG1_GAME_CONTRACT_PATHS = (
    "build/headless/original_nbg1_game_contract",
    "build/headless-sanitize/original_nbg1_game_contract",
)
ORIGINAL_NBG1_GAME_CHILD_SECONDS = 10.0
ORIGINAL_NBG1_GAME_RECIPE = {
    "assembler": [
        "xgcc", "-B<build>/tools/", "-m2", "-mb", "-c",
        "tests/fixtures/original-nbg1-game/program.s", "-o", "program.o",
    ],
    "linker": [
        "ld-new", "-T", "tests/fixtures/sh2-tracer/workram-h.ld", "-nostdlib",
        "--no-warn-rwx-segments", "--no-undefined", "-o", "program.elf", "program.o",
    ],
    "raw_image": ["objcopy", "-O", "binary", "program.elf", "program.bin"],
    "inspection": ["objdump -f", "objdump -h", "objdump -t"],
    "offline_reproducibility": (
        "The builder assembles and links twice in separate output subdirectories and "
        "requires identical ELF and raw-image digests."),
}
ORIGINAL_NBG1_GAME_SCENES = (
    "map_base_1",
    "map_base_3",
    "scroll_0",
    "scroll_8",
    "priority_tie",
    "n1on_off",
    "priority_nbg1",
)
ORIGINAL_NBG1_GAME_NEGATIVE_CONTROLS = (
    "reject_changed_source",
    "reject_changed_linker",
    "reject_changed_product_identity",
    "reject_changed_expected_layout",
    "reject_changed_observed_measurements",
    "reject_changed_recipe",
    "reject_malformed_tool_identity",
)
# Filled from the first successful public-API observation run; the builder and
# the Python runner pin the same values.
ORIGINAL_NBG1_GAME_MEASUREMENTS: dict[str, int] = {"frame_count": 7, "final_frame_id": 7}


def host_flags(optimization: str) -> list[str]:
    """HOST_FLAGS with the optimization level replaced (only -O0 differs from the recipe)."""
    return [optimization if flag == "-O2" else flag for flag in HOST_FLAGS]


class Incomplete(Exception):
    """A prerequisite is missing or changed: exit 77, never a pass."""


class Failure(Exception):
    """A real failure: exit 1."""


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def read_bounded(path: Path, limit: int = OUTPUT_BYTE_LIMIT) -> bytes:
    try:
        if path.stat().st_size > limit:
            raise Failure("file_size_limit:" + path.name)
        return path.read_bytes()
    except OSError as error:
        raise Failure("read_failed:" + path.name) from error


def source_digest(path: Path) -> str:
    return sha256_bytes(read_bounded(path))


def has_symlink_below(path: Path, base: Path = ROOT) -> bool:
    try:
        relative = Path(os.path.abspath(path)).relative_to(Path(os.path.abspath(base)))
    except ValueError:
        return True
    current = Path(os.path.abspath(base))
    for part in relative.parts:
        current = current / part
        if current.is_symlink():
            return True
    return False


def confined_data_path(value: str | Path, canonical: Path, *, must_exist: bool) -> Path:
    candidate = Path(value)
    if not candidate.is_absolute():
        candidate = ROOT / candidate
    candidate = Path(os.path.abspath(candidate))
    build = ROOT / "build"
    if candidate != canonical and not (candidate != build and build in candidate.parents):
        raise Failure("data_path_refused:" + candidate.name)
    if build.is_symlink() or has_symlink_below(candidate):
        raise Failure("data_path_refused:" + candidate.name)
    if candidate.is_symlink() or (must_exist and not candidate.is_file()):
        raise Failure("data_path_refused:" + candidate.name)
    return candidate


def project_argument_path(value: str | Path) -> Path:
    candidate = Path(value)
    if not candidate.is_absolute():
        candidate = ROOT / candidate
    return Path(os.path.abspath(candidate))


def safe_build_directory(path: Path) -> Path:
    candidate = Path(os.path.abspath(path))
    build = ROOT / "build"
    if build.is_symlink() or build not in candidate.parents or has_symlink_below(candidate):
        raise Failure("build_output_path_refused")
    candidate.mkdir(parents=True, exist_ok=True)
    if has_symlink_below(candidate) or not candidate.is_dir():
        raise Failure("build_output_path_refused")
    return candidate


def safe_build_leaf(path: Path) -> Path:
    candidate = Path(os.path.abspath(path))
    build = ROOT / "build"
    if build.is_symlink() or build not in candidate.parents or has_symlink_below(candidate):
        raise Failure("build_output_path_refused")
    if candidate.exists() and not candidate.is_file():
        raise Failure("build_output_path_refused")
    return candidate


def measure(path: Path, name: str) -> dict[str, object]:
    """Measure a bounded regular file before it is ever executed; never emits the path."""
    try:
        descriptor = os.open(path, os.O_RDONLY | getattr(os, "O_NONBLOCK", 0))
    except FileNotFoundError as error:
        raise Incomplete("tool_missing:" + name) from error
    except OSError as error:
        raise Incomplete("tool_unreadable:" + name) from error
    with os.fdopen(descriptor, "rb") as stream:
        info = os.fstat(stream.fileno())
        if not stat.S_ISREG(info.st_mode):
            raise Incomplete("tool_not_regular:" + name)
        if not 0 < info.st_size <= TOOL_BYTE_LIMIT:
            raise Incomplete("tool_size_bound:" + name)
        digest = hashlib.sha256()
        size = 0
        while True:
            chunk = stream.read(65536)
            if not chunk:
                break
            size += len(chunk)
            if size > TOOL_BYTE_LIMIT:
                raise Incomplete("tool_size_bound:" + name)
            digest.update(chunk)
    return {"size_bytes": size, "sha256": digest.hexdigest()}


def run_child(argv: list[str], name: str, *, timeout: float = BUILD_TIMEOUT_SECONDS,
              cwd: Path = ROOT) -> tuple[int, bytes, bytes]:
    """Run one child by argv list: no shell, own session, deadline, reduced environment."""
    child_deadline = time.monotonic() + timeout
    if CHILD_WALL_DEADLINE is not None:
        child_deadline = min(child_deadline, CHILD_WALL_DEADLINE)
    if child_deadline <= time.monotonic():
        raise Failure("tool_timeout:" + name)
    try:
        process = subprocess.Popen(
            argv, cwd=cwd, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
            stderr=subprocess.PIPE, env=dict(CHILD_ENV), shell=False, start_new_session=True,
        )
    except FileNotFoundError as error:
        raise Incomplete("tool_missing:" + name) from error
    except OSError as error:
        raise Failure("tool_start_failed:" + name) from error
    assert process.stdout is not None and process.stderr is not None
    selector = selectors.DefaultSelector()
    outputs = {"stdout": bytearray(), "stderr": bytearray()}
    streams = ((process.stdout, "stdout"), (process.stderr, "stderr"))
    for stream, label in streams:
        os.set_blocking(stream.fileno(), False)
        selector.register(stream, selectors.EVENT_READ, label)
    try:
        while selector.get_map():
            remaining = child_deadline - time.monotonic()
            if remaining <= 0:
                kill_process_group(process)
                process.wait(timeout=2.0)
                raise Failure("tool_timeout:" + name)
            for key, _ in selector.select(min(remaining, 0.25)):
                try:
                    chunk = os.read(key.fileobj.fileno(), 8192)
                except BlockingIOError:
                    continue
                if not chunk:
                    selector.unregister(key.fileobj)
                    key.fileobj.close()
                    continue
                outputs[key.data].extend(chunk)
                if len(outputs["stdout"]) + len(outputs["stderr"]) > OUTPUT_BYTE_LIMIT:
                    kill_process_group(process)
                    process.wait(timeout=2.0)
                    raise Failure("tool_output_limit:" + name)
        try:
            status = process.wait(timeout=max(0.1, child_deadline - time.monotonic()))
        except subprocess.TimeoutExpired as error:
            kill_process_group(process)
            process.wait(timeout=2.0)
            raise Failure("tool_timeout:" + name) from error
        return status, bytes(outputs["stdout"]), bytes(outputs["stderr"])
    finally:
        selector.close()
        for stream, _ in streams:
            if not stream.closed:
                stream.close()
        if process.poll() is None:
            kill_process_group(process)
            try:
                process.wait(timeout=2.0)
            except subprocess.TimeoutExpired:
                pass


def run_tool(argv: list[str], name: str, *, timeout: float = BUILD_TIMEOUT_SECONDS) -> bytes:
    status, stdout, stderr = run_child(argv, name, timeout=timeout)
    if status != 0:
        for line in stderr.decode("utf-8", errors="replace").splitlines()[:10]:
            print("  " + name + ": " + line, file=sys.stderr)
        raise Failure("tool_failed:" + name)
    return stdout


class Toolset:
    """Admitted tool paths plus the measured identities (relative names only)."""

    def __init__(self, gcc_root: Path, paths: dict[str, Path], measured: dict[str, dict[str, object]],
                 wrapper_identity: dict[str, object]):
        self.gcc_root = gcc_root
        self.paths = paths
        self.measured = measured
        self.wrapper_identity = wrapper_identity


def admit(gcc_root: Path, provenance: dict[str, object] | None) -> Toolset:
    """Admission before any child: location, regular files, bounds, digests, versions.

    `provenance` None is the writer mode (--regenerate): everything is still required to
    exist and match the version line, but digests are measured rather than compared."""
    if has_symlink_below(gcc_root) or has_symlink_below(DEFAULT_GCC_ROOT) or \
            has_symlink_below(BINUTILS_ROOT) or gcc_root.resolve() != DEFAULT_GCC_ROOT.resolve():
        raise Incomplete("gcc_root_not_default")
    wrapper = gcc_root / "as"
    if wrapper.is_symlink():
        raise Incomplete("compiler_wrapper_location_changed")
    try:
        wrapper_text = read_bounded(wrapper, 64 * 1024).decode("utf-8", errors="replace")
    except Failure as error:
        raise Incomplete("compiler_as_wrapper_missing") from error
    baked = re.search(r'(?m)^ORIGINAL_AS_FOR_TARGET="([^"]*)"', wrapper_text)
    expected_wrapper = DEFAULT_AS_WRAPPER_TARGET
    expected_assembler_path = BINUTILS_ROOT / BINUTILS_FILES["as-new"][1]
    if has_symlink_below(expected_wrapper.parent) or has_symlink_below(expected_assembler_path):
        raise Incomplete("assembler_location_changed")
    try:
        wrapper_target = expected_wrapper.resolve(strict=True)
        expected_assembler = expected_assembler_path.resolve(strict=True)
        if not expected_wrapper.is_symlink() or wrapper_target != expected_assembler:
            raise Incomplete("assembler_wrapper_target_changed")
    except (OSError, RuntimeError) as error:
        raise Incomplete("assembler_wrapper_missing") from error
    if baked is None or Path(baked.group(1)).resolve() != expected_wrapper.resolve():
        raise Incomplete("compiler_tree_relocated")
    paths: dict[str, Path] = {}
    for name, relative in GCC_FILES.items():
        paths[name] = gcc_root / relative
    for name, (_, relative) in BINUTILS_FILES.items():
        paths[name] = BINUTILS_ROOT / relative
    if any(has_symlink_below(path) for path in paths.values()):
        raise Incomplete("tool_location_changed")
    measured = {name: measure(path, name) for name, path in paths.items()}
    wrapper_measurement = measure(wrapper, "as_wrapper")
    wrapper_identity = {"relative_path": str(wrapper.relative_to(ROOT)),
                        "size_bytes": wrapper_measurement["size_bytes"],
                        "sha256": wrapper_measurement["sha256"]}
    if provenance is not None:
        compiler_record = provenance.get("compiler")
        recorded_wrapper = compiler_record.get("as_wrapper") if isinstance(compiler_record, dict) else None
        if recorded_wrapper != wrapper_identity:
            raise Incomplete("compiler_wrapper_digest_changed")
        recorded_link = compiler_record.get("assembler_link") if isinstance(compiler_record, dict) else None
        expected_link = {
            "relative_path": str(expected_wrapper.relative_to(ROOT)),
            "target_relative_path": str(expected_assembler.relative_to(ROOT)),
        }
        if recorded_link != expected_link:
            raise Incomplete("compiler_assembler_link_changed")
        recorded = provenance.get("tools")
        if not isinstance(recorded, dict):
            raise Incomplete("provenance_tools_missing")
        for name, current in measured.items():
            entry = recorded.get(name)
            if not isinstance(entry, dict):
                raise Incomplete("provenance_tool_missing:" + name)
            if entry.get("sha256") != current["sha256"] or entry.get("size_bytes") != current["size_bytes"]:
                raise Incomplete("tool_digest_changed:" + name)
    expected_line = GCC_VERSION_LINE
    if provenance is not None:
        compiler = provenance.get("compiler")
        recorded_line = compiler.get("version_line") if isinstance(compiler, dict) else None
        if recorded_line != GCC_VERSION_LINE:
            raise Incomplete("provenance_compiler_line")
        expected_line = str(recorded_line)
    status, stdout, _ = run_child([str(paths["xgcc"]), "--version"], "xgcc", timeout=30.0)
    first = stdout.decode("utf-8", errors="replace").splitlines()[:1]
    if status != 0 or first != [expected_line]:
        raise Incomplete("compiler_version_changed")
    for name, (role, _) in BINUTILS_FILES.items():
        status, stdout, stderr = run_child([str(paths[name]), "--version"], name, timeout=30.0)
        text = (stdout + b"\n" + stderr).decode("utf-8", errors="replace")
        if status != 0 or not validate_tool_version(role, text):
            raise Incomplete("binutils_version_changed:" + name)
    return Toolset(gcc_root, paths, measured, wrapper_identity)


def unexecuted_mnemonics(objdump_text: str) -> list[str]:
    """Sorted mnemonics in `objdump -d` text that are not in EXECUTED_MNEMONICS."""
    found: set[str] = set()
    for line in objdump_text.splitlines():
        parts = line.split("\t")
        if len(parts) < 3:
            continue
        if not re.fullmatch(r"\s*[0-9a-f]+:", parts[0]):
            continue
        if not re.fullmatch(r"(?:[0-9a-f]{2} ?)+\s*", parts[1]):
            continue
        fields = parts[2].split()
        if fields:
            found.add(fields[0])
    return sorted(found - EXECUTED_MNEMONICS)


def disassembled_mnemonics(objdump_text: str) -> list[str]:
    """Sorted mnemonics in the current straight-line kernel, including the RTS delay slot.

    `objdump -d` interprets literal-pool words as instructions, so stop after the
    kernel return and its one delay-slot instruction instead of recording data as
    emitted instruction families.
    """
    found: set[str] = set()
    in_kernel = False
    return_seen = False
    delay_slot_seen = False
    for line in objdump_text.splitlines():
        if re.fullmatch(r"[0-9a-f]+ <_kernel_main>:", line.strip()):
            in_kernel = True
            continue
        if not in_kernel:
            continue
        parts = line.split("\t")
        if len(parts) < 3 or not re.fullmatch(r"\s*[0-9a-f]+:", parts[0]):
            continue
        if not re.fullmatch(r"(?:[0-9a-f]{2} ?)+\s*", parts[1]):
            continue
        fields = parts[2].split()
        if fields:
            found.add(fields[0])
            if return_seen:
                delay_slot_seen = True
                break
            if fields[0] == "rts":
                return_seen = True
    if not delay_slot_seen:
        raise Failure("kernel_disassembly_incomplete")
    return sorted(found)


def require_unexecuted_form(kernel: str, objdump_text: str) -> list[str]:
    """Tripwire (sufficient condition at mnemonic level): the object holds at least one form
    the core does not execute today, so no kernel needs rewriting after the launch review."""
    extra = unexecuted_mnemonics(objdump_text)
    if not extra:
        raise Failure("kernel_no_unexecuted_form")
    return extra


def parse_sections(text: str) -> list[tuple[str, int]]:
    rows: list[tuple[str, int]] = []
    for line in text.splitlines():
        match = re.match(r"^\s*[0-9]+\s+(\S+)\s+([0-9a-fA-F]+)\s+", line)
        if match:
            rows.append((match.group(1), int(match.group(2), 16)))
    return rows


def check_image_size(length: int) -> None:
    """Image bounds: even, nonzero, at most IMAGE_MAX_BYTES (and the linker script's 64 KiB)."""
    if length <= 0 or length % 2 != 0:
        raise Failure("image_size_invalid")
    if length > IMAGE_MAX_BYTES or length > IMAGE_LINKER_MAX_BYTES:
        raise Failure("kernel_image_size")


def check_sections(rows: list[tuple[str, int]]) -> None:
    """The section list holds only the expected sections (no .data or .bss); .text is present."""
    names = {name for name, _ in rows}
    if ".text" not in names or not names <= EXPECTED_SECTIONS:
        raise Failure("kernel_sections")
    if any(size > 0 for name, size in rows if name not in EXPECTED_SECTIONS):
        raise Failure("kernel_sections")


def build_kernel(kernel: str, out_dir: Path, tools: Toolset) -> dict[str, object]:
    """Compile, link and convert one kernel; return the image facts and the object listing."""
    safe_build_directory(out_dir)
    driver = [str(tools.paths["xgcc"]), "-B" + str(tools.gcc_root) + "/"]
    kernel_object = out_dir / (kernel + ".o")
    crt0_object = out_dir / "crt0.o"
    elf = out_dir / (kernel + ".elf")
    image = out_dir / (kernel + ".bin")
    for product in (kernel_object, crt0_object, elf, image):
        safe_build_leaf(product)
    # Relative source paths from ROOT keep every product independent of the output directory.
    compile_kernel = driver + COMPILE_FLAGS + ["-Itests/kernels", "-c",
                                                "tests/kernels/" + kernel + ".c", "-o", str(kernel_object)]
    run_tool(compile_kernel, "xgcc")
    assemble_crt0 = driver + ["-m2", "-mb", "-c", "tests/kernels/crt0.S", "-o", str(crt0_object)]
    run_tool(assemble_crt0, "xgcc")
    link = [str(tools.paths["ld-new"]), "-T", str(LINKER)] + LINK_FLAGS + [
        "-o", str(elf), str(crt0_object), str(kernel_object), str(tools.paths["libgcc.a"])]
    run_tool(link, "ld-new")
    run_tool([str(tools.paths["objcopy"]), "-O", "binary", str(elf), str(image)], "objcopy")
    kernel_listing = run_tool([str(tools.paths["objdump"]), "-d", str(kernel_object)], "objdump")
    sections = run_tool([str(tools.paths["objdump"]), "-h", str(elf)], "objdump").decode("utf-8", "replace")
    header = run_tool([str(tools.paths["objdump"]), "-f", str(elf)], "objdump").decode("utf-8", "replace")
    if re.search(r"file format (\S+)", header) is None or \
            re.search(r"file format (\S+)", header).group(1) != "elf32-sh":
        raise Failure("elf_not_big_endian_sh")
    if re.search(r"architecture:\s+sh2\b", header) is None:
        raise Failure("elf_not_sh2")
    if re.search(r"start address 0x0*" + format(IMAGE_BASE, "x") + r"\b", header) is None:
        raise Failure("elf_entry_mismatch")
    check_sections(parse_sections(sections))
    data = read_bounded(image, IMAGE_LINKER_MAX_BYTES)
    check_image_size(len(data))
    return {
        "image_bytes": len(data),
        "image_sha256": sha256_bytes(data),
        "image_path": image,
        "listing": kernel_listing.decode("utf-8", errors="replace"),
    }


def host_words(kernel: str, out_dir: Path, host_cc: str, optimization: str = "-O2") -> list[str]:
    """Build the kernel with the host compiler under halting sanitizers and run it.

    Each call owns `out_dir` (callers pass a per-kernel subdirectory), so parallel
    workers never share a file."""
    safe_build_directory(out_dir)
    executable = out_dir / (kernel + ".host")
    safe_build_leaf(executable)
    compile_host = [host_cc] + host_flags(optimization) + ["-Itests/kernels", "tests/kernels/host_main.c",
                                             "tests/kernels/" + kernel + ".c", "-o", str(executable)]
    status, _, stderr = run_child(compile_host, "host_cc")
    if status != 0:
        for line in stderr.decode("utf-8", errors="replace").splitlines()[:10]:
            print("  host_cc: " + line, file=sys.stderr)
        raise Failure("host_compile_failed")
    # CHILD_ENV carries none of the sanitizer option variables, so no option string can
    # soften the halting build.
    assert not any(name in CHILD_ENV for name in SANITIZER_OPTION_VARIABLES)
    status, stdout, _ = run_child([str(executable)], "host_run", timeout=RUN_TIMEOUT_SECONDS)
    if status != 0:
        raise Failure("host_run_failed")
    words = stdout.decode("ascii", errors="replace").split()
    if len(words) != RESULT_WORDS or not all(re.fullmatch(r"[0-9a-f]{8}", word) for word in words):
        raise Failure("host_output_malformed")
    return words


def check_probe(output: Path, host_cc: str) -> None:
    """The UB probe must halt under the expectation flags: nonzero status, a sanitizer
    report in captured stderr, and no second marker. The report is read here and never echoed."""
    out_dir = output / "probe"
    safe_build_directory(out_dir)
    executable = out_dir / "ub_probe.host"
    safe_build_leaf(executable)
    compile_probe = [host_cc] + HOST_FLAGS + [UB_PROBE, "-o", str(executable)]
    status, _, stderr = run_child(compile_probe, "host_cc")
    if status != 0:
        raise Failure("probe_compile_failed")
    status, stdout, stderr = run_child([str(executable)], "probe_run", timeout=RUN_TIMEOUT_SECONDS)
    report = stderr.decode("utf-8", errors="replace")
    if status == 0 or "runtime error" not in report or b"after" in stdout:
        raise Failure("probe_did_not_halt")


def parallel_host_words(kernels: tuple[str, ...], output: Path, host_cc: str,
                        optimization: str = "-O2") -> dict[str, list[str]]:
    """Host sanitized words for every kernel, at most MAX_WORKERS builds at once."""
    with concurrent.futures.ThreadPoolExecutor(max_workers=MAX_WORKERS) as pool:
        futures = {kernel: pool.submit(host_words, kernel, output / "host" / optimization.lstrip("-") / kernel,
                                       host_cc, optimization) for kernel in kernels}
        return {kernel: future.result() for kernel, future in futures.items()}


def load_json(path: Path, code: str) -> dict[str, object]:
    try:
        data = json.loads(read_bounded(path).decode("utf-8", errors="strict"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as error:
        raise Failure(code) from error
    if not isinstance(data, dict):
        raise Failure(code)
    return data


def classification_baseline_sha256() -> str:
    """Read the pinned profile-4 digest used to support the profile-6 equality claim."""
    baseline = load_json(CLASSIFICATION_BASELINE, "classification_unreadable")
    profiles = baseline.get("profiles")
    entry = profiles.get(BASELINE_PROFILE) if isinstance(profiles, dict) else None
    digest = entry.get("sha256") if isinstance(entry, dict) else None
    if not isinstance(digest, str) or HEX64.fullmatch(digest) is None:
        raise Failure("classification_baseline_missing")
    return digest


def sources_digests() -> dict[str, str]:
    names = ("tests/kernels/crt0.S", "tests/kernels/kernel.h", "tests/kernels/host_main.c",
             UB_PROBE, "tests/fixtures/sh2-tracer/workram-h.ld")
    return {name: source_digest(ROOT / name) for name in names}


def check_vectors(kernel: str, words: list[str], vectors: dict[str, object]) -> bool:
    """True when an entry exists and matches; False when no entry exists; Failure on mismatch."""
    kernels = vectors.get("kernels")
    if not isinstance(kernels, dict) or kernel not in kernels:
        return False
    entry = kernels[kernel]
    if not isinstance(entry, dict) or entry.get("words") != words:
        raise Failure("vector_mismatch:" + kernel)
    return True


def check_host_cc(value: str | None) -> str:
    candidate = Path(value) if value else DEFAULT_HOST_CC
    try:
        resolved = candidate.resolve(strict=True)
    except OSError as error:
        raise Failure("host_cc_invalid") from error
    if candidate.absolute() != DEFAULT_HOST_CC or resolved != DEFAULT_HOST_CC or \
            not resolved.is_file() or not os.access(resolved, os.X_OK):
        raise Failure("host_cc_invalid")
    return str(resolved)


# ---- First-failing-run record (D-13): pure functions first, launch code after them ----

def _is_int(value: object) -> bool:
    return isinstance(value, int) and not isinstance(value, bool)


def _optional_int(value: object) -> bool:
    return value is None or _is_int(value)


def runner_outcome(name: str, outcome: dict[str, object], runner_exit_status: int) -> dict[str, object]:
    """The comparable facts of one runner line: every key required, types checked. No policy."""
    if not isinstance(outcome, dict) or any(key not in outcome for key in RUNNER_KEYS):
        raise ValueError("first_failure_outcome")
    ints = ("profile", "load_status", "stop_reason", "fault_kind", "ticks", "instructions")
    flags = ("fault_pc_valid", "fault_opcode_valid", "fault_address_valid")
    if not all(_is_int(outcome[key]) for key in ints) or not _is_int(runner_exit_status):
        raise ValueError("first_failure_outcome")
    if not all(_optional_int(outcome[key]) for key in ("fault_pc", "fault_opcode", "fault_address")):
        raise ValueError("first_failure_outcome")
    if not all(outcome[key] in (0, 1) and _is_int(outcome[key]) for key in flags):
        raise ValueError("first_failure_outcome")
    return {
        "name": name,
        "stop_reason": outcome["stop_reason"],
        "fault": {"kind": outcome["fault_kind"], "pc": outcome["fault_pc"],
                  "opcode": outcome["fault_opcode"], "address": outcome["fault_address"],
                  "pc_valid": outcome["fault_pc_valid"], "opcode_valid": outcome["fault_opcode_valid"],
                  "address_valid": outcome["fault_address_valid"]},
        "load_status": outcome["load_status"],
        "ticks": outcome["ticks"],
        "instructions": outcome["instructions"],
        "runner_exit_status": runner_exit_status,
    }


def first_failure_entry(name: str, outcome: dict[str, object], runner_exit_status: int,
                        image_sha256: str, source_sha256: str) -> dict[str, object]:
    """One record entry. A kernel that ran clean (fault_kind 0) does not meet D-13, and a runner
    that did not exit 0 after printing its line (it exits 0 for every guest outcome) is refused."""
    facts = runner_outcome(name, outcome, runner_exit_status)
    if outcome["profile"] != RECORD_PROFILE:
        raise ValueError("first_failure_outcome")
    if runner_exit_status != 0:
        raise ValueError("first_failure_runner_exit")
    if outcome["fault_kind"] == 0:
        raise ValueError("first_failure_outcome")
    facts["image_sha256"] = image_sha256
    facts["source_sha256"] = source_sha256
    return facts


def build_first_failure_record(commit: str, classification_sha256: str, baseline_sha256: str,
                               entries: list[dict[str, object]]) -> dict[str, object]:
    """The record body: commit, the equality statement, the per-kernel entries, outcome_pinned true."""
    if not isinstance(commit, str) or HEX40.fullmatch(commit) is None:
        raise ValueError("first_failure_record_invalid")
    names = [entry.get("name") for entry in entries]
    if len(names) != len(set(names)) or sorted(names, key=str) != sorted(KERNELS):
        raise ValueError("first_failure_set")
    if not isinstance(classification_sha256, str) or HEX64.fullmatch(classification_sha256) is None \
            or classification_sha256 != baseline_sha256:
        raise ValueError("first_failure_equality")
    by_name = {entry["name"]: entry for entry in entries}
    return {
        "schema_version": RECORD_SCHEMA_VERSION,
        "commit": commit,
        "classification": {
            "profile_6_whitebox_sha256": classification_sha256,
            "profile_4_baseline_sha256": baseline_sha256,
            "statement": CLASSIFICATION_STATEMENT,
        },
        "outcome_pinned": True,
        "kernels": {name: by_name[name] for name in KERNELS},
    }


def resolve_record_path(value: str | Path | None, self_test: bool = False) -> Path:
    """Resolve the production record path; build-tree scratch paths exist only in controls."""
    candidate = FIRST_FAILURE_RECORD if value is None else Path(value)
    if not candidate.is_absolute():
        candidate = ROOT / candidate
    if ".." in candidate.parts:
        raise ValueError("first_failure_path")
    candidate = Path(os.path.abspath(candidate))
    build = ROOT / "build"
    if self_test and candidate != FIRST_FAILURE_RECORD:
        try:
            relative = candidate.relative_to(build)
        except ValueError as error:
            raise ValueError("first_failure_path") from error
    elif candidate != FIRST_FAILURE_RECORD:
        raise ValueError("first_failure_path")
    current = ROOT
    try:
        for part in candidate.relative_to(ROOT).parts:
            current = current / part
            if current.is_symlink():
                raise ValueError("first_failure_path")
    except ValueError as error:
        if str(error) == "first_failure_path":
            raise
        raise ValueError("first_failure_path") from error
    return candidate


def write_first_failure_record(path: str | Path, record: dict[str, object], self_test: bool = False) -> None:
    """Exclusive creation: an existing path (a symlink included) is never opened for writing."""
    target = resolve_record_path(path, self_test)
    data = (json.dumps(record, indent=2, sort_keys=True) + "\n").encode("utf-8")
    if len(data) > RECORD_BYTE_LIMIT:
        raise ValueError("first_failure_record_invalid")
    if not hasattr(os, "O_NOFOLLOW"):
        raise ValueError("first_failure_path")
    flags = os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW
    try:
        descriptor = os.open(target, flags, 0o644)
    except FileExistsError as error:
        raise ValueError("first_failure_exists") from error
    except OSError as error:
        raise ValueError("first_failure_path") from error
    with os.fdopen(descriptor, "wb") as stream:
        stream.write(data)


def _valid_entry(name: str, entry: object) -> bool:
    if not isinstance(entry, dict) or set(entry) != ENTRY_KEYS or entry["name"] != name:
        return False
    fault = entry["fault"]
    if not isinstance(fault, dict) or set(fault) != set(FAULT_FIELDS):
        return False
    if not all(_is_int(entry[key]) for key in ("stop_reason", "load_status", "ticks", "instructions",
                                                 "runner_exit_status")):
        return False
    if not _is_int(fault["kind"]) or not all(_optional_int(fault[key]) for key in ("pc", "opcode", "address")):
        return False
    if not all(fault[key] in (0, 1) and _is_int(fault[key]) for key in ("pc_valid", "opcode_valid", "address_valid")):
        return False
    return all(isinstance(entry[key], str) and HEX64.fullmatch(entry[key]) is not None
               for key in ("image_sha256", "source_sha256"))


def _valid_classification(classification: object, baseline_sha256: str) -> bool:
    if not isinstance(classification, dict) or set(classification) != CLASSIFICATION_KEYS:
        return False
    profile_6_sha256 = classification["profile_6_whitebox_sha256"]
    profile_4_sha256 = classification["profile_4_baseline_sha256"]
    statement = classification["statement"]
    return (
        isinstance(profile_6_sha256, str) and HEX64.fullmatch(profile_6_sha256) is not None
        and isinstance(profile_4_sha256, str) and HEX64.fullmatch(profile_4_sha256) is not None
        and profile_6_sha256 == baseline_sha256
        and profile_4_sha256 == baseline_sha256
        and isinstance(statement, str) and statement == CLASSIFICATION_STATEMENT
    )


def read_first_failure_record(path: str | Path, self_test: bool = False) -> dict[str, object]:
    """Bounded, json-module-only read; a missing record and a malformed record are different codes."""
    target = resolve_record_path(path, self_test)
    try:
        with open(target, "rb") as stream:
            raw = stream.read(RECORD_BYTE_LIMIT + 1)
    except FileNotFoundError as error:
        raise ValueError("first_failure_record_missing") from error
    except OSError as error:
        raise ValueError("first_failure_record_invalid") from error
    if len(raw) > RECORD_BYTE_LIMIT:
        raise ValueError("first_failure_record_invalid")
    try:
        record = json.loads(raw.decode("utf-8", errors="strict"))
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise ValueError("first_failure_record_invalid") from error
    if not isinstance(record, dict) or set(record) != RECORD_KEYS \
            or record["schema_version"] != RECORD_SCHEMA_VERSION \
            or not isinstance(record["outcome_pinned"], bool) \
            or not isinstance(record["commit"], str) or HEX40.fullmatch(record["commit"]) is None:
        raise ValueError("first_failure_record_invalid")
    if not _valid_classification(record["classification"], classification_baseline_sha256()):
        raise ValueError("first_failure_record_invalid")
    kernels = record["kernels"]
    if not isinstance(kernels, dict) or set(kernels) != set(KERNELS) \
            or not all(_valid_entry(name, kernels[name]) for name in KERNELS):
        raise ValueError("first_failure_record_invalid")
    return record


def check_first_failure(record: dict[str, object], rebuilt: dict[str, dict[str, object]],
                        fresh: dict[str, dict[str, object]] | None) -> None:
    """Digests always; fresh runner outcomes only while the record says outcome_pinned."""
    recorded = record["kernels"]
    for name in KERNELS:
        built = rebuilt.get(name)
        if not isinstance(built, dict) or built.get("image_sha256") != recorded[name]["image_sha256"] \
                or built.get("source_sha256") != recorded[name]["source_sha256"]:
            raise ValueError("first_failure_digest")
    if record["outcome_pinned"] is True:
        for name in KERNELS:
            got = (fresh or {}).get(name)
            if not isinstance(got, dict) or any(got.get(key) != recorded[name][key] for key in OUTCOME_FIELDS):
                raise ValueError("first_failure_outcome_changed")


def canonical_first_failure_record_sha256(record: dict[str, object]) -> str:
    """Hash the historical record after normalizing its mutable policy flag."""
    normalized = dict(record)
    normalized["outcome_pinned"] = False
    canonical = json.dumps(normalized, sort_keys=True, separators=(",", ":"), ensure_ascii=False)
    return hashlib.sha256(canonical.encode("utf-8")).hexdigest()


def check_first_failure_record_body(record: dict[str, object],
                                    expected_sha256: str = FIRST_FAILURE_RECORD_BODY_SHA256) -> None:
    if canonical_first_failure_record_sha256(record) != expected_sha256:
        raise ValueError("first_failure_record_changed")


def runner_path_allowed(path: str | Path, self_test: bool = False, root: Path | None = None) -> bool:
    """The only place the runner rule lives. Production: the resolved path is exactly
    build/headless/kernel_runner or build/headless-sanitize/kernel_runner under the root, a regular
    executable file, beside a CMakeCache.txt that does not enable the native targets; any path
    through build/native or build/sanitize and any `..` is refused. `self_test` (SELF-TEST ONLY, set
    by the self-test controls and by no command-line option) also admits a regular executable under
    root/build/ outside those rejected trees. `root` exists so the controls can use a scratch root."""
    raw_base = ROOT if root is None else Path(root)
    if raw_base.is_symlink() or not raw_base.is_dir():
        return False
    base = raw_base.resolve()
    candidate = Path(path)
    if not candidate.is_absolute():
        candidate = base / candidate
    if ".." in candidate.parts:
        return False
    raw = candidate.as_posix()
    if any(marker in raw for marker in REJECTED_TREE_MARKERS):
        return False
    try:
        lexical = Path(os.path.abspath(candidate))
        relative_input = lexical.relative_to(base)
        current = base
        for part in relative_input.parts:
            current = current / part
            if current.is_symlink():
                return False
        resolved = candidate.resolve(strict=True)
        info = resolved.stat()
        relative = resolved.relative_to(base).as_posix()
    except (OSError, RuntimeError, ValueError):
        return False
    if not stat.S_ISREG(info.st_mode) or not os.access(resolved, os.X_OK):
        return False
    if any(relative.startswith(marker) for marker in REJECTED_TREE_MARKERS):
        return False
    if relative not in RUNNER_PATHS and not (self_test and relative.startswith("build/")):
        return False
    cache = resolved.parent / "CMakeCache.txt"
    if cache.is_symlink():
        return False
    if not cache.exists():
        return self_test
    if not cache.is_file():
        return False
    try:
        cache_text = read_bounded(cache, CACHE_BYTE_LIMIT).decode("utf-8", errors="replace")
    except Failure:
        return False
    return all(re.findall(r"(?m)^%s:BOOL=(ON|OFF)$" % setting.split(":", 1)[0], cache_text) == ["OFF"]
               for setting in HEADLESS_CACHE_OFF)


def require_runner_path(path: str | Path) -> Path:
    if not runner_path_allowed(path, False):
        raise ValueError("first_failure_runner_path")
    candidate = Path(path)
    return (candidate if candidate.is_absolute() else ROOT / candidate).resolve(strict=True)


def profile6_public_runner_path_allowed(path: str | Path) -> bool:
    """Only admit the built developer CLI in one of the two headless build trees."""
    if ROOT.is_symlink() or not ROOT.is_dir():
        return False
    base = ROOT.resolve()
    candidate = Path(path)
    if not candidate.is_absolute():
        candidate = base / candidate
    if ".." in candidate.parts:
        return False
    try:
        lexical = Path(os.path.abspath(candidate))
        relative_input = lexical.relative_to(base)
        current = base
        for part in relative_input.parts:
            current = current / part
            if current.is_symlink():
                return False
        resolved = candidate.resolve(strict=True)
        info = resolved.stat()
        relative = resolved.relative_to(base).as_posix()
    except (OSError, RuntimeError, ValueError):
        return False
    if not stat.S_ISREG(info.st_mode) or not os.access(resolved, os.X_OK) or \
            relative not in PROFILE6_PUBLIC_RUNNER_PATHS:
        return False
    cache = resolved.parent / "CMakeCache.txt"
    if cache.is_symlink() or not cache.is_file():
        return False
    try:
        cache_text = read_bounded(cache, CACHE_BYTE_LIMIT).decode("utf-8", errors="replace")
    except Failure:
        return False
    return all(re.findall(r"(?m)^%s:BOOL=(ON|OFF)$" % setting.split(":", 1)[0], cache_text) == ["OFF"]
               for setting in HEADLESS_CACHE_OFF)


def require_profile6_public_runner_path(path: str | Path) -> Path:
    if not profile6_public_runner_path_allowed(path):
        raise ValueError("profile6_proof_runner_path")
    candidate = Path(path)
    return (candidate if candidate.is_absolute() else ROOT / candidate).resolve(strict=True)


def profile6_contract_path_allowed(path: str | Path) -> bool:
    """Only admit the built public-API contract in one of the two headless trees."""
    if ROOT.is_symlink() or not ROOT.is_dir():
        return False
    base = ROOT.resolve()
    candidate = Path(path)
    if not candidate.is_absolute():
        candidate = base / candidate
    if ".." in candidate.parts:
        return False
    try:
        lexical = Path(os.path.abspath(candidate))
        relative_input = lexical.relative_to(base)
        current = base
        for part in relative_input.parts:
            current = current / part
            if current.is_symlink():
                return False
        resolved = candidate.resolve(strict=True)
        info = resolved.stat()
        relative = resolved.relative_to(base).as_posix()
    except (OSError, RuntimeError, ValueError):
        return False
    if not stat.S_ISREG(info.st_mode) or not os.access(resolved, os.X_OK) or \
            relative not in PROFILE6_CONTRACT_PATHS:
        return False
    cache = resolved.parent / "CMakeCache.txt"
    if cache.is_symlink() or not cache.is_file():
        return False
    try:
        cache_text = read_bounded(cache, CACHE_BYTE_LIMIT).decode("utf-8", errors="replace")
    except Failure:
        return False
    return all(re.findall(r"(?m)^%s:BOOL=(ON|OFF)$" % setting.split(":", 1)[0], cache_text) == ["OFF"]
               for setting in HEADLESS_CACHE_OFF)


def require_profile6_contract_path(path: str | Path) -> Path:
    if not profile6_contract_path_allowed(path):
        raise ValueError("profile6_interrupt_contract_path")
    candidate = Path(path)
    return (candidate if candidate.is_absolute() else ROOT / candidate).resolve(strict=True)


def semantic_runner_path_allowed(path: str | Path, runner_path: str | Path,
                                 root: Path | None = None) -> bool:
    """Admit only the contract executable beside the already-approved kernel runner."""
    base = ROOT if root is None else Path(root)
    if not runner_path_allowed(runner_path, False, base):
        return False
    runner = Path(runner_path)
    if not runner.is_absolute():
        runner = base / runner
    runner = runner.resolve(strict=True)
    candidate = Path(path)
    if not candidate.is_absolute():
        candidate = base / candidate
    if ".." in candidate.parts:
        return False
    try:
        lexical = Path(os.path.abspath(candidate))
        lexical.relative_to(base.resolve())
        current = base.resolve()
        for part in lexical.relative_to(base.resolve()).parts:
            current = current / part
            if current.is_symlink():
                return False
        resolved = candidate.resolve(strict=True)
        info = resolved.stat()
    except (OSError, RuntimeError, ValueError):
        return False
    return resolved == runner.parent / "sh2_noncontrol_contract" and \
        stat.S_ISREG(info.st_mode) and os.access(resolved, os.X_OK)


def require_semantic_runner_path(path: str | Path, runner_path: str | Path) -> Path:
    if not semantic_runner_path_allowed(path, runner_path):
        raise ValueError("kernel_semantic_runner_path")
    candidate = Path(path)
    return (candidate if candidate.is_absolute() else ROOT / candidate).resolve(strict=True)


def parse_json_line(stdout: bytes, code: str) -> dict[str, object]:
    """Parse one bounded ASCII JSON line from an admitted child."""
    if len(stdout) > RUNNER_LINE_LIMIT or not stdout.endswith(b"\n") or stdout.count(b"\n") != 1:
        raise ValueError(code)
    try:
        line = json.loads(stdout.decode("ascii", errors="strict"))
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise ValueError(code) from error
    if not isinstance(line, dict):
        raise ValueError(code)
    return line


def parse_runner_line(stdout: bytes) -> dict[str, object]:
    """One bounded JSON line from the runner."""
    return parse_json_line(stdout, "first_failure_outcome")


def parse_trace_runner_line(stdout: bytes) -> tuple[dict[str, object], list[int]]:
    line = parse_json_line(stdout, "kernel_trace_malformed")
    if set(line) != set(RUNNER_KEYS) | {"traced_forms"}:
        raise ValueError("kernel_trace_malformed")
    return line, validate_trace_form_ids(line["traced_forms"])


def start_runner(runner: Path, image: Path, trace_forms: bool = False) -> tuple[int, dict[str, object]]:
    """Start the admitted runner once on one image: absolute argv, no shell, own session, deadline."""
    argv = [str(runner), "--profile", str(RECORD_PROFILE), "--image", str(image)]
    if trace_forms:
        argv.append("--trace-forms")
    status, stdout, _ = run_child(argv,
                                  "kernel_runner", timeout=RUNNER_DEADLINE_SECONDS)
    return status, parse_trace_runner_line(stdout)[0] if trace_forms else parse_runner_line(stdout)


def start_semantic_runner(runner: Path) -> dict[str, object]:
    status, stdout, _ = run_child([str(runner), "--report-forms"], "sh2_noncontrol_contract",
                                  timeout=RUNNER_DEADLINE_SECONDS)
    if status != 0:
        raise Failure("kernel_semantic_runner_exit")
    return parse_json_line(stdout, "kernel_semantic_inventory_malformed")


def clear_coverage_report(output: Path) -> Path:
    target = safe_build_leaf(output / "oracle-coverage.json")
    if target.is_symlink():
        raise Failure("kernel_coverage_report_path")
    if target.exists():
        if not target.is_file():
            raise Failure("kernel_coverage_report_path")
        target.unlink()
    return target


def publish_coverage_report(target: Path, report: dict[str, object]) -> None:
    payload = (json.dumps(report, indent=2, sort_keys=True) + "\n").encode("ascii")
    if len(payload) > RUNNER_LINE_LIMIT:
        raise Failure("kernel_coverage_report_size")
    if target.is_symlink() or target.exists():
        raise Failure("kernel_coverage_report_path")
    if not hasattr(os, "O_NOFOLLOW"):
        raise Failure("kernel_coverage_report_path")
    flags = os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW
    try:
        descriptor = os.open(target, flags, 0o600)
        with os.fdopen(descriptor, "wb") as stream:
            stream.write(payload)
            stream.flush()
    except OSError as error:
        target.unlink(missing_ok=True)
        raise Failure("kernel_coverage_report_write") from error


def clear_profile6_proof_report(output: Path) -> Path:
    target = safe_build_leaf(output / "profile6-proof.json")
    if target.is_symlink():
        raise Failure("profile6_proof_report_path")
    if target.exists():
        if not target.is_file():
            raise Failure("profile6_proof_report_path")
        target.unlink()
    return target


def publish_profile6_proof_report(target: Path, report: dict[str, object]) -> None:
    payload = (json.dumps(report, indent=2, sort_keys=True) + "\n").encode("ascii")
    if len(payload) > RUNNER_LINE_LIMIT or target.is_symlink() or target.exists() or \
            not hasattr(os, "O_NOFOLLOW"):
        raise Failure("profile6_proof_report_path")
    try:
        descriptor = os.open(target, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, 0o600)
        with os.fdopen(descriptor, "wb") as stream:
            stream.write(payload)
            stream.flush()
    except OSError as error:
        target.unlink(missing_ok=True)
        raise Failure("profile6_proof_report_write") from error


def validate_profile6_public_result(result: object) -> dict[str, object]:
    """Check the exact bounded public CLI result contract used by both original guests."""
    if not isinstance(result, dict) or set(result) != {
            "schema_version", "profile", "ticks_requested", "ticks_consumed", "instructions",
            "stop_reason", "fault", "cpu", "memory"}:
        raise ValueError("profile6_proof_result_schema")
    for field in ("schema_version", "profile", "ticks_requested", "ticks_consumed", "instructions"):
        if not _is_int(result[field]):
            raise ValueError("profile6_proof_result_integer:" + field)
    if result["schema_version"] != 1 or result["profile"] != RECORD_PROFILE:
        raise ValueError("profile6_proof_result_identity")
    if result["ticks_requested"] != PROFILE6_PROOF_TICK_LIMIT or \
            not 0 < result["ticks_consumed"] <= PROFILE6_PROOF_TICK_LIMIT or \
            not 0 < result["instructions"] <= PROFILE6_PROOF_TICK_LIMIT:
        raise ValueError("profile6_proof_result_ticks")
    if result["stop_reason"] != "waiting_for_interrupt":
        raise ValueError("profile6_proof_result_stop")
    fault = result["fault"]
    if not isinstance(fault, dict) or set(fault) != {"kind", "pc", "opcode", "address"} or \
            not _is_int(fault["kind"]) or fault["kind"] != 0 or \
            any(fault[field] is not None for field in ("pc", "opcode", "address")):
        raise ValueError("profile6_proof_result_fault")
    cpu = result["cpu"]
    if not isinstance(cpu, dict) or set(cpu) != {
            "registers", "pc", "pr", "sr", "gbr", "vbr", "mach", "macl",
            "delay_pending", "delay_target"}:
        raise ValueError("profile6_proof_result_cpu_schema")
    registers = cpu["registers"]
    if not isinstance(registers, list) or len(registers) != 16 or \
            any(not _is_int(value) for value in registers):
        raise ValueError("profile6_proof_result_registers")
    if any(not _is_int(cpu[field]) for field in (
            "pc", "pr", "sr", "gbr", "vbr", "mach", "macl", "delay_pending", "delay_target")):
        raise ValueError("profile6_proof_result_cpu_fields")
    memory = result["memory"]
    if not isinstance(memory, dict) or set(memory) != {"address", "length", "bytes"} or \
            not _is_int(memory["address"]) or not _is_int(memory["length"]) or \
            memory["address"] != PROFILE6_PROOF_RESULT_ADDRESS or \
            memory["length"] != PROFILE6_PROOF_RESULT_WORDS * 4 or \
            not isinstance(memory["bytes"], str) or \
            re.fullmatch(r"[0-9a-f]{%d}" % (PROFILE6_PROOF_RESULT_BYTES * 2), memory["bytes"]) is None:
        raise ValueError("profile6_proof_result_memory")
    return result


def profile6_memory_words(result: dict[str, object]) -> list[int]:
    validated = validate_profile6_public_result(result)
    memory = validated["memory"]
    assert isinstance(memory, dict)
    raw = bytes.fromhex(str(memory["bytes"]))
    return list(struct.unpack(">" + "I" * PROFILE6_PROOF_RESULT_WORDS, raw))


def check_profile6_assembly_result(result: object, expected: dict[str, object]) -> list[int]:
    validated = validate_profile6_public_result(result)
    observed = profile6_memory_words(validated)
    expected_words = expected.get("words")
    if not isinstance(expected_words, dict):
        raise ValueError("profile6_proof_words_malformed")
    for index, label in enumerate(PROFILE6_PROOF_WORD_ORDER):
        wanted = profile6_hex(expected_words.get(label), "profile6_proof_words_malformed")
        if observed[index] != wanted:
            raise ValueError("profile6_proof_assembly_word:" + label)
    expected_cpu = expected.get("final_cpu")
    cpu = validated["cpu"]
    assert isinstance(expected_cpu, dict) and isinstance(cpu, dict)
    actual_fields = {"pc": cpu["pc"], "sr": cpu["sr"], "r15": cpu["registers"][15],
                     "vbr": cpu["vbr"], "delay_pending": cpu["delay_pending"],
                     "delay_target": cpu["delay_target"]}
    for name, actual in actual_fields.items():
        wanted = profile6_hex(expected_cpu[name], "profile6_proof_cpu_expectation_malformed") \
            if name in ("pc", "sr", "r15", "vbr") else expected_cpu[name]
        if actual != wanted:
            raise ValueError("profile6_proof_cpu_field:" + name)
    return observed


def check_profile6_c_result(result: object, expected_words: object) -> list[str]:
    validated = validate_profile6_public_result(result)
    if not isinstance(expected_words, list) or len(expected_words) != PROFILE6_PROOF_RESULT_WORDS or \
            any(not isinstance(word, str) or re.fullmatch(r"[0-9a-f]{8}", word) is None
                for word in expected_words):
        raise ValueError("profile6_proof_c_expectation_malformed")
    actual = [format(value, "08x") for value in profile6_memory_words(validated)]
    for index, (observed, wanted) in enumerate(zip(actual, expected_words)):
        if observed != wanted:
            raise ValueError("profile6_proof_c_word:" + str(index))
    return actual


def profile6_public_run_identity(name: str, runner_sha256: str, image_sha256: str) -> str:
    identity = {"guest": name, "runner_sha256": runner_sha256, "image_sha256": image_sha256,
                "load_address": IMAGE_BASE, "ticks": PROFILE6_PROOF_TICK_LIMIT,
                "memory_address": PROFILE6_PROOF_RESULT_ADDRESS,
                "memory_length": PROFILE6_PROOF_RESULT_BYTES}
    canonical = json.dumps(identity, sort_keys=True, separators=(",", ":"), ensure_ascii=True)
    return hashlib.sha256(canonical.encode("ascii")).hexdigest()


def start_profile6_public_runner(runner: Path, image: Path) -> dict[str, object]:
    argv = [str(runner), "--image", str(image), "--ticks", str(PROFILE6_PROOF_TICK_LIMIT),
            "--memory", "0x06020000:68"]
    status, stdout, stderr = run_child(argv, "profile6_public_runner", timeout=PROFILE6_PROOF_CHILD_SECONDS)
    if status != 0 or stderr:
        raise Failure("profile6_proof_runner_exit")
    try:
        return validate_profile6_public_result(parse_json_line(stdout, "profile6_proof_runner_record"))
    except ValueError as error:
        raise Failure(str(error)) from error


def compare_batch_and_trace(name: str, batch: dict[str, object], batch_status: int,
                            traced: dict[str, object], trace_status: int,
                            expected_words: object) -> list[int]:
    check_current_result(name, batch, batch_status, expected_words)
    check_current_result(name, traced, trace_status, expected_words)
    if runner_outcome(name, batch, batch_status) != runner_outcome(name, traced, trace_status):
        raise ValueError("kernel_trace_batch_mismatch")
    form_ids = validate_trace_form_ids(traced.get("traced_forms"))
    if not form_ids:
        raise ValueError("kernel_trace_empty")
    return form_ids


def fresh_outcomes(runner: Path, built: dict[str, dict[str, object]]) -> dict[str, dict[str, object]]:
    outcomes: dict[str, dict[str, object]] = {}
    for kernel in KERNELS:
        status, line = start_runner(runner, Path(str(built[kernel]["image_path"])))
        if line.get("profile") != RECORD_PROFILE:
            raise ValueError("first_failure_outcome")
        outcomes[kernel] = runner_outcome(kernel, line, status)
    return outcomes


def validated_result_words(value: object, code: str) -> list[str]:
    if not isinstance(value, list) or len(value) != RESULT_WORDS or \
            not all(isinstance(word, str) and re.fullmatch(r"[0-9a-f]{8}", word) for word in value):
        raise ValueError(code)
    return value


def check_current_result(name: str, outcome: dict[str, object], runner_exit_status: int,
                         expected_words: object) -> None:
    """Require a complete profile-6 guest result and an exact host-derived vector."""
    expected = validated_result_words(expected_words, "kernel_result_vector_malformed")
    try:
        runner_outcome(name, outcome, runner_exit_status)
    except ValueError as error:
        raise ValueError("kernel_result_malformed") from error
    if runner_exit_status != 0:
        raise ValueError("kernel_runner_exit")
    if outcome["profile"] != RECORD_PROFILE:
        raise ValueError("kernel_profile_mismatch")
    if outcome["load_status"] != 0:
        raise ValueError("kernel_load_refused")
    if outcome["stop_reason"] == 3:
        raise ValueError("kernel_guest_fault")
    if outcome["stop_reason"] != 2:
        raise ValueError("kernel_incomplete_or_cap_stop")
    if outcome["fault_kind"] != 0 or any(
            outcome[key] != 0 for key in ("fault_pc_valid", "fault_opcode_valid", "fault_address_valid")) or \
            any(outcome[key] is not None for key in ("fault_pc", "fault_opcode", "fault_address")):
        raise ValueError("kernel_guest_fault")
    actual = validated_result_words(outcome["results"], "kernel_result_malformed")
    if actual != expected:
        raise ValueError("kernel_result_mismatch")



def mode_host_only(args: argparse.Namespace, output: Path) -> str:
    host_cc = check_host_cc(args.host_cc)
    vectors_path = confined_data_path(args.vectors, DEFAULT_VECTORS, must_exist=True)
    vectors = load_json(vectors_path, "vectors_unreadable")
    compared = 0
    all_words = parallel_host_words(ALL_KERNELS, output, host_cc)
    for kernel in ALL_KERNELS:
        words = all_words[kernel]
        print("kernel=%s words=%d" % (kernel, len(words)))
        if check_vectors(kernel, words, vectors):
            compared += 1
        else:
            print("no-vector kernel=%s" % kernel)
    return "build_sh2_kernels: pass host kernels=%d compared=%d" % (len(ALL_KERNELS), compared)


def build_twice(kernel: str, output: Path, tools: Toolset) -> dict[str, object]:
    first = build_kernel(kernel, output, tools)
    repeat = build_kernel(kernel, output / "repeat", tools)
    if first["image_sha256"] != repeat["image_sha256"]:
        raise Failure("image_not_reproducible:" + kernel)
    return first


def profile6_hex(value: object, code: str) -> int:
    if not isinstance(value, str) or re.fullmatch(r"0x[0-9a-f]{8}", value) is None:
        raise Failure(code)
    return int(value, 16)


def load_profile6_proof_expectations() -> dict[str, object]:
    """Load the fixed, independently authored exception words and source layout."""
    expected = load_json(PROFILE6_PROOF_EXPECTED, "profile6_proof_expectations_unreadable")
    required = {"schema_version", "guest_source", "guest_source_sha256", "source_references",
                "layout", "word_order", "words", "final_cpu"}
    if set(expected) != required or expected.get("schema_version") != 1 or \
            expected.get("guest_source") != "tests/fixtures/profile6-exception/program.s":
        raise Failure("profile6_proof_expectations_malformed")
    digest = expected.get("guest_source_sha256")
    if not isinstance(digest, str) or HEX64.fullmatch(digest) is None or \
            source_digest(PROFILE6_PROOF_SOURCE) != digest:
        raise Failure("profile6_proof_source_digest")
    references = expected.get("source_references")
    if not isinstance(references, dict) or set(references) != PROFILE6_PROOF_SOURCE_REFERENCE_KEYS or \
            any(not isinstance(key, str) or not isinstance(value, str) or not value
                for key, value in references.items()):
        raise Failure("profile6_proof_source_references")
    layout = expected.get("layout")
    if not isinstance(layout, dict) or set(layout) != set(PROFILE6_PROOF_SYMBOLS):
        raise Failure("profile6_proof_layout_malformed")
    for name, value in layout.items():
        profile6_hex(value, "profile6_proof_layout_malformed")
    word_order = expected.get("word_order")
    words = expected.get("words")
    if word_order != list(PROFILE6_PROOF_WORD_ORDER) or not isinstance(words, dict) or \
            set(words) != set(PROFILE6_PROOF_WORD_ORDER):
        raise Failure("profile6_proof_words_malformed")
    for value in words.values():
        profile6_hex(value, "profile6_proof_words_malformed")
    final_cpu = expected.get("final_cpu")
    if not isinstance(final_cpu, dict) or set(final_cpu) != {
            "pc", "sr", "r15", "vbr", "delay_pending", "delay_target"}:
        raise Failure("profile6_proof_cpu_expectation_malformed")
    for name in ("pc", "sr", "r15", "vbr"):
        profile6_hex(final_cpu[name], "profile6_proof_cpu_expectation_malformed")
    for name in ("delay_pending", "delay_target"):
        if not _is_int(final_cpu[name]):
            raise Failure("profile6_proof_cpu_expectation_malformed")
    return expected


def parse_profile6_elf_symbols(text: str) -> dict[str, int]:
    symbols: dict[str, int] = {}
    for line in text.splitlines():
        fields = line.split()
        if len(fields) >= 5 and re.fullmatch(r"[0-9a-fA-F]+", fields[0]) and ".text" in fields:
            name = fields[-1]
            if name in PROFILE6_PROOF_SYMBOLS:
                if name in symbols:
                    raise Failure("profile6_proof_symbol_duplicate:" + name)
                symbols[name] = int(fields[0], 16)
    if set(symbols) != set(PROFILE6_PROOF_SYMBOLS):
        raise Failure("profile6_proof_symbols_missing")
    return symbols


def check_profile6_vector_image(image: bytes, symbols: dict[str, int]) -> None:
    """Check VBR's three entries against the corresponding linked handler symbols."""
    vector_base = symbols["__vector_base"] - IMAGE_BASE
    expected = ((0x10, "_general_illegal_handler"), (0x18, "_slot_illegal_handler"),
                (0x80, "_trap_handler"))
    for offset, handler in expected:
        position = vector_base + offset
        if position < 0 or position + 4 > len(image):
            raise Failure("profile6_proof_vector_layout")
        actual = struct.unpack_from(">I", image, position)[0]
        if actual != symbols[handler]:
            raise Failure("profile6_proof_vector_link_mismatch:" + handler)


def build_profile6_assembly(output: Path, tools: Toolset,
                            expected: dict[str, object]) -> dict[str, object]:
    """Assemble and link the original guest without executing it."""
    safe_build_directory(output)
    object_path = safe_build_leaf(output / "profile6-exception.o")
    elf_path = safe_build_leaf(output / "profile6-exception.elf")
    image_path = safe_build_leaf(output / "profile6-exception.bin")
    driver = [str(tools.paths["xgcc"]), "-B" + str(tools.gcc_root) + "/"]
    run_tool(driver + ["-m2", "-mb", "-c", "tests/fixtures/profile6-exception/program.s",
                       "-o", str(object_path)], "profile6_guest_assembler")
    run_tool([str(tools.paths["ld-new"]), "-T", str(LINKER)] + LINK_FLAGS + [
        "-o", str(elf_path), str(object_path)], "profile6_guest_linker")
    run_tool([str(tools.paths["objcopy"]), "-O", "binary", str(elf_path), str(image_path)],
             "profile6_guest_objcopy")
    header = run_tool([str(tools.paths["objdump"]), "-f", str(elf_path)],
                      "profile6_guest_objdump").decode("utf-8", "replace")
    sections = run_tool([str(tools.paths["objdump"]), "-h", str(elf_path)],
                        "profile6_guest_objdump").decode("utf-8", "replace")
    symbol_text = run_tool([str(tools.paths["objdump"]), "-t", str(elf_path)],
                           "profile6_guest_objdump").decode("utf-8", "replace")
    if re.search(r"file format (\S+)", header) is None or \
            re.search(r"file format (\S+)", header).group(1) != "elf32-sh":
        raise Failure("profile6_proof_elf_not_big_endian_sh")
    if re.search(r"architecture:\s+sh2\b", header) is None:
        raise Failure("profile6_proof_elf_not_sh2")
    if re.search(r"start address 0x0*" + format(IMAGE_BASE, "x") + r"\b", header) is None:
        raise Failure("profile6_proof_elf_entry")
    check_sections(parse_sections(sections))
    symbols = parse_profile6_elf_symbols(symbol_text)
    expected_layout = expected["layout"]
    assert isinstance(expected_layout, dict)
    for name, value in expected_layout.items():
        if symbols[name] != profile6_hex(value, "profile6_proof_layout_malformed"):
            raise Failure("profile6_proof_layout_mismatch:" + name)
    data = read_bounded(image_path, IMAGE_LINKER_MAX_BYTES)
    check_image_size(len(data))
    check_profile6_vector_image(data, symbols)
    return {"image_bytes": len(data), "image_sha256": sha256_bytes(data),
            "image_path": image_path, "symbols": symbols}


def build_profile6_assembly_twice(output: Path, tools: Toolset,
                                  expected: dict[str, object]) -> dict[str, object]:
    first = build_profile6_assembly(output / "assembly", tools, expected)
    repeat = build_profile6_assembly(output / "assembly-repeat", tools, expected)
    if first["image_sha256"] != repeat["image_sha256"] or \
            first["image_bytes"] != repeat["image_bytes"]:
        raise Failure("profile6_proof_image_not_reproducible")
    return first


def build_compiled_guest(output: Path, tools: Toolset) -> dict[str, object]:
    """Compile and link the additive compiled-C guest.

    This is a guest, not a comparison kernel: it is linked with crt0.S and
    libgcc.a and bounded by the 65,536 B direct-load image cap, not the 4,096 B
    kernel-proof cap (which is not raised)."""
    safe_build_directory(output)
    driver = [str(tools.paths["xgcc"]), "-B" + str(tools.gcc_root) + "/"]
    guest_object = safe_build_leaf(output / "profile6_interrupt_c.o")
    crt0_object = safe_build_leaf(output / "crt0.o")
    elf_path = safe_build_leaf(output / "profile6_interrupt_c.elf")
    image_path = safe_build_leaf(output / "profile6_interrupt_c.bin")
    compile_guest = driver + COMPILE_FLAGS + ["-Itests/kernels", "-c",
                                              "tests/kernels/profile6_interrupt.c",
                                              "-o", str(guest_object)]
    run_tool(compile_guest, "profile6_interrupt_c_xgcc")
    run_tool(driver + ["-m2", "-mb", "-c", "tests/kernels/crt0.S", "-o", str(crt0_object)],
             "profile6_interrupt_c_crt0")
    link = [str(tools.paths["ld-new"]), "-T", str(LINKER)] + LINK_FLAGS + [
        "-o", str(elf_path), str(crt0_object), str(guest_object), str(tools.paths["libgcc.a"])]
    run_tool(link, "profile6_interrupt_c_ld")
    run_tool([str(tools.paths["objcopy"]), "-O", "binary", str(elf_path), str(image_path)],
             "profile6_interrupt_c_objcopy")
    header = run_tool([str(tools.paths["objdump"]), "-f", str(elf_path)],
                      "profile6_interrupt_c_objdump").decode("utf-8", "replace")
    sections = run_tool([str(tools.paths["objdump"]), "-h", str(elf_path)],
                        "profile6_interrupt_c_objdump").decode("utf-8", "replace")
    if re.search(r"file format (\S+)", header) is None or \
            re.search(r"file format (\S+)", header).group(1) != "elf32-sh":
        raise Failure("profile6_interrupt_c_elf_not_big_endian_sh")
    if re.search(r"architecture:\s+sh2\b", header) is None:
        raise Failure("profile6_interrupt_c_elf_not_sh2")
    if re.search(r"start address 0x0*" + format(IMAGE_BASE, "x") + r"\b", header) is None:
        raise Failure("profile6_interrupt_c_elf_entry")
    check_sections(parse_sections(sections))
    data = read_bounded(image_path, IMAGE_LINKER_MAX_BYTES)
    if len(data) == 0 or len(data) % 2 != 0 or len(data) > IMAGE_LINKER_MAX_BYTES:
        raise Failure("profile6_interrupt_c_image_size")
    return {"image_bytes": len(data), "image_sha256": sha256_bytes(data),
            "image_path": image_path}


def parse_profile6_interrupt_elf_symbols(text: str) -> dict[str, int]:
    """Collect every named .text symbol; the expected layout names are checked against it."""
    symbols: dict[str, int] = {}
    for line in text.splitlines():
        fields = line.split()
        if len(fields) >= 5 and re.fullmatch(r"[0-9a-fA-F]+", fields[0]) and ".text" in fields:
            name = fields[-1]
            if re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", name) is None:
                continue
            if name in symbols:
                raise Failure("profile6_interrupt_symbol_duplicate:" + name)
            symbols[name] = int(fields[0], 16)
    if not PROFILE6_INTERRUPT_REQUIRED_SYMBOLS <= set(symbols):
        raise Failure("profile6_interrupt_symbols_missing")
    return symbols


def check_profile6_interrupt_vector_image(image: bytes, symbols: dict[str, int]) -> None:
    """Check the four modeled vector entries against the linked handler symbols.

    __vector_base is the table start for vector 0x40, so vector n's entry is at
    __vector_base + 4 * (n - 0x40)."""
    vector_base = symbols["__vector_base"] - IMAGE_BASE
    for vector, handler in PROFILE6_INTERRUPT_VECTORS:
        position = vector_base + 4 * (vector - 0x40)
        if position < 0 or position + 4 > len(image):
            raise Failure("profile6_interrupt_vector_layout")
        actual = struct.unpack_from(">I", image, position)[0]
        if actual != symbols[handler]:
            raise Failure("profile6_interrupt_vector_link_mismatch:" + handler)


def build_profile6_interrupt_assembly(output: Path, tools: Toolset,
                                      expected: dict[str, object]) -> dict[str, object]:
    """Assemble and link the original interrupt guest without executing it."""
    safe_build_directory(output)
    object_path = safe_build_leaf(output / "profile6-interrupt.o")
    elf_path = safe_build_leaf(output / "profile6-interrupt.elf")
    image_path = safe_build_leaf(output / "profile6-interrupt.bin")
    driver = [str(tools.paths["xgcc"]), "-B" + str(tools.gcc_root) + "/"]
    run_tool(driver + ["-m2", "-mb", "-c", "tests/fixtures/profile6-interrupt/program.s",
                       "-o", str(object_path)], "profile6_interrupt_assembler")
    run_tool([str(tools.paths["ld-new"]), "-T", str(LINKER)] + LINK_FLAGS + [
        "-o", str(elf_path), str(object_path)], "profile6_interrupt_linker")
    run_tool([str(tools.paths["objcopy"]), "-O", "binary", str(elf_path), str(image_path)],
             "profile6_interrupt_objcopy")
    header = run_tool([str(tools.paths["objdump"]), "-f", str(elf_path)],
                      "profile6_interrupt_objdump").decode("utf-8", "replace")
    sections = run_tool([str(tools.paths["objdump"]), "-h", str(elf_path)],
                        "profile6_interrupt_objdump").decode("utf-8", "replace")
    symbol_text = run_tool([str(tools.paths["objdump"]), "-t", str(elf_path)],
                           "profile6_interrupt_objdump").decode("utf-8", "replace")
    if re.search(r"file format (\S+)", header) is None or \
            re.search(r"file format (\S+)", header).group(1) != "elf32-sh":
        raise Failure("profile6_interrupt_elf_not_big_endian_sh")
    if re.search(r"architecture:\s+sh2\b", header) is None:
        raise Failure("profile6_interrupt_elf_not_sh2")
    if re.search(r"start address 0x0*" + format(IMAGE_BASE, "x") + r"\b", header) is None:
        raise Failure("profile6_interrupt_elf_entry")
    check_sections(parse_sections(sections))
    symbols = parse_profile6_interrupt_elf_symbols(symbol_text)
    expected_layout = expected["layout"]
    assert isinstance(expected_layout, dict)
    for name, value in expected_layout.items():
        if name not in symbols:
            raise Failure("profile6_interrupt_layout_missing:" + name)
        if symbols[name] != profile6_hex(value, "profile6_interrupt_layout_malformed"):
            raise Failure("profile6_interrupt_layout_mismatch:" + name)
    data = read_bounded(image_path, IMAGE_LINKER_MAX_BYTES)
    check_image_size(len(data))
    check_profile6_interrupt_vector_image(data, symbols)
    return {"image_bytes": len(data), "image_sha256": sha256_bytes(data),
            "image_path": image_path, "symbols": symbols}


def build_profile6_interrupt_assembly_twice(output: Path, tools: Toolset,
                                            expected: dict[str, object]) -> dict[str, object]:
    first = build_profile6_interrupt_assembly(output / "assembly", tools, expected)
    repeat = build_profile6_interrupt_assembly(output / "assembly-repeat", tools, expected)
    if first["image_sha256"] != repeat["image_sha256"] or \
            first["image_bytes"] != repeat["image_bytes"]:
        raise Failure("profile6_interrupt_image_not_reproducible")
    return first


def load_profile6_interrupt_expectations() -> dict[str, object]:
    """Load and validate the interrupt fixture's pinned layout, words and optional result record."""
    expected = load_json(PROFILE6_INTERRUPT_EXPECTED, "profile6_interrupt_expectations_unreadable")
    keys = set(expected)
    allowed = PROFILE6_INTERRUPT_REQUIRED_KEYS | PROFILE6_INTERRUPT_OPTIONAL_KEYS
    if not PROFILE6_INTERRUPT_REQUIRED_KEYS <= keys or not keys <= allowed:
        raise Failure("profile6_interrupt_expectations_malformed")
    if expected.get("schema_version") != 1 or \
            expected.get("guest_source") != "tests/fixtures/profile6-interrupt/program.s":
        raise Failure("profile6_interrupt_expectations_malformed")
    digest = expected.get("guest_source_sha256")
    if not isinstance(digest, str) or HEX64.fullmatch(digest) is None or \
            source_digest(PROFILE6_INTERRUPT_SOURCE) != digest:
        raise Failure("profile6_interrupt_source_digest")
    references = expected.get("source_references")
    if not isinstance(references, dict) or not references or any(
            not isinstance(key, str) or not key or not isinstance(value, str) or not value
            for key, value in references.items()):
        raise Failure("profile6_interrupt_source_references")
    layout = expected.get("layout")
    if not isinstance(layout, dict) or not layout or \
            any(not isinstance(name, str) or not name for name in layout):
        raise Failure("profile6_interrupt_layout_malformed")
    for value in layout.values():
        profile6_hex(value, "profile6_interrupt_layout_malformed")
    if expected.get("word_order") != list(PROFILE6_INTERRUPT_WORD_ORDER):
        raise Failure("profile6_interrupt_words_malformed")
    words = expected.get("words")
    if not isinstance(words, dict) or not words or \
            not set(words) <= set(PROFILE6_INTERRUPT_WORD_ORDER):
        raise Failure("profile6_interrupt_words_malformed")
    for value in words.values():
        profile6_hex(value, "profile6_interrupt_words_malformed")
    if "final_cpu" in expected:
        final_cpu = expected["final_cpu"]
        if not isinstance(final_cpu, dict) or set(final_cpu) != {
                "pc", "sr", "r15", "vbr", "delay_pending", "delay_target"}:
            raise Failure("profile6_interrupt_cpu_expectation_malformed")
        for name in ("pc", "sr", "r15", "vbr"):
            profile6_hex(final_cpu[name], "profile6_interrupt_cpu_expectation_malformed")
        for name in ("delay_pending", "delay_target"):
            if not _is_int(final_cpu[name]):
                raise Failure("profile6_interrupt_cpu_expectation_malformed")
    if "work" in expected:
        work = expected["work"]
        if not isinstance(work, dict) or set(work) != {
                "raised", "accepted", "sleep_ticks", "last_line", "last_tick_in_line",
                "ims", "ist"}:
            raise Failure("profile6_interrupt_work_expectation_malformed")
        for name in ("raised", "accepted"):
            values = work[name]
            if not isinstance(values, list) or len(values) != 4 or \
                    any(not _is_int(value) or value < 0 for value in values):
                raise Failure("profile6_interrupt_work_expectation_malformed")
        for name in ("sleep_ticks", "last_line", "last_tick_in_line", "ims", "ist"):
            if not _is_int(work[name]) or work[name] < 0:
                raise Failure("profile6_interrupt_work_expectation_malformed")
    if "contract" in expected:
        contract = expected["contract"]
        if not isinstance(contract, dict) or set(contract) != {
                "stop_reason", "total_ticks", "total_instructions"} or \
                any(not _is_int(contract[name]) for name in contract):
            raise Failure("profile6_interrupt_contract_expectation_malformed")
    if "runner" in expected:
        runner = expected["runner"]
        if not isinstance(runner, dict) or set(runner) != {
                "ticks", "memory_address", "memory_length", "words"}:
            raise Failure("profile6_interrupt_runner_expectation_malformed")
        if not _is_int(runner["ticks"]) or not 0 < runner["ticks"] < PROFILE6_PROOF_TICK_LIMIT:
            raise Failure("profile6_interrupt_runner_ticks")
        profile6_hex(runner["memory_address"], "profile6_interrupt_runner_expectation_malformed")
        length = runner["memory_length"]
        if not _is_int(length) or length <= 0 or length % 4 != 0 or length > 4096:
            raise Failure("profile6_interrupt_runner_expectation_malformed")
        runner_words = runner["words"]
        if not isinstance(runner_words, list) or len(runner_words) != length // 4:
            raise Failure("profile6_interrupt_runner_expectation_malformed")
        for value in runner_words:
            profile6_hex(value, "profile6_interrupt_runner_expectation_malformed")
    return expected


def validate_profile6_interrupt_contract_result(result: object) -> dict[str, object]:
    """Check the exact one-line public-API contract record."""
    fields = {"schema_version", "profile", "stop_reason", "fault_kind", "total_ticks",
              "total_instructions", "calls", "budget", "words", "raised", "accepted",
              "sleep_ticks", "last_line", "last_tick_in_line", "ims", "ist", "cpu"}
    if not isinstance(result, dict) or set(result) != fields:
        raise ValueError("profile6_interrupt_result_schema")
    for field in ("schema_version", "profile", "stop_reason", "fault_kind", "total_ticks",
                  "total_instructions", "calls", "budget", "sleep_ticks", "last_line",
                  "last_tick_in_line", "ims", "ist"):
        if not _is_int(result[field]):
            raise ValueError("profile6_interrupt_result_integer:" + field)
    if result["schema_version"] != 1 or result["profile"] != 6:
        raise ValueError("profile6_interrupt_result_identity")
    if result["budget"] != PROFILE6_INTERRUPT_ADVANCE_BUDGET:
        raise ValueError("profile6_interrupt_result_budget")
    if result["fault_kind"] != 0:
        raise ValueError("profile6_interrupt_result_fault")
    words = result["words"]
    if not isinstance(words, list) or len(words) != PROFILE6_INTERRUPT_RESULT_WORDS or \
            any(not isinstance(word, str) or re.fullmatch(r"[0-9a-f]{8}", word) is None
                for word in words):
        raise ValueError("profile6_interrupt_result_words")
    for name in ("raised", "accepted"):
        values = result[name]
        if not isinstance(values, list) or len(values) != 4 or \
                any(not _is_int(value) or value < 0 for value in values):
            raise ValueError("profile6_interrupt_result_work")
    cpu = result["cpu"]
    if not isinstance(cpu, dict) or set(cpu) != {
            "pc", "sr", "r15", "vbr", "delay_pending", "delay_target"} or \
            any(not _is_int(value) for value in cpu.values()):
        raise ValueError("profile6_interrupt_result_cpu")
    return result


def check_profile6_interrupt_result(result: object, expected: dict[str, object]) -> None:
    """Check the tracer marker/one-wake slice, or the full two-frame record when pinned."""
    validated = validate_profile6_interrupt_contract_result(result)
    if validated["stop_reason"] not in (0, 2):
        raise ValueError("profile6_interrupt_result_stop")
    words = validated["words"]
    assert isinstance(words, list)
    expected_words = expected["words"]
    assert isinstance(expected_words, dict)
    for label, value in expected_words.items():
        wanted = format(profile6_hex(value, "profile6_interrupt_words_malformed"), "08x")
        if words[PROFILE6_INTERRUPT_WORD_ORDER.index(label)] != wanted:
            raise ValueError("profile6_interrupt_word:" + label)
    accepted = validated["accepted"]
    assert isinstance(accepted, list)
    if accepted[2] < 1:
        raise ValueError("profile6_interrupt_no_hblank_wake")
    if "final_cpu" not in expected:
        return
    if validated["stop_reason"] != 2:
        raise ValueError("profile6_interrupt_result_stop")
    if set(expected_words) != set(PROFILE6_INTERRUPT_WORD_ORDER):
        raise ValueError("profile6_interrupt_words_incomplete")
    work = expected["work"]
    assert isinstance(work, dict)
    for name in ("raised", "accepted"):
        if validated[name] != work[name]:
            raise ValueError("profile6_interrupt_work:" + name)
    for name in ("sleep_ticks", "last_line", "last_tick_in_line", "ims", "ist"):
        if validated[name] != work[name]:
            raise ValueError("profile6_interrupt_work:" + name)
    cpu = expected["final_cpu"]
    assert isinstance(cpu, dict)
    for name in ("pc", "sr", "r15", "vbr"):
        if validated["cpu"][name] != profile6_hex(cpu[name], "profile6_interrupt_cpu_expectation_malformed"):
            raise ValueError("profile6_interrupt_cpu:" + name)
    for name in ("delay_pending", "delay_target"):
        if validated["cpu"][name] != cpu[name]:
            raise ValueError("profile6_interrupt_cpu:" + name)
    contract = expected["contract"]
    assert isinstance(contract, dict)
    for name in ("stop_reason", "total_ticks", "total_instructions"):
        if validated[name] != contract[name]:
            raise ValueError("profile6_interrupt_contract:" + name)
    accepted_total = sum(accepted)
    if validated["total_ticks"] != validated["total_instructions"] + accepted_total + \
            validated["sleep_ticks"]:
        raise ValueError("profile6_interrupt_partition")


def validate_profile6_interrupt_runner_result(result: object, ticks: int) -> dict[str, object]:
    """Check the bounded public-runner fragment record."""
    fields = {"schema_version", "profile", "ticks_requested", "ticks_consumed", "instructions",
              "stop_reason", "fault", "cpu", "memory"}
    if not isinstance(result, dict) or set(result) != fields:
        raise ValueError("profile6_interrupt_runner_schema")
    if not _is_int(result["schema_version"]) or result["schema_version"] != 1 or \
            result["profile"] != 6:
        raise ValueError("profile6_interrupt_runner_identity")
    if result["ticks_requested"] != ticks or not _is_int(result["ticks_consumed"]) or \
            not 0 < result["ticks_consumed"] <= ticks or not _is_int(result["instructions"]):
        raise ValueError("profile6_interrupt_runner_ticks")
    if result["stop_reason"] != "budget_exhausted":
        raise ValueError("profile6_interrupt_runner_stop")
    fault = result["fault"]
    if not isinstance(fault, dict) or set(fault) != {"kind", "pc", "opcode", "address"} or \
            fault["kind"] != 0 or any(fault[field] is not None for field in ("pc", "opcode", "address")):
        raise ValueError("profile6_interrupt_runner_fault")
    memory = result["memory"]
    if not isinstance(memory, dict) or set(memory) != {"address", "length", "bytes"} or \
            memory["address"] != PROFILE6_INTERRUPT_RESULT_ADDRESS or \
            memory["length"] != 16 or not isinstance(memory["bytes"], str) or \
            re.fullmatch(r"[0-9a-f]{32}", memory["bytes"]) is None:
        raise ValueError("profile6_interrupt_runner_memory")
    return result


def check_profile6_interrupt_runner_result(result: object, expected: dict[str, object]) -> None:
    runner = expected["runner"]
    assert isinstance(runner, dict)
    validated = validate_profile6_interrupt_runner_result(result, int(runner["ticks"]))
    memory = validated["memory"]
    assert isinstance(memory, dict)
    raw = bytes.fromhex(str(memory["bytes"]))
    runner_words = runner["words"]
    assert isinstance(runner_words, list)
    for index, wanted in enumerate(runner_words):
        observed = struct.unpack_from(">I", raw, 4 * index)[0]
        if observed != profile6_hex(wanted, "profile6_interrupt_runner_expectation_malformed"):
            raise ValueError("profile6_interrupt_runner_word:" + str(index))


def start_profile6_interrupt_contract(contract: Path, image: Path) -> dict[str, object]:
    argv = [str(contract), str(image)]
    status, stdout, stderr = run_child(argv, "profile6_interrupt_contract",
                                       timeout=PROFILE6_INTERRUPT_CHILD_SECONDS)
    if status != 0 or stderr:
        raise Failure("profile6_interrupt_contract_exit")
    try:
        return validate_profile6_interrupt_contract_result(
            parse_json_line(stdout, "profile6_interrupt_contract_record"))
    except ValueError as error:
        raise Failure(str(error)) from error


def start_profile6_interrupt_runner(runner: Path, image: Path, ticks: int) -> dict[str, object]:
    argv = [str(runner), "--image", str(image), "--ticks", str(ticks),
            "--memory", "0x06020000:16"]
    status, stdout, stderr = run_child(argv, "profile6_interrupt_public_runner",
                                       timeout=PROFILE6_INTERRUPT_CHILD_SECONDS)
    if status != 0 or stderr:
        raise Failure("profile6_interrupt_runner_exit")
    try:
        return validate_profile6_interrupt_runner_result(
            parse_json_line(stdout, "profile6_interrupt_runner_record"), ticks)
    except ValueError as error:
        raise Failure(str(error)) from error


def mode_profile6_interrupt(args: argparse.Namespace, output: Path) -> str:
    """Assemble the original guest twice, run the public C contract and one runner fragment."""
    global CHILD_WALL_DEADLINE
    report_target = safe_build_leaf(output / "profile6-interrupt.json")
    if report_target.is_symlink() or (report_target.exists() and not report_target.is_file()):
        raise Failure("profile6_interrupt_report_path")
    report_target.unlink(missing_ok=True)
    provenance = load_json(DEFAULT_PROVENANCE, "provenance_unreadable")
    expected = load_profile6_interrupt_expectations()
    tools = admit(DEFAULT_GCC_ROOT, provenance)
    # The host compiler is validated for command-line parity but not used: this
    # guest is assembled only with the pinned sh-elf toolchain.
    check_host_cc(args.host_cc)
    assembly_image = build_profile6_interrupt_assembly_twice(output, tools, expected)
    contract = args.contract_path
    contract_identity = measure(contract, "profile6_interrupt_contract")
    image_path = Path(str(assembly_image["image_path"]))
    prior_deadline = CHILD_WALL_DEADLINE
    CHILD_WALL_DEADLINE = time.monotonic() + PROFILE6_INTERRUPT_CHILD_SECONDS
    try:
        contract_result = start_profile6_interrupt_contract(contract, image_path)
        runner_result = None
        runner_identity = None
        if args.public_runner_path is not None and "runner" in expected:
            runner_identity = measure(args.public_runner_path, "profile6_interrupt_public_runner")
            runner_result = start_profile6_interrupt_runner(
                args.public_runner_path, image_path, int(expected["runner"]["ticks"]))
    finally:
        CHILD_WALL_DEADLINE = prior_deadline
    try:
        check_profile6_interrupt_result(contract_result, expected)
        if runner_result is not None:
            check_profile6_interrupt_runner_result(runner_result, expected)
    except ValueError as error:
        raise Failure(str(error)) from error

    # Additive compiled-C oracle. The assembly guest stays the required
    # deliverable: an unsupported interrupt_handler or a build/link/run failure
    # records a skipped-additive status instead of failing the assembly proof.
    additive: dict[str, object] = {"status": "skipped-additive", "reason": "not_attempted"}
    try:
        compiled = build_compiled_guest(output / "compiled-guest", tools)
        prior_deadline = CHILD_WALL_DEADLINE
        CHILD_WALL_DEADLINE = time.monotonic() + PROFILE6_INTERRUPT_CHILD_SECONDS
        try:
            compiled_result = start_profile6_interrupt_contract(
                contract, Path(str(compiled["image_path"])))
        finally:
            CHILD_WALL_DEADLINE = prior_deadline
    except (Failure, Incomplete, OSError) as error:
        additive = {"status": "skipped-additive",
                    "reason": str(error) if str(error) else type(error).__name__}
    else:
        assembly_words = contract_result["words"]
        compiled_words = compiled_result["words"]
        assert isinstance(assembly_words, list) and isinstance(compiled_words, list)
        for index, label in ((0, "hblank"), (1, "vblank_out"), (2, "timer0")):
            if compiled_words[index] != assembly_words[index]:
                raise Failure("profile6_interrupt_additive_counter:" + label)
        if compiled_words[3] == assembly_words[3]:
            raise Failure("profile6_interrupt_additive_marker_not_distinct")
        additive = {
            "status": "pass",
            "source": "tests/kernels/profile6_interrupt.c",
            "source_sha256": source_digest(ROOT / "tests/kernels/profile6_interrupt.c"),
            "image": Path(str(compiled["image_path"])).relative_to(ROOT).as_posix(),
            "image_bytes": compiled["image_bytes"],
            "image_sha256": compiled["image_sha256"],
            "image_cap_bytes": IMAGE_LINKER_MAX_BYTES,
            "counters": {"hblank": compiled_words[0], "vblank_out": compiled_words[1],
                         "timer0": compiled_words[2]},
            "completion_marker": compiled_words[3],
            "run": compiled_result,
        }

    report: dict[str, object] = {
        "schema_version": 1,
        "component": "profile6_interrupt_guest",
        "status": "pass",
        "assembly": {
            "source": "tests/fixtures/profile6-interrupt/program.s",
            "source_sha256": expected["guest_source_sha256"],
            "expectations": "tests/fixtures/profile6-interrupt/expected.json",
            "expectations_sha256": source_digest(PROFILE6_INTERRUPT_EXPECTED),
            "image": image_path.relative_to(ROOT).as_posix(),
            "image_bytes": assembly_image["image_bytes"],
            "image_sha256": assembly_image["image_sha256"],
            "symbol_layout": {name: format(value, "08x")
                              for name, value in assembly_image["symbols"].items()},
            "reproducibility_divergence": 0,
        },
        "contract": {
            "path": contract.relative_to(ROOT).as_posix(),
            "size_bytes": contract_identity["size_bytes"],
            "sha256": contract_identity["sha256"],
            "run": contract_result,
        },
        "additive": additive,
    }
    if runner_result is not None:
        assert runner_identity is not None
        report["runner"] = {
            "path": args.public_runner_path.relative_to(ROOT).as_posix(),
            "size_bytes": runner_identity["size_bytes"],
            "sha256": runner_identity["sha256"],
            "run": runner_result,
        }
    publish_profile6_proof_report(report_target, report)
    accepted = contract_result["accepted"]
    assert isinstance(accepted, list)
    return ("build_sh2_kernels: pass profile6_interrupt image_bytes=%d image_sha256=%s "
            "hblank=%d timer0=%d runner=%s additive=%s report=%s") % (
                assembly_image["image_bytes"], assembly_image["image_sha256"],
                accepted[2], accepted[3],
                "fragment" if runner_result is not None else "not-run",
                additive["status"], report_target.name)


def original_tile_game_contract_path_allowed(path: str | Path) -> bool:
    """Only admit the built public-API contract in one of the two headless trees."""
    if ROOT.is_symlink() or not ROOT.is_dir():
        return False
    base = ROOT.resolve()
    candidate = Path(path)
    if not candidate.is_absolute():
        candidate = base / candidate
    if ".." in candidate.parts:
        return False
    try:
        lexical = Path(os.path.abspath(candidate))
        relative_input = lexical.relative_to(base)
        current = base
        for part in relative_input.parts:
            current = current / part
            if current.is_symlink():
                return False
        resolved = candidate.resolve(strict=True)
        info = resolved.stat()
        relative = resolved.relative_to(base).as_posix()
    except (OSError, RuntimeError, ValueError):
        return False
    if not stat.S_ISREG(info.st_mode) or not os.access(resolved, os.X_OK) or \
            relative not in ORIGINAL_TILE_GAME_CONTRACT_PATHS:
        return False
    cache = resolved.parent / "CMakeCache.txt"
    if cache.is_symlink() or not cache.is_file():
        return False
    try:
        cache_text = read_bounded(cache, CACHE_BYTE_LIMIT).decode("utf-8", errors="replace")
    except Failure:
        return False
    return all(re.findall(r"(?m)^%s:BOOL=(ON|OFF)$" % setting.split(":", 1)[0], cache_text) == ["OFF"]
               for setting in HEADLESS_CACHE_OFF)


def require_original_tile_game_contract_path(path: str | Path) -> Path:
    if not original_tile_game_contract_path_allowed(path):
        raise ValueError("original_tile_game_contract_path")
    candidate = Path(path)
    return (candidate if candidate.is_absolute() else ROOT / candidate).resolve(strict=True)


def load_original_tile_game_expectations() -> dict[str, object]:
    """Load the committed pinned layout, vector table and tile tuple."""
    expected = load_json(ORIGINAL_TILE_GAME_EXPECTED, "original_tile_game_expectations_unreadable")
    required = {"schema_version", "guest_source", "guest_source_sha256", "source_references",
                "tile_tuple", "layout", "vectors"}
    if set(expected) != required or expected.get("schema_version") != 1 or \
            expected.get("guest_source") != "tests/fixtures/original-tile-game/program.s":
        raise Failure("original_tile_game_expectations_malformed")
    digest = expected.get("guest_source_sha256")
    if not isinstance(digest, str) or HEX64.fullmatch(digest) is None or \
            source_digest(ORIGINAL_TILE_GAME_SOURCE) != digest:
        raise Failure("original_tile_game_source_digest")
    references = expected.get("source_references")
    if not isinstance(references, dict) or not references or any(
            not isinstance(key, str) or not key or not isinstance(value, str) or not value
            for key, value in references.items()):
        raise Failure("original_tile_game_source_references")
    if expected.get("tile_tuple") != ORIGINAL_TILE_GAME_TILE_TUPLE:
        raise Failure("original_tile_game_tuple_mismatch")
    layout = expected.get("layout")
    if not isinstance(layout, dict) or not layout or \
            any(not isinstance(name, str) or not name for name in layout):
        raise Failure("original_tile_game_layout_malformed")
    for value in layout.values():
        profile6_hex(value, "original_tile_game_layout_malformed")
    if "_start" not in layout or layout["_start"] != "0x06004000":
        raise Failure("original_tile_game_entry")
    vectors = expected.get("vectors")
    if not isinstance(vectors, dict) or any(
            not isinstance(key, str) or re.fullmatch(r"0x[0-9a-f]{2}", key) is None or
            not isinstance(value, str) or not value for key, value in vectors.items()):
        raise Failure("original_tile_game_vectors_malformed")
    if vectors and "__vector_base" not in layout:
        raise Failure("original_tile_game_vectors_malformed")
    return expected


def load_original_tile_game_manifest() -> dict[str, object]:
    return load_json(ORIGINAL_TILE_GAME_MANIFEST, "original_tile_game_manifest_unreadable")


def original_tile_game_identity_pending(identity: dict[str, object]) -> bool:
    """Task 1 records an explicit placeholder; Task 2 fills the actual digests."""
    return (identity.get("program_bin_bytes") == 0 or
            not isinstance(identity.get("program_bin_sha256"), str) or
            HEX64.fullmatch(str(identity.get("program_bin_sha256"))) is None or
            not isinstance(identity.get("program_elf_sha256"), str) or
            HEX64.fullmatch(str(identity.get("program_elf_sha256"))) is None)


def validate_original_tile_game_manifest(manifest: dict[str, object], source: bytes,
                                         linker: bytes) -> None:
    if manifest.get("schema_version") != 1 or \
            manifest.get("fixture_name") != "original-tile-game":
        raise Failure("original_tile_game_manifest_identity")
    identity = manifest.get("source_identity")
    if not isinstance(identity, dict) or \
            identity.get("program") != "tests/fixtures/original-tile-game/program.s" or \
            identity.get("program_sha256") != sha256_bytes(source) or \
            identity.get("linker_script") != "tests/fixtures/sh2-tracer/workram-h.ld" or \
            identity.get("linker_script_sha256") != sha256_bytes(linker):
        raise Failure("original_tile_game_source_identity")
    provenance = manifest.get("toolchain_provenance")
    if not isinstance(provenance, dict) or provenance.get("version") != EXPECTED_VERSION or \
            provenance.get("archive_sha256") != \
            "154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff":
        raise Failure("original_tile_game_tool_identity")
    identities = provenance.get("local_executable_sha256")
    if not isinstance(identities, dict) or not identities or \
            any(not isinstance(entry, str) or HEX64.fullmatch(entry) is None
                for entry in identities.values()):
        raise Failure("original_tile_game_tool_identity")
    if manifest.get("recipe") != ORIGINAL_TILE_GAME_RECIPE:
        raise Failure("original_tile_game_recipe")
    memory = manifest.get("memory_contract")
    if not isinstance(memory, dict) or memory.get("elf_entry") != "0x06004000" or \
            memory.get("image_capacity_bytes") != 65536:
        raise Failure("original_tile_game_memory")
    product = memory.get("image_identity")
    if not isinstance(product, dict) or set(product) != {
            "program_bin_bytes", "program_bin_sha256", "program_elf_sha256"}:
        raise Failure("original_tile_game_product_fields")
    if not original_tile_game_identity_pending(product):
        if type(product["program_bin_bytes"]) is not int or \
                not 0 < product["program_bin_bytes"] <= IMAGE_LINKER_MAX_BYTES or \
                any(not isinstance(product[key], str) or HEX64.fullmatch(product[key]) is None
                    for key in ("program_bin_sha256", "program_elf_sha256")):
            raise Failure("original_tile_game_product_fields")
    if manifest.get("vdp2_configuration") != ORIGINAL_TILE_GAME_VDP2_CONFIGURATION:
        raise Failure("original_tile_game_tuple")
    observed = manifest.get("observed_measurements")
    if observed is not None and observed != ORIGINAL_TILE_GAME_MEASUREMENTS:
        raise Failure("original_tile_game_measurements")


def verify_original_tile_game_product(image: bytes, elf: bytes,
                                      identity: dict[str, object]) -> None:
    if len(image) != identity.get("program_bin_bytes"):
        raise Failure("original_tile_game_product_size")
    if sha256_bytes(image) != identity.get("program_bin_sha256"):
        raise Failure("original_tile_game_product_binary")
    if sha256_bytes(elf) != identity.get("program_elf_sha256"):
        raise Failure("original_tile_game_product_elf")


def parse_original_tile_game_symbols(text: str) -> dict[str, int]:
    symbols: dict[str, int] = {}
    for line in text.splitlines():
        fields = line.split()
        if len(fields) >= 5 and re.fullmatch(r"[0-9a-fA-F]+", fields[0]) and ".text" in fields:
            name = fields[-1]
            if re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", name) is None:
                continue
            if name in symbols:
                raise Failure("original_tile_game_symbol_duplicate:" + name)
            symbols[name] = int(fields[0], 16)
    if "_start" not in symbols:
        raise Failure("original_tile_game_symbols_missing")
    return symbols


def check_original_tile_game_layout(expected: dict[str, object], symbols: dict[str, int],
                                    image: bytes) -> None:
    layout = expected["layout"]
    assert isinstance(layout, dict)
    for name, value in layout.items():
        if name not in symbols:
            raise Failure("original_tile_game_layout_missing:" + name)
        if symbols[name] != profile6_hex(value, "original_tile_game_layout_malformed"):
            raise Failure("original_tile_game_layout_mismatch:" + name)
    vectors = expected["vectors"]
    assert isinstance(vectors, dict)
    if not vectors:
        return
    base = symbols["__vector_base"] - IMAGE_BASE
    for vector, handler in vectors.items():
        number = int(vector, 16)
        position = base + 4 * (number - 0x40)
        if position < 0 or position + 4 > len(image):
            raise Failure("original_tile_game_vector_layout")
        if handler not in symbols:
            raise Failure("original_tile_game_vector_handler:" + handler)
        actual = struct.unpack_from(">I", image, position)[0]
        if actual != symbols[handler]:
            raise Failure("original_tile_game_vector_mismatch:" + handler)


def original_tile_game_argv(recipe_step: list[str], replacements: dict[str, str]) -> list[str]:
    """Map one manifest recipe step to the exact argv; flags pass through unchanged."""
    return [replacements.get(token, token) for token in recipe_step]


def build_original_tile_game_assembly(output: Path, tools: Toolset,
                                      expected: dict[str, object]) -> dict[str, object]:
    """Assemble, link and convert the original tile guest without executing it."""
    safe_build_directory(output)
    object_path = safe_build_leaf(output / "program.o")
    elf_path = safe_build_leaf(output / "program.elf")
    image_path = safe_build_leaf(output / "program.bin")
    replacements = {
        "xgcc": str(tools.paths["xgcc"]),
        "-B<build>/tools/": "-B" + str(tools.gcc_root) + "/",
        "tests/fixtures/original-tile-game/program.s": str(ORIGINAL_TILE_GAME_SOURCE),
        "program.o": str(object_path),
        "ld-new": str(tools.paths["ld-new"]),
        "tests/fixtures/sh2-tracer/workram-h.ld": str(LINKER),
        "program.elf": str(elf_path),
        "objcopy": str(tools.paths["objcopy"]),
        "program.bin": str(image_path),
    }
    run_tool(original_tile_game_argv(ORIGINAL_TILE_GAME_RECIPE["assembler"], replacements),
             "original_tile_game_assembler")
    run_tool(original_tile_game_argv(ORIGINAL_TILE_GAME_RECIPE["linker"], replacements),
             "original_tile_game_linker")
    run_tool(original_tile_game_argv(ORIGINAL_TILE_GAME_RECIPE["raw_image"], replacements),
             "original_tile_game_objcopy")
    header = run_tool([str(tools.paths["objdump"]), "-f", str(elf_path)],
                      "original_tile_game_objdump").decode("utf-8", "replace")
    sections = run_tool([str(tools.paths["objdump"]), "-h", str(elf_path)],
                        "original_tile_game_objdump").decode("utf-8", "replace")
    symbol_text = run_tool([str(tools.paths["objdump"]), "-t", str(elf_path)],
                           "original_tile_game_objdump").decode("utf-8", "replace")
    if re.search(r"file format (\S+)", header) is None or \
            re.search(r"file format (\S+)", header).group(1) != "elf32-sh":
        raise Failure("original_tile_game_elf_not_big_endian_sh")
    if re.search(r"architecture:\s+sh2\b", header) is None:
        raise Failure("original_tile_game_elf_not_sh2")
    if re.search(r"start address 0x0*" + format(IMAGE_BASE, "x") + r"\b", header) is None:
        raise Failure("original_tile_game_elf_entry")
    check_sections(parse_sections(sections))
    symbols = parse_original_tile_game_symbols(symbol_text)
    data = read_bounded(image_path, IMAGE_LINKER_MAX_BYTES)
    if len(data) == 0 or len(data) % 2 != 0 or len(data) > IMAGE_LINKER_MAX_BYTES:
        raise Failure("original_tile_game_image_size")
    check_original_tile_game_layout(expected, symbols, data)
    elf_data = read_bounded(elf_path, OUTPUT_BYTE_LIMIT)
    return {"image_bytes": len(data), "image_sha256": sha256_bytes(data),
            "image_path": image_path, "elf_path": elf_path,
            "elf_sha256": sha256_bytes(elf_data), "symbols": symbols}


def build_original_tile_game_assembly_twice(output: Path, tools: Toolset,
                                            expected: dict[str, object]) -> dict[str, object]:
    first = build_original_tile_game_assembly(output, tools, expected)
    repeat = build_original_tile_game_assembly(output / "repeat", tools, expected)
    if first["image_sha256"] != repeat["image_sha256"] or \
            first["image_bytes"] != repeat["image_bytes"]:
        raise Failure("original_tile_game_image_not_reproducible")
    if first["elf_sha256"] != repeat["elf_sha256"]:
        raise Failure("original_tile_game_elf_not_reproducible")
    return {"primary": first, "repeat": repeat}


def validate_original_tile_game_contract_result(result: object, expected_frames: int,
                                                expected_scroll: dict[str, object],
                                                minimum_vblank: int) -> dict[str, object]:
    """Check the exact one-line public-API contract record."""
    if not isinstance(result, dict) or set(result) != {"status", "frames", "scroll", "vblank_in"}:
        raise ValueError("original_tile_game_result_schema")
    if result["status"] != "pass":
        raise ValueError("original_tile_game_result_status")
    frames = result["frames"]
    if not isinstance(frames, list) or len(frames) != expected_frames:
        raise ValueError("original_tile_game_result_frames")
    for index, frame in enumerate(frames):
        if not isinstance(frame, dict) or set(frame) != {"capture_index", "rgb555_sha256"}:
            raise ValueError("original_tile_game_result_frame_schema")
        if not _is_int(frame["capture_index"]) or frame["capture_index"] != index:
            raise ValueError("original_tile_game_result_capture_index")
        digest = frame["rgb555_sha256"]
        if not isinstance(digest, str) or HEX64.fullmatch(digest) is None:
            raise ValueError("original_tile_game_result_frame_digest")
    if result["scroll"] != expected_scroll:
        raise ValueError("original_tile_game_result_scroll")
    if not _is_int(result["vblank_in"]) or result["vblank_in"] < minimum_vblank:
        raise ValueError("original_tile_game_result_vblank")
    return result


def start_original_tile_game_contract(contract: Path, image: Path) -> dict[str, object]:
    argv = [str(contract), "--fixture", str(image)]
    status, stdout, stderr = run_child(argv, "original_tile_game_contract",
                                       timeout=ORIGINAL_TILE_GAME_CHILD_SECONDS)
    if status != 0 or stderr:
        raise Failure("original_tile_game_contract_exit")
    return parse_json_line(stdout, "original_tile_game_contract_record")


def expect_original_tile_game_control(name: str, compare) -> str:
    try:
        compare()
    except Failure:
        return name
    raise Failure("original_tile_game_control_accepted:" + name)


def mode_original_tile_game(args: argparse.Namespace, output: Path) -> str:
    """Assemble the original tile guest twice, run the public contract and publish evidence."""
    global CHILD_WALL_DEADLINE
    report_target = safe_build_leaf(output / "build-evidence.json")
    if report_target.is_symlink() or (report_target.exists() and not report_target.is_file()):
        raise Failure("original_tile_game_report_path")
    report_target.unlink(missing_ok=True)
    provenance = load_json(DEFAULT_PROVENANCE, "provenance_unreadable")
    expected = load_original_tile_game_expectations()
    manifest = load_original_tile_game_manifest()
    source = read_bounded(ORIGINAL_TILE_GAME_SOURCE)
    linker = read_bounded(LINKER)
    validate_original_tile_game_manifest(manifest, source, linker)
    tools = admit(DEFAULT_GCC_ROOT, provenance)
    # The host compiler is validated for command-line parity but not used: this
    # guest is assembled only with the pinned sh-elf toolchain.
    check_host_cc(args.host_cc)
    readelf_identity = measure(BINUTILS_ROOT / "binutils/readelf", "readelf")
    built = build_original_tile_game_assembly_twice(output, tools, expected)
    first = built["primary"]
    repeat = built["repeat"]
    assert isinstance(first, dict) and isinstance(repeat, dict)
    contract = args.contract_path
    contract_identity = measure(contract, "original_tile_game_contract")
    image_path = Path(str(first["image_path"]))
    prior_deadline = CHILD_WALL_DEADLINE
    CHILD_WALL_DEADLINE = time.monotonic() + ORIGINAL_TILE_GAME_CHILD_SECONDS
    try:
        contract_result = start_original_tile_game_contract(contract, image_path)
    finally:
        CHILD_WALL_DEADLINE = prior_deadline
    try:
        validate_original_tile_game_contract_result(
            contract_result, 2,
            {"scx": 0, "next_scx": 1, "shift": "left", "wrap": 512}, 1)
    except ValueError as error:
        raise Failure(str(error)) from error

    image_bytes = read_bounded(image_path, IMAGE_LINKER_MAX_BYTES)
    elf_bytes = read_bounded(Path(str(first["elf_path"])), OUTPUT_BYTE_LIMIT)
    identity = manifest["memory_contract"]["image_identity"]
    assert isinstance(identity, dict)
    if not original_tile_game_identity_pending(identity):
        verify_original_tile_game_product(image_bytes, elf_bytes, identity)

    controls: list[str] = []
    controls.append(expect_original_tile_game_control(
        "reject_changed_source",
        lambda: validate_original_tile_game_manifest(manifest, source + b"\n", linker)))
    controls.append(expect_original_tile_game_control(
        "reject_changed_linker",
        lambda: validate_original_tile_game_manifest(manifest, source, linker + b"\n")))
    concrete_identity = {
        "program_bin_bytes": len(image_bytes),
        "program_bin_sha256": sha256_bytes(image_bytes),
        "program_elf_sha256": sha256_bytes(elf_bytes),
    }
    verify_original_tile_game_product(image_bytes, elf_bytes, concrete_identity)
    changed_identity = dict(concrete_identity)
    changed_identity["program_bin_sha256"] = "0" * 64
    controls.append(expect_original_tile_game_control(
        "reject_changed_product_identity",
        lambda: verify_original_tile_game_product(image_bytes, elf_bytes, changed_identity)))
    changed_layout = json.loads(json.dumps(expected))
    changed_layout["layout"]["_start"] = "0x06004002"
    controls.append(expect_original_tile_game_control(
        "reject_changed_expected_layout",
        lambda: check_original_tile_game_layout(
            changed_layout, first["symbols"], image_bytes)))
    changed_manifest = json.loads(json.dumps(manifest))
    changed_manifest["observed_measurements"] = {"readiness_tick": -1}
    controls.append(expect_original_tile_game_control(
        "reject_changed_observed_measurements",
        lambda: validate_original_tile_game_manifest(changed_manifest, source, linker)))
    changed_recipe = json.loads(json.dumps(manifest))
    changed_recipe["recipe"]["assembler"] = ["xgcc", "-O2"]
    controls.append(expect_original_tile_game_control(
        "reject_changed_recipe",
        lambda: validate_original_tile_game_manifest(changed_recipe, source, linker)))
    changed_tool_identity = json.loads(json.dumps(manifest))
    changed_tool_identity["toolchain_provenance"]["local_executable_sha256"][
        "binutils/readelf"] = "not-a-hex"
    controls.append(expect_original_tile_game_control(
        "reject_malformed_tool_identity",
        lambda: validate_original_tile_game_manifest(changed_tool_identity, source, linker)))
    if tuple(controls) != ORIGINAL_TILE_GAME_NEGATIVE_CONTROLS:
        raise Failure("original_tile_game_controls")

    evidence: dict[str, object] = {
        "schema_version": 1,
        "status": "admitted",
        "fixture": "original-tile-game",
        "source_sha256": sha256_bytes(source),
        "linker_script_sha256": sha256_bytes(linker),
        "primary": {
            "binary_size": first["image_bytes"],
            "binary_sha256": first["image_sha256"],
            "elf_sha256": first["elf_sha256"],
        },
        "repeat": {
            "binary_size": repeat["image_bytes"],
            "binary_sha256": repeat["image_sha256"],
            "elf_sha256": repeat["elf_sha256"],
        },
        "contract": {
            "path": contract.relative_to(ROOT).as_posix(),
            "size_bytes": contract_identity["size_bytes"],
            "sha256": contract_identity["sha256"],
            "run": contract_result,
        },
        "toolchain": {
            "measured": {
                "xgcc": tools.measured["xgcc"],
                "ld-new": tools.measured["ld-new"],
                "objcopy": tools.measured["objcopy"],
                "objdump": tools.measured["objdump"],
                "readelf": readelf_identity,
            },
        },
        "negative_admission_tests": controls,
    }
    report_target.write_text(json.dumps(evidence, indent=2) + "\n", encoding="utf-8")
    return ("build_sh2_kernels: pass original_tile_game image_bytes=%d image_sha256=%s "
            "contract=%s report=%s") % (
                first["image_bytes"], first["image_sha256"], contract.name, report_target.name)


def original_indexed_game_contract_path_allowed(path: str | Path) -> bool:
    """Only admit the built public-API contract in one of the two headless trees."""
    if ROOT.is_symlink() or not ROOT.is_dir():
        return False
    base = ROOT.resolve()
    candidate = Path(path)
    if not candidate.is_absolute():
        candidate = base / candidate
    if ".." in candidate.parts:
        return False
    try:
        lexical = Path(os.path.abspath(candidate))
        relative_input = lexical.relative_to(base)
        current = base
        for part in relative_input.parts:
            current = current / part
            if current.is_symlink():
                return False
        resolved = candidate.resolve(strict=True)
        info = resolved.stat()
        relative = resolved.relative_to(base).as_posix()
    except (OSError, RuntimeError, ValueError):
        return False
    if not stat.S_ISREG(info.st_mode) or not os.access(resolved, os.X_OK) or \
            relative not in ORIGINAL_INDEXED_GAME_CONTRACT_PATHS:
        return False
    cache = resolved.parent / "CMakeCache.txt"
    if cache.is_symlink() or not cache.is_file():
        return False
    try:
        cache_text = read_bounded(cache, CACHE_BYTE_LIMIT).decode("utf-8", errors="replace")
    except Failure:
        return False
    return all(re.findall(r"(?m)^%s:BOOL=(ON|OFF)$" % setting.split(":", 1)[0], cache_text) == ["OFF"]
               for setting in HEADLESS_CACHE_OFF)


def require_original_indexed_game_contract_path(path: str | Path) -> Path:
    if not original_indexed_game_contract_path_allowed(path):
        raise ValueError("original_indexed_game_contract_path")
    candidate = Path(path)
    return (candidate if candidate.is_absolute() else ROOT / candidate).resolve(strict=True)


def load_original_indexed_game_expectations() -> dict[str, object]:
    """Load the committed pinned layout, tuple and literal frame expectations."""
    expected = load_json(ORIGINAL_INDEXED_GAME_EXPECTED,
                         "original_indexed_game_expectations_unreadable")
    required = {"schema_version", "guest_source", "guest_source_sha256", "source_references",
                "indexed_tuple", "cram", "tile", "sprite", "layout", "frames",
                "observed_measurements"}
    if set(expected) != required or expected.get("schema_version") != 1 or \
            expected.get("guest_source") != "tests/fixtures/original-indexed-game/program.s":
        raise Failure("original_indexed_game_expectations_malformed")
    digest = expected.get("guest_source_sha256")
    if not isinstance(digest, str) or HEX64.fullmatch(digest) is None or \
            source_digest(ORIGINAL_INDEXED_GAME_SOURCE) != digest:
        raise Failure("original_indexed_game_source_digest")
    references = expected.get("source_references")
    if not isinstance(references, dict) or not references or any(
            not isinstance(key, str) or not key or not isinstance(value, str) or not value
            for key, value in references.items()):
        raise Failure("original_indexed_game_source_references")
    if expected.get("indexed_tuple") != ORIGINAL_INDEXED_GAME_TUPLE:
        raise Failure("original_indexed_game_tuple_mismatch")
    if expected.get("cram") != ORIGINAL_INDEXED_GAME_CRAM:
        raise Failure("original_indexed_game_cram_mismatch")
    if expected.get("tile") != ORIGINAL_INDEXED_GAME_TILE:
        raise Failure("original_indexed_game_tile_mismatch")
    if expected.get("sprite") != ORIGINAL_INDEXED_GAME_SPRITE:
        raise Failure("original_indexed_game_sprite_mismatch")
    layout = expected.get("layout")
    if not isinstance(layout, dict) or not layout or \
            any(not isinstance(name, str) or not name for name in layout):
        raise Failure("original_indexed_game_layout_malformed")
    for value in layout.values():
        profile6_hex(value, "original_indexed_game_layout_malformed")
    if "_start" not in layout or layout["_start"] != "0x06004000":
        raise Failure("original_indexed_game_entry")
    frames = expected.get("frames")
    if not isinstance(frames, list) or frames != list(ORIGINAL_INDEXED_GAME_FRAME_LITERALS):
        raise Failure("original_indexed_game_frame_literals")
    if expected.get("observed_measurements") != ORIGINAL_INDEXED_GAME_MEASUREMENTS:
        raise Failure("original_indexed_game_measurements")
    return expected


def load_original_indexed_game_manifest() -> dict[str, object]:
    return load_json(ORIGINAL_INDEXED_GAME_MANIFEST, "original_indexed_game_manifest_unreadable")


def original_indexed_game_identity_pending(identity: dict[str, object]) -> bool:
    """Task 1 records an explicit placeholder; Task 2 fills the actual digests."""
    return (identity.get("program_bin_bytes") == 0 or
            not isinstance(identity.get("program_bin_sha256"), str) or
            HEX64.fullmatch(str(identity.get("program_bin_sha256"))) is None or
            not isinstance(identity.get("program_elf_sha256"), str) or
            HEX64.fullmatch(str(identity.get("program_elf_sha256"))) is None)


def validate_original_indexed_game_manifest(manifest: dict[str, object], source: bytes,
                                            linker: bytes) -> None:
    if manifest.get("schema_version") != 1 or \
            manifest.get("fixture_name") != "original-indexed-game":
        raise Failure("original_indexed_game_manifest_identity")
    identity = manifest.get("source_identity")
    if not isinstance(identity, dict) or \
            identity.get("program") != "tests/fixtures/original-indexed-game/program.s" or \
            identity.get("program_sha256") != sha256_bytes(source) or \
            identity.get("linker_script") != "tests/fixtures/sh2-tracer/workram-h.ld" or \
            identity.get("linker_script_sha256") != sha256_bytes(linker):
        raise Failure("original_indexed_game_source_identity")
    provenance = manifest.get("toolchain_provenance")
    if not isinstance(provenance, dict) or provenance.get("version") != EXPECTED_VERSION or \
            provenance.get("archive_sha256") != \
            "154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff":
        raise Failure("original_indexed_game_tool_identity")
    identities = provenance.get("local_executable_sha256")
    if not isinstance(identities, dict) or not identities or \
            any(not isinstance(entry, str) or HEX64.fullmatch(entry) is None
                for entry in identities.values()):
        raise Failure("original_indexed_game_tool_identity")
    if manifest.get("recipe") != ORIGINAL_INDEXED_GAME_RECIPE:
        raise Failure("original_indexed_game_recipe")
    memory = manifest.get("memory_contract")
    if not isinstance(memory, dict) or memory.get("elf_entry") != "0x06004000" or \
            memory.get("image_capacity_bytes") != 65536:
        raise Failure("original_indexed_game_memory")
    product = memory.get("image_identity")
    if not isinstance(product, dict) or set(product) != {
            "program_bin_bytes", "program_bin_sha256", "program_elf_sha256"}:
        raise Failure("original_indexed_game_product_fields")
    if not original_indexed_game_identity_pending(product):
        if type(product["program_bin_bytes"]) is not int or \
                not 0 < product["program_bin_bytes"] <= IMAGE_LINKER_MAX_BYTES or \
                any(not isinstance(product[key], str) or HEX64.fullmatch(product[key]) is None
                    for key in ("program_bin_sha256", "program_elf_sha256")):
            raise Failure("original_indexed_game_product_fields")
    if manifest.get("vdp2_configuration") != ORIGINAL_INDEXED_GAME_VDP2_CONFIGURATION:
        raise Failure("original_indexed_game_tuple")
    if manifest.get("frames") != list(ORIGINAL_INDEXED_GAME_FRAME_LITERALS):
        raise Failure("original_indexed_game_frame_literals")
    observed = manifest.get("observed_measurements")
    if observed is not None and observed != ORIGINAL_INDEXED_GAME_MEASUREMENTS:
        raise Failure("original_indexed_game_measurements")


def verify_original_indexed_game_product(image: bytes, elf: bytes,
                                         identity: dict[str, object]) -> None:
    if len(image) != identity.get("program_bin_bytes"):
        raise Failure("original_indexed_game_product_size")
    if sha256_bytes(image) != identity.get("program_bin_sha256"):
        raise Failure("original_indexed_game_product_binary")
    if sha256_bytes(elf) != identity.get("program_elf_sha256"):
        raise Failure("original_indexed_game_product_elf")


def parse_original_indexed_game_symbols(text: str) -> dict[str, int]:
    symbols: dict[str, int] = {}
    for line in text.splitlines():
        fields = line.split()
        if len(fields) >= 5 and re.fullmatch(r"[0-9a-fA-F]+", fields[0]) and ".text" in fields:
            name = fields[-1]
            if re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", name) is None:
                continue
            if name in symbols:
                raise Failure("original_indexed_game_symbol_duplicate:" + name)
            symbols[name] = int(fields[0], 16)
    if "_start" not in symbols:
        raise Failure("original_indexed_game_symbols_missing")
    return symbols


def check_original_indexed_game_layout(expected: dict[str, object], symbols: dict[str, int],
                                       image: bytes) -> None:
    layout = expected["layout"]
    assert isinstance(layout, dict)
    for name, value in layout.items():
        if name not in symbols:
            raise Failure("original_indexed_game_layout_missing:" + name)
        if symbols[name] != profile6_hex(value, "original_indexed_game_layout_malformed"):
            raise Failure("original_indexed_game_layout_mismatch:" + name)
    if not image:
        raise Failure("original_indexed_game_image_empty")


def original_indexed_game_argv(recipe_step: list[str], replacements: dict[str, str]) -> list[str]:
    """Map one manifest recipe step to the exact argv; flags pass through unchanged."""
    return [replacements.get(token, token) for token in recipe_step]


def build_original_indexed_game_assembly(output: Path, tools: Toolset,
                                         expected: dict[str, object]) -> dict[str, object]:
    """Assemble, link and convert the original indexed guest without executing it."""
    safe_build_directory(output)
    object_path = safe_build_leaf(output / "program.o")
    elf_path = safe_build_leaf(output / "program.elf")
    image_path = safe_build_leaf(output / "program.bin")
    replacements = {
        "xgcc": str(tools.paths["xgcc"]),
        "-B<build>/tools/": "-B" + str(tools.gcc_root) + "/",
        "tests/fixtures/original-indexed-game/program.s": str(ORIGINAL_INDEXED_GAME_SOURCE),
        "program.o": str(object_path),
        "ld-new": str(tools.paths["ld-new"]),
        "tests/fixtures/sh2-tracer/workram-h.ld": str(LINKER),
        "program.elf": str(elf_path),
        "objcopy": str(tools.paths["objcopy"]),
        "program.bin": str(image_path),
    }
    run_tool(original_indexed_game_argv(ORIGINAL_INDEXED_GAME_RECIPE["assembler"], replacements),
             "original_indexed_game_assembler")
    run_tool(original_indexed_game_argv(ORIGINAL_INDEXED_GAME_RECIPE["linker"], replacements),
             "original_indexed_game_linker")
    run_tool(original_indexed_game_argv(ORIGINAL_INDEXED_GAME_RECIPE["raw_image"], replacements),
             "original_indexed_game_objcopy")
    header = run_tool([str(tools.paths["objdump"]), "-f", str(elf_path)],
                      "original_indexed_game_objdump").decode("utf-8", "replace")
    sections = run_tool([str(tools.paths["objdump"]), "-h", str(elf_path)],
                        "original_indexed_game_objdump").decode("utf-8", "replace")
    symbol_text = run_tool([str(tools.paths["objdump"]), "-t", str(elf_path)],
                           "original_indexed_game_objdump").decode("utf-8", "replace")
    if re.search(r"file format (\S+)", header) is None or \
            re.search(r"file format (\S+)", header).group(1) != "elf32-sh":
        raise Failure("original_indexed_game_elf_not_big_endian_sh")
    if re.search(r"architecture:\s+sh2\b", header) is None:
        raise Failure("original_indexed_game_elf_not_sh2")
    if re.search(r"start address 0x0*" + format(IMAGE_BASE, "x") + r"\b", header) is None:
        raise Failure("original_indexed_game_elf_entry")
    check_sections(parse_sections(sections))
    symbols = parse_original_indexed_game_symbols(symbol_text)
    data = read_bounded(image_path, IMAGE_LINKER_MAX_BYTES)
    if len(data) == 0 or len(data) % 2 != 0 or len(data) > IMAGE_LINKER_MAX_BYTES:
        raise Failure("original_indexed_game_image_size")
    check_original_indexed_game_layout(expected, symbols, data)
    elf_data = read_bounded(elf_path, OUTPUT_BYTE_LIMIT)
    return {"image_bytes": len(data), "image_sha256": sha256_bytes(data),
            "image_path": image_path, "elf_path": elf_path,
            "elf_sha256": sha256_bytes(elf_data), "symbols": symbols}


def build_original_indexed_game_assembly_twice(output: Path, tools: Toolset,
                                               expected: dict[str, object]) -> dict[str, object]:
    first = build_original_indexed_game_assembly(output, tools, expected)
    repeat = build_original_indexed_game_assembly(output / "repeat", tools, expected)
    if first["image_sha256"] != repeat["image_sha256"] or \
            first["image_bytes"] != repeat["image_bytes"]:
        raise Failure("original_indexed_game_image_not_reproducible")
    if first["elf_sha256"] != repeat["elf_sha256"]:
        raise Failure("original_indexed_game_elf_not_reproducible")
    return {"primary": first, "repeat": repeat}


def validate_original_indexed_game_contract_result(result: object,
                                                   expected_priority: list[int]) -> dict[str, object]:
    """Check the exact one-line public-API contract record."""
    if not isinstance(result, dict) or set(result) != {
            "status", "frames", "priority", "first_frame_tick", "second_frame_tick"}:
        raise ValueError("original_indexed_game_result_schema")
    if result["status"] != "pass":
        raise ValueError("original_indexed_game_result_status")
    frames = result["frames"]
    if not isinstance(frames, list) or len(frames) != len(ORIGINAL_INDEXED_GAME_FRAME_PRINAS):
        raise ValueError("original_indexed_game_result_frames")
    for index, frame in enumerate(frames):
        if not isinstance(frame, dict) or set(frame) != {"capture_index", "rgb555_sha256"}:
            raise ValueError("original_indexed_game_result_frame_schema")
        if not _is_int(frame["capture_index"]) or frame["capture_index"] != index:
            raise ValueError("original_indexed_game_result_capture_index")
        digest = frame["rgb555_sha256"]
        if not isinstance(digest, str) or HEX64.fullmatch(digest) is None:
            raise ValueError("original_indexed_game_result_frame_digest")
    if result["priority"] != expected_priority:
        raise ValueError("original_indexed_game_result_priority")
    if not _is_int(result["first_frame_tick"]) or result["first_frame_tick"] < 1:
        raise ValueError("original_indexed_game_result_first_tick")
    if not _is_int(result["second_frame_tick"]) or \
            result["second_frame_tick"] <= result["first_frame_tick"]:
        raise ValueError("original_indexed_game_result_second_tick")
    if result["first_frame_tick"] != ORIGINAL_INDEXED_GAME_MEASUREMENTS["first_frame_tick"]:
        raise ValueError("original_indexed_game_result_first_tick")
    if result["second_frame_tick"] != ORIGINAL_INDEXED_GAME_MEASUREMENTS["second_frame_tick"]:
        raise ValueError("original_indexed_game_result_second_tick")
    return result


def start_original_indexed_game_contract(contract: Path, image: Path) -> dict[str, object]:
    argv = [str(contract), "--fixture", str(image)]
    status, stdout, stderr = run_child(argv, "original_indexed_game_contract",
                                       timeout=ORIGINAL_INDEXED_GAME_CHILD_SECONDS)
    if status != 0 or stderr:
        raise Failure("original_indexed_game_contract_exit")
    return parse_json_line(stdout, "original_indexed_game_contract_record")


def expect_original_indexed_game_control(name: str, compare) -> str:
    try:
        compare()
    except Failure:
        return name
    raise Failure("original_indexed_game_control_accepted:" + name)


def mode_original_indexed_game(args: argparse.Namespace, output: Path) -> str:
    """Assemble the original indexed guest twice, run the public contract and publish evidence."""
    global CHILD_WALL_DEADLINE
    report_target = safe_build_leaf(output / "build-evidence.json")
    if report_target.is_symlink() or (report_target.exists() and not report_target.is_file()):
        raise Failure("original_indexed_game_report_path")
    report_target.unlink(missing_ok=True)
    provenance = load_json(DEFAULT_PROVENANCE, "provenance_unreadable")
    expected = load_original_indexed_game_expectations()
    manifest = load_original_indexed_game_manifest()
    source = read_bounded(ORIGINAL_INDEXED_GAME_SOURCE)
    linker = read_bounded(LINKER)
    validate_original_indexed_game_manifest(manifest, source, linker)
    tools = admit(DEFAULT_GCC_ROOT, provenance)
    check_host_cc(args.host_cc)
    readelf_identity = measure(BINUTILS_ROOT / "binutils/readelf", "readelf")
    built = build_original_indexed_game_assembly_twice(output, tools, expected)
    first = built["primary"]
    repeat = built["repeat"]
    assert isinstance(first, dict) and isinstance(repeat, dict)
    contract = args.contract_path
    contract_identity = measure(contract, "original_indexed_game_contract")
    image_path = Path(str(first["image_path"]))
    prior_deadline = CHILD_WALL_DEADLINE
    CHILD_WALL_DEADLINE = time.monotonic() + ORIGINAL_INDEXED_GAME_CHILD_SECONDS
    try:
        contract_result = start_original_indexed_game_contract(contract, image_path)
    finally:
        CHILD_WALL_DEADLINE = prior_deadline
    try:
        validate_original_indexed_game_contract_result(contract_result, [1, 3])
    except ValueError as error:
        raise Failure(str(error)) from error

    image_bytes = read_bounded(image_path, IMAGE_LINKER_MAX_BYTES)
    elf_bytes = read_bounded(Path(str(first["elf_path"])), OUTPUT_BYTE_LIMIT)
    identity = manifest["memory_contract"]["image_identity"]
    assert isinstance(identity, dict)
    if not original_indexed_game_identity_pending(identity):
        verify_original_indexed_game_product(image_bytes, elf_bytes, identity)

    controls: list[str] = []
    controls.append(expect_original_indexed_game_control(
        "reject_changed_source",
        lambda: validate_original_indexed_game_manifest(manifest, source + b"\n", linker)))
    controls.append(expect_original_indexed_game_control(
        "reject_changed_linker",
        lambda: validate_original_indexed_game_manifest(manifest, source, linker + b"\n")))
    concrete_identity = {
        "program_bin_bytes": len(image_bytes),
        "program_bin_sha256": sha256_bytes(image_bytes),
        "program_elf_sha256": sha256_bytes(elf_bytes),
    }
    verify_original_indexed_game_product(image_bytes, elf_bytes, concrete_identity)
    changed_identity = dict(concrete_identity)
    changed_identity["program_bin_sha256"] = "0" * 64
    controls.append(expect_original_indexed_game_control(
        "reject_changed_product_identity",
        lambda: verify_original_indexed_game_product(image_bytes, elf_bytes, changed_identity)))
    changed_layout = json.loads(json.dumps(expected))
    changed_layout["layout"]["_start"] = "0x06004002"
    controls.append(expect_original_indexed_game_control(
        "reject_changed_expected_layout",
        lambda: check_original_indexed_game_layout(
            changed_layout, first["symbols"], image_bytes)))
    changed_manifest = json.loads(json.dumps(manifest))
    changed_manifest["observed_measurements"] = {"readiness_tick": -1}
    controls.append(expect_original_indexed_game_control(
        "reject_changed_observed_measurements",
        lambda: validate_original_indexed_game_manifest(changed_manifest, source, linker)))
    changed_recipe = json.loads(json.dumps(manifest))
    changed_recipe["recipe"]["assembler"] = ["xgcc", "-O2"]
    controls.append(expect_original_indexed_game_control(
        "reject_changed_recipe",
        lambda: validate_original_indexed_game_manifest(changed_recipe, source, linker)))
    changed_tool_identity = json.loads(json.dumps(manifest))
    changed_tool_identity["toolchain_provenance"]["local_executable_sha256"][
        "binutils/readelf"] = "not-a-hex"
    controls.append(expect_original_indexed_game_control(
        "reject_malformed_tool_identity",
        lambda: validate_original_indexed_game_manifest(changed_tool_identity, source, linker)))
    if tuple(controls) != ORIGINAL_INDEXED_GAME_NEGATIVE_CONTROLS:
        raise Failure("original_indexed_game_controls")

    evidence: dict[str, object] = {
        "schema_version": 1,
        "status": "admitted",
        "fixture": "original-indexed-game",
        "source_sha256": sha256_bytes(source),
        "linker_script_sha256": sha256_bytes(linker),
        "primary": {
            "binary_size": first["image_bytes"],
            "binary_sha256": first["image_sha256"],
            "elf_sha256": first["elf_sha256"],
        },
        "repeat": {
            "binary_size": repeat["image_bytes"],
            "binary_sha256": repeat["image_sha256"],
            "elf_sha256": repeat["elf_sha256"],
        },
        "contract": {
            "path": contract.relative_to(ROOT).as_posix(),
            "size_bytes": contract_identity["size_bytes"],
            "sha256": contract_identity["sha256"],
            "run": contract_result,
        },
        "toolchain": {
            "measured": {
                "xgcc": tools.measured["xgcc"],
                "ld-new": tools.measured["ld-new"],
                "objcopy": tools.measured["objcopy"],
                "objdump": tools.measured["objdump"],
                "readelf": readelf_identity,
            },
        },
        "negative_admission_tests": controls,
    }
    report_target.write_text(json.dumps(evidence, indent=2) + "\n", encoding="utf-8")
    return ("build_sh2_kernels: pass original_indexed_game image_bytes=%d image_sha256=%s "
            "contract=%s report=%s") % (
                first["image_bytes"], first["image_sha256"], contract.name, report_target.name)


def original_command_game_contract_path_allowed(path: str | Path) -> bool:
    """Only admit the built public-API contract in one of the two headless trees."""
    if ROOT.is_symlink() or not ROOT.is_dir():
        return False
    base = ROOT.resolve()
    candidate = Path(path)
    if not candidate.is_absolute():
        candidate = base / candidate
    if ".." in candidate.parts:
        return False
    try:
        lexical = Path(os.path.abspath(candidate))
        relative_input = lexical.relative_to(base)
        current = base
        for part in relative_input.parts:
            current = current / part
            if current.is_symlink():
                return False
        resolved = candidate.resolve(strict=True)
        info = resolved.stat()
        relative = resolved.relative_to(base).as_posix()
    except (OSError, RuntimeError, ValueError):
        return False
    if not stat.S_ISREG(info.st_mode) or not os.access(resolved, os.X_OK) or \
            relative not in ORIGINAL_COMMAND_GAME_CONTRACT_PATHS:
        return False
    cache = resolved.parent / "CMakeCache.txt"
    if cache.is_symlink() or not cache.is_file():
        return False
    try:
        cache_text = read_bounded(cache, CACHE_BYTE_LIMIT).decode("utf-8", errors="replace")
    except Failure:
        return False
    return all(re.findall(r"(?m)^%s:BOOL=(ON|OFF)$" % setting.split(":", 1)[0], cache_text) == ["OFF"]
               for setting in HEADLESS_CACHE_OFF)


def require_original_command_game_contract_path(path: str | Path) -> Path:
    if not original_command_game_contract_path_allowed(path):
        raise ValueError("original_command_game_contract_path")
    candidate = Path(path)
    return (candidate if candidate.is_absolute() else ROOT / candidate).resolve(strict=True)


def load_original_command_game_expectations() -> dict[str, object]:
    """Load the committed pinned tuple, scene and literal frame expectations."""
    expected = load_json(ORIGINAL_COMMAND_GAME_EXPECTED,
                         "original_command_game_expectations_unreadable")
    required = {"schema_version", "guest_source", "guest_source_sha256", "source_references",
                "command_tuple", "command_scenes", "layout", "frames",
                "observed_measurements"}
    if set(expected) != required or expected.get("schema_version") != 1 or \
            expected.get("guest_source") != "tests/fixtures/original-command-game/program.s":
        raise Failure("original_command_game_expectations_malformed")
    digest = expected.get("guest_source_sha256")
    if not isinstance(digest, str) or HEX64.fullmatch(digest) is None or \
            source_digest(ORIGINAL_COMMAND_GAME_SOURCE) != digest:
        raise Failure("original_command_game_source_digest")
    references = expected.get("source_references")
    if not isinstance(references, dict) or not references or any(
            not isinstance(key, str) or not key or not isinstance(value, str) or not value
            for key, value in references.items()):
        raise Failure("original_command_game_source_references")
    if expected.get("command_tuple") != ORIGINAL_COMMAND_GAME_TUPLE:
        raise Failure("original_command_game_tuple_mismatch")
    if expected.get("command_scenes") != ORIGINAL_COMMAND_GAME_SCENES:
        raise Failure("original_command_game_scenes_mismatch")
    layout = expected.get("layout")
    if not isinstance(layout, dict) or not layout or \
            any(not isinstance(name, str) or not name for name in layout):
        raise Failure("original_command_game_layout_malformed")
    for value in layout.values():
        profile6_hex(value, "original_command_game_layout_malformed")
    if "_start" not in layout or layout["_start"] != "0x06004000":
        raise Failure("original_command_game_entry")
    frames = expected.get("frames")
    if not isinstance(frames, list) or frames != list(ORIGINAL_COMMAND_GAME_FRAMES):
        raise Failure("original_command_game_frame_literals")
    if expected.get("observed_measurements") != ORIGINAL_COMMAND_GAME_MEASUREMENTS:
        raise Failure("original_command_game_measurements")
    return expected


def load_original_command_game_manifest() -> dict[str, object]:
    return load_json(ORIGINAL_COMMAND_GAME_MANIFEST, "original_command_game_manifest_unreadable")


def original_command_game_identity_pending(identity: dict[str, object]) -> bool:
    """Task 1 records an explicit placeholder; a later run may fill the digests."""
    return (identity.get("program_bin_bytes") == 0 or
            not isinstance(identity.get("program_bin_sha256"), str) or
            HEX64.fullmatch(str(identity.get("program_bin_sha256"))) is None or
            not isinstance(identity.get("program_elf_sha256"), str) or
            HEX64.fullmatch(str(identity.get("program_elf_sha256"))) is None)


def validate_original_command_game_manifest(manifest: dict[str, object], source: bytes,
                                            linker: bytes) -> None:
    if manifest.get("schema_version") != 1 or \
            manifest.get("fixture_name") != "original-command-game":
        raise Failure("original_command_game_manifest_identity")
    identity = manifest.get("source_identity")
    if not isinstance(identity, dict) or \
            identity.get("program") != "tests/fixtures/original-command-game/program.s" or \
            identity.get("program_sha256") != sha256_bytes(source) or \
            identity.get("linker_script") != "tests/fixtures/sh2-tracer/workram-h.ld" or \
            identity.get("linker_script_sha256") != sha256_bytes(linker):
        raise Failure("original_command_game_source_identity")
    provenance = manifest.get("toolchain_provenance")
    if not isinstance(provenance, dict) or provenance.get("version") != EXPECTED_VERSION or \
            provenance.get("archive_sha256") != \
            "154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff":
        raise Failure("original_command_game_tool_identity")
    identities = provenance.get("local_executable_sha256")
    if not isinstance(identities, dict) or not identities or \
            any(not isinstance(entry, str) or HEX64.fullmatch(entry) is None
                for entry in identities.values()):
        raise Failure("original_command_game_tool_identity")
    if manifest.get("recipe") != ORIGINAL_COMMAND_GAME_RECIPE:
        raise Failure("original_command_game_recipe")
    memory = manifest.get("memory_contract")
    if not isinstance(memory, dict) or memory.get("elf_entry") != "0x06004000" or \
            memory.get("image_capacity_bytes") != 65536:
        raise Failure("original_command_game_memory")
    product = memory.get("image_identity")
    if not isinstance(product, dict) or set(product) != {
            "program_bin_bytes", "program_bin_sha256", "program_elf_sha256"}:
        raise Failure("original_command_game_product_fields")
    if not original_command_game_identity_pending(product):
        if type(product["program_bin_bytes"]) is not int or \
                not 0 < product["program_bin_bytes"] <= IMAGE_LINKER_MAX_BYTES or \
                any(not isinstance(product[key], str) or HEX64.fullmatch(product[key]) is None
                    for key in ("program_bin_sha256", "program_elf_sha256")):
            raise Failure("original_command_game_product_fields")
    if manifest.get("command_tuple") != ORIGINAL_COMMAND_GAME_TUPLE:
        raise Failure("original_command_game_tuple")
    if manifest.get("command_scenes") != ORIGINAL_COMMAND_GAME_SCENES:
        raise Failure("original_command_game_scenes")
    if manifest.get("frames") != list(ORIGINAL_COMMAND_GAME_FRAMES):
        raise Failure("original_command_game_frame_literals")
    observed = manifest.get("observed_measurements")
    if observed is not None and observed != ORIGINAL_COMMAND_GAME_MEASUREMENTS:
        raise Failure("original_command_game_measurements")


def verify_original_command_game_product(image: bytes, elf: bytes,
                                         identity: dict[str, object]) -> None:
    if len(image) != identity.get("program_bin_bytes"):
        raise Failure("original_command_game_product_size")
    if sha256_bytes(image) != identity.get("program_bin_sha256"):
        raise Failure("original_command_game_product_binary")
    if sha256_bytes(elf) != identity.get("program_elf_sha256"):
        raise Failure("original_command_game_product_elf")


def parse_original_command_game_symbols(text: str) -> dict[str, int]:
    symbols: dict[str, int] = {}
    for line in text.splitlines():
        fields = line.split()
        if len(fields) >= 5 and re.fullmatch(r"[0-9a-fA-F]+", fields[0]) and ".text" in fields:
            name = fields[-1]
            if re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", name) is None:
                continue
            if name in symbols:
                raise Failure("original_command_game_symbol_duplicate:" + name)
            symbols[name] = int(fields[0], 16)
    if "_start" not in symbols:
        raise Failure("original_command_game_symbols_missing")
    return symbols


def check_original_command_game_layout(expected: dict[str, object], symbols: dict[str, int],
                                       image: bytes) -> None:
    layout = expected["layout"]
    assert isinstance(layout, dict)
    for name, value in layout.items():
        if name not in symbols:
            raise Failure("original_command_game_layout_missing:" + name)
        if symbols[name] != profile6_hex(value, "original_command_game_layout_malformed"):
            raise Failure("original_command_game_layout_mismatch:" + name)
    if not image:
        raise Failure("original_command_game_image_empty")


def original_command_game_argv(recipe_step: list[str], replacements: dict[str, str]) -> list[str]:
    """Map one manifest recipe step to the exact argv; flags pass through unchanged."""
    return [replacements.get(token, token) for token in recipe_step]


def build_original_command_game_assembly(output: Path, tools: Toolset,
                                         expected: dict[str, object]) -> dict[str, object]:
    """Assemble, link and convert the original command guest without executing it."""
    safe_build_directory(output)
    object_path = safe_build_leaf(output / "program.o")
    elf_path = safe_build_leaf(output / "program.elf")
    image_path = safe_build_leaf(output / "program.bin")
    replacements = {
        "xgcc": str(tools.paths["xgcc"]),
        "-B<build>/tools/": "-B" + str(tools.gcc_root) + "/",
        "tests/fixtures/original-command-game/program.s": str(ORIGINAL_COMMAND_GAME_SOURCE),
        "program.o": str(object_path),
        "ld-new": str(tools.paths["ld-new"]),
        "tests/fixtures/sh2-tracer/workram-h.ld": str(LINKER),
        "program.elf": str(elf_path),
        "objcopy": str(tools.paths["objcopy"]),
        "program.bin": str(image_path),
    }
    run_tool(original_command_game_argv(ORIGINAL_COMMAND_GAME_RECIPE["assembler"], replacements),
             "original_command_game_assembler")
    run_tool(original_command_game_argv(ORIGINAL_COMMAND_GAME_RECIPE["linker"], replacements),
             "original_command_game_linker")
    run_tool(original_command_game_argv(ORIGINAL_COMMAND_GAME_RECIPE["raw_image"], replacements),
             "original_command_game_objcopy")
    header = run_tool([str(tools.paths["objdump"]), "-f", str(elf_path)],
                      "original_command_game_objdump").decode("utf-8", "replace")
    sections = run_tool([str(tools.paths["objdump"]), "-h", str(elf_path)],
                        "original_command_game_objdump").decode("utf-8", "replace")
    symbol_text = run_tool([str(tools.paths["objdump"]), "-t", str(elf_path)],
                           "original_command_game_objdump").decode("utf-8", "replace")
    if re.search(r"file format (\S+)", header) is None or \
            re.search(r"file format (\S+)", header).group(1) != "elf32-sh":
        raise Failure("original_command_game_elf_not_big_endian_sh")
    if re.search(r"architecture:\s+sh2\b", header) is None:
        raise Failure("original_command_game_elf_not_sh2")
    if re.search(r"start address 0x0*" + format(IMAGE_BASE, "x") + r"\b", header) is None:
        raise Failure("original_command_game_elf_entry")
    check_sections(parse_sections(sections))
    symbols = parse_original_command_game_symbols(symbol_text)
    data = read_bounded(image_path, IMAGE_LINKER_MAX_BYTES)
    if len(data) == 0 or len(data) % 2 != 0 or len(data) > IMAGE_LINKER_MAX_BYTES:
        raise Failure("original_command_game_image_size")
    check_original_command_game_layout(expected, symbols, data)
    elf_data = read_bounded(elf_path, OUTPUT_BYTE_LIMIT)
    return {"image_bytes": len(data), "image_sha256": sha256_bytes(data),
            "image_path": image_path, "elf_path": elf_path,
            "elf_sha256": sha256_bytes(elf_data), "symbols": symbols}


def build_original_command_game_assembly_twice(output: Path, tools: Toolset,
                                               expected: dict[str, object]) -> dict[str, object]:
    first = build_original_command_game_assembly(output, tools, expected)
    repeat = build_original_command_game_assembly(output / "repeat", tools, expected)
    if first["image_sha256"] != repeat["image_sha256"] or \
            first["image_bytes"] != repeat["image_bytes"]:
        raise Failure("original_command_game_image_not_reproducible")
    if first["elf_sha256"] != repeat["elf_sha256"]:
        raise Failure("original_command_game_elf_not_reproducible")
    return {"primary": first, "repeat": repeat}


def validate_original_command_game_contract_result(result: object) -> dict[str, object]:
    """Check the exact one-line public-API contract record."""
    if not isinstance(result, dict) or set(result) != {
            "status", "frames", "scenes", "first_frame_tick", "refusal"}:
        raise ValueError("original_command_game_result_schema")
    if result["status"] != "pass":
        raise ValueError("original_command_game_result_status")
    frames = result["frames"]
    if not isinstance(frames, list) or len(frames) != len(ORIGINAL_COMMAND_GAME_FRAMES):
        raise ValueError("original_command_game_result_frames")
    for index, frame in enumerate(frames):
        if not isinstance(frame, dict) or set(frame) != {"capture_index", "rgb555_sha256"}:
            raise ValueError("original_command_game_result_frame_schema")
        if not _is_int(frame["capture_index"]) or frame["capture_index"] != index:
            raise ValueError("original_command_game_result_capture_index")
        digest = frame["rgb555_sha256"]
        if not isinstance(digest, str) or HEX64.fullmatch(digest) is None:
            raise ValueError("original_command_game_result_frame_digest")
    scenes = result["scenes"]
    scene_ticks = ORIGINAL_COMMAND_GAME_MEASUREMENTS["scene_ticks"]
    if not isinstance(scenes, list) or len(scenes) != len(ORIGINAL_COMMAND_GAME_WORK):
        raise ValueError("original_command_game_result_scenes")
    for index, scene in enumerate(scenes):
        if not isinstance(scene, dict) or set(scene) != {
                "frame_id", "capture_index", "tick", "work"}:
            raise ValueError("original_command_game_result_scene_schema")
        if not _is_int(scene["frame_id"]) or scene["frame_id"] != index + 1:
            raise ValueError("original_command_game_result_frame_id")
        if not _is_int(scene["capture_index"]) or scene["capture_index"] != index:
            raise ValueError("original_command_game_result_capture_index")
        if not _is_int(scene["tick"]) or scene["tick"] != scene_ticks[index]:
            raise ValueError("original_command_game_result_tick")
        if scene["work"] != ORIGINAL_COMMAND_GAME_WORK[index]:
            raise ValueError("original_command_game_result_work")
    if not _is_int(result["first_frame_tick"]) or \
            result["first_frame_tick"] != ORIGINAL_COMMAND_GAME_MEASUREMENTS["first_frame_tick"]:
        raise ValueError("original_command_game_result_first_tick")
    if scenes[0]["tick"] != result["first_frame_tick"]:
        raise ValueError("original_command_game_result_first_tick")
    refusal = result["refusal"]
    if not isinstance(refusal, dict) or refusal != ORIGINAL_COMMAND_GAME_REFUSAL:
        raise ValueError("original_command_game_result_refusal")
    return result


def start_original_command_game_contract(contract: Path, image: Path) -> dict[str, object]:
    argv = [str(contract), "--fixture", str(image)]
    status, stdout, stderr = run_child(argv, "original_command_game_contract",
                                       timeout=ORIGINAL_COMMAND_GAME_CHILD_SECONDS)
    if status != 0 or stderr:
        raise Failure("original_command_game_contract_exit")
    return parse_json_line(stdout, "original_command_game_contract_record")


def expect_original_command_game_control(name: str, compare) -> str:
    try:
        compare()
    except Failure:
        return name
    raise Failure("original_command_game_control_accepted:" + name)


def mode_original_command_game(args: argparse.Namespace, output: Path) -> str:
    """Assemble the original command guest twice, run the public contract and publish evidence."""
    global CHILD_WALL_DEADLINE
    report_target = safe_build_leaf(output / "build-evidence.json")
    if report_target.is_symlink() or (report_target.exists() and not report_target.is_file()):
        raise Failure("original_command_game_report_path")
    report_target.unlink(missing_ok=True)
    provenance = load_json(DEFAULT_PROVENANCE, "provenance_unreadable")
    expected = load_original_command_game_expectations()
    manifest = load_original_command_game_manifest()
    source = read_bounded(ORIGINAL_COMMAND_GAME_SOURCE)
    linker = read_bounded(LINKER)
    validate_original_command_game_manifest(manifest, source, linker)
    tools = admit(DEFAULT_GCC_ROOT, provenance)
    check_host_cc(args.host_cc)
    readelf_identity = measure(BINUTILS_ROOT / "binutils/readelf", "readelf")
    built = build_original_command_game_assembly_twice(output, tools, expected)
    first = built["primary"]
    repeat = built["repeat"]
    assert isinstance(first, dict) and isinstance(repeat, dict)
    contract = args.contract_path
    contract_identity = measure(contract, "original_command_game_contract")
    image_path = Path(str(first["image_path"]))
    prior_deadline = CHILD_WALL_DEADLINE
    CHILD_WALL_DEADLINE = time.monotonic() + ORIGINAL_COMMAND_GAME_CHILD_SECONDS
    try:
        contract_result = start_original_command_game_contract(contract, image_path)
    finally:
        CHILD_WALL_DEADLINE = prior_deadline
    try:
        validate_original_command_game_contract_result(contract_result)
    except ValueError as error:
        raise Failure(str(error)) from error

    image_bytes = read_bounded(image_path, IMAGE_LINKER_MAX_BYTES)
    elf_bytes = read_bounded(Path(str(first["elf_path"])), OUTPUT_BYTE_LIMIT)
    identity = manifest["memory_contract"]["image_identity"]
    assert isinstance(identity, dict)
    if not original_command_game_identity_pending(identity):
        verify_original_command_game_product(image_bytes, elf_bytes, identity)

    controls: list[str] = []
    controls.append(expect_original_command_game_control(
        "reject_changed_source",
        lambda: validate_original_command_game_manifest(manifest, source + b"\n", linker)))
    controls.append(expect_original_command_game_control(
        "reject_changed_linker",
        lambda: validate_original_command_game_manifest(manifest, source, linker + b"\n")))
    concrete_identity = {
        "program_bin_bytes": len(image_bytes),
        "program_bin_sha256": sha256_bytes(image_bytes),
        "program_elf_sha256": sha256_bytes(elf_bytes),
    }
    verify_original_command_game_product(image_bytes, elf_bytes, concrete_identity)
    changed_identity = dict(concrete_identity)
    changed_identity["program_bin_sha256"] = "0" * 64
    controls.append(expect_original_command_game_control(
        "reject_changed_product_identity",
        lambda: verify_original_command_game_product(image_bytes, elf_bytes, changed_identity)))
    changed_layout = json.loads(json.dumps(expected))
    changed_layout["layout"]["_start"] = "0x06004002"
    controls.append(expect_original_command_game_control(
        "reject_changed_expected_layout",
        lambda: check_original_command_game_layout(
            changed_layout, first["symbols"], image_bytes)))
    changed_manifest = json.loads(json.dumps(manifest))
    changed_manifest["observed_measurements"] = {"first_frame_tick": -1}
    controls.append(expect_original_command_game_control(
        "reject_changed_observed_measurements",
        lambda: validate_original_command_game_manifest(changed_manifest, source, linker)))
    changed_recipe = json.loads(json.dumps(manifest))
    changed_recipe["recipe"]["assembler"] = ["xgcc", "-O2"]
    controls.append(expect_original_command_game_control(
        "reject_changed_recipe",
        lambda: validate_original_command_game_manifest(changed_recipe, source, linker)))
    changed_tool_identity = json.loads(json.dumps(manifest))
    changed_tool_identity["toolchain_provenance"]["local_executable_sha256"][
        "binutils/readelf"] = "not-a-hex"
    controls.append(expect_original_command_game_control(
        "reject_malformed_tool_identity",
        lambda: validate_original_command_game_manifest(changed_tool_identity, source, linker)))
    if tuple(controls) != ORIGINAL_COMMAND_GAME_NEGATIVE_CONTROLS:
        raise Failure("original_command_game_controls")

    evidence: dict[str, object] = {
        "schema_version": 1,
        "status": "admitted",
        "fixture": "original-command-game",
        "source_sha256": sha256_bytes(source),
        "linker_script_sha256": sha256_bytes(linker),
        "primary": {
            "binary_size": first["image_bytes"],
            "binary_sha256": first["image_sha256"],
            "elf_sha256": first["elf_sha256"],
        },
        "repeat": {
            "binary_size": repeat["image_bytes"],
            "binary_sha256": repeat["image_sha256"],
            "elf_sha256": repeat["elf_sha256"],
        },
        "contract": {
            "path": contract.relative_to(ROOT).as_posix(),
            "size_bytes": contract_identity["size_bytes"],
            "sha256": contract_identity["sha256"],
            "run": contract_result,
        },
        "toolchain": {
            "measured": {
                "xgcc": tools.measured["xgcc"],
                "ld-new": tools.measured["ld-new"],
                "objcopy": tools.measured["objcopy"],
                "objdump": tools.measured["objdump"],
                "readelf": readelf_identity,
            },
        },
        "negative_admission_tests": controls,
    }
    report_target.write_text(json.dumps(evidence, indent=2) + "\n", encoding="utf-8")
    return ("build_sh2_kernels: pass original_command_game image_bytes=%d image_sha256=%s "
            "contract=%s report=%s") % (
                first["image_bytes"], first["image_sha256"], contract.name, report_target.name)


def load_original_vdp1_breadth_expectations() -> dict[str, object]:
    """Load the committed pinned tuple, scene and literal frame expectations."""
    expected = load_json(ORIGINAL_VDP1_BREADTH_EXPECTED,
                         "original_vdp1_breadth_expectations_unreadable")
    required = {"schema_version", "guest_source", "guest_source_sha256", "source_references",
                "breadth_tuple", "breadth_scenes", "layout", "frames",
                "observed_measurements"}
    if set(expected) != required or expected.get("schema_version") != 1 or \
            expected.get("guest_source") != "tests/fixtures/original-vdp1-breadth/program.s":
        raise Failure("original_vdp1_breadth_expectations_malformed")
    digest = expected.get("guest_source_sha256")
    if not isinstance(digest, str) or HEX64.fullmatch(digest) is None or \
            source_digest(ORIGINAL_VDP1_BREADTH_SOURCE) != digest:
        raise Failure("original_vdp1_breadth_source_digest")
    references = expected.get("source_references")
    if not isinstance(references, dict) or not references or any(
            not isinstance(key, str) or not key or not isinstance(value, str) or not value
            for key, value in references.items()):
        raise Failure("original_vdp1_breadth_source_references")
    if expected.get("breadth_tuple") != ORIGINAL_VDP1_BREADTH_TUPLE:
        raise Failure("original_vdp1_breadth_tuple_mismatch")
    if expected.get("breadth_scenes") != ORIGINAL_VDP1_BREADTH_SCENES:
        raise Failure("original_vdp1_breadth_scenes_mismatch")
    layout = expected.get("layout")
    if not isinstance(layout, dict) or not layout or \
            any(not isinstance(name, str) or not name for name in layout):
        raise Failure("original_vdp1_breadth_layout_malformed")
    for value in layout.values():
        profile6_hex(value, "original_vdp1_breadth_layout_malformed")
    if "_start" not in layout or layout["_start"] != "0x06004000":
        raise Failure("original_vdp1_breadth_entry")
    frames = expected.get("frames")
    if not isinstance(frames, list) or frames != list(ORIGINAL_VDP1_BREADTH_FRAMES):
        raise Failure("original_vdp1_breadth_frame_literals")
    if expected.get("observed_measurements") != ORIGINAL_VDP1_BREADTH_MEASUREMENTS:
        raise Failure("original_vdp1_breadth_measurements")
    return expected


def load_original_vdp1_breadth_manifest() -> dict[str, object]:
    return load_json(ORIGINAL_VDP1_BREADTH_MANIFEST,
                     "original_vdp1_breadth_manifest_unreadable")


def original_vdp1_breadth_identity_pending(identity: dict[str, object]) -> bool:
    """Task 1 records an explicit placeholder; a later run may fill the digests."""
    return (identity.get("program_bin_bytes") == 0 or
            not isinstance(identity.get("program_bin_sha256"), str) or
            HEX64.fullmatch(str(identity.get("program_bin_sha256"))) is None or
            not isinstance(identity.get("program_elf_sha256"), str) or
            HEX64.fullmatch(str(identity.get("program_elf_sha256"))) is None)


def validate_original_vdp1_breadth_manifest(manifest: dict[str, object], source: bytes,
                                            linker: bytes) -> None:
    if manifest.get("schema_version") != 1 or \
            manifest.get("fixture_name") != "original-vdp1-breadth":
        raise Failure("original_vdp1_breadth_manifest_identity")
    identity = manifest.get("source_identity")
    if not isinstance(identity, dict) or \
            identity.get("program") != "tests/fixtures/original-vdp1-breadth/program.s" or \
            identity.get("program_sha256") != sha256_bytes(source) or \
            identity.get("linker_script") != "tests/fixtures/sh2-tracer/workram-h.ld" or \
            identity.get("linker_script_sha256") != sha256_bytes(linker):
        raise Failure("original_vdp1_breadth_source_identity")
    provenance = manifest.get("toolchain_provenance")
    if not isinstance(provenance, dict) or provenance.get("version") != EXPECTED_VERSION or \
            provenance.get("archive_sha256") != \
            "154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff":
        raise Failure("original_vdp1_breadth_tool_identity")
    identities = provenance.get("local_executable_sha256")
    if not isinstance(identities, dict) or not identities or \
            any(not isinstance(entry, str) or HEX64.fullmatch(entry) is None
                for entry in identities.values()):
        raise Failure("original_vdp1_breadth_tool_identity")
    if manifest.get("recipe") != ORIGINAL_VDP1_BREADTH_RECIPE:
        raise Failure("original_vdp1_breadth_recipe")
    memory = manifest.get("memory_contract")
    if not isinstance(memory, dict) or memory.get("elf_entry") != "0x06004000" or \
            memory.get("image_capacity_bytes") != 65536:
        raise Failure("original_vdp1_breadth_memory")
    product = memory.get("image_identity")
    if not isinstance(product, dict) or set(product) != {
            "program_bin_bytes", "program_bin_sha256", "program_elf_sha256"}:
        raise Failure("original_vdp1_breadth_product_fields")
    if not original_vdp1_breadth_identity_pending(product):
        if type(product["program_bin_bytes"]) is not int or \
                not 0 < product["program_bin_bytes"] <= IMAGE_LINKER_MAX_BYTES or \
                any(not isinstance(product[key], str) or HEX64.fullmatch(product[key]) is None
                    for key in ("program_bin_sha256", "program_elf_sha256")):
            raise Failure("original_vdp1_breadth_product_fields")
    if manifest.get("breadth_tuple") != ORIGINAL_VDP1_BREADTH_TUPLE:
        raise Failure("original_vdp1_breadth_tuple")
    if manifest.get("breadth_scenes") != ORIGINAL_VDP1_BREADTH_SCENES:
        raise Failure("original_vdp1_breadth_scenes")
    if manifest.get("frames") != list(ORIGINAL_VDP1_BREADTH_FRAMES):
        raise Failure("original_vdp1_breadth_frame_literals")
    observed = manifest.get("observed_measurements")
    if observed is not None and observed != ORIGINAL_VDP1_BREADTH_MEASUREMENTS:
        raise Failure("original_vdp1_breadth_measurements")


def verify_original_vdp1_breadth_product(image: bytes, elf: bytes,
                                         identity: dict[str, object]) -> None:
    if len(image) != identity.get("program_bin_bytes"):
        raise Failure("original_vdp1_breadth_product_size")
    if sha256_bytes(image) != identity.get("program_bin_sha256"):
        raise Failure("original_vdp1_breadth_product_binary")
    if sha256_bytes(elf) != identity.get("program_elf_sha256"):
        raise Failure("original_vdp1_breadth_product_elf")


def parse_original_vdp1_breadth_symbols(text: str) -> dict[str, int]:
    symbols: dict[str, int] = {}
    for line in text.splitlines():
        fields = line.split()
        if len(fields) >= 5 and re.fullmatch(r"[0-9a-fA-F]+", fields[0]) and ".text" in fields:
            name = fields[-1]
            if re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", name) is None:
                continue
            if name in symbols:
                raise Failure("original_vdp1_breadth_symbol_duplicate:" + name)
            symbols[name] = int(fields[0], 16)
    if "_start" not in symbols:
        raise Failure("original_vdp1_breadth_symbols_missing")
    return symbols


def check_original_vdp1_breadth_layout(expected: dict[str, object], symbols: dict[str, int],
                                       image: bytes) -> None:
    layout = expected["layout"]
    assert isinstance(layout, dict)
    for name, value in layout.items():
        if name not in symbols:
            raise Failure("original_vdp1_breadth_layout_missing:" + name)
        if symbols[name] != profile6_hex(value, "original_vdp1_breadth_layout_malformed"):
            raise Failure("original_vdp1_breadth_layout_mismatch:" + name)
    if not image:
        raise Failure("original_vdp1_breadth_image_empty")


def original_vdp1_breadth_argv(recipe_step: list[str], replacements: dict[str, str]) -> list[str]:
    """Map one manifest recipe step to the exact argv; flags pass through unchanged."""
    return [replacements.get(token, token) for token in recipe_step]


def build_original_vdp1_breadth_assembly(output: Path, tools: Toolset,
                                         expected: dict[str, object]) -> dict[str, object]:
    """Assemble, link and convert the original breadth guest without executing it."""
    safe_build_directory(output)
    object_path = safe_build_leaf(output / "program.o")
    elf_path = safe_build_leaf(output / "program.elf")
    image_path = safe_build_leaf(output / "program.bin")
    replacements = {
        "xgcc": str(tools.paths["xgcc"]),
        "-B<build>/tools/": "-B" + str(tools.gcc_root) + "/",
        "tests/fixtures/original-vdp1-breadth/program.s": str(ORIGINAL_VDP1_BREADTH_SOURCE),
        "program.o": str(object_path),
        "ld-new": str(tools.paths["ld-new"]),
        "tests/fixtures/sh2-tracer/workram-h.ld": str(LINKER),
        "program.elf": str(elf_path),
        "objcopy": str(tools.paths["objcopy"]),
        "program.bin": str(image_path),
    }
    run_tool(original_vdp1_breadth_argv(ORIGINAL_VDP1_BREADTH_RECIPE["assembler"], replacements),
             "original_vdp1_breadth_assembler")
    run_tool(original_vdp1_breadth_argv(ORIGINAL_VDP1_BREADTH_RECIPE["linker"], replacements),
             "original_vdp1_breadth_linker")
    run_tool(original_vdp1_breadth_argv(ORIGINAL_VDP1_BREADTH_RECIPE["raw_image"], replacements),
             "original_vdp1_breadth_objcopy")
    header = run_tool([str(tools.paths["objdump"]), "-f", str(elf_path)],
                      "original_vdp1_breadth_objdump").decode("utf-8", "replace")
    sections = run_tool([str(tools.paths["objdump"]), "-h", str(elf_path)],
                        "original_vdp1_breadth_objdump").decode("utf-8", "replace")
    symbol_text = run_tool([str(tools.paths["objdump"]), "-t", str(elf_path)],
                           "original_vdp1_breadth_objdump").decode("utf-8", "replace")
    if re.search(r"file format (\S+)", header) is None or \
            re.search(r"file format (\S+)", header).group(1) != "elf32-sh":
        raise Failure("original_vdp1_breadth_elf_not_big_endian_sh")
    if re.search(r"architecture:\s+sh2\b", header) is None:
        raise Failure("original_vdp1_breadth_elf_not_sh2")
    if re.search(r"start address 0x0*" + format(IMAGE_BASE, "x") + r"\b", header) is None:
        raise Failure("original_vdp1_breadth_elf_entry")
    check_sections(parse_sections(sections))
    symbols = parse_original_vdp1_breadth_symbols(symbol_text)
    data = read_bounded(image_path, IMAGE_LINKER_MAX_BYTES)
    if len(data) == 0 or len(data) % 2 != 0 or len(data) > IMAGE_LINKER_MAX_BYTES:
        raise Failure("original_vdp1_breadth_image_size")
    check_original_vdp1_breadth_layout(expected, symbols, data)
    elf_data = read_bounded(elf_path, OUTPUT_BYTE_LIMIT)
    return {"image_bytes": len(data), "image_sha256": sha256_bytes(data),
            "image_path": image_path, "elf_path": elf_path,
            "elf_sha256": sha256_bytes(elf_data), "symbols": symbols}


def build_original_vdp1_breadth_assembly_twice(output: Path, tools: Toolset,
                                               expected: dict[str, object]) -> dict[str, object]:
    first = build_original_vdp1_breadth_assembly(output, tools, expected)
    repeat = build_original_vdp1_breadth_assembly(output / "repeat", tools, expected)
    if first["image_sha256"] != repeat["image_sha256"] or \
            first["image_bytes"] != repeat["image_bytes"]:
        raise Failure("original_vdp1_breadth_image_not_reproducible")
    if first["elf_sha256"] != repeat["elf_sha256"]:
        raise Failure("original_vdp1_breadth_elf_not_reproducible")
    return {"primary": first, "repeat": repeat}


def expect_original_vdp1_breadth_control(name: str, compare) -> str:
    try:
        compare()
    except Failure:
        return name
    raise Failure("original_vdp1_breadth_control_accepted:" + name)


def mode_original_vdp1_breadth(args: argparse.Namespace, output: Path) -> str:
    """Assemble the original breadth guest twice and publish admitted build evidence."""
    report_target = safe_build_leaf(output / "build-evidence.json")
    if report_target.is_symlink() or (report_target.exists() and not report_target.is_file()):
        raise Failure("original_vdp1_breadth_report_path")
    report_target.unlink(missing_ok=True)
    provenance = load_json(DEFAULT_PROVENANCE, "provenance_unreadable")
    expected = load_original_vdp1_breadth_expectations()
    manifest = load_original_vdp1_breadth_manifest()
    source = read_bounded(ORIGINAL_VDP1_BREADTH_SOURCE)
    linker = read_bounded(LINKER)
    validate_original_vdp1_breadth_manifest(manifest, source, linker)
    tools = admit(DEFAULT_GCC_ROOT, provenance)
    check_host_cc(args.host_cc)
    readelf_identity = measure(BINUTILS_ROOT / "binutils/readelf", "readelf")
    built = build_original_vdp1_breadth_assembly_twice(output, tools, expected)
    first = built["primary"]
    repeat = built["repeat"]
    assert isinstance(first, dict) and isinstance(repeat, dict)

    image_bytes = read_bounded(Path(str(first["image_path"])), IMAGE_LINKER_MAX_BYTES)
    elf_bytes = read_bounded(Path(str(first["elf_path"])), OUTPUT_BYTE_LIMIT)
    identity = manifest["memory_contract"]["image_identity"]
    assert isinstance(identity, dict)
    if not original_vdp1_breadth_identity_pending(identity):
        verify_original_vdp1_breadth_product(image_bytes, elf_bytes, identity)

    controls: list[str] = []
    controls.append(expect_original_vdp1_breadth_control(
        "reject_changed_source",
        lambda: validate_original_vdp1_breadth_manifest(manifest, source + b"\n", linker)))
    controls.append(expect_original_vdp1_breadth_control(
        "reject_changed_linker",
        lambda: validate_original_vdp1_breadth_manifest(manifest, source, linker + b"\n")))
    concrete_identity = {
        "program_bin_bytes": len(image_bytes),
        "program_bin_sha256": sha256_bytes(image_bytes),
        "program_elf_sha256": sha256_bytes(elf_bytes),
    }
    verify_original_vdp1_breadth_product(image_bytes, elf_bytes, concrete_identity)
    changed_identity = dict(concrete_identity)
    changed_identity["program_bin_sha256"] = "0" * 64
    controls.append(expect_original_vdp1_breadth_control(
        "reject_changed_product_identity",
        lambda: verify_original_vdp1_breadth_product(image_bytes, elf_bytes, changed_identity)))
    changed_layout = json.loads(json.dumps(expected))
    changed_layout["layout"]["_start"] = "0x06004002"
    controls.append(expect_original_vdp1_breadth_control(
        "reject_changed_expected_layout",
        lambda: check_original_vdp1_breadth_layout(
            changed_layout, first["symbols"], image_bytes)))
    changed_manifest = json.loads(json.dumps(manifest))
    changed_manifest["observed_measurements"] = {"first_frame_tick": -1}
    controls.append(expect_original_vdp1_breadth_control(
        "reject_changed_observed_measurements",
        lambda: validate_original_vdp1_breadth_manifest(changed_manifest, source, linker)))
    changed_recipe = json.loads(json.dumps(manifest))
    changed_recipe["recipe"]["assembler"] = ["xgcc", "-O2"]
    controls.append(expect_original_vdp1_breadth_control(
        "reject_changed_recipe",
        lambda: validate_original_vdp1_breadth_manifest(changed_recipe, source, linker)))
    changed_tool_identity = json.loads(json.dumps(manifest))
    changed_tool_identity["toolchain_provenance"]["local_executable_sha256"][
        "binutils/readelf"] = "not-a-hex"
    controls.append(expect_original_vdp1_breadth_control(
        "reject_malformed_tool_identity",
        lambda: validate_original_vdp1_breadth_manifest(changed_tool_identity, source, linker)))
    if tuple(controls) != ORIGINAL_VDP1_BREADTH_NEGATIVE_CONTROLS:
        raise Failure("original_vdp1_breadth_controls")

    evidence: dict[str, object] = {
        "schema_version": 1,
        "status": "admitted",
        "fixture": "original-vdp1-breadth",
        "source_sha256": sha256_bytes(source),
        "linker_script_sha256": sha256_bytes(linker),
        "primary": {
            "binary_size": first["image_bytes"],
            "binary_sha256": first["image_sha256"],
            "elf_sha256": first["elf_sha256"],
        },
        "repeat": {
            "binary_size": repeat["image_bytes"],
            "binary_sha256": repeat["image_sha256"],
            "elf_sha256": repeat["elf_sha256"],
        },
        "image_identity": concrete_identity,
        "expected_first_frame_tick": expected["observed_measurements"]["first_frame_tick"],
        "frame_marker_pinned": list(expected["frames"]) == list(ORIGINAL_VDP1_BREADTH_FRAMES),
        "toolchain": {
            "measured": {
                "xgcc": tools.measured["xgcc"],
                "ld-new": tools.measured["ld-new"],
                "objcopy": tools.measured["objcopy"],
                "objdump": tools.measured["objdump"],
                "readelf": readelf_identity,
            },
        },
        "negative_admission_tests": controls,
    }
    report_target.write_text(json.dumps(evidence, indent=2) + "\n", encoding="utf-8")
    return ("build_sh2_kernels: pass original_vdp1_breadth image_bytes=%d image_sha256=%s "
            "report=%s") % (
                first["image_bytes"], first["image_sha256"], report_target.name)


def original_address_error_contract_path_allowed(path: str | Path) -> bool:
    """Only admit the built public-API contract in one of the two headless trees."""
    if ROOT.is_symlink() or not ROOT.is_dir():
        return False
    base = ROOT.resolve()
    candidate = Path(path)
    if not candidate.is_absolute():
        candidate = base / candidate
    if ".." in candidate.parts:
        return False
    try:
        lexical = Path(os.path.abspath(candidate))
        relative_input = lexical.relative_to(base)
        current = base
        for part in relative_input.parts:
            current = current / part
            if current.is_symlink():
                return False
        resolved = candidate.resolve(strict=True)
        info = resolved.stat()
        relative = resolved.relative_to(base).as_posix()
    except (OSError, RuntimeError, ValueError):
        return False
    if not stat.S_ISREG(info.st_mode) or not os.access(resolved, os.X_OK) or \
            relative not in ORIGINAL_ADDRESS_ERROR_CONTRACT_PATHS:
        return False
    cache = resolved.parent / "CMakeCache.txt"
    if cache.is_symlink() or not cache.is_file():
        return False
    try:
        cache_text = read_bounded(cache, CACHE_BYTE_LIMIT).decode("utf-8", errors="replace")
    except Failure:
        return False
    return all(re.findall(r"(?m)^%s:BOOL=(ON|OFF)$" % setting.split(":", 1)[0], cache_text) == ["OFF"]
               for setting in HEADLESS_CACHE_OFF)


def require_original_address_error_contract_path(path: str | Path) -> Path:
    if not original_address_error_contract_path_allowed(path):
        raise ValueError("original_address_error_contract_path")
    candidate = Path(path)
    return (candidate if candidate.is_absolute() else ROOT / candidate).resolve(strict=True)


def load_original_address_error_expectations() -> dict[str, object]:
    """Load the committed pinned vector, saved-PC, stack, SR and frame expectations."""
    expected = load_json(ORIGINAL_ADDRESS_ERROR_EXPECTED,
                         "original_address_error_expectations_unreadable")
    required = {"schema_version", "guest_source", "guest_source_sha256", "source_references",
                "input", "layout", "vector_address", "stacked_sr", "live_sr",
                "frame_marker", "observed_measurements"}
    if set(expected) != required or expected.get("schema_version") != 1 or \
            expected.get("guest_source") != "tests/fixtures/original-address-error/program.s":
        raise Failure("original_address_error_expectations_malformed")
    digest = expected.get("guest_source_sha256")
    if not isinstance(digest, str) or HEX64.fullmatch(digest) is None or \
            source_digest(ORIGINAL_ADDRESS_ERROR_SOURCE) != digest:
        raise Failure("original_address_error_source_digest")
    references = expected.get("source_references")
    if not isinstance(references, dict) or not references or any(
            not isinstance(key, str) or not key or not isinstance(value, str) or not value
            for key, value in references.items()):
        raise Failure("original_address_error_source_references")
    if not isinstance(expected.get("input"), dict) or not expected["input"]:
        raise Failure("original_address_error_input")
    layout = expected.get("layout")
    if not isinstance(layout, dict) or not layout or \
            any(not isinstance(name, str) or not name for name in layout):
        raise Failure("original_address_error_layout_malformed")
    for value in layout.values():
        profile6_hex(value, "original_address_error_layout_malformed")
    if "_start" not in layout or layout["_start"] != "0x06004000":
        raise Failure("original_address_error_entry")
    if profile6_hex(expected.get("vector_address"),
                    "original_address_error_expectations_malformed") != \
            ORIGINAL_ADDRESS_ERROR_VECTOR_ADDRESS:
        raise Failure("original_address_error_vector_address")
    if profile6_hex(expected.get("stacked_sr"),
                    "original_address_error_expectations_malformed") != \
            ORIGINAL_ADDRESS_ERROR_STACKED_SR:
        raise Failure("original_address_error_stacked_sr")
    if profile6_hex(expected.get("live_sr"),
                    "original_address_error_expectations_malformed") != \
            ORIGINAL_ADDRESS_ERROR_LIVE_SR:
        raise Failure("original_address_error_live_sr")
    marker = expected.get("frame_marker")
    if not isinstance(marker, dict) or set(marker) != {
            "width", "height", "row_stride_bytes", "rgb555_sha256", "row0"} or \
            marker.get("width") != 320 or marker.get("height") != 224 or \
            marker.get("row_stride_bytes") != 640 or \
            not isinstance(marker.get("rgb555_sha256"), str) or \
            HEX64.fullmatch(marker["rgb555_sha256"]) is None or \
            not isinstance(marker.get("row0"), list) or len(marker["row0"]) != 4:
        raise Failure("original_address_error_frame_marker")
    if expected.get("observed_measurements") != ORIGINAL_ADDRESS_ERROR_MEASUREMENTS:
        raise Failure("original_address_error_measurements")
    return expected


def load_original_address_error_manifest() -> dict[str, object]:
    return load_json(ORIGINAL_ADDRESS_ERROR_MANIFEST,
                     "original_address_error_manifest_unreadable")


def original_address_error_identity_pending(identity: dict[str, object]) -> bool:
    """The committed manifest records a placeholder; a later run may fill the digests."""
    return (identity.get("program_bin_bytes") == 0 or
            not isinstance(identity.get("program_bin_sha256"), str) or
            HEX64.fullmatch(str(identity.get("program_bin_sha256"))) is None or
            not isinstance(identity.get("program_elf_sha256"), str) or
            HEX64.fullmatch(str(identity.get("program_elf_sha256"))) is None)


def validate_original_address_error_manifest(manifest: dict[str, object], source: bytes,
                                             linker: bytes) -> None:
    if manifest.get("schema_version") != 1 or \
            manifest.get("fixture_name") != "original-address-error":
        raise Failure("original_address_error_manifest_identity")
    identity = manifest.get("source_identity")
    if not isinstance(identity, dict) or \
            identity.get("program") != "tests/fixtures/original-address-error/program.s" or \
            identity.get("program_sha256") != sha256_bytes(source) or \
            identity.get("linker_script") != "tests/fixtures/sh2-tracer/workram-h.ld" or \
            identity.get("linker_script_sha256") != sha256_bytes(linker):
        raise Failure("original_address_error_source_identity")
    provenance = manifest.get("toolchain_provenance")
    if not isinstance(provenance, dict) or provenance.get("version") != EXPECTED_VERSION or \
            provenance.get("archive_sha256") != \
            "154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff":
        raise Failure("original_address_error_tool_identity")
    identities = provenance.get("local_executable_sha256")
    if not isinstance(identities, dict) or not identities or \
            any(not isinstance(entry, str) or HEX64.fullmatch(entry) is None
                for entry in identities.values()):
        raise Failure("original_address_error_tool_identity")
    if manifest.get("recipe") != ORIGINAL_ADDRESS_ERROR_RECIPE:
        raise Failure("original_address_error_recipe")
    memory = manifest.get("memory_contract")
    if not isinstance(memory, dict) or memory.get("elf_entry") != "0x06004000" or \
            memory.get("image_capacity_bytes") != 65536:
        raise Failure("original_address_error_memory")
    product = memory.get("image_identity")
    if not isinstance(product, dict) or set(product) != {
            "program_bin_bytes", "program_bin_sha256", "program_elf_sha256"}:
        raise Failure("original_address_error_product_fields")
    if not original_address_error_identity_pending(product):
        if type(product["program_bin_bytes"]) is not int or \
                not 0 < product["program_bin_bytes"] <= IMAGE_LINKER_MAX_BYTES or \
                any(not isinstance(product[key], str) or HEX64.fullmatch(product[key]) is None
                    for key in ("program_bin_sha256", "program_elf_sha256")):
            raise Failure("original_address_error_product_fields")
    observed = manifest.get("observed_measurements")
    if observed is not None and observed != ORIGINAL_ADDRESS_ERROR_MEASUREMENTS:
        raise Failure("original_address_error_measurements")


def verify_original_address_error_product(image: bytes, elf: bytes,
                                          identity: dict[str, object]) -> None:
    if len(image) != identity.get("program_bin_bytes"):
        raise Failure("original_address_error_product_size")
    if sha256_bytes(image) != identity.get("program_bin_sha256"):
        raise Failure("original_address_error_product_binary")
    if sha256_bytes(elf) != identity.get("program_elf_sha256"):
        raise Failure("original_address_error_product_elf")


def parse_original_address_error_symbols(text: str) -> dict[str, int]:
    symbols: dict[str, int] = {}
    for line in text.splitlines():
        fields = line.split()
        if len(fields) >= 5 and re.fullmatch(r"[0-9a-fA-F]+", fields[0]) and ".text" in fields:
            name = fields[-1]
            if re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", name) is None:
                continue
            if name in symbols:
                raise Failure("original_address_error_symbol_duplicate:" + name)
            symbols[name] = int(fields[0], 16)
    if "_start" not in symbols:
        raise Failure("original_address_error_symbols_missing")
    return symbols


def check_original_address_error_layout(expected: dict[str, object], symbols: dict[str, int],
                                        image: bytes) -> None:
    layout = expected["layout"]
    assert isinstance(layout, dict)
    for name, value in layout.items():
        if name not in symbols:
            raise Failure("original_address_error_layout_missing:" + name)
        if symbols[name] != profile6_hex(value, "original_address_error_layout_malformed"):
            raise Failure("original_address_error_layout_mismatch:" + name)
    if not image:
        raise Failure("original_address_error_image_empty")


def original_address_error_argv(recipe_step: list[str], replacements: dict[str, str]) -> list[str]:
    """Map one manifest recipe step to the exact argv; flags pass through unchanged."""
    return [replacements.get(token, token) for token in recipe_step]


def build_original_address_error_assembly(output: Path, tools: Toolset,
                                          expected: dict[str, object]) -> dict[str, object]:
    """Assemble, link and convert the original address-error guest without executing it."""
    safe_build_directory(output)
    object_path = safe_build_leaf(output / "program.o")
    elf_path = safe_build_leaf(output / "program.elf")
    image_path = safe_build_leaf(output / "program.bin")
    replacements = {
        "xgcc": str(tools.paths["xgcc"]),
        "-B<build>/tools/": "-B" + str(tools.gcc_root) + "/",
        "tests/fixtures/original-address-error/program.s": str(ORIGINAL_ADDRESS_ERROR_SOURCE),
        "program.o": str(object_path),
        "ld-new": str(tools.paths["ld-new"]),
        "tests/fixtures/sh2-tracer/workram-h.ld": str(LINKER),
        "program.elf": str(elf_path),
        "objcopy": str(tools.paths["objcopy"]),
        "program.bin": str(image_path),
    }
    run_tool(original_address_error_argv(ORIGINAL_ADDRESS_ERROR_RECIPE["assembler"], replacements),
             "original_address_error_assembler")
    run_tool(original_address_error_argv(ORIGINAL_ADDRESS_ERROR_RECIPE["linker"], replacements),
             "original_address_error_linker")
    run_tool(original_address_error_argv(ORIGINAL_ADDRESS_ERROR_RECIPE["raw_image"], replacements),
             "original_address_error_objcopy")
    header = run_tool([str(tools.paths["objdump"]), "-f", str(elf_path)],
                      "original_address_error_objdump").decode("utf-8", "replace")
    sections = run_tool([str(tools.paths["objdump"]), "-h", str(elf_path)],
                        "original_address_error_objdump").decode("utf-8", "replace")
    symbol_text = run_tool([str(tools.paths["objdump"]), "-t", str(elf_path)],
                           "original_address_error_objdump").decode("utf-8", "replace")
    if re.search(r"file format (\S+)", header) is None or \
            re.search(r"file format (\S+)", header).group(1) != "elf32-sh":
        raise Failure("original_address_error_elf_not_big_endian_sh")
    if re.search(r"architecture:\s+sh2\b", header) is None:
        raise Failure("original_address_error_elf_not_sh2")
    if re.search(r"start address 0x0*" + format(IMAGE_BASE, "x") + r"\b", header) is None:
        raise Failure("original_address_error_elf_entry")
    check_sections(parse_sections(sections))
    symbols = parse_original_address_error_symbols(symbol_text)
    data = read_bounded(image_path, IMAGE_LINKER_MAX_BYTES)
    if len(data) == 0 or len(data) % 2 != 0 or len(data) > IMAGE_LINKER_MAX_BYTES:
        raise Failure("original_address_error_image_size")
    check_original_address_error_layout(expected, symbols, data)
    elf_data = read_bounded(elf_path, OUTPUT_BYTE_LIMIT)
    return {"image_bytes": len(data), "image_sha256": sha256_bytes(data),
            "image_path": image_path, "elf_path": elf_path,
            "elf_sha256": sha256_bytes(elf_data), "symbols": symbols}


def build_original_address_error_assembly_twice(output: Path, tools: Toolset,
                                                expected: dict[str, object]) -> dict[str, object]:
    first = build_original_address_error_assembly(output, tools, expected)
    repeat = build_original_address_error_assembly(output / "repeat", tools, expected)
    if first["image_sha256"] != repeat["image_sha256"] or \
            first["image_bytes"] != repeat["image_bytes"]:
        raise Failure("original_address_error_image_not_reproducible")
    if first["elf_sha256"] != repeat["elf_sha256"]:
        raise Failure("original_address_error_elf_not_reproducible")
    return {"primary": first, "repeat": repeat}


def validate_original_address_error_contract_result(result: object,
                                                    symbols: dict[str, int]) -> dict[str, object]:
    """Check the exact one-line public-API contract record against the built symbols."""
    if not isinstance(result, dict) or set(result) != {
            "status", "profile", "vector_address", "handler_address", "scenes",
            "frame", "stop_reason", "fault_kind", "progress"}:
        raise ValueError("original_address_error_result_schema")
    if result["status"] != "pass":
        raise ValueError("original_address_error_result_status")
    if not _is_int(result["profile"]) or result["profile"] != 10:
        raise ValueError("original_address_error_result_profile")
    if not _is_int(result["vector_address"]) or \
            result["vector_address"] != ORIGINAL_ADDRESS_ERROR_VECTOR_ADDRESS:
        raise ValueError("original_address_error_result_vector")
    if not _is_int(result["handler_address"]) or \
            result["handler_address"] != symbols.get("_address_error_handler"):
        raise ValueError("original_address_error_result_handler")
    scenes = result["scenes"]
    if not isinstance(scenes, list) or len(scenes) != 3:
        raise ValueError("original_address_error_result_scenes")
    expected_saved = [symbols.get("_scene0_fault"), symbols.get("_scene1_fault"),
                      (symbols.get("_fetch_recovery") or 0) + 1]
    for index, scene in enumerate(scenes):
        if not isinstance(scene, dict) or set(scene) != {
                "index", "kind", "saved_pc", "stacked_sr", "live_sr"}:
            raise ValueError("original_address_error_result_scene_schema")
        if not _is_int(scene["index"]) or scene["index"] != index:
            raise ValueError("original_address_error_result_scene_index")
        if not _is_int(scene["kind"]) or scene["kind"] != index + 1:
            raise ValueError("original_address_error_result_kind")
        if not _is_int(scene["saved_pc"]) or scene["saved_pc"] != expected_saved[index]:
            raise ValueError("original_address_error_result_saved_pc")
        if not _is_int(scene["stacked_sr"]) or \
                scene["stacked_sr"] != ORIGINAL_ADDRESS_ERROR_STACKED_SR:
            raise ValueError("original_address_error_result_stacked_sr")
        if not _is_int(scene["live_sr"]) or \
                scene["live_sr"] != ORIGINAL_ADDRESS_ERROR_LIVE_SR:
            raise ValueError("original_address_error_result_live_sr")
    frame = result["frame"]
    if not isinstance(frame, dict) or set(frame) != {
            "frame_id", "width", "height", "row_stride_bytes", "rgb555_sha256"}:
        raise ValueError("original_address_error_result_frame_schema")
    if not _is_int(frame["frame_id"]) or frame["frame_id"] != \
            ORIGINAL_ADDRESS_ERROR_MEASUREMENTS["frame_id"] or \
            frame["width"] != 320 or frame["height"] != 224 or \
            frame["row_stride_bytes"] != 640 or \
            not isinstance(frame["rgb555_sha256"], str) or \
            HEX64.fullmatch(frame["rgb555_sha256"]) is None:
        raise ValueError("original_address_error_result_frame")
    if result["stop_reason"] != "waiting_for_interrupt":
        raise ValueError("original_address_error_result_stop")
    if not _is_int(result["fault_kind"]) or result["fault_kind"] != 0:
        raise ValueError("original_address_error_result_fault")
    if not _is_int(result["progress"]) or result["progress"] != 3:
        raise ValueError("original_address_error_result_progress")
    return result


def start_original_address_error_contract(contract: Path, image: Path) -> dict[str, object]:
    argv = [str(contract), "--fixture", str(image)]
    status, stdout, stderr = run_child(argv, "original_address_error_contract",
                                       timeout=ORIGINAL_ADDRESS_ERROR_CHILD_SECONDS)
    if status != 0 or stderr:
        raise Failure("original_address_error_contract_exit")
    return parse_json_line(stdout, "original_address_error_contract_record")


def expect_original_address_error_control(name: str, compare) -> str:
    try:
        compare()
    except Failure:
        return name
    raise Failure("original_address_error_control_accepted:" + name)


def mode_original_address_error(args: argparse.Namespace, output: Path) -> str:
    """Assemble the original address-error guest twice, run the public contract and publish evidence."""
    global CHILD_WALL_DEADLINE
    report_target = safe_build_leaf(output / "build-evidence.json")
    if report_target.is_symlink() or (report_target.exists() and not report_target.is_file()):
        raise Failure("original_address_error_report_path")
    report_target.unlink(missing_ok=True)
    provenance = load_json(DEFAULT_PROVENANCE, "provenance_unreadable")
    expected = load_original_address_error_expectations()
    manifest = load_original_address_error_manifest()
    source = read_bounded(ORIGINAL_ADDRESS_ERROR_SOURCE)
    linker = read_bounded(LINKER)
    validate_original_address_error_manifest(manifest, source, linker)
    tools = admit(DEFAULT_GCC_ROOT, provenance)
    check_host_cc(args.host_cc)
    readelf_identity = measure(BINUTILS_ROOT / "binutils/readelf", "readelf")
    built = build_original_address_error_assembly_twice(output, tools, expected)
    first = built["primary"]
    repeat = built["repeat"]
    assert isinstance(first, dict) and isinstance(repeat, dict)
    contract = args.contract_path
    contract_identity = measure(contract, "original_address_error_contract")
    image_path = Path(str(first["image_path"]))
    symbols = first["symbols"]
    assert isinstance(symbols, dict)
    prior_deadline = CHILD_WALL_DEADLINE
    CHILD_WALL_DEADLINE = time.monotonic() + ORIGINAL_ADDRESS_ERROR_CHILD_SECONDS
    try:
        contract_result = start_original_address_error_contract(contract, image_path)
    finally:
        CHILD_WALL_DEADLINE = prior_deadline
    try:
        validate_original_address_error_contract_result(contract_result, symbols)
    except ValueError as error:
        raise Failure(str(error)) from error

    image_bytes = read_bounded(image_path, IMAGE_LINKER_MAX_BYTES)
    elf_bytes = read_bounded(Path(str(first["elf_path"])), OUTPUT_BYTE_LIMIT)
    identity = manifest["memory_contract"]["image_identity"]
    assert isinstance(identity, dict)
    if not original_address_error_identity_pending(identity):
        verify_original_address_error_product(image_bytes, elf_bytes, identity)

    controls: list[str] = []
    controls.append(expect_original_address_error_control(
        "reject_changed_source",
        lambda: validate_original_address_error_manifest(manifest, source + b"\n", linker)))
    controls.append(expect_original_address_error_control(
        "reject_changed_linker",
        lambda: validate_original_address_error_manifest(manifest, source, linker + b"\n")))
    concrete_identity = {
        "program_bin_bytes": len(image_bytes),
        "program_bin_sha256": sha256_bytes(image_bytes),
        "program_elf_sha256": sha256_bytes(elf_bytes),
    }
    verify_original_address_error_product(image_bytes, elf_bytes, concrete_identity)
    changed_identity = dict(concrete_identity)
    changed_identity["program_bin_sha256"] = "0" * 64
    controls.append(expect_original_address_error_control(
        "reject_changed_product_identity",
        lambda: verify_original_address_error_product(image_bytes, elf_bytes, changed_identity)))
    changed_layout = json.loads(json.dumps(expected))
    changed_layout["layout"]["_start"] = "0x06004002"
    controls.append(expect_original_address_error_control(
        "reject_changed_expected_layout",
        lambda: check_original_address_error_layout(
            changed_layout, symbols, image_bytes)))
    changed_manifest = json.loads(json.dumps(manifest))
    changed_manifest["observed_measurements"] = {"frame_id": -1}
    controls.append(expect_original_address_error_control(
        "reject_changed_observed_measurements",
        lambda: validate_original_address_error_manifest(changed_manifest, source, linker)))
    changed_recipe = json.loads(json.dumps(manifest))
    changed_recipe["recipe"]["assembler"] = ["xgcc", "-O2"]
    controls.append(expect_original_address_error_control(
        "reject_changed_recipe",
        lambda: validate_original_address_error_manifest(changed_recipe, source, linker)))
    changed_tool_identity = json.loads(json.dumps(manifest))
    changed_tool_identity["toolchain_provenance"]["local_executable_sha256"][
        "binutils/readelf"] = "not-a-hex"
    controls.append(expect_original_address_error_control(
        "reject_malformed_tool_identity",
        lambda: validate_original_address_error_manifest(changed_tool_identity, source, linker)))
    if tuple(controls) != ORIGINAL_ADDRESS_ERROR_NEGATIVE_CONTROLS:
        raise Failure("original_address_error_controls")

    evidence: dict[str, object] = {
        "schema_version": 1,
        "status": "admitted",
        "fixture": "original-address-error",
        "source_sha256": sha256_bytes(source),
        "linker_script_sha256": sha256_bytes(linker),
        "primary": {
            "binary_size": first["image_bytes"],
            "binary_sha256": first["image_sha256"],
            "elf_sha256": first["elf_sha256"],
        },
        "repeat": {
            "binary_size": repeat["image_bytes"],
            "binary_sha256": repeat["image_sha256"],
            "elf_sha256": repeat["elf_sha256"],
        },
        "contract": {
            "path": contract.relative_to(ROOT).as_posix(),
            "size_bytes": contract_identity["size_bytes"],
            "sha256": contract_identity["sha256"],
            "run": contract_result,
        },
        "toolchain": {
            "measured": {
                "xgcc": tools.measured["xgcc"],
                "ld-new": tools.measured["ld-new"],
                "objcopy": tools.measured["objcopy"],
                "objdump": tools.measured["objdump"],
                "readelf": readelf_identity,
            },
        },
        "negative_admission_tests": controls,
    }
    report_target.write_text(json.dumps(evidence, indent=2) + "\n", encoding="utf-8")
    return ("build_sh2_kernels: pass original_address_error image_bytes=%d image_sha256=%s "
            "contract=%s report=%s") % (
                first["image_bytes"], first["image_sha256"], contract.name, report_target.name)


def original_nbg1_game_contract_path_allowed(path: str | Path) -> bool:
    """Only admit the built public-API contract in one of the two headless trees."""
    if ROOT.is_symlink() or not ROOT.is_dir():
        return False
    base = ROOT.resolve()
    candidate = Path(path)
    if not candidate.is_absolute():
        candidate = base / candidate
    if ".." in candidate.parts:
        return False
    try:
        lexical = Path(os.path.abspath(candidate))
        relative_input = lexical.relative_to(base)
        current = base
        for part in relative_input.parts:
            current = current / part
            if current.is_symlink():
                return False
        resolved = candidate.resolve(strict=True)
        info = resolved.stat()
        relative = resolved.relative_to(base).as_posix()
    except (OSError, RuntimeError, ValueError):
        return False
    if not stat.S_ISREG(info.st_mode) or not os.access(resolved, os.X_OK) or \
            relative not in ORIGINAL_NBG1_GAME_CONTRACT_PATHS:
        return False
    cache = resolved.parent / "CMakeCache.txt"
    if cache.is_symlink() or not cache.is_file():
        return False
    try:
        cache_text = read_bounded(cache, CACHE_BYTE_LIMIT).decode("utf-8", errors="replace")
    except Failure:
        return False
    return all(re.findall(r"(?m)^%s:BOOL=(ON|OFF)$" % setting.split(":", 1)[0], cache_text) == ["OFF"]
               for setting in HEADLESS_CACHE_OFF)


def require_original_nbg1_game_contract_path(path: str | Path) -> Path:
    if not original_nbg1_game_contract_path_allowed(path):
        raise ValueError("original_nbg1_game_contract_path")
    candidate = Path(path)
    return (candidate if candidate.is_absolute() else ROOT / candidate).resolve(strict=True)


def load_original_nbg1_expectations() -> dict[str, object]:
    """Load the committed per-scene input, layout and frame-marker expectations."""
    expected = load_json(ORIGINAL_NBG1_GAME_EXPECTED,
                         "original_nbg1_game_expectations_unreadable")
    required = {"schema_version", "guest_source", "guest_source_sha256", "source_references",
                "input", "layout", "frame_marker", "observed_measurements"}
    if set(expected) != required or expected.get("schema_version") != 1 or \
            expected.get("guest_source") != "tests/fixtures/original-nbg1-game/program.s":
        raise Failure("original_nbg1_game_expectations_malformed")
    digest = expected.get("guest_source_sha256")
    if not isinstance(digest, str) or HEX64.fullmatch(digest) is None or \
            source_digest(ORIGINAL_NBG1_GAME_SOURCE) != digest:
        raise Failure("original_nbg1_game_source_digest")
    references = expected.get("source_references")
    if not isinstance(references, dict) or not references or any(
            not isinstance(key, str) or not key or not isinstance(value, str) or not value
            for key, value in references.items()):
        raise Failure("original_nbg1_game_source_references")
    if not isinstance(expected.get("input"), dict) or not expected["input"]:
        raise Failure("original_nbg1_game_input")
    layout = expected.get("layout")
    required_layout = {"_start", "_halt"} | {"_" + name for name in ORIGINAL_NBG1_GAME_SCENES}
    if not isinstance(layout, dict) or set(layout) != required_layout:
        raise Failure("original_nbg1_game_layout_malformed")
    for value in layout.values():
        profile6_hex(value, "original_nbg1_game_layout_malformed")
    if layout["_start"] != "0x06004000":
        raise Failure("original_nbg1_game_entry")
    marker = expected.get("frame_marker")
    if not isinstance(marker, dict) or set(marker) != {
            "width", "height", "row_stride_bytes", "rgb555_sha256", "row0"} or \
            marker.get("width") != 320 or marker.get("height") != 224 or \
            marker.get("row_stride_bytes") != 640 or \
            not isinstance(marker.get("rgb555_sha256"), str) or \
            HEX64.fullmatch(marker["rgb555_sha256"]) is None or \
            not isinstance(marker.get("row0"), list) or len(marker["row0"]) != 4 or \
            any(not isinstance(word, str) or re.fullmatch(r"0x[0-9a-f]{1,4}", word) is None
                for word in marker["row0"]):
        raise Failure("original_nbg1_game_frame_marker")
    if expected.get("observed_measurements") != ORIGINAL_NBG1_GAME_MEASUREMENTS:
        raise Failure("original_nbg1_game_measurements")
    return expected


def load_original_nbg1_game_manifest() -> dict[str, object]:
    return load_json(ORIGINAL_NBG1_GAME_MANIFEST,
                     "original_nbg1_game_manifest_unreadable")


def original_nbg1_game_identity_pending(identity: dict[str, object]) -> bool:
    """The committed manifest records a placeholder; a later run may fill the digests."""
    return (identity.get("program_bin_bytes") == 0 or
            not isinstance(identity.get("program_bin_sha256"), str) or
            HEX64.fullmatch(str(identity.get("program_bin_sha256"))) is None or
            not isinstance(identity.get("program_elf_sha256"), str) or
            HEX64.fullmatch(str(identity.get("program_elf_sha256"))) is None)


def validate_original_nbg1_game_manifest(manifest: dict[str, object], source: bytes,
                                         linker: bytes) -> None:
    if manifest.get("schema_version") != 1 or \
            manifest.get("fixture_name") != "original-nbg1-game":
        raise Failure("original_nbg1_game_manifest_identity")
    identity = manifest.get("source_identity")
    if not isinstance(identity, dict) or \
            identity.get("program") != "tests/fixtures/original-nbg1-game/program.s" or \
            identity.get("program_sha256") != sha256_bytes(source) or \
            identity.get("linker_script") != "tests/fixtures/sh2-tracer/workram-h.ld" or \
            identity.get("linker_script_sha256") != sha256_bytes(linker):
        raise Failure("original_nbg1_game_source_identity")
    provenance = manifest.get("toolchain_provenance")
    if not isinstance(provenance, dict) or provenance.get("version") != EXPECTED_VERSION or \
            provenance.get("archive_sha256") != \
            "154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff":
        raise Failure("original_nbg1_game_tool_identity")
    identities = provenance.get("local_executable_sha256")
    if not isinstance(identities, dict) or not identities or \
            any(not isinstance(entry, str) or HEX64.fullmatch(entry) is None
                for entry in identities.values()):
        raise Failure("original_nbg1_game_tool_identity")
    if manifest.get("recipe") != ORIGINAL_NBG1_GAME_RECIPE:
        raise Failure("original_nbg1_game_recipe")
    memory = manifest.get("memory_contract")
    if not isinstance(memory, dict) or memory.get("elf_entry") != "0x06004000" or \
            memory.get("image_capacity_bytes") != 65536:
        raise Failure("original_nbg1_game_memory")
    product = memory.get("image_identity")
    if not isinstance(product, dict) or set(product) != {
            "program_bin_bytes", "program_bin_sha256", "program_elf_sha256"}:
        raise Failure("original_nbg1_game_product_fields")
    if not original_nbg1_game_identity_pending(product):
        if type(product["program_bin_bytes"]) is not int or \
                not 0 < product["program_bin_bytes"] <= IMAGE_LINKER_MAX_BYTES or \
                any(not isinstance(product[key], str) or HEX64.fullmatch(product[key]) is None
                    for key in ("program_bin_sha256", "program_elf_sha256")):
            raise Failure("original_nbg1_game_product_fields")
    if manifest.get("scene_count") != len(ORIGINAL_NBG1_GAME_SCENES) or \
            manifest.get("scene_names") != list(ORIGINAL_NBG1_GAME_SCENES):
        raise Failure("original_nbg1_game_scene_names")
    if manifest.get("negative_admission_tests") != \
            list(ORIGINAL_NBG1_GAME_NEGATIVE_CONTROLS):
        raise Failure("original_nbg1_game_negative_controls")
    observed = manifest.get("observed_measurements")
    if observed is not None and observed != ORIGINAL_NBG1_GAME_MEASUREMENTS:
        raise Failure("original_nbg1_game_measurements")


def verify_original_nbg1_game_product(image: bytes, elf: bytes,
                                      identity: dict[str, object]) -> None:
    if len(image) != identity.get("program_bin_bytes"):
        raise Failure("original_nbg1_game_product_size")
    if sha256_bytes(image) != identity.get("program_bin_sha256"):
        raise Failure("original_nbg1_game_product_binary")
    if sha256_bytes(elf) != identity.get("program_elf_sha256"):
        raise Failure("original_nbg1_game_product_elf")


def parse_original_nbg1_game_symbols(text: str) -> dict[str, int]:
    symbols: dict[str, int] = {}
    for line in text.splitlines():
        fields = line.split()
        if len(fields) >= 5 and re.fullmatch(r"[0-9a-fA-F]+", fields[0]) and ".text" in fields:
            name = fields[-1]
            if re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", name) is None:
                continue
            if name in symbols:
                raise Failure("original_nbg1_game_symbol_duplicate:" + name)
            symbols[name] = int(fields[0], 16)
    if "_start" not in symbols:
        raise Failure("original_nbg1_game_symbols_missing")
    return symbols


def check_original_nbg1_game_layout(expected: dict[str, object], symbols: dict[str, int],
                                    image: bytes) -> None:
    layout = expected["layout"]
    assert isinstance(layout, dict)
    for name, value in layout.items():
        if name not in symbols:
            raise Failure("original_nbg1_game_layout_missing:" + name)
        if symbols[name] != profile6_hex(value, "original_nbg1_game_layout_malformed"):
            raise Failure("original_nbg1_game_layout_mismatch:" + name)
    if not image:
        raise Failure("original_nbg1_game_image_empty")


def original_nbg1_game_argv(recipe_step: list[str], replacements: dict[str, str]) -> list[str]:
    """Map one manifest recipe step to the exact argv; flags pass through unchanged."""
    return [replacements.get(token, token) for token in recipe_step]


def build_original_nbg1_game_assembly(output: Path, tools: Toolset,
                                      expected: dict[str, object]) -> dict[str, object]:
    """Assemble, link and convert the original dual-plane guest without executing it."""
    safe_build_directory(output)
    object_path = safe_build_leaf(output / "program.o")
    elf_path = safe_build_leaf(output / "program.elf")
    image_path = safe_build_leaf(output / "program.bin")
    replacements = {
        "xgcc": str(tools.paths["xgcc"]),
        "-B<build>/tools/": "-B" + str(tools.gcc_root) + "/",
        "tests/fixtures/original-nbg1-game/program.s": str(ORIGINAL_NBG1_GAME_SOURCE),
        "program.o": str(object_path),
        "ld-new": str(tools.paths["ld-new"]),
        "tests/fixtures/sh2-tracer/workram-h.ld": str(LINKER),
        "program.elf": str(elf_path),
        "objcopy": str(tools.paths["objcopy"]),
        "program.bin": str(image_path),
    }
    run_tool(original_nbg1_game_argv(ORIGINAL_NBG1_GAME_RECIPE["assembler"], replacements),
             "original_nbg1_game_assembler")
    run_tool(original_nbg1_game_argv(ORIGINAL_NBG1_GAME_RECIPE["linker"], replacements),
             "original_nbg1_game_linker")
    run_tool(original_nbg1_game_argv(ORIGINAL_NBG1_GAME_RECIPE["raw_image"], replacements),
             "original_nbg1_game_objcopy")
    header = run_tool([str(tools.paths["objdump"]), "-f", str(elf_path)],
                      "original_nbg1_game_objdump").decode("utf-8", "replace")
    sections = run_tool([str(tools.paths["objdump"]), "-h", str(elf_path)],
                        "original_nbg1_game_objdump").decode("utf-8", "replace")
    symbol_text = run_tool([str(tools.paths["objdump"]), "-t", str(elf_path)],
                           "original_nbg1_game_objdump").decode("utf-8", "replace")
    if re.search(r"file format (\S+)", header) is None or \
            re.search(r"file format (\S+)", header).group(1) != "elf32-sh":
        raise Failure("original_nbg1_game_elf_not_big_endian_sh")
    if re.search(r"architecture:\s+sh2\b", header) is None:
        raise Failure("original_nbg1_game_elf_not_sh2")
    if re.search(r"start address 0x0*" + format(IMAGE_BASE, "x") + r"\b", header) is None:
        raise Failure("original_nbg1_game_elf_entry")
    check_sections(parse_sections(sections))
    symbols = parse_original_nbg1_game_symbols(symbol_text)
    data = read_bounded(image_path, IMAGE_LINKER_MAX_BYTES)
    if len(data) == 0 or len(data) % 2 != 0 or len(data) > IMAGE_LINKER_MAX_BYTES:
        raise Failure("original_nbg1_game_image_size")
    check_original_nbg1_game_layout(expected, symbols, data)
    elf_data = read_bounded(elf_path, OUTPUT_BYTE_LIMIT)
    return {"image_bytes": len(data), "image_sha256": sha256_bytes(data),
            "image_path": image_path, "elf_path": elf_path,
            "elf_sha256": sha256_bytes(elf_data), "symbols": symbols}


def build_original_nbg1_game_assembly_twice(output: Path, tools: Toolset,
                                            expected: dict[str, object]) -> dict[str, object]:
    first = build_original_nbg1_game_assembly(output, tools, expected)
    repeat = build_original_nbg1_game_assembly(output / "repeat", tools, expected)
    if first["image_sha256"] != repeat["image_sha256"] or \
            first["image_bytes"] != repeat["image_bytes"]:
        raise Failure("original_nbg1_game_image_not_reproducible")
    if first["elf_sha256"] != repeat["elf_sha256"]:
        raise Failure("original_nbg1_game_elf_not_reproducible")
    return {"primary": first, "repeat": repeat}


def validate_original_nbg1_contract_result(result: object,
                                           symbols: dict[str, int],
                                           expected: dict[str, object]) -> dict[str, object]:
    """Check the exact one-line public-API contract record against the built symbols."""
    if not isinstance(result, dict) or set(result) != {
            "status", "profile", "frames", "scenes", "first_frame_tick",
            "stop_reason", "fault_kind"}:
        raise ValueError("original_nbg1_game_result_schema")
    if result["status"] != "pass":
        raise ValueError("original_nbg1_game_result_status")
    if not _is_int(result["profile"]) or result["profile"] != 11:
        raise ValueError("original_nbg1_game_result_profile")
    frames = result["frames"]
    if not isinstance(frames, list) or len(frames) != len(ORIGINAL_NBG1_GAME_SCENES):
        raise ValueError("original_nbg1_game_result_frames")
    for index, frame in enumerate(frames):
        if not isinstance(frame, dict) or set(frame) != {"capture_index", "rgb555_sha256"}:
            raise ValueError("original_nbg1_game_result_frame_schema")
        if not _is_int(frame["capture_index"]) or frame["capture_index"] != index:
            raise ValueError("original_nbg1_game_result_frame_index")
        if not isinstance(frame["rgb555_sha256"], str) or \
                HEX64.fullmatch(frame["rgb555_sha256"]) is None:
            raise ValueError("original_nbg1_game_result_frame_digest")
    scenes = result["scenes"]
    if not isinstance(scenes, list) or len(scenes) != len(ORIGINAL_NBG1_GAME_SCENES):
        raise ValueError("original_nbg1_game_result_scenes")
    for index, scene in enumerate(scenes):
        if not isinstance(scene, dict) or \
                set(scene) != {"frame_id", "capture_index", "tick"}:
            raise ValueError("original_nbg1_game_result_scene_schema")
        if not _is_int(scene["frame_id"]) or scene["frame_id"] != index + 1:
            raise ValueError("original_nbg1_game_result_frame_id")
        if not _is_int(scene["capture_index"]) or scene["capture_index"] != index:
            raise ValueError("original_nbg1_game_result_scene_index")
        if not _is_int(scene["tick"]) or scene["tick"] <= 0:
            raise ValueError("original_nbg1_game_result_tick")
        if index and scene["tick"] <= scenes[index - 1]["tick"]:
            raise ValueError("original_nbg1_game_result_tick_order")
    if not _is_int(result["first_frame_tick"]) or \
            result["first_frame_tick"] != scenes[0]["tick"]:
        raise ValueError("original_nbg1_game_result_first_tick")
    if result["stop_reason"] != "waiting_for_interrupt":
        raise ValueError("original_nbg1_game_result_stop")
    if not _is_int(result["fault_kind"]) or result["fault_kind"] != 0:
        raise ValueError("original_nbg1_game_result_fault")
    marker = expected["frame_marker"]
    assert isinstance(marker, dict)
    pinned = marker["rgb555_sha256"]
    if pinned != "0" * 64 and frames[-1]["rgb555_sha256"] != pinned:
        raise ValueError("original_nbg1_game_result_frame_marker")
    return result


def start_original_nbg1_game_contract(contract: Path, image: Path) -> dict[str, object]:
    argv = [str(contract), "--fixture", str(image)]
    status, stdout, stderr = run_child(argv, "original_nbg1_game_contract",
                                       timeout=ORIGINAL_NBG1_GAME_CHILD_SECONDS)
    if status != 0 or stderr:
        raise Failure("original_nbg1_game_contract_exit")
    return parse_json_line(stdout, "original_nbg1_game_contract_record")


def expect_original_nbg1_game_control(name: str, compare) -> str:
    try:
        compare()
    except Failure:
        return name
    raise Failure("original_nbg1_game_control_accepted:" + name)


def mode_original_nbg1_game(args: argparse.Namespace, output: Path) -> str:
    """Assemble the original dual-plane guest twice, run the public contract and publish evidence."""
    global CHILD_WALL_DEADLINE
    report_target = safe_build_leaf(output / "build-evidence.json")
    if report_target.is_symlink() or (report_target.exists() and not report_target.is_file()):
        raise Failure("original_nbg1_game_report_path")
    report_target.unlink(missing_ok=True)
    provenance = load_json(DEFAULT_PROVENANCE, "provenance_unreadable")
    expected = load_original_nbg1_expectations()
    manifest = load_original_nbg1_game_manifest()
    source = read_bounded(ORIGINAL_NBG1_GAME_SOURCE)
    linker = read_bounded(LINKER)
    validate_original_nbg1_game_manifest(manifest, source, linker)
    tools = admit(DEFAULT_GCC_ROOT, provenance)
    check_host_cc(args.host_cc)
    readelf_identity = measure(BINUTILS_ROOT / "binutils/readelf", "readelf")
    built = build_original_nbg1_game_assembly_twice(output, tools, expected)
    first = built["primary"]
    repeat = built["repeat"]
    assert isinstance(first, dict) and isinstance(repeat, dict)
    contract = args.contract_path
    contract_identity = measure(contract, "original_nbg1_game_contract")
    image_path = Path(str(first["image_path"]))
    symbols = first["symbols"]
    assert isinstance(symbols, dict)
    prior_deadline = CHILD_WALL_DEADLINE
    CHILD_WALL_DEADLINE = time.monotonic() + ORIGINAL_NBG1_GAME_CHILD_SECONDS
    try:
        contract_result = start_original_nbg1_game_contract(contract, image_path)
    finally:
        CHILD_WALL_DEADLINE = prior_deadline
    try:
        validate_original_nbg1_contract_result(contract_result, symbols, expected)
    except ValueError as error:
        raise Failure(str(error)) from error

    image_bytes = read_bounded(image_path, IMAGE_LINKER_MAX_BYTES)
    elf_bytes = read_bounded(Path(str(first["elf_path"])), OUTPUT_BYTE_LIMIT)
    identity = manifest["memory_contract"]["image_identity"]
    assert isinstance(identity, dict)
    if not original_nbg1_game_identity_pending(identity):
        verify_original_nbg1_game_product(image_bytes, elf_bytes, identity)

    controls: list[str] = []
    controls.append(expect_original_nbg1_game_control(
        "reject_changed_source",
        lambda: validate_original_nbg1_game_manifest(manifest, source + b"\n", linker)))
    controls.append(expect_original_nbg1_game_control(
        "reject_changed_linker",
        lambda: validate_original_nbg1_game_manifest(manifest, source, linker + b"\n")))
    concrete_identity = {
        "program_bin_bytes": len(image_bytes),
        "program_bin_sha256": sha256_bytes(image_bytes),
        "program_elf_sha256": sha256_bytes(elf_bytes),
    }
    verify_original_nbg1_game_product(image_bytes, elf_bytes, concrete_identity)
    changed_identity = dict(concrete_identity)
    changed_identity["program_bin_sha256"] = "0" * 64
    controls.append(expect_original_nbg1_game_control(
        "reject_changed_product_identity",
        lambda: verify_original_nbg1_game_product(image_bytes, elf_bytes, changed_identity)))
    changed_layout = json.loads(json.dumps(expected))
    changed_layout["layout"]["_start"] = "0x06004002"
    controls.append(expect_original_nbg1_game_control(
        "reject_changed_expected_layout",
        lambda: check_original_nbg1_game_layout(changed_layout, symbols, image_bytes)))
    changed_manifest = json.loads(json.dumps(manifest))
    changed_manifest["observed_measurements"] = {"frame_count": -1, "final_frame_id": -1}
    controls.append(expect_original_nbg1_game_control(
        "reject_changed_observed_measurements",
        lambda: validate_original_nbg1_game_manifest(changed_manifest, source, linker)))
    changed_recipe = json.loads(json.dumps(manifest))
    changed_recipe["recipe"]["assembler"] = ["xgcc", "-O2"]
    controls.append(expect_original_nbg1_game_control(
        "reject_changed_recipe",
        lambda: validate_original_nbg1_game_manifest(changed_recipe, source, linker)))
    changed_tool_identity = json.loads(json.dumps(manifest))
    changed_tool_identity["toolchain_provenance"]["local_executable_sha256"][
        "binutils/readelf"] = "not-a-hex"
    controls.append(expect_original_nbg1_game_control(
        "reject_malformed_tool_identity",
        lambda: validate_original_nbg1_game_manifest(changed_tool_identity, source, linker)))
    if tuple(controls) != ORIGINAL_NBG1_GAME_NEGATIVE_CONTROLS:
        raise Failure("original_nbg1_game_controls")

    frames = contract_result["frames"]
    assert isinstance(frames, list)
    final_frame = frames[-1]
    assert isinstance(final_frame, dict)
    evidence: dict[str, object] = {
        "schema_version": 1,
        "status": "admitted",
        "fixture": "original-nbg1-game",
        "source_sha256": sha256_bytes(source),
        "linker_script_sha256": sha256_bytes(linker),
        "primary": {
            "binary_size": first["image_bytes"],
            "binary_sha256": first["image_sha256"],
            "elf_sha256": first["elf_sha256"],
        },
        "repeat": {
            "binary_size": repeat["image_bytes"],
            "binary_sha256": repeat["image_sha256"],
            "elf_sha256": repeat["elf_sha256"],
        },
        "image_identity": concrete_identity,
        "observed_final_frame_sha256": final_frame["rgb555_sha256"],
        "frame_marker_pinned": expected["frame_marker"]["rgb555_sha256"] != "0" * 64,
        "contract": {
            "path": contract.relative_to(ROOT).as_posix(),
            "size_bytes": contract_identity["size_bytes"],
            "sha256": contract_identity["sha256"],
            "run": contract_result,
        },
        "toolchain": {
            "measured": {
                "xgcc": tools.measured["xgcc"],
                "ld-new": tools.measured["ld-new"],
                "objcopy": tools.measured["objcopy"],
                "objdump": tools.measured["objdump"],
                "readelf": readelf_identity,
            },
        },
        "negative_admission_tests": controls,
    }
    report_target.write_text(json.dumps(evidence, indent=2) + "\n", encoding="utf-8")
    return ("build_sh2_kernels: pass original_nbg1_game image_bytes=%d image_sha256=%s "
            "contract=%s report=%s") % (
                first["image_bytes"], first["image_sha256"], contract.name, report_target.name)


def expect_profile6_negative_control(name: str, expected_reason: str, compare) -> dict[str, str]:
    try:
        compare()
    except ValueError as error:
        if str(error) != expected_reason:
            raise Failure("profile6_proof_control_unrelated:" + name) from error
        return {"status": "rejected", "reason": str(error)}
    raise Failure("profile6_proof_control_accepted:" + name)


def mode_profile6_proof(args: argparse.Namespace, output: Path) -> str:
    """Prove the original assembly and C guests through the same public runner."""
    global CHILD_WALL_DEADLINE
    report_target = clear_profile6_proof_report(output)
    provenance = load_json(DEFAULT_PROVENANCE, "provenance_unreadable")
    vectors = load_json(DEFAULT_VECTORS, "vectors_unreadable")
    expected = load_profile6_proof_expectations()
    tools = admit(DEFAULT_GCC_ROOT, provenance)
    host_cc = check_host_cc(args.host_cc)
    try:
        check_probe(output, host_cc)
    except Failure as error:
        raise Failure("profile6_proof_" + str(error)) from error

    host_words_current = host_words("noncontrol_results", output / "host" / "noncontrol_results", host_cc)
    vector_kernels = vectors.get("kernels")
    if not isinstance(vector_kernels, dict):
        raise Failure("vectors_unreadable")
    c_vector = vector_kernels.get("noncontrol_results")
    if not isinstance(c_vector, dict) or not check_vectors("noncontrol_results", host_words_current, vectors):
        raise Failure("profile6_proof_c_vector_mismatch")
    current_records = provenance.get("kernels")
    c_provenance = current_records.get("noncontrol_results") if isinstance(current_records, dict) else None
    c_source_sha = source_digest(ROOT / "tests/kernels/noncontrol_results.c")
    if not isinstance(c_provenance, dict) or \
            c_vector.get("source") != "tests/kernels/noncontrol_results.c" or \
            c_provenance.get("source") != "tests/kernels/noncontrol_results.c" or \
            c_vector.get("source_sha256") != c_source_sha or \
            c_provenance.get("source_sha256") != c_source_sha:
        raise Failure("profile6_proof_c_source_provenance")
    c_image = build_twice("noncontrol_results", output / "compiled-c", tools)
    if c_image["image_sha256"] != c_provenance.get("image_sha256") or \
            c_image["image_bytes"] != c_provenance.get("image_bytes"):
        raise Failure("profile6_proof_c_image_provenance")

    assembly_image = build_profile6_assembly_twice(output, tools, expected)
    runner = args.public_runner_path
    runner_identity = measure(runner, "profile6_public_runner")
    prior_deadline = CHILD_WALL_DEADLINE
    CHILD_WALL_DEADLINE = time.monotonic() + PROFILE6_PROOF_CHILD_SECONDS
    try:
        assembly_result = start_profile6_public_runner(runner, Path(str(assembly_image["image_path"])))
        c_result = start_profile6_public_runner(runner, Path(str(c_image["image_path"])))
    finally:
        CHILD_WALL_DEADLINE = prior_deadline
    try:
        assembly_words = check_profile6_assembly_result(assembly_result, expected)
        c_guest_words = check_profile6_c_result(c_result, host_words_current)
    except ValueError as error:
        raise Failure(str(error)) from error

    expected_words = expected["words"]
    assert isinstance(expected_words, dict)
    wrong_vector = dict(expected)
    wrong_vector_words = dict(expected_words)
    wrong_vector_words["trap_handler"] = "0x54524151"
    wrong_vector["words"] = wrong_vector_words
    wrong_vector_control = expect_profile6_negative_control(
        "wrong_vector", "profile6_proof_assembly_word:trap_handler",
        lambda: check_profile6_assembly_result(assembly_result, wrong_vector))

    wrong_saved_pc = dict(expected)
    wrong_pc_words = dict(expected_words)
    wrong_pc_words["trap_saved_pc"] = "0x0600401e"
    wrong_saved_pc["words"] = wrong_pc_words
    wrong_pc_control = expect_profile6_negative_control(
        "wrong_saved_pc", "profile6_proof_assembly_word:trap_saved_pc",
        lambda: check_profile6_assembly_result(assembly_result, wrong_saved_pc))

    changed_host_words = list(host_words_current)
    changed_first = int(changed_host_words[4], 16) ^ 1
    changed_host_words[4] = format(changed_first, "08x")
    changed_result_control = expect_profile6_negative_control(
        "altered_c_result", "profile6_proof_c_word:4",
        lambda: check_profile6_c_result(c_result, changed_host_words))

    # Fail closed if a corrupted control input reaches an unrelated comparator branch.
    try:
        expect_profile6_negative_control(
            "reason_guard", "profile6_proof_assembly_word:trap_handler",
            lambda: check_profile6_assembly_result({}, expected))
    except Failure as error:
        if str(error) != "profile6_proof_control_unrelated:reason_guard":
            raise
        reason_guard = {"status": "failed_closed", "reason": str(error)}
    else:
        raise Failure("profile6_proof_control_guard_failed")

    runner_relative = runner.relative_to(ROOT).as_posix()
    assembly_relative = Path(str(assembly_image["image_path"])).relative_to(ROOT).as_posix()
    c_relative = Path(str(c_image["image_path"])).relative_to(ROOT).as_posix()
    assembly_cpu = assembly_result["cpu"]
    c_cpu = c_result["cpu"]
    assert isinstance(assembly_cpu, dict) and isinstance(c_cpu, dict)
    report = {
        "schema_version": 1,
        "component": "profile6_guest_proof",
        "status": "pass",
        "runner": {"path": runner_relative, "size_bytes": runner_identity["size_bytes"],
                   "sha256": runner_identity["sha256"]},
        "assembly": {
            "source": "tests/fixtures/profile6-exception/program.s",
            "source_sha256": expected["guest_source_sha256"],
            "expectations": "tests/fixtures/profile6-exception/expected.json",
            "expectations_sha256": source_digest(PROFILE6_PROOF_EXPECTED),
            "image": assembly_relative, "image_bytes": assembly_image["image_bytes"],
            "image_sha256": assembly_image["image_sha256"],
            "symbol_layout": {name: format(value, "08x")
                              for name, value in assembly_image["symbols"].items()},
            "run": {
                "identity": profile6_public_run_identity("assembly", str(runner_identity["sha256"]),
                                                         str(assembly_image["image_sha256"])),
                "ticks_requested": assembly_result["ticks_requested"],
                "ticks_consumed": assembly_result["ticks_consumed"],
                "instructions": assembly_result["instructions"],
                "stop_reason": assembly_result["stop_reason"], "fault": assembly_result["fault"],
                "profile": assembly_result["profile"],
                "argv_normalized": ["--image", assembly_relative, "--ticks", str(PROFILE6_PROOF_TICK_LIMIT),
                                    "--memory", "0x06020000:68"],
                "cpu": {"pc": assembly_cpu["pc"], "sr": assembly_cpu["sr"],
                        "r15": assembly_cpu["registers"][15], "vbr": assembly_cpu["vbr"],
                        "delay_pending": assembly_cpu["delay_pending"],
                        "delay_target": assembly_cpu["delay_target"]},
                "words": [format(value, "08x") for value in assembly_words],
            },
        },
        "compiled_c": {
            "source": "tests/kernels/noncontrol_results.c", "source_sha256": c_source_sha,
            "image": c_relative, "image_bytes": c_image["image_bytes"],
            "image_sha256": c_image["image_sha256"],
            "host_words": host_words_current,
            "run": {
                "identity": profile6_public_run_identity("compiled-c", str(runner_identity["sha256"]),
                                                         str(c_image["image_sha256"])),
                "ticks_requested": c_result["ticks_requested"],
                "ticks_consumed": c_result["ticks_consumed"],
                "instructions": c_result["instructions"],
                "stop_reason": c_result["stop_reason"], "fault": c_result["fault"],
                "profile": c_result["profile"],
                "argv_normalized": ["--image", c_relative, "--ticks", str(PROFILE6_PROOF_TICK_LIMIT),
                                    "--memory", "0x06020000:68"],
                "words": c_guest_words,
            },
        },
        "controls": {"wrong_vector": wrong_vector_control, "wrong_saved_pc": wrong_pc_control,
                      "altered_c_result": changed_result_control, "reason_guard": reason_guard},
    }
    publish_profile6_proof_report(report_target, report)
    return "build_sh2_kernels: pass profile6_proof assembly_words=%d c_words=%d controls=3 report=%s" % (
        len(assembly_words), len(c_guest_words), report_target.name)


def verify_images(args: argparse.Namespace, output: Path) -> tuple[dict[str, dict[str, object]], float]:
    """Every existing --verify check; returns the rebuilt facts per kernel and the start time."""
    provenance_path = confined_data_path(args.provenance, DEFAULT_PROVENANCE, must_exist=False)
    if not provenance_path.is_file():
        raise Incomplete("provenance_missing")
    provenance = load_json(provenance_path, "provenance_unreadable")
    tools = admit(Path(args.gcc_root), provenance)
    host_cc = check_host_cc(args.host_cc)
    vectors_path = confined_data_path(args.vectors, DEFAULT_VECTORS, must_exist=True)
    vectors = load_json(vectors_path, "vectors_unreadable")
    if provenance.get("sources") != sources_digests():
        raise Failure("source_digest_mismatch:support")
    recorded_kernels = provenance.get("kernels")
    if not isinstance(recorded_kernels, dict):
        raise Failure("provenance_kernels_missing")
    started = time.monotonic()
    check_probe(output, host_cc)
    all_words = parallel_host_words(ALL_KERNELS, output, host_cc)
    built: dict[str, dict[str, object]] = {}
    for kernel in ALL_KERNELS:
        entry = recorded_kernels.get(kernel)
        if not isinstance(entry, dict):
            raise Failure("provenance_kernel_missing:" + kernel)
        facts = build_twice(kernel, output / "sh" / kernel, tools)
        if kernel in KERNELS:
            require_unexecuted_form(kernel, str(facts["listing"]))
        else:
            emitted = disassembled_mnemonics(str(facts["listing"]))
            if entry.get("emitted_mnemonics") != emitted:
                raise Failure("disassembly_mismatch:" + kernel)
        words = all_words[kernel]
        if not check_vectors(kernel, words, vectors):
            raise Failure("vector_missing:" + kernel)
        source_hash = source_digest(ROOT / "tests/kernels" / (kernel + ".c"))
        if kernel in CURRENT_KERNELS:
            vector_kernels = vectors.get("kernels")
            vector_entry = vector_kernels.get(kernel) if isinstance(vector_kernels, dict) else None
            if not isinstance(vector_entry, dict) or vector_entry.get("source") != \
                    "tests/kernels/" + kernel + ".c" or vector_entry.get("source_sha256") != source_hash:
                raise Failure("vector_source_mismatch:" + kernel)
        if entry.get("source_sha256") != source_hash:
            raise Failure("source_digest_mismatch:" + kernel)
        if entry.get("image_sha256") != facts["image_sha256"] or entry.get("image_bytes") != facts["image_bytes"]:
            raise Failure("image_digest_mismatch:" + kernel)
        built[kernel] = {"image_sha256": facts["image_sha256"], "image_path": facts["image_path"],
                         "source_sha256": source_hash}
    return built, started


def mode_verify(args: argparse.Namespace, output: Path) -> str:
    coverage_target = clear_coverage_report(output) if args.runner is not None else None
    built, started = verify_images(args, output)
    if args.runner is not None:
        # Runner form (after every other check): the record must exist, then digests and, while
        # the record pins outcomes, a fresh runner outcome per kernel must match it.
        try:
            record = read_first_failure_record(args.record_file)
            check_first_failure_record_body(record)
        except ValueError as error:
            raise Failure(str(error)) from error
        fresh = fresh_outcomes(args.runner_path, built) if record["outcome_pinned"] is True else None
        try:
            check_first_failure(record, built, fresh)
        except ValueError as error:
            raise Failure(str(error)) from error
        vectors = load_json(confined_data_path(args.vectors, DEFAULT_VECTORS, must_exist=True),
                            "vectors_unreadable")
        vector_kernels = vectors.get("kernels")
        if not isinstance(vector_kernels, dict):
            raise Failure("vectors_unreadable")
        forms = canonical_form_names()
        try:
            manual_forms = validate_semantic_inventory(start_semantic_runner(args.forms_runner_path), forms)
        except ValueError as error:
            raise Failure(str(error)) from error
        traced_by_form: dict[str, list[str]] = {form: [] for form in forms}
        compared: list[str] = []
        for kernel in ALL_KERNELS:
            entry = vector_kernels.get(kernel)
            if not isinstance(entry, dict):
                raise Failure("vector_missing:" + kernel)
            image = Path(str(built[kernel]["image_path"]))
            status, batch_line = start_runner(args.runner_path, image)
            trace_status, trace_line = start_runner(args.runner_path, image, trace_forms=True)
            try:
                form_ids = compare_batch_and_trace(kernel, batch_line, status, trace_line, trace_status,
                                                   entry.get("words"))
            except ValueError as error:
                raise Failure(str(error)) from error
            compared.append(kernel)
            print("kernel_compared=%s words=%d instructions=%d" % (
                kernel, RESULT_WORDS, batch_line["instructions"]))
            for form_id in form_ids:
                traced_by_form[forms[form_id - 1]].append(kernel)
        try:
            check_kernel_result_set(compared)
        except ValueError as error:
            raise Failure(str(error)) from error
        coverage = build_oracle_coverage(forms, manual_forms, traced_by_form)
        uncovered = coverage["forms_without_semantic_check"]
        if uncovered:
            raise Failure("kernel_semantic_missing:" + ",".join(uncovered))
        if coverage_target is None:
            raise Failure("kernel_coverage_report_path")
        publish_coverage_report(coverage_target, coverage)
        observed_count = sum(1 for row in coverage["forms"] if row["traced_kernels"])
        print("oracle_coverage=forms=%d manual_vectors=%d dispatch_observed=%d without_semantic_check=%d "
              "kernels=%s report=oracle-coverage.json" % (
                  len(forms), len(manual_forms), observed_count, len(uncovered), ",".join(compared)))
    current_result = "passed" if args.runner is not None else "not-requested"
    return "build_sh2_kernels: pass historical_kernels=%d verified_kernels=%d names=%s result=%s elapsed_s=%.2f" % (
        len(KERNELS), len(ALL_KERNELS) if args.runner is not None else 0,
        ",".join(ALL_KERNELS) if args.runner is not None else "none", current_result,
        time.monotonic() - started)


def mode_record_first_failure(args: argparse.Namespace, output: Path) -> str:
    """Build the images as --verify does, run the runner once per kernel, write the one record."""
    baseline_sha256 = classification_baseline_sha256()
    if Path(args.record_file).exists():
        raise Failure("first_failure_exists")
    built, _ = verify_images(args, output)
    entries = []
    try:
        for kernel in KERNELS:
            status, line = start_runner(args.runner_path, Path(str(built[kernel]["image_path"])))
            entries.append(first_failure_entry(kernel, line, status, str(built[kernel]["image_sha256"]),
                                               str(built[kernel]["source_sha256"])))
        record = build_first_failure_record(args.commit, args.classification_sha256, baseline_sha256, entries)
        write_first_failure_record(args.record_file, record)
    except ValueError as error:
        raise Failure(str(error)) from error
    return "build_sh2_kernels: first-failure record written kernels=%d path=%s" % (
        len(KERNELS), FIRST_FAILURE_RECORD_RELATIVE)


def write_json(path: Path, data: object) -> None:
    canonical = DEFAULT_VECTORS if Path(os.path.abspath(path)) == DEFAULT_VECTORS else DEFAULT_PROVENANCE
    target = confined_data_path(path, canonical, must_exist=False)
    if target.parent.is_symlink() or not target.parent.is_dir():
        raise Failure("data_path_refused:" + target.name)
    payload = (json.dumps(data, indent=2, sort_keys=True) + "\n").encode("utf-8")
    if not hasattr(os, "O_NOFOLLOW"):
        raise Failure("data_path_refused:" + target.name)
    flags = os.O_WRONLY | os.O_CREAT | os.O_TRUNC | os.O_NOFOLLOW
    try:
        descriptor = os.open(target, flags, 0o644)
    except OSError as error:
        raise Failure("data_path_refused:" + target.name) from error
    with os.fdopen(descriptor, "wb") as stream:
        stream.write(payload)


def mode_regenerate(args: argparse.Namespace, output: Path) -> str:
    if project_argument_path(args.vectors) != DEFAULT_VECTORS or \
            project_argument_path(args.provenance) != DEFAULT_PROVENANCE:
        raise Failure("regenerate_paths_refused")
    old_vectors = load_json(DEFAULT_VECTORS, "vectors_unreadable")
    old_provenance = load_json(DEFAULT_PROVENANCE, "provenance_unreadable")
    old_vector_kernels = old_vectors.get("kernels")
    old_provenance_kernels = old_provenance.get("kernels")
    if old_vectors.get("schema_version") != 1 or not isinstance(old_vector_kernels, dict) or \
            not set(KERNELS) <= set(old_vector_kernels) or not set(old_vector_kernels) <= set(ALL_KERNELS) or \
            not isinstance(old_provenance_kernels, dict) or not set(KERNELS) <= set(old_provenance_kernels) or \
            not set(old_provenance_kernels) <= set(ALL_KERNELS):
        raise Failure("historical_artifact_set")
    original_sources = old_provenance.get("sources")
    if original_sources != sources_digests():
        raise Failure("source_digest_mismatch:support")
    tools = admit(Path(args.gcc_root), old_provenance)
    host_cc = check_host_cc(args.host_cc)
    vectors = json.loads(json.dumps(old_vectors))
    provenance = json.loads(json.dumps(old_provenance))
    check_probe(output, host_cc)
    all_words = parallel_host_words(ALL_KERNELS, output, host_cc)
    # UB-free evidence: an unoptimized sanitized build must give identical words.
    unoptimized = parallel_host_words(ALL_KERNELS, output, host_cc, "-O0")
    for kernel in ALL_KERNELS:
        if unoptimized[kernel] != all_words[kernel]:
            raise Failure("o0_o2_mismatch:" + kernel)
    built: dict[str, dict[str, object]] = {}
    for kernel in ALL_KERNELS:
        facts = build_twice(kernel, output / "sh" / kernel, tools)
        if kernel in KERNELS:
            extra = require_unexecuted_form(kernel, str(facts["listing"]))
        else:
            extra = None
            emitted = disassembled_mnemonics(str(facts["listing"]))
        words = all_words[kernel]
        source_hash = source_digest(ROOT / "tests/kernels" / (kernel + ".c"))
        vector_entry = {
            "source": "tests/kernels/" + kernel + ".c",
            "source_sha256": source_hash,
            "words": words,
            "origin": "host build under halting address and undefined-behavior sanitizers",
        }
        if kernel in KERNELS:
            if old_vector_kernels.get(kernel) != vector_entry:
                raise Failure("historical_vector_changed:" + kernel)
        else:
            vectors["kernels"][kernel] = vector_entry  # type: ignore[index]
        kernel_record = {
            "source": "tests/kernels/" + kernel + ".c",
            "source_sha256": source_hash,
            "image_bytes": facts["image_bytes"],
            "image_sha256": facts["image_sha256"],
        }
        if kernel in KERNELS:
            kernel_record["unexecuted_mnemonics"] = extra
            prior = old_provenance_kernels.get(kernel)
            if not isinstance(prior, dict) or prior != kernel_record:
                raise Failure("historical_provenance_changed:" + kernel)
        else:
            kernel_record["emitted_mnemonics"] = emitted
            provenance["kernels"][kernel] = kernel_record  # type: ignore[index]
        built[kernel] = {"image_sha256": facts["image_sha256"],
                         "image_path": facts["image_path"], "source_sha256": source_hash}
    try:
        historical_record = read_first_failure_record(FIRST_FAILURE_RECORD)
        check_first_failure_record_body(historical_record)
        if historical_record["outcome_pinned"] is not False:
            raise ValueError("first_failure_outcome_pin_enabled")
        check_first_failure(historical_record, built, None)
    except ValueError as error:
        raise Failure(str(error)) from error
    if original_sources != sources_digests():
        raise Failure("source_digest_mismatch:support")
    # Everything succeeded: only now touch the committed files.
    write_json(Path(args.vectors), vectors)
    write_json(Path(args.provenance), provenance)
    return "build_sh2_kernels: regenerated historical_kernels=%d current_kernels=%d" % (
        len(KERNELS), len(CURRENT_KERNELS))


def script_child(extra: list[str]) -> tuple[int, str, str]:
    command = [sys.executable, "-B", str(SCRIPT_PATH)] + extra
    status, stdout, stderr = run_child(command, "self_child", timeout=BUILD_TIMEOUT_SECONDS)
    return status, stdout.decode("utf-8", errors="replace"), stderr.decode("utf-8", errors="replace")


def mode_self_test(args: argparse.Namespace, output: Path) -> str:
    host_cc = check_host_cc(args.host_cc)
    provenance_path = confined_data_path(args.provenance, DEFAULT_PROVENANCE, must_exist=True)
    vectors_path = confined_data_path(args.vectors, DEFAULT_VECTORS, must_exist=True)
    control_dir = output / "controls"
    safe_build_directory(control_dir)
    controls = 0

    def need(condition: bool, code: str) -> None:
        if not condition:
            raise Failure("self_test_failed:" + code)

    common = ["--host-cc", host_cc]
    expect_failure("host_cc_invalid", check_host_cc, "/bin/sh")
    controls += 1
    # 1. Missing --output-dir is a usage error before any child starts.
    status, _, _ = script_child(["--verify"] + common)
    need(status == 2, "usage_without_output_dir")
    controls += 1
    # 2. The project root is refused as an output directory.
    status, _, _ = script_child(["--verify", "--output-dir", str(ROOT)] + common)
    need(status == 2, "usage_root_output_dir")
    controls += 1
    # 3. A nonexistent compiler root is incomplete (77), with an INCOMPLETE line and no pass.
    status, out, _ = script_child(["--verify", "--output-dir", str(control_dir / "gone"), "--gcc-root",
                                   str(control_dir / "nonexistent-gcc")] + common)
    need(status == 77 and "INCOMPLETE:" in out and "build_sh2_kernels: pass" not in out, "missing_compiler")
    controls += 1
    # 4. Tool digest changes are incomplete before any tool launch; verify/record modes pin their inputs.
    provenance = load_json(provenance_path, "provenance_unreadable")
    altered = json.loads(json.dumps(provenance))
    altered["tools"]["xgcc"]["sha256"] = "0" * 64
    try:
        admit(DEFAULT_GCC_ROOT, altered)
    except Incomplete as error:
        need(str(error) == "tool_digest_changed:xgcc", "changed_digest_code")
    else:
        need(False, "changed_digest_accepted")
    controls += 1
    for option in ("--provenance", "--vectors"):
        status, _, stderr = script_child(["--verify", "--output-dir", str(control_dir / (option[2:] + "-override")),
                                          option, str(control_dir / (option[2:] + "-altered.json"))] + common)
        need(status == 2 and "verified_inputs_pinned" in stderr, "verified_input_override:" + option)
        controls += 1
    # 5. The unaltered vectors pass --host-only; a copy with one word altered fails with exit 1.
    vectors = load_json(vectors_path, "vectors_unreadable")
    clean_path = control_dir / "vectors-clean.json"
    write_json(clean_path, vectors)
    status, out, _ = script_child(["--host-only", "--output-dir", str(control_dir / "host-clean"),
                                   "--vectors", str(clean_path)] + common)
    need(status == 0 and "build_sh2_kernels: pass" in out, "host_only_clean")
    controls += 1
    mutated = json.loads(json.dumps(vectors))
    entry = mutated["kernels"][KERNELS[0]]
    first_word = entry["words"][0]
    entry["words"][0] = first_word[:-1] + ("0" if first_word[-1] != "0" else "1")
    mutated_path = control_dir / "vectors-mutated.json"
    write_json(mutated_path, mutated)
    status, out, _ = script_child(["--host-only", "--output-dir", str(control_dir / "host-mutated"),
                                   "--vectors", str(mutated_path)] + common)
    need(status == 1 and "build_sh2_kernels: pass" not in out, "host_only_mutated")
    controls += 1
    # 6. The tripwire rejects a listing of executed forms only and accepts one with shll.
    header = "00000000 <_kernel_main>:\n"
    executed_only = header + "   0:\t6f f3       \tmov\tr15,r14\n   2:\t00 09       \tnop\t\n"
    with_shift = executed_only + "   4:\t40 00       \tshll\tr0\n"
    try:
        require_unexecuted_form("synthetic", executed_only)
    except Failure as error:
        need(str(error) == "kernel_no_unexecuted_form", "tripwire_code")
    else:
        need(False, "tripwire_accepted_executed_only")
    controls += 1
    need(require_unexecuted_form("synthetic", with_shift) == ["shll"], "tripwire_rejected_shll")
    controls += 1
    # 7. An oversize image length is rejected with kernel_image_size; a section list holding
    # .data is rejected with kernel_sections; clean inputs pass.
    try:
        check_image_size(IMAGE_MAX_BYTES + 2)
    except Failure as error:
        need(str(error) == "kernel_image_size", "image_size_code")
    else:
        need(False, "image_size_accepted_oversize")
    check_image_size(IMAGE_MAX_BYTES)
    controls += 1
    try:
        check_sections([(".text", 0x3dc), (".rodata", 0x70), (".data", 4)])
    except Failure as error:
        need(str(error) == "kernel_sections", "sections_code")
    else:
        need(False, "sections_accepted_data")
    check_sections([(".text", 0x3dc), (".rodata", 0x70)])
    controls += 1
    controls += first_failure_controls(control_dir)
    controls += current_result_controls()
    # Refused verify runner paths must preserve the previous coverage receipt.
    receipt_dir = control_dir / "refused-runner-output"
    safe_build_directory(receipt_dir)
    report = receipt_dir / "oracle-coverage.json"
    sentinel = b'{"previous":"coverage"}\n'
    report.write_bytes(sentinel)
    captured_stderr = io.StringIO()
    refused_runner = control_dir / "runner-root/build/other/kernel_runner"
    with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(captured_stderr):
        status = main(["--output-dir", str(receipt_dir), "--verify", "--runner", str(refused_runner),
                       "--forms-runner", str(refused_runner), "--profile", "6"])
    need(status == 1 and "first_failure_runner_path" in captured_stderr.getvalue(),
         "refused_runner_preserves_coverage_refusal")
    need(report.is_file() and report.read_bytes() == sentinel, "refused_runner_preserves_coverage_receipt")
    controls += 1
    return "build_sh2_kernels: self-test pass controls=%d" % controls


def expect_code(code: str, function, *arguments) -> None:
    """Self-test helper: the call must raise ValueError carrying exactly this failure code."""
    try:
        function(*arguments)
    except ValueError as error:
        if str(error) != code:
            raise Failure("self_test_failed:%s_got_%s" % (code, error)) from error
        return
    raise Failure("self_test_failed:%s_not_raised" % code)


def expect_failure(code: str, function, *arguments) -> None:
    """Self-test helper for production checks that report through Failure."""
    try:
        function(*arguments)
    except Failure as error:
        if str(error) != code:
            raise Failure("self_test_failed:%s_got_%s" % (code, error)) from error
        return
    raise Failure("self_test_failed:%s_not_raised" % code)


def synthetic_outcome(**changes: object) -> dict[str, object]:
    line: dict[str, object] = {
        "profile": 6, "load_status": 0, "stop_reason": 3, "fault_kind": 5, "fault_pc": 0x06004002,
        "fault_opcode": 0x4000, "fault_address": None, "fault_pc_valid": 1, "fault_opcode_valid": 1,
        "fault_address_valid": 0, "ticks": 7, "instructions": 3, "results": None}
    line.update(changes)
    return line


def synthetic_record(pinned: bool = True) -> dict[str, object]:
    entries = [first_failure_entry(name, synthetic_outcome(), 0, "a" * 64, "b" * 64) for name in KERNELS]
    baseline_sha256 = classification_baseline_sha256()
    record = build_first_failure_record("c" * 40, baseline_sha256, baseline_sha256, entries)
    record["outcome_pinned"] = pinned
    return record


def synthetic_current_outcome(words: list[str], **changes: object) -> dict[str, object]:
    line: dict[str, object] = {
        "profile": RECORD_PROFILE, "load_status": 0, "stop_reason": 2, "fault_kind": 0,
        "fault_pc": None, "fault_opcode": None, "fault_address": None, "fault_pc_valid": 0,
        "fault_opcode_valid": 0, "fault_address_valid": 0, "ticks": 9, "instructions": 8,
        "results": words,
    }
    line.update(changes)
    return line


def current_result_controls() -> int:
    """Pure result-policy controls; no guest runner or other subprocess is started."""
    controls = 0
    check_kernel_result_set(list(ALL_KERNELS))
    expect_code("kernel_result_set_missing:" + ALL_KERNELS[-1], check_kernel_result_set,
                list(ALL_KERNELS[:-1]))
    expect_code("kernel_result_set_duplicate:" + ALL_KERNELS[0], check_kernel_result_set,
                list(ALL_KERNELS) + [ALL_KERNELS[0]])
    expect_code("kernel_result_set_unexpected:surprise", check_kernel_result_set,
                list(ALL_KERNELS) + ["surprise"])
    expect_code("kernel_trace_duplicate_form_id:1", validate_trace_form_ids, [1, 1])
    expect_code("kernel_trace_malformed", validate_trace_form_ids, [True])
    expect_code("kernel_trace_form_id", validate_trace_form_ids, [0])
    forms = canonical_form_names()
    need_manual = build_oracle_coverage(["ADD_RM_RN", "ADD_IMM_RN"], {"ADD_RM_RN"},
                                        {"ADD_IMM_RN": [ALL_KERNELS[0]]})
    if need_manual["forms_without_semantic_check"] != ["ADD_IMM_RN"]:
        raise Failure("self_test_failed:kernel_semantic_missing_not_named")
    if len(forms) != 142:
        raise Failure("self_test_failed:kernel_semantic_form_count")
    incomplete_manual = {"all_forms": forms, "manual_vector_forms": forms[:-1]}
    try:
        validate_semantic_inventory(incomplete_manual, forms)
    except ValueError as error:
        if str(error) != "kernel_semantic_manual_missing:" + forms[-1]:
            raise Failure("self_test_failed:kernel_semantic_missing_reason") from error
    else:
        raise Failure("self_test_failed:kernel_semantic_missing_accepted")
    controls += 1

    expected = [format(value, "08x") for value in range(RESULT_WORDS)]
    good = synthetic_current_outcome(expected)
    check_current_result(CURRENT_KERNELS[0], good, 0, expected)
    controls += 1

    changed = list(expected)
    changed[0] = "ffffffff"
    expect_code("kernel_result_mismatch", check_current_result, CURRENT_KERNELS[0], good, 0, changed)
    controls += 1

    expect_code("kernel_result_vector_malformed", check_current_result, CURRENT_KERNELS[0], good, 0,
                expected[:-1])
    malformed_vector = list(expected)
    malformed_vector[0] = "not-hex"
    expect_code("kernel_result_vector_malformed", check_current_result, CURRENT_KERNELS[0], good, 0,
                malformed_vector)
    controls += 1

    expect_code("kernel_result_malformed", check_current_result, CURRENT_KERNELS[0],
                synthetic_current_outcome(expected[:-1]), 0, expected)
    malformed_result = list(expected)
    malformed_result[0] = "bad-value"
    expect_code("kernel_result_malformed", check_current_result, CURRENT_KERNELS[0],
                synthetic_current_outcome(malformed_result), 0, expected)
    controls += 1

    guest_fault = synthetic_current_outcome(
        expected, stop_reason=3, fault_kind=5, fault_pc=IMAGE_BASE + 2, fault_opcode=0x4000,
        fault_pc_valid=1, fault_opcode_valid=1)
    expect_code("kernel_guest_fault", check_current_result, CURRENT_KERNELS[0], guest_fault, 0, expected)
    controls += 1

    expect_code("kernel_incomplete_or_cap_stop", check_current_result, CURRENT_KERNELS[0],
                synthetic_current_outcome(expected, stop_reason=0), 0, expected)
    expect_code("kernel_incomplete_or_cap_stop", check_current_result, CURRENT_KERNELS[0],
                synthetic_current_outcome(expected, stop_reason=0, ticks=200000), 0, expected)
    controls += 1

    expect_code("kernel_load_refused", check_current_result, CURRENT_KERNELS[0],
                synthetic_current_outcome(expected, load_status=2, stop_reason=-1), 0, expected)
    controls += 1

    expect_code("kernel_runner_exit", check_current_result, CURRENT_KERNELS[0], good, 1, expected)
    controls += 1
    return controls


def make_runner_tree(base: Path, tree: str, native_on: bool = False, cache: bool = True) -> Path:
    """A scratch tree holding an executable placeholder (never run) and, optionally, a cache file."""
    directory = base / tree
    safe_build_directory(directory)
    runner = directory / "kernel_runner"
    runner.write_text("#!/bin/sh\nexit 0\n", encoding="utf-8")
    runner.chmod(0o755)
    if cache:
        state = "ON" if native_on else "OFF"
        (directory / "CMakeCache.txt").write_text(
            "VS_ENABLE_APPKIT:BOOL=%s\nVS_ENABLE_NATIVE_TESTS:BOOL=%s\n" % (state, state), encoding="utf-8")
    return runner


def first_failure_controls(control_dir: Path) -> int:
    """Pure controls for the record functions and the runner rule. No runner is started."""
    controls = 0

    def need(condition: bool, code: str) -> None:
        if not condition:
            raise Failure("self_test_failed:" + code)

    def read_control_record(path: str | Path) -> dict[str, object]:
        return read_first_failure_record(path, True)

    good = synthetic_outcome()
    entry = first_failure_entry("arith_logic", good, 0, "a" * 64, "b" * 64)
    need(entry["fault"]["kind"] == 5 and entry["runner_exit_status"] == 0, "entry_shape")
    controls += 1
    expect_code("first_failure_outcome", first_failure_entry, "arith_logic", synthetic_outcome(fault_kind=0),
                0, "a" * 64, "b" * 64)
    controls += 1
    missing = dict(good)
    del missing["ticks"]
    expect_code("first_failure_outcome", first_failure_entry, "arith_logic", missing, 0, "a" * 64, "b" * 64)
    expect_code("first_failure_outcome", first_failure_entry, "arith_logic", synthetic_outcome(profile=4),
                0, "a" * 64, "b" * 64)
    controls += 1
    expect_code("first_failure_runner_exit", first_failure_entry, "arith_logic", good, 1, "a" * 64, "b" * 64)
    controls += 1
    entries = [first_failure_entry(name, good, 0, "a" * 64, "b" * 64) for name in KERNELS]
    expect_code("first_failure_set", build_first_failure_record, "c" * 40, "d" * 64, "d" * 64, entries[:-1])
    expect_code("first_failure_set", build_first_failure_record, "c" * 40, "d" * 64, "d" * 64,
                entries[:-1] + [entries[0]])
    controls += 1
    expect_code("first_failure_equality", build_first_failure_record, "c" * 40, "d" * 64, "e" * 64, entries)
    controls += 1
    expect_code("first_failure_record_invalid", build_first_failure_record, "c" * 39, "d" * 64, "d" * 64, entries)
    controls += 1
    record = synthetic_record(True)
    need(record["outcome_pinned"] is True and list(record["kernels"]) == list(KERNELS), "record_shape")
    unpinned_record = synthetic_record(False)
    unpinned_sha256 = canonical_first_failure_record_sha256(unpinned_record)
    check_first_failure_record_body(unpinned_record, unpinned_sha256)
    pinned_record = json.loads(json.dumps(unpinned_record))
    pinned_record["outcome_pinned"] = True
    check_first_failure_record_body(pinned_record, unpinned_sha256)
    changed_record = json.loads(json.dumps(unpinned_record))
    changed_record["commit"] = "d" * 40
    expect_code("first_failure_record_changed", check_first_failure_record_body,
                changed_record, unpinned_sha256)
    changed_record = json.loads(json.dumps(unpinned_record))
    changed_record["kernels"]["arith_logic"]["ticks"] += 1
    expect_code("first_failure_record_changed", check_first_failure_record_body,
                changed_record, unpinned_sha256)
    controls += 1
    # Write control: first write creates, the second is refused, a symlink is never followed.
    target = control_dir / "ffr-exclusive.json"
    link = control_dir / "ffr-link.json"
    for leftover in (target, link):
        if leftover.is_symlink() or leftover.exists():
            leftover.unlink()
    write_first_failure_record(target, record, True)
    try:
        write_first_failure_record(target, record, True)
    except ValueError as error:
        need(str(error) == "first_failure_exists", "record_exists_code")
    else:
        need(False, "record_overwritten")
    link.symlink_to(control_dir / "ffr-not-created.json")
    try:
        write_first_failure_record(link, record, True)
    except ValueError as error:
        need(str(error) == "first_failure_path", "record_symlink_code")
    else:
        need(False, "record_symlink_followed")
    need(not (control_dir / "ffr-not-created.json").exists(), "symlink_followed")
    link.unlink()
    controls += 1
    # Reader: the written record round-trips; damaged and oversized records are invalid; absence is distinct.
    need(read_first_failure_record(target, True) == record, "record_round_trip")
    damaged = control_dir / "ffr-damaged.json"
    damaged.write_text("{\"schema_version\": 1}", encoding="utf-8")
    try:
        read_first_failure_record(damaged, True)
    except ValueError as error:
        need(str(error) == "first_failure_record_invalid", "record_damaged_code")
    else:
        need(False, "record_damaged_accepted")
    damaged.write_text("x" * (RECORD_BYTE_LIMIT + 1), encoding="utf-8")
    expect_code("first_failure_record_invalid", read_control_record, damaged)
    broken = json.loads(json.dumps(record))
    broken["kernels"]["arith_logic"]["image_sha256"] = "zz"
    damaged.write_text(json.dumps(broken), encoding="utf-8")
    expect_code("first_failure_record_invalid", read_control_record, damaged)
    broken = json.loads(json.dumps(record))
    broken["classification"]["profile_6_whitebox_sha256"] = "e" * 64
    damaged.write_text(json.dumps(broken), encoding="utf-8")
    expect_code("first_failure_record_invalid", read_control_record, damaged)
    broken = json.loads(json.dumps(record))
    broken["classification"]["profile_4_baseline_sha256"] = None
    damaged.write_text(json.dumps(broken), encoding="utf-8")
    expect_code("first_failure_record_invalid", read_control_record, damaged)
    broken = json.loads(json.dumps(record))
    broken["classification"]["statement"] = "unsupported equality claim"
    damaged.write_text(json.dumps(broken), encoding="utf-8")
    expect_code("first_failure_record_invalid", read_control_record, damaged)
    broken = json.loads(json.dumps(record))
    broken["classification"]["extra"] = "unexpected"
    damaged.write_text(json.dumps(broken), encoding="utf-8")
    expect_code("first_failure_record_invalid", read_control_record, damaged)
    expect_code("first_failure_record_missing", read_control_record, control_dir / "ffr-absent.json")
    controls += 1
    # A tool path must reject symlinked intermediate directories, not just a linked leaf.
    with tempfile.TemporaryDirectory(prefix="tool-path-", dir=control_dir) as temporary:
        scratch_root = Path(temporary)
        external = scratch_root / "external-binutils"
        external.mkdir()
        linked = scratch_root / "binutils"
        linked.symlink_to(external, target_is_directory=True)
        need(has_symlink_below(linked / "gas" / "as-new"), "tool_parent_symlink")
    controls += 1
    # Production path rule: only the phase-directory record is admitted.
    need(resolve_record_path(None) == FIRST_FAILURE_RECORD, "record_path_default")
    expect_code("first_failure_path", resolve_record_path, ROOT / "tests/kernels/elsewhere.json")
    expect_code("first_failure_path", resolve_record_path, "/tmp/elsewhere.json")
    expect_code("first_failure_path", resolve_record_path, str(control_dir) + "/../../../elsewhere.json")
    expect_code("first_failure_path", resolve_record_path, target)
    expect_code("first_failure_path", write_first_failure_record, ROOT / "tests/kernels/elsewhere.json", record)
    need(not (ROOT / "tests/kernels/elsewhere.json").exists(), "path_refused_wrote")
    controls += 1
    # Digest and outcome comparison.
    built = {name: {"image_sha256": "a" * 64, "source_sha256": "b" * 64} for name in KERNELS}
    fresh = {name: runner_outcome(name, good, 0) for name in KERNELS}
    check_first_failure(record, built, fresh)
    wrong = json.loads(json.dumps(built))
    wrong["call_chain"]["image_sha256"] = "0" * 64
    expect_code("first_failure_digest", check_first_failure, record, wrong, fresh)
    wrong = json.loads(json.dumps(built))
    wrong["dense_switch"]["source_sha256"] = "0" * 64
    expect_code("first_failure_digest", check_first_failure, record, wrong, fresh)
    changed = {name: dict(value) for name, value in fresh.items()}
    changed["compare_test"] = runner_outcome("compare_test", synthetic_outcome(instructions=4), 0)
    expect_code("first_failure_outcome_changed", check_first_failure, record, built, changed)
    changed["compare_test"] = runner_outcome("compare_test", synthetic_outcome(fault_pc=0x06004004), 0)
    expect_code("first_failure_outcome_changed", check_first_failure, record, built, changed)
    expect_code("first_failure_outcome_changed", check_first_failure, record, built, None)
    check_first_failure(synthetic_record(False), built, changed)
    check_first_failure(synthetic_record(False), built, None)
    expect_code("first_failure_digest", check_first_failure, synthetic_record(False), wrong, None)
    controls += 1
    # Runner rule on a scratch root (pure: nothing is started). Production admits the two headless trees.
    scratch = control_dir / "runner-root"
    if scratch.exists():
        shutil.rmtree(scratch)
    headless = make_runner_tree(scratch / "build", "headless")
    sanitized = make_runner_tree(scratch / "build", "headless-sanitize")
    companion = headless.parent / "sh2_noncontrol_contract"
    companion.write_text("#!/bin/sh\nexit 0\n", encoding="utf-8")
    companion.chmod(0o755)
    native = make_runner_tree(scratch / "build", "native")
    plain_sanitize = make_runner_tree(scratch / "build", "sanitize")
    switched = make_runner_tree(scratch / "build", "tree-switched", native_on=True)
    other = make_runner_tree(scratch / "build", "other", cache=False)
    need(runner_path_allowed(headless, False, scratch), "runner_headless")
    need(runner_path_allowed(sanitized, False, scratch), "runner_headless_sanitize")
    need(semantic_runner_path_allowed(companion, headless, scratch), "semantic_runner_sibling")
    need(runner_path_allowed("build/headless/kernel_runner", False, scratch), "runner_relative")
    for refused in (native, plain_sanitize, scratch / "build/headless/../headless/kernel_runner",
                    scratch / "build/headless/missing_runner", scratch / "build/headless"):
        need(not runner_path_allowed(refused, False, scratch), "runner_refused:" + str(refused.name))
    need(not runner_path_allowed(other, False, scratch), "runner_other_production")
    need(not runner_path_allowed(switched, False, scratch), "runner_switched_production")
    need(not semantic_runner_path_allowed(other, headless, scratch), "semantic_runner_wrong_name")
    need(not semantic_runner_path_allowed(native, headless, scratch), "semantic_runner_wrong_tree")
    controls += 1
    # A symlink under build/headless that resolves elsewhere is refused (a second scratch root).
    scratch_link = control_dir / "runner-root-link"
    if scratch_link.exists():
        shutil.rmtree(scratch_link)
    behind = make_runner_tree(scratch_link / "build", "other")
    (scratch_link / "build/headless").mkdir(parents=True)
    (scratch_link / "build/headless/CMakeCache.txt").write_text(
        "VS_ENABLE_APPKIT:BOOL=OFF\nVS_ENABLE_NATIVE_TESTS:BOOL=OFF\n", encoding="utf-8")
    (scratch_link / "build/headless/kernel_runner").symlink_to(behind)
    need(not runner_path_allowed(scratch_link / "build/headless/kernel_runner", False, scratch_link), "runner_symlink")
    controls += 1
    # A configured tree with the native switch ON is refused, also in the self-test-only form.
    (scratch / "build/headless/CMakeCache.txt").write_text(
        "VS_ENABLE_APPKIT:BOOL=OFF\nVS_ENABLE_NATIVE_TESTS:BOOL=ON\n", encoding="utf-8")
    need(not runner_path_allowed(headless, False, scratch), "runner_cache_on_production")
    need(not runner_path_allowed(headless, True, scratch), "runner_cache_on_self_test")
    need(not runner_path_allowed(switched, True, scratch), "runner_switched_self_test")
    (scratch / "build/headless/CMakeCache.txt").write_text(
        "VS_ENABLE_APPKIT:BOOL=OFF\nVS_ENABLE_NATIVE_TESTS:BOOL=OFF\n", encoding="utf-8")
    need(runner_path_allowed(headless, False, scratch), "runner_cache_off")
    (scratch / "build/headless/CMakeCache.txt").unlink()
    need(not runner_path_allowed(headless, False, scratch), "runner_no_cache_production")
    controls += 1
    # Self-test-only path: a scratch executable under build/ passes only with self_test True.
    need(runner_path_allowed(other, True, scratch), "runner_self_test_only")
    need(not runner_path_allowed(native, True, scratch), "runner_self_test_native_tree")
    need(not runner_path_allowed(other, False, scratch), "runner_self_test_only_production")
    controls += 1
    expect_code("first_failure_runner_path", require_runner_path, control_dir / "runner-root/build/other/kernel_runner")
    expect_code("first_failure_runner_path", require_runner_path, ROOT / "build/native/kernel_runner")
    controls += 1
    return controls


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter,
                                     usage="build_sh2_kernels.py --output-dir DIR MODE [options] (modes and options below)")
    parser.add_argument("--output-dir", required=True,
                        help="directory under build/ for all generated products (no default)")
    modes = parser.add_mutually_exclusive_group(required=True)
    modes.add_argument("--verify", action="store_true",
                       help="admission, two builds, host comparison, digests against provenance")
    modes.add_argument("--host-only", action="store_true",
                       help="host sanitized build and vector comparison; never 77")
    modes.add_argument("--regenerate", action="store_true",
                       help="developer mode: the only mode that writes committed files")
    modes.add_argument("--self-test", action="store_true", help="hermetic controls")
    modes.add_argument("--record-first-failure", action="store_true",
                       help="build as --verify does, run the runner once per kernel and write the one "
                            "first-failing-run record (exclusive creation; needs --runner --profile 6 "
                            "--classification-sha256 --commit)")
    modes.add_argument("--verify-profile6-proof", action="store_true",
                       help="build the original assembly and C guests, then compare both through the public runner")
    modes.add_argument("--verify-profile6-interrupt", action="store_true",
                       help="assemble the original interrupt guest twice, run the public C contract "
                            "and an optional sub-200000-tick runner fragment")
    modes.add_argument("--verify-original-tile-game", action="store_true",
                       help="assemble the original tile guest twice, run the public C contract and "
                            "publish the admitted build-evidence.json")
    modes.add_argument("--verify-original-indexed-game", action="store_true",
                       help="assemble the original indexed guest twice, run the public C contract "
                            "and publish the admitted build-evidence.json")
    modes.add_argument("--verify-original-command-game", action="store_true",
                       help="assemble the original command guest twice, run the public C contract "
                            "and publish the admitted build-evidence.json")
    modes.add_argument("--verify-original-address-error", action="store_true",
                       help="assemble the original address-error guest twice, run the public C "
                            "contract and publish the admitted build-evidence.json")
    modes.add_argument("--verify-original-nbg1-game", action="store_true",
                       help="assemble the original dual-plane NBG1 guest twice, run the public C "
                            "contract across the seven scenes and publish build-evidence.json")
    modes.add_argument("--verify-original-vdp1-breadth", action="store_true",
                       help="assemble the original profile-12 VDP1 breadth guest twice and publish "
                            "build-evidence.json (no contract; the frame is observed by "
                            "headless_frame_artifact)")
    parser.add_argument("--gcc-root", default=str(DEFAULT_GCC_ROOT),
                        help="compiler tree (any value other than the default is only ever incomplete)")
    parser.add_argument("--host-cc", default=None, help="host C compiler (default /usr/bin/cc)")
    parser.add_argument("--provenance", default=str(DEFAULT_PROVENANCE),
                        help="provenance record to compare (self-test controls pass a copy)")
    parser.add_argument("--vectors", default=str(DEFAULT_VECTORS),
                        help="expected vectors to compare (self-test controls pass a copy)")
    parser.add_argument("--runner", default=None,
                        help="kernel runner executable: only build/headless/kernel_runner or "
                             "build/headless-sanitize/kernel_runner under the project root")
    parser.add_argument("--public-runner", default=None,
                        help="public profile-6 CLI: only the executable in build/headless or "
                             "build/headless-sanitize")
    parser.add_argument("--contract", default=None,
                        help="public-API contract executable for --verify-profile6-interrupt, "
                             "--verify-original-tile-game or --verify-original-indexed-game: only "
                             "the matching build/headless or build/headless-sanitize executable")
    parser.add_argument("--forms-runner", default=None,
                        help="semantic form reporter: admitted only beside the selected headless kernel runner")
    parser.add_argument("--profile", type=int, default=None, choices=(RECORD_PROFILE,),
                        help="profile the runner uses in the runner forms (only 6)")
    parser.add_argument("--classification-sha256", default=None,
                        help="profile 6 white-box classification digest (record mode)")
    parser.add_argument("--commit", default=None,
                        help="40-hex commit the executor supplies (record mode; this script never starts git)")
    return parser


def check_runner_arguments(parser: argparse.ArgumentParser, args: argparse.Namespace) -> None:
    """Usage rules for the runner forms, applied before any file operation or launch."""
    record_mode = args.record_first_failure
    verify_runner_form = args.verify and args.runner is not None
    runner_form = record_mode or verify_runner_form
    extras = (args.runner, args.forms_runner, args.profile, args.classification_sha256, args.commit)
    if args.verify_profile6_proof:
        if args.public_runner is None or args.contract is not None or \
                any(value is not None for value in extras):
            parser.error("--verify-profile6-proof needs only --public-runner from the runner options")
    elif args.verify_profile6_interrupt:
        if args.contract is None:
            parser.error("--verify-profile6-interrupt needs --contract")
        if any(value is not None for value in extras):
            parser.error("--verify-profile6-interrupt does not take the kernel runner options")
    elif args.verify_original_tile_game:
        if args.contract is None:
            parser.error("--verify-original-tile-game needs --contract")
        if args.public_runner is not None or any(value is not None for value in extras):
            parser.error("--verify-original-tile-game does not take the runner options")
    elif args.verify_original_indexed_game:
        if args.contract is None:
            parser.error("--verify-original-indexed-game needs --contract")
        if args.public_runner is not None or any(value is not None for value in extras):
            parser.error("--verify-original-indexed-game does not take the runner options")
    elif args.verify_original_command_game:
        if args.contract is None:
            parser.error("--verify-original-command-game needs --contract")
        if args.public_runner is not None or any(value is not None for value in extras):
            parser.error("--verify-original-command-game does not take the runner options")
    elif args.verify_original_address_error:
        if args.contract is None:
            parser.error("--verify-original-address-error needs --contract")
        if args.public_runner is not None or any(value is not None for value in extras):
            parser.error("--verify-original-address-error does not take the runner options")
    elif args.verify_original_nbg1_game:
        if args.contract is None:
            parser.error("--verify-original-nbg1-game needs --contract")
        if args.public_runner is not None or any(value is not None for value in extras):
            parser.error("--verify-original-nbg1-game does not take the runner options")
    elif args.verify_original_vdp1_breadth:
        if args.contract is not None:
            parser.error("--verify-original-vdp1-breadth takes no --contract")
        if args.public_runner is not None or any(value is not None for value in extras):
            parser.error("--verify-original-vdp1-breadth does not take the runner options")
    else:
        if args.public_runner is not None:
            parser.error("--public-runner is only for the profile-6 guest modes")
        if args.contract is not None:
            parser.error("--contract is only for the public-API guest modes "
                         "(--verify-profile6-interrupt and the --verify-original-* modes)")
    if not runner_form and any(value is not None for value in extras):
        parser.error("the runner options are only for the runner forms of --verify and the record mode")
    if args.verify and args.runner is None and any(value is not None for value in extras):
        parser.error("--profile and the record options need --runner")
    if runner_form and (args.runner is None or args.profile != RECORD_PROFILE):
        parser.error("the runner forms need --runner and --profile 6")
    if verify_runner_form and args.forms_runner is None:
        parser.error("the --verify runner form needs --forms-runner")
    if record_mode and args.forms_runner is not None:
        parser.error("--forms-runner is only for the --verify runner form")
    if record_mode:
        if args.classification_sha256 is None or HEX64.fullmatch(args.classification_sha256) is None:
            parser.error("the record mode needs --classification-sha256 (64 lowercase hex characters)")
        if args.commit is None or HEX40.fullmatch(args.commit) is None:
            parser.error("the record mode needs --commit (40 lowercase hex characters)")
    elif args.classification_sha256 is not None or args.commit is not None:
        parser.error("--classification-sha256 and --commit are only for the record mode")


def resolve_output(parser: argparse.ArgumentParser, value: str) -> Path:
    output = Path(value)
    if not output.is_absolute():
        output = ROOT / output
    output = Path(os.path.abspath(output))
    build = ROOT / "build"
    if build.is_symlink() or not build.is_dir():
        parser.error("--output-dir requires a real project build/ directory")
    if output == ROOT or output in ROOT.parents or output == build or build not in output.parents:
        parser.error("--output-dir must resolve under build/ and not be the project root or an ancestor")
    current = build
    try:
        for part in output.relative_to(build).parts:
            current = current / part
            if current.is_symlink():
                parser.error("--output-dir must not contain symlinked path components")
    except ValueError:
        parser.error("--output-dir must be under build/")
    return output


def main(argv: list[str] | None = None) -> int:
    global CHILD_WALL_DEADLINE
    parser = build_parser()
    args = parser.parse_args(argv)
    output = resolve_output(parser, args.output_dir)
    check_runner_arguments(parser, args)
    if (args.verify or args.record_first_failure) and (
            project_argument_path(args.provenance) != DEFAULT_PROVENANCE or
            project_argument_path(args.vectors) != DEFAULT_VECTORS):
        parser.error("--verify and --record-first-failure require verified_inputs_pinned")
    if args.verify_profile6_proof and (
            project_argument_path(args.provenance) != DEFAULT_PROVENANCE or
            project_argument_path(args.vectors) != DEFAULT_VECTORS):
        parser.error("--verify-profile6-proof uses fixed committed vectors and provenance")
    if args.verify_profile6_interrupt and (
            project_argument_path(args.provenance) != DEFAULT_PROVENANCE or
            project_argument_path(args.vectors) != DEFAULT_VECTORS):
        parser.error("--verify-profile6-interrupt uses fixed committed provenance and vectors")
    if args.verify_original_tile_game and (
            project_argument_path(args.provenance) != DEFAULT_PROVENANCE or
            project_argument_path(args.vectors) != DEFAULT_VECTORS):
        parser.error("--verify-original-tile-game uses fixed committed provenance and vectors")
    if args.verify_original_indexed_game and (
            project_argument_path(args.provenance) != DEFAULT_PROVENANCE or
            project_argument_path(args.vectors) != DEFAULT_VECTORS):
        parser.error("--verify-original-indexed-game uses fixed committed provenance and vectors")
    if args.verify_original_command_game and (
            project_argument_path(args.provenance) != DEFAULT_PROVENANCE or
            project_argument_path(args.vectors) != DEFAULT_VECTORS):
        parser.error("--verify-original-command-game uses fixed committed provenance and vectors")
    if args.verify_original_address_error and (
            project_argument_path(args.provenance) != DEFAULT_PROVENANCE or
            project_argument_path(args.vectors) != DEFAULT_VECTORS):
        parser.error("--verify-original-address-error uses fixed committed provenance and vectors")
    if args.verify_original_nbg1_game and (
            project_argument_path(args.provenance) != DEFAULT_PROVENANCE or
            project_argument_path(args.vectors) != DEFAULT_VECTORS):
        parser.error("--verify-original-nbg1-game uses fixed committed provenance and vectors")
    if args.verify_original_vdp1_breadth and (
            project_argument_path(args.provenance) != DEFAULT_PROVENANCE or
            project_argument_path(args.vectors) != DEFAULT_VECTORS):
        parser.error("--verify-original-vdp1-breadth uses fixed committed provenance and vectors")
    try:
        if args.verify_profile6_proof:
            try:
                args.public_runner_path = require_profile6_public_runner_path(args.public_runner)
            except ValueError as error:
                raise Failure(str(error)) from error
        if args.verify_profile6_interrupt:
            try:
                args.contract_path = require_profile6_contract_path(args.contract)
                args.public_runner_path = (require_profile6_public_runner_path(args.public_runner)
                                           if args.public_runner is not None else None)
            except ValueError as error:
                raise Failure(str(error)) from error
        if args.verify_original_tile_game:
            try:
                args.contract_path = require_original_tile_game_contract_path(args.contract)
            except ValueError as error:
                raise Failure(str(error)) from error
        if args.verify_original_indexed_game:
            try:
                args.contract_path = require_original_indexed_game_contract_path(args.contract)
            except ValueError as error:
                raise Failure(str(error)) from error
        if args.verify_original_command_game:
            try:
                args.contract_path = require_original_command_game_contract_path(args.contract)
            except ValueError as error:
                raise Failure(str(error)) from error
        if args.verify_original_address_error:
            try:
                args.contract_path = require_original_address_error_contract_path(args.contract)
            except ValueError as error:
                raise Failure(str(error)) from error
        if args.verify_original_nbg1_game:
            try:
                args.contract_path = require_original_nbg1_game_contract_path(args.contract)
            except ValueError as error:
                raise Failure(str(error)) from error
        safe_build_directory(output)
        if args.runner is not None:
            # Validate every executable before mode_verify invalidates the prior report.
            try:
                args.runner_path = require_runner_path(args.runner)
                if args.verify:
                    args.forms_runner_path = require_semantic_runner_path(args.forms_runner, args.runner_path)
                    CHILD_WALL_DEADLINE = time.monotonic() + ORACLE_CHILD_WALL_SECONDS
            except ValueError as error:
                raise Failure(str(error)) from error
            args.record_file = resolve_record_path(None)
        if args.self_test:
            line = mode_self_test(args, output)
        elif args.host_only:
            line = mode_host_only(args, output)
        elif args.regenerate:
            line = mode_regenerate(args, output)
        elif args.record_first_failure:
            line = mode_record_first_failure(args, output)
        elif args.verify_profile6_proof:
            line = mode_profile6_proof(args, output)
        elif args.verify_profile6_interrupt:
            line = mode_profile6_interrupt(args, output)
        elif args.verify_original_tile_game:
            line = mode_original_tile_game(args, output)
        elif args.verify_original_indexed_game:
            line = mode_original_indexed_game(args, output)
        elif args.verify_original_command_game:
            line = mode_original_command_game(args, output)
        elif args.verify_original_address_error:
            line = mode_original_address_error(args, output)
        elif args.verify_original_nbg1_game:
            line = mode_original_nbg1_game(args, output)
        elif args.verify_original_vdp1_breadth:
            line = mode_original_vdp1_breadth(args, output)
        else:
            line = mode_verify(args, output)
    except Incomplete as error:
        print("INCOMPLETE:" + str(error))
        return 77
    except Failure as error:
        print("build_sh2_kernels: fail " + str(error), file=sys.stderr)
        return 1
    except ValueError as error:
        if not str(error).startswith("first_failure_"):
            raise
        print("build_sh2_kernels: fail " + str(error), file=sys.stderr)
        return 1
    except OSError as error:
        print("build_sh2_kernels: fail os_error:" + type(error).__name__, file=sys.stderr)
        return 1
    print(line)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
