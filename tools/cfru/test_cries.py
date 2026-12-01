"""Check Platinum's retail sound files, four resident slots and the 412 cartridge cries."""

import io
import sys
import wave
from pathlib import Path
from zipfile import ZipFile

from cries import ADPCM_DEX, CRIES, FIRST_SLOT, SLOT_COUNT, FIRST_DEX, LAST_DEX, word


def parts(path):
    data = path.read_bytes()
    return data, [word(data, 16 + 8 * i) for i in range(4)]


def entry(arc, base, category, index):
    table = base + word(arc, base + 8 + 4 * category)
    offset = word(arc, table + 4 + 4 * index)
    return base + offset if offset else None


def read_file(arc, fat, index):
    pos = fat + 12 + 16 * index
    offset, size = word(arc, pos), word(arc, pos + 4)
    return arc[offset : offset + size]


def verify(stock, extended):
    a, (sym, info, fat, _) = parts(stock)
    b, (new_sym, new_info, new_fat, _) = parts(extended)
    count = word(a, fat + 8)
    assert word(b, new_fat + 8) == count + 2 * SLOT_COUNT + 1
    for i in range(count):
        assert read_file(a, fat, i) == read_file(b, new_fat, i)
    for category, size in ((2, 12), (3, 4)):
        table = info + word(a, info + 8 + 4 * category)
        for i in range(word(a, table)):
            old, new = entry(a, info, category, i), entry(b, new_info, category, i)
            if FIRST_SLOT <= i < FIRST_SLOT + SLOT_COUNT:
                assert old is None and new
                continue
            assert (old is None) == (new is None)
            if old:
                assert a[old : old + size] == b[new : new + size]
            old, new = entry(a, sym, category, i), entry(b, new_sym, category, i)
            if old:
                assert a[old : a.index(0, old)] == b[new : b.index(0, new)]
    template = read_file(a, fat, word(a, entry(a, info, 2, 1)))
    for i in range(SLOT_COUNT):
        slot = FIRST_SLOT + i
        bank = entry(b, new_info, 2, slot)
        assert word(b, bank) == count + 2 * i
        assert read_file(b, new_fat, word(b, bank)) == template
        assert int.from_bytes(b[bank + 4 : bank + 6], "little") == slot
        assert word(b, entry(b, new_info, 3, slot)) == count + 2 * i + 1
    index = read_file(b, new_fat, count + 2 * SLOT_COUNT)
    assert len(index) == (LAST_DEX - FIRST_DEX + 1 + len(ADPCM_DEX)) * 8
    with ZipFile(CRIES) as source:
        for dex in range(FIRST_DEX, LAST_DEX + 1):
            offset = word(index, (dex - FIRST_DEX) * 8)
            size = word(index, (dex - FIRST_DEX) * 8 + 4)
            assert offset % 32 == 0
            encoded = b[offset : offset + size]
            assert encoded[:4] == b"SWAR"
            with wave.open(io.BytesIO(source.read(f"{dex}.wav"))) as wav:
                samples = wav.readframes(wav.getnframes())
                assert int.from_bytes(encoded[66:68], "little") == wav.getframerate()
                assert encoded[76 : 76 + len(samples)] == samples.translate(bytes(i ^ 128 for i in range(256)))
        for i, dex in enumerate(ADPCM_DEX, LAST_DEX - FIRST_DEX + 1):
            offset, size = word(index, i*8), word(index, i*8+4)
            encoded = b[offset:offset+size]
            assert offset % 32 == 0 and encoded[:4] == b"SWAR" and encoded[64] == 2
            with wave.open(io.BytesIO(source.read(f"{dex}.wav"))) as wav:
                assert int.from_bytes(encoded[66:68], "little") == wav.getframerate()
                samples = word(encoded, 72) * 8
                assert wav.getnframes() <= samples < wav.getnframes() + 8
    print(f"{count} retail files and {LAST_DEX - FIRST_DEX + 1} added cries verified")


if __name__ == "__main__":
    verify(*map(Path, sys.argv[1:]))
