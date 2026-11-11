#!/usr/bin/env python3
"""Validate baseline/control execution and retained, explicitly inactive vectors."""
from __future__ import annotations

import argparse
import copy
import json
from pathlib import Path
import sys
import tempfile

sys.dont_write_bytecode = True
from interaction_record import collect, excerpt

# Independently reviewed assertions, not imported from fixture/build/core code.
SURFACE_CASES = {
    "black_transparency": {
        "source_words": ["8000", "0000"], "initial_surface": ["0000", "0000"],
        "expected_surface": ["8000", "0000"],
    },
    "second_end_code": {
        "source_words": ["801f", "7fff", "0000", "7fff", "83e0"],
        "initial_surface": ["0000", "0000", "0000", "0000", "0000"],
        "expected_surface": ["801f", "0000", "0000", "0000", "0000"],
    },
    "second_source_overlap": {
        "source_addresses": ["05c00200", "05c00220"], "position": [3, 2],
        "first_sprite": ["801f", "801f"], "second_sprite": ["83e0", "0000"],
        "expected_surface": ["83e0", "801f"],
    },
}
COMPOSITION_CASES = {
    "black_transparency": {"surface": ["8000", "0000"], "nbg0": "4210",
                           "expected_rgb555": ["0000", "4210"]},
    "second_end_code": {"surface": ["801f", "0000", "0000", "0000", "0000"],
                        "nbg0": "4210", "expected_rgb555": ["001f", "4210", "4210", "4210", "4210"]},
}
LIFECYCLE_CASES = {
    "ptmr_idle": {"input": {"ptmr": "0000", "ticks": 1},
                  "expected": {"device_units": 0, "cef": 0, "bef": 0, "frame_delta": 0}},
    "incomplete_list": {"input": {"ptmr": "0001", "list": "normal_sprite_without_END", "ticks": 1},
                        "expected": {"cef": 0, "frame_delta": 0, "display_bytes": "unchanged"}},
    "END_only": {"input": {"command": "8000", "prior_cef": 0, "prior_bef": 0},
                 "expected": {"cef": 1, "bef": 0, "erase_started": False, "swapped": False, "frame_delta": 0}},
    "manual_erase_front": {"input": {"draw_complete": True, "fbcr": "0002", "ewdr": "0000",
                                        "ewlr": "0000", "ewrr": "80ff", "drain": True},
                           "expected": {"front_fill": "0000", "swapped": False, "published_bytes": "unchanged", "frame_delta": 0}},
    "manual_change": {"input": {"erase_complete": True, "fbcr": "0003", "drain": True},
                      "expected": {"front": "completed_draw_buffer", "back": "erased_previous_front", "swaps": 1}},
    "cef_to_bef": {"input": {"prior_cef": 1, "prior_bef": 0, "ptmr": "0001"},
                   "expected": {"cef": 0, "bef": 1}},
    "work_partitions": {"input": {"partitions": [[0], [1], [4096], [3, 1, 17, 2, 31]]},
                        "expected": {"zero_units": 0, "tiny_units_at_most": 1, "max_units_at_most": 4096,
                                     "completed_surfaces_and_counters": "equal_for_equal_completed_work"}},
}
SCHEDULED_CASES = {
    "live_memory": (12, {"input": "CPU source-word write before same-timestamp device read",
                          "expected": "device samples new word from live VRAM"}),
    "sleep_drain": (12, {"input": "CPU SLEEP with active draw/erase job",
                          "expected": "device units advance; CPU attempts stop; WAITING only when quiescent"}),
    "reset_reload": (12, {"input": "reset or load during pending draw/erase",
                           "expected": "jobs, cursors and counters canceled; surfaces transparent; output unavailable"}),
    "retention": (13, {"input": ["incomplete draw", "guest fault", "limit exhaustion", "incomplete composition"],
                        "expected": {"published_bytes": "unchanged", "frame_identity": "unchanged"}}),
    "reset_reload_publication": (13, {"input": "reset or load during pending composition",
                                       "expected": "staged frame canceled; stale output unavailable"}),
    "limits": (12, {"input": {"command_records_per_list": 256, "command_words_per_list": 4096,
                               "source_pixels_per_sprite": 65536, "source_reads_per_list": 131072,
                               "drawing_writes_per_list": 131072, "erase_pixels_per_transaction": 131072,
                               "units_per_transaction": 468992},
                     "expected": "each category and total independently exhausted with bounded fault and no publication"}),
    "composition_limit": (13, {"input": {"composition_pixels_per_transaction": 71680,
                                          "units_per_transaction": 468992},
                                "expected": "composition category and cumulative transaction exhaustion retain frame"}),
}


