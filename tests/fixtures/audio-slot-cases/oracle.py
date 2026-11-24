#!/usr/bin/env python3
"""Reference generator for the Phase 16 slot cases (profile 5, oracle-authored scripts).

This is an independent reference generator. It is authored from the recorded
policy in docs/audio-profile.md (the AUD-15 record, its fault table and the
Phase 16 slot engine policy) and from the script contract of plan 16-06, and it
computes every expected frame with integer formulas. It imports only argparse,
hashlib, json, pathlib and sys, never loads or runs the core or the script
player, and reads or writes only the files named on its command line. Its
independence is limited to sharing no code with the core or the player: the
same project authored all three (the Phase 15 independence limit).

Model state: the register file reads zero after every load (16-CONTEXT state
decision; hardware reset values are unknown and not claimed). A case therefore
writes every admitted word of each slot it keys on, except +08/+0A of an SDIR=1
slot, and relies on zero only for the KYONB bit of untouched slots. Every sound
RAM byte a rendered frame reads must have been written by the case.

The audio slot contract runner calls case_ids, script_text, render_case,
vectors_text and trunc_div.
"""

import argparse
import hashlib
import json
import pathlib
import sys

SCRIPT = "tests/fixtures/audio-slot-cases/oracle.py"
VECTORS = "tests/fixtures/audio-slot-cases/expected-vectors.json"
CADENCE = 512  # synthetic policy, VS_AUDIO_TICKS_PER_FRAME (cadence; not hardware timing)
WINDOW = 16
POOL_EVERY = 40  # a p op follows every 40th w op, so every pc-relative literal stays in reach
MAX_OPS = 400
MAX_COUNT = 1000000
MAX_FRAMES = 2000
SCRIPT_LIMIT = 16 * 1024
FILE_LIMIT = 64 * 1024
MAX_SAMPLE_WORDS = 48
RAM_BASE = 0x25A00000
RAM_SIZE = 0x80000
REG_BASE = 0x25B00000
REG_END = 0x25B00EE4
COMMON = 0x25B00400
STRIDE = 0x20
SLOTS = 32
KYONEX = 0x1000
KYONB = 0x0800
INIT_MUTE = 0x0200  # MEM4MB=1, DAC18B=0, MVOL=0 (meminit_gate)
INIT_FULL = 0x020F  # MEM4MB=1, DAC18B=0, MVOL=Fh
EG_STUB = (0x001F, 0x3C1F)  # +08 AR=1Fh; +0A KRS=Fh, RR=1Fh (eg_stub)
CLAIMS = ("relative_gain", "period", "loop_position", "silence", "typed_fault")
# Record rows of class model-policy or inference that a case may cite as applied policy.
POLICY_ROWS = frozenset({
    "cadence", "tick_carry", "keyon_frame", "key_off_frame", "pitch_step", "oct_encoding", "tl_bit4_half",
    "level_power_of_two", "gain_division", "rounding", "unity_mapping", "eg_stub", "mix_sum",
    "mix_saturation", "loop_end", "loop_wrap", "loop_off_silence", "pcm8_expansion", "kyonex_ended_ignored",
    "kyonex_latch", "interpolation_integer_step", "slot_bit_positions", "meminit_gate", "register_subset"})
# Source-class rows a case observes against the model (never a hardware claim).
SOURCE_ROWS = frozenset({
    "sdir_bypass", "disdl_steps", "dipan_steps", "mvol_endpoints", "pitch_examples", "pcm8_format",
    "sample_addressing", "kyonex_keyed_slot", "kyonex_all_slots", "byte_order", "oct_range"})
AUTHORSHIP = ("Every expected frame, end state and digest is computed by this oracle from the recorded policy "
              "in docs/audio-profile.md and the 16-06 script contract. No core output supplies expectations.")


class OracleError(Exception):
    """A stated formula, policy or case precondition does not hold."""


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


def signed16(high, low):
    value = (high << 8) | low
    return value - 0x10000 if value >= 0x8000 else value


def signed8(byte):
    return byte - 0x100 if byte >= 0x80 else byte


def clamp16(value):
    return -32768 if value < -32768 else (32767 if value > 32767 else value)


def loop_index(step, k, lsa, lea):
    """Closed form of the normal loop (loop_end, loop_wrap): p = step*k wraps to LSA by exact modular arithmetic."""
    p = step * k
    return p if p < lea else lsa + (p - lsa) % (lea - lsa)


# Script contract: w ADDR VALUE costs 3 ticks (store on the third), n COUNT costs COUNT ticks, p costs 2.

