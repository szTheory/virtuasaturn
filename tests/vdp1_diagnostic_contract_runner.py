#!/usr/bin/env python3
"""Validate real baseline/drawing observations and bounded failure controls."""
from __future__ import annotations

import argparse
import copy
import json
import math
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
        "source_addresses": ["05c00240", "05c00220"], "position": [3, 3],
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
                     "expected": "reachable command/read exhaustion and full erase; words=16*records when complete; writes<=reads; erase<=131072; total=sum categories<=468992; composition cap independently covered by Phase 13 assertions"}),
    "composition_limit": (13, {"input": {"composition_pixels_per_transaction": 71680,
                                          "units_per_transaction": 468992},
                                "expected": "composition category and cumulative transaction exhaustion retain frame"}),
}

OWNERS = {
    "black_transparency": "diagnostic:surface_literals",
    "second_end_code": "diagnostic:guest_reports",
    "second_source_overlap": "diagnostic:second_source_overlap",
    "ptmr_idle": "diagnostic:idle_incomplete_END",
    "incomplete_list": "diagnostic:idle_incomplete_END",
    "END_only": "diagnostic:idle_incomplete_END",
    "manual_erase_front": "diagnostic:erase_change",
    "manual_change": "diagnostic:erase_change",
    "cef_to_bef": "diagnostic:start_latches",
    "work_partitions": "diagnostic:work_partitions",
    "live_memory": "engine:live command and source sampling",
    "sleep_drain": "engine:explicit transition refusal and CEF BEF",
    "reset_reload": "engine:reset reload and CPU fault cancellation",
    "limits": "engine:reachable category limits and full extent",
    "retention": "engine:retention",
    "reset_reload_publication": "engine:reset_reload_publication",
    "composition_limit": "overflow:composition_limits",
}
ENGINE_NAMES = ["profile 4 literal guest marker", "exact graphics discovery",
    "bounded calls and atomic outputs", "canonical VDP2 and SMPC guest paths",
    "guest drawing erase and ownership tracer", "literal row ends overlap and partitions",
    "live command and source sampling", "reset reload and CPU fault cancellation",
    "guest and public bus edges", "latched malformed commands and truthful sticky faults",
    "explicit transition refusal and CEF BEF", "reachable category limits and full extent",
    "isolated canonical instances and initialization"]


class Rejected(ValueError):
    pass


def require(condition: bool, code: str) -> None:
    if not condition:
        raise Rejected(code)


def load_json_record(path: Path, kind: str = "vectors") -> dict:
    def pairs(items):
        result = {}
        for key, value in items:
            require(key not in result, kind + "_duplicate_json_key")
            result[key] = value
        return result

    def nonfinite(_value):
        raise Rejected(kind + "_nonfinite_json_number")

    def finite_float(value):
        number = float(value)
        require(math.isfinite(number), kind + "_nonfinite_json_number")
        return number

    try:
        # Bounded local JSON; reject oversized, invalid encoding and malformed structure.
        with path.open("rb") as stream:
            raw = stream.read(65537)
        require(len(raw) <= 65536, kind + "_size_limit")
        record = json.loads(raw.decode("utf-8"), object_pairs_hook=pairs,
                            parse_constant=nonfinite, parse_float=finite_float)
    except FileNotFoundError as error:
        raise Rejected(kind + "_missing") from error
    except Rejected:
        raise
    except (OSError, UnicodeError, ValueError, RecursionError) as error:
        raise Rejected(kind + "_malformed") from error
    require(isinstance(record, dict), kind + "_malformed")
    return record


