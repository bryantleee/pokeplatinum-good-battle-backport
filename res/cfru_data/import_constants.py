"""Import CFRU's enumeration additions into the Platinum cartridge ABI."""
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]


def import_constants(diamond):
    constants = diamond / "include/constants"
    lines = ["#ifndef POKEPLATINUM_CONSTANTS_CFRU_DATA_H", "#define POKEPLATINUM_CONSTANTS_CFRU_DATA_H", "",
             "/* Added species, moves and abilities retain their Diamond port IDs. */"]
    for name, prefix, first in (("cfru_species", "SPECIES", 502), ("moves", "MOVE", 768), ("abilities", "ABILITY", 124)):
        entries = re.findall(rf"^#define ({prefix}_\w+)\s+(\d+)\b", (constants / f"{name}.h").read_text(), re.M)
        lines += [f"#define {key} {number}" for key, number in sorted(entries, key=lambda row: int(row[1])) if int(number) >= first or (prefix == "ABILITY" and key not in (ROOT / "generated/abilities.txt").read_text().splitlines())]
        lines.append("")
    lines += ["/* Platinum preserves its three additional story items at 465 through 467. */"]
    for name in ("mega/items.inc", "battle_items.inc"):
        for key, index in re.findall(r"ITEM\((\w+), (\d+),", (diamond / "backport" / name).read_text()):
            if key == "GRISEOUS_ORB":
                key = "CFRU_GRISEOUS_ORB"
            lines.append(f"#define ITEM_{key} {int(index) + 3}")
    for number, index in re.findall(r"EXTRA_TM\((\d+), (\d+),", (diamond / "backport/machines.inc").read_text()):
        lines.append(f"#define ITEM_TM{number} {int(index) + 3}")
    lines += ["", "#define SPECIES_WORMADAM_SANDY 499", "#define SPECIES_WORMADAM_TRASH 500", "#define TYPE_FAIRY 23", "#define CFRU_FIRST_SPECIES SPECIES_VICTINI",
              "#define CFRU_LAST_BASE_SPECIES SPECIES_ENAMORUS", "#define CFRU_FIRST_FORM_PERSONAL 914",
              "#define CFRU_FIRST_MOVE MOVE_FAIRY_WIND", "#define CFRU_LAST_MOVE MOVE_TAKE_HEART",
              "#define CFRU_FIRST_Z_MOVE 1100", "#define CFRU_FIRST_MAX_MOVE 1136", "#define CFRU_MAX_GUARD 1172",
              "#define CFRU_FIRST_GMAX_MOVE 1173", "#define CFRU_FIRST_SIGNATURE_Z 1239",
              "#define CFRU_LAST_GIMMICK_MOVE 1255", "#define CFRU_MOVE_TABLE_SIZE (CFRU_LAST_GIMMICK_MOVE + 1)",
              "#define CFRU_NATIONAL_DEX_COUNT 905", "", "#endif", ""]
    (ROOT / "include/constants/cfru_data.h").write_text("\n".join(lines))


if __name__ == "__main__":
    import_constants(Path(sys.argv[1]))
