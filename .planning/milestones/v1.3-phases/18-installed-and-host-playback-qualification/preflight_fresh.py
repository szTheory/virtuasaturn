#!/usr/bin/env python3
"""Source binding for 18-BACKGROUND-PREFLIGHT.md (Phase 18 D-14).

--write  hashes every bound native-affecting file into the document's single
         fenced JSON block.
--check  exits 1 and lists every missing, extra or changed binding.
Standard library only; safe under `python3 -I -B`.
"""
import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[3]
DOC = Path(__file__).resolve().parent / "18-BACKGROUND-PREFLIGHT.md"
BOUND = (
    "src/host/macos/appkit_host.h",
    "src/host/macos/appkit_host.m",
    "src/host/macos/main.m",
    "src/host/macos/audio_sink.h",
    "tests/appkit_audio_smoke.m",
    "tests/appkit_audio_runner.py",
    "tests/audio_reference.h",
    "tests/appkit_background_smoke.m",
    "tests/appkit_host_runner.py",
    "tests/interaction_record.py",
    "tests/installed/CMakeLists.txt",
    "tests/installed_consumer.py",
    "scripts/check.py",
    "scripts/check.sh",
    "CMakeLists.txt",
    "include/virtuasaturn/core.h",
)
BLOCK = re.compile(r"```json\n(.*?)\n```", re.S)
LIMIT = 1 << 20


def digest(relative):
    path = ROOT / relative
    with path.open("rb") as stream:
        data = stream.read(LIMIT + 1)
    if len(data) > LIMIT:
        raise ValueError("file_limit:" + relative)
    return hashlib.sha256(data).hexdigest()


def current():
    return {relative: digest(relative) for relative in BOUND}


def block(text):
    blocks = BLOCK.findall(text)
    if len(blocks) != 1:
        raise ValueError("expected exactly one fenced json block, found %d" % len(blocks))
    return blocks[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--write", action="store_true")
    mode.add_argument("--check", action="store_true")
    args = parser.parse_args()
    text = DOC.read_text(encoding="utf-8")
    old = block(text)
    if args.write:
        payload = json.dumps(current(), indent=2)
        DOC.write_text(text.replace("```json\n" + old + "\n```", "```json\n" + payload + "\n```", 1),
                       encoding="utf-8")
        print("preflight binding written: %d files" % len(BOUND))
        return 0
    recorded = json.loads(old)
    now = current()
    problems = ["missing binding: " + name for name in BOUND if name not in recorded]
    problems += ["extra binding: " + name for name in sorted(set(recorded) - set(BOUND))]
    problems += ["changed: " + name for name in BOUND if name in recorded and recorded[name] != now[name]]
    for problem in problems:
        print(problem)
    if problems:
        print("preflight binding stale: %d problem(s)" % len(problems))
        return 1
    print("preflight binding fresh: %d files" % len(BOUND))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
