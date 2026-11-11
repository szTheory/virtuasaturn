#!/usr/bin/env python3
"""Build and admit original bounded SH-2 fixtures with identified local tools."""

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
import stat
import subprocess
import sys
import tempfile
import time
import unittest

sys.dont_write_bytecode = True

ROOT = Path(__file__).resolve().parents[1]
FIXTURE_SPECS = {
    "original-four-cell-graphics": {
        "directory": ROOT / "tests/fixtures/original-four-cell-graphics",
        "linker": ROOT / "tests/fixtures/sh2-tracer/workram-h.ld",
    },
    "vdp1-diagnostic": {
        "directory": ROOT / "tests/fixtures/vdp1-diagnostic",
        "linker": ROOT / "tests/fixtures/sh2-tracer/workram-h.ld",
    },
    "original-game": {
        "directory": ROOT / "tests/fixtures/original-game",
        "linker": ROOT / "tests/fixtures/sh2-tracer/workram-h.ld",
    },
    "smpc-pad": {
        "directory": ROOT / "tests/fixtures/smpc-pad",
        "linker": ROOT / "tests/fixtures/sh2-tracer/workram-h.ld",
    },
    "sh2-tracer": {
        "directory": ROOT / "tests/fixtures/sh2-tracer",
        "linker": ROOT / "tests/fixtures/sh2-tracer/workram-h.ld",
    },
    "vdp2-frame": {
        "directory": ROOT / "tests/fixtures/vdp2-frame",
        "linker": ROOT / "tests/fixtures/sh2-tracer/workram-h.ld",
    },
}
SCRIPT = FIXTURE_SPECS["sh2-tracer"]["directory"]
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
TOOL_EXECUTABLE_LIMIT = 64 * 1024 * 1024
TOOL_ADMISSION_POLICY = (
    "Expected version and declared source/recipe; verification checks emitted image/ELF "
    "identities, opcodes, maps and repeat-build reproducibility. Selected executable "
    "hashes are measurements compared with historical local observations, not portable "
    "admission gates or authenticated proof of source/archive identity."
)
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
VDP2_REGISTER_TUPLE = {
    "tvmd": "0x8000", "ramctl": "0x0000", "cyca0l": "0x44ef", "cyca0u": "0xffff",
    "bgon": "0x0101", "chctla": "0x0032", "mpofn": "0x0000", "prina": "0x0001",
    "scroll_words": "zero at 0x70, 0x72, 0x74, and 0x76",
    "x_increment_16_16": "0x00010000", "y_increment_16_16": "0x00010000",
}
VDP2_EXPECTED_PIXELS = [
    {"x": 0, "y": 0, "source_address": "0x05e00000", "rgb555": "0x001f",
     "bytes": "001f", "visible": True, "meaning": "red; first visible pixel"},
    {"x": 1, "y": 0, "source_address": "0x05e00002", "rgb555": "0x03e0",
     "bytes": "03e0", "visible": True, "meaning": "green; adjacent visible pixel"},
    {"x": 0, "y": 1, "source_address": "0x05e00400", "rgb555": "0x7c00",
     "bytes": "7c00", "visible": True, "meaning": "blue; adjacent backing row"},
    {"x": 0, "y": 223, "source_address": "0x05e37c00", "rgb555": "0x03ff",
     "bytes": "03ff", "visible": True, "meaning": "yellow; first pixel on last visible row"},
    {"x": 319, "y": 223, "source_address": "0x05e37e7e", "rgb555": "0x7fff",
     "bytes": "7fff", "visible": True, "meaning": "white; last visible pixel"},
    {"x": 320, "y": 0, "source_address": "0x05e00280", "rgb555": "0x7c1f",
     "bytes": "7c1f", "visible": False, "meaning": "magenta horizontal crop sentinel"},
    {"x": 0, "y": 224, "source_address": "0x05e38000", "rgb555": "0x7fe0",
     "bytes": "7fe0", "visible": False, "meaning": "cyan vertical crop sentinel"},
]
VDP2_GOLDEN_OPCODES = ((0x2101, "mov.w"), (0x2102, "mov.l"), (0x3323, "cmp/ge"),
                       (0x8bfa, "bf"), (0xaffe, "bra"), (0x0009, "nop"))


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