def check_group(record: dict, key: str, cases: dict, phase: int) -> None:
    group = record.get(key)
    require(isinstance(group, list) and len(group) == len(cases), "vectors_structure:" + key)
    require(all(isinstance(case, dict) for case in group), "vectors_structure:" + key)
    ids = [case.get("id") for case in group]
    require(all(isinstance(identifier, str) for identifier in ids), "vectors_structure:" + key)
    require(set(ids) == set(cases), "vectors_structure:" + key)
    for case in group:
        require(case.get("activation_phase") == phase and case.get("status") ==
                f"active_phase_{phase}",
                "vectors_activation:" + case["id"])
        owner = "diagnostic:composed_literals" if key == "composition_cases" else OWNERS[case["id"]]
        require(case.get("assertion_owner") == owner, "vectors_owner:" + case["id"])
        require(case.get("literal_case") == cases[case["id"]], "vectors_literal:" + case["id"])
        require(isinstance(case.get("derivation"), str) and len(case["derivation"]) >= 20,
                "vectors_derivation:" + case["id"])


def validate_vectors(record: dict) -> None:
    require(record.get("schema_version") == 1, "vectors_schema")
    require(record.get("expectation_origin") == "independent_literals_and_approved_model_policy",
            "vectors_origin")
    require(record.get("execution_status") == {"baseline": "active_phase_11", "drawing": "active_phase_12",
                                               "composition": "active_phase_13"}, "vectors_activation")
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
        "original_game": "unchanged_separate_fixture", "execution": "active_phase_12"}, "vectors_ownership")


def validate_process(process: dict) -> None:
    require(process["reaped"] or process["error"] == "collector_or_launch", "child_reap_failure")
    require(not process["timed_out"], "child_timeout")
    require(not process["stdout_truncated"] and not process["stderr_truncated"], "child_output_limit")
    require(process["error"] is None, "harness_failure")


def run_contract(runner: str, fixture: str, *flags: str) -> dict:
    process = collect([runner, "--fixture", fixture, *flags], deadline=5)
    validate_process(process)
    return process


def validate_exit(process: dict, code: str) -> None:
    require(isinstance(process["return_code"], int), "child_exit_record")
    require(process["return_code"] >= 0, "child_crash")
    require(process["return_code"] == 0, code)


def overlap_observation(record: dict) -> bytes:
    case = next(case["literal_case"] for case in record["surface_cases"]
                if case["id"] == "second_source_overlap")
    # Compare observed guest inputs/output with recorded provenance. The C
    # consumer keeps its pixel oracle independent of this metadata.
    return ("overlap_observation sources=" + ",".join(case["source_addresses"]) +
            " position=" + ",".join(map(str, case["position"])) +
            " first=" + ",".join(case["first_sprite"]) +
            " second=" + ",".join(case["second_sprite"]) +
            " surface=" + ",".join(case["expected_surface"])).encode()


def drawing_measurement(manifest: dict) -> bytes:
    execution = manifest.get("execution_contract")
    require(isinstance(execution, dict), "manifest_drawing_measurements")
    cpu = execution.get("drawing_observed_dispatches")
    units = execution.get("drawing_observed_device_units")
    require(type(cpu) is int and 0 < cpu <= 210000 and
            type(units) is int and 0 < units <= 468992 and
            isinstance(execution.get("drawing_behavior"), str) and
            len(execution["drawing_behavior"]) >= 20, "manifest_drawing_measurements")
    # Counts are compared with real public observations in every partition.
    # Approved counts/behavior are independently admitted by the fixture builder.
    ticks = execution.get("drawing_observed_ticks")
    require(type(ticks) is int and cpu <= ticks <= 320000, "manifest_drawing_measurements")
    return f"drawing_observation cpu={cpu} ticks={ticks} units={units}".encode()


def validate_drawing(process: dict, record: dict, manifest: dict) -> set[str]:
    validate_exit(process, "drawing_exit")
    require(process["stdout"].splitlines() ==
        [overlap_observation(record), drawing_measurement(manifest)]*4 + [
        b"assertion=idle_incomplete_END", b"assertion=start_latches", b"VDP1 diagnostic drawing passed",
        b"assertion=surface_literals", b"assertion=second_source_overlap", b"assertion=guest_reports", b"assertion=erase_change",
        b"assertion=work_partitions", b"assertion=composed_literals", b"drawing_assertions=active_phase_12",
        b"composition_assertions=active_phase_13"] and not process["stderr"], "drawing_output")
    return {"diagnostic:" + line.decode().split("=", 1)[1]
            for line in process["stdout"].splitlines() if line.startswith(b"assertion=")}


