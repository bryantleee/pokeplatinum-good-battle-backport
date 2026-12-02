"""Check the move animations and Nitro particle data packed in a Platinum cartridge.

Run with `python tools/cfru/test_bulk_animations.py [build-cfru]` or set
PLATINUM_BUILD. The test reads the ROM itself and requires ndspy, unicorn and arm-none-eabi-nm.
"""

import hashlib
import json
import os
import re
import struct
import subprocess
import sys
import unittest
from pathlib import Path
from zipfile import ZipFile

from ndspy import rom
from unicorn import UC_ARCH_ARM, UC_HOOK_CODE, UC_MODE_ARM, Uc
from unicorn.arm_const import (
    UC_ARM_REG_LR,
    UC_ARM_REG_PC,
    UC_ARM_REG_R0,
    UC_ARM_REG_R1,
    UC_ARM_REG_R2,
    UC_ARM_REG_R3,
    UC_ARM_REG_SP,
)

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "res/cfru_data"))
from archive import members, unbundle

BUILD = Path(os.environ.get("PLATINUM_BUILD", ROOT / "build-cfru"))
if __name__ == "__main__" and len(sys.argv) > 1 and not sys.argv[1].startswith("-"):
    BUILD = Path(sys.argv.pop(1))

# Length-prefix each archive member so moving a byte into the next member
# changes the digest too. These come from unmodified US Platinum (Rev 1).
STOCK_SCRIPTS = (
    501,
    "8a1853e8926a150219418bcffad3015dda643863a2774ace411a20fdd5d2fbe5",
)
STOCK_PARTICLES = (
    485,
    "6687a6df54562bcec646556b80e8315a66e6c1c1fc38dc2fc01a345f2f3f2e85",
)


def digest_members(records):
    digest = hashlib.sha256()
    for record in records:
        digest.update(struct.pack("<I", len(record)))
        digest.update(record)
    return digest.hexdigest()


