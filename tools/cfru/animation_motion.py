"""Sample original ARM sprite callbacks for both attack directions at asset-import time.

Two target positions separate battler-relative motion from the sprite's local
pixel displacement. Only terminating callbacks whose two runs stay in sync
are exported. The DS interpolates these tracks against its own battler positions.
"""
import argparse
import json
import math
import multiprocessing
from pathlib import Path
import struct
import subprocess
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

from animation_archive import write_zip
from animation_import import shared_symbol


DATA = Path(__file__).resolve().parents[2] / "res/cfru_data"
TRACKS = DATA / "animation_motion.zip"
SOURCE_POS = ((48, 88), (176, 40), (80, 96), (144, 32))
STOP = 0x03007ff0
SPRITE_SIZE = 68
MAX_TICKS = 180


def motion_key(name, role, args):
    return f"{name}:{role}:" + ",".join(map(str, args))


class MotionLibrary:
    def __init__(self, path=TRACKS):
        with ZipFile(path) as archive:
            self.index = json.loads(archive.read("index.json"))
            self.data = archive.read("tracks.bin")

    def get(self, name, role, args):
        entry = self.index.get(motion_key(name, role, args))
        if entry is None:
            return None
        offset, size, life, variant = entry
        return self.data[offset:offset + size], life, variant


