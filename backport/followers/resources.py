"""Append 32-pixel, four-direction walk sprites to Diamond's texture archive."""

import struct
import sys
import subprocess
from pathlib import Path
from zipfile import ZipFile

ORIGINAL_COUNT = 470
TEMPLATE_MEMBER = 69  # Pikachu
SHEET_SIZE = 8 * 512
HERE = Path(__file__).resolve().parent


def texture_slots(template):
    tex = struct.unpack_from("<I", template, 16)[0]
    dictionary = tex + struct.unpack_from("<H", template, tex + 14)[0]
    count = template[dictionary + 1]
    entry_header = dictionary + 12 + 4 * count
    stride, names = struct.unpack_from("<HH", template, entry_header)
    pixels = tex + struct.unpack_from("<I", template, tex + 20)[0]
    palette = tex + struct.unpack_from("<I", template, tex + 56)[0]
    assert count == 16 and stride == 8 and len(template) == palette + 32
    offsets = {}
    for i in range(count):
        name = template[entry_header + names + 16 * i : entry_header + names + 16 * (i + 1)].rstrip(b"\0")
        frame = int(name.split(b".")[-1]) - 1
        offset, params = struct.unpack_from("<HH", template, entry_header + 4 + stride * i)
        assert (params >> 10) & 7 == 3 and (params >> 4) & 7 == 2 and (params >> 7) & 7 == 2
        # Each facing has four entries. The first and third share an idle cel.
        source = frame // 4 * 2 + frame % 2
        address = pixels + offset * 8
        if address in offsets and offsets[address] != source:
            raise ValueError("unexpected shared walk cels")
        offsets[address] = source
    return offsets, palette


def pack(original, output):
    data = original.read_bytes()
    count = struct.unpack_from("<I", data, 24)[0]
    if count != ORIGINAL_COUNT or data[:4] != b"NARC":
        raise ValueError("expected Platinum's original overworld archive")
    fat = data[28 : 28 + 8 * count]
    fnt = 28 + len(fat)
    fimg = fnt + struct.unpack_from("<I", data, fnt + 4)[0]
    if data[fnt : fnt + 4] != b"BTNF" or data[fimg : fimg + 4] != b"GMIF":
        raise ValueError("invalid Nitro archive")
    image = bytearray(data[fimg + 8 :])
    begin, end = struct.unpack_from("<II", fat, TEMPLATE_MEMBER * 8)
    template = image[begin:end]
    offsets, palette = texture_slots(template)
    table = bytearray(fat)
    with ZipFile(HERE / "walk_cycles.zip") as archive:
        for i in range(len(archive.namelist())):
            sheet = archive.read(f"{i:04}.bin")
            if len(sheet) != SHEET_SIZE + 64:
                raise ValueError(f"follower {i} has an incomplete walk sheet or palette")
            member = template.copy()
            for address, frame in offsets.items():
                member[address : address + 512] = sheet[frame * 512 : (frame + 1) * 512]
            for shiny in range(2):
                member[palette : palette + 32] = sheet[SHEET_SIZE + 32 * shiny : SHEET_SIZE + 32 * (shiny + 1)]
                table += struct.pack("<II", len(image), len(image) + len(member))
                image += member
    header = bytearray(data[:16])
    tree = data[fnt:fimg]
    struct.pack_into("<I", header, 8, 36 + len(table) + len(tree) + len(image))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("wb") as stream:
        stream.write(header)
        stream.write(struct.pack("<4sII", b"BTAF", 12 + len(table), len(table) // 8))
        stream.write(table)
        stream.write(tree)
        stream.write(struct.pack("<4sI", b"GMIF", 8 + len(image)))
        stream.write(image)


if __name__ == "__main__":
    if sys.argv[1] == "--create":
        # Let nitroarc retain its normal packing order and generated stock header.
        output = Path(sys.argv[sys.argv.index("--file") + 1])
        subprocess.run(sys.argv[2:], check=True)
        pack(output, output)
    else:
        pack(*map(Path, sys.argv[1:]))
