#!/usr/bin/env python3
"""Admission of the audible four-cell game fork (profile 5) for build_sh2_tracer.py.

The builder loads this module only for --fixture audio-four-cell-game (audio_admission
picks it for audio-* names ending in "game"), which keeps the builder under its 64 KiB
source bound. The fork is the v1.2 four-cell graphics game plus five inserted AUDIO
hunks. The strip rule removes each hunk, markers included, and requires the remaining
bytes to hash to the v1.2 program digest, which proves every original line is present,
unchanged and in order; it does not prove the inserted code leaves game state alone.
The cue-table digest recorded in the manifest is bound to the assembled product bytes;
this module never imports the oracle.
"""

from __future__ import annotations

import json
from pathlib import Path
import re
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
FIXTURE_NAME = "audio-four-cell-game"
PROGRAM = "tests/fixtures/audio-four-cell-game/program.s"
LINKER = "tests/fixtures/sh2-tracer/workram-h.ld"
BASELINE_PROGRAM = "tests/fixtures/original-four-cell-graphics/program.s"
BASELINE_MANIFEST = "tests/fixtures/original-four-cell-graphics/manifest.json"
# v1.2 program.s digest (original-four-cell-graphics manifest source_identity.program_sha256).
BASELINE_SHA256 = "4187836b44683ec221e3933d021e176a28c6e98051d43e000c531ae2682f5251"
ARCHIVE_SHA256 = "154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff"
# The v1.2 recipe; build evidence names this module, so it keeps its own copy (no sibling import).
RECIPE = {
    "assembler": ["as-new", "--big", "--isa=sh2", "-o", "program.o", "program.s"],
    "linker": ["ld-new", "-EB", "--build-id=none", "-T", LINKER,
               "-Map=program.map", "-o", "program.elf", "program.o"],
    "raw_image": ["objcopy", "-O", "binary", "-S", "program.elf", "program.bin"],
    "inspection": ["objdump -h -d", "readelf -h -l -r -s"],
    "offline_reproducibility": ("The builder assembles and links twice in separate output subdirectories "
                                "and requires identical ELF and raw-image digests."),
}
# AUDIO hunk names in file order.
HUNK_ORDER = ("boot", "hook-replay", "hook-collect", "cues", "tables")
# A marker is a whole line that, without its terminator, matches this pattern exactly. Only AUDIO
# marker lines open or close a hunk; GENERATED comment lines inside the tables hunk are body text.
MARKER = re.compile(rb"/\* AUDIO (BEGIN|END) ([a-z][a-z-]*) \*/")
CUE_TABLE_RECORD = {
    "generator": "tests/fixtures/audio-four-cell-game/oracle.py",
    "symbols": ["audio_cue_tables", "audio_cue_tables_end"],
    "order": ["collect", "win", "replay"],
    "words": 352, "bytes": 704, "sound_ram_offset": "0x1000",
    "packing": "big-endian words; PCM16 one sample per word, PCM8 two samples per word (even index high)",
}
ORACLE_RECORD = {
    "script": "tests/fixtures/audio-four-cell-game/oracle.py",
    "vectors": "tests/fixtures/audio-four-cell-game/expected-vectors.json",
    "cadence": 512, "label": "synthetic policy",
}
MEMORY_CONTRACT = {
    "elf_entry": "0x06004000", "image_region_start": "0x06004000", "image_capacity_bytes": 65536,
    "stack_range": ["0x060f0000", "0x06100000"], "semantic_record": "0x06020400", "cue_record": "0x06020420",
    "sound_ram_window": ["0x25a00000", "0x25a80000"], "scsp_register_window": ["0x25b00000", "0x25b00ee4"],
}
MANIFEST_OBJECTS = (("source_identity",), ("toolchain_provenance",), ("toolchain_provenance", "signature_trust"),
                    ("memory_contract",), ("memory_contract", "image_identity"), ("cue_tables",), ("oracle",))


