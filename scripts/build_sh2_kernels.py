#!/usr/bin/env python3
"""Build original SH-2 guest kernels with the pinned local compiler and verify them.

Modes (exactly one): --verify, --host-only, --regenerate, --self-test.
Exit status: 0 pass, 1 real failure, 2 usage error, 77 incomplete (a missing,
wrong-version, relocated or digest-changed compiler or tool; never a pass).
Only --regenerate writes committed files (tests/kernels expected vectors and
provenance). Everything else is written under build/ only.
"""

from __future__ import annotations

import argparse
import concurrent.futures
import hashlib
import json
import os
from pathlib import Path
import re
import selectors
import stat
import subprocess
import sys
import time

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
DEFAULT_AS_WRAPPER_TARGET = ROOT / "build/research-sh2-gcc/tools/sh-elf-as"
BINUTILS_ROOT = ROOT / "build/research-sh2-toolchain/work/sh-elf"
DEFAULT_PROVENANCE = KERNEL_DIR / "provenance.json"
DEFAULT_VECTORS = KERNEL_DIR / "expected-vectors.json"

KERNELS = ("arith_logic", "shifts_rotates", "multiply_divide", "narrow_memory",
           "compare_test", "call_chain", "dense_switch")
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
    started = time.monotonic()
    try:
        while selector.get_map():
            remaining = timeout - (time.monotonic() - started)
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
            status = process.wait(timeout=max(0.1, timeout - (time.monotonic() - started)))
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

    def __init__(self, gcc_root: Path, paths: dict[str, Path], measured: dict[str, dict[str, object]]):
        self.gcc_root = gcc_root
        self.paths = paths
        self.measured = measured


def admit(gcc_root: Path, provenance: dict[str, object] | None) -> Toolset:
    """Admission before any child: location, regular files, bounds, digests, versions.

    `provenance` None is the writer mode (--regenerate): everything is still required to
    exist and match the version line, but digests are measured rather than compared."""
    if gcc_root.resolve() != DEFAULT_GCC_ROOT.resolve():
        raise Incomplete("gcc_root_not_default")
    wrapper = gcc_root / "as"
    try:
        wrapper_text = read_bounded(wrapper, 64 * 1024).decode("utf-8", errors="replace")
    except Failure as error:
        raise Incomplete("compiler_as_wrapper_missing") from error
    baked = re.search(r'(?m)^ORIGINAL_AS_FOR_TARGET="([^"]*)"', wrapper_text)
    if baked is None or Path(baked.group(1)) != DEFAULT_AS_WRAPPER_TARGET:
        raise Incomplete("compiler_tree_relocated")
    paths: dict[str, Path] = {}
    for name, relative in GCC_FILES.items():
        paths[name] = gcc_root / relative
    for name, (_, relative) in BINUTILS_FILES.items():
        paths[name] = BINUTILS_ROOT / relative
    measured = {name: measure(path, name) for name, path in paths.items()}
    if provenance is not None:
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
    return Toolset(gcc_root, paths, measured)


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
    out_dir.mkdir(parents=True, exist_ok=True)
    driver = [str(tools.paths["xgcc"]), "-B" + str(tools.gcc_root) + "/"]
    kernel_object = out_dir / (kernel + ".o")
    crt0_object = out_dir / "crt0.o"
    elf = out_dir / (kernel + ".elf")
    image = out_dir / (kernel + ".bin")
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
    out_dir.mkdir(parents=True, exist_ok=True)
    executable = out_dir / (kernel + ".host")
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
    out_dir.mkdir(parents=True, exist_ok=True)
    executable = out_dir / "ub_probe.host"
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
    candidate = Path(value) if value else Path("/usr/bin/cc")
    try:
        resolved = candidate.resolve(strict=True)
    except OSError as error:
        raise Failure("host_cc_invalid") from error
    if not resolved.is_file() or not os.access(resolved, os.X_OK):
        raise Failure("host_cc_invalid")
    return str(candidate if candidate.is_absolute() else resolved)


def mode_host_only(args: argparse.Namespace, output: Path) -> str:
    host_cc = check_host_cc(args.host_cc)
    vectors = load_json(Path(args.vectors), "vectors_unreadable")
    compared = 0
    all_words = parallel_host_words(KERNELS, output, host_cc)
    for kernel in KERNELS:
        words = all_words[kernel]
        print("kernel=%s words=%d" % (kernel, len(words)))
        if check_vectors(kernel, words, vectors):
            compared += 1
        else:
            print("no-vector kernel=%s" % kernel)
    return "build_sh2_kernels: pass host kernels=%d compared=%d" % (len(KERNELS), compared)


