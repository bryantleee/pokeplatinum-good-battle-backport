"""Pack Platinum's regular trainer portraits for the configurable field cut-in."""

import struct
import subprocess
import sys
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "res/cfru_data"))
from archive import members, pack


def portrait(path):
    source = Image.open(path)
    if source.mode != "P" or source.size != (160, 80):
        raise ValueError(f"unexpected trainer scan: {path}")
    first = source.crop((0, 0, 80, 80))
    bounds = first.getbbox()
    top = min(16, bounds[1]) if bounds else 0
    crop = first.crop((8, top, 72, top + 64))
    pixels = crop.load()
    chars = bytearray()
    for y in range(0, 64, 8):
        for x in range(0, 64, 8):
            for row in range(8):
                for col in range(0, 8, 2):
                    a, b = pixels[x + col, y + row], pixels[x + col + 1, y + row]
                    if max(a, b) > 15:
                        raise ValueError(f"invalid 4-bit color index in {path}")
                    chars.append(a | (b << 4))
    colors = source.getpalette()[:48]
    palette = struct.pack("<16H", *((r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)
        for r, g, b in zip(colors[::3], colors[1::3], colors[2::3])))
    return palette, chars


def build(original, output):
    resources, tree = members(original.read_bytes())
    if len(resources) != 155:
        raise ValueError("expected the original Platinum field encounter effects")
    pltt, texture, cell, anim = resources[47:51]
    for symbol in (ROOT / "generated/trainer_classes.txt").read_text().splitlines():
        name = symbol.removeprefix("TRAINER_CLASS_").lower()
        palette, pixels = portrait(ROOT / "res/trainers/classes" / name / "front_scan.png")
        resources.extend([pltt[:40] + palette + pltt[72:], texture[:48] + pixels, cell, anim])
    output.write_bytes(pack(resources, tree))


if __name__ == "__main__":
    if sys.argv[1] == "--create":
        subprocess.run(sys.argv[2:], check=True)
        target = Path(sys.argv[sys.argv.index("--file") + 1])
        build(target, target)
    else:
        build(*map(Path, sys.argv[1:]))
