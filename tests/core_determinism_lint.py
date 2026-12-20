#!/usr/bin/env python3
"""No-mutable-globals and host-symbol lint for the deterministic core.

The built archive must define no writable file-scope data symbol (BSS, data,
common or weak object), and the eight deterministic core sources, their local
headers and the public header must not reference a host clock, entropy, thread,
atomic or floating-point facility. The host-only `src/headless.c` and the
UNIX-only `src/sh2_run.c` are outside the core archive and are deliberately not
scanned.

Compiler and sanitizer instrumentation adds writable metadata under reserved
names (`l___unnamed_*`, `ltmpN`, `___asan_*`, `___const.*`, `_.str*`,
`__asan_*`, `__ubsan_*`, `__odr_asan*`, `__llvm_*`, `__profc_*`, `__profd_*`,
`__sanitizer*`). Those are not source state, so a narrow name-pattern filter
ignores them; every other writable symbol still fails, including on a
sanitizer-instrumented archive.
"""

from __future__ import annotations

import argparse
from pathlib import Path
import re
import subprocess
import sys

sys.dont_write_bytecode = True

CORE_SOURCES = ("core.c", "onchip.c", "scsp.c", "scu.c", "smpc.c", "cd.c", "vdp2.c", "sh2.c", "sh2_decode.c")
# The core sources reach host facilities through their headers too, so the
# local headers and the public header are scanned with the same token list.
CORE_HEADERS = ("onchip.h", "scsp.h", "scu.h", "smpc.h", "cd.h", "sh2.h", "sh2_decode.h", "vdp2.h")
PUBLIC_HEADER = Path("include") / "virtuasaturn" / "core.h"
HOST_TOKENS = (
    "time(", "clock(", "getenv(", "rand(", "srand(", "gettimeofday",
    "clock_gettime", "pthread_", "atomic_", "_Thread_local", "thread_local",
    "random(", "arc4random(", "getentropy(", "localtime(", "mktime(", "strftime(",
    "<time.h>", "<pthread.h>", "<stdatomic.h>", "<threads.h>", "<math.h>",
)
DATA_TYPES = frozenset("bBdD")
# Writable file-scope data also appears as a common (tentative, -fcommon)
# symbol (`C`), a small-data object (`G`/`g`), or a weak object (`V`/`v`).
# Mach-O nm reports symbols in non-text/data/bss sections -- including the
# read-only `__const` section that holds `static const` arrays -- as `S`/`s`,
# so those letters are writable only under GNU nm semantics.
MUTABLE_TYPES = DATA_TYPES | frozenset("CGgVv")
if sys.platform != "darwin":
    MUTABLE_TYPES |= frozenset("Ss")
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
        if kind in MUTABLE_TYPES and not GENERATED_SYMBOL_RE.match(name):
            found.append(name)
    return found


def self_test() -> None:
    """Prove the generated-symbol filter is narrow and writable kinds still fail."""
    sample = "\n".join((
        "0000000000000004 0000000000000004 B _source_global",
        "0000000000000004 0000000000000004 C _common_var",
        "0000000000000004 0000000000000004 V _weak_object",
        "0000000000000004 0000000000000004 d l___unnamed_1",
        "0000000000000004 0000000000000004 d ltmp3",
        "0000000000000004 0000000000000004 d __asan_global_x",
        "0000000000000004 0000000000000004 s _.str.1",
        "0000000000000004 0000000000000004 r _read_only",
        "0000000000000004 0000000000000004 T _text",
        "0000000000000004 0000000000000004 s _const_array",
    ))
    expected = ["_source_global", "_common_var", "_weak_object"]
    if "s" in MUTABLE_TYPES:
        expected.append("_const_array")
    found = data_symbols(sample)
    require(found == expected, "self_test_classification:" + ",".join(found))
    require(text_hits("#include <time.h>\n", "header.h") == [("header.h", 1, "<time.h>")],
            "self_test_header_token")
    require(text_hits("value = arc4random();\n", "header.h"), "self_test_entropy_token")
    require(not text_hits("typedef int clean_type;\n", "clean.h"), "self_test_clean_header")


def text_hits(text: str, name: str) -> list[tuple[str, int, str]]:
    hits = []
    for number, line in enumerate(text.splitlines(), 1):
        for token in HOST_TOKENS:
            if token in line:
                hits.append((name, number, token))
    return hits


def source_hits(path: Path) -> list[tuple[str, int, str]]:
    return text_hits(path.read_text(encoding="utf-8"), path.name)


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
        for name in CORE_HEADERS:
            path = args.source_dir / "src" / name
            require(path.is_file(), "source_missing:" + name)
            hits.extend(source_hits(path))
        public_header = args.source_dir / PUBLIC_HEADER
        require(public_header.is_file(), "source_missing:" + PUBLIC_HEADER.as_posix())
        hits.extend(source_hits(public_header))
        if hits:
            raise ValueError("host_symbol:%s:%d:%s" % hits[0])
        print("core_determinism_lint: PASS zero mutable data symbols and no host "
              "symbols in 9 core sources, 8 local headers and the public header")
        return 0
    except (ValueError, OSError, UnicodeError) as error:
        print("core_determinism_lint: " + str(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
