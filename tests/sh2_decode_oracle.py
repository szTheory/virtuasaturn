#!/usr/bin/env python3
"""Decoder oracle: compares a decoder dumper with the pinned GNU objdump over all 65,536 words.

Usage: sh2_decode_oracle.py --dumper PATH --mode subset|full [--mutant-dumper PATH] [--work-dir DIR]

The dumper (built headless from the decoder under test) prints one line per word. The pinned binutils
objdump (absolute path under the build tree, version checked, never found through PATH) disassembles the
same words as SH-2 big-endian code. Validity and operand text are compared; the form-to-text table in
sh2_decode_forms.py is written from the manual and never derived from tool output. Both programs write
their output to files in the work directory, because the text exceeds the shared pipe caps.

Exit status: 0 pass, 1 mismatch or contract failure (`sh2_decode_oracle: <code>` on stderr), 2 usage,
77 `INCOMPLETE:<reason>` when the pinned tool is missing, unreadable or the wrong version.
Slot legality is not decided here: only objdump validity is compared.
"""

from __future__ import annotations

import argparse
import ast
import os
from pathlib import Path
import re
import resource
import signal
import stat
import subprocess
import sys
import tempfile
import time

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
sys.path.insert(0, str(ROOT / "tests"))
import sh2_admission

DEFAULT_TOOL_ROOT = ROOT / "build/research-sh2-toolchain/work/sh-elf"
DEFAULT_WORK_DIR = "build/phase20-oracle-work"
PINNED_VALID = 53752
PINNED_INVALID = 11784
PINNED_MNEMONICS = 90
PINNED_FORMS = 142
WORDS = 0x10000
FILE_SIZE_LIMIT = 16 * 1024 * 1024
CACHE_SIZE_LIMIT = 4 * 1024 * 1024
PINNED_OBJDUMP_SHA256 = "1ee49a9424e01de6ef92f58539109383bc9bb931ba616ba8a1f2dc8083505bbb"
PINNED_OBJDUMP_BYTES = 1682424
OBJDUMP_DEADLINE = 60.0
DUMPER_DEADLINE = 60.0
MASK32 = 0xFFFFFFFF
MUTANT_CODE = "decode_mismatch"

OBJDUMP_LINE = re.compile(r"^\s*([0-9a-f]+):\t([0-9a-f]{2}) ([0-9a-f]{2})\s*\t(.*)$")
OBJDUMP_FILE_HEADER = re.compile(r"^.+/words\.bin:\s+file format binary$")
DUMP_LINE = re.compile(r"^([0-9a-f]{4}) ([A-Z][A-Z0-9_]*) ([0-9]+) ([0-9]+) (-?[0-9]+) (-?[0-9]+)$")
BANNED_FORMS_NAMES = frozenset(("ev" + "al", "ex" + "ec", "com" + "pile", "__imp" + "ort__", "ope" + "n"))
PLACEHOLDER = re.compile(r"\{([a-z0-9]+)\}")
IMM_FIELDS = ("imm",)
DISP_FIELDS = ("d1", "d2", "d4", "tb", "tw", "tl")


class Incomplete(Exception):
    pass


class OracleFail(Exception):
    def __init__(self, code: str, details: list[str] | None = None) -> None:
        super().__init__(code)
        self.code = code
        self.details = details or []


def require(condition: bool, code: str, details: list[str] | None = None) -> None:
    if not condition:
        raise OracleFail(code, details)


def lint_sources() -> None:
    """The forms table is plain data, and this runner reaches the decoder only through a dumper."""
    forms_path = ROOT / "tests/sh2_decode_forms.py"
    tree = ast.parse(forms_path.read_text(encoding="utf-8"), filename=str(forms_path))
    for node in ast.walk(tree):
        require(not isinstance(node, (ast.Import, ast.ImportFrom)), "lint_forms_import")
        if isinstance(node, ast.Name):
            require(node.id not in BANNED_FORMS_NAMES, "lint_forms_call")
        if isinstance(node, ast.Attribute):
            require(node.attr not in BANNED_FORMS_NAMES, "lint_forms_call")
    own = ast.parse(Path(__file__).read_text(encoding="utf-8"), filename=__file__)
    marker = "sr" + "c/"
    docs = set()
    for node in ast.walk(own):
        if isinstance(node, (ast.Module, ast.FunctionDef, ast.ClassDef)) and node.body \
                and isinstance(node.body[0], ast.Expr) and isinstance(node.body[0].value, ast.Constant):
            docs.add(id(node.body[0].value))
    for node in ast.walk(own):
        if isinstance(node, ast.Constant) and isinstance(node.value, str) and id(node) not in docs:
            require(marker not in node.value, "lint_oracle_source_path")


