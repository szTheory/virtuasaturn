#!/usr/bin/env python3
"""Admission of the audible four-cell game fork (profile 5) for build_sh2_tracer.py.

The builder loads this module only for --fixture audio-four-cell-game (audio_admission
picks it for audio-* names ending in "game"), which keeps the builder under its 64 KiB
source bound. The fork is the v1.2 four-cell graphics game plus five inserted AUDIO
hunks. The strip rule removes each hunk, markers included, and requires the remaining
bytes to hash to the v1.2 program digest, which proves every original line is present,
unchanged and in order; it does not prove the inserted code leaves game state alone.
The hunk pins (SHA-256 of each hunk body, markers excluded, in the manifest's
audio_hunks) and the hunk lint bound only the inserted code's form and register
destinations: code hunks hold only the admitted direct-load mnemonics and the v1.2
immediate/write_word macros, none writing r2 or r8-r15; the tables hunk holds only
labels, alignment, data directives and comments. The lint does not check memory
stores, branch targets, PR or T, or which of r0-r7 are live at the hook points. That
the game state is unchanged is shown at runtime by the contract runner, which compares
the fork with v1.2 (semantic words 0-6, frame ids, video and work totals).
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
# v1.2 manifest.json bytes; the v1.2 program fixture stays byte-identical, so any
# change other than the project-wide Apache-2.0 license text is drift.
BASELINE_MANIFEST_SHA256 = "0646849b6b40e93683b15bf5e5a3e942df5a8cd4fa5d458b3b6589fb17647dc3"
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
MANIFEST_OBJECTS = (("source_identity",), ("audio_hunks",), ("audio_hunks", "sha256"), ("toolchain_provenance",),
                    ("toolchain_provenance", "signature_trust"), ("memory_contract",),
                    ("memory_contract", "image_identity"), ("cue_tables",), ("oracle",))

# Hunk lint grammar. Operands are compared with all whitespace removed; anything that does not
# fully match an admitted form is refused (fail closed), so ';' statement separators, '!' or
# trailing comments and unadmitted addressing modes never pass. Lowercase only.
REFUSED_DESTINATIONS = frozenset(["r2"] + ["r%d" % number for number in range(8, 16)])
_REG = r"r(?:1[0-5]|[0-9])"
_NUM = r"-?(?:0x[0-9a-f]+|[0-9]+)"
_LABEL = r"(?:\.L_[A-Za-z0-9_]+|[0-9]+[bf])"
_VALUE = r"(?:0x[0-9a-f]+|[0-9]+|[A-Za-z_][A-Za-z0-9_]*)"
_DEST = "(?P<d>" + _REG + ")"
_MOVE = ("#" + _NUM + "," + _DEST, _REG + "," + _DEST)
_COMPARE = (_REG + "," + _REG,)
_ACCESS = (_REG + ",@" + _REG, "@" + _REG + "," + _DEST)
_PC_LOAD = (_LABEL + "," + _DEST, r"@\(" + _NUM + r",pc\)," + _DEST)
HUNK_FORMS = {name: tuple(re.compile(form) for form in forms) for name, forms in {
    "mov": _MOVE, "add": _MOVE, "cmp/eq": _COMPARE, "cmp/ge": _COMPARE, "tst": ("#" + _NUM + ",r0",),
    "bt": (_LABEL,), "bf": (_LABEL,), "bra": (_LABEL,), "bsr": (_LABEL,), "jsr": ("@" + _REG,),
    "rts": ("",), "sleep": ("",), "nop": ("",),
    "mov.b": _ACCESS, "mov.w": _ACCESS + _PC_LOAD, "mov.l": _ACCESS + _PC_LOAD,
    # v1.2 macros: immediate writes its first operand; write_word writes r1 and r0 only.
    "immediate": (_DEST + "," + _VALUE,), "write_word": (_VALUE + "," + _VALUE,),
}.items()}
DATA_DIRECTIVES = frozenset((".word", ".short", ".long"))
DATA_OPERANDS = re.compile(r"(?:0x[0-9a-f]+|[0-9]+)(?:,(?:0x[0-9a-f]+|[0-9]+))*")
ALIGNMENT = re.compile(r"[0-9]+")
COMMENT = re.compile(r"/\*(?:(?!\*/).)*\*/")
LABEL_DEFINITION = re.compile(r"\.?[A-Za-z_][A-Za-z0-9_]*:")


def parse_hunks(source: bytes) -> tuple[bytes, list[str], dict[str, list[tuple[int, bytes]]]]:
    """(source without AUDIO hunks, hunk names in file order, {name: [(line number, body line)]})."""
    kept: list[bytes] = []
    names: list[str] = []
    bodies: dict[str, list[tuple[int, bytes]]] = {}
    current: str | None = None
    for number, line in enumerate(source.splitlines(keepends=True), 1):
        text = line.rstrip(b"\r\n")
        match = MARKER.fullmatch(text)
        if match is None:
            # A near-miss marker (indented, trailing text, other spacing) would hide a hunk.
            require(b"AUDIO BEGIN" not in text and b"AUDIO END" not in text,
                    "audio_game_marker_grammar:malformed_marker")
            if current is None:
                kept.append(line)
            else:
                bodies[current].append((number, line))
            continue
        name = match.group(2).decode("ascii")
        if match.group(1) == b"BEGIN":
            require(current is None, "audio_game_marker_grammar:nested")
            require(name in HUNK_ORDER, "audio_game_marker_grammar:unknown_name")
            require(name not in names, "audio_game_marker_grammar:duplicate_name")
            current = name
            names.append(name)
            bodies[name] = []
        else:
            require(current is not None and name == current, "audio_game_marker_grammar:stray_end")
            current = None
    require(current is None, "audio_game_marker_grammar:unclosed")
    require(tuple(names) == HUNK_ORDER, "audio_game_marker_grammar:order")
    return b"".join(kept), names, bodies


def hunk_digests(bodies: dict[str, list[tuple[int, bytes]]]) -> dict[str, str]:
    return {name: sha256_bytes(b"".join(line for _, line in bodies[name])) for name in HUNK_ORDER}


def lint_hunk(name: str, body: list[tuple[int, bytes]]) -> None:
    """Refuse any body line outside the admitted grammar or writing a game-state register."""
    for number, raw in body:
        where = "%s:%d" % (name, number)
        try:
            line = raw.rstrip(b"\r\n").decode("ascii").strip()
        except UnicodeDecodeError as error:
            raise AdmissionError("audio_game_hunk_mnemonic:" + where) from error
        if not line or COMMENT.fullmatch(line) or LABEL_DEFINITION.fullmatch(line):
            continue
        parts = line.split(None, 1)
        operation, operands = parts[0], "".join(parts[1].split()) if len(parts) > 1 else ""
        if operation == ".balign":
            require(ALIGNMENT.fullmatch(operands) is not None, "audio_game_hunk_mnemonic:" + where)
        elif name == "tables":
            require(operation in DATA_DIRECTIVES and DATA_OPERANDS.fullmatch(operands) is not None,
                    "audio_game_hunk_mnemonic:" + where)
        else:
            match = next((found for found in (form.fullmatch(operands) for form in HUNK_FORMS.get(operation, ()))
                          if found is not None), None)
            require(match is not None, "audio_game_hunk_mnemonic:" + where)
            require(match.groupdict().get("d") not in REFUSED_DESTINATIONS, "audio_game_hunk_register:" + where)


def check_hunks(manifest: dict[str, object], source: bytes) -> None:
    """Strip rule, then the manifest hunk pins, then the hunk lint."""
    stripped, _, bodies = parse_hunks(source)
    identity = manifest["source_identity"]
    require(sha256_bytes(stripped) == BASELINE_SHA256 and identity.get("stripped_sha256") == BASELINE_SHA256 and
            identity.get("hunks") == list(HUNK_ORDER), "audio_game_strip_digest")
    record = manifest["audio_hunks"]
    pins = record["sha256"]
    require(set(record) == {"rule", "sha256"} and isinstance(record["rule"], str) and list(pins) == list(HUNK_ORDER),
            "audio_game_hunk_digest:record")
    for name, digest in hunk_digests(bodies).items():
        require(pins[name] == digest, "audio_game_hunk_digest:" + name)
    for name in HUNK_ORDER:
        lint_hunk(name, bodies[name])


def check_baseline(identity: dict[str, object], baseline: bytes, baseline_manifest: bytes) -> None:
    """The v1.2 program.s and manifest are byte-identical to the pinned digests."""
    require(sha256_bytes(baseline) == BASELINE_SHA256 and sha256_bytes(baseline_manifest) == BASELINE_MANIFEST_SHA256,
            "audio_game_baseline_drift")
    baseline_identity = parse_manifest(baseline_manifest).get("source_identity")
    require(identity.get("baseline_program") == BASELINE_PROGRAM and
            identity.get("baseline_manifest") == BASELINE_MANIFEST and isinstance(baseline_identity, dict) and
            baseline_identity.get("program") == BASELINE_PROGRAM and
            baseline_identity.get("program_sha256") == BASELINE_SHA256, "audio_game_baseline_drift")


def same(value: object, expected: object) -> bool:
    """Equality that also requires equal types at every level, so true or 1.0 never stands in for 1."""
    if type(value) is not type(expected):
        return False
    if isinstance(expected, dict):
        return value.keys() == expected.keys() and all(same(value[key], expected[key]) for key in expected)
    if isinstance(expected, list):
        return len(value) == len(expected) and all(same(item, want) for item, want in zip(value, expected))
    return value == expected


def validate_audio_manifest(manifest: dict[str, object], source: bytes, linker: bytes) -> None:
    require(same(manifest.get("schema_version"), 1) and manifest.get("fixture_name") == FIXTURE_NAME,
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
    check_hunks(manifest, source)
    check_baseline(identity, bounded_read(ROOT / BASELINE_PROGRAM, builder.INPUT_LIMIT),
                   bounded_read(ROOT / BASELINE_MANIFEST, builder.INPUT_LIMIT))
    provenance = manifest["toolchain_provenance"]
    require(provenance.get("version") == EXPECTED_VERSION and provenance.get("archive_sha256") == ARCHIVE_SHA256
            and provenance["signature_trust"].get("local_key_trust") == "unknown", "audio_game_tool_provenance")
    observed_tool_hashes(manifest, required=True)
    require(manifest.get("recipe") == RECIPE, "audio_game_recipe")
    memory = manifest["memory_contract"]
    product = memory["image_identity"]
    require(same({key: value for key, value in memory.items() if key != "image_identity"}, MEMORY_CONTRACT) and
            set(product) == {"program_bin_bytes", "program_bin_sha256", "program_elf_sha256"} and
            type(product["program_bin_bytes"]) is int and 0 < product["program_bin_bytes"] <= IMAGE_CAPACITY and
            all(isinstance(product[key], str) and re.fullmatch(r"[0-9a-f]{64}", product[key]) is not None
                for key in ("program_bin_sha256", "program_elf_sha256")), "audio_game_memory_contract")
    tables = manifest["cue_tables"]
    require(isinstance(tables.get("sha256"), str) and re.fullmatch(r"[0-9a-f]{64}", tables["sha256"]) is not None and
            same({key: value for key, value in tables.items() if key != "sha256"}, CUE_TABLE_RECORD),
            "audio_game_cue_table_record")
    require(same(manifest["oracle"], ORACLE_RECORD), "audio_game_oracle_record")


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
    """One named in-memory rejection control per admission check, in a fixed order; each must
    raise exactly its AdmissionError code. No tracked file is written."""
    # Actual product observations supply endian/map/range controls, never fabricated fixtures.
    tests = builder.run_self_tests(observations)
    products = read_audio_products(output)
    baseline = bounded_read(ROOT / BASELINE_PROGRAM, builder.INPUT_LIMIT)
    baseline_manifest = bounded_read(ROOT / BASELINE_MANIFEST, builder.INPUT_LIMIT)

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
        tests.append(label)

    def changed(path: tuple[str, ...], value: object, remove: bool = False) -> dict[str, object]:
        copy = json.loads(json.dumps(manifest))
        target: object = copy
        for name in path[:-1]:
            target = target[name]
        if remove:
            del target[path[-1]]
        else:
            target[path[-1]] = value
        return copy

    def validate(copy: dict[str, object]):
        return lambda: validate_audio_manifest(copy, source, linker)

    def edit(old: bytes, new: bytes) -> bytes:
        # Every source control edits one exact, unique span of the real fork.
        require(source.count(old) == 1, "audio_game_invalid_control_source")
        return source.replace(old, new)

    def validate_source(mutated: bytes, repin: bool = False):
        """The mutated source with its program digest (and, for lint controls, its hunk pins) updated."""
        copy = changed(("source_identity", "program_sha256"), sha256_bytes(mutated))
        if repin:
            copy["audio_hunks"]["sha256"] = hunk_digests(parse_hunks(mutated)[2])
        return lambda: validate_audio_manifest(copy, mutated, linker)

    def marker(kind: bytes, name: bytes) -> bytes:
        return b"/* AUDIO " + kind + b" " + name + b" */\n"

    def renamed(mutated: bytes, old: bytes, new: bytes) -> bytes:
        for kind in (b"BEGIN", b"END"):
            require(mutated.count(marker(kind, old)) == 1, "audio_game_invalid_control_source")
            mutated = mutated.replace(marker(kind, old), marker(kind, new))
        return mutated

    # Manifest identity, object shape and the two input digests.
    expect("reject_audio_game_manifest_identity", "audio_game_manifest_identity",
           validate(changed(("fixture_name",), "original-four-cell-graphics")))
    # Equal value, wrong type: JSON true or 352.0 never stands in for an integer field.
    expect("reject_audio_game_manifest_identity_bool", "audio_game_manifest_identity",
           validate(changed(("schema_version",), True)))
    expect("reject_audio_game_manifest_not_object", "audio_game_manifest_not_object:cue_tables",
           validate(changed(("cue_tables",), None)))
    expect("reject_audio_game_source_digest", "audio_game_source_digest",
           lambda: validate_audio_manifest(manifest, source + b"\n", linker))
    expect("reject_audio_game_linker_digest", "audio_game_linker_digest",
           lambda: validate_audio_manifest(manifest, source, linker + b"\n"))
    # Strip rule and marker grammar (only whole anchored AUDIO marker lines open or close a hunk).
    expect("reject_audio_game_strip_digest", "audio_game_strip_digest",
           validate_source(edit(b"\n mov #0,r2\n", b"\n mov #1,r2\n")))
    generated = b"/* BEGIN GENERATED audio cue tables: tests/fixtures/audio-four-cell-game/oracle.py */\n"
    tables_begin = marker(b"BEGIN", b"tables")
    moved = edit(generated, b"")
    require(moved.count(tables_begin) == 1, "audio_game_invalid_control_source")
    expect("reject_audio_game_generated_outside_hunk", "audio_game_strip_digest",
           validate_source(moved.replace(tables_begin, generated + tables_begin)))
    expect("reject_audio_game_marker_unclosed", "audio_game_marker_grammar:unclosed",
           validate_source(edit(marker(b"END", b"tables"), b"")))
    expect("reject_audio_game_marker_nested", "audio_game_marker_grammar:nested",
           validate_source(edit(marker(b"BEGIN", b"boot"), marker(b"BEGIN", b"boot") + marker(b"BEGIN", b"cues"))))
    expect("reject_audio_game_marker_stray_end", "audio_game_marker_grammar:stray_end",
           validate_source(edit(marker(b"END", b"boot"), marker(b"END", b"boot") * 2)))
    expect("reject_audio_game_marker_unknown_name", "audio_game_marker_grammar:unknown_name",
           validate_source(renamed(source, b"cues", b"music")))
    expect("reject_audio_game_marker_duplicate_name", "audio_game_marker_grammar:duplicate_name",
           validate_source(renamed(source, b"hook-collect", b"hook-replay")))
    expect("reject_audio_game_marker_order", "audio_game_marker_grammar:order", validate_source(
        renamed(renamed(renamed(source, b"hook-replay", b"swap"), b"hook-collect", b"hook-replay"),
                b"swap", b"hook-collect")))
    expect("reject_audio_game_malformed_marker", "audio_game_marker_grammar:malformed_marker",
           validate_source(edit(marker(b"END", b"boot"), b" " + marker(b"END", b"boot"))))
    expect("reject_audio_game_malformed_marker_trailing", "audio_game_marker_grammar:malformed_marker",
           validate_source(edit(marker(b"END", b"boot"), b"/* AUDIO END boot */ /* x */\n")))
    # Hunk pins: a changed body is caught even though the strip rule removes it.
    cues_end = marker(b"END", b"cues")
    expect("reject_audio_game_hunk_digest", "audio_game_hunk_digest:cues",
           validate_source(edit(cues_end, b" nop\n" + cues_end)))
    pins = dict(manifest["audio_hunks"]["sha256"], extra="0" * 64)
    expect("reject_audio_game_hunk_digest_record", "audio_game_hunk_digest:record",
           validate(changed(("audio_hunks", "sha256"), pins)))
    # Hunk lint, with pins updated so the lint alone refuses (code hunks: admitted forms only, no
    # data words; tables: data only; destinations r2 and r8-r15 refused).
    for label, end, line, kind in (
            ("reject_audio_game_hunk_mnemonic", cues_end, b" shll r0", "mnemonic:cues"),
            ("reject_audio_game_hunk_mnemonic_data_word", cues_end, b" .word 0xe800", "mnemonic:cues"),
            ("reject_audio_game_hunk_mnemonic_tables", marker(b"END", b"tables"), b" nop", "mnemonic:tables"),
            ("reject_audio_game_hunk_mnemonic_comment", cues_end, b"/* a */ mov #0,r8 /* b */", "mnemonic:cues"),
            ("reject_audio_game_hunk_register", marker(b"END", b"hook-collect"), b" mov #0,r8",
             "register:hook-collect"),
            ("reject_audio_game_hunk_register_macro", marker(b"END", b"boot"), b" immediate r2,0", "register:boot"),
            ("reject_audio_game_hunk_register_load", cues_end, b" mov.w @r1,r15", "register:cues")):
        mutated = edit(end, line + b"\n" + end)
        # The inserted line takes the END marker's 1-based line number.
        number = source.count(b"\n", 0, source.index(end)) + 1
        expect(label, "audio_game_hunk_%s:%d" % (kind, number), validate_source(mutated, repin=True))
    # The v1.2 baseline program and manifest bytes.
    identity = manifest["source_identity"]
    expect("reject_audio_game_baseline_program_drift", "audio_game_baseline_drift",
           lambda: check_baseline(identity, baseline + b"\n", baseline_manifest))
    expect("reject_audio_game_baseline_manifest_drift", "audio_game_baseline_drift",
           lambda: check_baseline(identity, baseline, baseline_manifest + b"\n"))
    # Toolchain provenance, required tool hashes, recipe, memory contract and records.
    expect("reject_audio_game_tool_provenance", "audio_game_tool_provenance",
           validate(changed(("toolchain_provenance", "signature_trust", "local_key_trust"), "trusted")))
    expect("reject_audio_game_tool_hash_missing", "manifest_local_tool_hashes_invalid",
           validate(changed(("toolchain_provenance", "local_executable_sha256", "gas/as-new"), None, remove=True)))
    expect("reject_audio_game_recipe", "audio_game_recipe",
           validate(changed(("recipe", "assembler"), ["as-new", "--isa=sh2"])))
    expect("reject_audio_game_memory_contract", "audio_game_memory_contract",
           validate(changed(("memory_contract", "cue_record"), "0x06020424")))
    expect("reject_audio_game_memory_contract_float", "audio_game_memory_contract",
           validate(changed(("memory_contract", "image_capacity_bytes"), 65536.0)))
    expect("reject_audio_game_cue_table_record", "audio_game_cue_table_record",
           validate(changed(("cue_tables", "words"), 353)))
    expect("reject_audio_game_cue_table_record_float", "audio_game_cue_table_record",
           validate(changed(("cue_tables", "words"), 352.0)))
    expect("reject_audio_game_oracle_record", "audio_game_oracle_record", validate(changed(("oracle", "cadence"), 513)))
    # Assembled products: cue-table bounds and digest, image identity.
    # The audio_cue_tables_end symbol line alone moves 2 bytes; the layout symbols are untouched.
    end_symbol = re.compile(r"(?m)^(\s*[0-9]+: )([0-9a-fA-F]{8})( .* audio_cue_tables_end)$")
    readelf = str(products["readelf"])
    require(len(end_symbol.findall(readelf)) == 1, "audio_game_invalid_control_source")
    shifted = end_symbol.sub(lambda found: found.group(1) + "%08x" % (int(found.group(2), 16) + 2) + found.group(3),
                             readelf)
    expect("reject_audio_game_cue_table_bounds", "audio_game_cue_table_bounds",
           lambda: check_audio_products({**products, "readelf": shifted}, manifest, versions))
    expect("reject_audio_game_cue_table_digest", "audio_game_cue_table_digest",
           lambda: check_audio_products(products, changed(("cue_tables", "sha256"), "0" * 64), versions))
    expect("reject_audio_game_product_identity", "audio_game_product_identity",
           lambda: check_audio_products(products, changed(
               ("memory_contract", "image_identity", "program_bin_sha256"), "0" * 64), versions))
    return tests
