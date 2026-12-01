"""Append Gen V–VIII cry banks and wave archives to Platinum's native SDAT."""

import io
import struct
import subprocess
import sys
import wave
from pathlib import Path
from zipfile import ZipFile

FIRST_BANK = 1024
FIRST_DEX = 494
LAST_DEX = 905
CRIES = Path(__file__).resolve().parents[2] / "res/cfru_data/cries.zip"


def word(data, offset):
    return struct.unpack_from("<I", data, offset)[0]


def put(data, offset, value):
    struct.pack_into("<I", data, offset, value)


def make_wave(data):
    with wave.open(io.BytesIO(data)) as wav:
        if wav.getsampwidth() != 1 or wav.getnchannels() != 1:
            raise ValueError("expected mono 8-bit PCM")
        rate = wav.getframerate()
        samples = wav.readframes(wav.getnframes()).translate(bytes(i ^ 128 for i in range(256)))
    samples += bytes(-len(samples) % 4)
    size = 76 + len(samples)
    return (
        struct.pack("<4sHHIHH4sI", b"SWAR", 0xFEFF, 0x100, size, 16, 1, b"DATA", size - 16)
        + bytes(32) + struct.pack("<II", 1, 64)
        + struct.pack("<BBHHHI", 0, 0, rate, 16756991 // rate, 0, len(samples) // 4) + samples
    )


def extend_table(block, category):
    field = 8 + 4 * category
    original = word(block, field)
    count = word(block, original)
    assert count <= FIRST_BANK
    copy = block[original + 4 : original + 4 + count * 4]
    size = FIRST_BANK + LAST_DEX - FIRST_DEX + 1
    start = len(block)
    put(block, field, start)
    block.extend(struct.pack("<I", size) + copy + bytes(4 * (size - count)))
    return start + 4


def build(base, output):
    source = base.read_bytes()
    header = bytearray(source[:64])
    offsets = [struct.unpack_from("<II", header, 16 + i * 8) for i in range(4)]
    sym, info, fat, files = [bytearray(source[o : o + n]) for o, n in offsets]
    assert [part[:4] for part in (sym, info, fat, files)] == [b"SYMB", b"INFO", b"FAT ", b"FILE"]
    count = word(fat, 8)
    bank = extend_table(info, 2)
    wave_table = extend_table(info, 3)
    bank_names = extend_table(sym, 2)
    wave_names = extend_table(sym, 3)
    native = info[word(info, bank + 4) :][:4]
    entries = []
    with ZipFile(CRIES) as archive:
        expected = {f"{dex}.wav" for dex in range(FIRST_DEX, LAST_DEX + 1)}
        if set(archive.namelist()) != expected:
            raise ValueError("incomplete set of new cry wave files")
        for dex in range(FIRST_DEX, LAST_DEX + 1):
            index = FIRST_BANK + dex - FIRST_DEX
            put(info, bank + index * 4, len(info))
            info.extend(native + struct.pack("<4H", index, 65535, 65535, 65535))
            put(info, wave_table + index * 4, len(info))
            info.extend(struct.pack("<I", count + len(entries)))
            for table, prefix in ((bank_names, "BANK"), (wave_names, "WAVE")):
                put(sym, table + index * 4, len(sym))
                sym.extend(f"{prefix}_CFRU_CRY_{dex:03}\0".encode("ascii"))
            entries.append(make_wave(archive.read(f"{dex}.wav")))

    sym.extend(bytes(-len(sym) % 4))
    # Existing FILE records keep their alignment and remain byte-identical.
    advance = len(sym) - offsets[0][1] + len(info) - offsets[1][1] + 16 * len(entries)
    padding = -advance % 32
    info.extend(bytes(padding))
    advance += padding
    for i in range(count):
        at = 12 + 16 * i
        put(fat, at, word(fat, at) + advance)
    for wave_file in entries:
        absolute = offsets[3][0] + advance + len(files)
        files.extend(bytes(-absolute % 32))
        fat.extend(struct.pack("<4I", offsets[3][0] + advance + len(files), len(wave_file), 0, 0))
        files.extend(wave_file)
    put(fat, 8, count + len(entries))
    put(files, 8, count + len(entries))
    position = len(header)
    for i, block in enumerate((sym, info, fat, files)):
        put(block, 4, len(block))
        struct.pack_into("<II", header, 16 + i * 8, position, len(block))
        position += len(block)
    put(header, 8, position)
    output.write_bytes(header + sym + info + fat + files)


if __name__ == "__main__":
    if sys.argv[1] == "--build":
        subprocess.run(sys.argv[2:], check=True)
        # nitrosfx arguments are its private directory, SDAT output and JSON specification.
        output = Path(sys.argv[4])
        build(output, output)
    else:
        build(*map(Path, sys.argv[1:]))