class Rejected(ValueError):
    pass


def require(condition: bool, code: str) -> None:
    if not condition:
        raise Rejected(code)


def load_vectors(path: Path) -> dict:
    def pairs(items):
        result = {}
        for key, value in items:
            require(key not in result, "vectors_duplicate_json_key")
            result[key] = value
        return result

    try:
        # Bounded local JSON; reject oversized, invalid encoding and malformed structure.
        with path.open("rb") as stream:
            raw = stream.read(65537)
        require(len(raw) <= 65536, "vectors_size_limit")
        record = json.loads(raw.decode("utf-8"), object_pairs_hook=pairs)
    except FileNotFoundError as error:
        raise Rejected("vectors_missing") from error
    except (OSError, UnicodeError, json.JSONDecodeError, RecursionError) as error:
        raise Rejected("vectors_malformed") from error
    require(isinstance(record, dict), "vectors_malformed")
    return record


def check_group(record: dict, key: str, cases: dict, phase: int) -> None:
    group = record.get(key)
    require(isinstance(group, list) and len(group) == len(cases), "vectors_structure:" + key)
    require(all(isinstance(case, dict) for case in group), "vectors_structure:" + key)
    ids = [case.get("id") for case in group]
    require(all(isinstance(identifier, str) for identifier in ids), "vectors_structure:" + key)
    require(set(ids) == set(cases), "vectors_structure:" + key)
    for case in group:
        require(case.get("activation_phase") == phase and case.get("status") == f"pending_phase_{phase}",
                "vectors_activation:" + case["id"])
        require(case.get("literal_case") == cases[case["id"]], "vectors_literal:" + case["id"])
        require(isinstance(case.get("derivation"), str) and len(case["derivation"]) >= 20,
                "vectors_derivation:" + case["id"])


def validate_vectors(record: dict) -> None:
    require(record.get("schema_version") == 1, "vectors_schema")
    require(record.get("expectation_origin") == "independent_literals_and_approved_model_policy",
            "vectors_origin")
    require(record.get("execution_status") == {"baseline": "active_phase_11", "drawing": "pending_phase_12",
                                               "composition": "pending_phase_13"}, "vectors_activation")
    require(record.get("formats") == {"surface": "VDP1 RGB bit 15 retained; 0000 transparent; 8000 opaque black",
                                     "output": "RGB555 bit 15 cleared after priority/composition"}, "vectors_formats")
    check_group(record, "surface_cases", SURFACE_CASES, 12)
    check_group(record, "lifecycle_cases", LIFECYCLE_CASES, 12)
    check_group(record, "composition_cases", COMPOSITION_CASES, 13)
    for phase in (12, 13):
        check_group(record, f"scheduled_phase_{phase}",
                    {key: case for key, (p, case) in SCHEDULED_CASES.items() if p == phase}, phase)
    require(record.get("diagnostic_owned_sequence") == {
        "source": "tests/fixtures/vdp1-diagnostic/program.s", "symbols": ["diagnostic_commands", "diagnostic_patterns", "diagnostic_patterns_second"],
        "original_game": "unchanged_separate_fixture", "execution": "pending_phase_12"}, "vectors_ownership")


def run_contract(runner: str, fixture: str, wrong: bool = False) -> dict:
    command = [runner, "--fixture", fixture] + (["--wrong-marker"] if wrong else [])
    process = collect(command, deadline=5)
    require(process["reaped"] and not process["timed_out"] and process["error"] is None,
            "child_process_failure")
    require(not process["stdout_truncated"] and not process["stderr_truncated"], "child_output_limit")
    return process


