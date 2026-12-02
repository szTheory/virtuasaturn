#!/usr/bin/env python3
"""Audio profile contract: public C contract, oracle cadence, provenance and rejection controls.

The profile-5 C contract binary prints one `partition=<name> ticks=<N> frames=<M>` line per
pinned advance partition. This runner requires every M to equal the core-independent
oracle's frames_for_ticks(N, cadence) and the committed stream case; core output never
supplies an expectation. Before running the oracle it lints the oracle's syntax tree:
stdlib allow-list imports and module attributes; no dynamic code, reflection or builtin
open(); Path.open only in mode 'rb'; argv parsing and file writes only inside main(), which
only the __main__ guard calls; no cwd path, path-navigation attribute or path step above the
oracle's own directory; no literal naming core sources or build outputs (check_oracle_source
lists each rule). The lint is static and not a sandbox: it follows no values, so a name or
path obtained at run time (assembled, or relative to the caller's working directory) could
evade it. The runner also checks that the oracle regenerates the committed vectors and the
program.s table block exactly, and binds the manifest scenario and the builder's admission
evidence to the oracle. From Phase 16 it also runs the admitted diagnostic image through the
public-API player under three advance schedules and requires every drained frame to equal the
oracle's diagnostic_keyon_mix vector; a copy with the KYONEX literal cleared must be rejected
by the same comparison. Every negative control must fail with its exact predicate.
"""
from __future__ import annotations

import argparse
import ast
import copy
import hashlib
import importlib.util
import json
import math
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
# The only module attributes the oracle names; pathlib.os, sys.modules and the like are refused.
ORACLE_MODULE_ATTRIBUTES = {"argparse": frozenset({"ArgumentParser"}), "hashlib": frozenset({"sha256"}),
                            "json": frozenset({"dumps", "loads"}), "pathlib": frozenset({"Path"}),
                            "sys": frozenset({"stdout", "stderr"})}
ORACLE_CALLS = frozenset({"__import__", "exec", "eval", "compile"})
# Builtins and module names that open files, reflect on namespaces or reach processes and loaders.
ORACLE_NAMES = frozenset({"open", "getattr", "setattr", "delattr", "globals", "locals", "vars", "breakpoint",
                          "input", "os", "subprocess", "ctypes", "importlib", "builtins", "io", "shutil",
                          "socket"})
ORACLE_DUNDER_NAMES = frozenset({"__file__", "__name__", "__doc__"})
ORACLE_DUNDER_ATTRIBUTES = frozenset({"__name__"})
# Frame introspection and path navigation or file APIs the oracle does not use. From 16-REVIEW WR-02 also
# segment navigation (parts), path construction (with_segments, relative_to, from_uri), filesystem probes
# and every write, link, permission, copy or move API of pathlib (Path.copy and Path.move are Python 3.14).
ORACLE_ATTRIBUTES = frozenset({"modules", "gi_frame", "cr_frame", "ag_frame", "f_back", "f_globals", "f_locals",
                               "f_builtins", "tb_frame", "parents", "anchor", "root", "drive", "with_name",
                               "cwd", "home", "absolute", "expanduser", "readlink", "read_text", "read_bytes",
                               "write_bytes", "iterdir", "glob", "rglob", "walk", "unlink", "rename", "mkdir",
                               "parts", "with_segments", "relative_to", "from_uri", "stat", "lstat", "exists",
                               "is_file", "is_dir", "is_symlink", "samefile", "touch", "rmdir", "symlink_to",
                               "hardlink_to", "link_to", "chmod", "lchmod", "copy", "copy_into", "move",
                               "move_into"})
# Allowed only inside the body of the one top-level main(), which only the __main__ guard may call: argv
# parsing returns the caller's argv (in the runner, its build-tree paths) and write_text writes a file.
ORACLE_MAIN_ONLY = frozenset({"parse_args", "parse_known_args", "parse_intermixed_args",
                              "parse_known_intermixed_args", "write_text"})
ORACLE_GUARD = "__name__ == '__main__'"  # ast.unparse form of the only test whose body may call main()
ORACLE_OPEN_MODE = "rb"  # Path.open is accepted only as .open('rb')
ORACLE_PARENT = "pathlib.Path(__file__).resolve().parent"  # the one upward step: the oracle's own directory
ORACLE_REFERENCES = ("libvirtuasaturn", "virtuasaturn-headless", "build/", "include/", "src/", "core.h",
                     "core.c", "scsp.c", "scsp.h", "sh2.c", "sh2.h", "sh2_decode", "headless.c",
                     "audio_slot_player")
ORACLE_SEGMENTS = frozenset({"build", "src", "include", ".."})
ORACLE_INTERFACE = ("frames_for_ticks", "first_sounding_frame", "keyon_ordinal", "build_vectors",
                    "vectors_text", "program_block", "table_sha256", "waveform_record")
SOURCE_LIMIT = 64 * 1024
VECTORS_LIMIT = 65536  # load_json_record's bound
ADMISSION_LIMIT = 512 * 1024
RECORD_LIMIT = 64 * 1024
CONTRACT_DEADLINE = 10

# Independently pinned literals, not read from the oracle or the core.
CADENCE = {"ticks_per_frame": 512, "label": "synthetic policy", "constant": "VS_AUDIO_TICKS_PER_FRAME"}
EXECUTION_STATUS = {"stream": "active_phase_15", "slots": "active_phase_16"}
ORIGIN = "independent_reference_generator_and_recorded_model_policy"
STREAM_OWNER = "audio_profile_contract:check_partitions"
SLOT_OWNER = "audio_profile_contract:diagnostic_vector"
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
# AUD-15 record (docs/audio-profile.md) structure.
RECORD_HEADING = "## Numeric-behavior record (AUD-15)"
RECORD_COLUMNS = ["Behavior", "Class", "Source", "Note", "Provenance"]
RECORD_CLASSES = frozenset({"source-backed", "source-backed-figure", "model-policy", "inference",
                            "unsupported-fault", "unknown"})
SOURCE_CLASSES = frozenset({"source-backed", "source-backed-figure"})
POLICY_CLASSES = frozenset({"model-policy", "inference"})  # classes an oracle-applied policy row may carry
CARRIED_LABEL = "carried from 2026-11-23 discuss notes (15-DISCUSS-*.md), not re-read in Phase 15"
RE_READ_LABEL = "re-read 2026-11-24 UTC in Phase 16 research"
SOURCE_LABELS = (CARRIED_LABEL, RE_READ_LABEL)  # the only labels a source-class row may carry
RE_READ_DATE = "2026-11-24 UTC"  # the Accessed cell a re-read Sources row must carry
PROJECT_LABEL = "project record"
REQUIRED_ROWS = ("cadence", "keyon_frame", "pitch_formula", "pitch_admitted", "interpolation_weights",
                 "tl_weights", "tl_bit4_half", "scsp_clock", "scsp_clock_512", "mix_saturation",
                 "loop_modes_unadmitted", "disdl_steps", "dipan_steps", "eg_stub", "loop_end", "pcm8_expansion",
                 "access_width", "meminit_gate", "sound_cpu_reset", "slot_bit_positions",
                 # Phase 16 rows (16-CONTEXT D-02..D-10).
                 "slot_register_rw", "kyonex_keyed_slot", "kyonex_ended_ignored", "kyonex_latch", "key_off_frame",
                 "gain_division", "tl_low_bits", "dipan_odd_steps", "reserved_bits", "slot_validation",
                 "common_map_unsupported", "sndon_fault", "pitch_examples",
                 "loop_wrap")  # 16-REVIEW WR-01: the modular overshoot rule (16-CONTEXT D-08)
