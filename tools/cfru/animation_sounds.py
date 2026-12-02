"""Match imported GBA animation cues to Platinum's existing, battle-safe SDAT sequences."""

import argparse
from collections import Counter
import json
from pathlib import Path
import re

from animation_import import OUTPUT, ROOT, parse_op, pinned_file

SOUND_OPS = {"playse", "playsewithpan", "panse", "panse_adjustall", "panse_adjustnone",
             "waitplaysewithpan", "loopsewithpan"}
# Move suffixes match the names in Platinum's res/sound/pl_sound_data.json.
# A number of GBA field, contest and roulette sounds are called *inside* attacks.
# Use a battle/basic equivalent here so its instruments are resident in a battle.
EQUIVALENTS = {
    "SE_CONTEST_ICON_CHANGE": ("W043", "Spotlight's flash; used by Platinum Flash"),
    "SE_ESCALATOR": ("W360", "mechanical motion in Gear Grind, Shift Gear and Corkscrew Crash; Platinum Gyro Ball"),
    "SE_ELEVATOR": ("W360C", "metallic movement in Autotomize and Prismatic Laser; Platinum Gyro Ball"),
    "SE_FALL": ("W019", "descending or swooping object; Platinum Fly"),
    "SE_INTRO_BLAST": ("W153", "Origin Pulse's explosive burst; Explosion move cue"),
    "SE_LEDGE": ("W029", "Pyro Ball bouncing on the ground; Platinum Bounce"),
    "SE_M_CHARGE": ("W085C", "Platinum Charge uses this electric cue"),
    "SE_M_SACRED_FIRE": ("W221B", "Platinum Sacred Fire's opening fire cue"),
    "SE_M_SAND_TOMB": ("W028", "Platinum Sand Tomb's dust loop"),
    "SE_ORB": ("W081", "charging orbs in Night Daze and Searing Sunraze Smash; Platinum Mist Ball"),
    "SE_ROTATING_GATE": ("207", "Topsy-Turvy rotation; Platinum Rapid Spin"),
    "SE_ROULETTE_BALL2": ("W025B", "Gear Up's spinning parts; Platinum Rollout's rotating impact"),
    "SE_SHIP": ("NAMI", "moving water or sludge; Platinum Water Sport's wave cue"),
    "SE_SUCCESS": ("PINPON", "short success chime available in the basic instrument bank"),
    "SE_WARP_IN": ("W100", "Platinum Teleport"),
    "SOUND_PAN_ATTACKER": ("W467", "RHH puts a pan constant in the sound-ID field of Phantom Force; use Platinum Shadow Force"),
}


def sound_operand(op, args):
    if op in SOUND_OPS:
        return args[0]
    if op == "createsoundtask" and args[0] == "SoundTask_LoopSEAdjustPanning":
        return args[1]
    if op == "createvisualtask" and args[0] in {"SoundTask_PlaySE1WithPanning", "SoundTask_PlaySE2WithPanning"}:
        return args[2]
    return None


def source_cues(path):
    counts = Counter()
    for instructions in json.loads(path.read_text())["blocks"].values():
        for instruction in instructions:
            op, args = parse_op(instruction)
            cue = sound_operand(op, args)
            if cue is not None:
                counts[cue] += 1
    return counts


def generate(rhh, programs):
    # Original Game Freak SE_Wxxx / SE_T_xxx labels survive as comments in RHH.
    # The same labels in Platinum's SDAT identify remastered SSEQ versions.
    songs = pinned_file(rhh, "include/constants/songs.h", "rhh")
    named = {}
    numeric = {}
    for symbol, number, legacy in re.findall(
            r"^#define\s+(SE_\w+)\s+(\d+)\s*//\s*(SE_\w+)", songs, re.M):
        named[symbol] = legacy[3:]
        numeric[number] = symbol
    sdat = json.loads((ROOT / "res/sound/pl_sound_data.json").read_text())["seqInfo"]
    indices = {seq["name"]: i for i, seq in enumerate(sdat) if seq["name"]}
    ids = {}
    matches = {}
    counts = source_cues(programs)
    for cue in sorted(counts):
        symbol = numeric.get(cue, cue)
        if symbol in EQUIVALENTS:
            ds, reason = EQUIVALENTS[symbol]
            sequence = "SEQ_SE_DP_" + ds
            kind = "native_equivalent"
        else:
            legacy = named.get(symbol)
            sequence = next((p + legacy for p in ("SEQ_SE_DP_", "SEQ_SE_PL_")
                             if legacy and p + legacy in indices), None)
            kind, reason = "matching_sound_label", "shared sound label in the GBA header and Platinum SDAT"
        if sequence not in indices:
            raise ValueError(f"No valid Platinum sound for {cue}")
        index = indices[sequence]
        info = sdat[index]
        if info["bank"] not in {"BANK_BASIC", "BANK_SE_BATTLE"} or not info.get("fileName"):
            raise ValueError(f"{cue} would require the {info.get('bank')} bank")
        ids[cue] = index
        matches[cue] = {"sequence": sequence, "bank": info["bank"], "source_symbol": symbol,
                        "classification": kind, "references": counts[cue], "reason": reason}

    # These positions are battler relative. The native animation VM mirrors the
    # stereo field for the opposing side; the DS is a two-channel stereo device.
    pan = {"SOUND_PAN_ATTACKER": -117, "SOUND_PAN_MIDDLE": 0, "SOUND_PAN_TARGET": 117,
           "SOUND_PAN_ABOVE": 0, "SOUND_PAN_BELOW": 117}
    return {"sound_ids": ids, "pan": pan, "matches": matches}


def verify_cartridge(rom_path, data):
    """Verify sequence names, resident banks and SSEQ event data in a built cartridge."""
    from ndspy.rom import NintendoDSRom
    from ndspy.soundArchive import SDAT

    rom = NintendoDSRom.fromFile(rom_path)
    archive = SDAT(rom.getFileByName("data/sound/pl_sound_data.sdat"))
    for cue, index in data["sound_ids"].items():
        name, sequence = archive.sequences[index]
        match = data["matches"][cue]
        if (name != match["sequence"] or not sequence or not sequence.eventsData
                or archive.banks[sequence.bankID][0] != match["bank"]):
            raise ValueError(f"{rom_path}: invalid sound resource for {cue} at {index}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rhh", required=True, type=Path)
    parser.add_argument("--sources", type=Path, default=OUTPUT)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--rom", type=Path, action="append", default=[], help="verify a packed Platinum SDAT")
    args = parser.parse_args()
    data = generate(args.rhh, args.sources / "programs.json")
    path = args.sources / "sounds.json"
    content = json.dumps(data, indent=2, ensure_ascii=False) + "\n"
    if args.check:
        if not path.is_file() or path.read_text() != content:
            raise SystemExit(f"Outdated animation sound data: {path}")
    else:
        path.write_text(content)
    for cartridge in args.rom:
        verify_cartridge(cartridge, data)
    counts = Counter(r["classification"] for r in data["matches"].values())
    print(f"{len(data['sound_ids'])} source cue operands -> {len(set(data['sound_ids'].values()))} Platinum sequences; {dict(counts)}")


if __name__ == "__main__":
    main()
