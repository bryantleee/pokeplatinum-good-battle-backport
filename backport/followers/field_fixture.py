"""Create a test-only Sandgem Center Continue save from a booted Platinum RAM image."""

import argparse
import binascii
import struct
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def encrypt(data, seed):
    result = bytearray(data)
    for offset in range(0, len(data), 2):
        seed = (seed * 0x41C64E6D + 0x6073) & 0xFFFFFFFF
        word = struct.unpack_from("<H", data, offset)[0]
        struct.pack_into("<H", result, offset, word ^ (seed >> 16))
    return result


def game_name(name):
    chars = {}
    for line in (ROOT / "tools/msgenc/charmap.txt").read_text().splitlines():
        raw, sep, char = line.partition("=")
        if sep and len(char) == 1:
            chars[char] = int(raw, 16)
    codes = [chars[ch] for ch in name] + [0xFFFF]
    return struct.pack("<" + "H" * len(codes), *codes)


def starter(species, name):
    pid = 0x10000000  # unshuffled PK4 block order, male starter
    box = bytearray(128)
    struct.pack_into("<H", box, 0, species)
    struct.pack_into("<II", box, 4, 12221, 135)
    box[12:16] = bytes([220, 65, 0, 2])
    struct.pack_into("<H", box, 32, 33)  # Tackle
    box[40] = 35
    nickname = game_name(name)
    box[64 : 64 + len(nickname)] = nickname
    box[96:102] = game_name("PT")
    checksum = sum(struct.unpack("<64H", box)) & 0xFFFF
    party = bytearray(100)
    struct.pack_into("<BB7H", party, 4, 5, 0, 20, 20, 13, 12, 9, 11, 10)
    return struct.pack("<IHH", pid, 0, checksum) + encrypt(box, checksum) + encrypt(party, pid)


def create(nef, ram, output, species, name, trainer=0):
    symbols = subprocess.check_output(["arm-none-eabi-nm", str(nef)], text=True)
    pointer = int(next(row.split()[0] for row in symbols.splitlines() if row.endswith(" sSaveDataPtr")), 16)
    ram = ram.read_bytes()
    save = struct.unpack_from("<I", ram, pointer & 0x3FFFFF)[0] - 0x02000000
    assert 0 < save < len(ram) - 0x20000
    page_info = save + 0x20024
    pages = []
    while True:
        index, size, offset, _, block = struct.unpack_from("<IIIHH", ram, page_info + 16 * len(pages))
        if index != len(pages):
            break
        pages.append(offset)
    assert len(pages) == 38
    blocks = [struct.unpack_from("<BBBxII", ram, page_info + 16 * len(pages) + 12 * i) for i in range(2)]
    result = bytearray(b"\xff" * 0x80000)
    end = blocks[-1][-2] + blocks[-1][-1]
    result[:end] = ram[save + 20 : save + 20 + end]
    result[pages[1] + 4 : pages[1] + 10] = game_name("PT")
    struct.pack_into("<II", result, pages[2], 6, 1)
    result[pages[2] + 8 : pages[2] + 244] = starter(species, name)
    names = (ROOT / "generated/map_headers.txt").read_text().splitlines()
    center = names.index("MAP_HEADER_SANDGEM_TOWN_POKECENTER_1F")
    x, z = 5, 7
    for i in range(5):
        struct.pack_into("<iiiii", result, pages[6] + 20 * i, center, -1, x, z, 0)
    actor = pages[11]
    struct.pack_into("<II", result, actor, 1 | (1 << 10) | (1 << 13), 0)
    struct.pack_into("<BBbbbbb", result, actor + 8, 255, 1, -1, -1, 0, 0, 0)
    struct.pack_into("<HH", result, actor + 16, 1, 0)
    struct.pack_into("<6h", result, actor + 32, x, 0, z, x, 0, z)
    if trainer:
        # A standard A-button trainer event on the tile immediately to the north.
        npc = actor + 80
        gfx = (ROOT / "generated/object_events_gfx.txt").read_text().splitlines().index("OBJ_EVENT_GFX_YOUNGSTER")
        struct.pack_into("<II", result, npc, 1, 0)
        struct.pack_into("<BBbbbbb", result, npc + 8, 20, 0, 0, 0, 1, 1, 1)
        struct.pack_into("<5H", result, npc + 16, center, gfx, 1, 0, 3000 + trainer - 1)
        struct.pack_into("<6h", result, npc + 32, x, 0, z - 1, x, 0, z - 1)
    for block, _, _, offset, size in blocks:
        checksum = binascii.crc_hqx(result[offset : offset + size - 20], 0xFFFF)
        struct.pack_into("<IIIIBxH", result, offset + size - 20, 1, 1, size, 0x20060623, block, checksum)
    result[0x40000 : 0x40000 + end] = result[:end]
    output.write_bytes(result)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("nef", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("save", type=Path)
    parser.add_argument("--species", type=int, default=387)
    parser.add_argument("--name", default="Turtwig")
    parser.add_argument("--trainer", type=int, default=0, help="place this trainer ID north of the player")
    args = parser.parse_args()
    create(args.nef, args.ram, args.save, args.species, args.name, args.trainer)