PINNED_CLASSES = {"cadence": "model-policy", "keyon_frame": "model-policy", "tl_bit4_half": "model-policy",
                  "scsp_clock_512": "inference", "mix_saturation": "model-policy",
                  "kyonex_ended_ignored": "model-policy", "kyonex_latch": "model-policy",
                  "key_off_frame": "model-policy", "gain_division": "model-policy",
                  "tl_low_bits": "unsupported-fault", "dipan_odd_steps": "unsupported-fault",
                  "kyonex_keyed_slot": "source-backed-figure", "loop_wrap": "model-policy"}
# Literal AUD-04 fault table: Kind cells in row order, then AUDIO_UNSUPPORTED for every remaining row.
FAULT_HEADING = "## Fault table (AUD-04)"
FAULT_COLUMNS = ["Row", "Condition (checked in this order)", "Kind", "fault_address"]
FAULT_ORDER = ("DATA_ALIGNMENT", "DATA_RANGE", "AUDIO_ACCESS_WIDTH", "AUDIO_UNADMITTED", "AUDIO_UNINITIALIZED")
FAULT_REST = "AUDIO_UNSUPPORTED"
FAULT_MIN_ROWS = 9
MIN_ROWS = 35
MIN_UNKNOWNS = 8
OPEN_ITEM = ("AUD-15 scanned-figure clause: scan not obtainable; clause not met literally; surfaced to owner "
             "at verification")
KEYON_SAMPLES = (1, 512, 513, 1024, 1025)
KEYON_CONFIRMED = "confirmed by the Phase 16 diagnostic vector (audio_profile_contract); still model policy"
LOOP_END_OBSERVED = ("Phase 16 diagnostic vector observes slot 1 silent from frame f0+128 and slot 0 at index 0 "
                     "again at f0+128")
LOOP_END_WRAP = "overshoots LEA is defined by `loop_wrap`"  # loop_end defers overshoot to the policy row
# Diagnostic vector (tests/audio_slot_player.c): independently pinned literals.
SCHEDULES = ("regular", "irregular", "tiny")
DIAGNOSTIC_FRAMES = 262  # 2 idle frames, then the 260 sounding frames of diagnostic_keyon_mix
DIAGNOSTIC_END = b"end ticks=134144 frames=262 stop=budget_exhausted fault=none pc=none address=none"
KYONEX_LITERAL, KYONEX_CLEARED = b"\x18\x20", b"\x08\x20"  # keyon_store's MOV.W literal, KYONEX bit 12 cleared
PLAYER_FRAME = re.compile(rb"frame (0|[1-9][0-9]{0,3}) (0|-?[1-9][0-9]{0,4}) (0|-?[1-9][0-9]{0,4})")
PLAYER_END = re.compile(rb"end ticks=(0|[1-9][0-9]{0,9}) frames=(0|[1-9][0-9]{0,3}) stop=[a-z_]{1,32} "
                        rb"fault=[a-z_]{1,32} pc=(?:none|0x[0-9a-f]{8}) address=(?:none|0x[0-9a-f]{8})")
PASS_MESSAGE = ("audio profile contract passed; public C contract, oracle cadence cross-check, diagnostic "
                "vector, provenance and rejection controls verified.")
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
    """Builder evidence under the same strict JSON rules as load_json_record, with a 512 KiB bound."""
    def pairs(items):
        result = {}
        for key, value in items:
            require(key not in result, "admission_duplicate_json_key")
            result[key] = value
        return result

    def nonfinite(_value):
        raise Rejected("admission_nonfinite_json_number")

    def finite_float(value):
        number = float(value)
        require(math.isfinite(number), "admission_nonfinite_json_number")
        return number

    raw = read_bounded(path, ADMISSION_LIMIT, "admission")
    try:
        record = json.loads(raw.decode("utf-8"), object_pairs_hook=pairs, parse_constant=nonfinite,
                            parse_float=finite_float)
    except Rejected:
        raise
    except (UnicodeError, ValueError, RecursionError) as error:
        raise Rejected("admission_malformed") from error
    require(isinstance(record, dict), "admission_malformed")
    return record


def validate_vectors_schema(vectors: dict) -> None:
    require(vectors.get("schema_version") == 1, "vectors_schema")
    require(vectors.get("expectation_origin") == ORIGIN, "vectors_origin")
    authorship = vectors.get("authorship")
    require(isinstance(authorship, str) and "No core output supplies expectations" in authorship,
            "vectors_authorship")
    require(vectors.get("execution_status") == EXECUTION_STATUS, "vectors_activation")
    require(vectors.get("cadence") == CADENCE, "vectors_cadence")
    streams = vectors.get("stream_cases")
    require(isinstance(streams, list) and streams and all(
        isinstance(case, dict) and isinstance(case.get("id"), str) and case["id"].startswith("partition_")
        for case in streams), "vectors_structure:stream_cases")
    require(len({case["id"] for case in streams}) == len(streams), "vectors_structure:stream_cases")
    for case in streams:
        identifier = case["id"]
        require(case.get("activation_phase") == 15 and case.get("status") == "active_phase_15",
                "vectors_activation:" + identifier)
        require(case.get("assertion_owner") == STREAM_OWNER, "vectors_owner:" + identifier)
        literal = case.get("literal_case")
        require(isinstance(literal, dict) and literal.get("partition") == identifier[len("partition_"):] and
                type(literal.get("ticks")) is int and type(literal.get("frames")) is int and
                literal.get("samples") == "all_zero", "vectors_literal:" + identifier)
    slots = vectors.get("slot_cases")
    require(isinstance(slots, list) and slots and all(
        isinstance(case, dict) and isinstance(case.get("id"), str) for case in slots),
        "vectors_structure:slot_cases")
    for case in slots:
        require(case.get("activation_phase") == 16 and case.get("status") == "active_phase_16",
                "vectors_activation:" + case["id"])
        require(case.get("assertion_owner") == SLOT_OWNER, "vectors_owner:" + case["id"])


def dotted(node) -> str | None:
    """'a.b.c' for a Name/Attribute chain, else None."""
    if isinstance(node, ast.Name):
        return node.id
    base = dotted(node.value) if isinstance(node, ast.Attribute) else None
    return None if base is None else base + "." + node.attr


def oracle_reference(value) -> bool:
    text = value.decode("latin-1") if isinstance(value, bytes) else value
    return (any(word in text for word in ORACLE_REFERENCES) or
            not ORACLE_SEGMENTS.isdisjoint(re.split(r"[/\\]", text)))


