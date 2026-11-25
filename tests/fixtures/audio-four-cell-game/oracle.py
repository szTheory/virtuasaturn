#!/usr/bin/env python3
"""Reference oracle for the audible four-cell game fork (profile 5).

This is an independent reference generator. It is authored from the recorded
model policy in docs/audio-profile.md (gain_division, disdl_steps, dipan_steps,
mix_saturation, mvol_endpoints, kyonex_latch) and from the cue formulas recorded
in the Phase 17 research (17-RESEARCH.md, cue values). Every expected value comes
from a stated integer formula or a literal table. It imports only argparse,
hashlib, json, pathlib and sys, shares no code with the core, the test consumer
or the slot player, never loads or runs any of them, and reads only the files
named on its command line.

It has no guest-timing model. Cue vectors are onset-relative: a cue window must
hold zeros, then exactly render_cue(name) from the first nonzero frame, then
zeros, with the first nonzero frame at most ONSET_BOUND_FRAMES after the window
start. The observed onsets are pinned in manifest.json as observations of the
core, not as output of this file.

The module is not imported by the runner: the runner lints this source and
executes the checked tree, then calls frames_for_ticks, cue_samples,
cue_registers, render_cue, table_words, table_sha256, program_block, build_vectors,
vectors_text and the literal SCHEDULE and CHECKPOINTS tables.
"""

import argparse
import hashlib
import json
import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
SCRIPT = "tests/fixtures/audio-four-cell-game/oracle.py"
PROGRAM = "tests/fixtures/audio-four-cell-game/program.s"
VECTORS = "tests/fixtures/audio-four-cell-game/expected-vectors.json"

CADENCE = 512  # synthetic policy, ticks per audio frame (not hardware timing)
ONSET_BOUND_FRAMES = 16
FILE_LIMIT = 64 * 1024
WORDS_PER_LINE = 8
BEGIN_MARKER = "/* BEGIN GENERATED audio cue tables: " + SCRIPT + " */"
END_MARKER = "/* END GENERATED audio cue tables */"
SOUND_RAM_TABLE_BASE = 0x1000  # byte offset in sound RAM of the first table word
RECORD_MAGIC = 0x56534747  # semantic record at 0x06020400 (v1.2 game)
CUE_RECORD_MAGIC = 0x56534741  # cue record at 0x06020420 (this fork)
CUE_IDS = {"collect": 1, "win": 2, "replay": 3}
CUE_ORDER = ["collect", "win", "replay"]
# Record rows (docs/audio-profile.md, AUD-15) of class model-policy or inference that this model applies.
POLICY_ROWS = ("cadence", "keyon_frame", "key_off_frame", "pitch_step", "tl_bit4_half", "level_power_of_two",
               "gain_division", "rounding", "unity_mapping", "pcm8_expansion", "mix_sum", "mix_saturation",
               "eg_stub", "loop_end", "loop_off_silence", "kyonex_ended_ignored", "kyonex_latch")
# Source-class rows the model's register decoding relies on (never a hardware-fidelity claim).
SOURCE_ROWS = ("disdl_steps", "dipan_steps", "mvol_endpoints", "loop_off_stop", "pcm8_format",
               "sample_addressing", "byte_order")


class OracleError(Exception):
    """A stated formula, policy or file precondition does not hold."""


def require(condition, code):
    if not condition:
        raise OracleError(code)


def is_int(value):
    return type(value) is int


def trunc_div(numerator, divisor):
    """Integer division truncating toward zero (gain_division), never floor: trunc_div(-3, 2) == -1."""
    require(is_int(numerator) and is_int(divisor) and divisor >= 1, "trunc_div_arguments")
    quotient = abs(numerator) // divisor
    return quotient if numerator >= 0 else -quotient


def frames_for_ticks(ticks, cadence):
    """Whole audio frames completed after `ticks` ticks at `cadence` ticks per frame."""
    require(is_int(ticks) and is_int(cadence) and ticks >= 0 and cadence >= 1, "frames_for_ticks_arguments")
    return ticks // cadence


# Cue sample formulas (integer; the first sample of every cue is nonzero).