def validate_engine(process: dict) -> set[str]:
    validate_process(process)
    validate_exit(process, "engine_exit")
    assertions = ["composition_cases", "retention", "reset_reload_publication"]
    expected = ["assertion=" + name for name in assertions] + ["TAP version 13", "1..13"] + [
        f"ok {i} - {name}" for i, name in enumerate(ENGINE_NAMES, 1)] + ["graphics_profile_contract: PASS"]
    require(process["stdout"].splitlines() == [line.encode() for line in expected] and
            not process["stderr"], "engine_output")
    return {"engine:" + name for name in ENGINE_NAMES + assertions}


def validate_overflow(process: dict) -> set[str]:
    validate_process(process)
    validate_exit(process, "overflow_exit")
    require(process["stdout"].splitlines() == [b"TAP version 13", b"1..3",
        b"ok 1 - full budget overflow atomicity and exact integer limits",
        b"ok 2 - sleeping CPU drains real input and SMPC work",
        b"ok 3 - composition category transaction and identity limits preserve publication",
        b"graphics_work_overflow: PASS"] and not process["stderr"], "overflow_output")
    return {"overflow:composition_limits"}


def validate_active(record: dict, observed: set[str]) -> None:
    for key in ("surface_cases", "lifecycle_cases", "scheduled_phase_12", "composition_cases", "scheduled_phase_13"):
        for case in record[key]:
            require(case["assertion_owner"] in observed, "active_unobserved:" + case["id"])


def validate_baseline(process: dict) -> None:
    validate_exit(process, "baseline_exit")
    require(process["stdout"].splitlines() == [b"TAP version 13", b"1..2",
        b"ok 1 - diagnostic baseline independent marker", b"ok 2 - copied admission and bounded refusal preservation",
        b"VDP1 diagnostic baseline passed", b"drawing_assertions=not_executed_baseline",
        b"composition_assertions=not_executed_baseline"] and not process["stderr"], "baseline_output")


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
        expect_rejected(lambda: load_json_record(path), "vectors_missing")
        path.write_bytes(b"{not JSON}")
        expect_rejected(lambda: load_json_record(path), "vectors_malformed")
        for data, code in ((b"\xff", "vectors_malformed"), (b" "*65537, "vectors_size_limit"),
                           (b"[]", "vectors_malformed")):
            path.write_bytes(data)
            expect_rejected(lambda: load_json_record(path), code)
        raw = json.dumps(record)
        for field, wrong, correct_value in (("schema_version", 0, 1),
                                            ("expected_surface", [], ["8000", "0000"])):
            token = json.dumps(field) + ": " + json.dumps(correct_value)
            for value in (wrong, correct_value):
                duplicate = raw.replace(token, json.dumps(field) + ": " + json.dumps(value) + ", " + token, 1)
                require(duplicate != raw and json.loads(duplicate) == record, "invalid_duplicate_control")
                path.write_text(duplicate, encoding="utf-8")
                expect_rejected(lambda: load_json_record(path), "vectors_duplicate_json_key")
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
    owner = copy.deepcopy(record)
    owner["surface_cases"][0]["assertion_owner"] = "invented_success"
    expect_rejected(lambda: validate_vectors(owner), "vectors_owner:black_transparency")
    expect_rejected(lambda: validate_active(record, set()), "active_unobserved:black_transparency")


