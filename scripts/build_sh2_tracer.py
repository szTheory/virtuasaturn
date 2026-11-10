#!/usr/bin/env python3
"""Build and admit the original bounded SH-2 tracer with pinned local tools."""

from __future__ import annotations

import argparse
import hashlib
import io
import json
import os
from pathlib import Path
import re
import selectors
import signal
import subprocess
import sys
import time
import unittest

sys.dont_write_bytecode = True

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "tests/fixtures/sh2-tracer"
MANIFEST_PATH = SCRIPT / "manifest.json"
DEFAULT_TOOL_ROOT = ROOT / "build/research-sh2-toolchain/work/sh-elf"
EXPECTED_VERSION = "2.47.20260726"
IMAGE_BASE = 0x06004000
IMAGE_CAPACITY = 0x00010000
STACK_BASE = 0x060F0000
STACK_TOP = 0x06100000
RESULT_BASE = 0x06020000
RESULT_END = 0x06020044
DIRECT_RAM_BASE = 0x06000000
DIRECT_RAM_END = 0x06100000
SUBPROCESS_TIMEOUT_SECONDS = 15.0
SUBPROCESS_OUTPUT_LIMIT = 1024 * 1024
INPUT_LIMIT = 64 * 1024
TEXT_LIMIT = 1024 * 1024
TOOLS = {
    "assembler": Path("gas/as-new"),
    "linker": Path("ld/ld-new"),
    "objcopy": Path("binutils/objcopy"),
    "objdump": Path("binutils/objdump"),
    "readelf": Path("binutils/readelf"),
}
EXPECTED_RESULTS = {
    0x06020000: 0x00000080,
    0x06020008: 0xFFFFFFFF,
    0x06020010: 0xFFFFFF80,
    0x06020018: 0x12345678,
    0x0602001C: 0x12345678,
    0x06020020: 0x0000002A,
    0x06020024: 0x00000002,
    0x06020028: 0x00000005,
    0x0602002C: 0x0000002A,
    0x06020030: 0x00000007,
    0x06020034: 0x00000009,
    0x06020038: 0x00000017,
    0x0602003C: 0x0000000B,
    0x06020040: 0xFFFFFF80,
}


class AdmissionError(RuntimeError):
    """A bounded build or admission check did not meet its contract."""


def require(condition: bool, code: str) -> None:
    if not condition:
        raise AdmissionError(code)


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def bounded_read(path: Path, limit: int) -> bytes:
    try:
        size = path.stat().st_size
    except OSError as error:
        raise AdmissionError("missing_output:" + path.name) from error
    require(size <= limit, "file_size_limit:" + path.name)
    try:
        data = path.read_bytes()
    except OSError as error:
        raise AdmissionError("read_failed:" + path.name) from error
    require(len(data) == size and len(data) <= limit, "file_read_bound:" + path.name)
    return data


def bounded_text(path: Path, limit: int = TEXT_LIMIT) -> str:
    try:
        return bounded_read(path, limit).decode("utf-8", errors="strict")
    except UnicodeDecodeError as error:
        raise AdmissionError("non_utf8_output:" + path.name) from error


def kill_process_group(process: subprocess.Popen[bytes]) -> None:
    try:
        if os.name == "posix":
            os.killpg(process.pid, signal.SIGKILL)
        else:
            process.kill()
    except ProcessLookupError:
        pass
    except OSError:
        try:
            process.kill()
        except OSError:
            pass