def parse_manifest(data: bytes) -> dict[str, object]:
    def pairs(items: list[tuple[str, object]]) -> dict[str, object]:
        result = {}
        for key, value in items:
            require(key not in result, "manifest_duplicate_json_key")
            result[key] = value
        return result

    manifest = json.loads(data.decode("utf-8", errors="strict"), object_pairs_hook=pairs)
    require(isinstance(manifest, dict), "manifest_not_object")
    return manifest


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


def observed_tool_hashes(manifest: dict[str, object], *, required: bool = False) -> dict[str, str] | None:
    provenance = manifest.get("toolchain_provenance")
    require(isinstance(provenance, dict), "manifest_tool_provenance_missing")
    hashes = provenance.get("local_executable_sha256")
    if hashes is None and not required:
        return None
    require(isinstance(hashes, dict) and set(hashes) == {str(path) for path in TOOLS.values()} and
            all(isinstance(value, str) and re.fullmatch(r"[0-9a-f]{64}", value)
                for value in hashes.values()), "manifest_local_tool_hashes_invalid")
    return hashes


def tool_file_identity(path: Path, name: str) -> dict[str, object]:
    """Measure a bounded regular file before execution; do not emit host paths."""
    try:
        descriptor = os.open(path, os.O_RDONLY | getattr(os, "O_NONBLOCK", 0))
        with os.fdopen(descriptor, "rb") as stream:
            before = os.fstat(stream.fileno())
            require(stat.S_ISREG(before.st_mode), "tool_not_regular_file:" + name)
            require(0 < before.st_size <= TOOL_EXECUTABLE_LIMIT, "tool_size_limit:" + name)
            digest = hashlib.sha256()
            size = 0
            while True:
                chunk = stream.read(min(65536, TOOL_EXECUTABLE_LIMIT + 1 - size))
                if not chunk:
                    break
                size += len(chunk)
                require(size <= TOOL_EXECUTABLE_LIMIT, "tool_size_limit:" + name)
                digest.update(chunk)
            after = os.fstat(stream.fileno())
            require(size == before.st_size == after.st_size and
                    before.st_mtime_ns == after.st_mtime_ns and
                    before.st_ctime_ns == after.st_ctime_ns, "tool_changed_during_read:" + name)
    except OSError as error:
        raise AdmissionError("tool_identity_read_failed:" + name) from error
    return {"relative_path": str(TOOLS[name]), "size_bytes": size, "sha256": digest.hexdigest()}


def inspect_tools(paths: dict[str, Path], observed: dict[str, str] | None = None
                  ) -> tuple[dict[str, str], dict[str, dict[str, object]]]:
    versions: dict[str, str] = {}
    identities: dict[str, dict[str, object]] = {}
    # Measure every selected executable before invoking any selected tool.
    for name, path in paths.items():
        if not path.exists():
            raise AdmissionError("missing_gnu_tool:" + name)
        identity = tool_file_identity(path, name)
        identity["matches_observed_local"] = (
            identity["sha256"] == observed[str(TOOLS[name])] if observed is not None else None
        )
        identities[name] = identity
    for name, path in paths.items():
        stdout, stderr = run_bounded([str(path), "--version"])
        version_text = (stdout + b"\n" + stderr).decode("utf-8", errors="replace")
        require(validate_tool_version(name, version_text), "wrong_gnu_tool_version:" + name)
        match = re.search(r"\b([0-9]+(?:\.[0-9]+){2})\b", version_text)
        assert match is not None
        versions[name] = match.group(1)
    return versions, identities


def local_profile_comparison(identities: dict[str, dict[str, object]]) -> str:
    matches = [identity["matches_observed_local"] for identity in identities.values()]
    if all(match is None for match in matches):
        return "not_recorded"
    return "exact_match" if all(match is True for match in matches) else "different_selected_identity"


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


def validate_tracer_manifest(manifest: dict[str, object], source: bytes, linker: bytes) -> None:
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


