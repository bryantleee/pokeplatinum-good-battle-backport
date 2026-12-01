"""Read and update Nitro archives, preserving their original name block."""
import struct


def members(data):
    if data[:4] != b"NARC" or data[16:20] != b"BTAF":
        raise ValueError("Expected a Nitro archive")
    count = struct.unpack_from("<I", data, 24)[0]
    tree = 16 + struct.unpack_from("<I", data, 20)[0]
    image = tree + struct.unpack_from("<I", data, tree + 4)[0]
    return ([data[image+8+a:image+8+b] for a, b in struct.iter_unpack("<II", data[28:28+8*count])],
            data[tree:image])


def pack(files, tree):
    raw = bytearray()
    fat = bytearray()
    for data in files:
        fat.extend(struct.pack("<II", len(raw), len(raw) + len(data)))
        raw.extend(data)
        raw.extend(b"\xff" * (-len(raw) % 4))
    sections = (struct.pack("<4sII", b"BTAF", 12+len(fat), len(files)) + fat + tree
                + struct.pack("<4sI", b"GMIF", 8+len(raw)) + raw)
    return struct.pack("<4sHHIHH", b"NARC", 0xfffe, 256, 16+len(sections), 16, 3) + sections


def bundle(records):
    return b"".join(struct.pack("<I", len(rec)) + rec for rec in records)


def unbundle(data):
    result = []
    pos = 0
    while pos < len(data):
        n = struct.unpack_from("<I", data, pos)[0]
        pos += 4
        result.append(data[pos:pos+n])
        pos += n
    if pos != len(data):
        raise ValueError("Truncated cartridge resource")
    return result
