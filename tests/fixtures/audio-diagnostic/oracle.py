#!/usr/bin/env python3
"""Reference generator for the original SH-2 audio diagnostic (profile 5).

This is an independent reference generator. It is authored from the recorded
model policy in docs/audio-profile.md (the AUD-15 record) and the paraphrased
SCSP manual facts carried there, and computes every expected value from stated
integer formulas. It imports only argparse, hashlib, json, pathlib and sys,
never loads or runs the core, and reads only the fixture files named on its
command line. Its independence is limited to sharing no code with the core: the
same project authored both (Phase 15 context, adversarial item 4).

The module is importable. The audio contract runner calls frames_for_ticks,
first_sounding_frame, build_vectors, program_block and table_sha256, and
compares manifest.json "audio_scenario" with SCENARIO and "waveform" with
waveform_record().
"""

import argparse
import hashlib
import json
import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
SCRIPT = "tests/fixtures/audio-diagnostic/oracle.py"
PROGRAM = "tests/fixtures/audio-diagnostic/program.s"
VECTORS = "tests/fixtures/audio-diagnostic/expected-vectors.json"

CADENCE_DEFAULT = 512  # synthetic policy, VS_AUDIO_TICKS_PER_FRAME (not hardware timing)
PARTITION_TICKS = 32768
SOUNDING_FRAMES = 260
MIN_IDLE_PREFIX = 2
FILE_LIMIT = 64 * 1024
WORDS_PER_LINE = 8
BEGIN_MARKER = ("/* BEGIN GENERATED audio tables: tests/fixtures/audio-diagnostic/oracle.py; "
                "do not edit */")
END_MARKER = "/* END GENERATED audio tables */"
SOURCE_BASE = "https://www.infochunk.com/saturn/segahtml_en/hard/scsp/hon/"


class OracleError(Exception):
    """A stated formula, policy or file precondition does not hold."""


def require(condition, code):
    if not condition:
        raise OracleError(code)


def is_int(value):
    return type(value) is int


# Waveform tables, in sound RAM order. Every sample comes from the formula text.
WAVEFORM_ORDER = ["square16", "triangle8"]
WAVEFORMS = {
    "square16": {
        "kind": "square",
        "formula": "sample(i) = -a if (2*i)//n == 0 else a, for i in 0..n-1 (negative half first)",
        "n": 128,
        "a": 8192,
        "pcm_bits": 16,
        "sound_ram_offset": "0x0000",
        "words": 128,
        "packing": "one big-endian two's-complement word per sample",
    },
    "triangle8": {
        "kind": "triangle",
        "formula": ("h = n//2; sample(i) = a - (2*a*abs(i-h))//h, for i in 0..n-1 "
                    "(i=0 gives -a, i=h gives +a; exact because h divides 2*a)"),
        "n": 128,
        "a": 64,
        "pcm_bits": 8,
        "sound_ram_offset": "0x0100",
        "words": 64,
        "packing": "two two's-complement bytes per word; sample 2k at the even (high) byte",
    },
}

# Pinned Plan 01 partitions (tests/audio_profile_contract.c check_partitions).
PARTITIONS = [
    ("regular_4096", "8 advances of 4096 ticks"),
    ("frame_512", "64 advances of 512 ticks"),
    ("carry_511", "64 advances of 511 ticks, then 64 advances of 1 tick"),
    ("tiny_1", "32768 advances of 1 tick"),
    ("irregular", "the cycle 3, 1, 17, 2, 31 repeated, last chunk truncated to total 32768"),
]

BIT_BASIS = "bits [I] slot_bit_positions"
EG_STUB = {"ar": 31, "d1r": 0, "d2r": 0, "eghold": 0, "dl": 0, "rr": 31, "krs": 15, "lpslnk": 0}


def _write(address, value, label):
    return {"address": address, "width": 2, "value": value, "label": label}


