#!/usr/bin/env python3
"""Admission of the shipped profile-12 VDP1 breadth demo for build_sh2_tracer.py.

The builder loads this module only for --fixture vdp1-breadth-demo, which keeps
the builder under its source bound. The demo is original project-authored
assembly: one 8x8 mode-4 sprite drawn only through a one-level JP 2 call / JP 3
return list, with its four-colour palette rotated every loop. The manifest pins
the source, toolchain, recipe, image identity and the demo_layout samples the
libretro smoke asserts; this module re-derives the product identity from the
emitted image and rejects any manifest drift, including a changed recipe or
layout.
"""

from __future__ import annotations

import io
from pathlib import Path
import json
import re
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
# The running builder registers itself under this name before loading this module.
import scripts.build_sh2_tracer as builder
from scripts.sh2_admission import (
    AdmissionError, EXPECTED_VERSION, bounded_read, bounded_text, observed_tool_hashes,
    require, sha256_bytes,
)

IMAGE_CAPACITY = builder.IMAGE_CAPACITY
FIXTURE_NAME = "vdp1-breadth-demo"
PROGRAM = "tests/fixtures/vdp1-breadth-demo/program.s"
LINKER = "tests/fixtures/sh2-tracer/workram-h.ld"
ARCHIVE_SHA256 = "154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff"
RECIPE = {
    "assembler": ["as-new", "--big", "--isa=sh2", "-o", "program.o", "program.s"],
    "linker": ["ld-new", "-EB", "--build-id=none", "-T", LINKER,
               "-Map=program.map", "-o", "program.elf", "program.o"],
    "raw_image": ["objcopy", "-O", "binary", "-S", "program.elf", "program.bin"],
    "inspection": ["objdump -h -d", "readelf -h -l -r -s"],
    "offline_reproducibility": ("The builder assembles and links twice in separate output subdirectories "
                                "and requires identical ELF and raw-image digests."),
}
# The machine-checked mirror of the demo's assembly constants and the smoke
# contract. The guest writes only constants; every expected pixel and record
# field lives here (or in the C contract), never in the guest.
LAYOUT = {
    "sprite_x": 100,
    "sprite_y": 100,
    "sprite_width": 8,
    "sprite_height": 8,
    "sample_pixel": {"x": 100, "y": 100},
    "sample_dot": 16,
    "cram_indices": [528, 576, 640, 704],
    "rgb555_colours": [31, 992, 31744, 32767],
    "rotation_period": 4,
    "record_address": "0x06020400",
    "record_fields": ["magic", "palette_phase", "sample_dot", "loop_count"],
}
# The smoke contract's run counts and observed samples. tests/libretro_smoke.c
# defines VS_SMOKE_DEMO12_PAIRED_RUNS, VS_SMOKE_DEMO12_PROGRESS_RUNS and the
# VS_SMOKE_DEMO12_RGB565_* literals with these values; the manifest records
# them alongside the palette phases that produced them. A change on either side
# must be mirrored in the other.
PAIRED_RUNS = 4
PROGRESS_RUNS = 12
NO_INPUT_PALETTE_PHASE = 10
RIGHT_PALETTE_PHASE = 20
PROGRESS_PALETTE_PHASE = 36
SAMPLE_RGB565 = {"no_input": 2016, "right": 31, "progress": 65535}