class Script:
    def __init__(self):
        self.ops = []
        self.ticks = 0
        self.writes = 0
        self.stores = []  # (ordinal, address, value) in program order

    def w(self, address, value):
        require(is_int(address) and 0 <= address <= 0xFFFFFFFF and is_int(value) and 0 <= value <= 0xFFFF,
                "store_fields")
        self.stores.append((self.ticks + 3, address, value))  # ordinal = 1 + ticks before + 2
        self.ops.append(("w", address, value))
        self.ticks += 3
        self.writes += 1
        if self.writes % POOL_EVERY == 0:
            self.ops.append(("p",))
            self.ticks += 2
        return self.stores[-1][0]

    def n(self, count):
        require(is_int(count) and 1 <= count <= MAX_COUNT, "burn_count")
        self.ops.append(("n", count))
        self.ticks += count

    def w_at(self, ordinal, address, value):
        """Place one store at an exact 1-based tick ordinal with n filler."""
        gap = ordinal - 3 - self.ticks
        require(is_int(gap) and gap >= 0, "store_ordinal_passed")
        while gap > 0:
            chunk = min(gap, MAX_COUNT)
            self.n(chunk)
            gap -= chunk
        return self.w(address, value)

    def text(self, case_id):
        lines = ["# slot case " + case_id + " (authored by " + SCRIPT + ")"]
        for op in self.ops:
            if op[0] == "w":
                lines.append("w 0x%08x 0x%04x" % (op[1], op[2]))
            elif op[0] == "n":
                lines.append("n %d" % op[1])
            else:
                lines.append("p")
        return "\n".join(lines) + "\n"


def parse_script(text):
    """Independent re-read of a script under the tick model: store ordinals, op count and pool rule."""
    ticks, ops, writes, since_pool, stores = 0, 0, 0, 0, []
    for line in text.split("\n"):
        if line == "" or line.startswith("#"):
            continue
        fields = line.split(" ")
        ops += 1
        if fields[0] == "w" and len(fields) == 3:
            stores.append((ticks + 3, int(fields[1], 16), int(fields[2], 16)))
            ticks += 3
            writes += 1
            since_pool += 1
            require(since_pool <= POOL_EVERY, "script_pool_rule")
        elif fields[0] == "n" and len(fields) == 2:
            ticks += int(fields[1], 10)
        elif fields == ["p"]:
            ticks += 2
            since_pool = 0
        else:
            raise OracleError("script_syntax")
    return {"ticks": ticks, "ops": ops, "writes": writes, "stores": stores}


# SCSP policy model (docs/audio-profile.md). Bit positions are [I] slot_bit_positions.

def first_offender(words):
    """slot_validation: the first unadmitted word offset of a slot a KYONEX would start, else None."""
    w0, w2, w4, w6, w8, wa, wc, we, w10, w12, w14, w16 = words
    lpctl, pcm8, sdir = (w0 >> 5) & 3, (w0 >> 4) & 1, (wc >> 8) & 1
    sa = ((w0 & 0xF) << 16) | w2
    if w0 & 0xE000 or w0 & 0x0600 or w0 & 0x0180 or lpctl > 1:  # reserved, SBCTL, SSCTL, LPCTL 2/3
        return 0x00
    if not pcm8 and sa & 1:
        return 0x02
    if lpctl == 1 and not w4 < w6:
        return 0x04
    if not 1 <= w6 <= 0xFFFF or sa + w6 * (1 if pcm8 else 2) > RAM_SIZE:
        return 0x06
    if not sdir and w8 != EG_STUB[0]:
        return 0x08
    if not sdir and wa != EG_STUB[1]:
        return 0x0A
    if wc & 0xFC00 or wc & 0x0200 or (not sdir and wc & 0x000F):  # reserved, STWINH, tl_low_bits
        return 0x0C
    if we:
        return 0x0E
    if w10 & 0x8400 or (w10 >> 11) & 0xF > 7 or w10 & 0x03FF:  # reserved, negative OCT, FNS (pitch_admitted)
        return 0x10
    if w12:
        return 0x12
    if w14:
        return 0x14
    level = (w16 >> 8) & 0xF
    if w16 & 0x00FF or (level % 2 and level != 15):  # EFSDL/EFPAN, dipan_odd_steps
        return 0x16
    return None


def latch(words, frame):
    """kyonex_latch: slot fields are copied at KYONEX; later register writes do not reach the slot."""
    w0, w2, w4, w6, wc, w10, w16 = words[0], words[1], words[2], words[3], words[6], words[8], words[11]
    sdir, disdl, dipan = (wc >> 8) & 1, w16 >> 13, (w16 >> 8) & 0x1F
    tl_shift = 0 if sdir else (wc & 0xFF) >> 4  # TL bits 4-7 weigh 1, 2, 4, 8 halvings (level_power_of_two)
    shift = [tl_shift + 7 - disdl] * 2
    mute = [disdl == 0] * 2
    side = 1 if dipan & 0x10 else 0  # dipan bit 4 = 0 attenuates left
    if dipan & 0xF == 15:
        mute[side] = True
    else:
        shift[side] += (dipan & 0xF) // 2
    return {"sa": ((w0 & 0xF) << 16) | w2, "lsa": w4, "lea": w6, "lpctl": (w0 >> 5) & 3,
            "pcm8": (w0 >> 4) & 1, "step": 1 << ((w10 >> 11) & 0xF), "shift": shift, "mute": mute,
            "start": frame}


def position(slot, frame):
    """Sample index at a frame (pitch_step, loop_end), or None once loop-off playback has ended."""
    k = frame - slot["start"]
    if slot["lpctl"] == 1:
        return loop_index(slot["step"], k, slot["lsa"], slot["lea"])
    p = slot["step"] * k
    return p if p < slot["lea"] else None  # loop_off_silence


