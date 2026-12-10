#!/usr/bin/env python3
"""No-mutable-globals and host-symbol lint for the deterministic core.

The built archive must define no writable file-scope data symbol (`b`, `B`,
`d` or `D`), and the six deterministic core sources must not reference a host
clock, entropy, thread, atomic or floating-point facility. The host-only
`src/headless.c` and the UNIX-only `src/sh2_run.c` are outside the core archive
and are deliberately not scanned.

Compiler and sanitizer instrumentation adds writable metadata symbols under
reserved names (`l___unnamed_*`, `__asan_*`, `__ubsan_*`, `__odr_asan*`,
`__llvm_*`, `__profc_*`, `__profd_*`, `__sanitizer*`). Those are not source
state, so a narrow name-prefix filter ignores them; every other writable symbol
still fails, including on a sanitizer-instrumented archive.
"""

from __future__ import annotations

import argparse
from pathlib import Path
import re
import subprocess
import sys

sys.dont_write_bytecode = True

CORE_SOURCES = ("core.c", "scsp.c", "scu.c", "vdp2.c", "sh2.c", "sh2_decode.c")
HOST_TOKENS = (
    "time(", "clock(", "getenv(", "rand(", "srand(", "gettimeofday",
    "clock_gettime", "pthread_", "atomic_", "_Thread_local", "thread_local",
    "<time.h>", "<pthread.h>", "<stdatomic.h>", "<threads.h>", "<math.h>",
)
DATA_TYPES = frozenset("bBdD")
# Reserved compiler/sanitizer names for generated writable metadata, not source
# globals. Kept narrow and documented so a real writable global still fails,
# while a sanitizer-instrumented archive (whose ASan/UBSan metadata is writable)
# passes without weakening the source-level check.
GENERATED_SYMBOL_RE = re.compile(
    r"^(?:"
    r"l___unnamed_[0-9]+"              # clang internal unnamed data
    r"|l____asan_gen_[A-Za-z0-9_.]*"   # sanitizer generated globals/stacks/modules
    r"|___asan_global[_.].*"           # sanitizer global metadata
    r"|___asan_binder[_.].*"           # sanitizer registration metadata
    r"|___const\..*"                   # clang constant copies
    r"|____asan_globals_registered"    # sanitizer registration flag
    r"|__asan_.*|__ubsan_.*|__odr_asan.*|__llvm_.*|__profc_.*|__profd_.*"
    r"|__sanitizer.*"
    r"|_\.str(?:\.[0-9]+)?|_\.src"     # string-literal section symbols
    r"|ltmp[0-9]+"                     # LLVM local temporaries
    r")$"
)


def require(condition: bool, code: str) -> None:
    if not condition:
        raise ValueError(code)


def nm_output(archive: Path) -> str:
    try:
        process = subprocess.run(
            ["nm", "-S", "--defined-only", str(archive)],
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=30, check=False,
        )
    except OSError as error:
        raise ValueError("nm_unavailable") from error
    require(process.returncode == 0, "nm_failed")
    return process.stdout.decode("utf-8", "replace")


def data_symbols(text: str) -> list[str]:
    found = []
    for line in text.splitlines():
        parts = line.split()
        if len(parts) >= 4:
            kind, name = parts[2], parts[3]
        elif len(parts) == 3:
            kind, name = parts[1], parts[2]
        else:
            continue
        if kind in DATA_TYPES and not GENERATED_SYMBOL_RE.match(name):
            found.append(name)
    return found


def self_test() -> None:
    """Prove the generated-symbol filter is narrow and still flags real globals."""
    sample = "\n".join((
        "0000000000000004 0000000000000004 B _source_global",
        "0000000000000004 0000000000000004 d l___unnamed_1",
        "0000000000000004 0000000000000004 d ltmp3",
        "0000000000000004 0000000000000004 d __asan_global_x",
        "0000000000000004 0000000000000004 s _.str.1",
        "0000000000000004 0000000000000004 r _read_only",
        "0000000000000004 0000000000000004 T _text",
    ))
    found = data_symbols(sample)
    require(found == ["_source_global"], "self_test_classification:" + ",".join(found))


def source_hits(path: Path) -> list[tuple[str, int, str]]:
    hits = []
    for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        for token in HOST_TOKENS:
            if token in line:
                hits.append((path.name, number, token))
    return hits


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--archive", required=True, type=Path)
    parser.add_argument("--source-dir", required=True, type=Path)
    args = parser.parse_args()
    try:
        self_test()
        require(args.archive.is_file(), "archive_missing")
        require(args.source_dir.is_dir(), "source_dir_missing")
        found = data_symbols(nm_output(args.archive))
        require(not found, "mutable_global:" + ",".join(sorted(found)[:8]))
        hits = []
        for name in CORE_SOURCES:
            path = args.source_dir / "src" / name
            require(path.is_file(), "source_missing:" + name)
            hits.extend(source_hits(path))
        if hits:
            raise ValueError("host_symbol:%s:%d:%s" % hits[0])
        print("core_determinism_lint: PASS zero mutable data symbols and no host "
              "symbols in 6 core sources")
        return 0
    except (ValueError, OSError, UnicodeError) as error:
        print("core_determinism_lint: " + str(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
