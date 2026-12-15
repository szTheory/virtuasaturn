#!/usr/bin/env python3
"""Bounded public-API contract for the profile-6 developer runner."""
import json
import os
from pathlib import Path
import stat
import sys
import tempfile

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from bounded_process import collect, require, bounded_read

WORKRAM_BASE = 0x06000000
IMAGE_BASE = 0x06004000
IMAGE_CAPACITY = 65536
TICK_LIMIT = 200000


def cache_flag(cache_text, name):
    lines = [line for line in cache_text.splitlines() if line.startswith(name + ":BOOL=")]
    require(len(lines) == 1 and lines[0] == name + ":BOOL=OFF", "cache_not_headless")


def invoke(runner, args, expected_error=None, expected_profile=6):
    record = collect([str(runner), *[str(value) for value in args]], deadline=2)
    require(record["reaped"] and not record["timed_out"] and record["error"] is None,
            "child_not_clean")
    require(not record["stdout_truncated"] and not record["stderr_truncated"], "child_output_limit")
    if expected_error is not None:
        require(record["return_code"] == 2, "refusal_exit")
        require(record["stdout"] == b"", "refusal_stdout")
        require(record["stderr"] == ("refused:" + expected_error + "\n").encode("ascii"),
                "refusal_diagnostic")
        return None
    require(record["return_code"] == 0 and record["stderr"] == b"", "guest_exit")
    require(record["stdout"].endswith(b"\n") and record["stdout"].count(b"\n") == 1,
            "result_line")
    result = json.loads(record["stdout"].decode("ascii"))
    require(isinstance(result, dict) and set(result) == {
        "schema_version", "profile", "ticks_requested", "ticks_consumed", "instructions",
        "stop_reason", "fault", "cpu", "memory"}, "result_schema")
    for field in ("schema_version", "profile", "ticks_requested", "ticks_consumed", "instructions"):
        require(type(result[field]) is int, "result_integer_" + field)
    require(result["schema_version"] == 1 and result["profile"] == expected_profile,
            "result_identity")
    require(result["stop_reason"] in {
        "budget_exhausted", "waiting_for_interrupt", "guest_fault", "no_image"}, "stop_reason")
    fault = result["fault"]
    require(isinstance(fault, dict) and set(fault) == {"kind", "pc", "opcode", "address"},
            "fault_schema")
    require(type(fault["kind"]) is int, "fault_kind_type")
    for field in ("pc", "opcode", "address"):
        require(fault[field] is None or type(fault[field]) is int, "fault_field_type_" + field)
    cpu = result["cpu"]
    require(isinstance(cpu, dict) and set(cpu) == {
        "registers", "pc", "pr", "sr", "gbr", "vbr", "mach", "macl",
        "delay_pending", "delay_target"}, "cpu_schema")
    require(isinstance(cpu["registers"], list) and len(cpu["registers"]) == 16 and
            all(type(value) is int for value in cpu["registers"]), "cpu_registers")
    for field in ("pc", "pr", "sr", "gbr", "vbr", "mach", "macl", "delay_pending", "delay_target"):
        require(type(cpu[field]) is int, "cpu_integer_" + field)
    if result["memory"] is not None:
        memory = result["memory"]
        require(isinstance(memory, dict) and set(memory) == {"address", "length", "bytes"},
                "memory_schema")
        require(type(memory["address"]) is int and type(memory["length"]) is int and
                isinstance(memory["bytes"], str) and len(memory["bytes"]) == memory["length"] * 2 and
                all(character in "0123456789abcdef" for character in memory["bytes"]), "memory_types")
    return result


def write_image(directory, name, content):
    path = directory / name
    path.write_bytes(content)
    return path


def expect_refusal(runner, image_args, ticks_args, error, other=()):
    invoke(runner, [*image_args, *ticks_args, *other], expected_error=error)