def is_literal(node) -> bool:
    return isinstance(node, ast.Constant) and isinstance(node.value, (str, bytes))


def oracle_main_regions(tree: ast.Module) -> tuple:
    """(nodes in the body of the one top-level def main, nodes in the bodies of the __main__ guards).

    Defaults, decorators and annotations of main run at definition time, so they are not body nodes.
    """
    mains = [node for node in tree.body if isinstance(node, ast.FunctionDef) and node.name == "main"]
    require(len(mains) <= 1 and not any(
        isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef, ast.ClassDef)) and node.name == "main" and
        node not in mains for node in ast.walk(tree)), "oracle_forbidden_name:main")
    guards = [statement for node in tree.body if isinstance(node, ast.If) and ast.unparse(node.test) == ORACLE_GUARD
              for statement in node.body]
    body = mains[0].body if mains else []
    return ({item for statement in body for item in ast.walk(statement)},
            {item for statement in guards for item in ast.walk(statement)})


def check_oracle_source(path: Path) -> ast.Module:
    """Static lint of the oracle's syntax tree; it is not a sandbox.

    Refuses: imports outside ORACLE_IMPORTS, and aliased, dotted or unlisted from-imports; module
    attributes outside ORACLE_MODULE_ATTRIBUTES; a module name used other than as an attribute base;
    the ORACLE_CALLS and ORACLE_NAMES names (builtin open() included); dunder names and attributes
    outside the allow-lists, and any dunder name that is assigned or deleted; the ORACLE_ATTRIBUTES
    names; any .parent other than ORACLE_PARENT; the ORACLE_MAIN_ONLY names (argv parsing, write_text)
    outside the body of the one top-level main(), any other def or class named main, and the name main
    other than as a call inside an `if __name__ == '__main__':` body; .open other than as .open('rb');
    .replace other than as the str/bytes call with at least two positional arguments; pathlib.Path
    other than called with exactly one positional, non-starred argument and no keyword (so no cwd
    path), and a str or bytes literal inside that call; and literals naming core sources, build
    outputs or a parent step. It follows no values, so a name, path or callable obtained at run time
    (an assembled string, a relative path resolved against the caller's working directory, an alias
    of an allowed object) can still evade it, and the oracle runs in this process.
    """
    source = read_bounded(path, SOURCE_LIMIT, "oracle")
    try:
        tree = ast.parse(source.decode("utf-8"), filename=str(path))
    except (UnicodeError, SyntaxError, ValueError, RecursionError) as error:
        raise Rejected("oracle_malformed") from error
    parents = {child: node for node in ast.walk(tree) for child in ast.iter_child_nodes(node)}
    main_body, main_guard = oracle_main_regions(tree)
    for node in ast.walk(tree):
        if isinstance(node, ast.Import):
            for alias in node.names:
                top = alias.name.split(".")[0]
                require(top in ORACLE_IMPORTS, "oracle_forbidden_import:" + top)
                require(alias.name == top, "oracle_forbidden_import:" + alias.name)
                require(alias.asname is None, "oracle_import_alias:" + alias.name)
        elif isinstance(node, ast.ImportFrom):
            top = (node.module or "").split(".")[0] if node.level == 0 else "." * node.level + (node.module or "")
            require(node.level == 0 and top in ORACLE_IMPORTS, "oracle_forbidden_import:" + top)
            require(node.module == top, "oracle_forbidden_import:" + node.module)
            for alias in node.names:
                require(alias.name in ORACLE_MODULE_ATTRIBUTES[top],
                        "oracle_forbidden_attribute:" + top + "." + alias.name)
                require(alias.asname is None, "oracle_import_alias:" + alias.name)
        elif isinstance(node, ast.Name):
            require(node.id not in ORACLE_CALLS, "oracle_forbidden_call:" + node.id)
            require(node.id not in ORACLE_NAMES and
                    (not node.id.startswith("__") or node.id in ORACLE_DUNDER_NAMES),
                    "oracle_forbidden_name:" + node.id)
            parent = parents.get(node)
            require(node.id not in ORACLE_IMPORTS or (isinstance(parent, ast.Attribute) and parent.value is node),
                    "oracle_module_alias:" + node.id)
            require(not node.id.startswith("__") or isinstance(node.ctx, ast.Load), "oracle_forbidden_name:" + node.id)
            require(node.id != "main" or (node in main_guard and isinstance(parent, ast.Call) and parent.func is node),
                    "oracle_forbidden_name:main")
            require(node.id != "Path" or (isinstance(parent, ast.Call) and parent.func is node), "oracle_path_argument")
        elif isinstance(node, ast.Attribute):
            require(node.attr not in ORACLE_CALLS, "oracle_forbidden_call:" + node.attr)
            base = node.value.id if isinstance(node.value, ast.Name) else None
            require(base not in ORACLE_IMPORTS or node.attr in ORACLE_MODULE_ATTRIBUTES[base],
                    "oracle_forbidden_attribute:%s.%s" % (base, node.attr))
            require(node.attr not in ORACLE_ATTRIBUTES and
                    (not node.attr.startswith("__") or node.attr in ORACLE_DUNDER_ATTRIBUTES),
                    "oracle_forbidden_attribute:" + node.attr)
            require(node.attr != "parent" or ast.unparse(node) == ORACLE_PARENT, "oracle_forbidden_attribute:parent")
            require(node.attr not in ORACLE_MAIN_ONLY or node in main_body, "oracle_main_only:" + node.attr)
            parent = parents.get(node)
            called = isinstance(parent, ast.Call) and parent.func is node
            positional = parent.args if called else []
            require(node.attr != "replace" or (len(positional) >= 2 and
                                               not any(isinstance(item, ast.Starred) for item in positional)),
                    "oracle_forbidden_attribute:replace")  # Path.replace(target) takes one argument
            require(node.attr != "open" or (len(positional) == 1 and not parent.keywords and
                                            isinstance(positional[0], ast.Constant) and
                                            positional[0].value == ORACLE_OPEN_MODE), "oracle_open_mode")
            require(dotted(node) != "pathlib.Path" or called, "oracle_path_argument")
        elif isinstance(node, ast.Call) and dotted(node.func) in ("pathlib.Path", "Path"):
            require(len(node.args) == 1 and not isinstance(node.args[0], ast.Starred) and not node.keywords,
                    "oracle_path_argument")
            require(not any(is_literal(item) for argument in [*node.args, *node.keywords]
                            for item in ast.walk(argument)), "oracle_path_literal")
        elif is_literal(node):
            require(not oracle_reference(node.value), "oracle_forbidden_reference")
    return tree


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


def first_difference(committed: dict, expected: dict):
    """None when equal, else the first differing case id (cases first), else the top-level key."""
    for key in ("stream_cases", "slot_cases"):
        mine, wanted = committed.get(key), expected[key]
        if not isinstance(mine, list):
            return key
        for index in range(max(len(mine), len(wanted))):
            if index < len(mine) and index < len(wanted) and mine[index] == wanted[index]:
                continue
            case = wanted[index] if index < len(wanted) else mine[index]
            return case["id"] if isinstance(case, dict) and isinstance(case.get("id"), str) else key
    for key in [*expected, *(key for key in committed if key not in expected)]:
        if key not in committed or key not in expected or committed[key] != expected[key]:
            return key
    return None