def build_path(argument: str) -> Path:
    build = ROOT / "build"
    if build.is_symlink() or not build.is_dir():
        raise SystemExit(usage_error("build_root_not_directory"))
    build = build.resolve(strict=True)
    candidate = Path(argument)
    if not candidate.is_absolute():
        candidate = Path.cwd() / candidate
    candidate = Path(os.path.abspath(candidate))
    try:
        relative = candidate.relative_to(build)
    except ValueError:
        raise SystemExit(usage_error("path_outside_build"))
    current = build
    for part in relative.parts:
        current = current / part
        if current.is_symlink():
            raise SystemExit(usage_error("symlinked_build_path"))
    return candidate


def has_symlink_component(path: Path, root: Path = ROOT) -> bool:
    boundary = Path(os.path.abspath(root))
    candidate = Path(os.path.abspath(path))
    try:
        relative = candidate.relative_to(boundary)
    except ValueError:
        return True
    current = boundary
    for part in relative.parts:
        current = current / part
        if current.is_symlink():
            return True
    return False


def check_tool_path_guard(build: Path) -> None:
    """Prove an intermediate tool-directory symlink is rejected without launching a tool."""
    with tempfile.TemporaryDirectory(prefix="sh2-oracle-path-guard-", dir=build) as temporary:
        root = Path(temporary)
        normal = root / "tool-root" / "binutils" / "objdump"
        normal.parent.mkdir(parents=True)
        normal.write_bytes(b"pinned bytes")
        require(not has_symlink_component(normal, root), "objdump_path_guard_false_positive")
        target = root / "external-binutils"
        target.mkdir()
        linked_dir = root / "tool-root" / "binutils"
        normal.unlink()
        linked_dir.rmdir()
        linked_dir.symlink_to(target, target_is_directory=True)
        require(has_symlink_component(linked_dir / "objdump", root), "objdump_path_guard_missed_parent")


def require_headless_cache(binary: Path) -> None:
    cache = binary.parent / "CMakeCache.txt"
    if cache.is_symlink() or not cache.is_file():
        raise SystemExit(usage_error("headless_cache_missing"))
    try:
        if cache.stat().st_size > CACHE_SIZE_LIMIT:
            raise SystemExit(usage_error("headless_cache_too_large"))
        text = cache.read_text(encoding="utf-8", errors="strict")
    except (OSError, UnicodeError) as error:
        raise SystemExit(usage_error("headless_cache_unreadable")) from error
    for key in ("VS_ENABLE_APPKIT", "VS_ENABLE_NATIVE_TESTS"):
        if re.findall(r"(?m)^%s:BOOL=(ON|OFF)$" % key, text) != ["OFF"]:
            raise SystemExit(usage_error("headless_cache_not_off"))


def open_output(path: Path):
    if not hasattr(os, "O_NOFOLLOW"):
        raise OracleFail("nofollow_unavailable")
    flags = os.O_WRONLY | os.O_CREAT | os.O_TRUNC | os.O_NOFOLLOW
    try:
        descriptor = os.open(path, flags, 0o600)
        if not stat.S_ISREG(os.fstat(descriptor).st_mode):
            os.close(descriptor)
            raise OracleFail("output_not_regular")
        return os.fdopen(descriptor, "wb")
    except OSError as error:
        raise OracleFail("output_open") from error


def read_bounded_text(path: Path, limit: int, encoding: str) -> str:
    if not hasattr(os, "O_NOFOLLOW"):
        raise OracleFail("nofollow_unavailable")
    try:
        descriptor = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | getattr(os, "O_NONBLOCK", 0))
        with os.fdopen(descriptor, "rb") as stream:
            info = os.fstat(stream.fileno())
            require(stat.S_ISREG(info.st_mode) and info.st_size <= limit, "output_file_bound")
            data = stream.read(limit + 1)
        require(len(data) <= limit and len(data) == info.st_size, "output_file_bound")
        return data.decode(encoding, errors="strict")
    except (OSError, UnicodeError) as error:
        raise OracleFail("output_read") from error


def usage_error(code: str) -> int:
    print("sh2_decode_oracle: " + code, file=sys.stderr)
    return 2