def run_contract(runner, binary_dir):
    cache_path = binary_dir / "CMakeCache.txt"
    cache_text = bounded_read(cache_path, 131072).decode("ascii")
    cache_flag(cache_text, "VS_ENABLE_APPKIT")
    cache_flag(cache_text, "VS_ENABLE_NATIVE_TESTS")

    runner_arg = Path(runner)
    require(not runner_arg.is_symlink(), "runner_symlink")
    runner = runner_arg.resolve(strict=True)
    binary_dir = binary_dir.resolve(strict=True)
    runner.relative_to(binary_dir)
    require(stat.S_ISREG(runner.stat().st_mode) and os.access(runner, os.X_OK), "runner_target")

    with tempfile.TemporaryDirectory(prefix="profile6-runner-", dir=binary_dir) as temporary:
        directory = Path(temporary)
        branch = write_image(directory, "branch.bin",
                             bytes((0xe0, 0x07, 0xa0, 0x00, 0x00, 0x09, 0x00, 0x1b)))
        tracer = invoke(runner, ["--image", branch, "--ticks", "2", "--memory", "0x06004000:2"])
        require(tracer["ticks_requested"] == 2 and tracer["ticks_consumed"] == 2 and
                tracer["instructions"] == 2 and tracer["stop_reason"] == "budget_exhausted",
                "tracer_budget")
        require(tracer["cpu"]["registers"][0] == 7 and tracer["cpu"]["pc"] == IMAGE_BASE + 4 and
                tracer["cpu"]["delay_pending"] == 1 and
                tracer["cpu"]["delay_target"] == IMAGE_BASE + 6, "tracer_cpu")
        require(tracer["fault"] == {"kind": 0, "pc": None, "opcode": None, "address": None},
                "tracer_fault")
        require(tracer["memory"] == {"address": IMAGE_BASE, "length": 2, "bytes": "e007"},
                "tracer_memory")

        sleeper = write_image(directory, "sleep.bin", bytes((0x00, 0x09, 0x00, 0x1b)))
        waiting = invoke(runner, ["--image", sleeper, "--ticks", "10"])
        require(waiting["stop_reason"] == "waiting_for_interrupt" and
                waiting["ticks_consumed"] == 2 and waiting["instructions"] == 2 and
                waiting["memory"] is None, "sleep_stop")

        loop = write_image(directory, "loop.bin", bytes((0xaf, 0xfe, 0x00, 0x09)))
        loop_result = invoke(runner, ["--image", loop, "--ticks", "4100"])
        require(loop_result["stop_reason"] == "budget_exhausted" and
                loop_result["ticks_requested"] == 4100 and loop_result["ticks_consumed"] == 4100 and
                loop_result["instructions"] == 4100, "multi_call_budget")

        invalid = write_image(directory, "unknown.bin", bytes((0xf0, 0x00, 0x00, 0x1b)))
        faulted = invoke(runner, ["--image", invalid, "--ticks", "4"])
        # Default VBR sends this general-illegal exception to unmapped 0x10.
        require(faulted["stop_reason"] == "guest_fault" and faulted["ticks_consumed"] == 1 and
                faulted["fault"] == {"kind": 4, "pc": IMAGE_BASE, "opcode": 0xf000,
                                     "address": 0x10},
                "typed_guest_fault")

        maximum = invoke(runner, ["--image", sleeper, "--ticks", str(TICK_LIMIT),
                                  "--memory", "0x06004000:4096"])
        require(maximum["ticks_requested"] == TICK_LIMIT and maximum["ticks_consumed"] == 2 and
                maximum["memory"]["length"] == 4096 and maximum["memory"]["bytes"].startswith("0009001b"),
                "maximum_input_bounds")

        empty = write_image(directory, "empty.bin", b"")
        odd = write_image(directory, "odd.bin", b"\x00\x09\x00")
        oversized = write_image(directory, "oversized.bin", bytes(IMAGE_CAPACITY + 2))
        elf = write_image(directory, "program.elf", b"\x7fELF\x00\x00")
        missing = directory / "missing.bin"
        folder = directory / "folder"
        folder.mkdir()
        target = write_image(directory, "symlink-target.bin", bytes((0x00, 0x09)))
        link = directory / "image-link.bin"
        link.symlink_to(target)
        fifo = directory / "image.fifo"
        os.mkfifo(fifo, 0o600)

        expect_refusal(runner, [], ["--ticks", "1"], "missing_image")
        expect_refusal(runner, ["--image", branch], [], "missing_ticks")
        expect_refusal(runner, ["--image"], ["--ticks", "1"], "arguments")
        expect_refusal(runner, ["--image", branch, "--image", branch], ["--ticks", "1"], "arguments")
        expect_refusal(runner, ["--image", branch], ["--ticks", "1", "--ticks", "2"], "ticks")
        expect_refusal(runner, ["--image", branch], ["--ticks", "1"], "memory",
                       ("--memory", "0x06000000:1", "--memory", "0x06000001:1"))
        expect_refusal(runner, ["--image", branch], ["--ticks", "1"], "memory", ("--memory",))
        expect_refusal(runner, ["--image", branch], ["--ticks", "1", "--bogus"], "arguments")
        for invalid_ticks in ("0", "200001", "+1", "-1", "18446744073709551616", "1x"):
            expect_refusal(runner, ["--image", branch], ["--ticks", invalid_ticks], "ticks")
        expect_refusal(runner, ["--image", missing], ["--ticks", "1"], "image_open")
        expect_refusal(runner, ["--image", empty], ["--ticks", "1"], "image_empty")
        expect_refusal(runner, ["--image", odd], ["--ticks", "1"], "image_odd")
        expect_refusal(runner, ["--image", oversized], ["--ticks", "1"], "image_too_large")
        expect_refusal(runner, ["--image", folder], ["--ticks", "1"], "image_not_regular")
        expect_refusal(runner, ["--image", link], ["--ticks", "1"], "image_open")
        expect_refusal(runner, ["--image", fifo], ["--ticks", "1"], "image_not_regular")
        expect_refusal(runner, ["--image", elf], ["--ticks", "1"], "unsupported_image")
        for memory in ("0x06000000:0", "0x06000000:4097", "0x06000000:18446744073709551616",
                       "0x06000000:+1", "0x06000000:1:2", "0X06000000:1"):
            expect_refusal(runner, ["--image", sleeper], ["--ticks", "1"], "memory",
                           ("--memory", memory))
        for memory in ("0x060fffff:2", "0xffffffff:1"):
            expect_refusal(runner, ["--image", sleeper], ["--ticks", "1"], "memory_range",
                           ("--memory", memory))

        # --profile generalization (Phase 53, D-07): profile 10 runs the original
        # address-error guest and prints the selected id; an out-of-set id is
        # refused with the usage diagnostic, so a parser that only accepts the
        # default 6 fails here.
        address_error = binary_dir / "fixtures" / "original-address-error" / "program.bin"
        require(address_error.is_file(), "address_error_fixture")
        addressed = invoke(runner, ["--profile", "10", "--image", address_error,
                                    "--ticks", str(TICK_LIMIT)], expected_profile=10)
        require(addressed["stop_reason"] in {"budget_exhausted", "waiting_for_interrupt"},
                "profile10_stop")
        expect_refusal(runner, ["--profile", "11", "--image", branch], ["--ticks", "1"], "profile")


def main():
    import argparse

    parser = argparse.ArgumentParser()
    parser.add_argument("--runner", required=True)
    parser.add_argument("--binary-dir", required=True)
    arguments = parser.parse_args()
    try:
        run_contract(Path(arguments.runner), Path(arguments.binary_dir))
    except Exception as error:
        print("profile6_runner_contract:" + str(error), file=sys.stderr)
        return 1
    print("profile6_runner_contract: ok")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
