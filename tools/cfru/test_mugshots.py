"""Verify all native trainer transition portraits and the added trainer backs."""

import struct
import sys
from pathlib import Path

from PIL import Image
from mugshots import ROOT

sys.path.insert(0, str(ROOT / "res/cfru_data"))
from archive import members


def verify(stock, expanded):
    def resource(folder, name):
        filename = folder / "res/trainers/classes" / name
        return members(filename.read_bytes())[0]

    stock_mugs = resource(stock, "field_encounteffect.narc")
    portraits = resource(expanded, "field_encounteffect.narc")
    classes = (ROOT / "generated/trainer_classes.txt").read_text().splitlines()
    assert len(stock_mugs) == 155 and portraits[:155] == stock_mugs
    assert len(portraits) == len(stock_mugs) + 4 * len(classes)

    for index, symbol in enumerate(classes):
        pltt, data, cell, animation = portraits[155 + 4 * index : 159 + 4 * index]
        assert cell == stock_mugs[49] and animation == stock_mugs[50]
        path = ROOT / "res/trainers/classes" / symbol.removeprefix("TRAINER_CLASS_").lower() / "front_scan.png"
        source = Image.open(path).crop((0, 0, 80, 80))
        bounds = source.getbbox()
        top = min(16, bounds[1]) if bounds else 0
        for y in range(64):
            for x in range(64):
                offset = (y // 8 * 8 + x // 8) * 32 + y % 8 * 4 + x % 8 // 2
                rendered = (data[48 + offset] >> (4 * (x % 2))) & 15
                assert rendered == source.getpixel((x + 8, y + top)), (symbol, x, y)
        rgb = source.getpalette()[:48]
        assert struct.unpack_from("<16H", pltt, 40) == tuple(
            (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10) for r, g, b in zip(rgb[::3], rgb[1::3], rgb[2::3])
        )

    old = resource(stock, "trbgra.narc")
    backs = resource(expanded, "trbgra.narc")
    assert len(old) == 55 and backs[:55] == old and len(backs) == 65
    for base in (55, 60):
        assert backs[base + 2 : base + 4] == old[2:4]
        assert backs[base][:4] == b"RGCN" and backs[base + 4][:4] == b"RGCN"
        assert backs[base] != old[0] and backs[base] != backs[115 - base]
    print(f"{len(classes)} trainer portraits and both Hoenn trainer back sprites verified")


if __name__ == "__main__":
    verify(*map(Path, sys.argv[1:]))
