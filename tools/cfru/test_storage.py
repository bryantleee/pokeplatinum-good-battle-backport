"""Exercise Platinum's compiled save readers and writers with an in-memory cartridge."""
import binascii
import struct
import unittest

import test_species_data as native


class SaveExtension(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        native.Cartridge.setUpClass()

    def setUp(self):
        self.game = native.Cartridge()
        self.game.setUp()
        self.cpu = self.game.cpu
        self.call = self.game.call
        self.save = 0x02350000
        self.body = self.save + 20
        self.footer = 0x02378000
        self.flash = bytearray([0xff]) * 0x80000
        counters = self.body + 32 * 0x1000
        self.cpu.mem_write(counters, struct.pack('<III', 13, 5, 7))
        self.call('SavePageInfo_Init', counters + 16)
        self.pc = self.call('SaveData_GetPCBoxes', self.save)
        self.bag = self.call('SaveData_GetBag', self.save)
        self.game.hook('SaveData_SetFullSaveRequired', lambda *_: 0)
        self.game.hook('CalcCRC16Checksum', lambda address, size, *_: binascii.crc_hqx(self.cpu.mem_read(address, size), 0xffff))
        self.game.hook('SaveData_CardLoad', self.card_read)
        self.game.hook('SaveData_CardSave', self.card_write)

    def card_read(self, offset, dest, length, _):
        self.cpu.mem_write(dest, bytes(self.flash[offset:offset + length]))
        return 1

    def card_write(self, offset, source, length, _):
        self.flash[offset:offset + length] = self.cpu.mem_read(source, length)
        return 1

    def read(self, component, slot, counter):
        self.cpu.mem_write(self.footer, struct.pack('<II', 13, counter))
        return self.call(component + '_Read', self.save, self.body, slot, self.footer, 1)

    def test_boxes_migrate_restore_and_reject_corruption(self):
        self.assertTrue(self.read('CfruStorage', 0, 7))
        self.call('PCBoxes_SetWallpaper', self.pc, 24, 9)
        self.call('Cfru_SetRadarTarget', 913)
        self.call('Cfru_RadarSearchLevel', 913, 1)
        self.assertTrue(self.call('CfruStorage_Write', self.save, 1))
        self.assertEqual(self.flash[0x70000:0x70004], b'PPBX')
        self.call('PCBoxes_SetWallpaper', self.pc, 24, 3)
        self.call('Cfru_SetRadarTarget', 502)
        self.assertTrue(self.read('CfruStorage', 1, 7))
        self.assertEqual(self.call('PCBoxes_GetWallpaper', self.pc, 24), 9)
        self.assertEqual(self.call('Cfru_RadarTarget'), 913)
        self.assertEqual(self.call('Cfru_RadarSearchLevel', 913, 0), 1)
        self.assertFalse(self.read('CfruStorage', 1, 6))
        self.flash[0x70100] ^= 1
        self.assertFalse(self.read('CfruStorage', 1, 7))

    def test_bag_preserves_original_and_overflow_slots(self):
        self.assertTrue(self.read('CfruBag', 0, 5))
        entries = [(3, 107, 708), (4, 66, 661), (2, 26, 700), (7, 49, 467), (6, 29, 55)]
        slots = []
        for pocket, index, item in entries:
            address = self.call('Bag_GetItemSlot', self.bag, pocket, index)
            self.assertNotEqual(address, 0)
            pair = struct.pack('<HH', item, 2)
            self.cpu.mem_write(address, pair)
            slots.append((address, pair))
        self.call('Bag_RegisterItem', self.bag, 467)
        self.assertTrue(self.call('CfruBag_Write', self.save, 0))
        for address, _ in slots:
            self.cpu.mem_write(address, b'\0' * 4)
        self.assertTrue(self.read('CfruBag', 0, 5))
        self.assertEqual(self.call('Bag_GetRegisteredItem', self.bag), 467)
        for address, pair in slots:
            self.assertEqual(self.cpu.mem_read(address, 4), pair)
        self.assertFalse(self.read('CfruBag', 1, 5))
        self.assertFalse(self.read('CfruBag', 0, 6))
        self.flash[0x38010] ^= 1
        self.assertFalse(self.read('CfruBag', 0, 5))


if __name__ == '__main__':
    unittest.main()
