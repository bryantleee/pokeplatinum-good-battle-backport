"""Check the Route 201 starter battle and custom introduction names in packed Platinum.

Usage: python tools/cfru/test_rival_intro.py build-extra-enhanced build
Requires ndspy, unicorn, and arm-none-eabi-nm. The second path is retail Platinum.
"""

import argparse
import re
import struct
import sys
import unittest
from pathlib import Path

profiles = argparse.Namespace(expanded="build-extra-enhanced", retail="build")
if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("expanded", nargs="?", default=profiles.expanded)
    parser.add_argument("retail", nargs="?", default=profiles.retail)
    profiles = parser.parse_args()
    sys.argv = sys.argv[:1]

import test_species_data as native


def load_cartridge(folder):
    class Game(native.Cartridge):
        pass

    native.BUILD = native.ROOT / folder
    Game.setUpClass()
    return Game


def symbols(file):
    return [line.partition(" #")[0] for line in (native.ROOT / "generated" / file).read_text().splitlines()]


# FieldBattleDTO offsets from the common Diamond/Pearl/Platinum battle interface.
BATTLE = 0x02370000
OPPONENT = 0x5C  # trainer[BATTLER_ENEMY_1]
OPPONENT_ID = 0x1C
OPPONENT_NAME = OPPONENT + 20
STATUS = 0x18C
FIRST_BATTLE = 1
TRAINER, LINK = 1, 4
END = 0xFFFF


class RivalTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.expanded = load_cartridge(profiles.expanded)
        cls.retail = load_cartridge(profiles.retail)
        cls.ids = symbols("trainers.txt")
        cls.chars = {
            line[5:]: int(line[:4], 16)
            for line in (native.ROOT / "tools/msgenc/charmap.txt").read_text().splitlines()
            if re.match(r"^[\dA-F]{4}=", line)
        }

    def name(self, text):
        return struct.pack("<" + "H" * (len(text) + 1), *[self.chars[c] for c in text], END)

    def native_game(self, package):
        g = package()
        g.setUp()
        overlay = g.rom.loadArm9Overlays([5])[5]
        g.cpu.mem_write(overlay.ramAddress, bytes(overlay.data))
        self.class_data = g.files("trainers/trdata.narc")
        self.bank = g.files("text/pl_msg.narc")[symbols("text_banks.txt").index("TEXT_BANK_NPC_TRAINER_NAMES")]
        g.hook("NARC_ReadWholeMemberByIndexPair", lambda out, _, idx, *__: g.cpu.mem_write(out, bytes(self.class_data[idx])))
        g.hook("SaveData_MiscSaveBlockConst", lambda *_: 0x02374000)
        g.hook("MessageLoader_Init", lambda *_: 0x02377000)
        g.hook("MessageLoader_Free", lambda *_: None)
        g.hook("TrainerData_BuildParty", lambda *_: None)
        g.hook("Party_GetCurrentCount", lambda *_: 0)
        g.hook("Party_FindFirstEligibleBattler", lambda *_: 0x02379000)
        g.hook("Pokemon_GetValue", lambda *_: 5)  # Both starters have the same level.
        cursor = 0x02349000
        def allocate(_, size, *__):
            nonlocal cursor
            address = cursor
            cursor += (size + 3) & ~3
            return address
        g.hook("Heap_Alloc", allocate)
        g.hook("Heap_Free", lambda *_: None)
        return g

    def trainer_archive_name(self, g, trainer_id):
        bank = 0x02320000
        out = 0x02371000
        g.cpu.mem_write(bank, bytes(self.bank))
        g.call("MessageBank_Get", bank, trainer_id, out)
        size = g.call("CharCode_Length", out)
        return bytes(g.cpu.mem_read(out, 2 * (size + 1)))

    def configure(self, g, trainer_id, name, first=True):
        g.cpu.mem_write(BATTLE, bytes(0x400))
        g.cpu.mem_write(BATTLE, struct.pack("<I", TRAINER))
        g.cpu.mem_write(BATTLE + OPPONENT_ID, struct.pack("<I", trainer_id))
        g.cpu.mem_write(BATTLE + STATUS, struct.pack("<I", FIRST_BATTLE if first else 0))
        g.cpu.mem_write(g.call("MiscSaveBlock_RivalName", 0x02374000), self.name(name))
        g.call("Trainer_Encounter", BATTLE, 0x02378000, 11)
        return bytes(g.cpu.mem_read(BATTLE + OPPONENT_NAME, len(self.name(name))))

    def test_each_starter_uses_retail_intro_and_saved_name(self):
        for package in (self.retail, self.expanded):
            game = self.native_game(package)
            parties = game.files("trainers/trpoke.narc")
            for chosen, species in (("TURTWIG", 390), ("CHIMCHAR", 393), ("PIPLUP", 387)):
                trainer_id = self.ids.index("TRAINER_RIVAL_ROUTE_201_" + chosen)
                self.assertEqual(struct.unpack_from("<H", parties[trainer_id], 4)[0], species)
                self.assertEqual(self.trainer_archive_name(game, trainer_id), self.name("Cedric"))
                for saved_name in ("Barry", "Nolan", "Cedric", "Custom7"):
                    with self.subTest(game=package, chosen=chosen, name=saved_name):
                        self.assertEqual(self.configure(game, trainer_id, saved_name), self.name(saved_name))
                        # Native equal-level, grass/plain trainer cut-in, from CutInEffects_ForBattle.
                        self.assertEqual(game.call("EncEffects_CutInEffect", BATTLE), 6)

    def test_subsequent_and_explicit_portraits_use_participant_name(self):
        game = self.native_game(self.expanded)
        active = game.call("CfruMugshot_Active")
        def request(style, graphics):
            script, code = 0x0237E000, 0x0237D000
            game.cpu.mem_write(script + 0x80, struct.pack("<I", 0x0237F000))
            game.cpu.mem_write(0x0237F00C, struct.pack("<I", 0x02379000))
            game.cpu.mem_write(script + 8, struct.pack("<I", code))
            game.cpu.mem_write(code, struct.pack("<3H", style, 1, graphics))
            game.call("ScrCmd_CfruMugshot", script)
        for style in (1, 2):
            for saved_name in ("Barry", "Cedric", "Custom7"):
                for first in (True, False):
                    name = self.name(saved_name)
                    trainer_id = self.ids.index("TRAINER_RIVAL_ROUTE_" + ("201" if first else "203") + "_TURTWIG")
                    self.configure(game, trainer_id, saved_name, first=first)
                    request(style, 25)  # A different trainer portrait, still the same named opponent.
                    self.assertEqual(game.call("EncEffects_CutInEffect", BATTLE), 31)
                    self.assertEqual(struct.unpack("<3I", game.cpu.mem_read(active, 12)), (style, 1, 24))
                    rendered = game.call("EncounterEffect_GetGymLeaderName", trainer_id, 11)
                    self.assertEqual(bytes(game.cpu.mem_read(game.call("String_GetData", rendered), len(name))), name)

        # A later rival battle can still choose the automatic VS presentation.
        trainer_id = self.ids.index("TRAINER_RIVAL_ROUTE_203_TURTWIG")
        self.configure(game, trainer_id, "Barry", first=False)
        self.assertEqual(game.call("EncEffects_CutInEffect", BATTLE), 31)
        self.assertEqual(struct.unpack("<I", game.cpu.mem_read(active, 4))[0], 2)
        # Even a rival-looking custom portrait gets the real non-rival opponent's name.
        trainer_id = self.ids.index("TRAINER_YOUNGSTER_TRISTAN")
        archived = self.trainer_archive_name(game, trainer_id)
        self.assertEqual(struct.unpack_from("<H", archived)[0], 0xF100)  # Compressed trainer-bank name.
        game.cpu.mem_write(0x02371000, archived)
        npc = game.call("String_Init", 8, 11)
        game.call("String_CopyChars", npc, 0x02371000)
        game.hook("MessageLoader_GetNewString", lambda _, idx, *__: npc if idx == trainer_id else 0)
        game.hook("String_Free", lambda *_: None)
        self.configure(game, trainer_id, "Barry", first=False)
        request(2, 64)  # The rival trainer class as artwork.
        self.assertEqual(game.call("EncEffects_CutInEffect", BATTLE), 31)
        rendered = game.call("EncounterEffect_GetGymLeaderName", trainer_id, 11)
        self.assertEqual(bytes(game.cpu.mem_read(game.call("String_GetData", rendered), 16)), self.name("Tristan"))


if __name__ == "__main__":
    unittest.main()
