"""Import GBA OBJ tile frames and palettes as Nintendo DS SPL texture resources.

Pillow is only required to refresh the checked-in texture library. Normal ROM
builds use the Python standard library and never read an upstream checkout.
"""
import argparse
import hashlib
import json
import re
import struct
from functools import lru_cache
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

from animation_archive import write_zip

from animation_import import shared_symbol
from animation_motion import MotionLibrary


ASSETS = Path(__file__).resolve().parents[2] / "res/cfru_data/animation_textures.zip"


class TextureLibrary:
    def __init__(self, path=ASSETS):
        self.archive = ZipFile(path)
        self.templates = json.loads(self.archive.read("templates.json"))

    def motion(self, name, role, args):
        if not hasattr(self, "_tracks"):
            self._tracks = MotionLibrary()
        return self._tracks.get(name, role, args)

    def close(self):
        self.archive.close()

    def get(self, name, variant=0):
        record = self.templates.get(name)
        if not record:
            return None
        variants = record["animations"]
        sequence = variants[variant] if 0 <= variant < len(variants) else variants[0]
        return {
            "width": record["width"], "height": record["height"],
            "callback": record["callback"], "blend": record["blend"],
            "frames": [self.archive.read("frames/" + key) for key, _ in sequence],
            "ticks": [ticks for _, ticks in sequence],
        }


def source_definitions(source, type_name):
    pattern = rf"\b{type_name}\s+(\w+)\s*(?:\[\s*\])?\s*=\s*\{{([^}}]*)\}};"
    return re.findall(pattern, source, re.S)


def integer(value):
    return int(value, 0)


def read_rhh(root):
    graphics_source = (root / "src/graphics.c").read_text()
    files = dict(re.findall(r'(\w+)\[\]\s*=\s*INCGFX_\w+\("([^"]+)"', graphics_source))
    tile_paths, palette_paths = {}, {}
    table = (root / "src/data/battle_anim.h").read_text()
    for args in re.findall(r"^\s*BATTLE_ANIMATION\(([^\n]+)\),", table, re.M):
        tag, gfx, _, pal = [arg.strip() for arg in args.split(",")]
        # RHH's B_NEW_* switches choose the first, modern asset.
        for expression, paths in ((gfx, tile_paths), (pal, palette_paths)):
            key = re.search(r"g\w+", expression)
            if key and key[0] in files:
                paths[tag] = root / files[key[0]]
    source_files = sorted((root / 'src').glob("battle_anim*.c"))
    source = "\n".join(path.read_text() for path in source_files) + "\n" + table
    source = re.sub(r"/\*.*?\*/|//[^\n]*", "", source, flags=re.S)
    shapes = {}
    for key, body in source_definitions(source, "struct OamData"):
        match = re.search(r"SPRITE_SHAPE\((\d+)x(\d+)\)", body)
        if match and all(int(value) in (8, 16, 32, 64) for value in match.groups()):
            shapes[key] = tuple(map(int, match.groups()))
    sequences = {}
    for key, body in source_definitions(source, "union AnimCmd"):
        sequence = []
        for offset, ticks, flags in re.findall(r"ANIMCMD_FRAME\(\s*(\d+)\s*,\s*(\d+)\s*([^)]*)\)", body):
            sequence.append((int(offset), int(ticks), "hFlip = TRUE" in flags, "vFlip = TRUE" in flags))
        if sequence:
            sequences[key] = sequence
    variants = {}
    for key, body in re.findall(r"union AnimCmd\s*\*\s*const\s+(\w+)\[\]\s*=\s*\{([^}]*)\}", source):
        variants[key] = [sequences[s] for s in re.findall(r"\b\w+\b", body) if s in sequences]
    templates = {}
    for key, body in source_definitions(source, "struct SpriteTemplate"):
        fields = dict(re.findall(r"\.(\w+)\s*=\s*&?(\w+)", body))
        oam = fields.get("oam", "")
        templates[key] = (fields.get("tileTag"), fields.get("paletteTag"), shapes.get(oam),
                          variants.get(fields.get("anims")), fields.get("callback", ""), "Blend" in oam)
    return templates, tile_paths, palette_paths, variants