SCENARIO = {
    "name": "diagnostic_keyon_mix",
    "program": PROGRAM,
    "sound_ram_window": ["0x25a00000", "0x25a80000"],
    "scsp_register_window": ["0x25b00000", "0x25b00ee4"],
    "bit_positions": ("[I] field bit positions are derived MSB-first from the register layout "
                      "tables (docs/audio-profile.md slot_bit_positions); the pages do not state them"),
    "access": "every sound access is one aligned 16-bit store or load (access_width)",
    "writes": [
        _write("0x25b00400", "0x0200",
               "common +400: MEM4MB=1, DAC18B=0, MVOL=0; first sound access (meminit_gate); " + BIT_BASIS),
        _write("0x25b00000", "0x0820",
               "slot 0 +00: KYONB=1, SBCTL=0, SSCTL=0, LPCTL=1 normal loop, PCM8B=0, SA[19:16]=0; " + BIT_BASIS),
        _write("0x25b00002", "0x0000", "slot 0 +02: SA[15:0]=0x0000, square16 at sound RAM +0x0000"),
        _write("0x25b00004", "0x0000", "slot 0 +04: LSA=0"),
        _write("0x25b00006", "0x0080", "slot 0 +06: LEA=128, exclusive (loop_end)"),
        _write("0x25b00008", "0x001f", "slot 0 +08: D2R=0, D1R=0, EGHOLD=0, AR=1Fh (eg_stub); " + BIT_BASIS),
        _write("0x25b0000a", "0x3c1f", "slot 0 +0A: LPSLNK=0, KRS=Fh, DL=0, RR=1Fh (eg_stub); " + BIT_BASIS),
        _write("0x25b0000c", "0x0000", "slot 0 +0C: STWINH=0, SDIR=0, TL=0 unity; " + BIT_BASIS),
        _write("0x25b00010", "0x0000", "slot 0 +10: OCT=0, FNS=0, step 1 (pitch_step); " + BIT_BASIS),
        _write("0x25b00014", "0x0000", "slot 0 +14: ISEL=0, IMXL=0, no DSP mix; " + BIT_BASIS),
        _write("0x25b00016", "0xe000",
               "slot 0 +16: DISDL=7 unity, DIPAN=0 centre, EFSDL=0, EFPAN=0; " + BIT_BASIS),
        _write("0x25b00020", "0x0810",
               "slot 1 +00: KYONB=1, SBCTL=0, SSCTL=0, LPCTL=0 loop off, PCM8B=1, SA[19:16]=0; " + BIT_BASIS),
        _write("0x25b00022", "0x0100", "slot 1 +02: SA[15:0]=0x0100, triangle8 at sound RAM +0x0100"),
        _write("0x25b00024", "0x0000", "slot 1 +04: LSA=0"),
        _write("0x25b00026", "0x0080", "slot 1 +06: LEA=128, exclusive (loop_end)"),
        _write("0x25b00028", "0x001f", "slot 1 +08: D2R=0, D1R=0, EGHOLD=0, AR=1Fh (eg_stub); " + BIT_BASIS),
        _write("0x25b0002a", "0x3c1f", "slot 1 +0A: LPSLNK=0, KRS=Fh, DL=0, RR=1Fh (eg_stub); " + BIT_BASIS),
        _write("0x25b0002c", "0x0010",
               "slot 1 +0C: STWINH=0, SDIR=0, TL bit 4, a nominal -6 dB weight [S M p04_24] applied as "
               "exact integer halving under model policy tl_bit4_half; " + BIT_BASIS),
        _write("0x25b00030", "0x0000", "slot 1 +10: OCT=0, FNS=0, step 1 (pitch_step); " + BIT_BASIS),
        _write("0x25b00034", "0x0000", "slot 1 +14: ISEL=0, IMXL=0, no DSP mix; " + BIT_BASIS),
        _write("0x25b00036", "0xe000",
               "slot 1 +16: DISDL=7 unity, DIPAN=0 centre, EFSDL=0, EFPAN=0; " + BIT_BASIS),
        _write("0x25b00400", "0x020f", "common +400: MEM4MB=1, DAC18B=0, MVOL=Fh 0 dB [S M p01_30]; " + BIT_BASIS),
        _write("0x25b00000", "0x1820",
               "slot 0 +00 at keyon_store: KYONEX=1 keys on every slot whose KYONB=1 [S M p04_21]; "
               "KYONB=1 and LPCTL=1 unchanged; " + BIT_BASIS),
    ],
    "copy": {
        "after_write_index": 0,
        "source_symbol": "audio_tables",
        "end_symbol": "audio_tables_end",
        "destination": "0x25a00000",
        "pre_instructions": 6,
        "copy_iterations": 192,
        "body_instructions": 6,
        "post_instructions": 66,
        "ordinal_rule": ("keyon_ordinal = pre_instructions + copy_iterations*body_instructions + "
                         "post_instructions; pre counts _start up to copy_loop, post counts "
                         "copy_loop_end through keyon_store inclusive"),
    },
    "slots": [
        {"slot": 0, "waveform": "square16", "kyonb": 1, "sbctl": 0, "ssctl": 0, "lpctl": 1,
         "pcm8b": 0, "sa": "0x00000", "lsa": 0, "lea": 128, "eg": EG_STUB, "stwinh": 0, "sdir": 0,
         "tl": 0, "oct": 0, "fns": 0, "isel": 0, "imxl": 0, "disdl": 7, "dipan": 0, "efsdl": 0,
         "efpan": 0},
        {"slot": 1, "waveform": "triangle8", "kyonb": 1, "sbctl": 0, "ssctl": 0, "lpctl": 0,
         "pcm8b": 1, "sa": "0x00100", "lsa": 0, "lea": 128, "eg": EG_STUB, "stwinh": 0, "sdir": 0,
         "tl": 16, "oct": 0, "fns": 0, "isel": 0, "imxl": 0, "disdl": 7, "dipan": 0, "efsdl": 0,
         "efpan": 0},
    ],
    "keyon": {"symbol": "keyon_store", "write_index": 22},
    "terminal": "bra_self",
    "policy_rows": ["cadence", "tick_carry", "keyon_frame", "pitch_step", "pcm8_expansion",
                    "tl_bit4_half", "unity_mapping", "eg_stub", "mix_sum", "rounding", "loop_end",
                    "loop_off_silence"],
}


