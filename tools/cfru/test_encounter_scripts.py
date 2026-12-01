"""Exercise Platinum's encounter field commands against the built ARM9."""
import struct
import unittest

import test_species_data as native


class EncounterScripts(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        native.Cartridge.setUpClass()

    def setUp(self):
        self.game = native.Cartridge()
        self.game.setUp()
        self.cpu = self.game.cpu
        self.call = self.game.call
        self.script, self.args, self.field, self.variables = (0x02382000, 0x02382400, 0x02382800, 0x02382C00)
        self.dto, self.party = 0x02383000, 0x02384000
        self.put32(self.script + 0x80, self.field)
        self.put32(self.field + 12, 0x02385000)
        self.game.hook("FieldSystem_GetVarPointer", lambda field, var, *_: self.variables + (var - 0x8000) * 2 if 0x8000 <= var <= 0x800D else 0)

    def put32(self, address, value):
        self.cpu.mem_write(address, struct.pack("<I", value))

    def half(self, address):
        return struct.unpack("<H", self.cpu.mem_read(address, 2))[0]

    def run_command(self, command, words):
        self.cpu.mem_write(self.args, struct.pack(f"<{len(words)}H", *words))
        self.put32(self.script + 8, self.args)
        self.assertEqual(self.call(command, self.script), 0)
        self.assertEqual(struct.unpack("<I", self.cpu.mem_read(self.script + 8, 4))[0], self.args + len(words) * 2)

    def test_native_commands_and_battle_music(self):
        table = self.game.symbols["gFieldScriptCommands"]
        for code, name in enumerate(("BattleMusic", "WildPreset", "MarshCounter"), 843):
            pointer = struct.unpack("<I", self.cpu.mem_read(table + code * 4, 4))[0]
            self.assertEqual(pointer & ~1, self.game.symbols["ScrCmd_Cfru" + name] & ~1)
        self.put32(self.dto + 8, self.party)
        self.call("Party_Init", self.party)
        self.call("Party_AddPokemon", self.party, self.game.new_mon(906))  # Calyrex
        self.assertEqual(self.call("Cfru_BattleMusic", 1116, self.dto), 1121)
        self.assertEqual(self.call("Cfru_BattleMusic", 1118, self.dto), 1118)
        self.put32(self.dto, 3)
        self.put32(self.dto + 0x24, 1)
        self.cpu.mem_write(self.dto + 0xC5, bytes([72]))  # Mars as the second opponent
        self.assertEqual(self.call("Cfru_BattleMusic", 1119, self.dto), 1134)
        self.put32(self.dto + 0x1C, 1)
        self.cpu.mem_write(self.dto + 0x5D, bytes([86]))  # Cyrus leads
        self.assertEqual(self.call("Cfru_BattleMusic", 1119, self.dto), 1120)
        self.put32(self.variables, 1124)
        self.run_command("ScrCmd_CfruBattleMusic", (0x8000,))
        self.put32(self.dto, 5)
        self.assertEqual(self.call("Cfru_BattleMusic", 1119, self.dto), 1119)
        self.put32(self.dto, 1)
        self.assertEqual(self.call("Cfru_BattleMusic", 1119, self.dto), 1124)
        self.assertEqual(self.call("Cfru_BattleMusic", 1119, self.dto), 1120)
        self.run_command("ScrCmd_CfruBattleMusic", (1124,))
        self.run_command("ScrCmd_CfruBattleMusic", (0,))
        self.assertEqual(self.call("Cfru_BattleMusic", 1119, self.dto), 1120)

    def test_wild_presets_shared_and_separate_enemy_parties(self):
        moves = self.game.files("moves/move_data.narc")
        self.game.hook("NARC_ReadWholeMemberByIndexPair", lambda dest, _, member, __: self.cpu.mem_write(dest, bytes(moves[member])))
        for split in (False, True):
            self.call("Party_Init", self.party)
            self.put32(self.dto + 8, self.party)
            self.put32(self.dto + 16, self.party + 0x800 if split else 0)
            second_party = self.party + 0x800 if split else self.party
            if split:
                self.call("Party_Init", second_party)
            mon = self.game.new_mon(25)  # Pikachu
            self.game.set_mon(mon, "MON_DATA_MOVE1", 85)
            self.game.set_mon(mon, "MON_DATA_HELD_ITEM", 216)
            self.call("Party_AddPokemon", self.party, mon)
            self.call("Party_AddPokemon", second_party, mon)
            first = self.call("Party_GetPokemonBySlotIndex", self.party, 0)
            second = self.call("Party_GetPokemonBySlotIndex", second_party, 0 if split else 1)
            keep = 0xFFFF
            self.run_command("ScrCmd_CfruWildPreset", (0, keep, 2, keep, 769, 0, keep))
            self.run_command("ScrCmd_CfruWildPreset", (1, 638, 1, 141, keep, keep, keep))
            for excluded in (1, 4, 0x200, 0x400):
                self.put32(self.dto, excluded)
                self.call("Cfru_ApplyWildPresets", self.dto)
                self.assertEqual(self.game.mon_field(first, "MON_DATA_MOVE2"), 0)
            self.put32(self.dto, 2)
            self.call("Cfru_ApplyWildPresets", self.dto)
            self.assertEqual(self.game.mon_field(first, "MON_DATA_HELD_ITEM"), 216)
            self.assertEqual(self.game.mon_field(first, "MON_DATA_MOVE1"), 85)
            self.assertEqual(self.game.mon_field(first, "MON_DATA_MOVE2"), 769)
            self.assertEqual(self.game.mon_field(first, "MON_DATA_MOVE2_PP"), 15)
            self.assertTrue(self.half(first + 4) & 32)
            self.assertEqual(self.game.mon_field(second, "MON_DATA_HELD_ITEM"), 638)
            self.assertEqual(self.game.mon_field(second, "MON_DATA_MOVE1"), 141)
            self.assertTrue(self.half(second + 4) & 8)
            self.assertEqual(self.game.mon_field(second, "MON_DATA_ABILITY"), self.call("Cfru_HiddenAbility", 25, 0))
            self.game.set_mon(first, "MON_DATA_MOVE2", 57)
            self.call("Cfru_ApplyWildPresets", self.dto)
            self.assertEqual(self.game.mon_field(first, "MON_DATA_MOVE2"), 57)
            self.run_command("ScrCmd_CfruWildPreset", (0, 0, 0, 0, 0, 0, 0))
            self.run_command("ScrCmd_CfruWildPreset", (keep, keep, 0, keep, keep, keep, keep))
            self.call("Cfru_ApplyWildPresets", self.dto)
            self.assertEqual(self.game.mon_field(first, "MON_DATA_MOVE2"), 57)

    def test_live_marsh_counters_and_bounds(self):
        active = [True]
        world = 0x02385200
        self.game.hook("SaveData_GetVarsFlags", lambda *_: world + 0x100)
        self.game.hook("SystemFlag_CheckSafariGameActive", lambda *_: int(active[0]))
        self.game.hook("SaveData_GetFieldOverworldState", lambda *_: world)
        steps = self.call("FieldOverworldState_GetSafariStepCount", world)
        balls = self.call("FieldOverworldState_GetSafariBallCount", world)
        self.cpu.mem_write(steps, struct.pack("<H", 10))
        self.cpu.mem_write(balls, struct.pack("<H", 30))
        result = self.variables + 2
        for counter, operations in ((0, [(0, 0, 30), (2, 65535, 65535), (3, 65534, 1), (3, 5, 0), (1, 800, 800)]),
                                    (1, [(0, 0, 590), (3, 300, 290), (2, 500, 600), (1, 0, 0)])):
            for operation, amount, expected in operations:
                self.run_command("ScrCmd_CfruMarshCounter", (counter, operation, amount, 0x8001))
                self.assertEqual(self.half(result), expected)
                self.assertEqual(self.half(steps if counter else balls), 600 - expected if counter else expected)
        active[0] = False
        self.run_command("ScrCmd_CfruMarshCounter", (0, 1, 100, 0x8001))
        self.assertEqual(self.half(result), 0)
        self.assertEqual(self.half(balls), 800)


    def test_platinum_league_ev_spreads(self):
        import json
        import re

        root = native.ROOT
        roster = (root / "backport/trainer_evs.inc").read_text()
        species_ids = (root / "generated/species.txt").read_text().splitlines()
        trainer_ids = (root / "generated/trainers.txt").read_text().splitlines()
        rentals = self.game.files("trainers/trdata.narc")[1024]
        count = 0
        replacements = 0
        self.game.mount_species()
        self.put32(self.dto + 8, self.party)
        for trainer in (261, 262, 263, 264, 267):
            name = trainer_ids[trainer][8:].lower()
            mons = json.loads((root / f"res/trainers/data/{name}.json").read_text())["party"]
            self.call("Party_Init", self.party)
            self.put32(self.dto + 0x1C, trainer)
            expected = []
            for mon in mons:
                species = species_ids.index(mon["species"])
                self.call("Party_AddPokemon", self.party, self.game.new_mon(species))
                pattern = r"\{ " + str(trainer) + ", " + mon["species"] + r", \{ ([0-9, ]+) \} \},(?: /\* rental (\d+) \*/)?"
                record = re.search(pattern, roster)
                self.assertIsNotNone(record, (name, species))
                evs = tuple(int(n) for n in record[1].split(","))
                if record[2]:
                    raw = rentals[int(record[2]) * 28:][:28]
                    self.assertEqual(struct.unpack_from("<H", raw)[0], species)
                    self.assertEqual(tuple(raw[18:24]), evs)
                    replacements += 1
                expected.append(evs)
                count += 1
            self.call("CustomizeTrainerParty", self.dto, 1)
            for slot, evs in enumerate(expected):
                member = self.call("Party_GetPokemonBySlotIndex", self.party, slot)
                actual = [self.game.mon_field(member, "MON_DATA_" + stat + "_EV") for stat in ("HP", "ATK", "DEF", "SPEED", "SPATK", "SPDEF")]
                self.assertEqual(tuple(actual), evs, (name, slot))
        self.assertEqual((count, replacements), (26, 10))

    def test_coins_field_variable_saturates(self):
        coins = [0]
        self.game.hook("SaveData_GetCoins", lambda *_: self.variables + 0x20)
        self.game.hook("Coins_GetValue", lambda *_: coins[0])
        for coins[0] in (0, 40, 65535, 65536, 999999999):
            self.run_command("ScrCmd_GetCoinsAmount", (0x8001,))
            self.assertEqual(self.half(self.variables + 2), min(coins[0], 65535))

    def test_scripted_gift_synchronize(self):
        from unicorn.arm_const import UC_ARM_REG_SP

        self.game.mount_species()
        self.game.hook("SaveData_GetTrainerInfo", lambda *_: self.variables)
        self.game.hook("SaveData_GetParty", lambda *_: self.party)
        self.game.hook("Pokemon_SetCatchData", lambda *_: None)
        self.game.hook("SaveData_UpdateCatchRecords", lambda *_: None)
        # Capture the arguments passed to the regular constructor. The native
        # Synchronize path has already rolled its personality by this point.
        created = []
        def initialize(mon, species, level, ivs):
            sp = self.cpu.reg_read(UC_ARM_REG_SP)
            created.append((species, level, *struct.unpack("<II", self.cpu.mem_read(sp, 8))))
        self.game.hook("Pokemon_InitWith", initialize)
        for has_lead, ability, egg in ((False, 0, 0), (True, 28, 0), (True, 28, 1), (True, 9, 0)):
            self.call("Party_Init", self.party)
            if has_lead:
                lead = self.game.new_mon(63)
                self.call("sub_020780C4", lead, 18)
                self.game.set_mon(lead, "MON_DATA_ABILITY", ability)
                self.game.set_mon(lead, "MON_DATA_IS_EGG", egg)
                self.call("Party_AddPokemon", self.party, lead)
            self.assertTrue(self.call("Pokemon_GiveMonFromScript", 11, self.field, 138, 20, 0, 1, 0))
            species, level, fixed, personality = created[-1]
            self.assertEqual((species, level), (138, 20))
            self.assertEqual(fixed, has_lead and ability == 28 and not egg)
            if fixed:
                self.assertEqual(personality % 25, 18)

    def test_shiny_charm_preserves_generated_wild_traits(self):
        overlay = self.game.rom.loadArm9Overlays([6])[6]
        self.cpu.mem_write(overlay.ramAddress, bytes(overlay.data))
        self.game.mount_species()
        mon = self.game.new_mon(25)
        self.call("sub_020780C4", mon, 25)
        self.game.set_mon(mon, "MON_DATA_ABILITY", 9)
        self.game.set_mon(mon, "MON_DATA_MOVE1", 85)
        self.game.set_mon(mon, "MON_DATA_HP_IV", 20)
        bag = [False]
        self.game.hook("Bag_CanRemoveItem", lambda _, item, *a: int(item == 563 and bag[0]))
        rolls = iter([0x1234, 0, 0, 0])
        self.game.hook("LCRNG_Next", lambda *_: next(rolls))
        choices = iter([0x180018, 0x190019])
        self.game.hook("Pokemon_FindShinyPersonality", lambda *_: next(choices))
        self.call("RerollWildShinyCharm", mon, self.variables)
        self.assertFalse(self.call("Pokemon_IsShiny", mon))
        bag[0] = True
        self.call("RerollWildShinyCharm", mon, self.variables)
        self.assertTrue(self.call("Pokemon_IsShiny", mon))
        self.assertEqual(self.game.mon_field(mon, "MON_DATA_PERSONALITY"), 0x190019)
        for field, expected in (("MON_DATA_SPECIES", 25), ("MON_DATA_ABILITY", 9), ("MON_DATA_MOVE1", 85), ("MON_DATA_HP_IV", 20)):
            self.assertEqual(self.game.mon_field(mon, field), expected)
        self.assertEqual(self.call("Pokemon_GetGenderOf", 25, 0x190019), self.call("Pokemon_GetGenderOf", 25, 25))
        self.call("RerollWildShinyCharm", mon, self.variables)

    def test_native_party_menu_consumes_and_applies_eligible_items(self):
        self.game.mount_species()
        app, menu, item_data = 0x02386000, 0x02388000, 0x02388500
        self.put32(app + 0x5A4, menu)
        self.put32(menu, self.party)
        packed = self.game.files("items/pl_item_data.narc")
        item_indexes = {item: self.call("Item_FileID", item, 0) for item in (630, 631, 662, 682, 683, 684, 685)}
        def load(item, *_):
            self.cpu.mem_write(item_data, bytes(packed[item_indexes[item]]))
            return item_data
        self.game.hook("Item_Load", load)
        removals, messages = [], []
        self.game.hook("Bag_TryRemoveItem", lambda _, item, *a: removals.append(item) or 1)
        self.game.hook("MessageLoader_GetNewString", lambda _, row, *a: messages.append(row) or self.variables)
        for proc in ("PartyMenu_LoadMember", "PartyMenu_DrawMemberPanelData", "PartyMenu_LoadMemberWindowTiles",
                     "PartyMenu_DrawMemberStatusCondition", "PartyMenu_PrintLongMessage", "Sound_PlayEffect",
                     "GetCurrentMapLabel", "StringTemplate_SetNickname", "StringTemplate_Format", "String_Free"):
            self.game.hook(proc, lambda *_: None)
        def give_party(species, ability):
            self.call("Party_Init", self.party)
            mon = self.game.new_mon(species)
            self.game.set_mon(mon, "MON_DATA_ABILITY", ability)
            self.call("Party_AddPokemon", self.party, mon)
            return self.call("Party_GetPokemonBySlotIndex", self.party, 0)
        def use(item, expected_message):
            self.cpu.mem_write(menu + 0x24, struct.pack("<H", item))
            self.call("ApplyItemEffectOnPokemon", app)
            self.assertEqual(removals[-1], item)
            self.assertEqual(struct.unpack("<I", self.cpu.mem_read(app + 0xB18, 4))[0] & ~1, self.game.symbols["PartyMenuCB_UseItem_Basic"] & ~1)
            self.call("PartyMenuCB_UseItem_Basic", app)
            self.assertEqual(messages[-1], expected_message)
        mon = give_party(19, 50)  # Rattata with Run Away
        use(630, 212)
        self.assertEqual(self.game.mon_field(mon, "MON_DATA_ABILITY"), 62)
        use(631, 212)
        self.assertTrue(self.half(mon + 4) & 8)
        mon = give_party(25, 9)
        use(662, 213)
        self.assertTrue(self.half(mon + 4) & 32)
        use(662, 214)
        self.assertFalse(self.half(mon + 4) & 32)
        mon = give_party(749, 217)  # Oricorio
        for item in (683, 684, 685, 682):
            use(item, 215)
            self.assertEqual(self.game.mon_field(mon, "MON_DATA_FORM"), item - 682)
        before = removals[:]
        self.call("ApplyItemEffectOnPokemon", app)  # Baile is already active
        self.assertEqual(removals, before)


if __name__ == "__main__":
    unittest.main()
