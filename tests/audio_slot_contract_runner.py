#!/usr/bin/env python3
"""audio_slot_contract: every slot-oracle case through the public-API script player.

Lints tests/fixtures/audio-slot-cases/oracle.py with check_oracle_source (the profile runner's
static independence lint, shared; its rejection controls run there), executes exactly the checked
tree with load_slot_oracle and requires
oracle.vectors_text() to equal the committed vectors byte for byte. For every case it writes
oracle.script_text(case) to a temporary file, runs the player once (10 s deadline) and requires the
full frame stream and end line to equal oracle.render_case(case) and the committed frame_count, end,
16-frame window and SHA-256 digests; claim measures (periods, gain ratios) are re-measured from the
player stream. Rejection controls with exact predicates follow. Only temporary files are written.
A pass establishes agreement between two project-authored programs under the recorded model
policy, not hardware behavior.
"""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import re
import sys
import tempfile
import types

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from interaction_record import collect, excerpt  # noqa: E402
from vdp1_diagnostic_contract_runner import (  # noqa: E402
    Rejected, expect_rejected, load_json_record, require, validate_exit, validate_process)
from audio_profile_contract_runner import check_oracle_source, parse_player  # noqa: E402

CONTRACT_DEADLINE = 10
VECTORS_LIMIT = 65536  # load_json_record's bound
SLOT_INTERFACE = ("case_ids", "script_text", "render_case", "vectors_text", "trunc_div")
REQUIRED_CASES = (
    "idle_counted_zero", "keyon_tick_512", "keyon_tick_513", "keyoff_frame", "sa_nonzero_16bit",
    "loop_lsa_positive", "loop_step_overshoot", "loop_off_end_step2", "pcm8_signed", "pitch_oct0",
    "pitch_oct1_c5", "pitch_oct2", "pitch_oct3", "pitch_b3_fault", "tl_bit4", "tl_bit5", "tl_bit6", "tl_bit7",
    "disdl_6", "disdl_1", "disdl_0", "dipan_left_2", "dipan_right_2", "dipan_left_14", "dipan_left_mute",
    "dipan_right_mute", "mvol_endpoints", "clip_positive", "clip_negative", "sum32_clamp", "overlapping_cue",
    "ended_slot_ignored", "kyonex_latch", "sdir_bypass", "trunc16_negative_odd", "trunc8_negative")
CASE_KEYS = {"id", "claim", "policy_rows", "source_rows", "frame_count", "end", "window_start", "window",
             "stream_sha256", "script_sha256"}
CLAIMS = frozenset({"relative_gain", "period", "loop_position", "silence", "typed_fault"})
WINDOW = 16
BASE = 0x06004000
IMAGE_CAPACITY = 65536
END_FIELDS = re.compile(rb"end ticks=([0-9]+) frames=([0-9]+) stop=([a-z_]+) fault=([a-z_]+) "
                        rb"pc=(none|0x[0-9a-f]{8}) address=(none|0x[0-9a-f]{8})")
TRUNC_LINE = "    return quotient if numerator >= 0 else -quotient\n"
FLOOR_LINE = "    return numerator // divisor\n"
TL5_LINE, TL5_MUTATED = "w 0x25b0000c 0x0020\n", "w 0x25b0000c 0x0040\n"  # tl_bit5 slot 0 +0C: TL bit 5 -> bit 6
PLAYER_REFUSALS = (  # (name, script text, exact stderr code) for the malformed-script controls
    ("literal_range", "w 0x25b00400 0x0200\n" + "".join("w 0x%08x 0x0001\n" % (0x25A00000 + 2 * i)
                                                         for i in range(299)), "script_literal_range"),
    ("syntax", "w 0x25b00400 0x0200\nw 0x25b00400\n", "script_syntax:2"),
    ("burn_zero", "# comment\nn 0\n", "script_syntax:2"),
    ("burn_limit", "n 1000001\n", "script_syntax:1"),
    ("value_width", "w 0x25b00400 0x10200\n", "script_syntax:1"),
    ("op_limit", "n 1\n" * 401, "script_op_limit"))
PASS_MESSAGE = "audio slot contract passed; %d oracle cases, player streams and rejection controls verified."


