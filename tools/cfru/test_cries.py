"""Check Platinum's retail sound files and the 412 appended cry banks."""

import io
import sys
import wave
from pathlib import Path
from zipfile import ZipFile

from cries import CRIES, FIRST_BANK, FIRST_DEX, LAST_DEX, word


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
    assert word(b, new_fat + 8) == count + LAST_DEX - FIRST_DEX + 1
    for i in range(count):
        assert read_file(a, fat, i) == read_file(b, new_fat, i)
    for category, size in ((2, 12), (3, 4)):
        table = info + word(a, info + 8 + 4 * category)
        for i in range(word(a, table)):
            old, new = entry(a, info, category, i), entry(b, new_info, category, i)
            assert (old is None) == (new is None)
            if old:
                assert a[old : old + size] == b[new : new + size]
            old, new = entry(a, sym, category, i), entry(b, new_sym, category, i)
            if old:
                assert a[old : a.index(0, old)] == b[new : b.index(0, new)]
    with ZipFile(CRIES) as source:
        for dex in range(FIRST_DEX, LAST_DEX + 1):
            bank = FIRST_BANK + dex - FIRST_DEX
            idx = entry(b, new_info, 2, bank)
            assert int.from_bytes(b[idx + 4 : idx + 6], "little") == bank
            idx = entry(b, new_info, 3, bank)
            encoded = read_file(b, new_fat, word(b, idx))
            assert encoded[:4] == b"SWAR"
            with wave.open(io.BytesIO(source.read(f"{dex}.wav"))) as wav:
                samples = wav.readframes(wav.getnframes())
                assert int.from_bytes(encoded[66:68], "little") == wav.getframerate()
                assert encoded[76 : 76 + len(samples)] == samples.translate(bytes(i ^ 128 for i in range(256)))
    print(f"{count} retail files and {LAST_DEX - FIRST_DEX + 1} added cries verified")


if __name__ == "__main__":
    verify(*map(Path, sys.argv[1:]))
