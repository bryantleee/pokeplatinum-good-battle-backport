"""Convert the GBA animation background tile sheets and maps to Nitro resources."""
import argparse
import json
import re
import struct
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

from animation_archive import write_zip

from animation_textures import image, palette


FIRST_BG = 58  # Number of retail background rows in sBgNarcIndices.
FIRST_MEMBER = 346  # Retail pl_batt_bg.narc and the four permanent terrain members.
DATA = Path(__file__).resolve().parents[2] / "res/cfru_data"
SUFFIXES = ("ncgr", "nclr", "nscr", "reverse.nscr")


def nitro(file_id, section, data):
    return (struct.pack("<4sHHIHH4sI", file_id, 0xfeff, 0x100, 24 + len(data),
                        16, 1, section, 8 + len(data)) + data)


def make_screen(entries):
    # DS text BGs store their 256x256 screen blocks consecutively.
    words = [n for x0 in (0, 32) for row in entries for n in row[x0:x0 + 32]]
    data = struct.pack("<2048H", *words)
    return nitro(b"RCSN", b"NRCS", struct.pack("<HHII", 512, 256, 0, len(data)) + data)


def convert(gfx, colors, map_path):
    from ndspy import lz10
    sheet = image(gfx)
    source_tiles = []
    for y in range(0, sheet.height, 8):
        for x in range(0, sheet.width, 8):
            indices = sheet.crop((x, y, x + 8, y + 8)).tobytes()
            source_tiles.append(bytes(a | (b << 4) for a, b in zip(indices[::2], indices[1::2])))
    raw_map = map_path.read_bytes()
    entries = [n[0] for n in struct.iter_unpack("<H", raw_map)]
    # Short GBA maps end in unused, blank VRAM cells. Keep a transparent tile
    # for them; deduplicating referenced tiles also bounds the DS BG upload.
    tiles = {bytes(32): 0}
    tilemap = []
    for y in range(32):
        row = []
        for x in range(64):
            i = y * 32 + x % 32
            if len(entries) > 1024:
                i += (x // 32) * 1024
            if i >= len(entries):
                row.append(0x9000)
                continue
            entry = entries[i]
            tile = entry & 0x3ff
            if tile >= len(source_tiles):
                raise ValueError(f"Missing tile {tile} in {gfx} for {map_path}")
            data = source_tiles[tile]
            new_id = tiles.setdefault(data, len(tiles))
            row.append(0x9000 | (entry & 0xc00) | new_id)
        tilemap.append(row)
    if len(tiles) > 512:
        raise ValueError(f"Too many unique tiles for the Platinum effect BG: {len(tiles)} in {gfx}")
    rows = (len(tiles) + 31) // 32
    pixels = b"".join(tiles).ljust(rows * 32 * 32, b"\0")
    ncgr = nitro(b"RGCN", b"RAHC", struct.pack("<HHIIIII", rows, 32, 3, 0, 0, len(pixels), 24) + pixels)
    nclr = nitro(b"RLCN", b"TTLP", struct.pack("<IIII", 3, 0, 32, 16) + palette(colors))
    # Flip inside the visible 256-pixel screen, including each source tile's X-flip.
    reversed_rows = [[row[x0 + 31 - x] ^ 0x400 for x0 in (0, 32) for x in range(32)] for row in tilemap]
    return lz10.compress(ncgr), nclr, lz10.compress(make_screen(tilemap)), lz10.compress(make_screen(reversed_rows))


def refresh(rhh, programs_path, output):
    source = (rhh / "src/graphics.c").read_text()
    assets = dict(re.findall(r'(\w+)\[\]\s*=\s*INCGFX_\w+\("([^"]+)"', source))
    table = (rhh / "src/data/battle_anim.h").read_text()
    rows = re.findall(r'\[(BG_\w+)\]\s*=\s*\{\s*(\w+),\s*(\w+),\s*(\w+)', table)
    constants = dict(re.findall(r"^#define\s+(BG_\w+)\s+(\d+)", (rhh / "include/constants/battle_anim.h").read_text(), re.M))
    wanted = set(re.findall(r'\bBG_[A-Z_0-9]+\b', programs_path.read_text()))
    numeric = set(re.findall(r'"fadetobg (\d+)"', programs_path.read_text()))
    wanted.update(name for name, value in constants.items() if value in numeric)
    aliases = {"BG_AURORA_BEAM": "BG_AURORA"}
    wanted.update(target for name, target in aliases.items() if name in wanted)
    for prefix, pal in (("SLUDGE_WAVE", "SludgeWave"), ("SURF", "Surf")):
        for side in ("Player", "Opponent"):
            name = f"BG_{prefix}_{side.upper()}"
            rows.append((name, "gBattleAnimBgImage_Surf", "gBattleAnimBgPalette_" + pal, "gBattleAnimBgTilemap_Surf" + side))
            wanted.add(name)
    rows.append(("BG_SANDSTORM", "gBattleAnimBgImage_Sandstorm", "gBattleAnimSpritePal_FlyingDirt", "gBattleAnimBgTilemap_Sandstorm"))
    rows.append(("BG_DOOM_DESIRE_BEAM", "gBattleAnimMaskImage_LightBeam", "gBattleAnimMaskPalette_LightBeam", "gBattleAnimMaskTilemap_LightBeam"))
    wanted.update(("BG_SANDSTORM", "BG_DOOM_DESIRE_BEAM"))
    ids = {}
    with write_zip(output) as archive:
        for name, gfx, pal, tilemap in rows:
            if name not in wanted:
                continue
            bg = FIRST_BG + len(ids)
            ids[name] = bg
            resources = convert(*(rhh / assets[key] for key in (gfx, pal, tilemap)))
            for suffix, resource in zip(SUFFIXES, resources):
                archive.writestr(ZipInfo(f"{bg}.{suffix}"), resource, compress_type=ZIP_DEFLATED)
        for name, target in aliases.items():
            if target in ids:
                ids[name] = ids[target]
        ids.update({value: ids[name] for name, value in constants.items() if name in ids and value in numeric})
        archive.writestr(ZipInfo("index.json"), json.dumps(ids, sort_keys=True))
    print(f"{len(set(ids.values()))} battle backgrounds")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("rhh", type=Path)
    cli.add_argument("--programs", type=Path, default=DATA / "animation_sources/programs.json")
    cli.add_argument("--output", type=Path, default=DATA / "animation_backgrounds.zip")
    args = cli.parse_args()
    refresh(args.rhh, args.programs, args.output)
