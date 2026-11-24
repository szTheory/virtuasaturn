#!/usr/bin/env python3
"""Admission of the original SH-2 audio diagnostic (profile 5) for build_sh2_tracer.py.

The builder loads this module only for --fixture audio-diagnostic, which keeps the
builder under its 64 KiB source bound. It never imports the reference oracle: the
waveform parameters below are copied from `oracle.py --print-scenario`, and the table
digest recorded in the manifest is bound to the assembled product bytes.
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
# Measured product identity, recorded in the second bootstrap pass.
AUDIO_PRODUCT_IDENTITY = {
    "program_bin_bytes": 664,
    "program_bin_sha256": "2e00e73187539aafa3b25aa1030f54db252fd2c5027ce80f2b6f088e16354f75",
    "program_elf_sha256": "8090e6b6bbbb13537c50d1d8f4a9f54289c4b0b6d840e7874ac208ca4e321d34",
}
AUDIO_ARCHIVE_SHA256 = "154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff"
AUDIO_RECIPE = {
    "assembler": ["as-new", "--big", "--isa=sh2", "-o", "program.o", "program.s"],
    "linker": ["ld-new", "-EB", "--build-id=none", "-T", "tests/fixtures/sh2-tracer/workram-h.ld",
               "-Map=program.map", "-o", "program.elf", "program.o"],
    "raw_image": ["objcopy", "-O", "binary", "-S", "program.elf", "program.bin"],
    "inspection": ["objdump -h -d", "readelf -h -l -r -s"],
    "offline_reproducibility": ("The builder assembles and links twice in separate output subdirectories "
                                "and requires identical ELF and raw-image digests."),
}
AUDIO_ORACLE_RECORD = {
    "script": "tests/fixtures/audio-diagnostic/oracle.py",
    "vectors": "tests/fixtures/audio-diagnostic/expected-vectors.json",
    "cadence": 512, "label": "synthetic policy",
}
# `oracle.py --print-scenario` waveform record without table_sha256.
AUDIO_WAVEFORM_PARAMS = {
    "generator": "tests/fixtures/audio-diagnostic/oracle.py",
    "order": ["square16", "triangle8"],
    "tables": {
        "square16": {
            "kind": "square",
            "formula": "sample(i) = -a if (2*i)//n == 0 else a, for i in 0..n-1 (negative half first)",
            "n": 128, "a": 8192, "pcm_bits": 16, "sound_ram_offset": "0x0000", "words": 128,
            "packing": "one big-endian two's-complement word per sample",
        },
        "triangle8": {
            "kind": "triangle",
            "formula": ("h = n//2; sample(i) = a - (2*a*abs(i-h))//h, for i in 0..n-1 "
                        "(i=0 gives -a, i=h gives +a; exact because h divides 2*a)"),
            "n": 128, "a": 64, "pcm_bits": 8, "sound_ram_offset": "0x0100", "words": 64,
            "packing": "two two's-complement bytes per word; sample 2k at the even (high) byte",
        },
    },
    "table_words": 192,
}
AUDIO_COPY_ITERATIONS = 192
AUDIO_SYMBOLS = ("_start", "copy_loop", "copy_loop_end", "keyon_store", "audio_code_end",
                 "audio_tables", "audio_tables_end")
AUDIO_MNEMONICS = frozenset(("mov.l", "mov.w", "add", "cmp/eq", "bf", "bra", "nop"))
# mov.w @r2,r0; mov.w r0,@r1; add #2,r1; add #2,r2; cmp/eq r2,r3; bf copy_loop (no delay slot).
AUDIO_COPY_LOOP = (0x6021, 0x2101, 0x7102, 0x7202, 0x3320, 0x8BF9)
AUDIO_MANIFEST_OBJECTS = (("source_identity",), ("toolchain_provenance",),
                          ("toolchain_provenance", "signature_trust"), ("execution_contract",),
                          ("audio_scenario",), ("waveform",), ("oracle",))


def audio_admitted_form(word: int) -> bool:
    """Direct-load decode forms the diagnostic may use (no post-increment, shifts or byte moves)."""
    return ((word & 0xF000) in (0x9000, 0xD000, 0x7000, 0xA000) or
            (word & 0xF00F) in (0x2001, 0x6001, 0x3000) or (word & 0xFF00) == 0x8B00 or word == 0x0009)


def validate_audio_manifest(manifest: dict[str, object], source: bytes, linker: bytes) -> None:
    require(manifest.get("schema_version") == 1 and
            manifest.get("fixture_name") == "original-sh2-audio-diagnostic", "audio_manifest_identity")
    for fields in AUDIO_MANIFEST_OBJECTS:
        target: object = manifest
        for name in fields:
            target = target.get(name) if isinstance(target, dict) else None
        require(isinstance(target, dict), "audio_manifest_not_object:" + ".".join(fields))
    identity = manifest["source_identity"]
    require(identity.get("program") == "tests/fixtures/audio-diagnostic/program.s" and
            identity.get("program_sha256") == sha256_bytes(source), "audio_source_digest_mismatch")
    require(identity.get("linker_script") == "tests/fixtures/sh2-tracer/workram-h.ld" and
            identity.get("linker_script_sha256") == sha256_bytes(linker), "audio_linker_digest_mismatch")
    provenance = manifest["toolchain_provenance"]
    require(provenance.get("version") == EXPECTED_VERSION and
            provenance.get("archive_sha256") == AUDIO_ARCHIVE_SHA256 and
            provenance["signature_trust"].get("local_key_trust") == "unknown",
            "audio_tool_provenance_mismatch")
    observed_tool_hashes(manifest, required=True)
    require(manifest.get("recipe") == AUDIO_RECIPE, "audio_recipe_mismatch")
    require(manifest.get("memory_contract") == {
        "elf_entry": "0x06004000", "image_region_start": "0x06004000",
        "image_capacity_bytes": 65536, "stack_range": ["0x060f0000", "0x06100000"],
        "sound_ram_window": ["0x25a00000", "0x25a80000"],
        "scsp_register_window": ["0x25b00000", "0x25b00ee4"],
        "image_identity": AUDIO_PRODUCT_IDENTITY,
    }, "audio_memory_contract_mismatch")
    execution = manifest["execution_contract"]
    copy = manifest["audio_scenario"].get("copy")
    counts = ("pre_instructions", "copy_iterations", "body_instructions", "post_instructions")
    require(execution.get("executed") == "pending_phase_16" and execution.get("terminal") == "bra_self" and
            execution.get("body_instructions") == 6 and
            execution.get("copy_iterations") == AUDIO_COPY_ITERATIONS and
            all(type(execution.get(name)) is int for name in counts + ("keyon_ordinal",)) and
            execution["keyon_ordinal"] == (execution["pre_instructions"] + AUDIO_COPY_ITERATIONS * 6 +
                                           execution["post_instructions"]) and
            isinstance(copy, dict) and all(copy.get(name) == execution[name] for name in counts),
            "audio_keyon_ordinal_mismatch")
    waveform = manifest["waveform"]
    table_hash = waveform.get("table_sha256")
    require(isinstance(table_hash, str) and re.fullmatch(r"[0-9a-f]{64}", table_hash) is not None and
            {key: value for key, value in waveform.items() if key != "table_sha256"} == AUDIO_WAVEFORM_PARAMS,
            "audio_waveform_record_mismatch")
    oracle = manifest["oracle"]
    require(oracle == AUDIO_ORACLE_RECORD and type(oracle.get("cadence")) is int, "audio_oracle_record_mismatch")


def read_audio_products(directory: Path) -> dict[str, object]:
    return {
        "binary": bounded_read(directory / "program.bin", IMAGE_CAPACITY),
        "elf": bounded_read(directory / "program.elf", 4 * 1024 * 1024),
        "map": bounded_text(directory / "program.map"),
        "readelf": bounded_text(directory / "readelf.txt"),
        "sections": bounded_text(directory / "sections.txt"),
        "listing": bounded_text(directory / "program.lst"),
    }


def audio_pc_literal(binary: bytes, item: dict[str, object]) -> int:
    """Value loaded by an admitted mov.l/mov.w @(disp,PC) instruction (stored low word for mov.w)."""
    word, address = int(item["word"]), int(item["address"])
    if (word & 0xF000) == 0xD000:
        target, size = ((address + 4) & ~3) + (word & 0xFF) * 4, 4
    else:
        require((word & 0xF000) == 0x9000, "audio_write_sequence_mismatch")
        target, size = address + 4 + (word & 0xFF) * 2, 2
    offset = target - IMAGE_BASE
    require(0 <= offset and offset + size <= len(binary), "audio_write_sequence_mismatch")
    return int.from_bytes(binary[offset:offset + size], "big")


def audio_store_sequence(binary: bytes, items: list[dict[str, object]]) -> list[tuple[int, int]]:
    """(address, value) of each mov.l @(d,pc),r1; mov.w @(d,pc),r0; mov.w r0,@r1 triple."""
    require(len(items) % 3 == 0, "audio_write_sequence_mismatch")
    stores = []
    for index in range(0, len(items), 3):
        address, value, store = items[index:index + 3]
        require((int(address["word"]) & 0xFF00) == 0xD100 and (int(value["word"]) & 0xFF00) == 0x9000 and
                store["word"] == 0x2101, "audio_write_sequence_mismatch")
        stores.append((audio_pc_literal(binary, address), audio_pc_literal(binary, value)))
    return stores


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
    addresses = [symbols.get(name) for name in AUDIO_SYMBOLS]
    require(all(type(value) is int for value in addresses) and addresses[0] == IMAGE_BASE and
            all(low < high for low, high in zip(addresses, addresses[1:])) and
            addresses[-1] <= layout["image_end"], "audio_named_symbol_mismatch")
    _, copy_loop, copy_loop_end, keyon_store, code_end, tables, tables_end = (int(a) for a in addresses)
    # Code region only: the literal pools after the terminal nop disassemble as arbitrary words.
    code_stop = code_end + 4
    code = [item for item in builder.parse_listing(str(products["listing"])) if item["address"] < code_stop]
    require([item["address"] for item in code] == list(range(IMAGE_BASE, code_stop, 2)) and
            all(item["mnemonic"] in AUDIO_MNEMONICS and audio_admitted_form(int(item["word"]))
                for item in code) and
            all(binary[int(item["address"]) - IMAGE_BASE:int(item["address"]) - IMAGE_BASE + 2] ==
                int(item["word"]).to_bytes(2, "big") for item in code), "audio_instruction_mismatch")
    by_address = {int(item["address"]): item for item in code}
    words = {address: int(item["word"]) for address, item in by_address.items()}
    require(copy_loop - IMAGE_BASE >= 12, "audio_copy_loop_mismatch")
    setup = [by_address[copy_loop - 6], by_address[copy_loop - 4], by_address[copy_loop - 2]]
    require(copy_loop_end - copy_loop == 2 * len(AUDIO_COPY_LOOP) and
            tuple(words[copy_loop + 2 * index] for index in range(len(AUDIO_COPY_LOOP))) == AUDIO_COPY_LOOP and
            [int(item["word"]) & 0xFF00 for item in setup] == [0xD100, 0xD200, 0xD300] and
            [audio_pc_literal(binary, item) for item in setup] == [0x25A00000, tables, tables_end],
            "audio_copy_loop_mismatch")
    require((tables_end - tables) % 2 == 0 and (tables_end - tables) // 2 == AUDIO_COPY_ITERATIONS,
            "audio_table_size_mismatch")
    execution = manifest["execution_contract"]
    pre = (copy_loop - IMAGE_BASE) // 2
    post = (keyon_store - copy_loop_end) // 2 + 1
    require(pre == execution.get("pre_instructions") and post == execution.get("post_instructions") and
            pre + AUDIO_COPY_ITERATIONS * len(AUDIO_COPY_LOOP) + post == execution.get("keyon_ordinal"),
            "audio_keyon_ordinal_mismatch")
    require((words[keyon_store] & 0xF00F) == 0x2001 and keyon_store + 2 == code_end and
            words[code_end] == 0xAFFE and words[code_end + 2] == 0x0009, "audio_terminal_mismatch")
    stores = audio_store_sequence(binary, [by_address[a] for a in range(IMAGE_BASE, copy_loop - 6, 2)])
    stores += audio_store_sequence(binary, [by_address[a] for a in range(copy_loop_end, keyon_store + 2, 2)])
    try:
        recorded = [(int(str(item["address"]), 16), int(str(item["value"]), 16), item["width"])
                    for item in manifest["audio_scenario"]["writes"]]
    except (KeyError, TypeError, ValueError):
        recorded = []
    require([(address, value, 2) for address, value in stores] == recorded, "audio_write_sequence_mismatch")
    table_hash = sha256_bytes(binary[tables - IMAGE_BASE:tables_end - IMAGE_BASE])
    require(table_hash == manifest["waveform"]["table_sha256"], "audio_table_digest_mismatch")
    raw_hash = sha256_bytes(binary)
    elf_hash = sha256_bytes(bytes(products["elf"]))
    require(manifest["memory_contract"]["image_identity"] == {
        "program_bin_bytes": len(binary), "program_bin_sha256": raw_hash,
        "program_elf_sha256": elf_hash}, "audio_product_identity_mismatch")
    return dict(layout=layout, binary_sha256=raw_hash, elf_sha256=elf_hash, binary_size=len(binary),
                instruction_words=len(code), versions=versions, keyon_ordinal=execution["keyon_ordinal"],
                copy_iterations=AUDIO_COPY_ITERATIONS, register_stores=len(stores), table_sha256=table_hash)


def verify_audio_product(directory: Path, manifest: dict[str, object],
                         versions: dict[str, str]) -> dict[str, object]:
    return check_audio_products(read_audio_products(directory), manifest, versions)


def audio_listing_word(listing: str, address: int, word: int, mnemonic: str) -> str:
    """Replace one listed instruction line (rejection controls only)."""
    pattern = re.compile(r"(?m)^(\s*%x:\s+)[0-9a-fA-F]{2}\s+[0-9a-fA-F]{2}(\s+)[^\n]*$" % address)
    mutated, count = pattern.subn(lambda match: match.group(1) + "%02x %02x" % (word >> 8, word & 0xFF) +
                                  match.group(2) + mnemonic, listing, count=1)
    require(count == 1, "audio_invalid_listing_control")
    return mutated


def run_audio_self_tests(manifest: dict[str, object], source: bytes, linker: bytes, output: Path,
                         versions: dict[str, str], observations: dict[str, object]) -> list[str]:
    # Actual product observations supply endian/map/range controls, never fabricated fixtures.
    tests = builder.run_self_tests(observations)
    products = read_audio_products(output)
    symbols = builder.parse_symbols(str(products["readelf"]))
    copy_loop, keyon_store, code_end = symbols["copy_loop"], symbols["keyon_store"], symbols["audio_code_end"]

    def expect(label: str, code: str, action) -> None:
        try:
            action()
        except AdmissionError as rejected:
            require(str(rejected) == code, "audio_wrong_admission_predicate:" + label + ":" + str(rejected))
        else:
            raise AdmissionError("audio_mutation_accepted:" + label)
        tests.append("reject_" + label)

    def changed(edit) -> dict[str, object]:
        copy = json.loads(json.dumps(manifest))
        edit(copy)
        return copy

    def validate(edit):
        return lambda: validate_audio_manifest(changed(edit), source, linker)

    def check(edit=lambda copy: None, **product_changes):
        return lambda: check_audio_products({**products, **product_changes}, changed(edit), versions)

    def instruction(address: int, word: int, mnemonic: str) -> dict[str, object]:
        binary = bytearray(products["binary"])
        binary[address - IMAGE_BASE:address - IMAGE_BASE + 2] = word.to_bytes(2, "big")
        return {"binary": bytes(binary),
                "listing": audio_listing_word(str(products["listing"]), address, word, mnemonic)}

    def setitem(path: tuple[object, ...], value: object):
        def edit(copy: dict[str, object]) -> None:
            target: object = copy
            for name in path[:-1]:
                target = target[name]
            target[path[-1]] = value
        return edit

    execution = manifest["execution_contract"]
    expect("audio_source_digest_mismatch", "audio_source_digest_mismatch",
           lambda: validate_audio_manifest(manifest, source + b"\n", linker))
    expect("audio_linker_digest_mismatch", "audio_linker_digest_mismatch",
           lambda: validate_audio_manifest(manifest, source, linker + b"\n"))
    expect("audio_manifest_identity", "audio_manifest_identity",
           validate(setitem(("fixture_name",), "original-sh2-vdp1-diagnostic-baseline")))
    expect("audio_tool_provenance_mismatch", "audio_tool_provenance_mismatch",
           validate(setitem(("toolchain_provenance", "signature_trust", "local_key_trust"), "trusted")))
    expect("audio_recipe_mismatch", "audio_recipe_mismatch",
           validate(setitem(("recipe", "assembler"), ["as-new", "--isa=sh2"])))
    expect("audio_memory_contract_mismatch", "audio_memory_contract_mismatch",
           validate(setitem(("memory_contract", "sound_ram_window"), ["0x25a00000", "0x25b00000"])))
    expect("audio_memory_contract_mismatch:image_identity", "audio_memory_contract_mismatch",
           validate(setitem(("memory_contract", "image_identity", "program_bin_sha256"), "0" * 64)))
    expect("audio_keyon_ordinal_mismatch", "audio_keyon_ordinal_mismatch",
           validate(setitem(("execution_contract", "keyon_ordinal"), execution["keyon_ordinal"] + 1)))
    expect("audio_keyon_ordinal_mismatch:scenario_copy", "audio_keyon_ordinal_mismatch",
           validate(setitem(("audio_scenario", "copy", "post_instructions"),
                            execution["post_instructions"] + 1)))
    expect("audio_waveform_record_mismatch", "audio_waveform_record_mismatch",
           validate(setitem(("waveform", "tables", "square16", "a"), 8191)))
    expect("audio_oracle_record_mismatch", "audio_oracle_record_mismatch",
           validate(setitem(("oracle", "cadence"), 513)))

    def shifted_ordinal(copy: dict[str, object]) -> None:
        # Arithmetically consistent manifest that disagrees with the listing recount.
        for target in (copy["execution_contract"], copy["audio_scenario"]["copy"]):
            target["pre_instructions"] += 1
        copy["execution_contract"]["keyon_ordinal"] += 1
    validate_audio_manifest(changed(shifted_ordinal), source, linker)
    expect("audio_keyon_ordinal_mismatch:listing", "audio_keyon_ordinal_mismatch", check(shifted_ordinal))
    expect("audio_table_digest_mismatch", "audio_table_digest_mismatch",
           check(setitem(("waveform", "table_sha256"), "0" * 64)))
    expect("audio_product_identity_mismatch", "audio_product_identity_mismatch",
           check(setitem(("memory_contract", "image_identity", "program_bin_sha256"), "0" * 64)))
    expect("audio_write_sequence_mismatch", "audio_write_sequence_mismatch",
           check(setitem(("audio_scenario", "writes", 17, "value"), "0x0000")))
    expect("audio_named_symbol_mismatch", "audio_named_symbol_mismatch",
           check(readelf=str(products["readelf"]).replace(" keyon_store\n", " keyon_storx\n", 1)))
    expect("audio_instruction_mismatch", "audio_instruction_mismatch",
           check(**instruction(IMAGE_BASE + 2, 0x001B, "sleep")))
    expect("audio_instruction_mismatch:listing_binary", "audio_instruction_mismatch",
           check(listing=audio_listing_word(str(products["listing"]), IMAGE_BASE + 4, 0x2201, "mov.w")))
    expect("audio_copy_loop_mismatch", "audio_copy_loop_mismatch",
           check(**instruction(copy_loop + 8, 0x3230, "cmp/eq")))
    expect("audio_terminal_mismatch", "audio_terminal_mismatch",
           check(**instruction(code_end, 0xAFFD, "bra")))
    expect("audio_terminal_mismatch:keyon_store", "audio_terminal_mismatch",
           check(**instruction(keyon_store, 0x6101, "mov.w")))
    for fields in AUDIO_MANIFEST_OBJECTS:
        field = ".".join(fields)
        for value in (None, [], "not an object", 1, True):
            expect("audio_manifest_not_object:" + field, "audio_manifest_not_object:" + field,
                   validate(setitem(fields, value)))
            tests.pop()
        tests.append("reject_audio_manifest_not_object:" + field)
    raw = json.dumps(manifest)
    for field, wrong, correct in (("schema_version", 0, 1), ("local_key_trust", "trusted", "unknown"),
                                  ("keyon_ordinal", execution["keyon_ordinal"] + 1, execution["keyon_ordinal"])):
        token = json.dumps(field) + ": " + json.dumps(correct)
        for value in (wrong, correct):
            duplicate = raw.replace(token, json.dumps(field) + ": " + json.dumps(value) + ", " + token, 1)
            # A last-value-wins reader would admit both contradictory and repeated values.
            require(duplicate != raw and json.loads(duplicate) == manifest,
                    "audio_invalid_duplicate_control:" + field)
            expect("manifest_duplicate_json_key:" + field, "manifest_duplicate_json_key",
                   lambda: parse_manifest(duplicate.encode("utf-8")))
            tests.pop()
        tests.append("reject_manifest_duplicate_json_key:" + field)
    return tests