def run_bounded(argv: list[str], *, timeout: float = SUBPROCESS_TIMEOUT_SECONDS) -> tuple[bytes, bytes]:
    """Run one local tool while bounding wall time, descendants and captured output."""
    try:
        process = subprocess.Popen(
            argv,
            cwd=ROOT,
            stdin=subprocess.DEVNULL,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            env={**os.environ, "LC_ALL": "C"},
            start_new_session=(os.name == "posix"),
        )
    except FileNotFoundError as error:
        raise AdmissionError("missing_gnu_tool:" + Path(argv[0]).name) from error
    except OSError as error:
        raise AdmissionError("tool_start_failed:" + Path(argv[0]).name) from error

    assert process.stdout is not None and process.stderr is not None
    selector = selectors.DefaultSelector()
    outputs = {"stdout": bytearray(), "stderr": bytearray()}
    streams = ((process.stdout, "stdout"), (process.stderr, "stderr"))
    for stream, name in streams:
        os.set_blocking(stream.fileno(), False)
        selector.register(stream, selectors.EVENT_READ, name)
    started = time.monotonic()
    try:
        while selector.get_map():
            remaining = timeout - (time.monotonic() - started)
            if remaining <= 0:
                kill_process_group(process)
                process.wait(timeout=2.0)
                raise AdmissionError("tool_timeout:" + Path(argv[0]).name)
            events = selector.select(min(remaining, 0.25))
            for key, _ in events:
                stream = key.fileobj
                name = key.data
                try:
                    chunk = os.read(stream.fileno(), 8192)
                except BlockingIOError:
                    continue
                if not chunk:
                    selector.unregister(stream)
                    stream.close()
                    continue
                outputs[name].extend(chunk)
                total = len(outputs["stdout"]) + len(outputs["stderr"])
                if total > SUBPROCESS_OUTPUT_LIMIT:
                    kill_process_group(process)
                    process.wait(timeout=2.0)
                    raise AdmissionError("tool_output_limit:" + Path(argv[0]).name)
        remaining = timeout - (time.monotonic() - started)
        if remaining <= 0:
            kill_process_group(process)
            process.wait(timeout=2.0)
            raise AdmissionError("tool_timeout:" + Path(argv[0]).name)
        try:
            status = process.wait(timeout=remaining)
        except subprocess.TimeoutExpired as error:
            kill_process_group(process)
            process.wait(timeout=2.0)
            raise AdmissionError("tool_timeout:" + Path(argv[0]).name) from error
        require(status == 0, "tool_failed:" + Path(argv[0]).name)
        return bytes(outputs["stdout"]), bytes(outputs["stderr"])
    finally:
        selector.close()
        for stream, _ in streams:
            if not stream.closed:
                stream.close()
        if process.poll() is None:
            kill_process_group(process)
            try:
                process.wait(timeout=2.0)
            except subprocess.TimeoutExpired:
                pass


def tool_paths(tool_root: Path) -> dict[str, Path]:
    root = tool_root.resolve()
    return {name: root / relative for name, relative in TOOLS.items()}


def validate_tool_version(tool_name: str, version_output: str) -> bool:
    if tool_name not in TOOLS:
        return False
    match = re.search(r"(?:GNU\s+)?(?:assembler|linker|objcopy|objdump|readelf).*?\b([0-9]+(?:\.[0-9]+){2})\b",
                      version_output, re.IGNORECASE | re.DOTALL)
    if match is None:
        match = re.search(r"\b([0-9]+(?:\.[0-9]+){2})\b", version_output)
    return match is not None and match.group(1) == EXPECTED_VERSION


def inspect_tools(paths: dict[str, Path]) -> dict[str, str]:
    versions: dict[str, str] = {}
    for name, path in paths.items():
        if not path.is_file():
            raise AdmissionError("missing_gnu_tool:" + name)
        stdout, stderr = run_bounded([str(path), "--version"])
        version_text = (stdout + b"\n" + stderr).decode("utf-8", errors="replace")
        require(validate_tool_version(name, version_text), "wrong_gnu_tool_version:" + name)
        match = re.search(r"\b([0-9]+(?:\.[0-9]+){2})\b", version_text)
        assert match is not None
        versions[name] = match.group(1)
    return versions


def parse_header(text: str) -> dict[str, object]:
    class_match = re.search(r"(?m)^\s*Class:\s*(.+?)\s*$", text)
    data_match = re.search(r"(?m)^\s*Data:\s*(.+?)\s*$", text)
    machine_match = re.search(r"(?m)^\s*Machine:\s*(.+?)\s*$", text)
    flags_match = re.search(r"(?m)^\s*Flags:\s*0x([0-9a-fA-F]+),\s*(.+?)\s*$", text)
    entry_match = re.search(r"(?m)^\s*Entry point address:\s*0x([0-9a-fA-F]+)\s*$", text)
    require(all((class_match, data_match, machine_match, flags_match, entry_match)), "elf_header_incomplete")
    assert class_match and data_match and machine_match and flags_match and entry_match
    return {
        "class": class_match.group(1),
        "data": data_match.group(1),
        "machine": machine_match.group(1),
        "flags_value": int(flags_match.group(1), 16),
        "flags_name": flags_match.group(2),
        "entry": int(entry_match.group(1), 16),
    }


