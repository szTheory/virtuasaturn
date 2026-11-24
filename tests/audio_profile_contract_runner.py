#!/usr/bin/env python3
"""Audio profile contract: public C contract, oracle cadence, provenance and rejection controls.

The profile-5 C contract binary prints one `partition=<name> ticks=<N> frames=<M>` line per
pinned advance partition. This runner requires every M to equal the core-independent
oracle's frames_for_ticks(N, cadence) and the committed stream case; core output never
supplies an expectation. It also proves the oracle imports only its stdlib allow-list,
regenerates the committed vectors and the program.s table block exactly, and binds the
manifest scenario and the builder's admission evidence to the oracle. Every negative
control must fail with its exact predicate.
"""
from __future__ import annotations

import argparse
import ast
import copy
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

ORACLE_IMPORTS = frozenset({"argparse", "hashlib", "json", "pathlib", "sys"})
ORACLE_CALLS = frozenset({"__import__", "exec", "eval", "compile"})
ORACLE_REFERENCES = ("libvirtuasaturn", "virtuasaturn-headless", "build/")
ORACLE_INTERFACE = ("frames_for_ticks", "first_sounding_frame", "keyon_ordinal", "build_vectors",
                    "vectors_text", "program_block", "table_sha256", "waveform_record")
SOURCE_LIMIT = 64 * 1024
VECTORS_LIMIT = 65536  # load_json_record's bound
ADMISSION_LIMIT = 512 * 1024
RECORD_LIMIT = 64 * 1024
CONTRACT_DEADLINE = 10

# Independently pinned literals, not read from the oracle or the core.
CADENCE = {"ticks_per_frame": 512, "label": "synthetic policy", "constant": "VS_AUDIO_TICKS_PER_FRAME"}
EXECUTION_STATUS = {"stream": "active_phase_15", "slots": "pending_phase_16"}
ORIGIN = "independent_reference_generator_and_recorded_model_policy"
STREAM_OWNER = "audio_profile_contract:check_partitions"
TAP_NAMES = ("tracer_stream", "profile5_identity", "preserved_profiles", "drain_refusals", "partitions",
             "stop_paths", "preflight", "lifecycle", "profile4_inheritance")
PASS_LINE = b"audio_profile_contract: PASS"
EXPECTED_TAP = ([b"1..%d" % len(TAP_NAMES)] +
                [b"ok %d - %s" % (number, name.encode()) for number, name in enumerate(TAP_NAMES, 1)] +
                [PASS_LINE])
PARTITION_PREFIX = b"partition="
PARTITION_ROW = 1 + TAP_NAMES.index("partitions")  # partition lines sit just before "ok 5 - partitions"
PARTITION_LINE = re.compile(rb"partition=([a-z0-9_]+) ticks=([0-9]{1,9}) frames=([0-9]{1,9})")
MISMATCH_TOKEN = b"frames_mismatch partition="
MISMATCH_LINE = re.compile(
    rb"audio_profile_contract: frames_mismatch partition=([a-z0-9_]+) expected=([0-9]{1,9}) actual=([0-9]{1,9})\n")
CONTROL_FLAGS = ("--wrong-cadence", "--wrong-total")
BEGIN_LINE = "/* BEGIN GENERATED audio tables: tests/fixtures/audio-diagnostic/oracle.py; do not edit */"
END_LINE = "/* END GENERATED audio tables */"
# The builder's audio admission controls (scripts/sh2_audio_admission.py run_audio_self_tests).
AUDIO_ADMISSION_CONTROLS = frozenset("reject_audio_" + name for name in (
    "source_digest_mismatch", "linker_digest_mismatch", "manifest_identity", "tool_provenance_mismatch",
    "recipe_mismatch", "memory_contract_mismatch", "memory_contract_mismatch:image_identity",
    "keyon_ordinal_mismatch", "keyon_ordinal_mismatch:scenario_copy", "keyon_ordinal_mismatch:listing",
    "waveform_record_mismatch", "oracle_record_mismatch", "table_digest_mismatch",
    "product_identity_mismatch", "write_sequence_mismatch", "named_symbol_mismatch", "instruction_mismatch",
    "instruction_mismatch:listing_binary", "copy_loop_mismatch", "terminal_mismatch",
    "terminal_mismatch:keyon_store"))
