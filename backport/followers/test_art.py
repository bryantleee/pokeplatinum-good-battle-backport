"""Verify the packed Platinum field resource with the Python standard library."""

import re
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

from resources import HERE, ORIGINAL_COUNT, SHEET_SIZE, TEMPLATE_MEMBER, texture_slots


def members(path):
    data = path.read_bytes()
    assert data[:4] == b"NARC" and struct.unpack_from("<I", data, 8)[0] == len(data)
    count = struct.unpack_from("<I", data, 24)[0]
    fnt = 28 + 8 * count
    image = fnt + struct.unpack_from("<I", data, fnt + 4)[0] + 8
    for begin, end in struct.iter_unpack("<II", data[28:fnt]):
        yield data[image + begin : image + end]


def verify(stock, expanded):
    original = list(members(stock))
    result = list(members(expanded))
    rows = re.findall(r"\{ SPECIES_(\w+), (\d+), (\d+), (\d+) \}", (HERE / "forms.inc").read_text())
    offsets, palette = texture_slots(original[TEMPLATE_MEMBER])
    assert len(original) == ORIGINAL_COUNT and result[:ORIGINAL_COUNT] == original
    assert len({row[0] for row in rows}) == 905
    assert len(rows) == 1364 and sum(row[2] == "1" for row in rows) == 97
    assert sorted(int(row[3]) for row in rows) == list(range(len(rows)))

    with ZipFile(HERE / "walk_cycles.zip") as archive:
        assert len(archive.namelist()) == len(rows)
        assert len(result) == ORIGINAL_COUNT + 2 * len(rows)
        for index in range(len(rows)):
            sheet = archive.read(f"{index:04}.bin")
            for shiny in range(2):
                member = result[ORIGINAL_COUNT + index * 2 + shiny]
                assert len(member) == len(original[TEMPLATE_MEMBER])
                assert member[palette:] == sheet[SHEET_SIZE + 32 * shiny : SHEET_SIZE + 32 * (shiny + 1)]
                for address, pose in offsets.items():
                    assert member[address : address + 512] == sheet[pose * 512 : (pose + 1) * 512]
    print(f"{len(original)} stock members and {2 * len(rows)} normal and shiny followers verified")


if __name__ == "__main__":
    verify(*map(Path, sys.argv[1:]))