class SourceSpritePlayer:
    def __init__(self, elf):
        from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM
        from unicorn.arm_const import UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3
        from unicorn.arm_const import UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_PC
        listing = subprocess.check_output(["arm-none-eabi-nm", "--defined-only", str(elf)], text=True)
        self.symbols = {}
        for line in listing.splitlines():
            fields = line.split(maxsplit=2)
            if len(fields) == 3:
                self.symbols[fields[2]] = int(fields[0], 16)
        self.cpu = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        self.args = [UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3]
        self.sp, self.lr, self.pc = UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_PC
        for address, size in ((0x02000000, 0x40000), (0x03000000, 0x8000), (0x04000000, 0x1000),
                              (0x05000000, 0x1000), (0x06000000, 0x18000), (0x07000000, 0x1000),
                              (0x08000000, 0x2000000)):
            self.cpu.mem_map(address, size)
        self.cpu.mem_write(0x08000000, elf.with_suffix(".gba").read_bytes())
        self.install_cfru_templates()
        self.initialize_hooks()

    def install_cfru_templates(self):
        # FireRed scripts store template addresses. When every component has a
        # matching Emerald symbol we can replay that template in the same player.
        page = 0x0A000000
        self.cpu.mem_map(page, 0x1000)
        templates = json.loads((DATA / "animation_sources/programs.json").read_text())["cfru_templates"]
        tags = json.loads((DATA / "animation_assets/palette_tags.json").read_text())["cfru"]
        for name, fields in templates.items():
            keys = [shared_symbol(fields[key], self.symbols) for key in ("oam", "anims", "affine", "callback")]
            if (name in self.symbols or fields["images"] != "0x0" or not all(k in self.symbols for k in keys)
                    or any(fields[tag] not in tags for tag in ("tile", "palette"))):
                continue
            oam, anims, affine, callback = (self.symbols[k] for k in keys)
            data = struct.pack("<HH5I", tags[fields["tile"]], tags[fields["palette"]],
                               oam, anims, 0, affine, callback | 1)
            self.cpu.mem_write(page, data)
            self.symbols[name] = page
            page += len(data)

    def initialize_hooks(self):
        from unicorn import UC_HOOK_CODE

        def hook(name, func):
            if name not in self.symbols:
                return
            def invoke(cpu, address, size, unused):
                result = func(*(cpu.reg_read(reg) for reg in self.args))
                cpu.reg_write(self.args[0], result & 0xffffffff)
                cpu.reg_write(self.pc, cpu.reg_read(self.lr))
            address = self.symbols[name] & ~1
            self.cpu.hook_add(UC_HOOK_CODE, invoke, begin=address, end=address)

        def copy(source, dest, control, unused, fast=False):
            width = 4 if fast or control & (1 << 26) else 2
            count = control & 0x1fffff
            if count > 0x10000:
                raise ValueError("out-of-range BIOS copy")
            if count:
                fill = control & (1 << 24)
                data = bytes(self.cpu.mem_read(source, width if fill else count * width))
                self.cpu.mem_write(dest, data * count if fill else data)
            return 0

        # ObjAffineSet uses the high eight bits of a turn and writes the four
        # signed matrix coefficients with a caller-supplied byte stride.
        sine = [int(16384 * math.sin(i * math.tau / 256)) for i in range(256)]
        def obj_affine(source, dest, count, stride):
            if count > 32 or stride not in (2, 8):
                raise ValueError("invalid source OBJ matrix request")
            for i in range(count):
                sx, sy, turn = struct.unpack("<hhH", self.cpu.mem_read(source + 8 * i, 6))
                sin = sine[turn >> 8]
                cos = sine[((turn >> 8) + 64) & 255]
                for value in (sx * cos >> 14, -(sx * sin >> 14), sy * sin >> 14, sy * cos >> 14):
                    self.cpu.mem_write(dest, struct.pack("<H", value & 65535))
                    dest += stride
            return 0

        def coordinate(battler, kind, *_):
            return self.coords[battler][0 if kind in (0, 2) else 1]
        def signed(n):
            return n if n < 0x80000000 else n - 0x100000000
        hook("CpuSet", copy)
        hook("CpuFastSet", lambda *args: copy(*args, fast=True))
        hook("GetBattlerSpriteCoord", coordinate)
        hook("GetBattlerSpriteCoord2", coordinate)
        hook("GetSpriteTileStartByTag", lambda *_: 0)
        hook("IndexOfSpritePaletteTag", lambda *_: 0)
        hook("IsContest", lambda *_: 0)
        hook("IsBattlerSpriteVisible", lambda *_: 1)
        hook("ObjAffineSet", obj_affine)
        hook("Div", lambda a, b, *_: int(signed(a) / signed(b)) if b else 0)
        hook("Sqrt", lambda a, *_: math.isqrt(a))
        hook("ArcTan2", lambda x, y, *_: round(math.atan2(signed(y), signed(x)) * 32768 / math.pi) & 65535)
        self.coords = SOURCE_POS
        self.call("ResetSpriteData")
        self.ram = bytes(self.cpu.mem_read(0x02000000, 0x40000))
        self.iram = bytes(self.cpu.mem_read(0x03000000, 0x8000))

    def write(self, name, data):
        self.cpu.mem_write(self.symbols[name], data)

    def call(self, name, *args):
        address = self.symbols[name] if isinstance(name, str) else name
        for i, reg in enumerate(self.args):
            self.cpu.reg_write(reg, args[i] if i < len(args) else 0)
        self.cpu.reg_write(self.sp, 0x03007e00)
        self.cpu.reg_write(self.lr, STOP | 1)
        self.cpu.emu_start(address | 1, STOP, count=30000)
        if self.cpu.reg_read(self.pc) != STOP:
            raise ValueError("source callback did not return")
        return self.cpu.reg_read(self.args[0])

    def run(self, template, args, foe, shift):
        self.cpu.mem_write(0x02000000, self.ram)
        self.cpu.mem_write(0x03000000, self.iram)
        attacker, target = int(foe), int(not foe)
        coords = list(SOURCE_POS)
        tx, ty = coords[target]
        coords[target] = (tx + shift, ty + shift)
        self.coords = coords
        self.write("gBattleAnimAttacker", bytes([attacker]))
        self.write("gBattleAnimTarget", bytes([target]))
        self.write("gBattlerPositions", bytes(range(4)))
        self.write("gBattlerSpriteIds", bytes(range(4)))
        for i, pos in enumerate(coords):
            address = self.symbols["gSprites"] + SPRITE_SIZE * i
            self.cpu.mem_write(address + 62, b"\x01")
            self.cpu.mem_write(address + 32, struct.pack("<2h", *pos))
        # Source callbacks may read per-battler state through these two indirections.
        # Set up zeroed backing stores for an ordinary, untransformed combatant.
        for key, base in (("gBattleSpritesDataPtr", 0x02020000), ("gMonSpritesGfxPtr", 0x02028000)):
            self.write(key, struct.pack("<I", base))
            self.cpu.mem_write(base, struct.pack("<I", base + 0x1800) * 64)
        values = ([int(arg) & 65535 for arg in args] + [0] * 8)[:8]
        self.write("gBattleAnimArgs", struct.pack("<8H", *values))
        idx = self.call("CreateSpriteAndAnimate", self.symbols[template], *coords[target], 16)
        if idx >= 64:
            raise ValueError("source sprite creation failed")
        pointer = self.symbols["gSprites"] + SPRITE_SIZE * idx
        row = []
        for tick in range(MAX_TICKS + 1):
            sprite = self.cpu.mem_read(pointer, SPRITE_SIZE)
            if not sprite[62] & 1:
                return row
            x, y, dx, dy = struct.unpack_from("<4h", sprite, 32)
            scale, rotation = 256, 0
            if sprite[1] & 1:
                matrix = (sprite[3] >> 1) & 31
                data = self.cpu.mem_read(self.symbols["gOamMatrices"] + 8 * matrix, 8)
                a, b, c, d = struct.unpack("<4h", data)
                # SPL billboards have one animated scale. Preserve the area of
                # an asymmetric OBJ; orientation uses the source matrix's X axis.
                determinant = abs(a * d - b * c)
                if determinant:
                    scale = min(2047, round(65536 / math.sqrt(determinant)))
                    rotation = round(math.atan2(c, d) * 65536 / math.tau) & 65535
            row.append((x + dx, y + dy, bool(sprite[62] & 4), sprite[42], scale, rotation))
            callback = struct.unpack_from("<I", sprite, 28)[0]
            self.call(callback, pointer)
            if self.cpu.mem_read(pointer + 62, 1)[0] & 1:
                self.call("AnimateSprite", pointer)
        raise ValueError("depends on external state or exceeded independent sprite lifetime")