PASS_MESSAGE = ("audio profile contract passed; public C contract, oracle cadence cross-check, provenance "
                "and rejection controls verified.")
STATIC_MESSAGE = ("audio profile contract static checks passed; vectors, oracle, provenance and record "
                  "controls verified (C contract not run).")


def read_bounded(path: Path, limit: int, kind: str) -> bytes:
    try:
        with path.open("rb") as stream:
            data = stream.read(limit + 1)
    except FileNotFoundError as error:
        raise Rejected(kind + "_missing") from error
    except OSError as error:
        raise Rejected(kind + "_unreadable") from error
    require(len(data) <= limit, kind + "_size_limit")
    return data


def read_text(path: Path, limit: int, kind: str) -> str:
    try:
        return read_bounded(path, limit, kind).decode("utf-8")
    except UnicodeError as error:
        raise Rejected(kind + "_malformed") from error


def load_admission(path: Path) -> dict:
    # RED stub: accepts any JSON.
    return json.loads(read_bounded(path, ADMISSION_LIMIT, "admission"))


def validate_vectors_schema(vectors: dict) -> None:
    pass  # RED stub


def check_oracle_source(path: Path) -> ast.Module:
    # RED stub: parses without the independence scan.
    return ast.parse(read_bounded(path, SOURCE_LIMIT, "oracle"))


def load_oracle(path: Path) -> types.ModuleType:
    """Execute exactly the checked syntax tree as a module named by its path."""
    tree = check_oracle_source(path)
    spec = importlib.util.spec_from_file_location("audio_diagnostic_oracle", path)
    require(spec is not None, "oracle_load")
    module = importlib.util.module_from_spec(spec)
    try:
        exec(compile(tree, str(path), "exec"), module.__dict__)
    except Exception as error:
        raise Rejected("oracle_load") from error
    for name in ORACLE_INTERFACE:
        require(callable(getattr(module, name, None)), "oracle_interface:" + name)
    require(isinstance(getattr(module, "SCENARIO", None), dict), "oracle_interface:SCENARIO")
    return module


def check_vectors(oracle, committed: dict, cadence: int) -> None:
    pass  # RED stub


def check_program(oracle, text: str) -> None:
    pass  # RED stub


def check_manifest(oracle, manifest: dict, cadence: int) -> None:
    pass  # RED stub


def check_admission(admission: dict, manifest: dict, path: Path, program: bytes, oracle) -> None:
    pass  # RED stub


def static_checks(args) -> types.SimpleNamespace:
    vectors = load_json_record(args.vectors, "vectors")
    manifest = load_json_record(args.manifest, "manifest")
    admission = load_admission(args.admission)
    validate_vectors_schema(vectors)
    cadence = vectors["cadence"]["ticks_per_frame"]
    oracle = load_oracle(args.oracle)
    check_vectors(oracle, vectors, cadence)
    vectors_raw = read_bounded(args.vectors, VECTORS_LIMIT, "vectors")
    require(vectors_raw == oracle.vectors_text(cadence).encode("utf-8"), "vectors_mismatch:serialization")
    program_bytes = read_bounded(args.program, SOURCE_LIMIT, "program")
    program = read_text(args.program, SOURCE_LIMIT, "program")
    check_program(oracle, program)
    check_manifest(oracle, manifest, cadence)
    check_admission(admission, manifest, args.admission, program_bytes, oracle)
    record = read_text(args.record, RECORD_LIMIT, "record")  # structure checked in a later task
    return types.SimpleNamespace(args=args, vectors=vectors, vectors_raw=vectors_raw, manifest=manifest,
                                 admission=admission, cadence=cadence, oracle=oracle,
                                 program=program, program_bytes=program_bytes, record=record)


def oracle_controls(state, root: Path) -> None:
    source = read_bounded(state.args.oracle, SOURCE_LIMIT, "oracle")
    for name, text, predicate in (
            ("ctypes", b"import ctypes\n" + source, "oracle_forbidden_import:ctypes"),
            ("subprocess", b"import subprocess\n" + source, "oracle_forbidden_import:subprocess"),
            ("from_os", b"from os import system\n" + source, "oracle_forbidden_import:os"),
            ("relative", b"from . import core\n" + source, "oracle_forbidden_import:."),
            ("dunder_import", source + b"\n_probe = __import__('os')\n", "oracle_forbidden_call:__import__"),
            ("exec_call", source + b"\nexec('_probe = 1')\n", "oracle_forbidden_call:exec"),
            ("build_reference", source + b"\n_probe = 'build/audio-headless/libvirtuasaturn.a'\n",
             "oracle_forbidden_reference")):
        path = root / ("oracle_" + name + ".py")
        path.write_bytes(text)
        expect_rejected(lambda: check_oracle_source(path), predicate)
    expect_rejected(lambda: check_oracle_source(root / "absent.py"), "oracle_missing")