def validate_baseline(process: dict) -> None:
    require(process["return_code"] == 0, "baseline_exit")
    require(process["stdout"].splitlines() == [b"TAP version 13", b"1..2",
        b"ok 1 - diagnostic baseline independent marker", b"ok 2 - copied admission and bounded refusal preservation",
        b"VDP1 diagnostic baseline passed", b"drawing_assertions=pending_phase_12",
        b"composition_assertions=pending_phase_13"] and not process["stderr"], "baseline_output")


def expect_rejected(action, predicate: str) -> None:
    try:
        action()
    except Rejected as error:
        require(str(error) == predicate, "wrong_control_predicate:" + str(error))
    else:
        raise Rejected("mutation_accepted:" + predicate)


def mutation_controls(record: dict, correct: dict) -> None:
    with tempfile.TemporaryDirectory(prefix="vdp1-vector-controls-") as directory:
        path = Path(directory) / "expected-vectors.json"
        expect_rejected(lambda: load_vectors(path), "vectors_missing")
        path.write_bytes(b"{not JSON}")
        expect_rejected(lambda: load_vectors(path), "vectors_malformed")
        raw = json.dumps(record)
        for field, wrong, correct_value in (("schema_version", 0, 1),
                                            ("expected_surface", [], ["8000", "0000"])):
            token = json.dumps(field) + ": " + json.dumps(correct_value)
            for value in (wrong, correct_value):
                duplicate = raw.replace(token, json.dumps(field) + ": " + json.dumps(value) + ", " + token, 1)
                require(duplicate != raw and json.loads(duplicate) == record, "invalid_duplicate_control")
                path.write_text(duplicate, encoding="utf-8")
                expect_rejected(lambda: load_vectors(path), "vectors_duplicate_json_key")
    malformed = {**record, "surface_cases": None}
    expect_rejected(lambda: validate_vectors(malformed), "vectors_structure:surface_cases")
    malformed_id = copy.deepcopy(record)
    malformed_id["surface_cases"][0]["id"] = []
    expect_rejected(lambda: validate_vectors(malformed_id), "vectors_structure:surface_cases")
    changed = copy.deepcopy(record)
    changed["surface_cases"][0]["literal_case"]["expected_surface"][0] = "0000"
    expect_rejected(lambda: validate_vectors(changed), "vectors_literal:black_transparency")
    active = copy.deepcopy(record)
    active["composition_cases"][0]["status"] = "active_phase_11"
    expect_rejected(lambda: validate_vectors(active), "vectors_activation:black_transparency")
    missing = {**correct, "stdout": correct["stdout"].replace(b"VDP1 diagnostic baseline passed\n", b"")}
    expect_rejected(lambda: validate_baseline(missing), "baseline_output")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner")
    parser.add_argument("--fixture")
    parser.add_argument("--vectors", type=Path, required=True)
    parser.add_argument("--vectors-only", action="store_true")
    args = parser.parse_args()
    try:
        record = load_vectors(args.vectors)
        if args.vectors_only:
            # TAP assertion for test-first retained literals, without running a guest.
            try:
                validate_vectors(record)
                ok = True
            except Rejected:
                ok = False
            print("TAP version 13\n1..1")
            print(("ok" if ok else "not ok") + " 1 - retained independent surface literals")
            return 0 if ok else 1
        require(bool(args.runner and args.fixture), "runner_and_fixture_required")
        validate_vectors(record)
        correct = run_contract(args.runner, args.fixture)
        validate_baseline(correct)
        negative = run_contract(args.runner, args.fixture, True)
        require(negative["return_code"] == 42 and negative["stderr"] == b"literal_marker_mismatch\n" and
                negative["stdout"].splitlines() == [b"TAP version 13", b"1..2",
                    b"not ok 1 - diagnostic baseline independent marker"], "wrong_marker_classification")
        mutation_controls(record, correct)
        print("VDP1 diagnostic contract passed; baseline and rejection controls verified.")
        print("Retained vector validation only: drawing=pending_phase_12 composition=pending_phase_13")
        return 0
    except Rejected as error:
        print("VDP1 diagnostic runner: " + str(error), file=sys.stderr)
        for name in ("correct", "negative"):
            process = locals().get(name)
            if process:
                print(name + " stdout: " + excerpt(process["stdout"]), file=sys.stderr)
                print(name + " stderr: " + excerpt(process["stderr"]), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
