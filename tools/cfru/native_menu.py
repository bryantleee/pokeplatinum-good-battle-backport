"""Shared real ARM9 heap, card I/O and overlay fixture for native menu tests."""

import struct
import unittest

from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM, UC_HOOK_CODE

from test_starter_abilities import GLYPH, native

TEMPLATES = 0x02377000


class NativeMenu(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        class Cartridge(native.Creator):
            pass

        Cartridge.setUpClass()
        cls.cartridge = Cartridge
        cls.overlays = Cartridge.rom.loadArm9Overlays(cls.overlay_ids)

    def setUp(self):
        self.g = self.cartridge()
        self.g.cpu = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        self.cpu = self.g.cpu
        self.cpu.mem_map(0x01FF0000, 0x410000)
        for section in self.g.rom.loadArm9().sections:
            if 0x01FF0000 <= section.ramAddress < 0x02400000 and section.data:
                self.cpu.mem_write(section.ramAddress, bytes(section.data))
        for overlay in self.overlays.values():
            self.cpu.mem_write(overlay.ramAddress, bytes(overlay.data))
        self.arena = 0x02280000
        self.g.hook("OS_AllocFromArenaLo", self.allocate_arena)

        # Simulate card I/O below the NARC and message layers so the real heap
        # sees the ROM bank sizes and the menu decodes the cartridge's text.
        self.files = {}
        self.g.hook("FS_InitFile", lambda *_: 0)
        self.g.hook("FS_OpenFile", self.open_file)
        self.g.hook("FS_SeekFile", self.seek_file)
        self.g.hook("FS_ReadFile", self.read_file)
        self.g.hook("FS_CloseFile", self.close_file)
        for i, size in enumerate((0x10000, 0x1800, 0x1800, 0x60000)):
            self.cpu.mem_write(TEMPLATES + i * 8, struct.pack("<2I", size, 0))
        self.call("Heap_InitSystem", TEMPLATES, 4, 140, 0)

    def observe(self, symbol, events):
        addr = self.g.symbols[symbol] & ~1
        self.cpu.hook_add(
            UC_HOOK_CODE,
            lambda cpu, *_: events.append(cpu.reg_read(native.REGS[0])),
            begin=addr,
            end=addr,
        )

    def allocate_arena(self, arena_id, size, alignment, _):
        self.assertEqual(arena_id, 0)
        pointer = (self.arena + alignment - 1) & -alignment
        self.arena = pointer + size
        self.assertLess(self.arena, 0x02360000)
        return pointer

    def open_file(self, handle, name, *_):
        path = bytes(self.cpu.mem_read(name, 192)).split(b"\0")[0].decode()
        self.files[handle] = [self.g.rom.getFileByName(path), 0]
        return 1

    def seek_file(self, handle, offset, origin, _):
        data, old = self.files[handle]
        offset = struct.unpack("<i", struct.pack("<I", offset))[0]
        position = (0, old, len(data))[origin] + offset
        self.assertTrue(0 <= position <= len(data))
        self.files[handle][1] = position
        return 1

    def read_file(self, handle, target, count, _):
        data, pos = self.files[handle]
        chunk = data[pos : pos + count]
        self.assertEqual(len(chunk), count)
        self.assertTrue(target, f"card read of {count} bytes requested a null destination")
        self.cpu.mem_write(target, bytes(chunk))
        self.files[handle][1] += len(chunk)
        return len(chunk)

    def close_file(self, handle, *_):
        del self.files[handle]
        return 1

    def call(self, name, *args):
        return self.g.call(name, *args)

    def read(self, ptr, size=4):
        return int.from_bytes(self.cpu.mem_read(ptr, size), "little")

    def label(self, string):
        capacity, length = struct.unpack("<2H", self.cpu.mem_read(string, 4))
        self.assertLess(length, capacity)
        words = struct.unpack(f"<{length + 1}H", self.cpu.mem_read(string + 8, 2 * (length + 1)))
        self.assertEqual(words[-1], 0xFFFF)
        return "".join(GLYPH.get(word, " ") for word in words[:-1])