def json_controls(state, root: Path) -> None:
    token = b'"schema_version": 1'
    for kind, raw, record, limit, loader in (
            ("vectors", state.vectors_raw, state.vectors, VECTORS_LIMIT,
             lambda path: load_json_record(path, "vectors")),
            ("admission", read_bounded(state.args.admission, ADMISSION_LIMIT, "admission"), state.admission,
             ADMISSION_LIMIT, load_admission)):
        require(raw.count(token) == 1, "invalid_json_control:" + kind)
        duplicate = raw.replace(token, token + b", " + token, 1)
        padded = raw + b" " * (limit + 1 - len(raw))
        require(json.loads(duplicate) == record and json.loads(padded) == record and
                len(padded) == limit + 1, "invalid_json_control:" + kind)
        path = root / (kind + ".json")
        for data, predicate in ((duplicate, kind + "_duplicate_json_key"), (padded, kind + "_size_limit"),
                                (raw.replace(token, b'"schema_version": NaN', 1), kind + "_nonfinite_json_number"),
                                (raw.replace(token, b'"schema_version": 1e9999', 1),
                                 kind + "_nonfinite_json_number"),
                                (b"[]", kind + "_malformed"), (b"\xff", kind + "_malformed")):
            path.write_bytes(data)
            expect_rejected(lambda: loader(path), predicate)


def provenance_controls(state) -> None:
    oracle, cadence = state.oracle, state.cadence
    flipped = copy.deepcopy(state.vectors)
    frame = flipped["slot_cases"][0]["literal_case"]["frames"][5]
    require(frame[0] != 0, "invalid_vector_control")
    frame[0] = -frame[0]
    expect_rejected(lambda: check_vectors(oracle, flipped, cadence), "vectors_mismatch:diagnostic_keyon_mix")
    expect_rejected(lambda: check_vectors(oracle, state.vectors, 513), "vectors_mismatch:partition_regular_4096")
    for edit, predicate in (
            (lambda v: v["cadence"].update(label="hardware timing"), "vectors_cadence"),
            (lambda v: v["stream_cases"][0].update(status="pending_phase_16"),
             "vectors_activation:partition_regular_4096"),
            (lambda v: v["stream_cases"][0].update(assertion_owner="invented_success"),
             "vectors_owner:partition_regular_4096"),
            (lambda v: v["slot_cases"][0].update(status="active_phase_15"),
             "vectors_activation:diagnostic_keyon_mix")):
        changed = copy.deepcopy(state.vectors)
        edit(changed)
        expect_rejected(lambda: validate_vectors_schema(changed), predicate)
    changed_word = state.program.replace(".word 0xe000,", ".word 0xe001,", 1)
    require(changed_word != state.program, "invalid_program_control")
    expect_rejected(lambda: check_program(oracle, changed_word), "program_table_mismatch")
    expect_rejected(lambda: check_program(oracle, state.program.replace(END_LINE, "", 1)), "program_markers")
    for edit in (lambda m: m["audio_scenario"]["writes"][17].update(value="0x0000"),
                 lambda m: m["waveform"].update(table_sha256="0" * 64),
                 lambda m: m["oracle"].update(cadence=513)):
        changed = copy.deepcopy(state.manifest)
        edit(changed)
        expect_rejected(lambda: check_manifest(oracle, changed, cadence), "scenario_mismatch")
    for edit in (lambda a: a["primary"].update(binary_sha256="0" * 64),
                 lambda a: a["repeat"].update(binary_sha256="0" * 64),
                 lambda a: a.update(status="rejected"),
                 lambda a: a.update(negative_admission_tests=[
                     name for name in a["negative_admission_tests"]
                     if name != "reject_audio_write_sequence_mismatch"])):
        changed = copy.deepcopy(state.admission)
        edit(changed)
        expect_rejected(lambda: check_admission(changed, state.manifest, state.args.admission,
                                                state.program_bytes, oracle), "admission_identity_mismatch")
    expect_rejected(lambda: check_admission(state.admission, state.manifest, state.args.admission,
                                            state.program_bytes + b"\n", oracle), "admission_identity_mismatch")