def manifest_controls(manifest: dict, drawing: dict, record: dict) -> None:
    with tempfile.TemporaryDirectory(prefix="vdp1-manifest-controls-") as directory:
        path = Path(directory) / "manifest.json"
        expect_rejected(lambda: load_json_record(path, "manifest"), "manifest_missing")
        for data, code in ((b"{invalid}", "manifest_malformed"), (b"\xff", "manifest_malformed"),
                           (b"[]", "manifest_malformed"), (b" "*65537, "manifest_size_limit"),
                           (b'{"x":NaN}', "manifest_nonfinite_json_number"),
                           (b'{"x":1e9999}', "manifest_nonfinite_json_number")):
            path.write_bytes(data)
            expect_rejected(lambda: load_json_record(path, "manifest"), code)
        raw = json.dumps(manifest)
        field = "drawing_observed_dispatches"
        count = manifest["execution_contract"][field]
        token = json.dumps(field) + ": " + str(count)
        for value in (count, count+1):
            duplicate = raw.replace(token, json.dumps(field) + ": " + str(value) + ", " + token, 1)
            require(duplicate != raw and json.loads(duplicate) == manifest, "invalid_manifest_duplicate_control")
            path.write_text(duplicate, encoding="utf-8")
            expect_rejected(lambda: load_json_record(path, "manifest"), "manifest_duplicate_json_key")
    for field in ("drawing_observed_dispatches", "drawing_observed_device_units", "drawing_observed_ticks"):
        changed = copy.deepcopy(manifest)
        changed["execution_contract"][field] += 1
        expect_rejected(lambda: validate_drawing(drawing, record, changed), "drawing_output")
        expected = drawing_measurement(manifest)
        altered = drawing_measurement(changed)
        for partition in range(4):
            lines = drawing["stdout"].splitlines()
            index = 2*partition+1
            require(lines[index] == expected, "invalid_measurement_control")
            lines[index] = altered
            expect_rejected(lambda: validate_drawing({**drawing, "stdout": b"\n".join(lines)+b"\n"}, record, manifest),
                            "drawing_output")
        for value in (None, True, float(manifest["execution_contract"][field])):
            changed["execution_contract"][field] = value
            expect_rejected(lambda: validate_drawing(drawing, record, changed), "manifest_drawing_measurements")


