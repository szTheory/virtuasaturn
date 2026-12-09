#!/usr/bin/env python3
"""Tile oracle self-check (Phase 30, plan 30-02; QUAL-01).

Lints tests/fixtures/original-tile-game/oracle.py and runs its --self-check as a bounded
python3 -I child (10 s deadline, capped output), requiring exit 0 and the exact final PASS
line. Loads the checked tree in a fresh module (no import, no bytecode) and verifies the
committed expected-vectors.json against the regenerated vectors. Cross-checks the oracle's
independently computed frame against the guest frame observed by
original_tile_game_contract through the same `<contract> --fixture <program.bin>
--capture-dir <dir>` CLI and schema Plan 30-01 defines: frame1(x) == frame0(x+1) for
x in 0..318 (one dot LEFT), and the oracle's SCX=511 case proves the 512-dot plane wrap
(frame511(x) == plane0[(511+x)&511]). Mutation controls change one PNT word and one cell
row and require the recomputed frame to disagree, and a stale-vector control proves the
committed literal rows are load-bearing. Tracked files are never written.
"""
from __future__ import annotations

import sys

sys.dont_write_bytecode = True

import argparse  # noqa: E402
import copy  # noqa: E402
import json  # noqa: E402
from pathlib import Path  # noqa: E402
import tempfile  # noqa: E402
import types  # noqa: E402

from audio_profile_contract_runner import check_oracle_source  # noqa: E402
from interaction_record import bounded_read, collect  # noqa: E402
from vdp1_diagnostic_contract_runner import Rejected, require, validate_process  # noqa: E402

FRAME_BYTES = 320 * 224 * 2
VECTORS_LIMIT = 64 * 1024
SELF_CHECK_DEADLINE = 10
CONTRACT_DEADLINE = 10
PASS_LINE = "# tile oracle self-check: PASS"
SCROLL = {"scx": 0, "next_scx": 1, "shift": "left", "wrap": 512}
INTERFACE = ("compute_frame", "plane_row", "build_vectors", "vectors_text", "check_vectors_file",
             "frame_bytes", "parse_json", "self_check")
LITERAL_ROWS = (0, 3, 7, 8, 100, 223)


def run_self_check(path: Path) -> None:
    """The oracle's own --self-check as a bounded child: TAP, no failed point, exact last line."""
    process = collect([sys.executable, "-I", str(path), "--self-check"], deadline=SELF_CHECK_DEADLINE)
    validate_process(process)
    stdout = process["stdout"].decode("utf-8", errors="replace")
    require(process["return_code"] == 0 and stdout.startswith("TAP version 13\n") and
            "\nnot ok " not in stdout and stdout.endswith("\n" + PASS_LINE + "\n"),
            "oracle_self_check_failed")


def load_oracle(path: Path) -> types.ModuleType:
    """Lint, then execute exactly the checked tree in a fresh module (no import, no bytecode cache)."""
    tree = check_oracle_source(path)
    module = types.ModuleType("tile_oracle")
    module.__file__ = str(path)
    try:
        exec(compile(tree, str(path), "exec"), module.__dict__)
    except Exception as error:
        raise Rejected("oracle_load") from error
    for name in INTERFACE:
        require(callable(getattr(module, name, None)), "oracle_interface:" + name)
    return module


def word(data: bytes, x: int, y: int) -> int:
    offset = 2 * (y * 320 + x)
    return (data[offset] << 8) | data[offset + 1]


def validate_record(record: dict) -> None:
    require(isinstance(record, dict) and record.get("status") == "pass", "contract_status")
    frames = record.get("frames")
    require(isinstance(frames, list) and len(frames) == 2, "contract_frames")
    for index, frame in enumerate(frames):
        require(isinstance(frame, dict) and
                set(frame) == {"capture_index", "rgb555_sha256"}, "contract_frame_schema")
        digest = frame.get("rgb555_sha256")
        require(frame.get("capture_index") == index and isinstance(digest, str) and
                len(digest) == 64 and all(character in "0123456789abcdef" for character in digest),
                "contract_frame")
    require(record.get("scroll") == SCROLL, "contract_scroll")
    require(type(record.get("vblank_in")) is int and record["vblank_in"] > 0, "contract_vblank")


