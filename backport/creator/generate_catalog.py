"""Compile read-only search labels from the two enhanced US cartridges."""

import argparse
import re, struct, subprocess, json
from pathlib import Path
from xml.etree import ElementTree
from ndspy.rom import NintendoDSRom
from ndspy.narc import NARC

HERE = Path(__file__).resolve().parent
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--diamond", type=Path, required=True, help="Enhanced Diamond source checkout")
parser.add_argument("--platinum", type=Path, required=True, help="Enhanced Platinum source checkout")
parser.add_argument("--title", choices=("diamond", "platinum"), required=True)
parser.add_argument(
    "--rom", type=Path, required=True, help="Unbound build with the complete ability-name bank"
)
parser.add_argument("--elf", type=Path, required=True, help="Matching linked ARM9 executable")
parser.add_argument("--output", type=Path, default=HERE)
args = parser.parse_args()
PT, DP = args.platinum, args.diamond

cmap = {
    int(k, 16): v
    for k, v in re.findall(r"^([0-9A-Fa-f]{4})=(.*)$", (PT / "tools/msgenc/charmap.txt").read_text(), re.M)
    if len(v) == 1
}


def messages(raw):
    num, seed = struct.unpack_from("<HH", raw)
    out = []
    for i in range(num):
        offset, length = struct.unpack_from("<II", raw, 4 + 8 * i)
        k = seed * 765 * (i + 1) & 65535
        k |= k << 16
        offset ^= k
        length ^= k
        words = [
            v ^ (((i + 1) * 596947 + j * 18749) & 65535)
            for j, (v,) in enumerate(struct.iter_unpack("<H", raw[offset : offset + 2 * length]))
        ]
        if words and words[0] == 0xF100:
            bits = nb = 0
            chars = []
            for w in words[1:]:
                bits |= w << nb
                nb += 15
                while nb >= 9:
                    c = bits & 511
                    nb -= 9
                    bits >>= 9
                    if c == 511:
                        break
                    chars.append(c)
                else:
                    continue
                break
            words = chars
        out.append("".join(cmap.get(w, "") for w in words if w != 65535))
    return out


native_forms = {
    201: ["A", *[chr(i) for i in range(ord("B"), ord("Z") + 1)], "!", "?"],
    386: ["Normal", "Attack", "Defense", "Speed"],
    412: ["Plant Cloak", "Sandy Cloak", "Trash Cloak"],
    413: ["Plant Cloak", "Sandy Cloak", "Trash Cloak"],
    422: ["West Sea", "East Sea"],
    423: ["West Sea", "East Sea"],
}
forms = {(sp, i): n for sp, fs in native_forms.items() for i, n in enumerate(fs)}
keys = {}
for k, v in re.findall(r"#define SPECIES_(\w+)\s+(\d+)", (DP / "include/constants/species.h").read_text()):
    keys[k] = int(v)
for row in map(json.loads, (DP / "backport/species/species.jsonl").read_text().splitlines()):
    keys[row["symbol"]] = row["dex"] + 8
labels = [
    r.find("language").text or ""
    for r in ElementTree.parse(DP / "backport/mega/0624.gmm").getroot().findall("row")
]
for l in (DP / "backport/mega/regional.inc").read_text().splitlines():
    b, f, g, _, n, m = l[14:-1].split(", ")
    b = b.removeprefix("SPECIES_")
    f, g, n, m = map(int, (f, g, n, m))
    if g or b in (
        "GIRATINA",
        "GENESECT",
        "ZACIAN",
        "ZAMAZENTA",
        "KELDEO",
        "UNFEZANT",
        "FRILLISH",
        "JELLICENT",
        "PYROAR",
        "MEOWSTIC",
        "INDEEDEE",
        "BASCULEGION",
    ):
        forms[keys[b], 0] = labels[n]
        forms[keys[b], f] = labels[m]
# Arceus plates and Silvally memories select native type/form IDs (9 is unused).
for b in ("ARCEUS", "SILVALLY"):
    for i, label in enumerate(
        (
            "Normal",
            "Fighting",
            "Flying",
            "Poison",
            "Ground",
            "Rock",
            "Bug",
            "Ghost",
            "Steel",
            None,
            "Fire",
            "Water",
            "Grass",
            "Electric",
            "Psychic",
            "Ice",
            "Dragon",
            "Dark",
        )
    ):
        if label:
            forms[keys[b], i] = label
    forms[keys[b], 23] = "Fairy"
for b, ns in [
    ("KYUREM", ["Normal", "White Kyurem", "Black Kyurem"]),
    ("NECROZMA", ["Normal", "Dusk Mane", "Dawn Wings"]),
    ("CALYREX", ["Normal", "Ice Rider", "Shadow Rider"]),
]:
    for i, n in enumerate(ns):
        forms[keys[b], i] = n


def literal(s):
    return (
        '"'
        + "".join(chr(b) if 32 <= b < 127 and b not in (34, 92, 63) else f"\\{b:03o}" for b in s.encode())
        + '"'
    )


def arr(name, typ, values, cols=20):
    return (
        f"static const {typ} {name}[] = {{\n"
        + "".join(
            "    " + ", ".join(map(str, values[i : i + cols])) + ",\n" for i in range(0, len(values), cols)
        )
        + "};\n"
    )