def process_controls(drawing: dict, engine: dict, record: dict, manifest: dict) -> None:
    for output in (b"", b"success\n", drawing["stdout"]+b"composition_assertions=active_phase_13\n",
                   drawing["stdout"].replace(b"assertion=guest_reports\n", b"")):
        expect_rejected(lambda: validate_drawing({**drawing, "stdout": output}, record, manifest), "drawing_output")
    for field, value in (("source_addresses", ["05c00200", "05c00220"]), ("position", [3, 2])):
        changed = copy.deepcopy(record)
        changed["surface_cases"][2]["literal_case"][field] = value
        expect_rejected(lambda: validate_vectors(changed), "vectors_literal:second_source_overlap")
        # Also prove actual process observations disagree if duplicated literal
        # admission were bypassed or updated to match stale metadata.
        expect_rejected(lambda: validate_drawing(drawing, changed, manifest), "drawing_output")
    expect_rejected(lambda: validate_engine({**engine, "stdout": b"graphics_profile_contract: PASS\n"}), "engine_output")
    for code, expected in (("import time; time.sleep(2)", "child_timeout"),
                           ("import sys; sys.stdout.write('x'*70000)", "child_output_limit")):
        child = collect([sys.executable, "-c", code], deadline=0.25)
        require(child["reaped"], "control_not_reaped")
        expect_rejected(lambda: validate_process(child), expected)
    child = collect(["/nonexistent/vdp1-diagnostic-control"], deadline=0.25)
    expect_rejected(lambda: validate_process(child), "harness_failure")
    for code, expected in (("raise SystemExit(7)", "child_exit"),
                           ("import os,signal; os.kill(os.getpid(),signal.SIGTERM)", "child_crash")):
        child = collect([sys.executable, "-c", code], deadline=1)
        validate_process(child)
        require(child["return_code"] != 0, "control_exit_missing")
        classification = "child_crash" if child["return_code"] < 0 else "child_exit"
        require(classification == expected, "control_exit_classification")
        expect_rejected(lambda: validate_drawing(child, record, manifest),
                        "child_crash" if expected == "child_crash" else "drawing_exit")
    expect_rejected(lambda: validate_process({**drawing, "reaped": False}), "child_reap_failure")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner")
    parser.add_argument("--fixture")
    parser.add_argument("--engine-runner")
    parser.add_argument("--overflow-runner")
    parser.add_argument("--vectors", type=Path, required=True)
    parser.add_argument("--manifest", type=Path)
    parser.add_argument("--vectors-only", action="store_true")
    args = parser.parse_args()
    try:
        record = load_json_record(args.vectors)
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
        require(bool(args.runner and args.fixture and args.engine_runner and args.overflow_runner and args.manifest), "runner_and_fixture_required")
        manifest = load_json_record(args.manifest, "manifest")
        validate_vectors(record)
        correct = run_contract(args.runner, args.fixture)
        validate_baseline(correct)
        drawing = run_contract(args.runner, args.fixture, "--drawing")
        observed = validate_drawing(drawing, record, manifest)
        engine = collect([args.engine_runner], deadline=5)
        observed |= validate_engine(engine)
        overflow = collect([args.overflow_runner], deadline=5)
        observed |= validate_overflow(overflow)
        validate_active(record, observed)
        negative = run_contract(args.runner, args.fixture, "--wrong-marker")
        require(negative["return_code"] == 42 and negative["stderr"] == b"literal_marker_mismatch\n" and
                negative["stdout"].splitlines() == [b"TAP version 13", b"1..2",
                    b"not ok 1 - diagnostic baseline independent marker"], "wrong_marker_classification")
        pixel = run_contract(args.runner, args.fixture, "--drawing", "--wrong-pixel")
        require(pixel["return_code"] == 43 and pixel["stderr"] == b"literal_pixel_mismatch\n" and
                not pixel["stdout"], "wrong_pixel_classification")
        for flag in ("--wrong-overlap-source", "--wrong-overlap-position"):
            changed_guest = run_contract(args.runner, args.fixture, "--drawing", flag)
            require(changed_guest["return_code"] == 44 and not changed_guest["stdout"] and
                    changed_guest["stderr"] == b"overlap_provenance_mismatch\n",
                    "wrong_guest_overlap_classification:" + flag)
        bad_composition = run_contract(args.runner, args.fixture, "--drawing", "--wrong-composed")
        require(bad_composition["return_code"] == 45 and
                bad_composition["stderr"] == b"composed_pixel_mismatch\n", "wrong_composed_classification")
        incomplete = run_contract(args.runner, args.fixture, "--drawing", "--missing-completion")
        require(incomplete["return_code"] == 46 and
                incomplete["stderr"] == b"composition_completion_missing\n", "missing_completion_classification")
        expect_rejected(lambda: validate_drawing({**drawing,
            "stdout": drawing["stdout"].replace(b"assertion=composed_literals\n", b"")}, record, manifest),
            "drawing_output")
        expect_rejected(lambda: validate_active(record, observed - {"diagnostic:composed_literals"}),
                        "active_unobserved:black_transparency")
        expect_rejected(lambda: validate_active(record, observed - {"overflow:composition_limits"}),
                        "active_unobserved:composition_limit")
        expect_rejected(lambda: validate_overflow({**overflow, "stdout": b"graphics_work_overflow: PASS\n"}),
                        "overflow_output")
        mutation_controls(record, correct)
        manifest_controls(manifest, drawing, record)
        process_controls(drawing, engine, record, manifest)
        print("VDP1 diagnostic contract passed; actual baseline/drawing, public engine observations and rejection controls verified.")
        print("drawing=active_phase_12 composition=active_phase_13")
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