def strip_hunks(source: bytes) -> tuple[bytes, list[str]]:
    """(source without AUDIO hunks, hunk names in file order); refuses any marker grammar breach."""
    kept: list[bytes] = []
    names: list[str] = []
    current: str | None = None
    for line in source.splitlines(keepends=True):
        text = line.rstrip(b"\r\n")
        match = MARKER.fullmatch(text)
        if match is None:
            # A near-miss marker (indented, trailing text, other spacing) would hide a hunk.
            require(b"AUDIO BEGIN" not in text and b"AUDIO END" not in text,
                    "audio_game_marker_grammar:malformed_marker")
            if current is None:
                kept.append(line)
            continue
        name = match.group(2).decode("ascii")
        if match.group(1) == b"BEGIN":
            require(current is None, "audio_game_marker_grammar:nested")
            require(name in HUNK_ORDER, "audio_game_marker_grammar:unknown_name")
            require(name not in names, "audio_game_marker_grammar:duplicate_name")
            current = name
            names.append(name)
        else:
            require(current is not None and name == current, "audio_game_marker_grammar:stray_end")
            current = None
    require(current is None, "audio_game_marker_grammar:unclosed")
    require(tuple(names) == HUNK_ORDER, "audio_game_marker_grammar:order")
    return b"".join(kept), names


def validate_audio_manifest(manifest: dict[str, object], source: bytes, linker: bytes) -> None:
    require(manifest.get("schema_version") == 1 and manifest.get("fixture_name") == FIXTURE_NAME,
            "audio_game_manifest_identity")
    for fields in MANIFEST_OBJECTS:
        target: object = manifest
        for name in fields:
            target = target.get(name) if isinstance(target, dict) else None
        require(isinstance(target, dict), "audio_game_manifest_not_object:" + ".".join(fields))
    identity = manifest["source_identity"]
    require(identity.get("program") == PROGRAM and identity.get("program_sha256") == sha256_bytes(source),
            "audio_game_source_digest")
    require(identity.get("linker_script") == LINKER and identity.get("linker_script_sha256") == sha256_bytes(linker),
            "audio_game_linker_digest")
    stripped, _ = strip_hunks(source)
    require(sha256_bytes(stripped) == BASELINE_SHA256 and identity.get("stripped_sha256") == BASELINE_SHA256 and
            identity.get("hunks") == list(HUNK_ORDER), "audio_game_strip_digest")
    baseline = bounded_read(ROOT / BASELINE_PROGRAM, builder.INPUT_LIMIT)
    baseline_identity = parse_manifest(bounded_read(ROOT / BASELINE_MANIFEST, builder.INPUT_LIMIT)).get(
        "source_identity")
    require(identity.get("baseline_program") == BASELINE_PROGRAM and
            identity.get("baseline_manifest") == BASELINE_MANIFEST and
            sha256_bytes(baseline) == BASELINE_SHA256 and isinstance(baseline_identity, dict) and
            baseline_identity.get("program") == BASELINE_PROGRAM and
            baseline_identity.get("program_sha256") == BASELINE_SHA256, "audio_game_baseline_identity")
    provenance = manifest["toolchain_provenance"]
    require(provenance.get("version") == EXPECTED_VERSION and provenance.get("archive_sha256") == ARCHIVE_SHA256
            and provenance["signature_trust"].get("local_key_trust") == "unknown", "audio_game_tool_provenance")
    observed_tool_hashes(manifest, required=True)
    require(manifest.get("recipe") == RECIPE, "audio_game_recipe")
    memory = manifest["memory_contract"]
    product = memory["image_identity"]
    require({key: value for key, value in memory.items() if key != "image_identity"} == MEMORY_CONTRACT and
            set(product) == {"program_bin_bytes", "program_bin_sha256", "program_elf_sha256"} and
            type(product["program_bin_bytes"]) is int and 0 < product["program_bin_bytes"] <= IMAGE_CAPACITY and
            all(isinstance(product[key], str) and re.fullmatch(r"[0-9a-f]{64}", product[key]) is not None
                for key in ("program_bin_sha256", "program_elf_sha256")), "audio_game_memory_contract")
    tables = manifest["cue_tables"]
    require(isinstance(tables.get("sha256"), str) and re.fullmatch(r"[0-9a-f]{64}", tables["sha256"]) is not None and
            {key: value for key, value in tables.items() if key != "sha256"} == CUE_TABLE_RECORD,
            "audio_game_cue_table_record")
    require(manifest["oracle"] == ORACLE_RECORD and type(manifest["oracle"].get("cadence")) is int,
            "audio_game_oracle_record")


