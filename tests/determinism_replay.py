#!/usr/bin/env python3
"""Two-process determinism replay with a one-byte mutation twin.

Each of three public contracts is run twice in a fresh OS process. The two raw
stdout streams must be byte-identical and the frame, PCM, CPU and interrupt
digests must match. A twin built by flipping exactly one byte of the frame
digest text must be rejected by the same comparison, so a stale or copied
expectation cannot pass.

This is a determinism-only check: the digest comparison proves the two runs
agree, not that a digest matches an independent expected value. The "interrupt"
case uses a two-byte self-branch image that faults DATA_RANGE at tick 2, so it
covers a short deterministic fault path, not interrupt acceptance or sleep.

Standard library only; the bounded collector is the existing host helper.
"""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import sys
import tempfile

sys.dont_write_bytecode = True

from bounded_process import collect, require  # noqa: E402

AUDIO_FRAMES = 64
LOOP_IMAGE = b"\xaf\xfe"  # two-byte big-endian BRA -2 word at 0x06004000
TILE_DEADLINE = 20
SHORT_DEADLINE = 10


def run_once(argv: list[str], deadline: float) -> bytes:
    process = collect(argv, deadline=deadline)
    require(process["reaped"], "child_not_reaped")
    require(not process["timed_out"], "child_timeout")
    require(process["error"] is None, "child_error:" + str(process["error"]))
    require(process["return_code"] == 0, "child_exit:" + str(process["return_code"]))
    require(not process["stdout_truncated"] and not process["stderr_truncated"], "child_output_limit")
    require(not process["stderr"], "unexpected_stderr")
    return process["stdout"]


def decode(data: bytes) -> dict:
    value = json.loads(data.decode("utf-8"))
    require(isinstance(value, dict), "record_object")
    return value


def frame_digests(stdout: bytes) -> tuple[str, str]:
    record = decode(stdout)
    require(record.get("status") == "pass", "tile_status")
    frames = record.get("frames")
    require(isinstance(frames, list) and len(frames) == 2, "tile_frames")
    digests = tuple(frame.get("rgb555_sha256") for frame in frames)
    require(all(isinstance(item, str) and len(item) == 64 for item in digests), "tile_digest_shape")
    return digests  # type: ignore[return-value]


def pcm_digest(stdout: bytes) -> str:
    lines = [line for line in stdout.splitlines() if line.startswith(b"frame ")]
    require(bool(lines), "pcm_frames_absent")
    return hashlib.sha256(b"\n".join(lines)).hexdigest()


def interrupt_digests(stdout: bytes) -> tuple[str, str]:
    record = decode(stdout)
    cpu = record.get("cpu")
    require(isinstance(cpu, dict), "cpu_absent")
    keys = ("raised", "accepted", "sleep_ticks", "last_line", "last_tick_in_line", "ims", "ist")
    for key in keys:
        require(key in record, "interrupt_field:" + key)
    interrupt = {key: record[key] for key in keys}
    cpu_text = json.dumps(cpu, sort_keys=True, separators=(",", ":")).encode("ascii")
    interrupt_text = json.dumps(interrupt, sort_keys=True, separators=(",", ":")).encode("ascii")
    return hashlib.sha256(cpu_text).hexdigest(), hashlib.sha256(interrupt_text).hexdigest()


def digests_equal(first: dict, second: dict) -> bool:
    return (first["frames"] == second["frames"] and first["pcm"] == second["pcm"] and
            first["cpu"] == second["cpu"] and first["interrupts"] == second["interrupts"])


def flip_one_byte(text: str) -> str:
    require(len(text) >= 1, "empty_digest_text")
    replacement = "1" if text[0] != "1" else "0"
    return replacement + text[1:]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--tile-contract", required=True)
    parser.add_argument("--tile-fixture", required=True)
    parser.add_argument("--audio-player", required=True)
    parser.add_argument("--audio-fixture", required=True)
    parser.add_argument("--interrupt-contract", required=True)
    parser.add_argument("--work-dir", required=True, type=Path)
    args = parser.parse_args()
    try:
        require(args.work_dir.is_dir(), "work_dir_missing")
        with tempfile.TemporaryDirectory(prefix="determinism-replay-", dir=args.work_dir) as temporary:
            loop = Path(temporary) / "loop.bin"
            loop.write_bytes(LOOP_IMAGE)
            commands = {
                "tile": ([args.tile_contract, "--fixture", args.tile_fixture], TILE_DEADLINE),
                "audio": ([args.audio_player, "--image", args.audio_fixture,
                           "--frames", str(AUDIO_FRAMES), "--schedule", "regular"], SHORT_DEADLINE),
                "interrupt": ([args.interrupt_contract, str(loop)], SHORT_DEADLINE),
            }
            first: dict = {}
            second: dict = {}
            for name, (argv, deadline) in commands.items():
                first[name] = run_once(argv, deadline)
                second[name] = run_once(argv, deadline)
                require(first[name] == second[name], name + "_stdout_differs")

        frames_first = frame_digests(first["tile"])
        frames_second = frame_digests(second["tile"])
        cpu_first, interrupts_first = interrupt_digests(first["interrupt"])
        cpu_second, interrupts_second = interrupt_digests(second["interrupt"])
        run_first = dict(frames=frames_first, pcm=pcm_digest(first["audio"]),
                         cpu=cpu_first, interrupts=interrupts_first)
        run_second = dict(frames=frames_second, pcm=pcm_digest(second["audio"]),
                          cpu=cpu_second, interrupts=interrupts_second)

        require(digests_equal(run_first, run_second), "digest_mismatch")

        twin = dict(run_first)
        twin["frames"] = (flip_one_byte(frames_first[0]), frames_first[1])
        require(not digests_equal(twin, run_second), "mutation_twin_accepted")

        print("determinism_replay: PASS two fresh processes")
        print("  frame " + frames_first[0] + " " + frames_first[1])
        print("  pcm " + run_first["pcm"])
        print("  cpu " + run_first["cpu"])
        print("  interrupt " + run_first["interrupts"])
        print("  mutation twin rejected")
        return 0
    except (ValueError, OSError, KeyError, TypeError, UnicodeError) as error:
        print("determinism_replay: " + str(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
