"""Check the native field tables, regional den selector and common script entry."""
import struct
import unittest
from unicorn.arm_const import UC_ARM_REG_SP

import test_species_data as native


class Field(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        native.Cartridge.setUpClass()

    def setUp(self):
        self.game = native.Cartridge()
        self.game.setUp()

    def test_all_rentals_and_raid_rewards_keep_their_native_ids(self):
        tables = self.game.files('trainers/trdata.narc')
        for member, name, count, item_fields in (
            (1024, 'frontier/0850_spreads.bin', 3162, [2]),
            (1025, 'raids/0851_dens.bin', 999, range(4, 28, 2)),
        ):
            donor = bytearray((native.ROOT / 'backport' / name).read_bytes())
            self.assertEqual(len(donor), 28 * count)
            for record in range(0, len(donor), 28):
                for field in item_fields:
                    item, = struct.unpack_from('<H', donor, record + field)
                    if item >= 465:
                        mapped = 112 if item == 617 else item + 3
                        struct.pack_into('<H', donor, record + field, mapped)
            self.assertEqual(tables[member], donor)

    def test_regional_den_selector_uses_packed_tiers(self):
        cpu = self.game.cpu
        tables = self.game.files('trainers/trdata.narc')
        def read_member(target, archive, member, offset):
            size, = struct.unpack('<I', cpu.mem_read(cpu.reg_read(UC_ARM_REG_SP), 4))
            self.assertEqual((member, size), (1025, 28))
            cpu.mem_write(target, bytes(tables[member][offset:offset + size]))
        self.game.hook('NARC_ReadFromMemberByIndexPair', read_member)
        for stars, first, count in ((1, 0, 45), (2, 45, 118), (3, 163, 218), (4, 381, 304), (5, 685, 305), (6, 990, 9)):
            for seed in (0, 4, 12, 28):
                species, = struct.unpack_from('<H', tables[1025], (first + seed % count) * 28)
                self.assertEqual(self.game.call('Cfru_SelectRaidDen', stars, seed, 0), species)
        self.assertEqual(self.game.call('Cfru_SelectRaidDen', 7, 0, 0), 0)

    def test_held_item_move_and_swap_use_the_existing_party(self):
        party = 0x02382000
        self.game.call('Party_Init', party)
        for species in (387, 25):
            mon = self.game.new_mon(species)
            self.assertTrue(self.game.call('Party_AddPokemon', party, mon))
        first, second = [self.game.call('Party_GetPokemonBySlotIndex', party, i) for i in range(2)]
        self.game.set_mon(first, 'MON_DATA_HELD_ITEM', 17)
        self.assertEqual(self.game.call('Cfru_SwapPartyItems', party, 0, 1), 3)
        self.assertEqual(self.game.mon_field(second, 'MON_DATA_HELD_ITEM'), 17)
        self.game.set_mon(first, 'MON_DATA_HELD_ITEM', 18)
        self.assertEqual(self.game.call('Cfru_SwapPartyItems', party, 0, 1), 4)
        self.assertEqual(self.game.mon_field(first, 'MON_DATA_HELD_ITEM'), 17)
        self.assertEqual(self.game.mon_field(second, 'MON_DATA_HELD_ITEM'), 18)
        self.assertEqual(self.game.mon_field(first, 'MON_DATA_SPECIES'), 387)

    def test_layered_land_and_poketools_script_entry(self):
        map_data = self.game.files('field/mapmodels/data/land_data.narc')
        self.assertEqual(map_data[306], (native.ROOT / 'res/field/mapmodels/data/map_data_306.bin').read_bytes())
        script_ids = (native.ROOT / 'res/field/scripts.order').read_text().splitlines()
        script = self.game.files('field/maps/scr_seq.narc')[script_ids.index('scripts_common')]
        entry = 58 * 4
        target = entry + 4 + struct.unpack_from('<I', script, entry)[0]
        self.assertGreater(target, entry)
        self.assertLess(target, len(script))
        self.assertIn(struct.pack('<H', 840), script[target:])


if __name__ == '__main__':
    unittest.main()
