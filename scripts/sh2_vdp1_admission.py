#!/usr/bin/env python3
"""Admission of the original SH-2 VDP1 diagnostic for build_sh2_tracer.py.

The builder loads this module only for --fixture vdp1-diagnostic, which keeps the
builder under its 64 KiB source bound. Constants, manifest and product validators and
the negative controls moved here unchanged; builder helpers are reached as `builder.X`.
"""

from __future__ import annotations

import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
# The running builder registers itself under this name before loading this module.
import scripts.build_sh2_tracer as builder
from scripts.sh2_admission import (
    AdmissionError, EXPECTED_VERSION, bounded_read, bounded_text, observed_tool_hashes,
    parse_manifest, require, sha256_bytes,
)

IMAGE_BASE = builder.IMAGE_BASE
IMAGE_CAPACITY = builder.IMAGE_CAPACITY

VDP1_BASELINE_OUTPUT = {
    "marker": "0x56534431", "baseline_marker": "0x42415345",
    "report": ["f1", "02", "ff", "ff"], "sr": "cc", "sf": "00",
    "vram_word": "001f", "tvmd_word": "0000",
    "result_bytes": "5653443142415345f102ffffcc00001f00000000",
    "drawing_assertions": "active_phase_12", "composition_assertions": "active_phase_13",
}
VDP1_PRODUCT_IDENTITY = {'program_bin_bytes': 3488, 'program_bin_sha256': '35d47a13597fc27c51dc5ee34907152e12968df1e0c67092ffbbdb8ff4265095', 'program_elf_sha256': 'b8bc9c36e85d0e758f0652aa56c2cbd2eb78bf2083d9924e7613ef079a0698d2'}
VDP1_DRAWING_MEASUREMENTS = {'drawing_observed_dispatches': 197538, 'drawing_observed_ticks': 269196, 'drawing_observed_device_units': 202844, 'drawing_behavior': 'Copies three original normal commands plus END and independent overlap sources; guest configures admitted VDP2 tuple and literal background; finite draw and full erase waits; manual change; complete charged composition drains during SLEEP.'}

VDP1_LITERALS = [
    {"address": "0x06004160", "bytes": "00000000002800000040010100030002"},
    {"address": "0x060041e0", "bytes": "801f7fff00007fff83e080000000801f"},
    {"address": "0x06004200", "bytes": "83e000008000801f83e0000080000000"},
]


def validate_vdp1_manifest(manifest: dict[str, object], source: bytes, linker: bytes) -> None:
    require(manifest.get("schema_version") == 1 and
            manifest.get("fixture_name") == "original-sh2-vdp1-diagnostic-baseline",
            "vdp1_manifest_identity")
    identity = manifest.get("source_identity")
    require(isinstance(identity, dict), "vdp1_manifest_not_object:source_identity")
    require(identity.get("program") == "tests/fixtures/vdp1-diagnostic/program.s" and
            identity.get("program_sha256") == sha256_bytes(source), "vdp1_source_digest_mismatch")
    require(identity.get("linker_script") == "tests/fixtures/sh2-tracer/workram-h.ld" and
            identity.get("linker_script_sha256") == sha256_bytes(linker), "vdp1_linker_digest_mismatch")
    provenance = manifest.get("toolchain_provenance")
    require(isinstance(provenance, dict), "vdp1_manifest_not_object:toolchain_provenance")
    trust = provenance.get("signature_trust")
    require(isinstance(trust, dict), "vdp1_manifest_not_object:toolchain_provenance.signature_trust")
    require(provenance.get("version") == EXPECTED_VERSION and
            provenance.get("archive_sha256") ==
            "154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff" and
            trust.get("local_key_trust") == "unknown",
            "vdp1_tool_provenance_mismatch")
    observed_tool_hashes(manifest, required=True)
    memory = manifest.get("memory_contract", {})
    require(memory == {
        "elf_entry": "0x06004000", "image_region_start": "0x06004000",
        "image_capacity_bytes": 65536, "stack_range": ["0x060f0000", "0x06100000"],
        "linker_reserved_results": ["0x06020000", "0x06020044"],
        "diagnostic_results": ["0x06020200", "0x06020214"],
        "drawing_results": ["0x06020300", "0x06020316"],
        "image_identity": VDP1_PRODUCT_IDENTITY,
    }, "vdp1_memory_contract_mismatch")
    execution = manifest.get("execution_contract")
    require(isinstance(execution, dict), "vdp1_manifest_not_object:execution_contract")
    require(execution.get("max_total_attempted_dispatches") == 4096 and
            execution.get("max_per_advance_dispatches") == 4096 and
            execution.get("exact_attempted_instructions") == 75 and
            execution.get("drawing_entry") == "0x06004230" and
            execution.get("drawing_code_end") == "0x06004d88" and
            execution.get("drawing_max_attempted_instructions") == 210000 and
            execution.get("drawing_max_ticks") == 320000 and
            execution.get("baseline_code_end") == "0x06004096", "vdp1_execution_bound_mismatch")
    for field, expected in VDP1_DRAWING_MEASUREMENTS.items():
        require(type(execution.get(field)) is type(expected) and execution[field] == expected,
                "vdp1_recorded_measurement_mismatch:" + field)
    require(manifest.get("expected_output") == VDP1_BASELINE_OUTPUT,
            "vdp1_baseline_literal_mismatch")
    require(manifest.get("admitted_observations") == {
        "instruction_words": 75, "opcodes": ["2102", "2100", "2101", "6010", "6011", "001b"],
        "literals": VDP1_LITERALS,
    }, "vdp1_admitted_observations_mismatch")