def validate_vdp1_breadth_demo_manifest(manifest: dict[str, object], source: bytes,
                                        linker: bytes) -> None:
    require(manifest.get("schema_version") == 1 and
            manifest.get("fixture_name") == FIXTURE_NAME, "vdp1_breadth_demo_identity")
    identity = manifest.get("source_identity")
    require(isinstance(identity, dict) and identity.get("program") == PROGRAM and
            identity.get("program_sha256") == sha256_bytes(source) and
            identity.get("linker_script") == LINKER and
            identity.get("linker_script_sha256") == sha256_bytes(linker),
            "vdp1_breadth_demo_source_identity")
    require(all(isinstance(identity.get(key), str) and identity[key]
                for key in ("authorship", "rights_status", "redistribution")),
            "vdp1_breadth_demo_rights")
    provenance = manifest.get("toolchain_provenance")
    require(isinstance(provenance, dict) and provenance.get("version") == EXPECTED_VERSION and
            provenance.get("archive_sha256") == ARCHIVE_SHA256,
            "vdp1_breadth_demo_tool_identity")
    observed_tool_hashes(manifest, required=True)
    require(manifest.get("recipe") == RECIPE, "vdp1_breadth_demo_recipe")
    memory = manifest.get("memory_contract")
    require(isinstance(memory, dict) and memory.get("elf_entry") == "0x06004000" and
            memory.get("image_region_start") == "0x06004000" and
            memory.get("image_capacity_bytes") == IMAGE_CAPACITY and
            memory.get("stack_range") == ["0x060f0000", "0x06100000"] and
            memory.get("semantic_record") == "0x06020400", "vdp1_breadth_demo_memory_contract")
    product = memory.get("image_identity")
    require(isinstance(product, dict) and set(product) == {
        "program_bin_bytes", "program_bin_sha256", "program_elf_sha256"} and
        type(product.get("program_bin_bytes")) is int and
        0 < product["program_bin_bytes"] <= IMAGE_CAPACITY and
        all(isinstance(product.get(key), str) and re.fullmatch(r"[0-9a-f]{64}", product[key])
            for key in ("program_bin_sha256", "program_elf_sha256")),
        "vdp1_breadth_demo_product_fields")
    require(manifest.get("demo_layout") == LAYOUT, "vdp1_breadth_demo_layout")
    measurements = manifest.get("observed_measurements")
    require(isinstance(measurements, dict) and
            measurements.get("paired_runs") == PAIRED_RUNS and
            measurements.get("progress_runs") == PROGRESS_RUNS,
            "vdp1_breadth_demo_run_counts")
    require(isinstance(measurements, dict) and
            measurements.get("no_input_palette_phase") == NO_INPUT_PALETTE_PHASE and
            measurements.get("right_palette_phase") == RIGHT_PALETTE_PHASE and
            measurements.get("progress_palette_phase") == PROGRESS_PALETTE_PHASE and
            measurements.get("sample_rgb565") == SAMPLE_RGB565,
            "vdp1_breadth_demo_observed_samples")
    require(isinstance(manifest.get("evidence_limits"), list) and manifest["evidence_limits"],
            "vdp1_breadth_demo_limits")


def verify_vdp1_breadth_demo_product(directory: Path, manifest: dict[str, object],
                                     versions: dict[str, str]) -> dict[str, object]:
    binary = bounded_read(directory / "program.bin", IMAGE_CAPACITY)
    layout = builder.parse_layout(bounded_text(directory / "program.map"), len(binary))
    builder.validate_layout(layout)
    header = bounded_text(directory / "readelf.txt")
    builder.validate_header(header)
    builder.validate_readelf_symbols(header, layout)
    builder.validate_sections(bounded_text(directory / "sections.txt"), layout)
    builder.validate_load_segment(header, len(binary))
    instructions = builder.parse_listing(bounded_text(directory / "program.lst"))
    raw_hash = sha256_bytes(binary)
    elf_hash = sha256_bytes(bounded_read(directory / "program.elf", 4 * 1024 * 1024))
    require(manifest["memory_contract"]["image_identity"] == {
        "program_bin_bytes": len(binary), "program_bin_sha256": raw_hash,
        "program_elf_sha256": elf_hash}, "vdp1_breadth_demo_product_identity")
    return {
        "layout": layout,
        "binary_sha256": raw_hash,
        "elf_sha256": elf_hash,
        "binary_size": len(binary),
        "instruction_words": len(instructions),
        "versions": versions,
    }


ACTIVE_MANIFEST: dict[str, object] = {}
ACTIVE_SOURCE = b""
ACTIVE_LINKER = b""
ACTIVE_OUTPUT = ROOT
ACTIVE_VERSIONS: dict[str, str] = {}