def check_vectors(oracle, committed: dict, cadence: int) -> None:
    difference = first_difference(committed, oracle.build_vectors(cadence))
    require(difference is None, "vectors_mismatch:" + str(difference))


def check_program(oracle, text: str) -> None:
    lines = text.split("\n")
    begin = [index for index, line in enumerate(lines) if line.startswith("/* BEGIN GENERATED audio tables")]
    end = [index for index, line in enumerate(lines) if line.startswith("/* END GENERATED audio tables")]
    require(len(begin) == 1 and len(end) == 1 and begin[0] < end[0] and
            lines[begin[0]] == BEGIN_LINE and lines[end[0]] == END_LINE, "program_markers")
    block = "".join(line + "\n" for line in lines[begin[0] + 1:end[0]])
    require(block == oracle.program_block(), "program_table_mismatch")


def check_manifest(oracle, manifest: dict, cadence: int) -> None:
    require(manifest.get("audio_scenario") == oracle.SCENARIO, "scenario_mismatch")
    waveform = manifest.get("waveform")
    require(isinstance(waveform, dict) and waveform.get("table_sha256") == oracle.table_sha256() and
            waveform == oracle.waveform_record(), "scenario_mismatch")
    record = manifest.get("oracle")
    require(isinstance(record, dict) and type(record.get("cadence")) is int and record["cadence"] == cadence,
            "scenario_mismatch")


def check_admission(admission: dict, manifest: dict, path: Path, program: bytes, oracle) -> None:
    """Builder evidence names the manifest's image, the oracle's tables and the current program.s."""
    code = "admission_identity_mismatch"
    memory = manifest.get("memory_contract")
    identity = memory.get("image_identity") if isinstance(memory, dict) else None
    require(isinstance(identity, dict), code)
    image_sha, image_bytes = identity.get("program_bin_sha256"), identity.get("program_bin_bytes")
    require(isinstance(image_sha, str) and len(image_sha) == 64 and type(image_bytes) is int and
            0 < image_bytes <= SOURCE_LIMIT, code)
    require(admission.get("status") == "admitted" and admission.get("fixture") == "audio-diagnostic", code)
    ordinal = oracle.keyon_ordinal(oracle.SCENARIO)
    for build in ("primary", "repeat"):
        product = admission.get(build)
        require(isinstance(product, dict) and product.get("binary_sha256") == image_sha and
                product.get("binary_size") == image_bytes and product.get("table_sha256") == oracle.table_sha256()
                and product.get("keyon_ordinal") == ordinal, code)
    controls = admission.get("negative_admission_tests")
    require(isinstance(controls, list) and controls and all(isinstance(name, str) for name in controls) and
            AUDIO_ADMISSION_CONTROLS <= set(controls), code)
    source = manifest.get("source_identity")
    require(isinstance(source, dict) and
            source.get("program_sha256") == hashlib.sha256(program).hexdigest() == admission.get("source_sha256"),
            code)
    image = read_bounded(path.parent / "program.bin", SOURCE_LIMIT, "admission_image")
    require(len(image) == image_bytes and hashlib.sha256(image).hexdigest() == image_sha, code)


def record_sections(text: str) -> dict:
    """Body lines under each '## ' heading, up to the next '## ' heading."""
    sections, current = {}, None
    for line in text.split("\n"):
        if line.startswith("## "):
            require(line not in sections, "record_section_duplicate")
            current = line
            sections[current] = []
        elif current is not None:
            sections[current].append(line)
    return sections


def record_cells(line: str) -> list:
    stripped = line.strip()
    return [cell.strip() for cell in stripped[1:-1].split("|")] if stripped.endswith("|") else []


def record_rows(body: list) -> dict:
    table = [line for line in body if line.startswith("|")]
    require(len(table) >= 2 and record_cells(table[0]) == RECORD_COLUMNS and
            len(record_cells(table[1])) == len(RECORD_COLUMNS) and
            all(cell and set(cell) <= set("-:") for cell in record_cells(table[1])), "record_table_header")
    rows = {}
    for line in table[2:]:
        cells = record_cells(line)
        match = re.fullmatch(r"`([a-z0-9_]+)`", cells[0]) if line.startswith("| `") and cells else None
        require(match is not None, "record_row_malformed")
        key = match.group(1)
        require(len(cells) == len(RECORD_COLUMNS), "record_row_malformed:" + key)
        require(key not in rows, "record_row_duplicate:" + key)
        rows[key] = dict(zip(RECORD_COLUMNS, cells))
    return rows


def check_fault_table(body) -> None:
    """Header, separator, then rows numbered 1..N with four cells and the literal kind order."""
    table = [line for line in body or () if line.startswith("|")]
    require(len(table) >= 2 and record_cells(table[0]) == FAULT_COLUMNS and
            len(record_cells(table[1])) == len(FAULT_COLUMNS) and
            all(cell and set(cell) <= set("-:") for cell in record_cells(table[1])), "record_fault_table")
    rows = [record_cells(line) for line in table[2:]]
    kinds = list(FAULT_ORDER) + [FAULT_REST] * max(0, len(rows) - len(FAULT_ORDER))
    require(len(rows) >= FAULT_MIN_ROWS and all(len(cells) == len(FAULT_COLUMNS) for cells in rows) and
            [cells[0] for cells in rows] == [str(number) for number in range(1, len(rows) + 1)] and
            [cells[2] for cells in rows] == ["`VS_GUEST_FAULT_" + kind + "`" for kind in kinds] and
            all(cells[1] and cells[3] for cells in rows), "record_fault_table")