def run_to_files(argv: list[str], out_path: Path, err_path: Path, deadline: float, code: str) -> None:
    """One local program, own session, bounded file size and time, output only to files."""
    def limits() -> None:
        resource.setrlimit(resource.RLIMIT_FSIZE, (FILE_SIZE_LIMIT, FILE_SIZE_LIMIT))

    with open_output(out_path) as out, open_output(err_path) as err:
        try:
            process = subprocess.Popen(argv, cwd=ROOT, stdin=subprocess.DEVNULL, stdout=out, stderr=err,
                                       env={"LC_ALL": "C"}, start_new_session=True, preexec_fn=limits)
        except OSError as error:
            raise OracleFail(code + "_start") from error
        try:
            status = process.wait(timeout=deadline)
        except subprocess.TimeoutExpired as error:
            try:
                os.killpg(process.pid, signal.SIGKILL)
            except OSError:
                pass
            process.wait(timeout=5.0)
            raise OracleFail(code + "_timeout") from error
    require(status == 0, code + "_status", ["status=%d" % status])


def pinned_objdump() -> Path:
    root = ROOT
    tool_root = DEFAULT_TOOL_ROOT
    if (ROOT / "build").is_symlink() or not tool_root.is_dir():
        raise Incomplete("objdump_location_changed")
    unresolved = tool_root / "binutils/objdump"
    if has_symlink_component(tool_root, root) or has_symlink_component(unresolved, root):
        raise Incomplete("objdump_location_changed")
    try:
        path = sh2_admission.tool_paths(DEFAULT_TOOL_ROOT)["objdump"]
        if has_symlink_component(path, root) or not path.exists() or path.is_symlink():
            raise Incomplete("missing_objdump")
        identity = sh2_admission.tool_file_identity(path, "objdump")
        if identity["sha256"] != PINNED_OBJDUMP_SHA256 or identity["size_bytes"] != PINNED_OBJDUMP_BYTES:
            raise Incomplete("changed_objdump_digest")
        stdout, stderr = sh2_admission.run_bounded([str(path), "--version"])
    except sh2_admission.AdmissionError as error:
        raise Incomplete(str(error)) from error
    except (OSError, ValueError, RuntimeError) as error:
        raise Incomplete("objdump_location_changed") from error
    text = (stdout + b"\n" + stderr).decode("utf-8", errors="replace")
    if not sh2_admission.validate_tool_version("objdump", text):
        raise Incomplete("wrong_objdump_version")
    return path


def normalize(text: str) -> tuple[str, str]:
    parts = text.strip().split(None, 1)
    mnemonic = parts[0]
    operands = "".join(parts[1].split()) if len(parts) > 1 else ""
    return mnemonic + (" " + operands if operands else ""), mnemonic


def read_objdump(path: Path, words_path: Path) -> list[tuple[str, str, bool]]:
    """(normalized text, mnemonic, invalid) per word; every line must be a known header or a word line."""
    entries: list[tuple[str, str, bool]] = []
    text = read_bounded_text(path, FILE_SIZE_LIMIT, "utf-8")
    require("\r" not in text, "objdump_newline")
    lines = text.splitlines()
    require(len(lines) >= 7 and lines[:1] == [""] and
            OBJDUMP_FILE_HEADER.fullmatch(lines[1]) is not None and
            lines[1].startswith(str(words_path) + ":") and lines[2:7] ==
            ["", "", "Disassembly of section .data:", "", "00000000 <.data>:"]
            , "objdump_header")
    for line in lines[7:]:
        match = OBJDUMP_LINE.match(line)
        if match is None:
            raise OracleFail("objdump_parse", [line[:80]])
        index = len(entries)
        require(index < WORDS and int(match.group(1), 16) == 2 * index, "objdump_parse", [line[:80]])
        require(int(match.group(2) + match.group(3), 16) == index, "objdump_parse", [line[:80]])
        text = re.sub(r"\s*!.*$", "", match.group(4))
        require(bool(text.strip()), "objdump_parse", [line[:80]])
        normalized, mnemonic = normalize(text)
        entries.append((normalized, mnemonic, mnemonic == ".word"))
    require(len(entries) == WORDS, "objdump_count", ["lines=%d" % len(entries)])
    return entries