def validate_header(text: str, expected_entry: int = IMAGE_BASE) -> dict[str, object]:
    header = parse_header(text)
    require(header["class"] == "ELF32", "elf_class_not_32")
    require(header["data"] == "2's complement, big endian", "elf_not_big_endian")
    require(header["machine"] == "Renesas / SuperH SH", "elf_machine_not_superh")
    require(header["flags_value"] == 0x2 and header["flags_name"] == "sh2", "elf_flags_not_sh2")
    require(header["entry"] == expected_entry, "elf_entry_mismatch")
    return header


def parse_map(text: str) -> dict[str, object]:
    memory_match = re.search(
        r"(?m)^WRAMH\s+(0x[0-9a-fA-F]+)\s+(0x[0-9a-fA-F]+)\s+\w+\s*$", text
    )
    require(memory_match is not None, "map_wramh_missing")
    assert memory_match is not None
    symbols: dict[str, int] = {}
    symbol_pattern = re.compile(r"(?m)^\s*(0x[0-9a-fA-F]+)\s+(__[A-Za-z0-9_]+)\s*=")
    for match in symbol_pattern.finditer(text):
        symbols[match.group(2)] = int(match.group(1), 16)
    text_match = re.search(
        r"(?m)^\.text\s+(0x[0-9a-fA-F]+)\s+(0x[0-9a-fA-F]+)\s*$", text
    )
    assertions = [int(value, 16) for value in re.findall(r"(?m)^\s*0x([0-9a-fA-F]+)\s+ASSERT\s", text)]
    return {
        "memory_origin": int(memory_match.group(1), 16),
        "memory_length": int(memory_match.group(2), 16),
        "symbols": symbols,
        "text": (int(text_match.group(1), 16), int(text_match.group(2), 16)) if text_match else None,
        "assertions": assertions,
    }


def parse_layout(map_text: str, raw_size: int) -> dict[str, int]:
    parsed = parse_map(map_text)
    symbols = parsed["symbols"]
    assert isinstance(symbols, dict)
    required_symbols = {
        "__image_start", "__image_end", "__result_base", "__result_end", "__stack_base", "__stack_top"
    }
    require(required_symbols <= symbols.keys(), "map_required_symbols_missing")
    text_section = parsed["text"]
    require(text_section is not None, "map_text_section_missing")
    assert isinstance(text_section, tuple)
    return {
        "image_start": symbols["__image_start"],
        "image_end": symbols["__image_end"],
        "text_start": text_section[0],
        "text_size": text_section[1],
        "result_base": symbols["__result_base"],
        "result_end": symbols["__result_end"],
        "stack_base": symbols["__stack_base"],
        "stack_top": symbols["__stack_top"],
        "memory_origin": int(parsed["memory_origin"]),
        "memory_length": int(parsed["memory_length"]),
        "raw_size": raw_size,
        "assertion_count": len(parsed["assertions"]),
        "assertion_failures": sum(value != 1 for value in parsed["assertions"]),
    }


def validate_layout(layout: dict[str, int]) -> None:
    require(layout["memory_origin"] == IMAGE_BASE, "map_memory_origin_mismatch")
    require(layout["memory_length"] == IMAGE_CAPACITY, "map_memory_length_mismatch")
    require(layout["image_start"] == IMAGE_BASE and layout["text_start"] == IMAGE_BASE,
            "map_image_start_mismatch")
    require(layout["image_end"] > layout["image_start"], "map_empty_image")
    require(layout["image_end"] - layout["image_start"] == layout["raw_size"], "map_raw_span_mismatch")
    require(layout["text_size"] == layout["raw_size"], "map_text_size_mismatch")
    require(layout["raw_size"] <= IMAGE_CAPACITY, "image_over_64k_cap")
    require(layout["image_end"] <= IMAGE_BASE + IMAGE_CAPACITY, "image_outside_selected_region")
    require(layout["image_end"] <= STACK_BASE, "image_overlaps_stack")
    require(layout["result_base"] == RESULT_BASE and layout["result_end"] == RESULT_END,
            "map_result_range_mismatch")
    require(DIRECT_RAM_BASE <= layout["result_base"] < layout["result_end"] <= DIRECT_RAM_END,
            "result_range_outside_direct_ram")
    require(layout["stack_base"] == STACK_BASE and layout["stack_top"] == STACK_TOP,
            "map_stack_range_mismatch")
    require(layout["stack_top"] - layout["stack_base"] == IMAGE_CAPACITY, "stack_not_64k")
    require(layout["assertion_count"] >= 8 and layout["assertion_failures"] == 0,
            "linker_assertion_failed")