def validate_record(text: str, oracle, vectors: dict) -> None:
    """AUD-15 record: one class and a source per row, pinned policy classes, labels, Unknowns, no scan claim."""
    sections = record_sections(text)
    body = sections.get(RECORD_HEADING)
    require(body is not None, "record_section_missing")
    rows = record_rows(body)
    for key, row in rows.items():
        require(row["Class"] in RECORD_CLASSES, "record_row_unclassified:" + key)
        require(row["Source"] != "", "record_row_unsourced:" + key)
        require(row["Note"] != "", "record_row_unexplained:" + key)
    require(len(rows) >= MIN_ROWS, "record_row_count")
    for key in REQUIRED_ROWS:
        require(key in rows, "record_row_missing:" + key)
    for key, wanted in PINNED_CLASSES.items():
        require(rows[key]["Class"] == wanted, "record_policy_class:" + key)
    require("not weighted" in rows["tl_low_bits"]["Note"], "record_tl_low_bits")  # ROADMAP SC4 clarification
    check_fault_table(sections.get(FAULT_HEADING))
    for key in oracle.SCENARIO["policy_rows"]:  # every row the oracle says it applies is recorded policy
        require(key in rows, "record_row_missing:" + key)
        require(rows[key]["Class"] in POLICY_CLASSES, "record_policy_class:" + key)
    cadence = vectors["cadence"]["ticks_per_frame"]
    require("per %d synthetic ticks" % cadence in rows["cadence"]["Note"] and
            CADENCE["constant"] in rows["cadence"]["Note"], "record_cadence_value")
    keyon = rows["keyon_frame"]["Note"]
    require("(T-1)//%d" % cadence in keyon and KEYON_CONFIRMED in keyon, "record_keyon_rule")
    loop_end = rows["loop_end"]
    require(loop_end["Class"] == "inference" and LOOP_END_OBSERVED in loop_end["Note"] and
            LOOP_END_WRAP in loop_end["Note"], "record_loop_end")
    for key, row in rows.items():
        allowed = SOURCE_LABELS if row["Class"] in SOURCE_CLASSES else (PROJECT_LABEL,)
        require(row["Provenance"] in allowed, "record_provenance_unlabeled:" + key)
    stride = rows.get("slot_register_stride")
    require(stride is not None and stride["Class"] == "source-backed" and "0x18" in stride["Note"] and
            "+18h" in stride["Note"], "record_stride")
    sources = sections.get("## Sources consulted")
    if any(row["Provenance"] == RE_READ_LABEL for row in rows.values()):  # a re-read row needs a dated entry
        require(sources is not None and any(record_cells(line)[-1:] == [RE_READ_DATE] for line in sources
                                            if line.startswith("| ")), "record_reread_unlisted")
    unknowns = sections.get("## Unknowns")
    if unknowns is not None:
        unknowns = unknowns[:next((index for index, line in enumerate(unknowns) if line.startswith("### ")),
                                  len(unknowns))]
    require(unknowns is not None and sum(line.startswith("- ") for line in unknowns) >= MIN_UNKNOWNS,
            "record_unknowns_missing")
    require(sources is not None and any("not consulted" in line for line in sources), "record_sources_unlabeled")
    open_items = sections.get("## Open items")
    require(open_items is not None and any(line.startswith("- ") and OPEN_ITEM in line for line in open_items),
            "record_open_item_missing")
    heading = None
    for line in text.split("\n"):
        if line.startswith("## "):
            heading = line
        lowered = line.lower()
        if ("st-077" in lowered or ("scan" in lowered and "consult" in lowered)) and "not consulted" not in lowered:
            require(heading == "## Unknowns", "record_scan_claim")


def check_keyon_policy(oracle, vectors: dict, manifest: dict) -> None:
    """First sounding frame (T-1)//cadence agrees across the oracle, the vectors and the admitted manifest."""
    cadence = vectors["cadence"]["ticks_per_frame"]
    require(all(oracle.first_sounding_frame(t, cadence) == (t - 1) // cadence for t in KEYON_SAMPLES),
            "keyon_policy_mismatch")
    case = next((case for case in vectors["slot_cases"] if case.get("id") == "diagnostic_keyon_mix"), None)
    literal = case.get("literal_case") if isinstance(case, dict) else None
    execution = manifest.get("execution_contract")
    require(isinstance(literal, dict) and isinstance(execution, dict), "keyon_policy_mismatch")
    ordinal = literal.get("keyon_ordinal")
    require(type(ordinal) is int and ordinal >= 1 and
            execution.get("keyon_ordinal") == ordinal == oracle.keyon_ordinal(oracle.SCENARIO), "keyon_policy_mismatch")
    require(literal.get("idle_prefix_frames") == literal.get("first_sounding_frame") == (ordinal - 1) // cadence,
            "keyon_policy_mismatch")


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
    record = read_text(args.record, RECORD_LIMIT, "record")
    validate_record(record, oracle, vectors)
    check_keyon_policy(oracle, vectors, manifest)
    return types.SimpleNamespace(args=args, vectors=vectors, vectors_raw=vectors_raw, manifest=manifest,
                                 admission=admission, cadence=cadence, oracle=oracle,
                                 program=program, program_bytes=program_bytes, record=record,
                                 diagnostic=diagnostic_expected(vectors))


def diagnostic_expected(vectors: dict) -> list:
    """Stream frames 0..261: the idle prefix as [0, 0], then the oracle's diagnostic_keyon_mix frames."""
    case = next((case for case in vectors["slot_cases"] if case.get("id") == "diagnostic_keyon_mix"), None)
    literal = case.get("literal_case") if isinstance(case, dict) else None
    require(isinstance(literal, dict) and type(literal.get("idle_prefix_frames")) is int and
            isinstance(literal.get("frames"), list) and literal.get("frame_count") == len(literal["frames"]),
            "diagnostic_vector:expected")
    frames = [[0, 0]] * literal["idle_prefix_frames"] + literal["frames"]
    require(len(frames) == DIAGNOSTIC_FRAMES, "diagnostic_vector:expected")
    return frames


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
             "oracle_forbidden_reference"),
            # The four review bypasses (15-REVIEW WR-03), then the lint's other rules.
            ("open_core_header", source + b"\n_probe = open('include/virtuasaturn/core.h').read()\n",
             "oracle_forbidden_name:open"),
            ("build_path", source + b"\n_probe = pathlib.Path('build') / 'audio-headless'"
                                    b" / 'audio_profile_contract_tests'\n", "oracle_path_literal"),
            ("sys_modules", source + b"\n_probe = sys.modules.get('subprocess')\n",
             "oracle_forbidden_attribute:sys.modules"),
            ("builtins_getattr", source + b"\n_probe = getattr(__builtins__, '__imp' + 'ort__')\n",
             "oracle_forbidden_name:getattr"),
            ("builtins_name", source + b"\n_probe = __builtins__\n", "oracle_forbidden_name:__builtins__"),
            ("pathlib_os", source + b"\n_probe = pathlib.os\n", "oracle_forbidden_attribute:pathlib.os"),
            ("from_pathlib_os", b"from pathlib import os\n" + source, "oracle_forbidden_attribute:pathlib.os"),
            ("dotted_import", b"import json.decoder\n" + source, "oracle_forbidden_import:json.decoder"),
            ("import_alias", b"import json as encoder\n" + source, "oracle_import_alias:json"),
            ("module_alias", source + b"\n_probe = pathlib\n", "oracle_module_alias:pathlib"),
            ("dunder_attribute", source + b"\n_probe = ().__class__\n", "oracle_forbidden_attribute:__class__"),
            ("frame_walk", source + b"\n_probe = (x for x in ()).gi_frame\n", "oracle_forbidden_attribute:gi_frame"),
            ("parent_walk", source + b"\n_probe = HERE.parent\n", "oracle_forbidden_attribute:parent"),
            ("source_reference", source + b"\n_probe = HERE.joinpath('..', 'src', 'core.c')\n",
             "oracle_forbidden_reference"),
            ("parent_segment", source + b"\n_probe = HERE / '..' / '..'\n", "oracle_forbidden_reference"),
            # The 16-REVIEW WR-02 bypasses (its lint probes, verbatim where it gave code), then siblings.
            ("argv_parse_known", source + b"\n_probe = pathlib.Path(argparse.ArgumentParser().parse_known_args()"
                                          b"[1][1]).open('rb').read()\n", "oracle_main_only:parse_known_args"),
            ("starred_path", source + b"\n_probe = pathlib.Path(*pathlib.Path(__file__).resolve().parent.parts"
                                      b"[:-3])\n", "oracle_path_argument"),
            ("parts_walk", source + b"\n_probe = pathlib.Path(__file__).resolve().parent.parts[:-3]\n",
             "oracle_forbidden_attribute:parts"),
            ("write_text", source + b"\n_probe = pathlib.Path(_p).write_text('x')\n", "oracle_main_only:write_text"),
            ("touch", source + b"\n_probe = pathlib.Path(_p).touch()\n", "oracle_forbidden_attribute:touch"),
            ("rmdir", source + b"\n_probe = pathlib.Path(_p).rmdir()\n", "oracle_forbidden_attribute:rmdir"),
            ("path_replace", source + b"\n_probe = pathlib.Path(_p).replace(_q)\n",
             "oracle_forbidden_attribute:replace"),
            ("scsp_reference", source + b"\n_probe = HERE / 'scsp.c'\n", "oracle_forbidden_reference"),
            ("argv_parse_args", source + b"\n_probe = argparse.ArgumentParser().parse_args()\n",
             "oracle_main_only:parse_args"),
            ("main_default", source.replace(b"def main(argv=None):", b"def main(argv=argparse.ArgumentParser()"
                                            b".parse_known_args()[1]):", 1), "oracle_main_only:parse_known_args"),
            ("main_call", source + b"\n_probe = main(['--emit-vectors', _p])\n", "oracle_forbidden_name:main"),
            ("name_rebind", source + b"\n__name__ = '__main__'\n", "oracle_forbidden_name:__name__"),
            ("path_cwd", source + b"\n_probe = pathlib.Path() / _p\n", "oracle_path_argument"),
            ("path_alias", source + b"\n_probe = pathlib.Path\n", "oracle_path_argument"),
            ("open_write", source + b"\n_probe = pathlib.Path(_p).open('wb')\n", "oracle_open_mode"),
            ("symlink_to", source + b"\n_probe = pathlib.Path(_p).symlink_to(_q)\n",
             "oracle_forbidden_attribute:symlink_to"),
            ("player_reference", source + b"\n_probe = HERE / 'audio_slot_player'\n", "oracle_forbidden_reference")):
        require(text != source, "invalid_oracle_control:" + name)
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
             "vectors_activation:diagnostic_keyon_mix"),
            (lambda v: v["slot_cases"][0].update(status="pending_phase_16"),  # the Phase 15 status is refused
             "vectors_activation:diagnostic_keyon_mix"),
            (lambda v: v["slot_cases"][0].update(assertion_owner="phase_16:audio_diagnostic"),
             "vectors_owner:diagnostic_keyon_mix")):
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


