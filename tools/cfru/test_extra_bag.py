"""Compare native Bag list contents, allocations and cleanup across the two profiles.

Run from the repository root with python tools/cfru/test_extra_bag.py.
"""
import struct
import unittest

from ndspy.narc import NARC

import test_species_data as native


class BagGame:
    def open_pocket(self, pocket, items, mode=0):
        self.setUp()
        overlay_id = self.symbols["SDK_OVERLAY.bag.ID"]
        overlay = self.rom.loadArm9Overlays([overlay_id])[overlay_id]
        self.cpu.mem_write(overlay.ramAddress, bytes(overlay.data))

        controller, context, slots = 0x02300000, 0x02301000, 0x02302000
        self.cpu.mem_write(controller + 0xC4, struct.pack("<I", context))  # BagController.bagCtx
        self.cpu.mem_write(context + 4, struct.pack("<IHHB", slots, 1, 0, pocket))
        self.cpu.mem_write(context + 0x65, bytes([mode]))
        self.cpu.mem_write(slots, b"".join(struct.pack("<HH", *item) for item in items))

        messages = NARC(self.rom.getFileByName("msgdata/pl_msg.narc")).files
        for i, (offset, name) in enumerate(((0x114, "BAG"), (0x11C, "ITEM_NAMES"), (0x120, "MOVE_NAMES"))):
            loader = 0x02303000 + 12 * i
            bank = 0x02310000 + 0x20000 * i
            self.cpu.mem_write(bank, bytes(messages[self.msg.index("TEXT_BANK_" + name)]))
            self.cpu.mem_write(loader, struct.pack("<HHHHI", 0, 1, 0, 0, bank))
            self.cpu.mem_write(controller + offset, struct.pack("<I", loader))

        cursor = 0x02380000
        live = set()

        def allocate(heap, size, *_):
            nonlocal cursor
            address = cursor
            cursor += (size + 3) & ~3
            live.add(address)
            return address

        self.hook("Heap_Alloc", allocate)
        self.hook("Heap_AllocAtEnd", allocate)
        self.hook("Heap_Free", lambda address, *_: live.remove(address))
        if "InitItemNameBuffers" in self.symbols:
            self.call("InitItemNameBuffers", controller)
        scratch_allocations = len(live)

        self.call("LoadCurrentPocketItemNames", controller)
        entries, = struct.unpack("<I", self.cpu.mem_read(controller + 0x160, 4))
        count = self.cpu.mem_read(context + 13, 1)[0]
        rows = []
        for i in range(count):
            string, action = struct.unpack("<Ii", self.cpu.mem_read(entries + 8 * i, 8))
            self.assertIn(string, live)
            length, = struct.unpack("<H", self.cpu.mem_read(string + 2, 2))
            rows.append((bytes(self.cpu.mem_read(string + 8, 2 * length)), action))
        self.call("StringList_Free", entries)
        if scratch_allocations:
            self.call("FreeItemNameBuffers", controller)
        self.assertFalse(live)
        return rows, scratch_allocations


class BagRegression(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        class Standard(BagGame, native.Cartridge):
            pass

        class Extra(BagGame, native.Cartridge):
            pass

        for game, build in ((Standard, "build-cfru"), (Extra, "build-extra-enhanced")):
            native.BUILD = native.ROOT / build
            game.setUpClass()
            cls.addClassCleanup(game.catalog.close)
        cls.standard, cls.extra = Standard(), Extra()

    def test_native_rows_and_scratch_allocations(self):
        cases = [
            (0, [], 0),  # Empty pocket
            (0, [(item, 1) for item in range(1, 166)], 0),  # Last usable slot
            (3, [(328, 1), (329, 2)], 0),  # TMs display move names
            (4, [(149, 1), (150, 2)], 0),  # Berry-specific Close row
            (4, [(149, 1)], 5),  # Multiplayer poffins omit Close
            (1, [(17, 1), (18, 0), (19, 2)], 0),  # Stop at an empty slot
        ]
        for pocket, items, mode in cases:
            with self.subTest(pocket=pocket, slots=len(items), mode=mode):
                before, old_buffers = self.standard.open_pocket(pocket, items, mode)
                after, new_buffers = self.extra.open_pocket(pocket, items, mode)
                self.assertEqual(after, before)
                self.assertEqual((old_buffers, new_buffers), (165, 0))


if __name__ == "__main__":
    unittest.main()
