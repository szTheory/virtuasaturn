#!/usr/bin/env python3
"""Command-walk oracle self-check (Phase 48, plan 48-02; VDP-02 oracle leg).

Lints tests/fixtures/original-command-game/oracle.py and runs its --self-check as
a bounded python3 -I child (10 s deadline, capped output), requiring exit 0 and
the exact final PASS line. Loads the checked tree in a fresh module (no import,
no bytecode) and verifies the committed expected-vectors.json against the
regenerated vectors. Cross-checks every one of the six independently computed
scene frames against the guest captures observed by original_command_game_contract
through the same `<contract> --fixture <program.bin> --capture-dir <dir>` CLI and
schema Plan 48-01 defines, requiring the full 143360-byte capture to match. The
mutation controls flip one walk or priority rule at a time and require the frame
or walk result to disagree, and a stale-vector control proves the committed
literal rows are load-bearing. Tracked files are never written; scratch output
stays under the test's temporary or build directory.
"""
from __future__ import annotations

import sys

sys.dont_write_bytecode = True

import argparse  # noqa: E402
import hashlib  # noqa: E402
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
PASS_LINE = "# command oracle self-check: PASS"
SCENES = ("control", "priority_type0", "priority_type1",
          "compare_larger", "compare_tie", "compare_transparent")
INTERFACE = ("walk", "compute_frame", "build_vectors", "vectors_text", "check_vectors_file",
             "frame_bytes", "parse_json", "self_check", "check_mutation")
LITERAL_ROWS = (0, 1, 100, 223)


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
    module = types.ModuleType("command_oracle")
    module.__file__ = str(path)
    try:
        exec(compile(tree, str(path), "exec"), module.__dict__)
    except Exception as error:
        raise Rejected("oracle_load") from error
    for name in INTERFACE:
        require(callable(getattr(module, name, None)), "oracle_interface:" + name)
    require(isinstance(getattr(module, "INPUT", None), dict), "oracle_interface:INPUT")
    require(tuple(getattr(module, "SCENES", ())) == SCENES, "oracle_interface:SCENES")
    return module


def word(data: bytes, x: int, y: int) -> int:
    offset = 2 * (y * 320 + x)
    return (data[offset] << 8) | data[offset + 1]


def validate_record(record: dict) -> None:
    require(isinstance(record, dict) and record.get("status") == "pass", "contract_status")
    frames = record.get("frames")
    require(isinstance(frames, list) and len(frames) == len(SCENES), "contract_frames")
    for index, frame in enumerate(frames):
        require(isinstance(frame, dict) and
                set(frame) == {"capture_index", "rgb555_sha256"}, "contract_frame_schema")
        digest = frame.get("rgb555_sha256")
        require(frame.get("capture_index") == index and isinstance(digest, str) and
                len(digest) == 64 and all(character in "0123456789abcdef" for character in digest),
                "contract_frame")
    scenes = record.get("scenes")
    require(isinstance(scenes, list) and len(scenes) == len(SCENES), "contract_scenes")
    for index, scene in enumerate(scenes):
        require(isinstance(scene, dict) and
                set(scene) == {"frame_id", "capture_index", "tick", "work"}, "contract_scene_schema")
        work = scene.get("work")
        require(isinstance(work, dict) and
                set(work) == {"command_records", "command_words", "source_reads",
                              "drawing_writes", "edsr"}, "contract_work_schema")
        require(scene.get("capture_index") == index, "contract_scene_index")
    require(type(record.get("first_frame_tick")) is int and record["first_frame_tick"] > 0,
            "contract_tick")
    refusal = record.get("refusal")
    require(isinstance(refusal, dict) and refusal.get("present") == 1, "contract_refusal")


def validate_captures(captures: dict[int, bytes], record: dict) -> None:
    for index in range(len(SCENES)):
        data = captures[index]
        require(len(data) == FRAME_BYTES, "capture_bytes")
        require(all(data[offset] & 0x80 == 0 for offset in range(0, len(data), 2)),
                "capture_bit15")
        require(hashlib.sha256(data).hexdigest() == record["frames"][index]["rgb555_sha256"],
                "capture_digest")


def cross_check(oracle, runner: Path, fixture: Path, capture_dir: Path) -> dict:
    """Every oracle scene frame equals the guest capture through the one contract CLI."""
    capture_dir.mkdir(parents=True, exist_ok=True)
    process = collect([str(runner), "--fixture", str(fixture),
                       "--capture-dir", str(capture_dir), "--partition", "regular"],
                      deadline=CONTRACT_DEADLINE)
    validate_process(process)
    require(process["return_code"] == 0 and not process["stderr"], "contract_child")
    record = oracle.parse_json(process["stdout"])
    validate_record(record)
    captures = {index: bounded_read(capture_dir / ("frame%d.rgb555" % index), FRAME_BYTES)
                for index in range(len(SCENES))}
    validate_captures(captures, record)
    for index, name in enumerate(SCENES):
        require(oracle.frame_bytes(oracle.compute_frame(name)) == captures[index],
                "oracle_frame%d_mismatch" % index)
    return record


def check_vectors(oracle, vectors: Path) -> None:
    differing = oracle.check_vectors_file(vectors)
    require(differing is None, "vectors_mismatch:" + str(differing))


def mutation_controls(oracle, vectors: Path) -> int:
    """Seven rule flips plus one stale literal row must each falsify the oracle."""
    require(oracle.check_mutation() == 7, "mutation_count")
    with tempfile.TemporaryDirectory(prefix="command-oracle-controls-") as directory:
        data = json.loads(bounded_read(vectors, VECTORS_LIMIT))
        data["frames"][0]["literal_rows"][str(LITERAL_ROWS[0])][1] ^= 1
        stale = Path(directory) / "stale-vectors.json"
        stale.write_text(json.dumps(data) + "\n", encoding="utf-8")
        require(oracle.check_vectors_file(stale) is not None, "control_stale_vectors")
    return 8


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
        print("command oracle self-check failed: " + type(error).__name__ + ": " + str(error))
        return 1
    except Exception as error:  # an oracle refusal on contract output is a fail-closed mismatch
        print("command oracle self-check failed: " + type(error).__name__ + ": " + str(error))
        return 1
    print("command oracle self-check passed; self-check=pass; frames=%d; controls=%d; "
          "first_frame_tick=%d" % (len(SCENES), controls, record["first_frame_tick"]))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