class PackedAnimations(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        game = rom.NintendoDSRom.fromFile(BUILD / "pokeplatinum.us.nds")
        cls.renderer = game.loadArm9Overlays([12])[12]
        output = subprocess.check_output(
            ["arm-none-eabi-nm", BUILD / "main.nef"], text=True
        )
        cls.symbols = {
            name: int(addr, 16)
            for addr, name in re.findall(
                r"^(\w+) [A-Za-z] (\w+)$", output, re.MULTILINE
            )
        }
        cls.scripts = members(game.getFileByName("wazaeffect/we.arc"))[0]
        cls.particles = members(
            game.getFileByName("wazaeffect/effectdata/waza_particle.narc")
        )[0]
        with ZipFile(ROOT / "res/cfru_data/catalog.zip") as baseline:
            cls.prior_scripts = unbundle(baseline.read("anim"))
            cls.prior_particles = unbundle(baseline.read("particles"))
        cls.catalog = json.loads(
            (ROOT / "res/cfru_data/animation_sources/catalog.json").read_text()
        )

    def test_retail_and_existing_custom_resources(self):
        for records, (count, digest) in [
            (self.scripts, STOCK_SCRIPTS),
            (self.particles, STOCK_PARTICLES),
        ]:
            self.assertEqual(digest_members(records[:count]), digest)
        end = STOCK_PARTICLES[0] + len(self.prior_particles)
        self.assertEqual(self.particles[STOCK_PARTICLES[0] : end], self.prior_particles)
        self.assertGreater(len(self.particles), end)
        # Scald and Moonblast have dedicated native DS choreography.
        for name in ("SCALD", "MOONBLAST"):
            move = self.catalog[name]["ids"][0]
            self.assertEqual(
                self.scripts[move], self.prior_scripts[move - STOCK_SCRIPTS[0]], name
            )

    def test_cartridge_replaces_every_shared_default_and_type_flash(self):
        self.assertEqual(len(self.scripts), 1256)
        defined = set()
        for name, row in self.catalog.items():
            ids = row["ids"]
            self.assertFalse(defined.intersection(ids), name)
            defined.update(ids)
            if row["baseline"] in ("shared_hg_default", "diamond_plus_type_flash"):
                for move in ids:
                    with self.subTest(move=move, name=name):
                        self.assertTrue(
                            self.scripts[move]
                            != self.prior_scripts[move - STOCK_SCRIPTS[0]],
                            "packed script still uses the previous fallback",
                        )
            if len(ids) == 2:
                self.assertEqual(self.scripts[ids[0]], self.scripts[ids[1]], name)
        self.assertEqual(defined, set(range(768, 1067)) | set(range(1100, 1256)))
        for hole in set(range(STOCK_SCRIPTS[0], len(self.scripts))) - defined:
            self.assertEqual(
                self.scripts[hole], self.prior_scripts[hole - STOCK_SCRIPTS[0]], hole
            )
        # Both category variants of the retained hg-engine Mindstorm previously
        # waited on a visual task indefinitely when played on either DS side.
        self.assertEqual(self.catalog["MAX_MINDSTORM"]["ids"], [1162, 1163])
        for move in (1162, 1163):
            self.assertNotEqual(
                self.scripts[move], self.prior_scripts[move - STOCK_SCRIPTS[0]]
            )
        self.assertEqual(self.scripts[1162], self.scripts[1163])
        examples = ("STONE_AXE", "BREAKNECK_BLITZ", "G_MAX_WILDFIRE", "COURT_CHANGE")
        scripts = [
            bytes(self.scripts[self.catalog[name]["ids"][0]]) for name in examples
        ]
        self.assertEqual(len(set(scripts)), len(examples))

    def test_reachable_instructions_and_resource_lifetimes(self):
        for name, row in self.catalog.items():
            move = row["ids"][0]
            program = self.scripts[move]
            if program == self.prior_scripts[move - STOCK_SCRIPTS[0]]:
                continue
            with self.subTest(move=move, name=name):
                self.check_program(program)

    def check_program(self, program):
        # Opcode widths come from Platinum's native VM. Jump offsets count
        # words from the displacement itself. Motion traces can follow End.
        widths = {
            0: 2,
            1: 1,
            4: 1,
            5: 2,
            12: 3,
            15: 2,
            16: 3,
            18: 3,
            20: 1,
            22: 3,
            24: 6,
            25: 5,
            26: 4,
            29: 1,
            34: 4,
            50: 1,
            51: 3,
            53: 2,
            56: 1,
            57: 2,
            58: 5,
            59: 1,
            60: 2,
            86: 4,
            87: 3,
            89: 3,
            90: 1,
            92: 6,
        }
        self.assertEqual(len(program) % 4, 0)
        words = struct.unpack(f"<{len(program) // 4}I", program)
        queue = [(0, None)]
        visited = set()
        owners = {}
        ended = False
        traces = set()

        def signed_word(i):
            return struct.unpack_from("<i", program, i * 4)[0]

        def cue(pos, bank):
            self.assertIsNotNone(bank)
            self.assertLess(pos + 6, len(words))
            res, flags, _, _, _, duration, count = words[pos : pos + 7]
            resource_count, tex_count = struct.unpack_from(
                "<HH", self.particles[bank], 8
            )
            self.assertLess(res, resource_count)
            self.assertGreater(duration, 0)
            stop = pos + 7 + count
            self.assertLessEqual(stop, len(words))
            ticks = 0
            for frame in words[pos + 7 : stop]:
                self.assertLess(frame & 255, tex_count)
                self.assertGreater(frame >> 8, ticks)
                ticks = frame >> 8
            if flags & (1 << 14):
                target = stop + signed_word(stop)
                self.assertIn(target, range(len(words)))
                traces.add(target)
                stop += 1
            return stop

        while queue:
            pc, bank = queue.pop()
            if (pc, bank) in visited:
                continue
            self.assertIn(pc, range(len(words)))
            visited.add((pc, bank))
            opcode = words[pc]
            size = widths.get(opcode)
            if opcode == 45:
                size = 3 + words[pc + 2]
            elif opcode == 85:
                size = cue(pc + 1, bank) - pc
            elif opcode == 88:
                pos = pc + 2
                for _ in range(words[pc + 1]):
                    pos = cue(pos + 1, bank)
                size = pos - pc
            elif opcode == 91:
                channel = words[pc + 1] & 15
                if channel in (0, 6, 7, 11, 12):
                    size = {0: 2, 6: 6, 7: 3, 11: 4, 12: 4}[channel]
                else:
                    self.assertIn(channel, (1, 2, 3, 4, 5, 8, 9, 10))
                    size = 3 + 2 * (words[pc + 2] & 65535)
            self.assertIsNotNone(size, f"unexpected opcode {opcode} at word {pc}")
            self.assertLessEqual(pc + size, len(words))
            for index in range(pc, pc + size):
                self.assertEqual(
                    owners.setdefault(index, pc),
                    pc,
                    "jump into command operands",
                )
            if opcode == 51:
                self.assertIsNone(bank)
                self.assertEqual(words[pc + 1], 0)
                bank = words[pc + 2]
                self.assertIn(bank, range(len(self.particles)))
            elif opcode == 53:
                self.assertEqual(words[pc + 1], 0)
                self.assertIsNotNone(bank)
                bank = None
            elif opcode == 4:
                self.assertIsNone(bank, "particle bank leaked at End")
                ended = True
                continue
            if opcode in (15, 86):
                offset = pc + size - 1
                queue.append((offset + signed_word(offset), bank))
                if opcode == 15:
                    continue
            queue.append((pc + size, bank))
        self.assertTrue(ended)
        for target in sorted(traces):
            begin = target * 4
            pos = begin
            affine = program[pos] == 0
            if affine:
                self.assertEqual(program[pos : pos + 4], b"\0AFF")
                pos += 4
            own, foe, own_life, foe_life = struct.unpack_from("<4B", program, pos)
            pos += 4
            key_stride = 12 if affine else 8
            for count, lifetime in ((own, own_life), (foe, foe_life)):
                self.assertGreater(count, 0)
                self.assertGreater(lifetime, 0)
                previous_tick = -1
                for i in range(count):
                    tick, hidden, _x_weight, _y_weight, _x, _y = struct.unpack_from(
                        "<BBbbhh", program, pos
                    )
                    self.assertGreater(tick, previous_tick)
                    self.assertLess(tick, lifetime)
                    if i == 0:
                        self.assertEqual(tick, 0)
                    self.assertIn(hidden, (0, 1))
                    if affine:
                        # Q8 scale and unsigned turn are both 16-bit.
                        struct.unpack_from("<HH", program, pos + 8)
                    previous_tick = tick
                    pos += key_stride
            self.assertLessEqual(pos, len(program))
            self.assertTrue(
                owners.keys().isdisjoint(range(target, pos // 4)),
                "motion keys overlap executable bytecode",
            )

    def native_renderer(self):
        cpu = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        cpu.mem_map(0x02000000, 0x400000)
        cpu.mem_write(self.renderer.ramAddress, bytes(self.renderer.data))
        return cpu

    def test_affine_track_motion_from_both_camera_sides(self):
        cpu = self.native_renderer()
        system, context, cue, emitter, particle = (
            0x023D0000,
            0x023D1000,
            0x023D2000,
            0x023D3000,
            0x023D4000,
        )
        stop, stack = 0x023FFFF0, 0x023FE000
        cpu.mem_write(system + 0xC0, struct.pack("<I", context))
        cpu.mem_write(emitter + 8, struct.pack("<I", particle))
        # The key data follows the pointer word after the texture table.
        cpu.mem_write(cue + 28, struct.pack("<I", 1))
        keys = [
            (0, 0, 0, 0, 0, 0, 256, 65500),
            (4, 0, 64, 64, 8, 4, 128, 100),
            (0, 1, 0, 0, 0, 0, 256, 61440),
            (4, 0, 64, 64, -8, 4, 512, 4096),
        ]
        cpu.mem_write(
            cue + 32,
            b"\0AFF"
            + bytes((2, 2, 5, 5))
            + b"".join(struct.pack("<BBbbhhHH", *key) for key in keys),
        )
        positions = [(1000, 2000, 3000), (5000, 8000, 1000)]

        def side(cpu, *_):
            cpu.reg_write(UC_ARM_REG_R0, 3 if cpu.reg_read(UC_ARM_REG_R1) == 0 else 4)
            cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))

        def coordinates(cpu, *_):
            point = positions[cpu.reg_read(UC_ARM_REG_R1)]
            cpu.mem_write(cpu.reg_read(UC_ARM_REG_R2), struct.pack("<3i", *point))
            cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))

        def divide(cpu, *_):
            cpu.reg_write(
                UC_ARM_REG_R0,
                cpu.reg_read(UC_ARM_REG_R0) // cpu.reg_read(UC_ARM_REG_R1),
            )
            cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))

        for name, callback in (
            ("BattleAnimUtil_GetBattlerSide", side),
            ("BattleAnimUtil_GetBattlerWorldPos_Normal", coordinates),
            ("_s32_div_f", divide),
        ):
            address = self.symbols[name]
            cpu.hook_add(UC_HOOK_CODE, callback, begin=address, end=address)

        def sample(actor, age, after_update):
            cpu.mem_write(context + 20, struct.pack("<HH", actor, actor ^ 1))
            cpu.mem_write(emitter + 76, struct.pack("<H", age))
            cpu.reg_write(UC_ARM_REG_SP, stack)
            cpu.reg_write(UC_ARM_REG_LR, stop | 1)
            for reg, arg in zip(
                (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3),
                (emitter, system, cue, after_update),
            ):
                cpu.reg_write(reg, arg)
            cpu.emu_start(self.symbols["CfruSampleSpriteTrack"] | 1, stop, count=10000)
            self.assertEqual(cpu.reg_read(UC_ARM_REG_PC), stop)

        for actor, x, scale, rotation, alpha in (
            (0, 3576, 192, 32, 31),
            (1, 2424, 384, 0, 0),
        ):
            sample(actor, 2, 0)
            self.assertEqual(
                struct.unpack("<3i", cpu.mem_read(emitter + 40, 12)), (x, 4712, 2000)
            )
            sample(actor, 3, 1)
            self.assertEqual(
                struct.unpack("<H", cpu.mem_read(particle + 52, 2))[0], scale * 16
            )
            self.assertEqual(
                struct.unpack("<H", cpu.mem_read(particle + 32, 2))[0], rotation
            )
            self.assertEqual(
                struct.unpack("<H", cpu.mem_read(particle + 46, 2))[0] & 31, alpha
            )

    def test_move_selected_in_battle_reaches_its_cartridge_script(self):
        # The original StartMove upper bound was the last Gen IV move. Testing
        # the NARC alone cannot detect its substitution of Pound during play.
        cpu = self.native_renderer()
        system, anim, target, context = 0x023D0000, 0x023D1000, 0x023D2000, 0x023D3000
        names = re.findall(
            r"^    (NARC_INDEX_\w+)",
            (ROOT / "include/constants/narc.h").read_text(),
            re.MULTILINE,
        )
        moves = names.index("NARC_INDEX_WAZAEFFECT__WE")
        secondary = names.index("NARC_INDEX_WAZAEFFECT__WE_SUB")
        cpu.mem_write(system + 12, struct.pack("<I", 1))
        cpu.mem_write(system + 0xC0, struct.pack("<I", context))
        cpu.mem_write(target, struct.pack("<I", 0x023D4000))
        observed = []

        def load(cpu, _address, _size, _data):
            observed.append((cpu.reg_read(UC_ARM_REG_R0), cpu.reg_read(UC_ARM_REG_R1)))
            cpu.emu_stop()

        def skip_blending(cpu, _address, _size, _data):
            cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))

        for name, callback in (
            ("NARC_AllocAndReadWholeMemberByIndexPair", load),
            ("BattleAnimSystem_SetDefaultAlphaBlending", skip_blending),
        ):
            address = self.symbols[name]
            cpu.hook_add(UC_HOOK_CODE, callback, begin=address, end=address)
        cases = [
            (moves, 33, 33),
            (moves, 769, 769),
            (moves, 1046, 1046),
            (moves, 1100, 1100),
            (moves, 1255, 1255),
            (moves, 1067, 1),
            (moves, 0, 1),
            (moves, 1256, 1),
            (secondary, 4, 4),
            (secondary, 1046, 1),
        ]
        for archive, requested, expected in cases:
            cpu.mem_write(target + 0x68, struct.pack("<I", archive))
            cpu.reg_write(UC_ARM_REG_SP, 0x023FE000)
            cpu.reg_write(UC_ARM_REG_LR, 0x023FFFF1)
            for reg, value in zip(
                (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3),
                (system, anim, requested, target),
            ):
                cpu.reg_write(reg, value)
            cpu.emu_start(
                self.symbols["BattleAnimSystem_StartMove"] | 1, 0x023FFFF0, count=5000
            )
            self.assertEqual(observed.pop(), (archive, expected))

    def test_animation_vm_dispatch_and_branches(self):
        cpu = self.native_renderer()
        stop, system, context, script = 0x023FFFF0, 0x023D0000, 0x023D2000, 0x023D3000

        def write_word(address, value):
            cpu.mem_write(address, struct.pack("<I", value))

        def read_word(address):
            return struct.unpack("<I", cpu.mem_read(address, 4))[0]

        def call(address, arg):
            cpu.reg_write(UC_ARM_REG_SP, 0x023FE000)
            cpu.reg_write(UC_ARM_REG_R0, arg)
            cpu.reg_write(UC_ARM_REG_LR, stop | 1)
            cpu.emu_start(address | 1, stop, count=2000)
            self.assertEqual(cpu.reg_read(UC_ARM_REG_PC), stop)
            return cpu.reg_read(UC_ARM_REG_R0)

        def command(number):
            return call(self.symbols["BattleAnimSystem_GetScriptCmd"], number)

        native = (
            "BattleAnimScriptCmd_CfruParticle",
            "BattleAnimScriptCmd_CfruBranch",
            "BattleAnimScriptCmd_CfruVisible",
            "BattleAnimScriptCmd_CfruBurst",
            "BattleAnimScriptCmd_CfruSound",
            "BattleAnimScriptCmd_CfruRestore",
            "BattleAnimScriptCmd_CfruMotion",
            "BattleAnimScriptCmd_CfruVisual",
        )
        for opcode, name in enumerate(native, 85):
            self.assertEqual(command(opcode), self.symbols[name] | 1)
        self.assertEqual(
            command(84), self.symbols["BattleAnimScriptCmd_WaitForLRX"] | 1
        )
        command_names = (ROOT / "include/data/scripts/btlanimcmd.h").read_text()
        past_last = len(re.findall(r"^ScriptCommand\(", command_names, re.MULTILINE))
        self.assertEqual(command(past_last), 0)
        self.assertEqual(command(0xFFFFFFFF), 0)

        write_word(system + 0xC0, context)
        cpu.mem_write(context + 20, struct.pack("<HH", 0, 2))  # Partner targeting.
        # MoveAnimation carries its move-specific variant (drive type,
        # physical/special category, charging phase, or strike index) at +1.
        # Populate its real battle fields to exercise every control-flow mode.
        cpu.mem_write(context + 1, bytes([13]))
        write_word(context + 12, 3 << 19)
        write_word(context + 0xD4, 2)  # Doubles.
        cpu.mem_write(context + 0xD8, struct.pack("<4H", 479, 25, 412, 35))
        cpu.mem_write(context + 0xE8, bytes([2, 0, 1, 0]))
        write_word(context + 0xC4, 0x023D8000)

        def side(cpu, *_):
            cpu.reg_write(
                UC_ARM_REG_R0, 3 if cpu.reg_read(UC_ARM_REG_R1) % 2 == 0 else 4
            )
            cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))

        def clock(cpu, *_):
            cpu.mem_write(cpu.reg_read(UC_ARM_REG_R0), struct.pack("<3I", 18, 0, 0))
            cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))

        def sprite_state(cpu, address, *_):
            active = address == self.symbols["PokemonSprite_IsActive"]
            cpu.reg_write(UC_ARM_REG_R0, int(active))
            cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))

        for name, hook in (
            ("BattleAnimUtil_GetBattlerSide", side),
            ("RTC_GetCurrentTime", clock),
            ("PokemonSprite_IsActive", sprite_state),
            ("PokemonSprite_GetAttribute", sprite_state),
        ):
            address = self.symbols[name]
            cpu.hook_add(UC_HOOK_CODE, hook, begin=address, end=address)
        branch = command(86)
        for kind, value, expected_match in (
            (0, 13, True),
            (0, 0, False),
            (1, 1, True),
            (2, 1, True),
            (3, 1, True),
            (4, 1, False),
            (5, 1, True),
            (6, 1, True),
            (7, 2, True),
            (8, 2, True),
            (9, 3, True),
            (10, 1, False),
            (11, 479, True),
            (12, 1, True),
        ):
            for displacement in (8, -3):
                cpu.mem_write(
                    script, struct.pack("<IIIi", 86, kind, value, displacement)
                )
                write_word(system + 24, script)
                with self.subTest(kind=kind, displacement=displacement):
                    call(branch, system)
                    self.assertEqual(
                        read_word(system + 24),
                        script + (3 + (displacement if expected_match else 1)) * 4,
                    )

        # Counted texture keyframes must shift the instruction pointer exactly
        # once, even if no emitter is available in the hardware particle pool.
        graphics_calls = []
        registers = (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)

        def mock_graphics(cpu, address, _size, _data):
            graphics_calls.append(tuple(cpu.reg_read(reg) for reg in registers))
            cpu.reg_write(UC_ARM_REG_R0, 0)
            cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))

        for name in (
            "ParticleSystem_SetCameraProjection",
            "ParticleSystem_CreateEmitterWithCallback",
        ):
            address = self.symbols[name]
            cpu.hook_add(UC_HOOK_CODE, mock_graphics, begin=address, end=address)
        particles = 0x023D4000
        write_word(context + 28, particles)
        for frames in ((), (0x600,), (0x500, 0xA01, 0xF02)):
            words = (85, 7, 4, 0, 0, 0, 15, len(frames), *frames)
            cpu.mem_write(script, struct.pack(f"<{len(words)}I", *words))
            write_word(system + 24, script)
            call(command(85), system)
            self.assertEqual(read_word(system + 24), script + len(words) * 4)
            self.assertEqual(graphics_calls[-1][:2], (particles, 7))

    def test_generated_spa_texture_boundaries(self):
        # SPLManager_LoadResources walks the serialized texture sizes. A valid
        # Nitro header alone will not catch a bad palette or texel offset.
        start = STOCK_PARTICLES[0] + len(self.prior_particles)
        for index, data in enumerate(self.particles[start:], start):
            with self.subTest(particle_library=index):
                (
                    magic,
                    version,
                    emitters,
                    textures,
                    _,
                    res_size,
                    tex_size,
                    tex_start,
                    _,
                ) = struct.unpack_from("<4s4sHH5I", data)
                self.assertEqual((magic, version), (b" APS", b"12_1"))
                self.assertGreater(emitters, 0)
                self.assertGreater(textures, 0)
                self.assertEqual(tex_start, 32 + res_size)
                self.assertEqual(tex_start + tex_size, len(data))
                position = tex_start
                for _ in range(textures):
                    values = struct.unpack_from("<4s7I", data, position)
                    tag, flags, image_size, palette_at, palette_size, _, _, size = (
                        values
                    )
                    self.assertEqual(tag, b" TPS")
                    self.assertGreaterEqual(size, 32)
                    self.assertLessEqual(position + size, len(data))
                    self.assertLessEqual(32 + image_size, size)
                    if flags & (1 << 17):  # useSharedTexture
                        self.assertLess((flags >> 18) & 255, textures)
                    else:
                        self.assertGreater(image_size, 0)
                    if palette_size:
                        self.assertGreaterEqual(palette_at, 32 + image_size)
                        self.assertLessEqual(palette_at + palette_size, size)
                    position += size
                self.assertEqual(position, len(data))


if __name__ == "__main__":
    unittest.main()