def parse_symbols(readelf_text: str) -> dict[str, int]:
    symbols: dict[str, int] = {}
    for line in readelf_text.splitlines():
        parts = line.split()
        if len(parts) >= 8 and re.fullmatch(r"[0-9]+:", parts[0]) and re.fullmatch(r"[0-9a-fA-F]{8}", parts[1]):
            symbols[parts[-1]] = int(parts[1], 16)
    return symbols


def validate_readelf_symbols(readelf_text: str, layout: dict[str, int]) -> dict[str, int]:
    symbols = parse_symbols(readelf_text)
    expected = {
        "__image_start": layout["image_start"],
        "__image_end": layout["image_end"],
        "__result_base": layout["result_base"],
        "__result_end": layout["result_end"],
        "__stack_base": layout["stack_base"],
        "__stack_top": layout["stack_top"],
    }
    for name, value in expected.items():
        require(symbols.get(name) == value, "elf_symbol_mismatch:" + name)
    return symbols


def parse_sections(objdump_sections: str) -> list[tuple[str, int, int, int]]:
    sections: list[tuple[str, int, int, int]] = []
    for line in objdump_sections.splitlines():
        match = re.match(
            r"^\s*[0-9]+\s+(\S+)\s+([0-9a-fA-F]+)\s+([0-9a-fA-F]+)\s+([0-9a-fA-F]+)\s+",
            line,
        )
        if match:
            sections.append((match.group(1), int(match.group(2), 16), int(match.group(3), 16),
                             int(match.group(4), 16)))
    return sections


def validate_sections(objdump_sections: str, layout: dict[str, int]) -> list[tuple[str, int, int, int]]:
    sections = parse_sections(objdump_sections)
    loaded = [section for section in sections if section[1] > 0]
    require(len(loaded) == 1 and loaded[0][0] == ".text", "elf_nontext_load_section")
    text = loaded[0]
    require(text[1] == layout["raw_size"] and text[2] == IMAGE_BASE and text[3] == IMAGE_BASE,
            "elf_text_section_mismatch")
    return sections


def validate_load_segment(readelf_text: str, raw_size: int) -> None:
    rows = []
    in_program_headers = False
    for line in readelf_text.splitlines():
        if line.startswith("Program Headers:"):
            in_program_headers = True
            continue
        if line.startswith(" Section to Segment mapping"):
            in_program_headers = False
        if in_program_headers and re.match(r"^\s*LOAD\s", line):
            parts = line.split()
            if len(parts) >= 6:
                rows.append((int(parts[2], 16), int(parts[3], 16), int(parts[4], 16)))
    require(len(rows) == 1, "elf_load_segment_count")
    virtual, physical, file_size = rows[0]
    require(virtual == IMAGE_BASE and physical == IMAGE_BASE and file_size == raw_size,
            "elf_load_segment_mismatch")
    require("There are no relocations in this file." in readelf_text, "elf_has_relocations")


def parse_listing(listing: str) -> list[dict[str, object]]:
    instructions: list[dict[str, object]] = []
    pattern = re.compile(
        r"^\s*([0-9a-fA-F]+):\s+([0-9a-fA-F]{2})\s+([0-9a-fA-F]{2})\s+"
        r"([A-Za-z][A-Za-z0-9./]*)\s*(.*?)\s*$"
    )
    for line in listing.splitlines():
        match = pattern.match(line)
        if match:
            instructions.append({
                "address": int(match.group(1), 16),
                "word": int(match.group(2) + match.group(3), 16),
                "mnemonic": match.group(4).lower(),
                "operands": re.sub(r"\s+", "", match.group(5).lower()),
            })
    require(instructions, "listing_has_no_instruction_words")
    return instructions