def reduce_points(points):
    # Drop intermediate frames only when all four interpolated coordinates stay
    # within one unit and visibility is unchanged. Identical holds need two points.
    keep = {0, len(points) - 1}
    todo = [(0, len(points) - 1)]
    while todo:
        first, last = todo.pop()
        if last <= first + 1:
            continue
        a, b = points[first], points[last]
        worst_error, cut = 1.0, None
        for i in range(first + 1, last):
            ratio = (i - first) / (last - first)
            error = max(abs(points[i][j] - a[j] - ratio * (b[j] - a[j])) / tolerance
                        for j, tolerance in ((2, 1), (3, 1), (4, 1), (5, 1), (6, 2), (7, 128)))
            if abs(b[7] - a[7]) > 32767:
                error = max(error, 2)
            if points[i][1] != a[1]:
                error = max(error, 100)
            if error > worst_error:
                worst_error, cut = error, i
        if cut is not None:
            keep.add(cut)
            todo.extend(((first, cut), (cut, last)))
    return [points[i] for i in sorted(keep)]


def sample_move(instance, template, args):
    from unicorn import UcError
    if template not in instance.symbols:
        return None
    paths, lengths, variants = [], [], []
    try:
        for foe in (False, True):
            first = instance.run(template, args, foe, 0)
            other = instance.run(template, args, foe, 32)
            if len(first) != len(other) or not first or all(r[2] for r in first):
                return None
            ax, ay = SOURCE_POS[int(foe)]
            bx, by = SOURCE_POS[int(not foe)]
            points = []
            angle = first[0][5]
            for tick, (frame, shifted) in enumerate(zip(first, other)):
                x, y, hidden, variant, scale, rotation = frame
                x2, y2, hidden2, variant2, scale2, rotation2 = shifted
                angle += ((rotation - angle + 32768) % 65536) - 32768
                wx, wy = (x2 - x) * 2, (y2 - y) * 2
                ox, oy = round(x - ax - (bx - ax) * wx / 64), round(y - ay - (by - ay) * wy / 64)
                if (max(abs(wx), abs(wy)) > 120 or max(abs(ox), abs(oy)) > 320
                        or (hidden, variant, scale, rotation) != (hidden2, variant2, scale2, rotation2)):
                    return None
                points.append((tick, int(hidden), wx, wy, ox, oy, scale, angle))
            frames = reduce_points(points)
            paths.append(frames)
            lengths.append(len(first))
            variants.append(first[0][3])
    except (UcError, ValueError, IndexError, KeyError):
        return None
    if variants[0] != variants[1]:
        return None
    affine = any(frame[6] != 256 or frame[7] % 65536 for path in paths for frame in path)
    data = bytearray(struct.pack("<4B", len(paths[0]), len(paths[1]), *lengths))
    if affine:
        data[:0] = b"\0AFF"
    for path in paths:
        for frame in path:
            data.extend(struct.pack("<BBbbhh", *frame[:6]))
            if affine:
                data.extend(struct.pack("<HH", frame[6], frame[7] & 65535))
    return bytes(data), max(lengths), variants[0]


def get_uses():
    import animation_render
    from animation_textures import TextureLibrary
    sources = DATA / "animation_sources"
    moves = json.loads((sources / "catalog.json").read_text())
    programs = json.loads((sources / "programs.json").read_text())
    sounds = json.loads((sources / "sounds.json").read_text())["sound_ids"]
    with ZipFile(DATA / "animation_backgrounds.zip") as archive:
        bg_ids = json.loads(archive.read("index.json"))
    class Collector(TextureLibrary):
        def motion(self, name, role, args):
            uses.add((name, role, tuple(args)))
    uses = set()
    textures = Collector()
    try:
        for move in moves.values():
            animation_render.compile_animation(move, programs, textures, 536, bg_ids, sounds)
    finally:
        textures.close()
    return sorted(uses)


def init_worker(elf):
    global player
    player = SourceSpritePlayer(elf)


def worker(use):
    name, role, args = use
    return use, sample_move(player, name, args)


def refresh(elf, output, jobs):
    uses = get_uses()
    print(f"Sampling {len(uses)} distinct sprite calls", flush=True)
    index = {}
    raw = bytearray()
    offsets = {}
    with multiprocessing.Pool(jobs, init_worker, (elf,)) as pool:
        for (name, role, args), track in pool.imap(worker, uses, chunksize=4):
            if track is None:
                continue
            data, life, variant = track
            if data not in offsets:
                offsets[data] = len(raw)
                raw.extend(data)
            index[motion_key(name, role, args)] = (offsets[data], len(data), life, variant)
    with write_zip(output) as archive:
        archive.writestr(ZipInfo("tracks.bin"), raw, compress_type=ZIP_DEFLATED, compresslevel=9)
        archive.writestr(ZipInfo("index.json"), json.dumps(index, sort_keys=True), compress_type=ZIP_DEFLATED)
    print(f"{len(index)} completed source callbacks; {len(offsets)} unique motion tracks")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("source_elf", type=Path)
    cli.add_argument("--output", type=Path, default=TRACKS)
    cli.add_argument("--jobs", type=int, default=4)
    args = cli.parse_args()
    refresh(args.source_elf, args.output, args.jobs)
