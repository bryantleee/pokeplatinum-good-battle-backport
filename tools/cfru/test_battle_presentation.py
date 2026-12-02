"""Exercise Platinum's battle buttons, terrain compositor and HP box controller."""
import json
import struct
from pathlib import Path
from zipfile import ZipFile
import unittest

from unicorn import UC_HOOK_CODE
from unicorn.arm_const import (
    UC_ARM_REG_LR, UC_ARM_REG_PC, UC_ARM_REG_R0, UC_ARM_REG_R1,
    UC_ARM_REG_R2, UC_ARM_REG_R3, UC_ARM_REG_SP,
)

import test_battle as native


class BattlePresentation(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        native.BattleROM.setUpClass()

    def setUp(self):
        self.g = native.BattleROM()
        self.g.setUp()
        self.g.put(self.g.sys + 0x44, 2)
        self.uc = self.g.uc

    def hook(self, name, callback):
        address = self.g.syms[name] & ~1
        def dispatch(cpu, *_):
            args = [cpu.reg_read(reg) for reg in (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)]
            cpu.reg_write(UC_ARM_REG_R0, callback(*args) or 0)
            cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))
        handle = self.uc.hook_add(UC_HOOK_CODE, dispatch, begin=address, end=address)
        self.addCleanup(self.uc.hook_del, handle)

    def test_complete_names_and_wide_button(self):
        g = self.g
        memory = 0x02360000
        def alloc(heap, size, *_):
            nonlocal memory
            address = memory
            memory += (size + 3) & ~3
            return address
        bank = g.archive('msgdata/pl_msg.narc')[647]
        def read(narc, number, offset, size):
            self.assertEqual(number, 647)
            dest = g.word(self.uc.reg_read(UC_ARM_REG_SP))
            self.uc.mem_write(dest, bytes(bank[offset:offset + size]))
        for name in ('Heap_Alloc', 'Heap_AllocAtEnd'):
            self.hook(name, alloc)
        for name in ('Heap_Free', 'NARC_dtor'):
            self.hook(name, lambda *_: 0)
        self.hook('NARC_ctor', lambda *_: 1)
        self.hook('NARC_ReadFromMember', read)
        for key, name in (('MOVE_ELECTRIC_TERRAIN', 'Electric Terrain'), ('MOVE_MOONBLAST', 'Moonblast')):
            label = g.call('MessageUtil_MoveName', g.constants[key], 5)
            length = int.from_bytes(self.uc.mem_read(label + 2, 2), 'little')
            self.assertEqual(length, len(name))
            self.assertEqual(self.uc.mem_read(label + 8 + 2 * length, 2), b'\xff\xff')

        layout, bitmap, width = 0x02361000, 0x02362000, 120
        g.put(layout + 7, 15, 1)
        g.put(layout + 8, 2, 1)
        g.put(layout + 12, bitmap)
        g.put(layout + 16, 15, 2)
        g.put(layout + 18, width, 2)
        source = bytes((7 * i + i // 23) % 256 for i in range(15 * 2 * 32))
        self.uc.mem_write(bitmap, source)
        g.call('FitMoveButton', layout)
        self.assertEqual(self.uc.mem_read(layout + 16, 4), struct.pack('<HH', 12, 96))
        data = self.uc.mem_read(bitmap, 12 * 2 * 32)
        def pixel(image, tiles, x, y):
            offset = ((y // 8) * tiles + x // 8) * 32 + (y % 8) * 4 + (x % 8) // 2
            return (image[offset] >> (4 * (x & 1))) & 15
        for y in range(16):
            for x in range(96):
                self.assertEqual(pixel(data, 12, x, y), pixel(source, 15, x * (width - 1) // 95, y))

    def test_matchup_buttons(self):
        g = self.g
        label = 0x02372000
        self.uc.mem_write(label, struct.pack('<HHI', 4, 0, 0xB6F8D2EC))
        source = g.ctx + 0x2D40
        foe = source + 0xC0
        def matchup(move, types):
            self.uc.mem_write(foe + 0x24, bytes(types))
            g.call('Cfru_MenuMatchup', g.sys, 0, move, label)
            return struct.unpack('<HHH', self.uc.mem_read(label + 8, 6))
        self.assertEqual(matchup(85, (11, 11)), (0x176, 0x123, 0xffff))  # Electric into Water
        self.assertEqual(matchup(85, (11, 2)), (0x176, 0x125, 0xffff))
        self.assertEqual(matchup(85, (4, 4)), (0x176, 0x121, 0xffff))
        self.assertEqual(matchup(85, (12, 12)), (0x196, 0x123, 0xffff))
        self.assertEqual(matchup(85, (12, 16)), (0x196, 0x125, 0xffff))
        pp = (0x13A, 0x13A, 0xffff)
        self.assertEqual(matchup(85, (0, 0)), pp)
        self.assertEqual(matchup(45, (11, 11)), pp)  # Growl
        self.assertEqual(matchup(237, (11, 11)), pp)  # Hidden Power has variable type.
        g.put(g.sys + 0x44, 4)
        second = source + 3 * 0xC0
        g.put(second + 0x4C, 50)
        self.uc.mem_write(second + 0x24, bytes((12, 12)))
        self.assertEqual(matchup(85, (11, 11)), pp)  # Two targets disagree.
        g.put(second + 0x4C, 0)
        self.assertEqual(matchup(85, (11, 11)), (0x176, 0x123, 0xffff))

    def test_move_hp_bar_setting_and_interruptions(self):
        g = self.g
        field, flags = 0x02362000, 0x02362100
        self.hook('SaveData_Ptr', lambda *_: field)
        self.hook('SaveData_GetFieldOverworldState', lambda *_: field)
        self.hook('MoveTable_LoadParam', lambda *_: 0x80)
        for enabled in (False, True, False):
            g.call('CfruField_SetOption', field, 5, enabled)
            g.call('BattleDisplay_GetAnimHideFlags', flags, flags + 1, 0, 0, 85)
            self.assertEqual(self.uc.mem_read(flags, 2), bytes((enabled, 1)))
        parts = []
        for i in (0, 1):
            obj = 0x02360000 + i * 0x400
            g.put(g.sys + 0x34 + i * 4, obj)
            box = obj + 0x28
            g.put(box + 0x28, 100)
            for j in (0, 1):
                managed = obj + 0x200 + 0x80 * j
                sprite = managed + 0x10
                initial = int(i == 0 or j == 0)
                g.put(box + 4 + 4*j, managed)
                g.put(managed, sprite)
                g.put(sprite + 0x34, initial, 1)
                parts.append(sprite + 0x34)
        def flags_now():
            return [self.uc.mem_read(p, 1)[0] for p in parts]
        g.call('Cfru_HideAnimationBars', g.sys, 1)
        self.assertEqual(flags_now(), [0, 0, 0, 0])
        g.call('Cfru_HideAnimationBars', g.sys, 2)
        g.call('Cfru_RestoreAnimationBars', g.sys, 1)
        self.assertEqual(flags_now(), [0, 0, 0, 0])
        g.call('Cfru_RestoreAnimationBars', g.sys, 0)
        self.assertEqual(flags_now(), [1, 1, 1, 0])
        g.call('Cfru_HideAnimationBars', g.sys, 3)
        g.put(0x02360400 + 0x28 + 0x28, 0)  # A battler fainted while bars were hidden.
        g.call('Cfru_RestoreAnimationBars', g.sys, 3)
        self.assertEqual(flags_now(), [1, 1, 0, 0])

    def test_terrain_compositor(self):
        g = self.g
        bg = g.archive('battle/graphic/pl_batt_bg.narc')
        library = Path(__file__).resolve().parents[2] / "res/cfru_data/animation_backgrounds.zip"
        with ZipFile(library) as archive:
            ids = sorted(set(json.loads(archive.read("index.json")).values()))
            self.assertEqual(len(bg), 346 + 4 * len(ids))
            self.assertEqual(ids, list(range(58, 58 + len(ids))))
            for bg_id in ids:
                start = 346 + 4 * (bg_id - 58)
                for index, suffix in enumerate(("ncgr", "nclr", "nscr", "reverse.nscr")):
                    self.assertEqual(bg[start + index], archive.read(f"{bg_id}.{suffix}"))
        original, colors, packed = 0x02352000, 0x02364000, 0x02366000
        for off, addr in ((4, 0x02361000), (0x28, 0x02363000), (0x220, original), (0x224, colors)):
            g.put(g.sys + off, addr)
        native_pixels = bytes((1, 0x73)) * 32768
        native_colors = bytes(range(256)) * 2
        self.uc.mem_write(original, native_pixels)
        self.uc.mem_write(colors, native_colors)
        pixels, palettes, loaded = bytearray(65536), [], []
        def load(archive, slot, *_):
            loaded.append(slot)
            self.uc.mem_write(packed, bytes(bg[slot]))
            return packed
        def tiles(config, layer, source, size):
            self.assertEqual(layer, 3)
            # GX uses DMA. The ARM9 cartridge stack lives in DTCM and cannot
            # supply its tiles, even though the CPU can read the bytes there.
            self.assertFalse(g.stack - 0x2000 < source <= g.stack)
            self.assertEqual(source % 32, 0)
            pos = 64 * g.word(self.uc.reg_read(UC_ARM_REG_SP))
            pixels[pos:pos+size] = self.uc.mem_read(source, size)
        self.hook('NARC_AllocAtEndAndReadWholeMemberByIndexPair', load)
        self.hook('Heap_Free', lambda *_: 0)
        self.hook('Bg_GetTilemapBuffer', lambda *_: 1)
        self.hook('Bg_LoadTiles', tiles)
        self.hook('PaletteData_LoadBuffer', lambda _, p, *args: palettes.append(bytes(self.uc.mem_read(p,32))))
        self.hook('Bg_LoadPalette', lambda _, p, *args: palettes.append(bytes(self.uc.mem_read(p,32))))
        def render(force):
            self.uc.reg_write(UC_ARM_REG_R0, g.sys)
            self.uc.reg_write(UC_ARM_REG_R1, force)
            self.uc.reg_write(UC_ARM_REG_SP, g.stack)
            self.uc.reg_write(UC_ARM_REG_LR, 0x023ff001)
            self.uc.emu_start(g.syms['Cfru_RenderTerrain'] | 1, 0x023ff000, count=2500000)
            self.assertEqual(self.uc.reg_read(UC_ARM_REG_PC), 0x023ff000)
        distinct = set()
        for slot, terrain in enumerate((13, 12, 23, 14), 342):
            self.assertEqual(g.call('Cfru_SetTerrain', g.ctx, terrain, 1), 1)
            render(0)
            art = bg[slot]
            expected = b''.join(bytes((color,)) * (n+1) for n,color in zip(art[32::2], art[33::2]))
            self.assertEqual(len(expected), 65536)
            self.assertEqual(pixels[::2], expected[::2])
            self.assertEqual(pixels[1::2], native_pixels[1::2])
            self.assertEqual(palettes[-2:], [art[:32]] * 2)
            distinct.add(bytes(pixels))
            render(0)
            self.assertEqual(loaded.count(slot), 1)
            render(1)
            self.assertEqual(loaded.count(slot), 2)
        self.assertEqual(len(distinct), 4)
        g.call('Cfru_TickTerrain', g.ctx)
        render(0)
        self.assertEqual(pixels, native_pixels)
        self.assertEqual(palettes[-2:], [native_colors[32:64]] * 2)


if __name__ == '__main__':
    unittest.main()