def read_dump(path: Path) -> list[tuple[str, int, int, int, int]]:
    lines = read_bounded_text(path, FILE_SIZE_LIMIT, "ascii").split("\n")
    require(lines and lines[-1] == "", "dump_format")
    lines.pop()
    require(len(lines) == WORDS, "dump_count", ["lines=%d" % len(lines)])
    rows = []
    for index, line in enumerate(lines):
        match = DUMP_LINE.match(line)
        require(match is not None and int(match.group(1), 16) == index, "dump_format", [line[:80]])
        assert match is not None
        n, m = int(match.group(3)), int(match.group(4))
        require(n < 16 and m < 16, "dump_format", [line[:80]])
        rows.append((match.group(2), n, m, int(match.group(5)), int(match.group(6))))
    return rows


def expected_text(forms: dict, name: str, word: int, n: int, m: int, imm: int, disp: int) -> str:
    mnemonic, template = forms[name]
    address = 2 * word
    values = {
        "n": n, "m": m, "imm": imm, "d1": disp, "d2": 2 * disp, "d4": 4 * disp,
        "tb": "0x%x" % ((address + 4 + 2 * disp) & MASK32),
        "tw": "0x%x" % ((address + 4 + 2 * disp) & MASK32),
        "tl": "0x%x" % ((((address + 4) & ~3) + 4 * disp) & MASK32),
    }
    operands = "".join(template.format(**values).split())
    return mnemonic + (" " + operands if operands else "")


def describe(word: int, row: tuple[str, int, int, int, int], objdump: str, expected: str) -> str:
    return "word=%04x form=%s n=%d m=%d imm=%d disp=%d objdump=[%s] expected=[%s]" % (
        word, row[0], row[1], row[2], row[3], row[4], objdump, expected)


def compare(rows: list[tuple[str, int, int, int, int]], objdump: list[tuple[str, str, bool]],
            forms: dict, subset: bool) -> tuple[int, int, set[str]]:
    """Per-word checks. Returns (valid words, invalid words, form names emitted)."""
    bad: list[str] = []
    codes: list[str] = []
    valid = invalid = 0
    emitted: set[str] = set()
    for word, (row, entry) in enumerate(zip(rows, objdump)):
        name, n, m, imm, disp = row
        if n != (word >> 8) & 15 or m != (word >> 4) & 15:
            raise OracleFail("decode_field_nm", [describe(word, row, entry[0], "")])
        decoder_valid = name != "INVALID"
        if not decoder_valid:
            if imm != 0 or disp != 0:
                raise OracleFail("decode_field_unused", [describe(word, row, entry[0], "")])
            if subset:
                continue
            invalid += 1
            if not entry[2]:
                bad.append(describe(word, row, entry[0], ".word"))
            continue
        valid += 1
        emitted.add(name)
        if name not in forms:
            raise OracleFail("form_unknown", [describe(word, row, entry[0], "")])
        template = forms[name][1]
        used = set(PLACEHOLDER.findall(template))
        if (imm != 0 and not used.intersection(IMM_FIELDS)) or (disp != 0 and not used.intersection(DISP_FIELDS)):
            raise OracleFail("decode_field_unused", [describe(word, row, entry[0], "")])
        if entry[2]:
            bad.append(describe(word, row, entry[0], "valid"))
            continue
        expected = expected_text(forms, name, word, n, m, imm, disp)
        if expected != entry[0]:
            bad.append(describe(word, row, entry[0], expected))
    if bad:
        raise OracleFail(MUTANT_CODE, bad[:3])
    return valid, invalid, emitted


def check_objdump_pins(objdump: list[tuple[str, str, bool]]) -> set[str]:
    valid = sum(1 for entry in objdump if not entry[2])
    invalid = WORDS - valid
    mnemonics = {entry[1] for entry in objdump if not entry[2]}
    require(valid == PINNED_VALID and invalid == PINNED_INVALID, "pinned_counts",
            ["valid=%d invalid=%d" % (valid, invalid)])
    require(len(mnemonics) == PINNED_MNEMONICS, "pinned_mnemonics", ["mnemonics=%d" % len(mnemonics)])
    return mnemonics


def check_form_sets(forms: dict, emitted: set[str], mnemonics: set[str]) -> None:
    require(len(forms) == PINNED_FORMS, "forms_count", ["forms=%d" % len(forms)])
    missing = sorted(set(forms) - emitted)
    extra = sorted(emitted - set(forms))
    require(not missing, "forms_unreachable", missing[:3])
    require(not extra, "forms_extra", extra[:3])
    absent = sorted(name for name, entry in forms.items() if entry[0] not in mnemonics)
    require(not absent, "forms_mnemonic_absent", absent[:3])


