"""Add CFRU's four terrain landscapes to Platinum's native battle BG archive."""
import itertools
import struct
import sys
from pathlib import Path
from zipfile import ZipFile
import json

from PIL import Image

from archive import members, pack


def convert(path):
    with Image.open(path) as sheet:
        # The lower landscape omits the GBA platforms. Platinum draws its current
        # encounter's platforms in palette slot 7 over the landscape.
        field = sheet.crop((0, 240, 256, 368)).resize((256, 256), Image.Resampling.NEAREST)
        palette = sheet.getpalette()
    result = bytearray()
    for i in range(16):
        r, g, b = (v >> 3 for v in palette[3 * i:3 * i + 3])
        result.extend(struct.pack("<H", r | g << 5 | b << 10))
    pixels = field.tobytes()
    tiled = (pixels[(y + dy) * 256 + x + dx] for y in range(0, 256, 8)
             for x in range(0, 256, 8) for dy in range(8) for dx in range(8))
    for color, run in itertools.groupby(tiled):
        if color >= 16:
            raise ValueError(f"{path} uses a color outside its terrain palette")
        count = sum(1 for _ in run)
        while count:
            length = min(256, count)
            result.extend((length - 1, color + 16))
            count -= length
    return result


if __name__ == "__main__":
    output, base, *sheets = map(Path, sys.argv[1:])
    files, names = members(base.read_bytes())
    if len(files) != 342 or len(sheets) != 4:
        raise ValueError("Expected Platinum's 342 backgrounds and four terrain landscapes")
    files.extend(convert(p) for p in sheets)
    with ZipFile(Path(__file__).with_name("animation_backgrounds.zip")) as archive:
        ids = sorted(set(json.loads(archive.read("index.json")).values()))
        for expected, bg in enumerate(ids, 58):
            if expected != bg:
                raise ValueError(f"Expected consecutive animation backgrounds, got {bg}")
            for suffix in ("ncgr", "nclr", "nscr", "reverse.nscr"):
                files.append(archive.read(f"{bg}.{suffix}"))
    output.write_bytes(pack(files, names))