def mismatch(code: str, detail: str) -> Rejected:
    error = Rejected(code)
    error.detail = detail
    return error


def read_bounded(path: Path, limit: int, kind: str) -> bytes:
    try:
        with path.open("rb") as stream:
            data = stream.read(limit + 1)
    except OSError as error:
        raise Rejected(kind + "_unreadable") from error
    require(len(data) <= limit, kind + "_size_limit")
    return data


def load_slot_oracle(path: Path) -> types.ModuleType:
    """load_oracle's mechanics (execute exactly the checked tree) with the slot interface instead."""
    tree = check_oracle_source(path)
    spec = importlib.util.spec_from_file_location("audio_slot_oracle", path)
    require(spec is not None, "oracle_load")
    module = importlib.util.module_from_spec(spec)
    try:
        exec(compile(tree, str(path), "exec"), module.__dict__)
    except Exception as error:
        raise Rejected("oracle_load") from error
    for name in SLOT_INTERFACE:
        require(callable(getattr(module, name, None)), "oracle_interface:" + name)
    return module


def first_difference(committed: dict, expected: dict):
    """None when equal, else the first differing case id (cases first), else the top-level key."""
    cases = committed.get("cases")
    if not isinstance(cases, list) or not all(isinstance(case, dict) for case in cases):
        return "cases"
    by_id = {case.get("id"): case for case in cases}
    if len(by_id) != len(cases):
        return "cases"
    for case in expected["cases"]:
        if by_id.get(case["id"]) != case:
            return case["id"]
    if list(by_id) != [case["id"] for case in expected["cases"]]:
        return "cases"
    for key in list(expected) + [key for key in committed if key not in expected]:
        if committed.get(key) != expected.get(key):
            return key
    return None


def check_vectors(oracle: types.ModuleType, path: Path) -> dict:
    record = load_json_record(path)
    expected_text = oracle.vectors_text()
    expected = json.loads(expected_text)
    differing = first_difference(record, expected)
    require(differing is None, "vectors_mismatch:" + str(differing))
    require(read_bounded(path, VECTORS_LIMIT, "vectors") == expected_text.encode("utf-8"),
            "vectors_mismatch:serialization")
    ids = [case["id"] for case in record["cases"]]
    require(ids == list(oracle.case_ids()) and set(REQUIRED_CASES) <= set(ids), "vectors_structure:case_set")
    for case in record["cases"]:
        code = "vectors_structure:" + case["id"]
        require(CASE_KEYS <= set(case) <= CASE_KEYS | {"measure"} and case["claim"] in CLAIMS, code)
        require(isinstance(case["window"], list) and len(case["window"]) == WINDOW, code)
        require(case["claim"] != "period" or {"table_length", "step", "period_frames"} == set(case["measure"]), code)
    return record


def stream_digest(frames: list) -> str:
    return hashlib.sha256("".join("%d %d\n" % (left, right) for left, right in frames).encode("utf-8")).hexdigest()


def first_sounding(frames: list):
    return next((index for index, frame in enumerate(frames) if frame != [0, 0]), None)