def run_dumper(dumper: Path, work: Path, label: str) -> list[tuple[str, int, int, int, int]]:
    out_path = work / (label + ".txt")
    run_to_files([str(dumper), "--out", str(out_path)], work / (label + ".stdout"), work / (label + ".stderr"),
                 DUMPER_DEADLINE, "dumper")
    return read_dump(out_path)


def run(args: argparse.Namespace) -> list[str]:
    lint_sources()
    import sh2_decode_forms
    forms = sh2_decode_forms.FORMS
    dumper = build_path(args.dumper)
    mutant = build_path(args.mutant_dumper) if args.mutant_dumper else None
    work = build_path(args.work_dir)
    check_tool_path_guard(ROOT / "build")
    allowed_names = {"sh2_decode_dump", "sh2_decode_dump_mutant"}
    for candidate in [dumper] + ([mutant] if mutant else []):
        if not candidate.is_file() or not os.access(candidate, os.X_OK):
            raise SystemExit(usage_error("dumper_not_executable"))
        if candidate.name not in allowed_names:
            raise SystemExit(usage_error("dumper_name_refused"))
        require_headless_cache(candidate)
    if dumper.name != "sh2_decode_dump" or (mutant is not None and mutant.name != "sh2_decode_dump_mutant"):
        raise SystemExit(usage_error("dumper_role_refused"))
    objdump_path = pinned_objdump()
    work.mkdir(parents=True, exist_ok=True)
    words_path = work / "words.bin"
    with open_output(words_path) as words_file:
        words_file.write(bytes(byte for word in range(WORDS) for byte in (word >> 8, word & 255)))
    objdump_text = work / "objdump.txt"
    run_to_files([str(objdump_path), "-z", "-D", "-b", "binary", "-m", "sh2", "-EB", str(words_path)],
                 objdump_text, work / "objdump.stderr", OBJDUMP_DEADLINE, "objdump")
    if read_bounded_text(work / "objdump.stderr", FILE_SIZE_LIMIT, "utf-8") != "":
        raise Incomplete("objdump_stderr")
    objdump = read_objdump(objdump_text, words_path)
    subset = args.mode == "subset"
    mnemonics = set() if subset else check_objdump_pins(objdump)
    rows = run_dumper(dumper, work, "dumper")
    valid, invalid, emitted = compare(rows, objdump, forms, subset)
    messages = []
    if subset:
        messages.append("sh2_decode_oracle: pass subset words=%d" % valid)
    else:
        check_form_sets(forms, emitted, mnemonics)
        require(valid == PINNED_VALID and invalid == PINNED_INVALID, "decode_counts",
                ["valid=%d invalid=%d" % (valid, invalid)])
        messages.append("sh2_decode_oracle: pass valid=%d invalid=%d forms=%d" % (valid, invalid, len(emitted)))
    if mutant is not None:
        control_failure(mutant, work, objdump, forms)
        messages.append("sh2_decode_oracle: mutant rejected code=" + MUTANT_CODE)
    return messages


def control_failure(mutant: Path, work: Path, objdump: list[tuple[str, str, bool]], forms: dict) -> None:
    """The mutant decoder must fail the full comparison with the mismatch code, else the control fails."""
    try:
        rows = run_dumper(mutant, work, "dumper-mutant")
    except OracleFail as error:
        raise OracleFail("control_mutant_dumper:" + error.code) from error
    try:
        valid, invalid, emitted = compare(rows, objdump, forms, False)
        check_form_sets(forms, emitted, {entry[0] for entry in forms.values()})
    except OracleFail as error:
        require(error.code == MUTANT_CODE, "control_wrong_code:" + error.code)
        return
    raise OracleFail("control_mutant_passed")


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(prog="sh2_decode_oracle", add_help=False)
    parser.add_argument("--dumper", required=True)
    parser.add_argument("--mode", required=True, choices=("subset", "full"))
    parser.add_argument("--mutant-dumper")
    parser.add_argument("--work-dir", default=DEFAULT_WORK_DIR)
    try:
        args = parser.parse_args(argv[1:])
    except SystemExit:
        return usage_error("usage")
    if args.mutant_dumper and args.mode != "full":
        return usage_error("mutant_needs_full_mode")
    started = time.monotonic()
    try:
        messages = run(args)
    except Incomplete as error:
        print("INCOMPLETE:" + str(error))
        return 77
    except OracleFail as error:
        print("sh2_decode_oracle: " + error.code, file=sys.stderr)
        for line in error.details:
            print("  " + line, file=sys.stderr)
        return 1
    for message in messages:
        print(message)
    print("elapsed_s=%.2f" % (time.monotonic() - started))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
