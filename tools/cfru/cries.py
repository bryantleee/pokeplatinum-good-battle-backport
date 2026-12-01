"""Stream later cries through four spare Platinum SDAT bank numbers."""

import io
import shutil
import struct
import subprocess
import sys
import tempfile
import wave
from pathlib import Path
from zipfile import ZipFile

FIRST_SLOT = 495
SLOT_COUNT = 4
FIRST_DEX = 494
LAST_DEX = 905
# These three full-rate PCM waves exceed Platinum's 24,200-byte cry-player heap.
ADPCM_DEX = (890, 896, 905)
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


def build(base, output, nitrosfx):
    source = base.read_bytes()
    header = bytearray(source[:64])
    offsets = [struct.unpack_from("<II", header, 16 + i * 8) for i in range(4)]
    sym, info, fat, files = [bytearray(source[o : o + n]) for o, n in offsets]
    assert [part[:4] for part in (sym, info, fat, files)] == [b"SYMB", b"INFO", b"FAT ", b"FILE"]
    count = word(fat, 8)
    bank_table, wave_table = word(info, 16), word(info, 20)
    native_bank = word(info, word(info, bank_table + 8))
    native_wave = word(info, word(info, wave_table + 8))

    # The runtime only needs an INFO and FAT record for a sound currently playing.
    # Each slot gets a distinct native instrument-file ID so its live sample bank
    # can coexist with a second cry and with Bulbasaur's original instrument.
    extra_files = 2 * SLOT_COUNT + 1
    for i in range(SLOT_COUNT):
        slot = FIRST_SLOT + i
        bank = bank_table + 4 + slot * 4
        wave_entry = wave_table + 4 + slot * 4
        assert word(info, bank) == word(info, wave_entry) == 0
        put(info, bank, len(info))
        info.extend(struct.pack("<I4H", count + 2 * i, slot, 65535, 65535, 65535))
        put(info, wave_entry, len(info))
        info.extend(struct.pack("<I", count + 2 * i + 1))
    extra_fat_bytes = (16 * extra_files + 31) & ~31
    file_offset = offsets[3][0] + len(info) - offsets[1][1] + extra_fat_bytes

    # Preserve every original file byte, ID and 32-byte DMA alignment.
    for i in range(count):
        offset = 12 + 16 * i
        put(fat, offset, word(fat, offset) + file_offset - offsets[3][0])
    def file_info(file_id):
        offset = 12 + 16 * file_id
        return bytes(fat[offset:offset + 16])

    extra = (file_info(native_bank) + file_info(native_wave)) * SLOT_COUNT
    index = bytearray()
    with ZipFile(CRIES) as archive:
        expected = {f"{dex}.wav" for dex in range(FIRST_DEX, LAST_DEX + 1)}
        if set(archive.namelist()) != expected:
            raise ValueError("incomplete set of new cry wave files")
        def append_wave(sample):
            files.extend(bytes(-(file_offset + len(files)) % 32))
            index.extend(struct.pack("<II", file_offset + len(files), len(sample)))
            files.extend(sample)

        for dex in range(FIRST_DEX, LAST_DEX + 1):
            append_wave(make_wave(archive.read(f"{dex}.wav")))
        # The Pokédex and reversed voices need raw PCM. Keep that data above and
        # give only the oversized voices a separate hardware ADPCM playback bank.
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "cry.wav"
            swar = path.with_suffix(".swar")
            for dex in ADPCM_DEX:
                path.write_bytes(archive.read(f"{dex}.wav"))
                subprocess.run([nitrosfx, path, swar, "-adpcm"], check=True)
                append_wave(swar.read_bytes())
    files.extend(bytes(-(file_offset + len(files)) % 32))
    extra += struct.pack("<4I", file_offset + len(files), len(index), 0, 0)
    files.extend(index)
    fat.extend(extra + bytes(extra_fat_bytes - len(extra)))
    put(fat, 8, count + extra_files)
    put(files, 8, count + extra_files)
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
        build(output, output, sys.argv[2])
    else:
        base, output = map(Path, sys.argv[1:3])
        if len(sys.argv) > 3:
            tool = sys.argv[3]
        else:
            tool = shutil.which("nitrosfx") or Path(__file__).resolve().parents[2] / "build/tools/nitrosfx/nitrosfx"
        build(base, output, tool)