def square_run(length, half, amplitude):
    """Samples i in 0..length-1: +amplitude when (i // half) is even, else -amplitude."""
    return [amplitude if (i // half) % 2 == 0 else -amplitude for i in range(length)]


def cue_samples(name):
    """Signed samples of one cue table in sample order (PCM16 values or PCM8 bytes)."""
    if name == "collect":
        # i < 48: j = i, h = 8; else j = i - 48, h = 4; s = +12000 if (j // h) even else -12000.
        return square_run(48, 8, 12000) + square_run(48, 4, 12000)
    if name == "win":
        # Three 64-sample parts k: h = (8, 6, 4)[k], a = (6001, 8001, 10001)[k]; odd a shows truncation.
        return square_run(64, 8, 6001) + square_run(64, 6, 8001) + square_run(64, 4, 10001)
    if name == "replay":
        # PCM8 ramp s(i) = 127 - 2 * i for i in 0..127.
        return [127 - 2 * i for i in range(128)]
    raise OracleError("unknown_cue:" + str(name))


# Slot register words per cue (aligned 16-bit stores; offsets from the slot base).
COMMON_WORDS = {0x04: 0x0000, 0x08: 0x001F, 0x0A: 0x3C1F, 0x14: 0x0000}
CUE_SLOTS = {
    "collect": {"slot": 8, "key_off": 0x0000, "key_on": 0x1800, "words": {
        0x02: 0x1000, 0x06: 0x0060, 0x0C: 0x0000, 0x10: 0x0000, 0x16: 0xE000}, "frames": 96},
    "win": {"slot": 9, "key_off": 0x0000, "key_on": 0x1800, "words": {
        0x02: 0x10C0, 0x06: 0x00C0, 0x0C: 0x0000, 0x10: 0x0000, 0x16: 0xE200}, "frames": 192},
    "replay": {"slot": 10, "key_off": 0x0010, "key_on": 0x1810, "words": {
        0x02: 0x1240, 0x06: 0x0080, 0x0C: 0x0010, 0x10: 0x0800, 0x16: 0xF200}, "frames": 64},
}
SCSP_REGISTER_BASE = 0x25B00000
SLOT_STRIDE = 0x20


def cue_registers(name):
    """Register record of one cue: slot, slot base address, key words and every +offset word."""
    require(name in CUE_SLOTS, "unknown_cue:" + str(name))
    spec = CUE_SLOTS[name]
    words = dict(COMMON_WORDS)
    words.update(spec["words"])
    return {"slot": spec["slot"], "base": SCSP_REGISTER_BASE + SLOT_STRIDE * spec["slot"],
            "key_off": spec["key_off"], "key_on": spec["key_on"], "cue_id": CUE_IDS[name],
            "frames": spec["frames"], "words": {offset: words[offset] for offset in sorted(words)}}


def side_shifts(dipan):
    """(left, right) pan shifts or None for a muted side: bit 4 picks the side, even steps 2m shift m."""
    level = dipan & 0x0F
    if level == 0x0F:
        shift = None
    else:
        require(level % 2 == 0, "dipan_odd_step")
        shift = level // 2
    return (0, shift) if dipan & 0x10 else (shift, 0)


def render_cue(name, samples=None):
    """Stereo frames (L, R) of one keyed-on cue slot alone, from its first sounding frame to its end.

    Own slot model: PCM8 bytes scale by 256, the position advances 1 << OCT per frame, the
    loop-off cue ends when the position reaches LEA, each channel is one truncating division by
    2 ** (tl_shift + disdl_shift + pan_shift), MVOL is Fh (unity) and the one-slot sum clamps once.
    `samples` overrides the cue's table (same registers), for patched-table controls.
    """
    registers = cue_registers(name)
    words = registers["words"]
    key_on = registers["key_on"]
    require(key_on & 0x1800 == 0x1800 and key_on & 0x07E0 == 0, "key_on_word")
    pcm8 = bool(key_on & 0x0010)
    table = cue_samples(name) if samples is None else list(samples)
    lea = words[0x06]
    require(words[0x04] == 0 and words[0x08] == 0x001F and words[0x0A] == 0x3C1F, "eg_or_loop_words")
    sdir = (words[0x0C] >> 8) & 1
    total_level = words[0x0C] & 0xFF
    require(sdir == 1 or total_level & 0x0F == 0, "tl_low_bits")
    tl_shift = 0 if sdir else total_level >> 4
    octave = (words[0x10] >> 11) & 0x0F
    require(octave < 8 and words[0x10] & 0x03FF == 0, "pitch_word")
    step = 1 << octave
    disdl = (words[0x16] >> 13) & 0x07
    left_pan, right_pan = side_shifts((words[0x16] >> 8) & 0x1F)
    require(len(table) >= lea and all(is_int(value) for value in table), "sample_table")
    frames = []
    position = 0
    while position < lea:
        value = table[position] * 256 if pcm8 else table[position]
        channel = []
        for pan in (left_pan, right_pan):
            if disdl == 0 or pan is None:
                channel.append(0)
            else:
                output = trunc_div(value, 1 << (tl_shift + (7 - disdl) + pan))
                channel.append(max(-32768, min(32767, output)))
        frames.append((channel[0], channel[1]))
        position += step
    require(len(frames) == registers["frames"] or samples is not None, "cue_frame_count")
    return frames


def pack16(samples):
    return [value & 0xFFFF for value in samples]


def pack8(samples):
    require(len(samples) % 2 == 0, "pack8_odd_length")
    return [((samples[index] & 0xFF) << 8) | (samples[index + 1] & 0xFF) for index in range(0, len(samples), 2)]


def cue_words(name):
    samples = cue_samples(name)
    return pack8(samples) if cue_registers(name)["key_on"] & 0x0010 else pack16(samples)


def table_words():
    """All cue table words in sound RAM order; each cue's SA is the running byte offset."""
    words = []
    for name in CUE_ORDER:
        require(cue_registers(name)["words"][0x02] == SOUND_RAM_TABLE_BASE + 2 * len(words), "table_layout:" + name)
        words.extend(cue_words(name))
    require(len(words) == 352, "table_words_count")
    return words


def table_bytes():
    return b"".join(word.to_bytes(2, "big") for word in table_words())


def table_sha256():
    return hashlib.sha256(table_bytes()).hexdigest()


def program_block():
    """The exact GENERATED block in program.s, BEGIN and END lines included."""
    lines = [BEGIN_MARKER]
    words = table_words()
    for start in range(0, len(words), WORDS_PER_LINE):
        lines.append(" .word " + ",".join("0x%04x" % word for word in words[start:start + WORDS_PER_LINE]))
    lines.append(END_MARKER)
    return "".join(line + "\n" for line in lines)


def extract_block(text):
    lines = text.split("\n")
    begin = [index for index, line in enumerate(lines) if line == BEGIN_MARKER]
    end = [index for index, line in enumerate(lines) if line == END_MARKER]
    require(len(begin) == 1 and len(end) == 1 and begin[0] < end[0], "program_markers")
    return "".join(line + "\n" for line in lines[begin[0]:end[0] + 1])


# Literal input schedule. Buttons: Left 4, Right 8, Start 16, A 32. One input event per step at
# the step tick; each A or Right edge follows a release. Checkpoint k (k < 16) is read at step k's
# tick before its event applies; the last checkpoint is read at END.
SCHEDULE = {
    "start": 1048576, "step": 262144, "steps": 16, "end": 5242880,
    "buttons": [32, 4, 32, 0, 32, 8, 0, 40, 0, 8, 32, 0, 32, 16, 4, 32],
}

# (name, tick, buttons applied at this tick or None, cue expected in the window starting at this
#  tick or None, window start frame or None, (cell, mask, count, won, prior_input, cue_count, last_cue)
#  read at this tick). Derived from the four-cell rules in docs/original-graphics-game.md.
CHECKPOINTS = [
    ("step-00", 1048576, 32, None, 2048, (1, 0, 0, 0, 0, 0, 0)),          # A on cell 1: no target
    ("step-01", 1310720, 4, None, 2560, (1, 0, 0, 0, 32, 0, 0)),          # Left: cell 0
    ("step-02", 1572864, 32, "collect", 3072, (0, 0, 0, 0, 4, 0, 0)),     # A collects cell 0 (mask 1)
    ("step-03", 1835008, 0, None, 3584, (0, 1, 1, 0, 32, 1, 1)),          # release
    ("step-04", 2097152, 32, None, 4096, (0, 1, 1, 0, 0, 1, 1)),          # duplicate A: silent
    ("step-05", 2359296, 8, None, 4608, (0, 1, 1, 0, 32, 1, 1)),          # Right: cell 1
    ("step-06", 2621440, 0, None, 5120, (1, 1, 1, 0, 8, 1, 1)),           # release
    ("step-07", 2883584, 40, "collect", 5632, (1, 1, 1, 0, 0, 1, 1)),     # Right+A: cell 2, mask 4
    ("step-08", 3145728, 0, None, 6144, (2, 5, 2, 0, 40, 2, 1)),          # release
    ("step-09", 3407872, 8, None, 6656, (2, 5, 2, 0, 0, 2, 1)),           # Right: cell 3
    ("step-10", 3670016, 32, "win", 7168, (3, 5, 2, 0, 8, 2, 1)),         # A collects mask 8: won
    ("step-11", 3932160, 0, None, 7680, (3, 13, 3, 1, 32, 3, 2)),         # release
    ("step-12", 4194304, 32, None, 8192, (3, 13, 3, 1, 0, 3, 2)),         # post-win A: silent
    ("step-13", 4456448, 16, "replay", 8704, (3, 13, 3, 1, 32, 3, 2)),    # Start: restart
    ("step-14", 4718592, 4, None, 9216, (1, 0, 0, 0, 16, 4, 3)),          # Left: cell 0
    ("step-15", 4980736, 32, "collect", 9728, (0, 0, 0, 0, 4, 4, 3)),     # A collects cell 0 again
    ("end", 5242880, None, None, None, (0, 1, 1, 0, 32, 5, 1)),
]


BUTTON_LEFT, BUTTON_RIGHT, BUTTON_START, BUTTON_A = 4, 8, 16, 32
TARGETS = {0: 1, 2: 4, 3: 8}  # cell: collected-mask bit


def rules_checkpoints():
    """(cue or None per step, semantic tuple per checkpoint) from the four-cell rules, not from a run.

    Edges are presses against the prior input. A Start edge takes priority: it restarts (cell 1,
    nothing collected) and replays. Otherwise, until won, opposing direction edges cancel, movement
    clamps to cells 0-3 and happens before A, and an A edge on an uncollected target collects it;
    the third collection wins and locks play.
    """
    cell, mask, count, won, prior, cue_count, last = 1, 0, 0, 0, 0, 0, 0
    cues, tuples = [], []
    for buttons in SCHEDULE["buttons"]:
        tuples.append((cell, mask, count, won, prior, cue_count, last))
        edges = buttons & ~prior
        cue = None
        if edges & BUTTON_START:
            cell, mask, count, won, cue = 1, 0, 0, 0, "replay"
        elif not won:
            move = (1 if edges & BUTTON_RIGHT else 0) - (1 if edges & BUTTON_LEFT else 0)
            cell = max(0, min(3, cell + move))
            bit = TARGETS.get(cell, 0)
            if edges & BUTTON_A and bit and not mask & bit:
                mask |= bit
                count += 1
                won = 1 if count == 3 else 0
                cue = "win" if won else "collect"
        if cue is not None:
            cue_count += 1
            last = CUE_IDS[cue]
        prior = buttons
        cues.append(cue)
    tuples.append((cell, mask, count, won, prior, cue_count, last))
    return cues, tuples


def frames_sha256(frames):
    """SHA-256 of the frames serialized one `L R` line per frame."""
    return hashlib.sha256("".join("%d %d\n" % (left, right) for left, right in frames).encode("ascii")).hexdigest()


def build_vectors():
    """Literal expectations: schedule, 16 step windows, the three cue renders and 17 checkpoints."""
    cues, tuples = rules_checkpoints()
    steps = CHECKPOINTS[:-1]
    require(len(steps) == SCHEDULE["steps"] == len(SCHEDULE["buttons"]) and CHECKPOINTS[-1][1] == SCHEDULE["end"] and
            all(row[1] == SCHEDULE["start"] + index * SCHEDULE["step"] and row[2] == SCHEDULE["buttons"][index] and
                row[4] == frames_for_ticks(row[1], CADENCE) for index, row in enumerate(steps)), "checkpoint_schedule")
    require([row[3] for row in steps] == cues and [row[5] for row in CHECKPOINTS] == tuples, "checkpoint_rules")
    window_frames = frames_for_ticks(SCHEDULE["step"], CADENCE)
    windows = [{"name": row[0], "step": index, "window_start_frame": row[4], "frames": window_frames, "cue": row[3]}
               for index, row in enumerate(steps)]
    cue_records = {}
    for name in CUE_ORDER:
        frames = render_cue(name)
        require(len(frames) + ONSET_BOUND_FRAMES <= window_frames, "cue_longer_than_window:" + name)
        cue_records[name] = {"cue_id": CUE_IDS[name], "slot": cue_registers(name)["slot"],
                             "frame_count": len(frames), "sha256": frames_sha256(frames),
                             "frames": [[left, right] for left, right in frames]}
    checkpoints = []
    for row in CHECKPOINTS:
        cell, mask, count, won, prior, cue_count, last = row[5]
        checkpoints.append({
            "name": row[0], "tick": row[1],
            "semantic": {"cell": cell, "mask": mask, "count": count, "won": won, "prior_input": prior,
                         "cue_count": cue_count, "last_cue": last},
            "words": [RECORD_MAGIC, 1, cell, mask, count, won, prior],
            "cue_words": [CUE_RECORD_MAGIC, cue_count, last],
        })
    return {
        "schema_version": 1,
        "fixture": "audio-four-cell-game",
        "generator": SCRIPT,
        "cadence": {"ticks_per_frame": CADENCE, "label": "synthetic policy"},
        "onset_bound_frames": ONSET_BOUND_FRAMES,
        "vector_rule": ("onset-relative: a cue window holds zeros, then exactly the cue frames from its first "
                        "nonzero frame, then zeros; the first nonzero frame is at most onset_bound_frames after "
                        "the window start; every other window is all zero"),
        "compared_words": ("semantic record words 0-6 and cue record words 0-2 at each checkpoint; word 7, "
                           "the sample counter, is not compared"),
        "schedule": dict(SCHEDULE),
        "windows": windows,
        "cues": cue_records,
        "checkpoints": checkpoints,
    }


def dump_json(value, depth=0):
    """Deterministic JSON text: two-space indent, integer lists on one line."""
    pad = "  " * (depth + 1)
    end = "  " * depth
    if isinstance(value, dict):
        if not value:
            return "{}"
        items = [pad + json.dumps(key) + ": " + dump_json(item, depth + 1) for key, item in value.items()]
        return "{\n" + ",\n".join(items) + "\n" + end + "}"
    if isinstance(value, list):
        if not value:
            return "[]"
        if all(is_int(item) for item in value):
            return json.dumps(value)
        items = [pad + dump_json(item, depth + 1) for item in value]
        return "[\n" + ",\n".join(items) + "\n" + end + "]"
    return json.dumps(value)


def vectors_text():
    return dump_json(build_vectors()) + "\n"


def read_bounded(path):
    with pathlib.Path(path).open("rb") as stream:
        data = stream.read(FILE_LIMIT + 1)
    require(len(data) <= FILE_LIMIT, "file_too_large")
    return data


def check_program_file(path):
    text = read_bounded(path).decode("utf-8", errors="strict")
    return extract_block(text) == program_block()


def parse_json(data):
    def pairs(items):
        result = {}
        for key, item in items:
            require(key not in result, "duplicate_json_key")
            result[key] = item
        return result

    def constant(name):
        raise OracleError("non_finite_json_number:" + name)

    return json.loads(data.decode("utf-8", errors="strict"), object_pairs_hook=pairs, parse_constant=constant)


def first_difference(committed, expected, path):
    """None when equal (types included), else the dotted path of the first difference."""
    if type(committed) is not type(expected):
        return path
    if isinstance(expected, dict):
        for key in list(expected) + [key for key in committed if key not in expected]:
            if key not in committed or key not in expected:
                return path + "." + key
            differing = first_difference(committed[key], expected[key], path + "." + key)
            if differing is not None:
                return differing
        return None
    if isinstance(expected, list):
        if len(committed) != len(expected):
            return path
        for index, (left, right) in enumerate(zip(committed, expected)):
            differing = first_difference(left, right, path + "." + str(index))
            if differing is not None:
                return differing
        return None
    return None if committed == expected else path


def check_vectors_file(path):
    """None when the file equals the regenerated vectors byte for byte, else the first differing path."""
    data = read_bounded(path)
    differing = first_difference(parse_json(data), build_vectors(), "document")
    if differing is None and data != vectors_text().encode("utf-8"):
        differing = "serialization"
    return differing


# Self-check. Every literal below was worked out by hand from the stated formulas (17-RESEARCH.md
# section 2 and the comments above); none is produced by calling the function under test, so an
# oracle regenerated together with its vectors cannot pass by agreeing with itself.

def check_truncation():
    require(trunc_div(-10001, 2) == -5000 and -10001 // 2 == -5001, "trunc_div_odd_negative")
    require(trunc_div(10001, 2) == 5000 and trunc_div(-3, 2) == -1 and trunc_div(-1, 4) == 0, "trunc_div_values")


def check_samples():
    collect, win, replay = cue_samples("collect"), cue_samples("win"), cue_samples("replay")
    require(collect[0] == 12000 and collect[8] == -12000 and collect[48] == 12000 and collect[52] == -12000,
            "collect_samples")
    require(win[0] == 6001 and win[8] == -6001 and win[64] == 8001 and win[70] == -8001 and win[128] == 10001,
            "win_samples")
    require(replay[0] == 127 and replay[1] == 125 and replay[127] == -127, "replay_samples")
    require(collect[0] != 0 and win[0] != 0 and replay[0] != 0, "first_sample_nonzero")


def check_frames():
    collect, win, replay = render_cue("collect"), render_cue("win"), render_cue("replay")
    require(len(collect) == 96 and len(win) == 192 and len(replay) == 64, "frame_counts")
    require(collect[0] == (12000, 12000) and collect[8] == (-12000, -12000), "collect_frames")
    require(win[0] == (3000, 6001) and win[8] == (-3000, -6001) and win[64] == (4000, 8001) and
            win[128] == (5000, 10001), "win_frames")
    require(replay[0] == (16256, 8128) and replay[63] == (-16000, -8000), "replay_frames")


def check_tables():
    words = table_words()
    require(len(words) == 352 and words[0] == 0x2EE0 and words[8] == 0xD120 and words[96] == 0x1771 and
            words[288] == 0x7F7D and words[351] == 0x8381, "table_words")


def check_schedule():
    require(frames_for_ticks(5242880, 512) == 10240 and frames_for_ticks(511, 512) == 0 and
            frames_for_ticks(512, 512) == 1, "frames_for_ticks")
    require(CHECKPOINTS[13][0] == "step-13" and CHECKPOINTS[13][4] == 8704 and
            frames_for_ticks(4456448, 512) == 8704, "window_start_step_13")
    cues, tuples = rules_checkpoints()
    require(cues == [None, None, "collect", None, None, None, None, "collect", None, None, "win", None, None,
                     "replay", None, "collect"], "rule_cues")
    require(tuples[3] == (0, 1, 1, 0, 32, 1, 1) and tuples[11] == (3, 13, 3, 1, 32, 3, 2) and
            tuples[16] == (0, 1, 1, 0, 32, 5, 1), "rule_checkpoints")


def check_rows():
    require(len(POLICY_ROWS) == len(set(POLICY_ROWS)) and len(SOURCE_ROWS) == len(set(SOURCE_ROWS)) and
            not set(POLICY_ROWS) & set(SOURCE_ROWS), "record_row_sets")


def self_check():
    checks = [("truncation", check_truncation), ("samples", check_samples), ("frames", check_frames),
              ("tables", check_tables), ("schedule", check_schedule), ("rows", check_rows)]
    print("TAP version 13")
    print("1.." + str(len(checks)))
    failed = 0
    for number, (name, check) in enumerate(checks, 1):
        try:
            check()
        except (OracleError, ValueError, KeyError, IndexError, TypeError) as error:
            failed += 1
            print("not ok " + str(number) + " - " + name)
            print("# " + type(error).__name__ + ": " + str(error))
        else:
            print("ok " + str(number) + " - " + name)
    print("# game oracle self-check: " + ("PASS" if failed == 0 else "FAIL " + str(failed)))
    return 0 if failed == 0 else 1


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--emit-program-block", action="store_true", help="print the GENERATED block")
    action.add_argument("--check-program", metavar="PATH", help="compare the GENERATED block in PATH")
    action.add_argument("--emit-vectors", metavar="PATH", help="write the expected vectors")
    action.add_argument("--check-vectors", metavar="PATH", help="regenerate and compare the vectors")
    action.add_argument("--self-check", action="store_true", help="run the TAP self-check")
    args = parser.parse_args(argv)
    try:
        if args.self_check:
            return self_check()
        if args.emit_program_block:
            sys.stdout.write(program_block())
        elif args.emit_vectors:
            pathlib.Path(args.emit_vectors).write_text(vectors_text(), encoding="utf-8")
        elif args.check_vectors:
            differing = check_vectors_file(args.check_vectors)
            if differing is not None:
                print("vectors_mismatch:" + differing, file=sys.stderr)
                return 1
        elif not check_program_file(args.check_program):
            print("program_table_mismatch", file=sys.stderr)
            return 1
    except OracleError as error:
        print("oracle_error:" + str(error), file=sys.stderr)
        return 1
    except (OSError, UnicodeDecodeError, ValueError) as error:
        print("oracle_input_error:" + type(error).__name__, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
