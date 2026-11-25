#!/usr/bin/env python3
"""Audio oracle self-check (Phase 17; closes Phase 16 review item IN-04).

Lints the audible-game oracle and the slot-case oracle, then runs each one's --self-check as a
child (python3 -I, 10 s deadline, capped output) and requires exit 0 and the exact final PASS line.
Checks every record row the slot cases and the game oracle cite against the AUD-15 record in
docs/audio-profile.md: cited policy rows must be model-policy or inference (a slot case may also
cite unsupported-fault rows) and cited source rows must be source-backed or source-backed-figure.
Cross-checks the two independently authored models: for each cue, the slot oracle's simulate of one
script of the game oracle's register writes must equal the game oracle's render_cue from the key-on
frame, with zeros before and after. Every check has an exact-predicate negative control on
temporary copies; tracked files are never written. cue_script is shared with the game runner.
"""
from __future__ import annotations

import sys

sys.dont_write_bytecode = True

import argparse  # noqa: E402
from pathlib import Path  # noqa: E402
import tempfile  # noqa: E402
import types  # noqa: E402

from audio_profile_contract_runner import (  # noqa: E402
    POLICY_CLASSES, RECORD_HEADING, RECORD_LIMIT, SOURCE_CLASSES, check_oracle_source, read_text, record_rows,
    record_sections,
)
from audio_slot_contract_runner import load_slot_oracle  # noqa: E402
from interaction_record import collect  # noqa: E402
from vdp1_diagnostic_contract_runner import Rejected, require, validate_process  # noqa: E402

GAME_INTERFACE = ("frames_for_ticks", "cue_samples", "cue_registers", "render_cue", "table_words", "self_check")
SLOT_INTERFACE = ("Script", "simulate", "cases")
CUE_ORDER = ("collect", "win", "replay")
SELF_CHECK_DEADLINE = 10
PASS_LINES = {"game": "# game oracle self-check: PASS", "slot": "# slot oracle self-check: PASS"}
CASE_POLICY_CLASSES = POLICY_CLASSES | {"unsupported-fault"}  # a slot case may cite a refusal row
TAIL_FRAMES = 8  # silent frames required after each cue's last sounding frame


def run_self_check(which: str, path: Path) -> None:
    """The oracle's own --self-check, as a bounded child: TAP, no failed point, exact last line."""
    process = collect([sys.executable, "-I", str(path), "--self-check"], deadline=SELF_CHECK_DEADLINE)
    validate_process(process)
    stdout = process["stdout"].decode("utf-8", errors="replace")
    require(process["return_code"] == 0 and stdout.startswith("TAP version 13\n") and
            "\nnot ok " not in stdout and stdout.endswith("\n" + PASS_LINES[which] + "\n"),
            "oracle_self_check_failed:" + which)


def load_game_oracle(path: Path) -> types.ModuleType:
    """Lint, then execute exactly the checked tree in a fresh module (no import, no bytecode cache)."""
    tree = check_oracle_source(path)
    module = types.ModuleType("audio_game_oracle")
    module.__file__ = str(path)
    try:
        exec(compile(tree, str(path), "exec"), module.__dict__)
    except Exception as error:
        raise Rejected("oracle_load") from error
    for name in GAME_INTERFACE:
        require(callable(getattr(module, name, None)), "oracle_interface:" + name)
    require(isinstance(getattr(module, "POLICY_ROWS", None), tuple) and
            isinstance(getattr(module, "SOURCE_ROWS", None), tuple), "oracle_interface:rows")
    return module


def load_record(path: Path) -> dict:
    """AUD-15 record rows through the Phase 15 parser (bounded read, strict table grammar)."""
    sections = record_sections(read_text(path, RECORD_LIMIT, "record"))
    require(RECORD_HEADING in sections, "record_section_missing")
    return record_rows(sections[RECORD_HEADING])


def cited_rows(game, slot) -> list[tuple[str, frozenset]]:
    """(row, admitted classes) for every citation, in a fixed order: slot cases, then each oracle's sets."""
    cited = []
    for case in slot.cases().values():
        cited += [(row, CASE_POLICY_CLASSES) for row in case.policy_rows]
        cited += [(row, SOURCE_CLASSES) for row in case.source_rows]
    cited += [(row, POLICY_CLASSES) for row in sorted(slot.POLICY_ROWS)]
    cited += [(row, SOURCE_CLASSES) for row in sorted(slot.SOURCE_ROWS)]
    cited += [(row, POLICY_CLASSES) for row in game.POLICY_ROWS]
    cited += [(row, SOURCE_CLASSES) for row in game.SOURCE_ROWS]
    require(all(isinstance(row, str) for row, _ in cited) and game.POLICY_ROWS and game.SOURCE_ROWS,
            "record_citations")
    return cited


def check_record(rows: dict, cited: list[tuple[str, frozenset]]) -> int:
    for row, classes in cited:
        require(row in rows, "record_row_missing:" + row)
        require(rows[row]["Class"] in classes, "record_row_class:" + row)
    return len({row for row, _ in cited})