def build_twice(kernel: str, output: Path, tools: Toolset) -> dict[str, object]:
    first = build_kernel(kernel, output, tools)
    repeat = build_kernel(kernel, output / "repeat", tools)
    if first["image_sha256"] != repeat["image_sha256"]:
        raise Failure("image_not_reproducible:" + kernel)
    return first


def mode_verify(args: argparse.Namespace, output: Path) -> str:
    provenance_path = Path(args.provenance)
    if not provenance_path.is_file():
        raise Incomplete("provenance_missing")
    provenance = load_json(provenance_path, "provenance_unreadable")
    tools = admit(Path(args.gcc_root), provenance)
    host_cc = check_host_cc(args.host_cc)
    vectors = load_json(Path(args.vectors), "vectors_unreadable")
    if provenance.get("sources") != sources_digests():
        raise Failure("source_digest_mismatch:support")
    recorded_kernels = provenance.get("kernels")
    if not isinstance(recorded_kernels, dict):
        raise Failure("provenance_kernels_missing")
    started = time.monotonic()
    check_probe(output, host_cc)
    all_words = parallel_host_words(KERNELS, output, host_cc)
    for kernel in KERNELS:
        facts = build_twice(kernel, output / "sh" / kernel, tools)
        require_unexecuted_form(kernel, str(facts["listing"]))
        words = all_words[kernel]
        if not check_vectors(kernel, words, vectors):
            raise Failure("vector_missing:" + kernel)
        entry = recorded_kernels.get(kernel)
        if not isinstance(entry, dict):
            raise Failure("provenance_kernel_missing:" + kernel)
        if entry.get("source_sha256") != source_digest(ROOT / "tests/kernels" / (kernel + ".c")):
            raise Failure("source_digest_mismatch:" + kernel)
        if entry.get("image_sha256") != facts["image_sha256"] or entry.get("image_bytes") != facts["image_bytes"]:
            raise Failure("image_digest_mismatch:" + kernel)
    return "build_sh2_kernels: pass kernels=%d names=%s elapsed_s=%.2f" % (
        len(KERNELS), ",".join(KERNELS), time.monotonic() - started)


def write_json(path: Path, data: object) -> None:
    path.write_text(json.dumps(data, indent=2, sort_keys=True) + "\n", encoding="utf-8")


def mode_regenerate(args: argparse.Namespace, output: Path) -> str:
    tools = admit(Path(args.gcc_root), None)
    host_cc = check_host_cc(args.host_cc)
    vectors: dict[str, object] = {"schema_version": 1, "kernels": {}}
    kernel_records: dict[str, object] = {}
    check_probe(output, host_cc)
    all_words = parallel_host_words(KERNELS, output, host_cc)
    # UB-free evidence: an unoptimized sanitized build must give identical words.
    unoptimized = parallel_host_words(KERNELS, output, host_cc, "-O0")
    for kernel in KERNELS:
        if unoptimized[kernel] != all_words[kernel]:
            raise Failure("o0_o2_mismatch:" + kernel)
    for kernel in KERNELS:
        facts = build_twice(kernel, output / "sh" / kernel, tools)
        extra = require_unexecuted_form(kernel, str(facts["listing"]))
        words = all_words[kernel]
        source_hash = source_digest(ROOT / "tests/kernels" / (kernel + ".c"))
        vectors["kernels"][kernel] = {  # type: ignore[index]
            "source": "tests/kernels/" + kernel + ".c",
            "source_sha256": source_hash,
            "words": words,
            "origin": "host build under halting address and undefined-behavior sanitizers",
        }
        kernel_records[kernel] = {
            "source": "tests/kernels/" + kernel + ".c",
            "source_sha256": source_hash,
            "image_bytes": facts["image_bytes"],
            "image_sha256": facts["image_sha256"],
            "unexecuted_mnemonics": extra,
        }
    provenance = {
        "schema_version": 1,
        "tool_admission_policy": TOOL_ADMISSION_POLICY,
        "compiler": {
            "name": "GCC",
            "target": "sh-elf, m2, big endian, C only, local build, never committed or shipped",
            "version_line": GCC_VERSION_LINE,
            "archive": "gcc-16.2.0.tar.xz",
            "archive_sha256": GCC_ARCHIVE_SHA256,
            "signing_key_fingerprint": GCC_KEY_FINGERPRINT,
            "gmp_mpfr_mpc_provenance": "unknown",
            "build_record": ".planning/research/v1.4-scope/COMPILER-TRIAL.md",
        },
        "binutils": {"version": EXPECTED_VERSION},
        "tools": {
            name: {"relative_path": (GCC_FILES.get(name) or BINUTILS_FILES[name][1]),
                   "size_bytes": measured["size_bytes"], "sha256": measured["sha256"]}
            for name, measured in sorted(tools.measured.items())
        },
        "libgcc_license": LIBGCC_LICENSE,
        "ub_probe": {"source": UB_PROBE, "source_sha256": source_digest(ROOT / UB_PROBE),
                     "requirement": "must exit nonzero with a sanitizer report under the host flags"},
        "image_max_bytes": IMAGE_MAX_BYTES,
        "recipe": {
            "compile": ["xgcc", "-B<gcc-root>/"] + COMPILE_FLAGS + ["-Itests/kernels", "-c", "<kernel>.c"],
            "assemble_crt0": ["xgcc", "-B<gcc-root>/", "-m2", "-mb", "-c", "crt0.S"],
            "link": ["ld-new", "-T", "workram-h.ld"] + LINK_FLAGS + ["crt0.o", "<kernel>.o", "libgcc.a"],
            "image": ["objcopy", "-O", "binary"],
            "host": ["<host-cc>"] + HOST_FLAGS,
            "host_cross_check": "-O0 replaces -O2; words must be identical",
            "environment": CHILD_ENV,
        },
        "sources": sources_digests(),
        "kernels": kernel_records,
    }
    # Everything succeeded: only now touch the committed files.
    write_json(Path(args.vectors), vectors)
    write_json(Path(args.provenance), provenance)
    return "build_sh2_kernels: regenerated kernels=%d" % len(KERNELS)