def read_cfru(root, rhh_tiles, rhh_palettes, variants, metadata):
    data = root / "assembly/data"
    tables = (data / "anim_particle_table.s").read_text()
    defines = (data / "anim_particle_graphics_defines.s").read_text()
    paths = {p.stem.lower(): p for p in (root / "graphics/Attack_Particles").rglob("*")
             if p.suffix.lower() in (".png", ".bmp")}
    symbols = {}
    for symbol, asset in re.findall(r"\.equ\s+(\w+),\s*(\w+(?:Tiles|Pal))\b", defines):
        stem = asset.removesuffix("Tiles").removesuffix("Pal").lower()
        if stem in paths:
            symbols[symbol] = paths[stem]
    tiles, palettes = rhh_tiles.copy(), rhh_palettes.copy()
    # FireRed names several original GBA tags UNUSED_*. Emerald names the
    # same graphics without the prefix (e.g. EXPLOSION_2 and VINE_2).
    for tag in re.findall(r"ANIM_TAG_UNUSED_\w+", tables):
        original = tag.replace("_UNUSED_", "_")
        if original in tiles and original in palettes:
            tiles[tag], palettes[tag] = tiles[original], palettes[original]
    for symbol, tag in re.findall(r"^\s*animparticle\s+(\w+),[^,\n]+,\s*(ANIM_TAG_\w+)", tables, re.M):
        if symbol in symbols:
            tiles[tag] = symbols[symbol]
    for symbol, tag in re.findall(r"^\s*animparticlepal\s+(\w+),\s*(ANIM_TAG_\w+)", tables, re.M):
        if symbol in symbols:
            palettes[tag] = symbols[symbol]
    templates = {}
    scripts = (data / "attack_anim_table.s").read_text()
    shapes = {}
    for key, body in source_definitions((root / "src/battle_anims.c").read_text(), "struct OamData"):
        dims = re.search(r"SPRITE_SHAPE\((8|16|32|64)x(8|16|32|64)\)", body)
        if dims:
            shapes[key] = tuple(map(int, dims.groups()))
    for key, args in re.findall(r"^(\w+):\s*objtemplate\s+([^\n@]+)", scripts, re.M):
        fields = args.replace(",", " ").split()
        if len(fields) != 7:
            continue
        tile, palette, oam, _, _, _, callback = fields
        dims = re.search(r"(8|16|32|64)x(8|16|32|64)(?![0-9])", oam)
        shape = tuple(map(int, dims.groups())) if dims else shapes.get(oam)
        symbols = metadata.get(key, {})
        animations = variants.get(shared_symbol(symbols.get("anims"), variants))
        templates[key] = (tile, palette, shape, animations, symbols.get("callback", callback), "BLEND" in oam)
    return templates, tiles, palettes