class Vdp1BreadthDemoAdmissionSelfTests(unittest.TestCase):
    def _reject(self, mutated: dict[str, object]) -> None:
        with self.assertRaises(AdmissionError):
            validate_vdp1_breadth_demo_manifest(mutated, ACTIVE_SOURCE, ACTIVE_LINKER)

    def test_rejects_changed_source_identity(self) -> None:
        with self.assertRaises(AdmissionError):
            validate_vdp1_breadth_demo_manifest(ACTIVE_MANIFEST, ACTIVE_SOURCE + b"\n",
                                                ACTIVE_LINKER)

    def test_rejects_changed_linker_identity(self) -> None:
        with self.assertRaises(AdmissionError):
            validate_vdp1_breadth_demo_manifest(ACTIVE_MANIFEST, ACTIVE_SOURCE,
                                                ACTIVE_LINKER + b"\n")

    def test_rejects_changed_memory_contract(self) -> None:
        mutated = json.loads(json.dumps(ACTIVE_MANIFEST))
        mutated["memory_contract"]["semantic_record"] = "0x06020500"
        self._reject(mutated)

    def test_rejects_changed_stack_range(self) -> None:
        mutated = json.loads(json.dumps(ACTIVE_MANIFEST))
        mutated["memory_contract"]["stack_range"] = ["0x060f0000", "0x060f8000"]
        self._reject(mutated)

    def test_rejects_changed_recipe(self) -> None:
        mutated = json.loads(json.dumps(ACTIVE_MANIFEST))
        mutated["recipe"]["assembler"][1] = "--little"
        self._reject(mutated)

    def test_rejects_changed_run_counts(self) -> None:
        mutated = json.loads(json.dumps(ACTIVE_MANIFEST))
        mutated["observed_measurements"]["paired_runs"] = PAIRED_RUNS + 1
        self._reject(mutated)

    def test_rejects_changed_observed_samples(self) -> None:
        for key, value in (
            ("no_input_palette_phase", NO_INPUT_PALETTE_PHASE + 1),
            ("right_palette_phase", RIGHT_PALETTE_PHASE + 1),
            ("progress_palette_phase", PROGRESS_PALETTE_PHASE + 1),
        ):
            mutated = json.loads(json.dumps(ACTIVE_MANIFEST))
            mutated["observed_measurements"][key] = value
            self._reject(mutated)
        for key in SAMPLE_RGB565:
            mutated = json.loads(json.dumps(ACTIVE_MANIFEST))
            mutated["observed_measurements"]["sample_rgb565"][key] += 1
            self._reject(mutated)

    def test_rejects_changed_demo_layout(self) -> None:
        mutated = json.loads(json.dumps(ACTIVE_MANIFEST))
        mutated["demo_layout"]["sample_pixel"]["x"] = 101
        self._reject(mutated)

    def test_rejects_changed_product_identity(self) -> None:
        mutated = json.loads(json.dumps(ACTIVE_MANIFEST))
        mutated["memory_contract"]["image_identity"]["program_bin_sha256"] = "0" * 64
        with self.assertRaises(AdmissionError):
            verify_vdp1_breadth_demo_product(ACTIVE_OUTPUT, mutated, ACTIVE_VERSIONS)


def run_vdp1_breadth_demo_self_tests(manifest: dict[str, object], source: bytes, linker: bytes,
                                     output: Path, versions: dict[str, str],
                                     observations: dict[str, object]) -> list[str]:
    ACTIVE_MANIFEST.clear()
    ACTIVE_MANIFEST.update(manifest)
    global ACTIVE_SOURCE, ACTIVE_LINKER, ACTIVE_OUTPUT, ACTIVE_VERSIONS
    ACTIVE_SOURCE = source
    ACTIVE_LINKER = linker
    ACTIVE_OUTPUT = output
    ACTIVE_VERSIONS = versions
    stream = io.StringIO()
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(Vdp1BreadthDemoAdmissionSelfTests)
    # Capture the tests the loader collected before the runner clears the
    # suite, and report those names rather than a literal list, so a renamed or
    # uncollected test cannot be recorded as passed in build-evidence.
    executed = sorted(test.id().rsplit(".", 1)[-1] for test in suite)
    result = unittest.TextTestRunner(stream=stream, verbosity=2).run(suite)
    if not result.wasSuccessful():
        raise AdmissionError("vdp1_breadth_demo_admission_self_test_failed:" + stream.getvalue())
    require(len(executed) == 9, "vdp1_breadth_demo_admission_self_test_count")
    return executed