def record_row_edit(text: str, key: str, column: str, value: str) -> str:
    lines = text.split("\n")
    where = [index for index, line in enumerate(lines) if line.startswith("| `" + key + "` |")]
    require(len(where) == 1, "invalid_record_control:" + key)
    cells = [cell.strip() for cell in lines[where[0]].strip()[1:-1].split("|")]
    cells[RECORD_COLUMNS.index(column)] = value
    lines[where[0]] = "| " + " | ".join(cells) + " |"
    return "\n".join(lines)


def record_row_removed(text: str, key: str) -> str:
    return "\n".join(line for line in text.split("\n") if not line.startswith("| `" + key + "` |"))


def record_section_removed(text: str, heading: str) -> str:
    kept, skipping = [], False
    for line in text.split("\n"):
        if line.startswith("## "):
            skipping = line == heading
        if not skipping:
            kept.append(line)
    return "\n".join(kept)


def record_section_lines(text: str, heading: str, edit) -> str:
    """Apply edit(line) to the body lines under one '## ' heading; edit returns the new line or None to drop it."""
    kept, inside = [], False
    for line in text.split("\n"):
        if line.startswith("## "):
            inside = line == heading
        elif inside:
            line = edit(line)
            if line is None:
                continue
        kept.append(line)
    return "\n".join(kept)


def fault_rows_swapped(text: str, first: int, second: int, renumber: bool) -> str:
    """Swap two fault-table lines; with renumber the Row cells stay in place, so only the content moves."""
    lines = text.split("\n")
    prefixes = ["| %d | " % number for number in (first, second)]
    where = [[index for index, line in enumerate(lines) if line.startswith(prefix)] for prefix in prefixes]
    require(all(len(found) == 1 for found in where), "invalid_record_control:fault_rows")
    (a,), (b,) = where
    lines[a], lines[b] = lines[b], lines[a]
    if renumber:
        lines[a] = prefixes[0] + lines[a][len(prefixes[1]):]
        lines[b] = prefixes[1] + lines[b][len(prefixes[0]):]
    return "\n".join(lines)