def validate_golden_opcodes(listing: str, manifest: dict[str, object]) -> list[dict[str, object]]:
    instructions = parse_listing(listing)
    golden = manifest.get("golden_opcodes")
    require(isinstance(golden, list) and len(golden) >= 20, "manifest_golden_opcodes_missing")
    for expected in golden:
        require(isinstance(expected, dict), "manifest_golden_opcode_invalid")
        word = int(str(expected["word"]), 16)
        mnemonic = str(expected["mnemonic"]).lower()
        require(any(i["word"] == word and i["mnemonic"] == mnemonic for i in instructions),
                "golden_opcode_missing:" + str(expected.get("form", "unknown")))
    delay_slots = manifest.get("delay_slot_oracles")
    require(isinstance(delay_slots, list) and len(delay_slots) == 5, "manifest_delay_slot_oracles_missing")
    for pair in delay_slots:
        branch_word = int(str(pair["branch_word"]), 16)
        slot_word = int(str(pair["slot_word"]), 16)
        branch_mnemonic = str(pair["branch_mnemonic"]).lower()
        slot_mnemonic = str(pair["slot_mnemonic"]).lower()
        require(any(
            branch["word"] == branch_word and branch["mnemonic"] == branch_mnemonic and
            any(slot["address"] == branch["address"] + 2 and slot["word"] == slot_word and
                slot["mnemonic"] == slot_mnemonic for slot in instructions)
            for branch in instructions
        ), "delay_slot_opcode_pair_missing:" + str(pair["label"]))
    conditional = [i for i in instructions if i["mnemonic"] in ("bt", "bf")]
    require(sum(i["mnemonic"] == "bt" for i in conditional) >= 3, "listing_bt_coverage_missing")
    require(sum(i["mnemonic"] == "bf" for i in conditional) >= 3, "listing_bf_coverage_missing")
    return instructions


def validate_literal_bytes(binary: bytes, manifest: dict[str, object]) -> None:
    words = manifest.get("literal_words")
    require(isinstance(words, list) and len(words) == 2, "manifest_literal_words_missing")
    for word in words:
        address = int(str(word["address"]), 16)
        expected = bytes.fromhex(str(word["bytes"]))
        offset = address - IMAGE_BASE
        require(offset >= 0 and offset + len(expected) <= len(binary), "literal_outside_image")
        require(binary[offset:offset + len(expected)] == expected, "literal_bytes_mismatch")


def validate_manifest(manifest: dict[str, object], source: bytes, linker: bytes) -> None:
    require(manifest.get("schema_version") == 1, "manifest_schema_unsupported")
    identity = manifest.get("source_identity")
    require(isinstance(identity, dict), "manifest_source_identity_missing")
    require(identity.get("program_sha256") == sha256_bytes(source), "manifest_source_digest_mismatch")
    require(identity.get("linker_script_sha256") == sha256_bytes(linker), "manifest_linker_digest_mismatch")
    require(manifest.get("expected_entry") == "0x06004000", "manifest_entry_mismatch")
    results = manifest.get("expected_results")
    require(isinstance(results, list), "manifest_expected_results_missing")
    parsed_results = {int(str(item["address"]), 16): int(str(item["value"]), 16) for item in results}
    require(parsed_results == EXPECTED_RESULTS, "manifest_result_oracle_mismatch")
    provenance = manifest.get("toolchain_provenance")
    require(isinstance(provenance, dict), "manifest_tool_provenance_missing")
    require(provenance.get("version") == EXPECTED_VERSION, "manifest_tool_version_mismatch")
    require(provenance.get("archive_sha256") == "154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff",
            "manifest_tool_archive_digest_mismatch")
    trust = provenance.get("signature_trust")
    require(isinstance(trust, dict) and trust.get("local_key_trust") == "unknown",
            "manifest_signature_trust_limit_missing")


