#!/usr/bin/env python3
"""Address-error oracle self-check (Phase 53, plan 53-02).

Lints tests/fixtures/original-address-error/oracle.py and runs its --self-check
as a bounded python3 -I child (10 s deadline, capped output), requiring exit 0
and the exact final PASS line.  Loads the checked tree in a fresh module (no
import, no bytecode) and verifies the committed expected-vectors.json against
the regenerated vectors.  Cross-checks every oracle-computed scene value (the
vector address, saved PC, stacked SR, live SR and kind) against the guest record
observed by original_address_error_contract through the same
`<contract> --fixture <program.bin> --capture-dir <dir>` CLI Plan 53-02 defines,
requiring the full 143360-byte capture digest to match.  The mutation controls
flip one rule at a time and require a differing result, and a stale-vector
control proves the committed literals are load-bearing.  Tracked files are never
written; scratch output stays under the test's temporary or build directory.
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
PASS_LINE = "# address error oracle self-check: PASS"
SCENES = ("data_alignment", "data_range", "fetch")
INTERFACE = ("walk", "compute_scene", "build_vectors", "vectors_text", "dump_json",
             "check_vectors_file", "parse_json", "self_check", "check_mutation")
ROW0 = (0x0000, 0x001F, 0x0000, 0x03E0)


def run_self_check(path: Path) -> None:
    """The oracle's own --self-check as a bounded child: TAP, no failed point, exact last line."""
    process = collect([sys.executable, "-I", str(path), "--self-check"],
                      deadline=SELF_CHECK_DEADLINE)
    validate_process(process)
    stdout = process["stdout"].decode("utf-8", errors="replace")
    require(process["return_code"] == 0 and stdout.startswith("TAP version 13\n") and
            "\nnot ok " not in stdout and stdout.endswith("\n" + PASS_LINE + "\n"),
            "oracle_self_check_failed")


def load_oracle(path: Path) -> types.ModuleType:
    """Lint, then execute exactly the checked tree in a fresh module (no import, no bytecode cache)."""
    tree = check_oracle_source(path)
    module = types.ModuleType("address_error_oracle")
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
    require(record.get("profile") == 10, "contract_profile")
    require(type(record.get("vector_address")) is int, "contract_vector")
    require(type(record.get("handler_address")) is int, "contract_handler")
    scenes = record.get("scenes")
    require(isinstance(scenes, list) and len(scenes) == len(SCENES), "contract_scenes")
    for index, scene in enumerate(scenes):
        require(isinstance(scene, dict) and
                set(scene) == {"index", "kind", "saved_pc", "stacked_sr", "live_sr"},
                "contract_scene_schema")
        require(scene.get("index") == index, "contract_scene_index")
    frame = record.get("frame")
    require(isinstance(frame, dict) and
            set(frame) == {"frame_id", "width", "height", "row_stride_bytes", "rgb555_sha256"},
            "contract_frame_schema")
    require(frame.get("width") == 320 and frame.get("height") == 224 and
            frame.get("row_stride_bytes") == 640, "contract_frame_geometry")
    digest = frame.get("rgb555_sha256")
    require(isinstance(digest, str) and len(digest) == 64 and
            all(character in "0123456789abcdef" for character in digest), "contract_frame_digest")
    require(record.get("stop_reason") == "waiting_for_interrupt", "contract_stop")
    require(record.get("fault_kind") == 0, "contract_fault")
    require(record.get("progress") == 3, "contract_progress")


def validate_captures(captures: dict[int, bytes], record: dict) -> None:
    data = captures[0]
    require(len(data) == FRAME_BYTES, "capture_bytes")
    require(all(data[offset] & 0x80 == 0 for offset in range(0, len(data), 2)),
            "capture_bit15")
    require(hashlib.sha256(data).hexdigest() == record["frame"]["rgb555_sha256"],
            "capture_digest")
    for x, expected in enumerate(ROW0):
        require(word(data, x, 0) == expected, "capture_literal")


def cross_check(oracle, runner: Path, fixture: Path, capture_dir: Path) -> dict:
    """Every oracle scene value equals the guest record; the frame marker matches the capture."""
    capture_dir.mkdir(parents=True, exist_ok=True)
    process = collect([str(runner), "--fixture", str(fixture),
                       "--capture-dir", str(capture_dir)], deadline=CONTRACT_DEADLINE)
    validate_process(process)
    require(process["return_code"] == 0 and not process["stderr"], "contract_child")
    record = oracle.parse_json(process["stdout"])
    validate_record(record)
    captures = {0: bounded_read(capture_dir / "frame0.rgb555", FRAME_BYTES)}
    validate_captures(captures, record)
    computed = oracle.walk(oracle.INPUT["scenes"])
    require([scene["name"] for scene in computed] == list(SCENES), "oracle_scene_names")
    require(computed[0]["vector_address"] == record["vector_address"], "oracle_vector")
    for index, scene in enumerate(computed):
        observed = record["scenes"][index]
        for field in ("kind", "saved_pc", "stacked_sr", "live_sr"):
            require(scene[field] == observed[field], "oracle_scene%d_%s" % (index, field))
    vectors = oracle.build_vectors()
    require(vectors["frame_marker"]["rgb555_sha256"] == record["frame"]["rgb555_sha256"],
            "oracle_frame_marker")
    return record


def check_vectors(oracle, vectors: Path) -> None:
    differing = oracle.check_vectors_file(vectors)
    require(differing is None, "vectors_mismatch:" + str(differing))


def mutation_controls(oracle, vectors: Path) -> int:
    """Seven rule flips plus one stale literal must each falsify the oracle."""
    require(oracle.check_mutation() == 7, "mutation_count")
    with tempfile.TemporaryDirectory(prefix="address-error-oracle-controls-") as directory:
        data = json.loads(bounded_read(vectors, VECTORS_LIMIT))
        data["scenes"][0]["saved_pc"] ^= 1
        stale = Path(directory) / "stale-vectors.json"
        # Serialize through the oracle's own formatter with only the literal
        # changed, so the control is sensitive to the oracle's use of
        # scenes[0].saved_pc instead of tripping on a serialization mismatch.
        stale.write_text(oracle.dump_json(data) + "\n", encoding="utf-8")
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
        print("address error oracle self-check failed: " + type(error).__name__ + ": " + str(error))
        return 1
    except Exception as error:  # an oracle refusal on contract output is a fail-closed mismatch
        print("address error oracle self-check failed: " + type(error).__name__ + ": " + str(error))
        return 1
    print("address error oracle self-check passed; self-check=pass; scenes=%d; controls=%d; "
          "frame_id=%d" % (len(SCENES), controls, record["frame"]["frame_id"]))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