def record_controls(state, root: Path) -> None:
    """In-memory edits of the record; the tracked file is never written."""
    text = state.record
    sources = "## Sources consulted\n"
    stride_line = next((line for line in text.split("\n") if line.startswith("| `slot_register_stride` |")), "")
    tl_low_line = next((line for line in text.split("\n") if line.startswith("| `tl_low_bits` |")), "")
    for changed, predicate in (
            (record_row_edit(text, "pitch_formula", "Class", ""), "record_row_unclassified:pitch_formula"),
            (record_row_edit(text, "eg_rates", "Class", "source-backed, inference"),
             "record_row_unclassified:eg_rates"),
            (record_row_edit(text, "disdl_steps", "Source", ""), "record_row_unsourced:disdl_steps"),
            (record_row_removed(text, "mix_saturation"), "record_row_missing:mix_saturation"),
            (record_row_removed(text, "loop_off_silence"), "record_row_missing:loop_off_silence"),
            (record_row_edit(text, "cadence", "Class", "source-backed"), "record_policy_class:cadence"),
            (record_row_edit(text, "tl_bit4_half", "Class", "source-backed"), "record_policy_class:tl_bit4_half"),
            (record_row_edit(text, "scsp_clock_512", "Class", "source-backed"),
             "record_policy_class:scsp_clock_512"),
            (record_row_edit(text, "unity_mapping", "Class", "source-backed"), "record_policy_class:unity_mapping"),
            (text.replace("per 512 synthetic ticks", "per 256 synthetic ticks", 1), "record_cadence_value"),
            (text.replace("(T-1)//512", "T//512", 1), "record_keyon_rule"),
            (text.replace(KEYON_CONFIRMED, "confirmed", 1), "record_keyon_rule"),
            (text.replace(LOOP_END_OBSERVED, "Phase 16 diagnostic vector", 1), "record_loop_end"),
            (record_row_edit(text, "loop_end", "Class", "model-policy"), "record_loop_end"),
            (text.replace(LOOP_END_WRAP, "overshoots LEA is never observable", 1), "record_loop_end"),
            (record_row_edit(text, "loop_wrap", "Class", "inference"), "record_policy_class:loop_wrap"),
            (record_row_removed(text, "loop_wrap"), "record_row_missing:loop_wrap"),
            (record_row_edit(text, "tl_weights", "Provenance", ""), "record_provenance_unlabeled:tl_weights"),
            (record_row_edit(text, "eg_stub", "Provenance", CARRIED_LABEL), "record_provenance_unlabeled:eg_stub"),
            (record_row_edit(text, "tl_weights", "Provenance", PROJECT_LABEL),
             "record_provenance_unlabeled:tl_weights"),
            (record_row_edit(text, "cadence", "Provenance", RE_READ_LABEL), "record_provenance_unlabeled:cadence"),
            (record_section_lines(text, "## Sources consulted",
                                  lambda line: None if RE_READ_DATE in line else line), "record_reread_unlisted"),
            (record_section_lines(text, "## Sources consulted",
                                  lambda line: line.replace(RE_READ_DATE, RE_READ_DATE[:-len(" UTC")])),
             "record_reread_unlisted"),
            (text.replace(stride_line, stride_line.replace("0x18", "18"), 1) if stride_line else text,
             "record_stride"),
            (record_row_edit(text, "mix_saturation", "Class", "unsupported-fault"),
             "record_policy_class:mix_saturation"),
            (record_section_removed(text, FAULT_HEADING), "record_fault_table"),
            (fault_rows_swapped(text, 3, 4, renumber=True), "record_fault_table"),  # kinds out of order
            (fault_rows_swapped(text, 6, 7, renumber=False), "record_fault_table"),  # Row cells out of order
            ("\n".join(line for line in text.split("\n") if not re.match(r"\| ([0-9]+) \| ", line) or
                       int(re.match(r"\| ([0-9]+) \| ", line).group(1)) < 9),
             "record_fault_table"),  # rows 1..8 stay in order: only the nine-row bound (a literal here) rejects them
            (text.replace(tl_low_line, tl_low_line.replace("not weighted", "weighted"), 1) if tl_low_line else text,
             "record_tl_low_bits"),
            (record_row_edit(text, "kyonex_ended_ignored", "Class", "source-backed"),
             "record_policy_class:kyonex_ended_ignored"),
            (record_row_removed(text, "kyonex_latch"), "record_row_missing:kyonex_latch"),
            (record_section_removed(text, "## Unknowns"), "record_unknowns_missing"),
            (text.replace(sources, sources + "\nThe ST-077 scan was consulted for the EG rate figures.\n", 1),
             "record_scan_claim"),
            (text.replace(sources, sources + "\nThe scanned figures were consulted for the EG curves.\n", 1),
             "record_scan_claim"),
            (record_section_removed(text, "## Open items"), "record_open_item_missing"),
            (record_section_removed(text, RECORD_HEADING), "record_section_missing")):
        require(changed != text, "invalid_record_control:" + predicate)
        expect_rejected(lambda: validate_record(changed, state.oracle, state.vectors), predicate)
    path = root / "audio-profile.md"
    path.write_bytes(b"#" * (RECORD_LIMIT + 1))
    expect_rejected(lambda: read_text(path, RECORD_LIMIT, "record"), "record_size_limit")


def keyon_controls(state) -> None:
    """The record's (T-1)//cadence rule must hold in the oracle, the vectors and the admitted manifest."""
    shifted = types.SimpleNamespace(first_sounding_frame=lambda t, cadence: t // cadence,
                                    keyon_ordinal=state.oracle.keyon_ordinal, SCENARIO=state.oracle.SCENARIO)
    expect_rejected(lambda: check_keyon_policy(shifted, state.vectors, state.manifest), "keyon_policy_mismatch")
    for field, value in (("idle_prefix_frames", 3), ("first_sounding_frame", 1), ("keyon_ordinal", 1225)):
        changed = copy.deepcopy(state.vectors)
        changed["slot_cases"][0]["literal_case"][field] = value
        expect_rejected(lambda: check_keyon_policy(state.oracle, changed, state.manifest), "keyon_policy_mismatch")
    changed = copy.deepcopy(state.manifest)
    changed["execution_contract"]["keyon_ordinal"] += 1
    expect_rejected(lambda: check_keyon_policy(state.oracle, state.vectors, changed), "keyon_policy_mismatch")


def static_controls(state) -> None:
    with tempfile.TemporaryDirectory(prefix="audio-contract-controls-") as directory:
        root = Path(directory)
        oracle_controls(state, root)
        json_controls(state, root)
        record_controls(state, root)
    provenance_controls(state)
    keyon_controls(state)


def stream_literals(state) -> dict:
    return {case["id"][len("partition_"):]: case["literal_case"] for case in state.vectors["stream_cases"]}


def validate_contract(process: dict, state) -> None:
    """Exact TAP 1..9 plus PASS; every printed frame count equals the oracle's cadence and the vectors."""
    validate_process(process)
    validate_exit(process, "contract_output")
    lines = process["stdout"].splitlines()
    rows = [index for index, line in enumerate(lines) if line.startswith(PARTITION_PREFIX)]
    require([line for line in lines if not line.startswith(PARTITION_PREFIX)] == EXPECTED_TAP and
            rows == list(range(PARTITION_ROW, PARTITION_ROW + len(rows))) and
            process["stdout"].endswith(b"\n") and not process["stderr"], "contract_output")
    cases = stream_literals(state)
    seen = []
    for index in rows:
        match = PARTITION_LINE.fullmatch(lines[index])
        require(match is not None, "contract_output")
        name = match.group(1).decode("ascii")
        ticks, frames = int(match.group(2)), int(match.group(3))
        case = cases.get(name)
        require(case is not None and name not in seen, "cadence_cross_check:" + name)
        require(frames == state.oracle.frames_for_ticks(ticks, state.cadence) and ticks == case["ticks"] and
                frames == case["frames"], "cadence_cross_check:" + name)
        seen.append(name)
    missing = [name for name in cases if name not in seen]
    require(not missing, "cadence_cross_check:" + ",".join(missing))


def validate_negative(process: dict, flag: str, state) -> None:
    """A wrong-expectation control must fail on the partition comparison, never pass."""
    validate_process(process)
    require(process["return_code"] == 1 and PASS_LINE not in process["stdout"] and
            MISMATCH_TOKEN in process["stderr"], "negative_control_accepted:" + flag)
    match = MISMATCH_LINE.search(process["stderr"])
    case = stream_literals(state).get(match.group(1).decode("ascii")) if match else None
    require(case is not None and int(match.group(3)) == case["frames"] ==
            state.oracle.frames_for_ticks(case["ticks"], state.cadence) and
            int(match.group(2)) != int(match.group(3)), "negative_control_reason:" + flag)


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


def player_argv(player: str, image: Path, schedule: str) -> list:
    return [player, "--image", str(image), "--frames", str(DIAGNOSTIC_FRAMES), "--schedule", schedule]