def verify_product(directory: Path, manifest: dict[str, object], versions: dict[str, str]) -> dict[str, object]:
    binary = bounded_read(directory / "program.bin", IMAGE_CAPACITY)
    listing = bounded_text(directory / "program.lst")
    map_text = bounded_text(directory / "program.map")
    readelf_text = bounded_text(directory / "readelf.txt")
    section_text = bounded_text(directory / "sections.txt")
    layout = parse_layout(map_text, len(binary))
    validate_layout(layout)
    validate_header(readelf_text)
    validate_readelf_symbols(readelf_text, layout)
    validate_sections(section_text, layout)
    validate_load_segment(readelf_text, len(binary))
    instructions = validate_golden_opcodes(listing, manifest)
    validate_literal_bytes(binary, manifest)
    memory_contract = manifest.get("memory_contract")
    require(isinstance(memory_contract, dict), "manifest_memory_contract_missing")
    artifact_ids = memory_contract.get("image_identity")
    require(isinstance(artifact_ids, dict), "manifest_artifact_identity_missing")
    require(artifact_ids.get("program_bin_bytes") == len(binary), "manifest_raw_image_size_mismatch")
    raw_hash = sha256_bytes(binary)
    elf_hash = sha256_bytes(bounded_read(directory / "program.elf", 4 * 1024 * 1024))
    require(artifact_ids.get("program_bin_sha256") == raw_hash, "manifest_raw_image_digest_mismatch")
    require(artifact_ids.get("program_elf_sha256") == elf_hash, "manifest_elf_digest_mismatch")
    return {
        "layout": layout,
        "binary_sha256": raw_hash,
        "elf_sha256": elf_hash,
        "binary_size": len(binary),
        "instruction_words": len(instructions),
        "versions": versions,
    }


def build_once(directory: Path, paths: dict[str, Path]) -> None:
    directory.mkdir(parents=True, exist_ok=True)
    source = SCRIPT / "program.s"
    linker = SCRIPT / "workram-h.ld"
    # Argument arrays avoid shell interpretation and keep all product paths in the chosen output.
    run_bounded([
        str(paths["assembler"]), "--big", "--isa=sh2", "-o", str(directory / "program.o"), str(source)
    ])
    run_bounded([
        str(paths["linker"]), "-EB", "--build-id=none", "-T", str(linker),
        "-Map=" + str(directory / "program.map"), "-o", str(directory / "program.elf"),
        str(directory / "program.o"),
    ])
    run_bounded([
        str(paths["objcopy"]), "-O", "binary", "-S", str(directory / "program.elf"),
        str(directory / "program.bin"),
    ])
    listing, _ = run_bounded([str(paths["objdump"]), "-d", str(directory / "program.elf")])
    sections, _ = run_bounded([str(paths["objdump"]), "-h", str(directory / "program.elf")])
    readelf, _ = run_bounded([
        str(paths["readelf"]), "-h", "-l", "-r", "-s", str(directory / "program.elf")
    ])
    for name, content in (("program.lst", listing), ("sections.txt", sections), ("readelf.txt", readelf)):
        require(len(content) <= TEXT_LIMIT, "tool_output_file_limit:" + name)
        (directory / name).write_bytes(content)


ACTIVE_OBSERVATIONS: dict[str, object] = {}


class AdmissionSelfTests(unittest.TestCase):
    def test_rejects_wrong_tool_identity(self) -> None:
        self.assertFalse(validate_tool_version("assembler", "GNU assembler 2.46.1"))

    def test_rejects_mutated_elf_header(self) -> None:
        header = str(ACTIVE_OBSERVATIONS["readelf"])
        corrupted = header.replace("2's complement, big endian", "2's complement, little endian", 1)
        self.assertNotEqual(header, corrupted)
        with self.assertRaises(AdmissionError):
            validate_header(corrupted)

    def test_rejects_mutated_linker_map(self) -> None:
        map_text = str(ACTIVE_OBSERVATIONS["map"])
        mutated = re.sub(
            r"(?m)^(\s*)0x06004000(\s+__image_start\s*=)",
            r"\g<1>0x06005000\2",
            map_text,
            count=1,
        )
        self.assertNotEqual(map_text, mutated)
        layout = parse_layout(mutated, int(ACTIVE_OBSERVATIONS["raw_size"]))
        with self.assertRaises(AdmissionError):
            validate_layout(layout)

    def test_rejects_mutated_image_bounds(self) -> None:
        layout = dict(ACTIVE_OBSERVATIONS["layout"])
        layout["image_end"] = layout["stack_base"] + 1
        with self.assertRaises(AdmissionError):
            validate_layout(layout)


def run_self_tests(observations: dict[str, object]) -> list[str]:
    ACTIVE_OBSERVATIONS.clear()
    ACTIVE_OBSERVATIONS.update(observations)
    stream = io.StringIO()
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(AdmissionSelfTests)
    result = unittest.TextTestRunner(stream=stream, verbosity=2).run(suite)
    if not result.wasSuccessful():
        raise AdmissionError("admission_self_test_failed")
    return [
        "test_rejects_wrong_tool_identity",
        "test_rejects_mutated_elf_header",
        "test_rejects_mutated_linker_map",
        "test_rejects_mutated_image_bounds",
    ]