def validate_captures(captures: dict[int, bytes]) -> None:
    for index in (0, 1):
        data = captures[index]
        require(len(data) == FRAME_BYTES, "capture_bytes")
        require(all(data[offset] & 0x80 == 0 for offset in range(0, len(data), 2)),
                "capture_bit15")


def cross_check(oracle, runner: Path, fixture: Path, capture_dir: Path) -> dict:
    """Oracle frame equals the guest capture through the one contract CLI and schema."""
    capture_dir.mkdir(parents=True, exist_ok=True)
    process = collect([str(runner), "--fixture", str(fixture), "--capture-dir", str(capture_dir)],
                      deadline=CONTRACT_DEADLINE)
    validate_process(process)
    require(process["return_code"] == 0 and not process["stderr"], "contract_child")
    record = oracle.parse_json(process["stdout"])
    validate_record(record)
    captures = {index: bounded_read(capture_dir / ("frame%d.rgb555" % index), FRAME_BYTES)
                for index in (0, 1)}
    validate_captures(captures)
    frames = {0: oracle.compute_frame(0, 0), 1: oracle.compute_frame(1, 0),
              511: oracle.compute_frame(511, 0)}
    require(oracle.frame_bytes(frames[0]) == captures[0], "oracle_frame0_mismatch")
    require(oracle.frame_bytes(frames[1]) == captures[1], "oracle_frame1_mismatch")
    for y in range(224):
        for x in range(319):
            require(word(captures[1], x, y) == word(captures[0], x + 1, y), "capture_shift")
        plane = oracle.plane_row(y)
        for x in range(320):
            require(frames[511][y][x] == plane[(511 + x) & 511], "oracle_wrap")
            if x:
                require(frames[511][y][x] == frames[0][y][x - 1], "oracle_wrap_window")
    return record


def check_vectors(oracle, vectors: Path) -> None:
    differing = oracle.check_vectors_file(vectors)
    require(differing is None, "vectors_mismatch:" + str(differing))


def mutation_controls(oracle, vectors: Path) -> int:
    """One PNT word, one cell row and one stale literal must each falsify the oracle."""
    baseline = oracle.compute_frame(0, 0)
    mutated = copy.deepcopy(oracle.INPUT)
    mutated["pnt"]["row0"][16] = 0x0101
    changed = oracle.compute_frame(0, 0, mutated)
    require(changed != baseline and changed[0][128] == 0x7C00 and baseline[0][128] == 0x001F,
            "control_pnt")
    mutated = copy.deepcopy(oracle.INPUT)
    mutated["cells"][0]["words"][0] = 0x0000
    changed = oracle.compute_frame(0, 0, mutated)
    require(changed != baseline and changed[0][128] == 0x0000 and baseline[0][128] == 0x001F,
            "control_cell")
    with tempfile.TemporaryDirectory(prefix="tile-oracle-controls-") as directory:
        data = json.loads(bounded_read(vectors, VECTORS_LIMIT))
        data["frames"][0]["literal_rows"][str(LITERAL_ROWS[0])][128] ^= 1
        stale = Path(directory) / "stale-vectors.json"
        stale.write_text(json.dumps(data) + "\n", encoding="utf-8")
        require(oracle.check_vectors_file(stale) is not None, "control_stale_vectors")
    return 3


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    for name in ("oracle", "vectors", "runner", "fixture", "capture-dir"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    try:
        for name in ("oracle", "vectors", "runner", "fixture"):
            require(getattr(args, name).is_file(), "missing_input:" + name)
        check_oracle_source(args.oracle)
        run_self_check(args.oracle)
        oracle = load_oracle(args.oracle)
        check_vectors(oracle, args.vectors)
        record = cross_check(oracle, args.runner, args.fixture, args.capture_dir)
        controls = mutation_controls(oracle, args.vectors)
    except (Rejected, OSError, KeyError, TypeError, ValueError) as error:
        print("tile oracle self-check failed: " + type(error).__name__ + ": " + str(error))
        return 1
    except Exception as error:  # an oracle refusal on contract output is a fail-closed mismatch
        print("tile oracle self-check failed: " + type(error).__name__ + ": " + str(error))
        return 1
    print("tile oracle self-check passed; self-check=pass; frame=320x224; wrap=512; "
          "controls=%d; vblank_in=%d" % (controls, record["vblank_in"]))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