def static_controls(state) -> None:
    with tempfile.TemporaryDirectory(prefix="audio-contract-controls-") as directory:
        root = Path(directory)
        oracle_controls(state, root)
        json_controls(state, root)
    provenance_controls(state)


def validate_contract(process: dict, state) -> None:
    validate_process(process)  # RED stub: no output or cadence checks


def validate_negative(process: dict, flag: str, state) -> None:
    validate_process(process)  # RED stub: accepts a passing control


def contract_controls(processes: dict, state) -> None:
    contract = processes["contract"]
    lines = contract["stdout"].splitlines(keepends=True)
    checked = []
    for index, line in enumerate(lines):
        match = PARTITION_LINE.fullmatch(line.rstrip(b"\n"))
        if match is None:
            continue
        changed = list(lines)
        changed[index] = b"partition=%s ticks=%s frames=%d\n" % (match.group(1), match.group(2),
                                                                 int(match.group(3)) + 1)
        name = match.group(1).decode("ascii")
        expect_rejected(lambda: validate_contract({**contract, "stdout": b"".join(changed)}, state),
                        "cadence_cross_check:" + name)
        checked.append(name)
    require(len(checked) == len(state.vectors["stream_cases"]), "invalid_contract_control")
    missing_pass = contract["stdout"].replace(PASS_LINE + b"\n", b"")
    failed_tap = contract["stdout"].replace(b"\nok 9 - ", b"\nnot ok 9 - ")
    require(missing_pass != contract["stdout"] and failed_tap != contract["stdout"], "invalid_contract_control")
    for changed in ({**contract, "stdout": missing_pass}, {**contract, "stdout": failed_tap},
                    {**contract, "return_code": 1}, {**contract, "stderr": b"unexpected\n"}):
        expect_rejected(lambda: validate_contract(changed, state), "contract_output")
    for flag in CONTROL_FLAGS:
        accepted = {**processes[flag], "return_code": 0, "stdout": contract["stdout"], "stderr": b""}
        expect_rejected(lambda: validate_negative(accepted, flag, state), "negative_control_accepted:" + flag)


def parse_args(argv=None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--runner", help="audio_profile_contract_tests executable")
    parser.add_argument("--vectors", type=Path, required=True)
    parser.add_argument("--manifest", type=Path, required=True)
    parser.add_argument("--admission", type=Path, required=True, help="audio-diagnostic build-evidence.json")
    parser.add_argument("--oracle", type=Path, required=True)
    parser.add_argument("--program", type=Path, required=True)
    parser.add_argument("--record", type=Path, required=True, help="docs/audio-profile.md")
    parser.add_argument("--vectors-only", action="store_true", help="static checks only; no child process")
    return parser.parse_args(argv)


def main(argv=None) -> int:
    args = parse_args(argv)
    processes = {}
    try:
        state = static_checks(args)
        static_controls(state)
        if args.vectors_only:
            print(STATIC_MESSAGE)
            return 0
        require(bool(args.runner), "runner_required")
        processes["contract"] = collect([args.runner], deadline=CONTRACT_DEADLINE)
        validate_contract(processes["contract"], state)
        for flag in CONTROL_FLAGS:
            processes[flag] = collect([args.runner, flag], deadline=CONTRACT_DEADLINE)
            validate_negative(processes[flag], flag, state)
        contract_controls(processes, state)
        print(PASS_MESSAGE)
        return 0
    except Rejected as error:
        code = str(error)
    except Exception as error:  # an oracle precondition or a harness defect, never a pass
        code = ("oracle_error:" + str(error) if type(error).__name__ == "OracleError"
                else "harness_exception:" + type(error).__name__)
    print("audio profile contract failed: " + code, file=sys.stderr)
    for name, process in processes.items():
        print(name + " stdout: " + excerpt(process["stdout"]), file=sys.stderr)
        print(name + " stderr: " + excerpt(process["stderr"]), file=sys.stderr)
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
