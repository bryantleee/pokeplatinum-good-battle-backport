"""Build Platinum trainer data and append the CFRU rental and raid tables."""
import struct
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "res/cfru_data"))
from archive import members, pack

subprocess.run(sys.argv[1:], check=True)
out = Path(sys.argv[sys.argv.index("-o") + 1]) / "trdata.narc"
base, tree = members(out.read_bytes())
if len(base) > 1024:
    raise ValueError("Platinum's trainer IDs overlap the CFRU data members")
base.extend([b""] * (1024 - len(base)))
root = Path(__file__).resolve().parents[1]
for relative, stride, items in [("frontier/0850_spreads.bin", 28, [2]), ("raids/0851_dens.bin", 28, range(4, 28, 2))]:
    data = bytearray((root / relative).read_bytes())
    for start in range(0, len(data), stride):
        for offset in items:
            item, = struct.unpack_from("<H", data, start + offset)
            if item >= 465:
                struct.pack_into("<H", data, start + offset, 112 if item == 617 else item + 3)
    base.append(data)
out.write_bytes(pack(base, tree))