def script_child(extra: list[str]) -> tuple[int, str, str]:
    command = [sys.executable, "-B", str(SCRIPT_PATH)] + extra
    status, stdout, stderr = run_child(command, "self_child", timeout=BUILD_TIMEOUT_SECONDS)
    return status, stdout.decode("utf-8", errors="replace"), stderr.decode("utf-8", errors="replace")


def mode_self_test(args: argparse.Namespace, output: Path) -> str:
    host_cc = check_host_cc(args.host_cc)
    control_dir = output / "controls"
    control_dir.mkdir(parents=True, exist_ok=True)
    controls = 0

    def need(condition: bool, code: str) -> None:
        if not condition:
            raise Failure("self_test_failed:" + code)

    common = ["--host-cc", host_cc]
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
    # 4. A provenance copy with an altered xgcc digest is incomplete (77).
    provenance = load_json(Path(args.provenance), "provenance_unreadable")
    altered = json.loads(json.dumps(provenance))
    altered["tools"]["xgcc"]["sha256"] = "0" * 64
    altered_path = control_dir / "provenance-altered.json"
    write_json(altered_path, altered)
    status, out, _ = script_child(["--verify", "--output-dir", str(control_dir / "digest"),
                                   "--provenance", str(altered_path)] + common)
    need(status == 77 and "INCOMPLETE:" in out and "build_sh2_kernels: pass" not in out, "changed_digest")
    controls += 1
    # 5. The unaltered vectors pass --host-only; a copy with one word altered fails with exit 1.
    vectors = load_json(Path(args.vectors), "vectors_unreadable")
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
    return "build_sh2_kernels: self-test pass controls=%d" % controls


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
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
    parser.add_argument("--gcc-root", default=str(DEFAULT_GCC_ROOT),
                        help="compiler tree (any value other than the default is only ever incomplete)")
    parser.add_argument("--host-cc", default=None, help="host C compiler (default /usr/bin/cc)")
    parser.add_argument("--provenance", default=str(DEFAULT_PROVENANCE),
                        help="provenance record to compare (self-test controls pass a copy)")
    parser.add_argument("--vectors", default=str(DEFAULT_VECTORS),
                        help="expected vectors to compare (self-test controls pass a copy)")
    return parser


def resolve_output(parser: argparse.ArgumentParser, value: str) -> Path:
    output = Path(value)
    if not output.is_absolute():
        output = ROOT / output
    output = output.resolve()
    build = (ROOT / "build").resolve()
    if output == ROOT or output in ROOT.parents or output == build or build not in output.parents:
        parser.error("--output-dir must resolve under build/ and not be the project root or an ancestor")
    return output


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    output = resolve_output(parser, args.output_dir)
    try:
        output.mkdir(parents=True, exist_ok=True)
        if args.self_test:
            line = mode_self_test(args, output)
        elif args.host_only:
            line = mode_host_only(args, output)
        elif args.regenerate:
            line = mode_regenerate(args, output)
        else:
            line = mode_verify(args, output)
    except Incomplete as error:
        print("INCOMPLETE:" + str(error))
        return 77
    except Failure as error:
        print("build_sh2_kernels: fail " + str(error), file=sys.stderr)
        return 1
    except OSError as error:
        print("build_sh2_kernels: fail os_error:" + type(error).__name__, file=sys.stderr)
        return 1
    print(line)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