def verify_vdp1_product(directory: Path, manifest: dict[str, object],
                        versions: dict[str, str]) -> dict[str, object]:
    binary = bounded_read(directory / "program.bin", IMAGE_CAPACITY)
    layout = builder.parse_layout(bounded_text(directory / "program.map"), len(binary))
    builder.validate_layout(layout)
    header = bounded_text(directory / "readelf.txt")
    builder.validate_header(header)
    symbols = builder.validate_readelf_symbols(header, layout)
    require(symbols.get("baseline_end") == 0x06004096 and
            symbols.get("diagnostic_commands") == 0x06004160 and
            symbols.get("diagnostic_patterns") == 0x060041e0 and
            symbols.get("drawing_start") == 0x06004230 and
            symbols.get("drawing_code_end") == 0x06004d88, "vdp1_named_symbol_mismatch")
    drawing = [item for item in builder.parse_listing(bounded_text(directory / "program.lst"))
               if 0x06004230 <= item["address"] < 0x06004d88]
    for opcode in (0x6012, 0x2102, 0x6011, 0x2101, 0x72ff, 0x3230, 0x001b):
        require(any(item["word"] == opcode for item in drawing), "vdp1_drawing_opcode_missing")
    require(binary[0xd86:0xd88] == bytes.fromhex("001b"), "vdp1_drawing_terminal_sleep")
    builder.validate_sections(bounded_text(directory / "sections.txt"), layout)
    builder.validate_load_segment(header, len(binary))
    instructions = [item for item in builder.parse_listing(bounded_text(directory / "program.lst"))
                    if item["address"] < 0x06004096]
    require(len(instructions) == 75 and
            [item["address"] for item in instructions] == list(range(IMAGE_BASE, 0x06004096, 2)) and
            instructions[-1]["word"] == 0x001b and
            all(item["mnemonic"] in ("mov.l", "mov.w", "mov.b", "sleep") for item in instructions),
            "vdp1_baseline_instruction_mismatch")
    for opcode in (0x2102, 0x2100, 0x2101, 0x6010, 0x6011, 0x001b):
        require(any(item["word"] == opcode for item in instructions), "vdp1_golden_opcode_missing")
    for literal in VDP1_LITERALS:
        offset = int(literal["address"], 16) - IMAGE_BASE
        data = bytes.fromhex(literal["bytes"])
        require(binary[offset:offset + len(data)] == data, "vdp1_literal_bytes_mismatch")
    raw_hash = sha256_bytes(binary)
    elf_hash = sha256_bytes(bounded_read(directory / "program.elf", 4 * 1024 * 1024))
    require(manifest["memory_contract"]["image_identity"] == {
        "program_bin_bytes": len(binary), "program_bin_sha256": raw_hash,
        "program_elf_sha256": elf_hash}, "vdp1_product_identity_mismatch")
    return dict(layout=layout, binary_sha256=raw_hash, elf_sha256=elf_hash,
                binary_size=len(binary), instruction_words=len(instructions), versions=versions)