def measured_period(frames: list, start: int):
    tail = frames[start:]
    for period in range(1, len(tail) // 2 + 1):
        if all(tail[i] == tail[i + period] for i in range(len(tail) - period)):
            return period
    return None


def check_measure(case: dict, frames: list, code: str) -> None:
    """Re-measure the case's claim from the player stream (independent of the full-stream equality)."""
    measure = case.get("measure")
    start = first_sounding(frames)
    if case["claim"] == "period":
        require(start is not None and measure["period_frames"] * measure["step"] == measure["table_length"], code)
        require(measured_period(frames, start) == measure["period_frames"], code)
    elif measure is not None:  # gain cases: input +16384 then -16384, divisor 0 is a muted channel
        expected = [measure["input"] // divisor if divisor else 0 for divisor in measure["divisor"]]
        if start is None:
            require(expected == [0, 0], code)
        else:
            require(frames[start] == expected and frames[start + 1] == [-value for value in expected], code)
    if case["claim"] == "silence":  # a counted zero on at least one channel of some frame
        require(any(0 in frame for frame in frames), code)
    if case["claim"] == "typed_fault":
        require(case["end"]["stop"] == "guest_fault", code)


def compare_case(case: dict, frames: list, end: bytes, rendered: dict) -> None:
    """Player stream and end line against the oracle rendering and the committed vector."""
    identifier = case["id"]
    code = "slot_case_mismatch:" + identifier
    expected = rendered["frames"]
    if frames != expected:
        index = next((i for i in range(min(len(frames), len(expected))) if frames[i] != expected[i]), None)
        detail = ("frame count %d, expected %d" % (len(frames), len(expected)) if index is None else
                  "first differing frame %d: expected %s, actual %s" % (index, expected[index], frames[index]))
        raise mismatch(code, detail)
    match = END_FIELDS.fullmatch(end)
    require(match is not None, code)
    ticks, count, stop, fault, pc, address = match.groups()
    observed = {"ticks": int(ticks), "frames": int(count), "stop": stop.decode(), "fault": fault.decode(),
                "address": address.decode()}
    if observed != rendered["end"]:
        raise mismatch(code, "end %s, expected %s" % (observed, rendered["end"]))
    if fault == b"none":
        require(pc == b"none", code)
    else:  # the fault pc names a guest instruction inside the loaded script image
        require(pc != b"none" and BASE <= int(pc, 16) < BASE + IMAGE_CAPACITY and int(pc, 16) % 2 == 0, code)
    require(case["end"] == observed and case["frame_count"] >= observed["frames"], code)
    require(observed["stop"] != "budget_exhausted" or case["frame_count"] == observed["frames"], code)
    start = case["window_start"]
    require(frames[start:start + WINDOW] == case["window"], code)
    require(stream_digest(frames) == case["stream_sha256"], code)
    check_measure(case, frames, code)


def run_player(player: str, directory: Path, name: str, text: str, frames: int) -> dict:
    path = directory / (name + ".script")
    path.write_text(text, encoding="utf-8")
    process = collect([player, "--script", str(path), "--frames", str(frames)], deadline=CONTRACT_DEADLINE)
    validate_process(process)
    return process


def player_stream(process: dict, code: str):
    validate_exit(process, code)
    require(not process["stderr"], code)
    return parse_player(process["stdout"], code)


def run_cases(args, oracle, record: dict, directory: Path, processes: dict) -> dict:
    observed = {}
    for case in record["cases"]:
        identifier = case["id"]
        code = "slot_case_mismatch:" + identifier
        text = oracle.script_text(identifier)
        require(hashlib.sha256(text.encode("utf-8")).hexdigest() == case["script_sha256"], code)
        process = run_player(args.player, directory, identifier, text, case["frame_count"])
        processes[identifier] = process
        frames, end = player_stream(process, code)
        rendered = oracle.render_case(identifier)
        compare_case(case, frames, end, rendered)
        observed[identifier] = (process["stdout"], frames, end, rendered)
    return observed


def stream_controls(record: dict, observed: dict) -> None:
    cases = {case["id"]: case for case in record["cases"]}
    stdout, frames, end, rendered = observed["tl_bit4"]
    flipped = [list(frame) for frame in frames]
    flipped[3][0] += 1
    expect_rejected(lambda: compare_case(cases["tl_bit4"], flipped, end, rendered), "slot_case_mismatch:tl_bit4")
    lines = stdout.split(b"\n")
    shortened = b"\n".join(lines[:-3] + lines[-2:])  # the last frame line removed
    require(shortened != stdout and b"frame %d " % (len(frames) - 1) not in shortened, "control_setup:truncation")

    def truncated():
        parsed, parsed_end = parse_player(shortened, "slot_case_mismatch:tl_bit4")
        compare_case(cases["tl_bit4"], parsed, parsed_end, rendered)

    expect_rejected(truncated, "slot_case_mismatch:tl_bit4")


def vector_controls(oracle, vectors: Path, directory: Path) -> None:
    committed = json.loads(read_bounded(vectors, VECTORS_LIMIT, "vectors"))
    changed = json.loads(json.dumps(committed))
    changed["cases"][5]["window"][2][1] += 1
    path = directory / "expected-vectors.json"
    path.write_text(json.dumps(changed, indent=2) + "\n", encoding="utf-8")
    expect_rejected(lambda: check_vectors(oracle, path), "vectors_mismatch:" + changed["cases"][5]["id"])
    path.write_text('{"schema_version": 1, "schema_version": 1}\n', encoding="utf-8")
    expect_rejected(lambda: check_vectors(oracle, path), "vectors_duplicate_json_key")
    path.write_text(" " * (VECTORS_LIMIT + 1), encoding="utf-8")
    expect_rejected(lambda: check_vectors(oracle, path), "vectors_size_limit")
    path.write_text('{"cadence": NaN}\n', encoding="utf-8")
    expect_rejected(lambda: check_vectors(oracle, path), "vectors_nonfinite_json_number")


def oracle_controls(source: str, directory: Path, observed: dict) -> None:
    require(source.count(TRUNC_LINE) == 1, "control_setup:floor_division")
    floored_path = directory / "floor_oracle.py"
    floored_path.write_text(source.replace(TRUNC_LINE, FLOOR_LINE), encoding="utf-8")
    floored = load_slot_oracle(floored_path)
    require(floored.trunc_div(-3, 2) == -2, "control_setup:floor_division")
    frames = observed["trunc16_negative_odd"][1]
    if floored.render_case("trunc16_negative_odd")["frames"] == frames:
        raise Rejected("negative_control_accepted:floor_division")
    imported = directory / "import_oracle.py"
    imported.write_text("import ctypes\n" + source, encoding="utf-8")
    expect_rejected(lambda: load_slot_oracle(imported), "oracle_forbidden_import:ctypes")


def player_controls(args, oracle, record: dict, directory: Path, processes: dict) -> None:
    case = next(item for item in record["cases"] if item["id"] == "tl_bit5")
    text = oracle.script_text("tl_bit5")
    require(text.count(TL5_LINE) == 1, "control_setup:mutated_script")
    process = run_player(args.player, directory, "mutated_tl_bit5", text.replace(TL5_LINE, TL5_MUTATED),
                         case["frame_count"])
    processes["mutated_script"] = process
    frames, _end = player_stream(process, "control_setup:mutated_script")
    if frames == oracle.render_case("tl_bit5")["frames"] or stream_digest(frames) == case["stream_sha256"]:
        raise Rejected("negative_control_accepted:mutated_script")
    for name, script, code in PLAYER_REFUSALS:
        process = run_player(args.player, directory, "refusal_" + name, script, 1)
        processes["refusal_" + name] = process
        if process["return_code"] != 2 or process["stdout"] or \
                process["stderr"] != ("audio_slot_player: " + code + "\n").encode():
            raise Rejected("negative_control_accepted:" + name)


def parse_args(argv):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--player", required=True, help="audio_slot_player executable")
    parser.add_argument("--oracle", required=True, type=Path, help="tests/fixtures/audio-slot-cases/oracle.py")
    parser.add_argument("--vectors", required=True, type=Path, help="committed expected-vectors.json")
    return parser.parse_args(argv)


def main(argv=None) -> int:
    args = parse_args(argv)
    processes = {}
    try:
        source = read_bounded(args.oracle, 64 * 1024, "oracle").decode("utf-8")
        oracle = load_slot_oracle(args.oracle)
        record = check_vectors(oracle, args.vectors)
        with tempfile.TemporaryDirectory(prefix="audio-slot-contract-") as name:
            directory = Path(name)
            observed = run_cases(args, oracle, record, directory, processes)
            stream_controls(record, observed)
            vector_controls(oracle, args.vectors, directory)
            oracle_controls(source, directory, observed)
            player_controls(args, oracle, record, directory, processes)
        print(PASS_MESSAGE % len(record["cases"]))
        return 0
    except Rejected as error:
        code = str(error)
        detail = getattr(error, "detail", None)
    except Exception as error:  # an oracle precondition or a harness defect, never a pass
        code = ("oracle_error:" + str(error) if type(error).__name__ == "OracleError"
                else "harness_exception:" + type(error).__name__)
        detail = None
    print("audio slot contract failed: " + code, file=sys.stderr)
    if detail:
        print("detail: " + detail, file=sys.stderr)
    for name, process in list(processes.items())[-2:]:
        print(name + " stdout: " + excerpt(process["stdout"]), file=sys.stderr)
        print(name + " stderr: " + excerpt(process["stderr"]), file=sys.stderr)
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