def cue_script(game, slot, name: str):
    """One slot-oracle Script of the game oracle's register writes for one cue: the 0x0200 init, the
    cue's table words at its SA, its slot words (+02 to +16), +00 with the key-off word, 0x020F, then
    the key-on word (KYONB and KYONEX in one store). The boot hunk writes the same words in this order."""
    registers = game.cue_registers(name)
    words = registers["words"]
    pcm8 = bool(registers["key_on"] & 0x0010)
    sa, lea = words[0x02], words[0x06]
    first, count = (sa - game.SOUND_RAM_TABLE_BASE) // 2, (lea if pcm8 else 2 * lea) // 2
    table = game.table_words()[first:first + count]
    require(first >= 0 and len(table) == count, "cue_script_table:" + name)
    script = slot.Script()
    script.w(slot.COMMON, slot.INIT_MUTE)
    for index, word in enumerate(table):
        script.w(slot.RAM_BASE + sa + 2 * index, word)
    for offset in sorted(words):
        script.w(registers["base"] + offset, words[offset])
    script.w(registers["base"], registers["key_off"])
    script.w(slot.COMMON, slot.INIT_FULL)
    script.w(registers["base"], registers["key_on"])
    require(len(script.ops) <= slot.MAX_OPS and len(script.text(name).encode("utf-8")) <= slot.SCRIPT_LIMIT,
            "cue_script_limit:" + name)
    return script


def cross_check(game, slot) -> dict[str, int]:
    """Slot simulate equals the game render for every cue; returns each cue's key-on frame."""
    onsets = {}
    for name in CUE_ORDER:
        try:
            expected = [tuple(frame) for frame in game.render_cue(name)]
            script = cue_script(game, slot, name)
            onset = (script.stores[-1][0] - 1) // slot.CADENCE  # keyon_frame
            frames, end = slot.simulate(script.stores, onset + len(expected) + TAIL_FRAMES)
        except Rejected:
            raise
        except Exception as error:  # either oracle refusing its own inputs is a mismatch for this cue
            raise Rejected("cue_cross_check_mismatch:" + name) from error
        want = [(0, 0)] * onset + expected + [(0, 0)] * TAIL_FRAMES
        require(end.get("stop") == "budget_exhausted" and [tuple(frame) for frame in frames] == want,
                "cue_cross_check_mismatch:" + name)
        onsets[name] = onset
    return onsets


def control(name: str, action, predicate: str) -> None:
    try:
        action()
    except Rejected as error:
        require(str(error) == predicate, "negative_control_predicate:%s:%s" % (name, error))
    else:
        raise Rejected("negative_control_accepted:" + name)


def mutated(path: Path, old: bytes, new: bytes, scratch: Path, name: str) -> Path:
    data = path.read_bytes()
    require(data.count(old) == 1, "invalid_control:" + name)
    copy = scratch / name
    copy.mkdir()
    target = copy / path.name
    target.write_bytes(data.replace(old, new))
    return target


def run_controls(args, game, slot, cited) -> int:
    row = "gain_division"
    line = b"| `gain_division` | model-policy |"
    with tempfile.TemporaryDirectory(prefix="audio-oracle-controls-") as directory:
        scratch = Path(directory)
        literal = mutated(args.game_oracle, b"== -5000", b"== -4999", scratch, "game-literal")
        control("game_literal", lambda: run_self_check("game", literal), "oracle_self_check_failed:game")
        slot_literal = mutated(args.slot_oracle, b"-3 // 2 == -2", b"-3 // 2 == -1", scratch, "slot-literal")
        control("slot_literal", lambda: run_self_check("slot", slot_literal), "oracle_self_check_failed:slot")
        unknown = mutated(args.record, line, b"| `gain_division` | unknown |", scratch, "record-class")
        control("record_class", lambda: check_record(load_record(unknown), cited), "record_row_class:" + row)
        record = args.record.read_bytes()
        start = record.index(line)
        deleted = scratch / "record-missing.md"
        deleted.write_bytes(record[:start] + record[record.index(b"\n", start) + 1:])
        control("record_missing", lambda: check_record(load_record(deleted), cited), "record_row_missing:" + row)
        # A wrong PCM16 packing constant: the table words the guest uploads no longer decode (through
        # the slot model's byte order) to the samples the game render uses.
        packed = mutated(args.game_oracle, b"value & 0xFFFF", b"value & 0x7FFF", scratch, "game-packing")
        control("cue_packing", lambda: cross_check(load_game_oracle(packed), slot), "cue_cross_check_mismatch:collect")
    return 5


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    for name in ("game-oracle", "slot-oracle", "record"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    try:
        for name in ("game_oracle", "slot_oracle", "record"):
            require(getattr(args, name).is_file(), "missing_input:" + name)
        check_oracle_source(args.game_oracle)
        check_oracle_source(args.slot_oracle)
        run_self_check("game", args.game_oracle)
        run_self_check("slot", args.slot_oracle)
        game = load_game_oracle(args.game_oracle)
        slot = load_slot_oracle(args.slot_oracle)
        for name in SLOT_INTERFACE:
            require(callable(getattr(slot, name, None)), "oracle_interface:" + name)
        cited = cited_rows(game, slot)
        rows = check_record(load_record(args.record), cited)
        onsets = cross_check(game, slot)
        controls = run_controls(args, game, slot, cited)
    except Rejected as error:
        print("audio oracle self-check failed: " + str(error))
        return 1
    print("audio oracle self-check passed; self-checks=game,slot; record rows=%d (citations=%d); "
          "cues=%s; controls=%d" % (rows, len(cited), ",".join("%s@%d" % item for item in onsets.items()), controls))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