def run_vdp1_self_tests(manifest: dict[str, object], source: bytes, linker: bytes, output: Path,
                        versions: dict[str, str], observations: dict[str, object]) -> list[str]:
    # Actual product observations supply endian/map/range controls, never fabricated fixtures.
    tests = builder.run_self_tests(observations)
    for field, error in (("program_sha256", "vdp1_source_digest_mismatch"),
                         ("marker", "vdp1_baseline_literal_mismatch")):
        mutated = json.loads(json.dumps(manifest))
        target = mutated["source_identity"] if field == "program_sha256" else mutated["expected_output"]
        target[field] = "0" * 64 if field == "program_sha256" else "0x56534430"
        try:
            validate_vdp1_manifest(mutated, source, linker)
        except AdmissionError as rejected:
            require(str(rejected) == error, "vdp1_wrong_admission_predicate:" + str(rejected))
            tests.append("reject_changed_" + field)
        else:
            raise AdmissionError("vdp1_mutation_accepted:" + field)
    for fields in (("source_identity",), ("toolchain_provenance",),
                   ("toolchain_provenance", "signature_trust"), ("execution_contract",)):
        field = ".".join(fields)
        for value in (None, [], "not an object", 1, True):
            mutated = json.loads(json.dumps(manifest))
            target = mutated
            for parent in fields[:-1]:
                target = target[parent]
            target[fields[-1]] = value
            try:
                validate_vdp1_manifest(mutated, source, linker)
            except AdmissionError as rejected:
                require(str(rejected) == "vdp1_manifest_not_object:" + field,
                        "vdp1_wrong_shape_predicate:" + str(rejected))
            else:
                raise AdmissionError("vdp1_malformed_shape_accepted:" + field)
        tests.append("reject_malformed_shape:" + field)
    for field, expected in VDP1_DRAWING_MEASUREMENTS.items():
        wrong_values = [None, [], True, "stale recorded behavior"]
        if type(expected) is int:
            wrong_values.extend([expected+1, float(expected), str(expected)])
        for value in wrong_values:
            mutated = json.loads(json.dumps(manifest))
            mutated["execution_contract"][field] = value
            try:
                validate_vdp1_manifest(mutated, source, linker)
            except AdmissionError as rejected:
                require(str(rejected) == "vdp1_recorded_measurement_mismatch:" + field,
                        "vdp1_wrong_measurement_predicate:" + str(rejected))
            else:
                raise AdmissionError("vdp1_recorded_measurement_accepted:" + field)
        mutated = json.loads(json.dumps(manifest))
        del mutated["execution_contract"][field]
        try:
            validate_vdp1_manifest(mutated, source, linker)
        except AdmissionError as rejected:
            require(str(rejected) == "vdp1_recorded_measurement_mismatch:" + field,
                    "vdp1_wrong_measurement_predicate:" + str(rejected))
        else:
            raise AdmissionError("vdp1_missing_measurement_accepted:" + field)
        tests.append("reject_changed_or_missing_recorded_measurement:" + field)
    raw = json.dumps(manifest)
    for field, wrong, correct in (("schema_version", 0, 1),
                                  ("local_key_trust", "trusted", "unknown")):
        token = json.dumps(field) + ": " + json.dumps(correct)
        for value in (wrong, correct):
            duplicate = raw.replace(token, json.dumps(field) + ": " + json.dumps(value) + ", " + token, 1)
            # The old last-value-wins reader admits both contradictory and repeated values.
            require(duplicate != raw and json.loads(duplicate) == manifest,
                    "vdp1_invalid_duplicate_control:" + field)
            try:
                parse_manifest(duplicate.encode("utf-8"))
            except AdmissionError as rejected:
                require(str(rejected) == "manifest_duplicate_json_key",
                        "vdp1_wrong_duplicate_predicate:" + str(rejected))
            else:
                raise AdmissionError("vdp1_duplicate_key_accepted:" + field)
        tests.append("reject_duplicate_manifest_key:" + field)
    return tests
