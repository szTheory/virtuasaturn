"""Bounded local tool execution and shared SH-2 fixture admission support."""

from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
import re
import selectors
import signal
import stat
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]
EXPECTED_VERSION = "2.47.20260726"
SUBPROCESS_TIMEOUT_SECONDS = 15.0
SUBPROCESS_OUTPUT_LIMIT = 1024 * 1024
TEXT_LIMIT = 1024 * 1024
TOOL_EXECUTABLE_LIMIT = 64 * 1024 * 1024
SANITIZER_OPTION_VARIABLES = ("ASAN_OPTIONS", "UBSAN_OPTIONS", "LSAN_OPTIONS")
TOOLS = {
    "assembler": Path("gas/as-new"),
    "linker": Path("ld/ld-new"),
    "objcopy": Path("binutils/objcopy"),
    "objdump": Path("binutils/objdump"),
    "readelf": Path("binutils/readelf"),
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
    environment = {key: value for key, value in os.environ.items()
                   if key not in SANITIZER_OPTION_VARIABLES}
    environment["LC_ALL"] = "C"
    try:
        process = subprocess.Popen(
            argv,
            cwd=ROOT,
            stdin=subprocess.DEVNULL,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            env=environment,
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


