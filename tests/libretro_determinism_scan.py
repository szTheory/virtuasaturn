#!/usr/bin/env python3
"""No-wall-clock source scan for the libretro wrapper.

`src/libretro.c` must derive every timestamp from the machine's synthetic tick
counter, never from the host. A sleep, a clock read (including the C11
`timespec_get` facility), a `clock_t`/`CLOCK_*` name, or a clock/sleep header
would couple a run to wall-clock time and break the determinism the core
promises, so the wrapper is scanned for a fixed token list. The scan is
registered as the `libretro_determinism_scan` CTest and runs in the pinned
Docker build beside the smoke test.

A line reports at most one token: the longest matching token wins, so
`usleep(` is named rather than its `sleep(` substring. Any hit is a failure,
so the deduplication only sharpens the message, never masks a token.
"""

from __future__ import annotations

import argparse
from pathlib import Path
import sys

sys.dont_write_bytecode = True

TOKENS = (
    "sleep(",
    "usleep(",
    "nanosleep",
    "clock_gettime",
    "gettimeofday",
    "timespec_get(",
    "clock(",
    "clock_t",
    "CLOCK_",
    "time(",
    "<unistd.h>",
    "<time.h>",
)

SELF_TEST_CLEAN = (
    "static uint64_t now(const vs_advance_result *result)\n"
    "{\n"
    "    return result->total_ticks;\n"
    "}\n"
)
SELF_TEST_PLANTED = "for (;;) { usleep(1000); }\n"
SELF_TEST_TIMESPEC = "t = timespec_get(&ts, TIME_UTC);\n"
SELF_TEST_CLOCK_NAME = "if (id == CLOCK_MONOTONIC) return 1;\n"


def line_token(line: str) -> str | None:
    """The longest wall-clock token on one line, or None for a clean line."""
    matches = [token for token in TOKENS if token in line]
    if not matches:
        return None
    return max(matches, key=len)


def hits(text: str, name: str) -> list[tuple[str, int, str]]:
    found = []
    for number, line in enumerate(text.splitlines(), 1):
        token = line_token(line)
        if token is not None:
            found.append((name, number, token))
    return found


def require(condition: bool, label: str) -> None:
    if not condition:
        raise ValueError(label)


def self_test() -> None:
    """Prove a clean sample passes and a planted token fails, exactly once."""
    clean = hits(SELF_TEST_CLEAN, "clean.c")
    require(clean == [], "self_test_clean:" + repr(clean))
    planted = hits(SELF_TEST_PLANTED, "planted.c")
    require(len(planted) == 1, "self_test_planted:" + repr(planted))
    require(planted[0][2] == "usleep(", "self_test_token:" + planted[0][2])
    timespec = hits(SELF_TEST_TIMESPEC, "timespec.c")
    require(len(timespec) == 1, "self_test_timespec:" + repr(timespec))
    require(timespec[0][2] == "timespec_get(",
            "self_test_timespec_token:" + timespec[0][2])
    clock_name = hits(SELF_TEST_CLOCK_NAME, "clock_name.c")
    require(len(clock_name) == 1, "self_test_clock_name:" + repr(clock_name))
    require(clock_name[0][2] == "CLOCK_",
            "self_test_clock_name_token:" + clock_name[0][2])


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, help="source file to scan")
    parser.add_argument("--self-test", action="store_true",
                        help="run only the scan self-test")
    args = parser.parse_args()
    try:
        # The self-test runs on every invocation, before the source is read, so
        # the registered CTest exercises both the self-test and the scan.
        self_test()
        if args.self_test:
            print("libretro_determinism_scan: PASS self-test")
            return 0
        require(args.source is not None, "source_missing")
        require(args.source.is_file(), "source_missing:" + str(args.source))
        found = hits(args.source.read_text(encoding="utf-8"), str(args.source))
        if found:
            name, number, token = found[0]
            raise ValueError("%s:%d:%s" % (name, number, token))
        print("libretro_determinism_scan: PASS no wall-clock or sleep facility "
              "in src/libretro.c")
        return 0
    except (ValueError, OSError, UnicodeError) as error:
        print("libretro_determinism_scan: " + str(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
