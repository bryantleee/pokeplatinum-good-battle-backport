"""Run the packed PC controller and allocator. Usage: python tools/cfru/test_storage_menu.py build-cfru"""

import struct
import unittest

from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM, UC_HOOK_CODE

from test_starter_abilities import GLYPH, native

APP, SESSION, SAVE, OPTIONS = 0x02375000, 0x02375100, 0x02375200, 0x02375300
PARTY, TEMPLATES, VALUE = 0x02376000, 0x02377000, 0x02377100
BOX = 0x02360000
APPLICATION_HEAP, BOX_HEAP = 3, 9
BOX_CAPACITY = 30


class StorageMenu(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        class Cartridge(native.Creator):
            pass

        Cartridge.setUpClass()
        cls.cartridge = Cartridge
        cls.overlay = Cartridge.rom.loadArm9Overlays([19])[19]

    def setUp(self):
        self.g = self.cartridge()
        self.g.cpu = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        self.cpu = self.g.cpu
        self.cpu.mem_map(0x01FF0000, 0x410000)
        for section in self.g.rom.loadArm9().sections:
            if 0x01FF0000 <= section.ramAddress < 0x02400000 and section.data:
                self.cpu.mem_write(section.ramAddress, bytes(section.data))
        self.cpu.mem_write(self.overlay.ramAddress, bytes(self.overlay.data))
        self.arena = 0x02280000
        self.g.hook("OS_AllocFromArenaLo", self.allocate_arena)

        # Simulate card I/O below the NARC and message layers so the real heap
        # sees the ROM bank sizes, and previews decode the cartridge's text.
        self.files = {}
        self.g.hook("FS_InitFile", lambda *_: 0)
        self.g.hook("FS_OpenFile", self.open_file)
        self.g.hook("FS_SeekFile", self.seek_file)
        self.g.hook("FS_ReadFile", self.read_file)
        self.g.hook("FS_CloseFile", self.close_file)
        for name, address in (
            ("SaveData_GetParty", PARTY),
            ("SaveData_GetPCBoxes", BOX),
            ("SaveData_GetChatotCry", OPTIONS + 64),
            ("SaveData_GetOptions", OPTIONS),
            ("SaveData_GetDexMode", 1),
            ("SaveData_SetFullSaveRequired", 0),
            ("BoxGraphics_Load", 0),
            ("BoxGraphics_Free", 0),
        ):
            self.g.hook(name, lambda *_, result=address: result)
        self.selection = []
        self.observe("BoxMonSelection_Init", self.selection)
        self.cpu.mem_write(APP + 24, struct.pack("<I", SESSION))
        self.cpu.mem_write(SESSION, struct.pack("<2I", SAVE, 2))  # PC_MODE_MOVE_MONS
        self.cpu.mem_write(PARTY, struct.pack("<2I", 6, 0))
        for i, size in enumerate((0x10000, 0x1800, 0x1800, 0x60000)):
            self.cpu.mem_write(TEMPLATES + i * 8, struct.pack("<2I", size, 0))
        self.call("Heap_InitSystem", TEMPLATES, 4, 140, 0)
        self.call("PCBoxes_Init", BOX)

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
        self.assertLess(self.arena, BOX)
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

    def set_mon(self, mon, field, value):
        self.cpu.mem_write(VALUE, struct.pack("<I", value))
        self.call("BoxPokemon_SetValue", mon, self.g.fields["MON_DATA_" + field], VALUE)

    def label(self, string):
        capacity, length = struct.unpack("<2H", self.cpu.mem_read(string, 4))
        self.assertLess(length, capacity)
        words = struct.unpack(f"<{length + 1}H", self.cpu.mem_read(string + 8, 2 * (length + 1)))
        self.assertEqual(words[-1], 0xFFFF)
        return "".join(GLYPH[word] for word in words[:-1])

    def test_close_each_empty_storage_mode(self):
        free_before = self.call("HeapExp_FndGetTotalFreeSize", APPLICATION_HEAP)
        # Deposit, Withdraw, Move Pokémon, Move Items and Compare.
        for mode in range(5):
            self.cpu.mem_write(SESSION + 4, struct.pack("<I", mode))
            self.assertEqual(self.call("BoxAppMan_Init", APP, 0), 1)
            self.assertTrue(self.read(self.selection[-1]), f"mode {mode} exhausted the PC data heap")
            self.assertEqual(self.call("BoxAppMan_Exit", APP, 0), 1)
            self.assertEqual(self.call("HeapExp_FndGetTotalFreeSize", APPLICATION_HEAP), free_before)
            self.assertFalse(self.files)

    def test_open_preview_move_full_box_and_close(self):
        free_before = self.call("HeapExp_FndGetTotalFreeSize", APPLICATION_HEAP)
        size = self.call("BoxPokemon_GetStructSize")
        self.assertEqual(size, 136)
        # The first box resides in the retail block, the last in CFRU's save extension.
        for cycle, box_id in enumerate((0, 24)):
            self.call("PCBoxes_SetCurrentBox", BOX, box_id)
            mons = [self.call("PCBoxes_GetBoxMonAt", BOX, box_id, i) for i in range(BOX_CAPACITY)]
            for i, mon in enumerate(mons):
                species, form, ability = i + 1, 0, 0
                if i == 0:
                    species, ability = 748, 89  # Crabominable, Iron Fist
                elif i == 29:
                    species, form, ability = 199, 1, 82  # Galarian Slowking, Curious Medicine (stored as Gluttony)
                self.set_mon(mon, "SPECIES", species)
                self.set_mon(mon, "FORM", form)
                self.set_mon(mon, "ABILITY", ability)
                self.set_mon(mon, "FRIENDSHIP", i + 1)
            self.assertEqual(self.call("BoxAppMan_Init", APP, 0), 1)
            manager = self.call("ApplicationManager_Data", APP)
            self.assertTrue(manager)
            selection = self.selection[cycle]
            buffer = self.read(selection)
            self.assertTrue(buffer, "16 KiB PC data heap exhausted before the 30-Pokémon selection buffer")
            free = self.call("HeapExp_FndGetTotalFreeSize", BOX_HEAP)
            self.assertGreater(free, 0)
            preview = self.call("BoxApp_GetPCMonPreview", manager)
            for index, species_name, ability_name in (
                (0, "CRABOMINABLE", "Iron Fist"),
                (29, "SLOWKING", "Curious Medicine"),
            ):
                self.call("BoxApp_LoadBoxMonIntoPreview", manager, mons[index], manager)
                self.assertEqual(self.label(self.read(preview + 24)), species_name)
                self.assertEqual(self.label(self.read(preview + 36)), ability_name)
            expected = [bytes(self.cpu.mem_read(mon, size)) for mon in mons]
            self.assertEqual(len(set(expected)), BOX_CAPACITY)
            self.call("BoxApp_SetCursorBoxLocation", manager, 5, 4)
            self.cpu.mem_write(selection + 4, bytes((0, 0, 5, 4)))
            self.call("BoxAppMan_PickUpMultiSelectedMons", manager, manager)
            self.assertEqual(self.read(selection + 8, 1), BOX_CAPACITY)
            self.assertEqual(bytes(self.cpu.mem_read(selection + 12, 30)), bytes(range(30)))
            self.assertEqual(bytes(self.cpu.mem_read(buffer, size * BOX_CAPACITY)), b"".join(expected))
            for mon in mons:
                self.assertEqual(self.call("BoxPokemon_GetValue", mon, self.g.fields["MON_DATA_SPECIES"], 0), 0)
            self.call("BoxAppMan_PutDownSelectedMons", manager, manager)
            self.assertEqual(self.read(selection + 8, 1), 0)
            self.assertEqual([bytes(self.cpu.mem_read(mon, size)) for mon in mons], expected)
            self.assertEqual(self.call("BoxAppMan_Exit", APP, 0), 1)
            self.assertEqual(self.call("HeapExp_FndGetTotalFreeSize", APPLICATION_HEAP), free_before)
            self.assertFalse(self.files)


if __name__ == "__main__":
    unittest.main()