class Model:
    def __init__(self):
        self.regs = [[0] * 12 for _ in range(SLOTS)]
        self.ram = {}
        self.init = False
        self.mvol = 0
        self.slots = [None] * SLOTS  # None is IDLE; a latched dict is PLAYING (or ENDED once position is None)

    def read(self, offset):
        require(offset in self.ram, "unwritten_sample:0x%05x" % offset)
        return self.ram[offset]

    def sample(self, slot, index):
        if slot["pcm8"]:
            return signed8(self.read(slot["sa"] + index)) * 256  # pcm8_expansion
        address = slot["sa"] + 2 * index
        return signed16(self.read(address), self.read(address + 1))  # byte_order: big-endian words

    def render(self, frame):
        mixed = [0, 0]
        for slot in self.slots:
            index = None if slot is None else position(slot, frame)
            if index is None:
                continue
            x = self.sample(slot, index)
            for channel in (0, 1):
                if not slot["mute"][channel]:
                    mixed[channel] += trunc_div(x, 1 << slot["shift"][channel])  # gain_division, mix_sum
        if self.mvol == 0:
            return [0, 0]
        return [clamp16(mixed[0]), clamp16(mixed[1])]  # mix_saturation: one clamp after the int32 sum

    def kyonex(self, frame, slot_index, word0):
        """16-CONTEXT D-07 as narrowed: start KYONB=1 IDLE slots at index 0; PLAYING and ENDED KYONB=1
        slots are unchanged; KYONB=0 slots go IDLE. Validation is all-or-nothing."""
        words = [list(item) for item in self.regs]
        words[slot_index][0] = word0
        start = [s for s in range(SLOTS) if words[s][0] & KYONB and self.slots[s] is None]
        for s in start:
            offender = first_offender(words[s])
            if offender is not None:
                return ("audio_unsupported", REG_BASE + STRIDE * s + offender)
        self.regs = words
        for s in range(SLOTS):
            if not words[s][0] & KYONB:
                self.slots[s] = None
        for s in start:
            self.slots[s] = latch(words[s], frame)
        return None

    def store(self, frame, address, value):
        """One aligned word store through the fault table rows 1-8; returns None or (kind, address)."""
        if address & 1:
            return ("data_alignment", address)
        in_ram = RAM_BASE <= address < RAM_BASE + RAM_SIZE
        if not in_ram and not REG_BASE <= address < REG_END:
            return ("data_range", address)
        offset = address - (RAM_BASE if in_ram else REG_BASE)
        if not in_ram and offset < 0x400 and offset % STRIDE >= 0x18:
            return ("audio_unadmitted", address)
        if not self.init:
            if address == COMMON and value == INIT_MUTE:
                self.init = True
                self.mvol = 0
                return None
            return ("audio_uninitialized", address)
        if in_ram:
            self.ram[offset], self.ram[offset + 1] = value >> 8, value & 0xFF
            return None
        if address == COMMON:
            if value not in (INIT_MUTE, INIT_FULL):
                return ("audio_unsupported", address)
            self.mvol = value & 0xF  # MVOL is global and read every frame
            return None
        if offset > 0x400:
            return ("audio_unsupported", address)
        slot_index, word = offset // STRIDE, (offset % STRIDE) // 2
        if word == 0 and value & KYONEX:
            return self.kyonex(frame, slot_index, value & ~KYONEX & 0xFFFF)
        self.regs[slot_index][word] = value
        return None