@lru_cache(maxsize=512)
def image(path):
    from PIL import Image
    if path.suffix == ".4bpp":
        # These four Emerald sheets are concatenated as 1D tiles in its
        # graphics_file_rules.mk. The PNG pieces can have different shapes.
        frames = sorted(path.parent.glob(path.stem + "_[0-9]*.png"))
        if not frames:
            raise FileNotFoundError(path)
        pieces = [image(frame) for frame in frames]
        total_tiles = sum(piece.width * piece.height // 64 for piece in pieces)
        joined = Image.new("P", (8, total_tiles * 8))
        joined.putpalette(pieces[0].getpalette())
        dest_y = 0
        for piece in pieces:
            for y in range(0, piece.height, 8):
                for x in range(0, piece.width, 8):
                    joined.paste(piece.crop((x, y, x + 8, y + 8)), (0, dest_y))
                    dest_y += 8
        return joined
    with Image.open(path) as src:
        return src.copy()


@lru_cache(maxsize=512)
def palette(path):
    if path.suffix.lower() == ".pal":
        lines = path.read_text().splitlines()
        if lines[0] != "JASC-PAL":
            raise ValueError(f"Unsupported palette in {path}")
        colors = [tuple(map(int, row.split())) for row in lines[3:19]]
    else:
        colors = image(path).getpalette()
        if colors is None:
            raise ValueError(f"Expected an indexed palette in {path}")
        colors = list(zip(colors[::3], colors[1::3], colors[2::3]))[:16]
    values = [(r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10) for r, g, b in colors]
    return struct.pack("<16H", *(values + [0] * (16 - len(values))))


def texture(sheet, palette_data, width, height, offset, flip_x, flip_y):
    # GBA OBJ frames use a 1D tile offset. DS textures instead store pixels
    # row-major, and both formats put the leftmost 4-bit pixel in the low nibble.
    stride = sheet.width // 8
    if offset + width * height // 64 > stride * (sheet.height // 8):
        return None
    pixels = sheet.load()
    linear = bytearray(width * height)
    for y in range(height):
        for x in range(width):
            tx = width - 1 - x if flip_x else x
            ty = height - 1 - y if flip_y else y
            tile = offset + (ty // 8) * (width // 8) + tx // 8
            linear[y * width + x] = pixels[(tile % stride) * 8 + tx % 8, (tile // stride) * 8 + ty % 8] & 15
    pairs = bytes(a | (b << 4) for a, b in zip(linear[::2], linear[1::2]))
    param = 3 | ((width.bit_length() - 4) << 4) | ((height.bit_length() - 4) << 8) | (1 << 16)
    end = 32 + len(pairs) + len(palette_data)
    header = struct.pack("<4s7I", b" TPS", param, len(pairs), 32 + len(pairs), len(palette_data), end, 0, end)
    return header + pairs + palette_data


def make_library(rhh, cfru, dest, programs):
    source = programs.read_text()
    wanted = set(re.findall(r"\b\w+\b", source))
    task_sprites = json.loads((ASSETS.parent / "animation_assets/task_sprites.json").read_text())
    for names in task_sprites.values():
        wanted.update(names)
    metadata = json.loads(source)["cfru_templates"]
    templates, tiles, palettes, variants = read_rhh(rhh)
    extras, extra_tiles, extra_palettes = read_cfru(cfru, tiles, palettes, variants, metadata)
    art, catalog = {}, {}
    for definitions, sheet_paths, color_paths in ((templates, tiles, palettes), (extras, extra_tiles, extra_palettes)):
        # Tag entries also serve tasks which generate sprites without an OBJ template.
        definitions = dict(definitions)
        for tag in sheet_paths:
            definitions.setdefault(tag, (tag, tag, None, None, "", False))
        for name, (tile, pal, size, variants, callback, blend) in sorted(definitions.items()):
            if name in catalog or name not in wanted:
                continue
            if tile not in sheet_paths:
                continue
            try:
                sheet = image(sheet_paths[tile])
            except FileNotFoundError:
                continue
            if sheet.mode not in ("P", "L") or min(sheet.size) < 8:
                continue
            if size is None:
                width = min(64, sheet.width)
                height = min(64, width, sheet.height)
                size = (1 << (width.bit_length() - 1), 1 << (height.bit_length() - 1))
            if pal in color_paths and color_paths[pal].exists():
                p = color_paths[pal]
            else:
                p = sheet_paths[tile]
            if p.suffix.lower() != ".pal" and image(p).getpalette() is None:
                continue
            palette_data = palette(p)
            # Unanimated GBA objects display frame zero. Only explicit GBA
            # animation tables select later frames or flip an OBJ.
            animations = []
            for sequence in variants or [[(0, 1, False, False)]]:
                frames = []
                for offset, ticks, flip_x, flip_y in sequence:
                    packed = texture(sheet, palette_data, *size, offset, flip_x, flip_y)
                    if packed is None:
                        continue
                    key = hashlib.sha256(packed).hexdigest()[:24]
                    art[key] = packed
                    frames.append([key, max(1, ticks)])
                if frames:
                    animations.append(frames)
            if animations:
                catalog[name] = {"width": size[0], "height": size[1], "callback": callback,
                                 "blend": blend, "tile_tag": tile, "palette_tag": pal, "animations": animations}
    with write_zip(dest) as output:
        def store(name, data):
            # Fixed timestamps keep refreshes identical across machines.
            output.writestr(ZipInfo(name), data, compress_type=ZIP_DEFLATED, compresslevel=9)
        store("templates.json", json.dumps(catalog, sort_keys=True, separators=(",", ":")))
        for key, packed in sorted(art.items()):
            store("frames/" + key, packed)
    print(f"{len(catalog)} sprite templates and tags, {len(art)} distinct DS textures")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("rhh", type=Path)
    cli.add_argument("cfru", type=Path)
    cli.add_argument("output", type=Path, nargs="?", default=ASSETS)
    cli.add_argument("--programs", type=Path, default=ASSETS.parent / "animation_sources/programs.json")
    args = cli.parse_args()
    make_library(args.rhh, args.cfru, args.output, args.programs)