def generate(pt):
    title = "platinum" if pt else "diamond"
    rom = NintendoDSRom.fromFile(args.rom)
    elf = args.elf
    symbols = {
        a[3]: (int(a[0], 16), int(a[1], 16))
        for l in subprocess.check_output(["arm-none-eabi-nm", "-S", elf], text=True).splitlines()
        if len(a := l.split()) == 4
    }
    addr, size = symbols["sItemArchiveIDs" if pt else "sItemIndexMappings"]
    code = next(c for c in rom.loadArm9().sections if c.ramAddress <= addr < c.ramAddress + len(c.data))
    off = addr - code.ramAddress
    itemmap = [row[0] for row in struct.iter_unpack("<4H", code.data[off : off + size])]
    files = lambda path: NARC(rom.getFileByName(path)).files
    banks = files("msgdata/pl_msg.narc" if pt else "msgdata/msg.narc")
    sp, ability, item, move = map(
        lambda i: messages(banks[i]), (412, 610, 392, 647) if pt else (362, 552, 344, 588)
    )
    moves = files("poketool/waza/pl_waza_tbl.narc" if pt else "poketool/waza/waza_tbl.narc")
    itemdata = files("itemtool/itemdata/pl_item_data.narc" if pt else "itemtool/itemdata/item_data.narc")
    if move[33].lower() != "tackle":
        raise ValueError(
            (
                title,
                move[33],
                [
                    (i, messages(banks[i])[33])
                    for i in (587, 588)
                    if struct.unpack_from("<H", banks[i])[0] > 33
                ],
            )
        )
    strs = bytearray()
    offsets = {}
    text = ["/* Generated from the enhanced cartridge name banks and item records. */\n"]

    def name(s):
        if s not in offsets:
            offsets[s] = len(strs)
            strs.extend(s.encode() + b"\0")
        return offsets[s]

    species = list(range(1, 494)) + list(range(502, 914))
    ordinary = [0, *range(1, 468), *range(768, 1067)]
    assert len(ordinary) == 767
    useful_items = [0]
    balls = []
    for i, dataid in enumerate(itemmap[1:], 1):
        if not dataid or not item[i].strip() or item[i].strip() in ("???", "?", "-"):
            continue
        if any(65280 <= ord(c) <= 65535 for c in item[i]):
            continue
        flags = struct.unpack_from("<H", itemdata[dataid], 8)[0]
        if (flags >> 7) & 15 == 2:
            balls.append(i)
        if not flags & (1 << 5):
            useful_items.append(i)
    # Physical IDs may have a duplicate parked Griseous Orb; show the original.
    if pt and 620 in useful_items:
        useful_items.remove(620)

    def append_names(k, ids, vals):
        text.append(arr(k, "u16", [name(vals[i] if i else "None") for i in ids]))

    append_names("sSpeciesName", range(914), sp)
    append_names("sAbilityName", range(len(ability)), ability)
    append_names("sMoveName", ordinary, move)
    append_names("sItemName", range(len(itemmap)), item)
    text.append(arr("sOrdinaryPP", "u8", [moves[i][6] for i in ordinary]))
    text.append(arr("sHeldItems", "u16", useful_items))
    text.append(arr("sBalls", "u16", balls))
    text.append(
        "static const CrFormName sForms[] = {\n"
        + "".join("    { %d, %d, %d },\n" % (s, f, name(n)) for (s, f), n in sorted(forms.items()))
        + "};\n"
    )
    text.append(
        "static const char sNames[] =\n" + "".join("    " + literal(s) + ' "\\0"\n' for s in offsets) + ";\n"
    )
    assert len(strs) < 65536
    (args.output / "catalog.inc").write_text("".join(text))
    print(
        title,
        len(strs),
        len(ordinary),
        len(useful_items),
        len(balls),
        sp[913],
        ability[-5:],
        item[1],
        move[919],
    )


def build(pt):
    generate(pt)
    title = "platinum" if pt else "diamond"
    params = (
        {
            name: i
            for i, name in enumerate((PT / "generated/pokemon_data_params.txt").read_text().splitlines())
        }
        if pt
        else {
            a: int(b)
            for a, b in re.findall(
                r"#define (MON_DATA_\w+)\s+(\d+)", (DP / "include/constants/pokemon.h").read_text()
            )
        }
    )
    # The two Gen IV titles differ in the IDs assigned to the final twenty ribbons.
    paramList = [
        k
        for k in (PT / "generated/pokemon_data_params.txt").read_text().splitlines()
        if "_RIBBON" in k and "UNUSED" not in k
    ]
    assert all(n in params for n in paramList), (title, [n for n in paramList if n not in params])
    text = arr("sRibbonParam", "u8", [params[k] for k in paramList])
    text += (
        "static const char *const sRibbonName[] = {\n"
        + "".join(
            "    "
            + literal(k.replace("MON_DATA_", "").replace("_RIBBON", "").replace("_", " ").title())
            + ",\n"
            for k in paramList
        )
        + "};\n"
    )
    glyph = {k: ord(v) for k, v in cmap.items() if ord(v) <= 65535 and k < 0xF000}
    text += arr("sGlyphUnicode", "u16", [glyph.get(k, 0) for k in range(max(glyph) + 1)])
    (args.output / "metadata.inc").write_text(text)


if __name__ == "__main__":
    build(args.title == "platinum")