def parse_player(stdout: bytes, code: str):
    """Strict grammar: `frame I L R` lines with consecutive ids from 0 and S16 values, then one end line."""
    require(stdout.endswith(b"\n"), code)
    *frame_lines, end = stdout[:-1].split(b"\n")
    frames = []
    for index, line in enumerate(frame_lines):
        match = PLAYER_FRAME.fullmatch(line)
        require(match is not None and int(match.group(1)) == index, code)
        sample = [int(match.group(2)), int(match.group(3))]
        require(all(-32768 <= value <= 32767 for value in sample), code)
        frames.append(sample)
    match = PLAYER_END.fullmatch(end)
    require(match is not None and int(match.group(2)) == len(frames), code)
    return frames, end


def validate_diagnostic(process: dict, state, label: str) -> None:
    """The player's drained frames equal the oracle vector and the run ends budget-exhausted without a fault."""
    validate_process(process)
    code = "diagnostic_vector:" + label
    require(process["return_code"] == 0 and not process["stderr"], code)
    frames, end = parse_player(process["stdout"], code)
    if frames != state.diagnostic:
        index = next((index for index, (actual, wanted) in enumerate(zip(frames, state.diagnostic))
                      if actual != wanted), min(len(frames), len(state.diagnostic)))
        error = Rejected(code)
        error.detail = "first differing frame %d: expected %s, actual %s" % (
            index, state.diagnostic[index] if index < len(state.diagnostic) else "none",
            frames[index] if index < len(frames) else "none")
        raise error
    require(end == DIAGNOSTIC_END, code)


def diagnostic_controls(process: dict, state) -> None:
    """Malformed or wrong player output on the regular run is rejected by the same comparison."""
    stdout = process["stdout"]
    lines = stdout.splitlines(keepends=True)
    require(len(lines) == DIAGNOSTIC_FRAMES + 1, "invalid_diagnostic_control")
    middle = DIAGNOSTIC_FRAMES // 2
    match = PLAYER_FRAME.fullmatch(lines[middle].rstrip(b"\n"))
    require(match is not None and state.diagnostic[middle] != [0, 0], "invalid_diagnostic_control")
    right = int(match.group(3))
    changed_value = b"frame %s %s %d\n" % (match.group(1), match.group(2), right - 1 if right > -32768 else right + 1)
    for changed in (
            lines[:middle] + [changed_value] + lines[middle + 1:],  # one frame value changed
            lines[:-2] + lines[-1:],  # last frame line removed
            lines[:-1],  # end line removed
            lines[:-1] + [b"frame %d 0 0\n" % DIAGNOSTIC_FRAMES] + lines[-1:],  # extra frame line appended
            [b"frame 0 0 1\n"] + lines[1:],  # a counted idle-prefix frame not zero
            lines[:middle] + [lines[middle].replace(b"frame %d " % middle, b"frame %d " % (middle + 1), 1)] +
            lines[middle + 1:],  # values unchanged, ids no longer consecutive
            lines[:-1] + [lines[-1].replace(b"stop=budget_exhausted", b"stop=waiting_for_interrupt")]):
        output = b"".join(changed)
        require(output != stdout, "invalid_diagnostic_control")
        expect_rejected(lambda: validate_diagnostic({**process, "stdout": output}, state, "regular"),
                        "diagnostic_vector:regular")
    for changed in ({**process, "return_code": 2}, {**process, "stderr": b"audio_slot_player: frame_id_gap\n"}):
        expect_rejected(lambda: validate_diagnostic(changed, state, "regular"), "diagnostic_vector:regular")


def sensitivity_control(args, state, processes: dict) -> None:
    """A temp copy with the one KYONEX literal 0x1820 set to 0x0820 must fail the frame comparison."""
    image = read_bounded(args.image, SOURCE_LIMIT, "diagnostic_image")
    offsets = [index for index in range(0, len(image) - 1, 2) if image[index:index + 2] == KYONEX_LITERAL]
    require(len(offsets) == 1, "diagnostic_vector:sensitivity_literal")
    patched = image[:offsets[0]] + KYONEX_CLEARED + image[offsets[0] + 2:]
    with tempfile.TemporaryDirectory(prefix="audio-diagnostic-sensitivity-") as directory:
        path = Path(directory) / "program.bin"
        path.write_bytes(patched)
        processes["sensitivity"] = collect(player_argv(args.player, path, "regular"), deadline=CONTRACT_DEADLINE)
    validate_process(processes["sensitivity"])
    try:
        validate_diagnostic(processes["sensitivity"], state, "sensitivity")
    except Rejected as error:  # rejected by the frame comparison itself, not by a crash or malformed output
        require(str(error) == "diagnostic_vector:sensitivity" and hasattr(error, "detail"),
                "negative_control_reason:sensitivity")
    else:
        raise Rejected("negative_control_accepted:sensitivity")


def run_diagnostic(args, state, processes: dict) -> None:
    image = read_bounded(args.image, SOURCE_LIMIT, "diagnostic_image")
    identity = state.manifest["memory_contract"]["image_identity"]
    require(hashlib.sha256(image).hexdigest() == identity["program_bin_sha256"], "diagnostic_vector:image")
    for schedule in SCHEDULES:
        name = "diagnostic_" + schedule
        processes[name] = collect(player_argv(args.player, args.image, schedule), deadline=CONTRACT_DEADLINE)
        validate_diagnostic(processes[name], state, schedule)
    diagnostic_controls(processes["diagnostic_regular"], state)
    sensitivity_control(args, state, processes)


def parse_args(argv=None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--runner", help="audio_profile_contract_tests executable")
    parser.add_argument("--vectors", type=Path, required=True)
    parser.add_argument("--manifest", type=Path, required=True)
    parser.add_argument("--admission", type=Path, required=True, help="audio-diagnostic build-evidence.json")
    parser.add_argument("--oracle", type=Path, required=True)
    parser.add_argument("--program", type=Path, required=True)
    parser.add_argument("--record", type=Path, required=True, help="docs/audio-profile.md")
    parser.add_argument("--player", help="audio_slot_player executable")
    parser.add_argument("--image", type=Path, help="the admitted audio-diagnostic program.bin")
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
        require(bool(args.player) and args.image is not None, "player_required")
        processes["contract"] = collect([args.runner], deadline=CONTRACT_DEADLINE)
        validate_contract(processes["contract"], state)
        for flag in CONTROL_FLAGS:
            processes[flag] = collect([args.runner, flag], deadline=CONTRACT_DEADLINE)
            validate_negative(processes[flag], flag, state)
        contract_controls(processes, state)
        run_diagnostic(args, state, processes)
        print(PASS_MESSAGE)
        return 0
    except Rejected as error:
        code = str(error)
        detail = getattr(error, "detail", None)
    except Exception as error:  # an oracle precondition or a harness defect, never a pass
        code = ("oracle_error:" + str(error) if type(error).__name__ == "OracleError"
                else "harness_exception:" + type(error).__name__)
        detail = None
    print("audio profile contract failed: " + code, file=sys.stderr)
    if detail:
        print("detail: " + detail, file=sys.stderr)
    for name, process in processes.items():
        print(name + " stdout: " + excerpt(process["stdout"]), file=sys.stderr)
        print(name + " stderr: " + excerpt(process["stderr"]), file=sys.stderr)
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