def source_bootstrap_note() -> str:
    return ("Use only the explicit local bootstrap recipe in "
            ".planning/phases/06-direct-load-profile-and-sh-2-tracer/06-TOOLS-RESEARCH.md; "
            "this builder never downloads, installs, or selects a fallback assembler.")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", required=True, help="directory for all generated tool outputs")
    parser.add_argument("--verify", action="store_true", help="verify map, ELF, listing, raw span and reproducibility")
    parser.add_argument("--self-test", action="store_true", help="run negative admission tests on actual observations")
    parser.add_argument("--tool-root", help="explicit GNU sh-elf tool build root (default: pinned local tree)")
    args = parser.parse_args(argv)
    if args.self_test and not args.verify:
        parser.error("--self-test requires --verify")

    output = Path(args.output_dir)
    if not output.is_absolute():
        output = ROOT / output
    output = output.resolve()
    if output == ROOT or output in ROOT.parents:
        parser.error("--output-dir must not be the project root or an ancestor")
    tool_root = Path(args.tool_root) if args.tool_root else DEFAULT_TOOL_ROOT
    paths = tool_paths(tool_root)
    try:
        source = bounded_read(SCRIPT / "program.s", INPUT_LIMIT)
        linker = bounded_read(SCRIPT / "workram-h.ld", INPUT_LIMIT)
        manifest_bytes = bounded_read(MANIFEST_PATH, INPUT_LIMIT)
        manifest = json.loads(manifest_bytes.decode("utf-8", errors="strict"))
        require(isinstance(manifest, dict), "manifest_not_object")
        validate_manifest(manifest, source, linker)
        versions = inspect_tools(paths)
        build_once(output, paths)
        first = verify_product(output, manifest, versions) if args.verify else None
        repeat_summary: dict[str, object] | None = None
        if args.verify:
            repeat_dir = output / "repeat"
            build_once(repeat_dir, paths)
            repeat_summary = verify_product(repeat_dir, manifest, versions)
            require(first is not None and first["binary_sha256"] == repeat_summary["binary_sha256"],
                    "raw_image_not_reproducible")
            require(first["elf_sha256"] == repeat_summary["elf_sha256"], "elf_not_reproducible")
        self_tests: list[str] = []
        if args.self_test:
            assert first is not None
            self_tests = run_self_tests({
                "layout": first["layout"],
                "map": bounded_text(output / "program.map"),
                "readelf": bounded_text(output / "readelf.txt"),
                "raw_size": first["binary_size"],
            })
        evidence: dict[str, object] = {
            "schema_version": 1,
            "status": "admitted" if args.verify else "built_not_admitted",
            "tool_versions": versions,
            "tool_root": "explicit --tool-root" if args.tool_root else "build/research-sh2-toolchain/work/sh-elf",
            "source_sha256": sha256_bytes(source),
            "linker_script_sha256": sha256_bytes(linker),
            "primary": first,
            "repeat": repeat_summary,
            "negative_admission_tests": self_tests,
            "limits": {
                "subprocess_seconds_each": SUBPROCESS_TIMEOUT_SECONDS,
                "subprocess_output_bytes_total_each": SUBPROCESS_OUTPUT_LIMIT,
                "raw_image_bytes": IMAGE_CAPACITY,
                "map_listing_readelf_bytes_each": TEXT_LIMIT,
            },
        }
        (output / "build-evidence.json").write_text(json.dumps(evidence, indent=2) + "\n", encoding="utf-8")
        print("SH-2 tracer " + str(evidence["status"]) + "; evidence written under --output-dir")
        if first:
            print("image: " + str(first["binary_size"]) + " bytes; SHA256 " + str(first["binary_sha256"]))
            print("ELF: SHA256 " + str(first["elf_sha256"]))
            print("entry and image span: 0x06004000..0x%08x" % int(first["layout"]["image_end"]))
        if args.self_test:
            print("negative admission controls: " + str(len(self_tests)) + " passed")
        return 0
    except (AdmissionError, OSError, json.JSONDecodeError, UnicodeDecodeError) as error:
        if str(error).startswith("missing_gnu_tool:"):
            detail = str(error) + "; " + source_bootstrap_note()
        else:
            detail = str(error)
        print("SH-2 tracer admission failed: " + detail, file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