def read_audio_products(directory: Path) -> dict[str, object]:
    return {
        "binary": bounded_read(directory / "program.bin", IMAGE_CAPACITY),
        "elf": bounded_read(directory / "program.elf", 4 * 1024 * 1024),
        "map": bounded_text(directory / "program.map"),
        "readelf": bounded_text(directory / "readelf.txt"),
        "sections": bounded_text(directory / "sections.txt"),
    }


def check_audio_products(products: dict[str, object], manifest: dict[str, object],
                         versions: dict[str, str]) -> dict[str, object]:
    binary = products["binary"]
    assert isinstance(binary, bytes)
    layout = builder.parse_layout(str(products["map"]), len(binary))
    builder.validate_layout(layout)
    readelf = str(products["readelf"])
    builder.validate_header(readelf)
    symbols = builder.validate_readelf_symbols(readelf, layout)
    builder.validate_sections(str(products["sections"]), layout)
    builder.validate_load_segment(readelf, len(binary))
    start, end = (symbols.get(name) for name in CUE_TABLE_RECORD["symbols"])
    require(type(start) is int and type(end) is int and IMAGE_BASE < start and start % 2 == 0 and
            end - start == CUE_TABLE_RECORD["bytes"] and end <= IMAGE_BASE + len(binary) <= layout["image_end"],
            "audio_game_cue_table_bounds")
    table_hash = sha256_bytes(binary[start - IMAGE_BASE:end - IMAGE_BASE])
    require(table_hash == manifest["cue_tables"]["sha256"], "audio_game_cue_table_digest")
    raw_hash = sha256_bytes(binary)
    elf_hash = sha256_bytes(bytes(products["elf"]))
    require(manifest["memory_contract"]["image_identity"] == {
        "program_bin_bytes": len(binary), "program_bin_sha256": raw_hash, "program_elf_sha256": elf_hash},
        "audio_game_product_identity:%d:%s:%s" % (len(binary), raw_hash, elf_hash))
    return dict(layout=layout, binary_sha256=raw_hash, elf_sha256=elf_hash, binary_size=len(binary),
                versions=versions, cue_table_address="0x%08x" % start, table_sha256=table_hash)


def verify_audio_product(directory: Path, manifest: dict[str, object],
                         versions: dict[str, str]) -> dict[str, object]:
    return check_audio_products(read_audio_products(directory), manifest, versions)


def run_audio_self_tests(manifest: dict[str, object], source: bytes, linker: bytes, output: Path,
                         versions: dict[str, str], observations: dict[str, object]) -> list[str]:
    # Actual product observations supply endian/map/range controls, never fabricated fixtures.
    tests = builder.run_self_tests(observations)
    products = read_audio_products(output)

    def expect(label: str, code: str, action) -> None:
        try:
            action()
        except AdmissionError as rejected:
            # Product identity refusals append the observed values after the code.
            require(str(rejected) == code or (code == "audio_game_product_identity" and
                                               str(rejected).startswith(code + ":")),
                    "audio_game_wrong_admission_predicate:" + label + ":" + str(rejected))
        else:
            raise AdmissionError("audio_game_mutation_accepted:" + label)
        tests.append("reject_audio_game_" + label)

    def changed(path: tuple[str, ...], value: object) -> dict[str, object]:
        copy = json.loads(json.dumps(manifest))
        target: object = copy
        for name in path[:-1]:
            target = target[name]
        target[path[-1]] = value
        return copy

    original = b" mov #0,r2\n"
    require(source.count(original) == 1, "audio_game_invalid_control_source")
    expect("strip_digest", "audio_game_strip_digest",
           lambda: strip_and_check(source.replace(original, b" mov #1,r2\n")))
    expect("malformed_marker", "audio_game_marker_grammar:malformed_marker",
           lambda: strip_hunks(source.replace(b"/* AUDIO END boot */\n", b" /* AUDIO END boot */\n", 1)))
    expect("product_identity", "audio_game_product_identity",
           lambda: check_audio_products(products, changed(
               ("memory_contract", "image_identity", "program_bin_sha256"), "0" * 64), versions))
    return tests


def strip_and_check(source: bytes) -> None:
    stripped, _ = strip_hunks(source)
    require(sha256_bytes(stripped) == BASELINE_SHA256, "audio_game_strip_digest")