def simulate(stores, frame_count):
    """Frame f renders after tick 512*(f+1) and sees every store with ordinal <= 512*(f+1)."""
    require(is_int(frame_count) and 1 <= frame_count <= MAX_FRAMES, "frame_count")
    model, frames, i = Model(), [], 0
    for frame in range(frame_count):
        tick = CADENCE * (frame + 1)
        while i < len(stores) and stores[i][0] <= tick:
            ordinal, address, value = stores[i]
            i += 1
            fault = model.store(frame, address, value)
            if fault is not None:
                if ordinal == tick:  # the faulting tick completes its frame from pre-fault state
                    frames.append(model.render(frame))
                require(len(frames) == ordinal // CADENCE, "fault_frame_count")
                return frames, {"ticks": ordinal, "frames": len(frames), "stop": "guest_fault",
                                "fault": fault[0], "address": "0x%08x" % fault[1]}
        frames.append(model.render(frame))
    require(i == len(stores), "store_after_last_frame")
    return frames, {"ticks": CADENCE * frame_count, "frames": frame_count, "stop": "budget_exhausted",
                    "fault": "none", "address": "none"}


# Case set. Samples are index-coded where possible so a frame value names its index.

IDX16 = [0x0100 * (i + 1) for i in range(16)]
IDX8 = [i + 1 for i in range(32)]
PAIR = [0x4000, 0xC000]  # +16384 then -16384


class Case:
    def __init__(self, case_id, claim, policy_rows, source_rows, frame_count, window_start=0):
        self.id, self.claim, self.frame_count, self.window_start = case_id, claim, frame_count, window_start
        self.policy_rows, self.source_rows = policy_rows, source_rows
        self.script = Script()
        self.word0 = [0] * SLOTS
        self.sample_words = 0
        self.measure = None
        self.script.w(COMMON, INIT_MUTE)  # meminit_gate: first sound access

    def ram16(self, offset, words):
        for i, word in enumerate(words):
            self.script.w(RAM_BASE + offset + 2 * i, word & 0xFFFF)
        self.sample_words += len(words)

    def ram8(self, offset, values):
        require(len(values) % 2 == 0 and all(-128 <= v <= 127 for v in values), "pcm8_table")
        self.ram16(offset, [((values[i] & 0xFF) << 8) | (values[i + 1] & 0xFF) for i in range(0, len(values), 2)])

    def slot(self, n, sa=0, lsa=0, lea=1, lpctl=1, pcm8=0, sdir=0, tl=0, octave=0, fns=0, disdl=7, dipan=0,
             eg=EG_STUB, kyonb=1):
        word0 = (kyonb << 11) | (lpctl << 5) | (pcm8 << 4) | ((sa >> 16) & 0xF)
        words = [(0x00, word0), (0x02, sa & 0xFFFF), (0x04, lsa), (0x06, lea)]
        if eg is not None:
            words += [(0x08, eg[0]), (0x0A, eg[1])]
        words += [(0x0C, (sdir << 8) | tl), (0x0E, 0), (0x10, ((octave & 0xF) << 11) | fns), (0x12, 0),
                  (0x14, 0), (0x16, (disdl << 13) | (dipan << 8))]
        for offset, value in words:
            self.script.w(REG_BASE + STRIDE * n + offset, value)
        self.word0[n] = word0

    def set_kyonb(self, n, kyonb, at=None):
        self.word0[n] = (self.word0[n] & ~KYONB) | (kyonb << 11)
        self.put(REG_BASE + STRIDE * n, self.word0[n], at)

    def kyonex(self, n, at=None):
        """KYONEX written into slot n's unchanged +00 word, so KYONB is already stored before the store."""
        return self.put(REG_BASE + STRIDE * n, self.word0[n] | KYONEX, at)

    def mvol(self, value=INIT_FULL, at=None):
        return self.put(COMMON, value, at)

    def put(self, address, value, at):
        return self.script.w(address, value) if at is None else self.script.w_at(at, address, value)


def frame_at(frame):
    """The ordinal whose store is first seen by this frame: (T-1)//512 == frame."""
    return CADENCE * frame + 1


def single(case_id, claim, rows, sources, frames=20, table16=None, table8=None, **fields):
    case = Case(case_id, claim, rows, sources, frames)
    if table8 is not None:
        case.ram8(0, table8)
        fields["pcm8"] = 1
    else:
        case.ram16(0, table16)
    case.slot(0, **fields)
    case.mvol()
    case.kyonex(0)
    return case


GAIN_ROWS = ["gain_division", "level_power_of_two", "rounding", "keyon_frame", "eg_stub"]


def gain_case(case_id, claim, sources, divisor_l, divisor_r, **fields):
    case = single(case_id, claim, GAIN_ROWS, sources, table16=PAIR, lea=2, **fields)
    case.measure = {"input": 16384, "divisor": [divisor_l, divisor_r]}
    return case


def pitch_case(case_id, octave, sources):
    case = single(case_id, "period", ["pitch_step", "loop_end", "pcm8_expansion", "keyon_frame",
                                      "interpolation_integer_step"], sources, frames=72, table8=IDX8,
                  lea=32, octave=octave)
    case.measure = {"table_length": 32, "step": 1 << octave, "period_frames": 32 >> octave}
    return case


def case_idle():
    case = Case("idle_counted_zero", "silence", ["cadence", "tick_carry", "keyon_frame"], ["kyonex_keyed_slot"], 20)
    case.ram16(0, [0x1234])
    case.slot(0, lea=1)  # KYONB=1 only registers a key-on; no KYONEX is ever written
    case.mvol()
    return case


def case_keyon(case_id, ordinal):
    case = Case(case_id, "loop_position", ["keyon_frame", "cadence", "loop_end", "pitch_step"], [], 24)
    case.ram16(0, IDX16)
    case.slot(0, lea=16)
    case.mvol()
    case.kyonex(0, at=ordinal)
    return case


def case_keyoff():
    case = Case("keyoff_frame", "silence", ["key_off_frame", "keyon_frame", "eg_stub"], ["kyonex_keyed_slot"], 20)
    case.ram16(0, IDX16)
    case.slot(0, lea=16)
    case.mvol()
    case.kyonex(0)
    case.set_kyonb(0, 0, at=frame_at(4))
    case.kyonex(0, at=CADENCE * 6)  # key-off at tick 3072 silences from frame (3072-1)//512 = 5
    return case


def case_sa_nonzero():
    case = Case("sa_nonzero_16bit", "loop_position", ["loop_end", "pitch_step", "keyon_frame"],
                ["sample_addressing", "byte_order"], 20)
    case.ram16(0, [0x7F00] * 4)  # decoys at SA 0 and just before the real SA
    case.ram16(0x1003E, [0x7FFF])
    case.ram16(0x10040, [-(0x0100 * (i + 1)) for i in range(8)])
    case.slot(0, sa=0x10040, lea=8)
    case.mvol()
    case.kyonex(0)
    return case


def case_overlap():
    case = Case("overlapping_cue", "loop_position", ["keyon_frame", "mix_sum", "loop_end"],
                ["kyonex_all_slots", "kyonex_keyed_slot"], 24)
    case.ram16(0, IDX16)
    case.ram16(0x40, [0x0010 * (i + 1) for i in range(8)])
    case.slot(0, lea=16)
    case.mvol()
    case.kyonex(0)
    case.slot(1, sa=0x40, lea=8)  # configured after slot 0 is PLAYING; the next KYONEX starts only slot 1
    case.kyonex(1, at=frame_at(5))
    return case


def case_ended():
    case = Case("ended_slot_ignored", "silence", ["kyonex_ended_ignored", "loop_off_silence", "key_off_frame",
                                                  "keyon_frame"], ["kyonex_keyed_slot"], 24, 4)
    case.ram16(0, IDX16[:4])
    case.slot(0, lea=4, lpctl=0)
    case.mvol()
    case.kyonex(0)  # frames 0-3 play indices 0-3, then the slot has ENDED with KYONB=1
    case.kyonex(0, at=frame_at(6))  # ignored: an ENDED keyed-on slot does not restart
    case.set_kyonb(0, 0, at=frame_at(9))
    case.kyonex(0, at=frame_at(10))  # key-off
    case.set_kyonb(0, 1, at=frame_at(12))
    case.kyonex(0, at=frame_at(13))  # restart at index 0 from frame 13
    return case


def case_latch():
    case = Case("kyonex_latch", "relative_gain", ["kyonex_latch", "tl_bit4_half", "gain_division",
                                                  "key_off_frame", "keyon_frame"], ["kyonex_keyed_slot"], 28, 10)
    case.ram16(0, [0x1000, 0x2000, 0x3000, 0x4000])
    case.slot(0, lea=4)
    case.mvol()
    case.kyonex(0)
    case.put(REG_BASE + 0x0C, 0x0010, frame_at(5))  # TL bit 4 written to a PLAYING slot: register file only
    case.kyonex(0, at=frame_at(7))  # KYONEX on a PLAYING keyed-on slot: no restart, no new latch
    case.put(RAM_BASE, 0x0800, frame_at(9))  # sample RAM is read at frame time, not latched
    case.set_kyonb(0, 0, at=frame_at(14))
    case.kyonex(0, at=frame_at(15))
    case.set_kyonb(0, 1, at=frame_at(17))
    case.kyonex(0, at=frame_at(18))  # re-key latches TL bit 4 and restarts at index 0
    return case


def case_mvol():
    case = Case("mvol_endpoints", "silence", ["mix_saturation", "keyon_frame", "cadence"], ["mvol_endpoints"], 24, 4)
    case.ram16(0, IDX16)
    case.slot(0, lea=16)
    case.mvol()
    case.kyonex(0)
    case.mvol(INIT_MUTE, at=frame_at(6))  # MVOL 0 mutes from this frame while the slot keeps playing
    case.mvol(INIT_FULL, at=frame_at(12))
    return case


def case_clip(case_id, table):
    case = Case(case_id, "relative_gain", ["mix_saturation", "mix_sum", "unity_mapping"], [], 20)
    case.ram16(0, table)
    case.slot(0, lea=2)
    case.slot(1, lea=2)
    case.mvol()
    case.kyonex(0)  # one KYONEX starts both keyed-on slots
    return case


def case_sum32():
    case = Case("sum32_clamp", "relative_gain", ["mix_saturation", "mix_sum", "unity_mapping"],
                ["sdir_bypass", "kyonex_all_slots"], 20)
    case.ram16(0, [0x0800, 0xFC00])
    for n in range(SLOTS):
        case.slot(n, lea=2, sdir=1, eg=None)
    case.mvol()
    case.kyonex(0)
    return case


def case_b3():
    case = Case("pitch_b3_fault", "typed_fault", ["pitch_step", "oct_encoding", "keyon_frame"],
                ["pitch_examples", "oct_range"], 24, 1)
    case.ram8(0, IDX8)
    case.slot(1, lea=32, pcm8=1, octave=1)  # Table 4.13 C5: OCT=1, FNS=0, admitted as step 2
    case.mvol()
    case.kyonex(1)
    case.slot(0, lea=32, pcm8=1, octave=0xF, fns=0x38D)  # Table 4.13 B3: OCT=Fh, FNS=38Dh
    case.kyonex(0, at=CADENCE * 17)  # faults at the +10 word; the tick still completes frame 16
    return case


def make_cases():
    sources_pan = ["dipan_steps"]
    return [
        case_idle(),
        case_keyon("keyon_tick_512", 512),
        case_keyon("keyon_tick_513", 513),
        case_keyoff(),
        case_sa_nonzero(),
        single("loop_lsa_positive", "loop_position", ["loop_end", "pitch_step", "keyon_frame"], [], 30,
               table16=IDX16[:8], lsa=3, lea=8),
        single("loop_step_overshoot", "loop_position", ["loop_end", "loop_wrap", "pitch_step", "keyon_frame"],
               ["oct_range"], 24, table16=IDX16[:6], lsa=1, lea=6, octave=2),
        single("loop_off_end_step2", "loop_position", ["loop_end", "loop_wrap", "loop_off_silence", "pitch_step"],
               [], 20, table16=IDX16[:5], lea=5, lpctl=0, octave=1),
        single("pcm8_signed", "loop_position", ["pcm8_expansion", "loop_end"], ["pcm8_format"], 20,
               table8=[-128, -1, 0, 1, 127, -64, 64, -2], lea=8),
        pitch_case("pitch_oct0", 0, ["oct_range"]),
        pitch_case("pitch_oct1_c5", 1, ["oct_range", "pitch_examples"]),
        pitch_case("pitch_oct2", 2, ["oct_range"]),
        pitch_case("pitch_oct3", 3, ["oct_range"]),
        case_b3(),
        gain_case("tl_bit4", "relative_gain", [], 2, 2, tl=0x10),
        gain_case("tl_bit5", "relative_gain", [], 4, 4, tl=0x20),
        gain_case("tl_bit6", "relative_gain", [], 16, 16, tl=0x40),
        gain_case("tl_bit7", "relative_gain", [], 256, 256, tl=0x80),
        gain_case("disdl_6", "relative_gain", ["disdl_steps"], 2, 2, disdl=6),
        gain_case("disdl_1", "relative_gain", ["disdl_steps"], 64, 64, disdl=1),
        gain_case("disdl_0", "silence", ["disdl_steps"], 0, 0, disdl=0),
        gain_case("dipan_left_2", "relative_gain", sources_pan, 2, 1, dipan=0x02),
        gain_case("dipan_right_2", "relative_gain", sources_pan, 1, 2, dipan=0x12),
        gain_case("dipan_left_14", "relative_gain", sources_pan, 128, 1, dipan=0x0E),
        gain_case("dipan_left_mute", "silence", sources_pan, 0, 1, dipan=0x0F),
        gain_case("dipan_right_mute", "silence", sources_pan, 1, 0, dipan=0x1F),
        case_mvol(),
        case_clip("clip_positive", [0x7000, 0x1000]),
        case_clip("clip_negative", [0x9000, 0xF000]),
        case_sum32(),
        case_overlap(),
        case_ended(),
        case_latch(),
        gain_case("sdir_bypass", "relative_gain", ["sdir_bypass"], 1, 1, sdir=1, tl=0xFF, eg=(0x0010, 0x0001)),
        single("trunc16_negative_odd", "relative_gain", ["gain_division", "rounding", "tl_bit4_half"], [], 20,
               table16=[-3, -5, -1, -32767, 3, 0x7FFF], lea=6, tl=0x10),
        single("trunc8_negative", "relative_gain", ["gain_division", "rounding", "pcm8_expansion"],
               ["pcm8_format", "disdl_steps"], 20, table8=[-1, -128, 127, -3], lea=4, tl=0x80, disdl=6),
    ]


_CASES = {}


def cases():
    if not _CASES:
        for case in make_cases():
            require(case.id not in _CASES, "duplicate_case:" + case.id)
            _CASES[case.id] = case
    return _CASES


def case_ids():
    return list(cases())


def script_text(case_id):
    require(case_id in cases(), "unknown_case:" + str(case_id))
    return cases()[case_id].script.text(case_id)


def render_case(case_id):
    """Expected frames ([L, R] per frame) and end state of one case under the script tick model."""
    require(case_id in cases(), "unknown_case:" + str(case_id))
    case = cases()[case_id]
    frames, end = simulate(case.script.stores, case.frame_count)
    return {"frames": frames, "end": end}


def stream_text(frames):
    return "".join("%d %d\n" % (left, right) for left, right in frames)


def sha256_text(text):
    return hashlib.sha256(text.encode("utf-8")).hexdigest()


def case_record(case):
    rendered = render_case(case.id)
    frames = rendered["frames"]
    window = frames[case.window_start:case.window_start + WINDOW]
    record = {"id": case.id, "claim": case.claim, "policy_rows": case.policy_rows,
              "source_rows": case.source_rows, "frame_count": case.frame_count, "end": rendered["end"],
              "window_start": case.window_start, "window": window,
              "stream_sha256": sha256_text(stream_text(frames)),
              "script_sha256": sha256_text(script_text(case.id))}
    if case.measure is not None:
        record["measure"] = case.measure
    return record


def build_vectors():
    return {
        "schema_version": 1,
        "generator": SCRIPT,
        "expectation_origin": "independent_reference_generator_and_recorded_model_policy",
        "authorship": AUTHORSHIP,
        "cadence": CADENCE,
        "window_frames": WINDOW,
        "stream_serialization": "one 'L R' line per frame, decimal, LF terminated; SHA-256 of the UTF-8 text",
        "script_contract": ("w ADDR VALUE: 3 ticks, store on the third; n COUNT: COUNT ticks; p: 2 ticks; "
                            "ops start at tick 1; p after every 40th w; frame f sees stores with ordinal "
                            "<= 512*(f+1)"),
        "cases": [case_record(case) for case in cases().values()],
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
        if all(is_int(item) for item in value) or all(isinstance(item, str) for item in value):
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


def compare_vectors(committed, expected):
    """None when equal, else the first differing case id (cases first) or top-level key."""
    if not isinstance(committed, dict) or not isinstance(committed.get("cases"), list):
        return "cases"
    by_id = {}
    for case in committed["cases"]:
        if not isinstance(case, dict) or not isinstance(case.get("id"), str) or case["id"] in by_id:
            return "cases"
        by_id[case["id"]] = case
    expected_ids = [case["id"] for case in expected["cases"]]
    for case in expected["cases"]:
        if by_id.get(case["id"]) != case:
            return case["id"]
    for case_id in by_id:
        if case_id not in expected_ids:
            return case_id
    if list(by_id) != expected_ids:
        return "case_order"
    for key in list(expected) + [key for key in committed if key not in expected]:
        if committed.get(key) != expected.get(key):
            return key
    return None


def check_vectors_file(path):
    data = read_bounded(path)
    expected = build_vectors()
    differing = compare_vectors(parse_json(data), expected)
    if differing is None and data != (dump_json(expected) + "\n").encode("utf-8"):
        differing = "serialization"
    return differing


def measured_period(frames, start):
    tail = frames[start:]
    for period in range(1, len(tail) // 2 + 1):
        if all(tail[i] == tail[i + period] for i in range(len(tail) - period)):
            return period
    return None


# Self-check: the plan's behavior cases, reported as TAP.

def expect(condition, label):
    if not condition:
        raise AssertionError(label)


def frames_of(case_id):
    return render_case(case_id)["frames"]


def check_trunc_div():
    expect(trunc_div(-3, 2) == -1 and -3 // 2 == -2, "negative_odd_truncates")
    expect(trunc_div(-256, 512) == 0 and -256 // 512 == -1 and trunc_div(-768, 512) == -1, "pcm8_truncation")
    expect(trunc_div(3, 2) == 1 and trunc_div(0, 4) == 0, "trunc_div_values")
    for bad in ((1, 0), (1, -2), (1.0, 2)):
        try:
            trunc_div(*bad)
        except OracleError:
            continue
        raise AssertionError("trunc_div_accepted")


def check_loop_closed_form():
    position_now, iterative = 0, []
    for _ in range(64):
        iterative.append(position_now)
        position_now += 4
        while position_now >= 6:
            position_now -= 5  # iterative wrap to LSA 1, LEA 6
    closed = [loop_index(4, k, 1, 6) for k in range(64)]
    expect(closed == iterative and closed[:7] == [0, 4, 3, 2, 1, 5, 4], "closed_form_step4")
    expect([loop_index(1, k, 3, 8) for k in range(10)] == [0, 1, 2, 3, 4, 5, 6, 7, 3, 4], "closed_form_lsa3")


def check_keyon_ordinals():
    for case_id, ordinal, first in (("keyon_tick_512", 512, 0), ("keyon_tick_513", 513, 1)):
        stores = parse_script(script_text(case_id))["stores"]
        expect(stores[-1] == (ordinal, REG_BASE, 0x1820), case_id + "_ordinal")
        frames = frames_of(case_id)
        expect(all(frame == [0, 0] for frame in frames[:first]) and frames[first] == [256, 256] and
               frames[first + 15] == [4096, 4096] and frames[first + 16] == [256, 256], case_id + "_frames")


def check_scripts():
    for case_id in case_ids():
        case, text = cases()[case_id], script_text(case_id)
        parsed = parse_script(text)
        expect(parsed["stores"] == case.script.stores and parsed["ticks"] == case.script.ticks, case_id + "_ticks")
        expect(parsed["ops"] <= MAX_OPS and len(text.encode("utf-8")) <= SCRIPT_LIMIT, case_id + "_bounds")
        expect(parsed["stores"][0][1:] == (COMMON, INIT_MUTE), case_id + "_init_first")
        expect(case.sample_words <= MAX_SAMPLE_WORDS and case.frame_count <= MAX_FRAMES, case_id + "_size")
        expect(case.claim in CLAIMS and set(case.policy_rows) <= POLICY_ROWS and
               set(case.source_rows) <= SOURCE_ROWS and case.policy_rows, case_id + "_rows")
        end = render_case(case_id)["end"]
        expect(end["frames"] >= case.window_start + WINDOW, case_id + "_window")


def check_values():
    expect(all(frame == [0, 0] for frame in frames_of("idle_counted_zero")), "idle_zero")
    off = frames_of("keyoff_frame")
    expect(off[4] == [1280, 1280] and off[5:] == [[0, 0]] * 15, "keyoff_frame_5")
    sa = frames_of("sa_nonzero_16bit")
    expect(sa[0] == [-256, -256] and sa[7] == [-2048, -2048] and sa[8] == sa[0], "sa_offset")
    lsa = [v[0] // 256 - 1 for v in frames_of("loop_lsa_positive")[:12]]
    expect(lsa == [0, 1, 2, 3, 4, 5, 6, 7, 3, 4, 5, 6], "lsa_loop")
    over = [v[0] // 256 - 1 for v in frames_of("loop_step_overshoot")[:8]]
    expect(over == [0, 4, 3, 2, 1, 5, 4, 3], "overshoot_wrap")
    end2 = frames_of("loop_off_end_step2")
    expect([v[0] for v in end2[:4]] == [256, 768, 1280, 0] and end2[3:] == [[0, 0]] * 17, "loop_off_end")
    expect([v[0] for v in frames_of("pcm8_signed")[:8]] == [-32768, -256, 0, 256, 32512, -16384, 16384, -512],
           "pcm8_values")
    for octave in range(4):
        frames = frames_of(("pitch_oct0", "pitch_oct1_c5", "pitch_oct2", "pitch_oct3")[octave])
        expect(measured_period(frames, 0) == 32 >> octave, "period_oct" + str(octave))
        expect(frames[1] == [256 * (1 + (1 << octave))] * 2, "step_oct" + str(octave))
    b3 = render_case("pitch_b3_fault")
    expect(b3["end"] == {"ticks": 8704, "frames": 17, "stop": "guest_fault", "fault": "audio_unsupported",
                         "address": "0x25b00010"}, "b3_fault_end")
    expect(b3["frames"] == [[256 * (1 + 2 * k % 32)] * 2 for k in range(17)], "b3_c5_frames")
    for case_id, value in (("tl_bit4", 0x2000), ("tl_bit5", 0x1000), ("tl_bit6", 0x0400), ("tl_bit7", 0x0040)):
        expect(frames_of(case_id)[:2] == [[value, value], [-value, -value]], case_id + "_ratio")
    pans = {"disdl_6": [8192, 8192], "disdl_1": [256, 256], "disdl_0": [0, 0], "dipan_left_2": [8192, 16384],
            "dipan_right_2": [16384, 8192], "dipan_left_14": [128, 16384], "dipan_left_mute": [0, 16384],
            "dipan_right_mute": [16384, 0], "sdir_bypass": [16384, 16384]}
    for case_id, value in pans.items():
        expect(frames_of(case_id)[0] == value, case_id + "_level")
    mvol = [v[0] for v in frames_of("mvol_endpoints")[:14]]
    expect(mvol == [256 * (i + 1) if i < 6 or i >= 12 else 0 for i in range(14)], "mvol_endpoints")
    expect(frames_of("clip_positive")[:2] == [[32767, 32767], [8192, 8192]], "clip_positive")
    expect(frames_of("clip_negative")[:2] == [[-32768, -32768], [-8192, -8192]], "clip_negative")
    keyon = [t for t, address, value in cases()["sum32_clamp"].script.stores
             if value & KYONEX and address == REG_BASE]
    f0 = (keyon[0] - 1) // CADENCE
    sum32 = frames_of("sum32_clamp")
    expect(f0 == 1 and sum32[:f0] == [[0, 0]] and sum32[f0:f0 + 2] == [[32767, 32767], [-32768, -32768]],
           "sum32_clamp")
    overlap = frames_of("overlapping_cue")
    expect(overlap[4] == [1280, 1280] and overlap[5] == [1536 + 16, 1536 + 16], "overlap_mix")
    ended = [v[0] for v in frames_of("ended_slot_ignored")]
    expect(ended[:4] == [256, 512, 768, 1024] and ended[4:13] == [0] * 9 and
           ended[13:17] == [256, 512, 768, 1024] and ended[17:] == [0] * 7, "ended_rule")
    latch_frames = [v[0] for v in frames_of("kyonex_latch")]
    expect(latch_frames[:12] == [4096, 8192, 12288, 16384] * 3 and latch_frames[12] == 2048 and
           latch_frames[15:18] == [0, 0, 0] and latch_frames[18:22] == [1024, 4096, 6144, 8192], "latch_rule")
    expect([v[0] for v in frames_of("trunc16_negative_odd")[:6]] == [-1, -2, 0, -16383, 1, 16383], "trunc16")
    expect([v[0] for v in frames_of("trunc8_negative")[:4]] == [0, -64, 63, -1], "trunc8")


def check_policy_refusals():
    for words, offset in (([0x0840] + [0] * 11, 0x00), ([0x0820, 0, 0, 1, 0x001F, 0x3C1F, 0x0001] + [0] * 5, 0x0C),
                          ([0x0820, 0, 0, 1, 0x001F, 0x3C1F, 0, 0, 0x7B8D, 0, 0, 0xE000], 0x10),
                          ([0x0820, 0, 0, 1, 0x001F, 0x3C1F, 0, 0, 0, 0, 0, 0xE100], 0x16)):
        expect(first_offender(words) == offset, "offender_0x%02x" % offset)
    model = Model()
    expect(model.store(0, REG_BASE, 0x0820) == ("audio_uninitialized", REG_BASE), "init_gate")


def self_check():
    checks = [("trunc_div", check_trunc_div), ("loop_closed_form", check_loop_closed_form),
              ("keyon_ordinals", check_keyon_ordinals), ("scripts", check_scripts), ("values", check_values),
              ("policy_refusals", check_policy_refusals)]
    print("TAP version 13")
    print("1.." + str(len(checks)))
    failed = 0
    for number, (name, check) in enumerate(checks, 1):
        try:
            check()
        except (AssertionError, OracleError, ValueError, KeyError, IndexError, TypeError) as error:
            failed += 1
            print("not ok " + str(number) + " - " + name)
            print("# " + type(error).__name__ + ": " + str(error))
        else:
            print("ok " + str(number) + " - " + name)
    print("# slot oracle self-check: " + ("PASS" if failed == 0 else "FAIL " + str(failed)))
    return 0 if failed == 0 else 1


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--emit-vectors", metavar="PATH", help="write expected vectors")
    action.add_argument("--check-vectors", metavar="PATH", help="regenerate and compare vectors")
    action.add_argument("--print-script", metavar="ID", help="print one case's script")
    action.add_argument("--self-check", action="store_true", help="run the TAP self-check")
    args = parser.parse_args(argv)
    try:
        if args.emit_vectors:
            pathlib.Path(args.emit_vectors).write_text(vectors_text(), encoding="utf-8")
        elif args.check_vectors:
            differing = check_vectors_file(args.check_vectors)
            if differing is not None:
                print("vectors_mismatch:" + differing, file=sys.stderr)
                return 1
        elif args.print_script:
            sys.stdout.write(script_text(args.print_script))
        else:
            return self_check()
    except OracleError as error:
        print("oracle_error:" + str(error), file=sys.stderr)
        return 1
    except (OSError, UnicodeDecodeError, ValueError) as error:
        print("oracle_input_error:" + type(error).__name__, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