def square(n, a):
    """Negative half first; the half selector is exact because n is even."""
    require(is_int(n) and is_int(a) and n >= 2 and n % 2 == 0 and a > 0, "square_parameters")
    return [-a if (2 * i) // n == 0 else a for i in range(n)]


def triangle(n, a):
    """-a at i=0, +a at i=h; every division by h is required to be exact."""
    require(is_int(n) and is_int(a) and n >= 2 and n % 2 == 0 and a > 0, "triangle_parameters")
    h = n // 2
    samples = []
    for i in range(n):
        numerator = 2 * a * abs(i - h)
        require(numerator % h == 0, "triangle_inexact_division")
        samples.append(a - numerator // h)
    return samples


def pack16(samples):
    """One big-endian two's-complement word per 16-bit sample."""
    require(all(is_int(s) and -32768 <= s <= 32767 for s in samples), "pcm16_range")
    return [s & 0xFFFF for s in samples]


def pack8(samples):
    """Two 8-bit samples per word: sample 2k in the high byte (even address), 2k+1 low."""
    require(len(samples) % 2 == 0, "pcm8_pairing")
    require(all(is_int(s) and -128 <= s <= 127 for s in samples), "pcm8_range")
    return [((samples[k] & 0xFF) << 8) | (samples[k + 1] & 0xFF) for k in range(0, len(samples), 2)]


def waveform_words(name):
    spec = WAVEFORMS[name]
    if spec["kind"] == "square":
        samples = square(spec["n"], spec["a"])
    else:
        samples = triangle(spec["n"], spec["a"])
    words = pack16(samples) if spec["pcm_bits"] == 16 else pack8(samples)
    require(len(words) == spec["words"], "waveform_word_count:" + name)
    return words


def table_words():
    words = []
    for name in WAVEFORM_ORDER:
        require(len(words) * 2 == int(WAVEFORMS[name]["sound_ram_offset"], 16),
                "waveform_layout:" + name)
        words.extend(waveform_words(name))
    return words


def words_bytes(words):
    return b"".join(word.to_bytes(2, "big") for word in words)


def table_sha256():
    return hashlib.sha256(words_bytes(table_words())).hexdigest()


def frames_for_ticks(ticks, cadence):
    """Policy tick_carry: total frames are floor(total ticks / cadence) for any partition."""
    require(is_int(ticks) and is_int(cadence) and ticks >= 0 and cadence > 0, "frames_for_ticks_arguments")
    return ticks // cadence


def keyon_ordinal(scenario):
    """1-based attempted dispatch of keyon_store in the straight-line diagnostic."""
    copy = scenario["copy"]
    fields = ("pre_instructions", "copy_iterations", "body_instructions", "post_instructions")
    require(all(is_int(copy[name]) and copy[name] > 0 for name in fields), "keyon_ordinal_fields")
    return (copy["pre_instructions"] + copy["copy_iterations"] * copy["body_instructions"] +
            copy["post_instructions"])


def first_sounding_frame(t, cadence):
    """Policy keyon_frame: a KYONEX store at ordinal T first sounds in frame (T-1)//cadence."""
    require(is_int(t) and is_int(cadence) and t >= 1 and cadence > 0, "first_sounding_frame_arguments")
    return (t - 1) // cadence


def slot_register_words(slot):
    """The ten admitted slot register words (offset -> value) encoded from slot parameters."""
    eg = slot["eg"]
    sa = int(slot["sa"], 16)
    return {
        0x00: (slot["kyonb"] << 11) | (slot["sbctl"] << 9) | (slot["ssctl"] << 7) |
              (slot["lpctl"] << 5) | (slot["pcm8b"] << 4) | ((sa >> 16) & 0xF),
        0x02: sa & 0xFFFF,
        0x04: slot["lsa"],
        0x06: slot["lea"],
        0x08: (eg["d2r"] << 11) | (eg["d1r"] << 6) | (eg["eghold"] << 5) | eg["ar"],
        0x0A: (eg["lpslnk"] << 14) | (eg["krs"] << 10) | (eg["dl"] << 5) | eg["rr"],
        0x0C: (slot["stwinh"] << 9) | (slot["sdir"] << 8) | slot["tl"],
        0x10: ((slot["oct"] & 0xF) << 11) | slot["fns"],
        0x14: (slot["isel"] << 3) | slot["imxl"],
        0x16: (slot["disdl"] << 13) | (slot["dipan"] << 8) | (slot["efsdl"] << 5) | slot["efpan"],
    }


def expected_writes(scenario):
    """Register stores implied by the slot parameters, in program order (address, value)."""
    writes = [(0x25B00400, 0x0200)]
    for slot in scenario["slots"]:
        base = 0x25B00000 + slot["slot"] * 0x20
        for offset, value in slot_register_words(slot).items():
            writes.append((base + offset, value))
    writes.append((0x25B00400, 0x020F))
    writes.append((0x25B00000, slot_register_words(scenario["slots"][0])[0x00] | (1 << 12)))
    return writes


def validate_scenario(scenario):
    """Require the admitted PCM subset and stores that match the rendered slot parameters."""
    slots = scenario["slots"]
    require(isinstance(slots, list) and [slot["slot"] for slot in slots] == [0, 1], "scenario_slots")
    for slot in slots:
        spec = WAVEFORMS[slot["waveform"]]
        require(int(slot["sa"], 16) == int(spec["sound_ram_offset"], 16), "scenario_sa")
        require(slot["pcm8b"] == (1 if spec["pcm_bits"] == 8 else 0), "scenario_pcm8b")
        require(slot["eg"] == EG_STUB, "scenario_eg_stub")
        require(slot["kyonb"] == 1 and slot["sbctl"] == 0 and slot["ssctl"] == 0, "scenario_control")
        require(slot["lpctl"] in (0, 1), "scenario_loop_mode")
        require(is_int(slot["lsa"]) and is_int(slot["lea"]) and 0 <= slot["lsa"] < slot["lea"] <= spec["n"],
                "scenario_loop_points")
        require(slot["oct"] == 0 and slot["fns"] == 0, "scenario_pitch")
        require(slot["tl"] in (0, 16) and slot["sdir"] == 0 and slot["stwinh"] == 0, "scenario_level")
        require(slot["disdl"] == 7 and slot["dipan"] == 0 and slot["efsdl"] == 0 and
                slot["efpan"] == 0 and slot["isel"] == 0 and slot["imxl"] == 0, "scenario_mix")
    stores = [(int(item["address"], 16), int(item["value"], 16)) for item in scenario["writes"]]
    require(all(item["width"] == 2 for item in scenario["writes"]), "scenario_width")
    require(stores == expected_writes(scenario), "scenario_writes")
    copy = scenario["copy"]
    require(copy["after_write_index"] == 0 and copy["body_instructions"] == 6, "scenario_copy")
    require(copy["copy_iterations"] == len(table_words()), "scenario_copy_iterations")
    require(scenario["keyon"]["write_index"] == len(scenario["writes"]) - 1, "scenario_keyon")
    require(scenario["terminal"] == "bra_self", "scenario_terminal")


def trunc_div(numerator, divisor):
    """Integer division truncating toward zero (gain_division), never floor: trunc_div(-3, 2) == -1."""
    require(is_int(numerator) and is_int(divisor) and divisor >= 1, "trunc_div_arguments")
    quotient = abs(numerator) // divisor
    return quotient if numerator >= 0 else -quotient


def signed16(high, low):
    value = (high << 8) | low
    return value - 0x10000 if value >= 0x8000 else value


def signed8(byte):
    return byte - 0x100 if byte >= 0x80 else byte


def slot_sample(slot, ram, k):
    """Output of one keyed-on slot k frames after its first sounding frame, before mixing."""
    if slot["lpctl"] == 1:
        # loop_end: LEA is exclusive and a normal loop wraps to LSA (step 1, so no overshoot).
        index = k if k < slot["lea"] else slot["lsa"] + (k - slot["lsa"]) % (slot["lea"] - slot["lsa"])
    elif k < slot["lea"]:
        index = k
    else:
        return 0  # loop_off_silence: ended loop-off playback contributes zero
    sa = int(slot["sa"], 16)
    if slot["pcm8b"]:
        value = signed8(ram[sa + index]) * 256  # pcm8_expansion: x*256
    else:
        value = signed16(ram[sa + 2 * index], ram[sa + 2 * index + 1])
    if slot["tl"] == 16:
        require(value % 2 == 0, "tl_bit4_half_inexact")
        value = trunc_div(value, 2)  # tl_bit4_half: exact integer halving (nominal -6 dB weight)
    return value  # TL=0, EG stub at full level, DISDL=7 and DIPAN=0 are unity (unity_mapping)


def render(scenario, cadence, frame_count):
    """Expected stream frames 0..frame_count-1 as [L, R] for the diagnostic scenario."""
    validate_scenario(scenario)
    require(is_int(frame_count) and frame_count >= 0, "render_frame_count")
    ram = words_bytes(table_words())  # sound RAM 0x25a00000 + offset after the copy loop
    f0 = first_sounding_frame(keyon_ordinal(scenario), cadence)
    frames = []
    for frame in range(frame_count):
        if frame < f0:
            frames.append([0, 0])
            continue
        mixed = 0
        for slot in scenario["slots"]:
            mixed += slot_sample(slot, ram, frame - f0)  # mix_sum in int32, no headroom scaling
        require(-32768 <= mixed <= 32767, "mix_out_of_range")
        frames.append([mixed, mixed])  # DIPAN 0 is centre and MVOL Fh is 0 dB: L == R
    return frames


def waveform_record():
    tables = {}
    for name in WAVEFORM_ORDER:
        tables[name] = dict(WAVEFORMS[name])
    return {
        "generator": SCRIPT,
        "order": list(WAVEFORM_ORDER),
        "tables": tables,
        "table_words": len(table_words()),
        "table_sha256": table_sha256(),
    }


def program_block():
    """The exact text program.s carries between the BEGIN and END GENERATED markers."""
    lines = ["audio_tables:"]
    for name in WAVEFORM_ORDER:
        spec = WAVEFORMS[name]
        words = waveform_words(name)
        lines.append("    /* " + name + ": " + spec["kind"] + " n=" + str(spec["n"]) + " a=" + str(spec["a"]) +
                     ", " + str(len(words)) + " words for sound RAM +" + spec["sound_ram_offset"] + " */")
        for start in range(0, len(words), WORDS_PER_LINE):
            chunk = words[start:start + WORDS_PER_LINE]
            lines.append("    .word " + ", ".join("0x%04x" % word for word in chunk))
    lines.append("audio_tables_end:")
    return "".join(line + "\n" for line in lines)


def extract_block(text):
    lines = text.split("\n")
    begin = [index for index, line in enumerate(lines) if line == BEGIN_MARKER]
    end = [index for index, line in enumerate(lines) if line == END_MARKER]
    require(len(begin) == 1 and len(end) == 1 and begin[0] < end[0], "program_markers")
    return "".join(line + "\n" for line in lines[begin[0] + 1:end[0]])


SOURCE_BASIS = [
    {"url": SOURCE_BASE + "p04_21.htm",
     "facts": ("KYONEX written as 1 in any slot keys on or off every slot by its KYONB; PCM8B selects 16-bit "
               "or 8-bit two's-complement samples; SA is a byte address and LSA and LEA count samples from "
               "SA; with LPCTL=0 playback ends when the read point reaches LEA.")},
    {"url": SOURCE_BASE + "p04_24.htm",
     "facts": ("Each TL bit adds a fixed nominal attenuation; bit 4 is a nominal -6 dB weight (amplitude "
               "ratio about 0.5012) and TL=0 is no attenuation.")},
    {"url": SOURCE_BASE + "p04_27.htm",
     "facts": ("DISDL 7 is 0 dB and 0 mutes the direct output; DIPAN 00h is centre with both sides at 0 dB; "
               "EFSDL and EFPAN apply to the effect output only.")},
    {"url": SOURCE_BASE + "p01_30.htm",
     "facts": "MVOL 0 gives no output and Fh is 0 dB, the normal setting."},
    {"url": SOURCE_BASE + "p01_20.htm",
     "facts": ("After reset the main side writes 0200h to the common register at +400h (MEM4MB=1, "
               "DAC18B=0); operation is not guaranteed without that write.")},
    {"url": SOURCE_BASE + "p01_10.htm",
     "facts": ("Sound RAM is 512 KB at 25A00000h and the control registers start at 25B00000h on the main "
               "side; main-side byte access is prohibited; the even address holds the high byte.")},
    {"url": "docs/audio-profile.md",
     "facts": ("Model-policy rows applied here: cadence, tick_carry, keyon_frame, pitch_step, "
               "pcm8_expansion, tl_bit4_half, unity_mapping, eg_stub, mix_sum, rounding, loop_off_silence; "
               "inference row loop_end. The manual facts above are carried from the 2026-11-23 discuss "
               "notes, paraphrased, and were not re-read in Phase 15.")},
]


def build_vectors(cadence=CADENCE_DEFAULT):
    """Expected-vectors document (vdp1 schema shape) for the given cadence."""
    require(is_int(cadence) and cadence > 0, "cadence_not_positive")
    t = keyon_ordinal(SCENARIO)
    f0 = first_sounding_frame(t, cadence)
    require(f0 >= MIN_IDLE_PREFIX, "idle_prefix_below_two_frames")
    frames = render(SCENARIO, cadence, f0 + SOUNDING_FRAMES)
    require(all(frame == [0, 0] for frame in frames[:f0]), "idle_prefix_not_silent")
    sounding = frames[f0:]
    require(all(frame != [0, 0] for frame in sounding[:128]), "mixed_frame_silent")
    lea = SCENARIO["slots"][1]["lea"]
    peak = max(abs(frame[0]) for frame in sounding)
    require(peak <= 16384, "mix_exceeds_16384")
    stream_cases = []
    for name, schedule in PARTITIONS:
        stream_cases.append({
            "id": "partition_" + name,
            "activation_phase": 15,
            "status": "active_phase_15",
            "literal_case": {"partition": name, "schedule": schedule, "ticks": PARTITION_TICKS,
                             "frames": frames_for_ticks(PARTITION_TICKS, cadence), "samples": "all_zero"},
            "derivation": ("Recorded tick_carry and cadence policy: total frames are floor(total ticks "
                           "over the cadence) for every partition, and Phase 15 emits idle zero frames."),
            "assertion_owner": "audio_profile_contract:check_partitions",
        })
    slot_case = {
        "id": "diagnostic_keyon_mix",
        "activation_phase": 16,
        "status": "active_phase_16",
        "literal_case": {
            "keyon_ordinal": t,
            "idle_prefix_frames": f0,
            "first_sounding_frame": f0,
            "frame_count": len(sounding),
            "frames_meaning": "frames[i] is stream frame idle_prefix_frames + i; every earlier frame is [0, 0]",
            "frames": sounding,
        },
        "derived": {
            "square_period_frames": WAVEFORMS["square16"]["n"],
            "slot1_silent_from_frame": f0 + lea,
            "slot1_relative_gain": {
                "ratio": [1, 2],
                "policy": "tl_bit4_half",
                "nominal": "TL bit 4, a nominal -6 dB weight (M p04_24)",
                "tolerance": ("0.24 percent or 0.021 dB against the nominal; at most 20 LSB at the peak "
                              "slot-1 input of 16384"),
            },
            "peak_magnitude": peak,
            "left_equals_right": all(frame[0] == frame[1] for frame in sounding),
        },
        "derivation": ("Frame f0 = (T-1)//cadence is the first sounding frame (keyon_frame) and outputs sample "
                       "index 0. Frame f0+k is L = R = square16[k mod 128] (slot 0: TL=0, normal loop, LSA=0, "
                       "LEA=128 exclusive) plus, for k < 128 only, trunc_div(triangle8[k]*256, 2) (slot 1: "
                       "pcm8_expansion, TL bit 4 as exact halving under tl_bit4_half, loop off and silent from "
                       "k=128 under loop_off_silence). DISDL=7, DIPAN=0 and MVOL=Fh are unity; slots sum in "
                       "int32 (mix_sum) and stay within 16384 in magnitude."),
        "assertion_owner": "audio_profile_contract:diagnostic_vector",
    }
    waveforms = {}
    for name in WAVEFORM_ORDER:
        spec = WAVEFORMS[name]
        waveforms[name] = {"formula": spec["formula"], "n": spec["n"], "a": spec["a"],
                           "sha256": hashlib.sha256(words_bytes(waveform_words(name))).hexdigest()}
    return {
        "schema_version": 1,
        "expectation_origin": "independent_reference_generator_and_recorded_model_policy",
        "authorship": ("Generated by " + SCRIPT + " from stated integer formulas and the recorded model "
                       "policy in docs/audio-profile.md. No core output supplies expectations; the generator "
                       "shares no code with the core and the same project authored both."),
        "generator": {"script": SCRIPT, "cadence_parameter": cadence,
                      "command": ("python3 -I " + SCRIPT + " --cadence " + str(cadence) +
                                  " --emit-vectors " + VECTORS)},
        "execution_status": {"stream": "active_phase_15", "slots": "active_phase_16"},
        "cadence": {"ticks_per_frame": cadence, "label": "synthetic policy",
                    "constant": "VS_AUDIO_TICKS_PER_FRAME"},
        "formats": {
            "frame": "S16 native-endian interleaved L,R",
            "frames_literal": "[L, R] signed integers",
            "tables": "16-bit two's complement big-endian words; 8-bit pairs, even address high byte",
        },
        "source_basis": SOURCE_BASIS,
        "waveforms": waveforms,
        "table_sha256": table_sha256(),
        "scenario": SCENARIO,
        "stream_cases": stream_cases,
        "slot_cases": [slot_case],
        "diagnostic_owned_sequence": {
            "source": PROGRAM,
            "symbols": ["audio_tables", "copy_loop", "copy_loop_end", "keyon_store", "audio_code_end"],
            "execution": "active_phase_16",
        },
        "evidence_limits": [
            "Claims only relative gain, period, loop position and silence; no absolute amplitude, 44.1 kHz "
            "output timing or DAC level.",
            "The key-on frame, the 8-bit x*256 expansion and the exact TL bit-4 halving are model policy; the "
            "Phase 16 diagnostic vector observes the first two against the model, not against hardware.",
            "Vectors are generated from formulas and recorded policy, not observed from hardware or any "
            "emulator; they are not hardware truth.",
            "Stream cases are active from Phase 15; slot cases are executed by audio_profile_contract from "
            "Phase 16.",
        ],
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


def vectors_text(cadence=CADENCE_DEFAULT):
    return dump_json(build_vectors(cadence)) + "\n"


def read_bounded(path):
    with pathlib.Path(path).open("rb") as stream:
        data = stream.read(FILE_LIMIT + 1)
    require(len(data) <= FILE_LIMIT, "file_too_large")
    return data


def parse_json(data):
    def pairs(items):
        result = {}
        for key, item in items:
            require(key not in result, "duplicate_json_key")
            result[key] = item
        return result

    def constant(name):
        raise OracleError("non_finite_json_number:" + name)

    return json.loads(data.decode("utf-8", errors="strict"), object_pairs_hook=pairs,
                      parse_constant=constant)


def compare_vectors(committed, expected):
    """Return None when equal, else the first differing case id (cases first) or top-level key."""
    if not isinstance(committed, dict):
        return "document"
    for key in ("stream_cases", "slot_cases"):
        cases = committed.get(key)
        if not isinstance(cases, list):
            return key
        by_id = {}
        for case in cases:
            if not isinstance(case, dict) or not isinstance(case.get("id"), str) or case["id"] in by_id:
                return key
            by_id[case["id"]] = case
        expected_ids = [case["id"] for case in expected[key]]
        for case in expected[key]:
            if by_id.get(case["id"]) != case:
                return case["id"]
        for case_id in by_id:
            if case_id not in expected_ids:
                return case_id
    for key in list(expected) + [key for key in committed if key not in expected]:
        if key not in committed or key not in expected or committed[key] != expected[key]:
            return key
    return None


def check_vectors_file(path, cadence):
    """Return None when the file equals the regenerated vectors byte for byte, else a case id."""
    data = read_bounded(path)
    expected = build_vectors(cadence)
    differing = compare_vectors(parse_json(data), expected)
    if differing is None and data != (dump_json(expected) + "\n").encode("utf-8"):
        differing = "serialization"
    return differing


def check_program_file(path):
    text = read_bounded(path).decode("utf-8", errors="strict")
    return extract_block(text) == program_block()


# Self-check: the plan's behavior cases, reported as TAP.

def expect(condition, label):
    if not condition:
        raise AssertionError(label)


def expect_refused(action, label):
    try:
        action()
    except OracleError:
        return
    raise AssertionError(label + "_accepted")


def check_waveform_values():
    sq = square(128, 8192)
    tri = triangle(128, 64)
    expect(len(sq) == 128 and sq[0] == -8192 and sq[63] == -8192 and sq[64] == 8192 and
           sq[127] == 8192, "square_values")
    expect(len(tri) == 128 and tri[0] == -64 and tri[1] == -62 and tri[64] == 64 and
           tri[127] == -62, "triangle_values")
    expect(pack8([-64, -62]) == [0xC0C2] and pack16([-8192, 8192]) == [0xE000, 0x2000], "packing")
    expect_refused(lambda: triangle(128, 65), "inexact_triangle_division")
    expect_refused(lambda: square(127, 8192), "odd_square_period")
    expect_refused(lambda: pack8([128, 0]), "pcm8_range")


def check_frame_counts():
    expect(frames_for_ticks(32768, 512) == 64, "frames_32768")
    expect(frames_for_ticks(511, 512) == 0, "frames_511")
    expect(first_sounding_frame(512, 512) == 0, "first_frame_512")
    expect(first_sounding_frame(513, 512) == 1, "first_frame_513")
    expect(first_sounding_frame(1, 512) == 0 and first_sounding_frame(1025, 512) == 2, "first_frame_edges")
    expect_refused(lambda: frames_for_ticks(1, 0), "zero_cadence")
    expect_refused(lambda: first_sounding_frame(0, 512), "zero_ordinal")


def check_trunc_div():
    """gain_division truncates toward zero; the negative-odd control shows floor division differs."""
    expect(trunc_div(-3, 2) == -1 and -3 // 2 == -2, "negative_odd_truncates")
    expect(trunc_div(3, 2) == 1 and trunc_div(-256, 512) == 0 and trunc_div(0, 4) == 0, "trunc_div_values")
    expect(trunc_div(-16384, 2) == -16384 // 2, "even_halving_matches_floor")
    expect_refused(lambda: trunc_div(1, 0), "zero_divisor")
    expect_refused(lambda: trunc_div(1, -2), "negative_divisor")


def check_render_policy():
    t = keyon_ordinal(SCENARIO)
    f0 = (t - 1) // 512
    count = f0 + SOUNDING_FRAMES + 40
    frames = render(SCENARIO, 512, count)
    sq = square(128, 8192)
    tri = triangle(128, 64)
    expect(f0 >= MIN_IDLE_PREFIX, "idle_prefix_too_short")
    expect(len(frames) == count, "frame_count")
    expect(all(frame == [0, 0] for frame in frames[:f0]), "idle_prefix")
    for k in range(count - f0):
        value = sq[k % 128] + ((tri[k] * 256) // 2 if k < 128 else 0)
        expect(frames[f0 + k] == [value, value], "frame_" + str(f0 + k))
    expect(frames[f0] == [-16384, -16384], "first_sounding_value")
    expect(all(frame != [0, 0] for frame in frames[f0:f0 + 128]), "silent_mixed_frame")


def check_scenario_consistency():
    validate_scenario(SCENARIO)
    copy = SCENARIO["copy"]
    expect(keyon_ordinal(SCENARIO) == copy["pre_instructions"] + 192 * 6 + copy["post_instructions"],
           "keyon_ordinal_rule")
    expect(len(table_words()) == 192 == copy["copy_iterations"], "copy_iterations")
    mutated = json.loads(json.dumps(SCENARIO))
    mutated["writes"][17]["value"] = "0x0000"
    expect_refused(lambda: validate_scenario(mutated), "changed_tl_write")
    mutated = json.loads(json.dumps(SCENARIO))
    mutated["slots"][1]["dipan"] = 1
    expect_refused(lambda: validate_scenario(mutated), "unadmitted_pan")


def check_vectors_regenerate(vectors_path):
    expect(check_vectors_file(vectors_path, 512) is None, "committed_vectors_mismatch")
    committed = parse_json(read_bounded(vectors_path))
    expect(compare_vectors(committed, build_vectors(513)) is not None, "cadence_513_matches")
    flipped = json.loads(json.dumps(committed))
    frame = flipped["slot_cases"][0]["literal_case"]["frames"][5]
    frame[0] = -frame[0]
    expect(compare_vectors(flipped, build_vectors(512)) == "diagnostic_keyon_mix", "flipped_sample")


def check_program_block(program_path):
    text = read_bounded(program_path).decode("utf-8", errors="strict")
    expect(extract_block(text) == program_block(), "program_table_mismatch")
    mutated = text.replace(".word 0xe000,", ".word 0xe001,", 1)
    expect(mutated != text and extract_block(mutated) != program_block(), "changed_word_accepted")


def self_check(program_path, vectors_path):
    cases = [
        ("waveform_values", check_waveform_values),
        ("frame_counts", check_frame_counts),
        ("trunc_div", check_trunc_div),
        ("render_policy", check_render_policy),
        ("scenario_consistency", check_scenario_consistency),
        ("vectors_regenerate", lambda: check_vectors_regenerate(vectors_path)),
        ("program_block", lambda: check_program_block(program_path)),
    ]
    print("TAP version 13")
    print("1.." + str(len(cases)))
    failed = 0
    for number, (name, check) in enumerate(cases, 1):
        try:
            check()
        except (AssertionError, OracleError, OSError, ValueError, KeyError, IndexError, TypeError) as error:
            failed += 1
            print("not ok " + str(number) + " - " + name)
            print("# " + type(error).__name__ + ": " + str(error))
        else:
            print("ok " + str(number) + " - " + name)
    print("# oracle self-check: " + ("PASS" if failed == 0 else "FAIL " + str(failed)))
    return 0 if failed == 0 else 1


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--cadence", type=int, default=CADENCE_DEFAULT,
                        help="ticks per frame (default 512, synthetic policy)")
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--emit-vectors", metavar="PATH", help="write expected vectors")
    action.add_argument("--check-vectors", metavar="PATH", help="regenerate and compare vectors")
    action.add_argument("--emit-program-block", action="store_true", help="print the table block")
    action.add_argument("--check-program", metavar="PATH", help="compare the generated block")
    action.add_argument("--print-scenario", action="store_true",
                        help="print manifest audio_scenario and waveform records")
    action.add_argument("--self-check", action="store_true", help="run the TAP self-check")
    args = parser.parse_args(argv)
    if args.cadence <= 0:
        parser.error("--cadence must be positive")
    try:
        if args.emit_vectors:
            pathlib.Path(args.emit_vectors).write_text(vectors_text(args.cadence), encoding="utf-8")
        elif args.check_vectors:
            differing = check_vectors_file(args.check_vectors, args.cadence)
            if differing is not None:
                print("vectors_mismatch:" + differing, file=sys.stderr)
                return 1
        elif args.emit_program_block:
            sys.stdout.write(program_block())
        elif args.check_program:
            if not check_program_file(args.check_program):
                print("program_table_mismatch", file=sys.stderr)
                return 1
        elif args.print_scenario:
            print(dump_json({"audio_scenario": SCENARIO, "waveform": waveform_record()}))
        else:
            return self_check(HERE.joinpath("program.s"), HERE.joinpath("expected-vectors.json"))
    except OracleError as error:
        print("oracle_error:" + str(error), file=sys.stderr)
        return 1
    except (OSError, UnicodeDecodeError, ValueError) as error:
        print("oracle_input_error:" + type(error).__name__, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