def validate_vdp2_manifest(manifest: dict[str, object], source: bytes, linker: bytes) -> None:
    require(manifest.get("schema_version") == 1, "manifest_schema_unsupported")
    require(manifest.get("fixture_name") == "original-sh2-vdp2-nbg0-frame-contract",
            "vdp2_fixture_name_mismatch")
    identity = manifest.get("source_identity")
    require(isinstance(identity, dict), "manifest_source_identity_missing")
    require(identity.get("program") == "tests/fixtures/vdp2-frame/program.s" and
            identity.get("program_sha256") == sha256_bytes(source), "manifest_source_digest_mismatch")
    require(identity.get("linker_script") == "tests/fixtures/sh2-tracer/workram-h.ld" and
            identity.get("linker_script_sha256") == sha256_bytes(linker), "manifest_linker_digest_mismatch")
    provenance = manifest.get("toolchain_provenance")
    require(isinstance(provenance, dict) and provenance.get("version") == EXPECTED_VERSION and
            provenance.get("archive_sha256") ==
            "154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff",
            "manifest_tool_provenance_mismatch")
    trust = provenance.get("signature_trust")
    require(isinstance(trust, dict) and trust.get("local_key_trust") == "unknown",
            "manifest_signature_trust_limit_missing")
    memory = manifest.get("memory_contract")
    require(isinstance(memory, dict), "vdp2_memory_contract_missing")
    require(memory.get("elf_entry") == "0x06004000" and
            memory.get("image_region_start") == "0x06004000" and
            memory.get("image_capacity_bytes") == IMAGE_CAPACITY and
            memory.get("direct_workram_h_canonical") == ["0x06000000", "0x060fffff"] and
            memory.get("direct_workram_h_cache_through_alias") == ["0x26000000", "0x260fffff"] and
            memory.get("vdp2_vram_canonical") == ["0x05e00000", "0x05e3ffff"] and
            memory.get("vdp2_registers_canonical") == ["0x05f80000", "0x05f800ff"] and
            memory.get("completion_marker") == {"address": "0x06020100", "value": "0x56535031"} and
            memory.get("stack_range") == ["0x060f0000", "0x06100000"] and
            memory.get("stack_bytes") == IMAGE_CAPACITY, "vdp2_memory_contract_mismatch")
    execution = manifest.get("execution_contract")
    require(isinstance(execution, dict) and
            execution.get("max_total_attempted_dispatches") == 2_000_000 and
            execution.get("max_per_advance_dispatches") == 4096 and
            "display is off" in str(execution.get("guest_behavior")) and
            "completion marker" in str(execution.get("guest_behavior")),
            "vdp2_execution_bound_mismatch")
    require(manifest.get("vdp2_configuration") == VDP2_REGISTER_TUPLE,
            "vdp2_register_tuple_mismatch")
    output = manifest.get("expected_output")
    require(isinstance(output, dict) and
            output.get("format") ==
            "RGB555 big-endian bytes; B[14:10], G[9:5], R[4:0], bit 15 cleared" and
            output.get("visible_crop") == {
                "width": 320, "height": 224,
                "source_stride_bytes": 1024, "output_stride_bytes": 640,
            } and output.get("pixels") == VDP2_EXPECTED_PIXELS,
            "vdp2_literal_pixel_oracle_mismatch")
    artifact = memory.get("image_identity")
    require(isinstance(artifact, dict) and artifact.get("program_bin_bytes") == 308 and
            artifact.get("program_bin_sha256") ==
            "4be6123e77e1be957a0d383820275c948fe3f74b4f4eb84471a171f7218c7719" and
            artifact.get("program_elf_sha256") ==
            "2ccb089dbe7554c6878b3dcc9cd4ede8f0ccd38d0ac8cc058d8f5b8a61fe8c05",
            "vdp2_fixture_identity_mismatch")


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
    layout = parse_layout(bounded_text(directory / "program.map"), len(binary))
    validate_layout(layout)
    header = bounded_text(directory / "readelf.txt")
    validate_header(header)
    symbols = validate_readelf_symbols(header, layout)
    require(symbols.get("baseline_end") == 0x06004096 and
            symbols.get("diagnostic_commands") == 0x06004160 and
            symbols.get("diagnostic_patterns") == 0x060041e0 and
            symbols.get("drawing_start") == 0x06004230 and
            symbols.get("drawing_code_end") == 0x06004d88, "vdp1_named_symbol_mismatch")
    drawing = [item for item in parse_listing(bounded_text(directory / "program.lst"))
               if 0x06004230 <= item["address"] < 0x06004d88]
    for opcode in (0x6012, 0x2102, 0x6011, 0x2101, 0x72ff, 0x3230, 0x001b):
        require(any(item["word"] == opcode for item in drawing), "vdp1_drawing_opcode_missing")
    require(binary[0xd86:0xd88] == bytes.fromhex("001b"), "vdp1_drawing_terminal_sleep")
    validate_sections(bounded_text(directory / "sections.txt"), layout)
    validate_load_segment(header, len(binary))
    instructions = [item for item in parse_listing(bounded_text(directory / "program.lst"))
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


def validate_manifest(manifest: dict[str, object], source: bytes, linker: bytes,
                      fixture: str = "sh2-tracer") -> None:
    if fixture == "vdp1-diagnostic":
        validate_vdp1_manifest(manifest, source, linker)
    elif fixture == "sh2-tracer":
        validate_tracer_manifest(manifest, source, linker)
    elif fixture == "vdp2-frame":
        validate_vdp2_manifest(manifest, source, linker)
    elif fixture == "smpc-pad":
        validate_smpc_manifest(manifest, source, linker)
    elif fixture == "original-four-cell-graphics":
        validate_graphics_game_manifest(manifest, source, linker)
    elif fixture == "original-game":
        validate_game_manifest(manifest, source, linker)
    else:
        raise AdmissionError("unsupported_fixture")


def validate_graphics_game_manifest(manifest: dict[str, object], source: bytes, linker: bytes) -> None:
    require(manifest.get("schema_version") == 1 and
            manifest.get("fixture_name") == "original-four-cell-graphics", "graphics_game_identity")
    identity = manifest.get("source_identity")
    require(isinstance(identity, dict) and identity.get("program") ==
            "tests/fixtures/original-four-cell-graphics/program.s" and
            identity.get("program_sha256") == sha256_bytes(source) and
            identity.get("linker_script") == "tests/fixtures/sh2-tracer/workram-h.ld" and
            identity.get("linker_script_sha256") == sha256_bytes(linker), "graphics_game_source_identity")
    provenance = manifest.get("toolchain_provenance")
    require(isinstance(provenance, dict) and provenance.get("version") == EXPECTED_VERSION and
            provenance.get("archive_sha256") ==
            "154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff", "graphics_game_tool_identity")
    observed_tool_hashes(manifest, required=True)
    memory = manifest.get("memory_contract")
    require(isinstance(memory, dict), "graphics_game_memory")
    product = memory.get("image_identity")
    require(isinstance(product, dict) and set(product) == {
        "program_bin_bytes", "program_bin_sha256", "program_elf_sha256"} and
        type(product.get("program_bin_bytes")) is int and 0 < product["program_bin_bytes"] <= IMAGE_CAPACITY and
        all(isinstance(product.get(key), str) and re.fullmatch(r"[0-9a-f]{64}",product[key])
            for key in ("program_bin_sha256","program_elf_sha256")), "graphics_game_product_fields")
    require(manifest.get("expected_output") == {"initial": [1,0,0,0], "won": [3,13,3,1],
            "colors": [0,31744,32767,1023,1057,992]}, "graphics_game_oracle")
    require(manifest.get("vdp2_configuration") == VDP2_REGISTER_TUPLE, "graphics_game_tuple")
    require(manifest.get("execution_contract") == {
        "fixed_input_start":2097152, "input_step_ticks":524288, "schedule_checkpoints":49,
        "max_total_ticks":27787264, "max_per_advance_dispatches":4096,
        "erase_wait_iterations":23894, "composition_wait_iterations":23894,
        "wait_loop_instructions":3, "erase_pixels":71680, "composition_pixels":71680},
        "graphics_game_timing")
    record = manifest.get("semantic_record")
    require(isinstance(record, dict) and record.get("base") == "0x06020400" and
            record.get("initial") == [0x56534747,1,1,0,0,0,0,1], "graphics_game_record")
    observed = manifest.get("observed_measurements")
    require(isinstance(observed, dict) and all(type(v) is int for v in observed.values()) and
            observed == {"readiness_tick":499712, "initial_cpu":499712, "initial_units":145672,
                "final_cpu":27787264, "final_units":2186448, "max_action_latency":151552,
                "first_erase":356352, "first_composition":430080, "first_changed":499712,
                "final_frame_id":15}, "graphics_game_measurements")
    require(manifest.get("recipe") == {
        "assembler":["as-new","--big","--isa=sh2","-o","program.o","program.s"],
        "linker":["ld-new","-EB","--build-id=none","-T","tests/fixtures/sh2-tracer/workram-h.ld",
                  "-Map=program.map","-o","program.elf","program.o"],
        "raw_image":["objcopy","-O","binary","-S","program.elf","program.bin"],
        "inspection":["objdump -h -d","readelf -h -l -r -s"],
        "offline_reproducibility":"The builder assembles and links twice in separate output subdirectories and requires identical ELF and raw-image digests."
    }, "graphics_game_recipe")


def validate_game_manifest(manifest: dict[str, object], source: bytes, linker: bytes) -> None:
    identity = manifest["source_identity"]
    require(manifest["schema_version"] == 1 and manifest["fixture_name"] == "original-four-cell-game", "game_manifest_identity")
    require(identity["program"] == "tests/fixtures/original-game/program.s" and
            identity["program_sha256"] == sha256_bytes(source) and
            identity["linker_script_sha256"] == sha256_bytes(linker), "game_source_identity")
    provenance = manifest["toolchain_provenance"]
    require(provenance["version"] == EXPECTED_VERSION and provenance["archive_sha256"] ==
            "154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff", "game_tool_identity")
    observed_tool_hashes(manifest, required=True)
    require(manifest["expected_output"] == {"initial": [1,0,0,0], "won": [3,13,3,1],
            "colors": [0,31744,32767,1023,1057,992]}, "game_oracle_mismatch")
    require(manifest["vdp2_configuration"] == VDP2_REGISTER_TUPLE, "game_vdp2_tuple")


def validate_smpc_manifest(manifest: dict[str, object], source: bytes, linker: bytes) -> None:
    identity = manifest["source_identity"]
    require(manifest["schema_version"] == 1 and manifest["fixture_name"] == "original-sh2-smpc-pad", "smpc_manifest_identity")
    require(identity["program"] == "tests/fixtures/smpc-pad/program.s" and
            identity["program_sha256"] == sha256_bytes(source) and
            identity["linker_script_sha256"] == sha256_bytes(linker), "smpc_source_identity")
    provenance = manifest["toolchain_provenance"]
    require(provenance["version"] == EXPECTED_VERSION and provenance["archive_sha256"] ==
            "154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff", "smpc_tool_identity")
    require(manifest["expected_output"] == {"report": [0,204,241,2,255,255],
            "pixels": {"idle": "0000", "press": "03e0", "hold": "03ff", "release": "7c00"}}, "smpc_oracle_mismatch")
    require(manifest["command"] == {"sf": 1,"ireg": [0,202,240],"comreg": 16}, "smpc_command_mismatch")


def validate_vdp2_golden_opcodes(listing: str) -> list[dict[str, object]]:
    instructions = parse_listing(listing)
    for word, mnemonic in VDP2_GOLDEN_OPCODES:
        require(any(item["word"] == word and item["mnemonic"] == mnemonic for item in instructions),
                "vdp2_golden_opcode_missing:" + format(word, "04x"))
    return instructions


def verify_vdp2_product(directory: Path, manifest: dict[str, object],
                        versions: dict[str, str]) -> dict[str, object]:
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
    instructions = validate_vdp2_golden_opcodes(listing)
    identity = manifest["memory_contract"]["image_identity"]
    require(identity["program_bin_bytes"] == len(binary), "vdp2_image_length_mismatch")
    raw_hash = sha256_bytes(binary)
    elf_hash = sha256_bytes(bounded_read(directory / "program.elf", 4 * 1024 * 1024))
    require(identity["program_bin_sha256"] == raw_hash, "vdp2_raw_image_digest_mismatch")
    require(identity["program_elf_sha256"] == elf_hash, "vdp2_elf_digest_mismatch")
    return {
        "layout": layout,
        "binary_sha256": raw_hash,
        "elf_sha256": elf_hash,
        "binary_size": len(binary),
        "instruction_words": len(instructions),
        "versions": versions,
    }


def verify_product(directory: Path, manifest: dict[str, object], versions: dict[str, str],
                   fixture: str = "sh2-tracer") -> dict[str, object]:
    if fixture == "vdp1-diagnostic":
        return verify_vdp1_product(directory, manifest, versions)
    if fixture == "vdp2-frame":
        return verify_vdp2_product(directory, manifest, versions)
    if fixture in ("smpc-pad", "original-game", "original-four-cell-graphics"):
        binary = bounded_read(directory / "program.bin", IMAGE_CAPACITY)
        layout = parse_layout(bounded_text(directory / "program.map"), len(binary))
        validate_layout(layout)
        header = bounded_text(directory / "readelf.txt")
        validate_header(header)
        validate_readelf_symbols(header, layout)
        validate_sections(bounded_text(directory / "sections.txt"), layout)
        validate_load_segment(header, len(binary))
        instructions = parse_listing(bounded_text(directory / "program.lst"))
        for word in (0x2100,0x6010,0x2101,0x3020):
            require(any(item["word"] == word for item in instructions), "smpc_golden_opcode_missing")
        if fixture == "original-four-cell-graphics":
            for word in (0x6012,0x2502,0x6011):
                require(any(item["word"] == word for item in instructions), "graphics_game_opcode_missing")
        identity = manifest["memory_contract"]["image_identity"]
        raw_hash = sha256_bytes(binary)
        elf_hash = sha256_bytes(bounded_read(directory / "program.elf", 4*1024*1024))
        require(identity == {"program_bin_bytes": len(binary),"program_bin_sha256": raw_hash,
                            "program_elf_sha256": elf_hash}, "smpc_product_identity")
        return dict(layout=layout,binary_sha256=raw_hash,elf_sha256=elf_hash,
                    binary_size=len(binary),instruction_words=len(instructions),versions=versions)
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


def build_once(directory: Path, paths: dict[str, Path], fixture: str = "sh2-tracer") -> None:
    directory.mkdir(parents=True, exist_ok=True)
    spec = FIXTURE_SPECS[fixture]
    fixture_directory = spec["directory"]
    source = fixture_directory / "program.s"
    linker = spec["linker"]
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


ACTIVE_VDP2_MANIFEST: dict[str, object] = {}
ACTIVE_VDP2_SOURCE = b""
ACTIVE_VDP2_LINKER = b""


class Vdp2AdmissionSelfTests(unittest.TestCase):
    def test_rejects_changed_pixel_expectation(self) -> None:
        mutated = json.loads(json.dumps(ACTIVE_VDP2_MANIFEST))
        mutated["expected_output"]["pixels"][0]["bytes"] = "001e"
        with self.assertRaises(AdmissionError):
            validate_vdp2_manifest(mutated, ACTIVE_VDP2_SOURCE, ACTIVE_VDP2_LINKER)

    def test_rejects_changed_register_tuple(self) -> None:
        mutated = json.loads(json.dumps(ACTIVE_VDP2_MANIFEST))
        mutated["vdp2_configuration"]["cyca0l"] = "0x44ee"
        with self.assertRaises(AdmissionError):
            validate_vdp2_manifest(mutated, ACTIVE_VDP2_SOURCE, ACTIVE_VDP2_LINKER)

    def test_rejects_changed_guest_source_identity(self) -> None:
        with self.assertRaises(AdmissionError):
            validate_vdp2_manifest(ACTIVE_VDP2_MANIFEST,
                                   ACTIVE_VDP2_SOURCE + b"\x00",
                                   ACTIVE_VDP2_LINKER)


def run_vdp2_self_tests(manifest: dict[str, object], source: bytes,
                        linker: bytes) -> list[str]:
    ACTIVE_VDP2_MANIFEST.clear()
    ACTIVE_VDP2_MANIFEST.update(manifest)
    global ACTIVE_VDP2_SOURCE, ACTIVE_VDP2_LINKER
    ACTIVE_VDP2_SOURCE = source
    ACTIVE_VDP2_LINKER = linker
    stream = io.StringIO()
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(Vdp2AdmissionSelfTests)
    result = unittest.TextTestRunner(stream=stream, verbosity=2).run(suite)
    if not result.wasSuccessful():
        raise AdmissionError("vdp2_admission_self_test_failed")
    return [
        "test_rejects_changed_pixel_expectation",
        "test_rejects_changed_register_tuple",
        "test_rejects_changed_guest_source_identity",
    ]


def run_tool_identity_self_tests(paths: dict[str, Path], versions: dict[str, str],
                                 identities: dict[str, dict[str, object]], output: Path) -> list[str]:
    observed = {str(TOOLS[name]): identity["sha256"] for name, identity in identities.items()}

    class ToolIdentitySelfTests(unittest.TestCase):
        def test_detects_same_version_substitute(self) -> None:
            with tempfile.TemporaryDirectory(prefix="tool-identity-", dir=output) as directory:
                wrapper = Path(directory) / "as-new"
                content = ("#!/bin/sh\nprintf '%s\\n' 'GNU assembler " + EXPECTED_VERSION + "'\n").encode()
                wrapper.write_bytes(content)
                wrapper.chmod(0o700)
                selected = {**paths, "assembler": wrapper}
                substituted_versions, substituted = inspect_tools(selected, observed)
                self.assertEqual(substituted_versions, versions)
                self.assertEqual(substituted["assembler"]["size_bytes"], len(content))
                self.assertEqual(substituted["assembler"]["sha256"], sha256_bytes(content))
                self.assertIs(substituted["assembler"]["matches_observed_local"], False)
                self.assertEqual(local_profile_comparison(substituted), "different_selected_identity")
                for name in TOOLS.keys() - {"assembler"}:
                    self.assertIs(substituted[name]["matches_observed_local"], True)

        def test_rejects_malformed_observation_set(self) -> None:
            for invalid in (None, [], {}, {**observed, "unexpected": "0" * 64},
                            {**observed, "gas/as-new": "invalid"},
                            {**observed, "gas/as-new": 1}):
                with self.subTest(observation=invalid), self.assertRaises(AdmissionError):
                    observed_tool_hashes({"toolchain_provenance": {
                        "local_executable_sha256": invalid}}, required=True)

        def test_rejects_nonregular_and_oversized_tool(self) -> None:
            with tempfile.TemporaryDirectory(prefix="tool-identity-", dir=output) as directory:
                oversized = Path(directory) / "oversized"
                with oversized.open("wb") as stream:
                    stream.truncate(TOOL_EXECUTABLE_LIMIT + 1)
                with self.assertRaisesRegex(AdmissionError, "tool_size_limit:assembler"):
                    tool_file_identity(oversized, "assembler")
                if hasattr(os, "mkfifo"):
                    fifo = Path(directory) / "fifo"
                    os.mkfifo(fifo)
                    with self.assertRaisesRegex(AdmissionError, "tool_not_regular_file:assembler"):
                        tool_file_identity(fifo, "assembler")

    stream = io.StringIO()
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(ToolIdentitySelfTests)
    result = unittest.TextTestRunner(stream=stream, verbosity=2).run(suite)
    if not result.wasSuccessful():
        raise AdmissionError("tool_identity_self_test_failed:" + stream.getvalue())
    return ["test_detects_same_version_substitute", "test_rejects_malformed_observation_set",
            "test_rejects_nonregular_and_oversized_tool"]


def run_vdp1_self_tests(manifest: dict[str, object], source: bytes, linker: bytes,
                        observations: dict[str, object]) -> list[str]:
    # Actual product observations supply endian/map/range controls, never fabricated fixtures.
    tests = run_self_tests(observations)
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


def build_argument_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", required=True, help="directory for all generated tool outputs")
    parser.add_argument("--fixture", choices=tuple(FIXTURE_SPECS), default="sh2-tracer",
                        help="closed original fixture selector (default: sh2-tracer)")
    parser.add_argument("--verify", action="store_true",
                        help="verify map, ELF, listing, raw span and reproducibility")
    parser.add_argument("--self-test", action="store_true",
                        help="run negative admission tests on actual observations")
    parser.add_argument("--tool-root", help="explicit GNU sh-elf tool build root (default: pinned local tree)")
    return parser


def source_bootstrap_note() -> str:
    return ("Use only the explicit local bootstrap recipe in "
            ".planning/phases/06-direct-load-profile-and-sh-2-tracer/06-TOOLS-RESEARCH.md; "
            "this builder never downloads, installs, or selects a fallback assembler.")


def main(argv: list[str] | None = None) -> int:
    parser = build_argument_parser()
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
    spec = FIXTURE_SPECS[args.fixture]
    fixture_directory = spec["directory"]
    source_path = fixture_directory / "program.s"
    linker_path = spec["linker"]
    manifest_path = fixture_directory / "manifest.json"
    try:
        source = bounded_read(source_path, INPUT_LIMIT)
        linker = bounded_read(linker_path, INPUT_LIMIT)
        manifest_bytes = bounded_read(manifest_path, INPUT_LIMIT)
        manifest = parse_manifest(manifest_bytes)
        validate_manifest(manifest, source, linker, args.fixture)
        observed = observed_tool_hashes(manifest, required=(args.fixture in ("original-game", "original-four-cell-graphics", "vdp1-diagnostic")))
        versions, tool_identities = inspect_tools(paths, observed)
        build_once(output, paths, args.fixture)
        first = verify_product(output, manifest, versions, args.fixture) if args.verify else None
        repeat_summary: dict[str, object] | None = None
        if args.verify:
            repeat_dir = output / "repeat"
            build_once(repeat_dir, paths, args.fixture)
            repeat_summary = verify_product(repeat_dir, manifest, versions, args.fixture)
            require(first is not None and first["binary_sha256"] == repeat_summary["binary_sha256"],
                    "raw_image_not_reproducible")
            require(first["elf_sha256"] == repeat_summary["elf_sha256"], "elf_not_reproducible")
        self_tests: list[str] = []
        if args.self_test:
            assert first is not None
            if args.fixture == "vdp1-diagnostic":
                self_tests = run_vdp1_self_tests(manifest, source, linker, {
                    "layout": first["layout"], "map": bounded_text(output / "program.map"),
                    "readelf": bounded_text(output / "readelf.txt"), "raw_size": first["binary_size"],
                })
            elif args.fixture == "sh2-tracer":
                self_tests = run_self_tests({
                    "layout": first["layout"],
                    "map": bounded_text(output / "program.map"),
                    "readelf": bounded_text(output / "readelf.txt"),
                    "raw_size": first["binary_size"],
                })
            elif args.fixture == "vdp2-frame":
                self_tests = run_vdp2_self_tests(manifest, source, linker)
            else:
                self_tests = run_self_tests({"layout": first["layout"],
                    "map": bounded_text(output / "program.map"),
                    "readelf": bounded_text(output / "readelf.txt"),"raw_size": first["binary_size"]})
                for field in (("initial", "colors") if args.fixture in ("original-game", "original-four-cell-graphics") else ("report", "pixels")):
                    mutated = json.loads(json.dumps(manifest))
                    mutated["expected_output"][field] = None
                    try:
                        validate_manifest(mutated, source, linker, args.fixture)
                    except AdmissionError:
                        self_tests.append("reject_changed_" + field)
                    else:
                        raise AdmissionError("smpc_wrong_expectation_accepted")
                if args.fixture == "original-four-cell-graphics":
                    for label, changed_source, changed_linker in (
                            ("source", source+b"\n", linker), ("linker", source, linker+b"\n")):
                        try:
                            validate_graphics_game_manifest(manifest, changed_source, changed_linker)
                        except AdmissionError:
                            self_tests.append("reject_changed_"+label)
                        else:
                            raise AdmissionError("graphics_game_changed_source_accepted")
                    for field in ("observed_measurements", "execution_contract", "semantic_record", "recipe", "memory_contract"):
                        changed = json.loads(json.dumps(manifest)); changed[field] = None
                        try:
                            validate_graphics_game_manifest(changed, source, linker)
                        except AdmissionError:
                            self_tests.append("reject_changed_"+field)
                        else:
                            raise AdmissionError("graphics_game_changed_manifest_accepted")
                    changed = json.loads(json.dumps(manifest))
                    changed["memory_contract"]["image_identity"]["program_bin_sha256"] = "0"*64
                    try:
                        verify_product(output, changed, versions, args.fixture)
                    except AdmissionError:
                        self_tests.append("reject_changed_product_identity")
                    else:
                        raise AdmissionError("graphics_game_changed_product_accepted")
            self_tests.extend(run_tool_identity_self_tests(paths, versions, tool_identities, output))
        evidence: dict[str, object] = {
            "schema_version": 1,
            "status": "admitted" if args.verify else "built_not_admitted",
            "fixture": args.fixture,
            "tool_versions": versions,
            "selected_tool_executables": tool_identities,
            "observed_local_profile_comparison": local_profile_comparison(tool_identities),
            "tool_admission_policy": TOOL_ADMISSION_POLICY,
            "tool_identity_limits": (
                "Selected file bytes measured before invocation; no source authentication, "
                "library/delegate identity, security isolation or protection from concurrent replacement."
            ),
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
                "selected_tool_executable_bytes_each": TOOL_EXECUTABLE_LIMIT,
            },
        }
        (output / "build-evidence.json").write_text(json.dumps(evidence, indent=2) + "\n", encoding="utf-8")
        print("SH-2 " + args.fixture + " " + str(evidence["status"]) +
              "; evidence written under --output-dir")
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
