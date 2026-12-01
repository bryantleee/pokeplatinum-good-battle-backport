"""Run Route 201 rival generation and the on-hit dispatcher in a Platinum ROM.

Run with a build directory argument, e.g. build, build-cfru, build-cfru-unbound
or build-extra-enhanced. Requires ndspy, unicorn and arm-none-eabi-nm.
"""

from pathlib import Path
import re
import struct
import sys
import unittest

from ndspy.narc import NARC

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "backport/creator"))
import test_backend as native

DTO, SYS, CTX, SCRIPT = 0x02303000, 0x02304000, 0x02318000, 0x02316000
MON = CTX + 0x2D40
TURTWIG, CHIMCHAR, PIPLUP = 387, 390, 393
OVERGROW, BLAZE, TORRENT, CURSED_BODY = 65, 66, 67, 130
TACKLE, SCRATCH, POUND = 33, 10, 1
GENGAR = 94


def message(raw, index):
    # US Generation IV message members encrypt the offsets with the bank header
    # seed, then independently encrypt each character with the message index.
    count, seed = struct.unpack_from("<HH", raw)
    if not 0 <= index < count:
        raise IndexError(index)
    key = (seed * 765 * (index + 1)) & 0xFFFF
    key |= key << 16
    offset, length = struct.unpack_from("<II", raw, 4 + 8 * index)
    offset ^= key
    length ^= key
    words = [
        c ^ (((index + 1) * 596947 + j * 18749) & 0xFFFF)
        for j, (c,) in enumerate(struct.iter_unpack("<H", raw[offset : offset + 2 * length]))
    ]
    if words[0] == 0xF100:
        chars = []
        bits = n = 0
        for value in words[1:]:
            bits |= value << n
            n += 15
            while n >= 9:
                value = bits & 511
                bits >>= 9
                n -= 9
                if value == 511:
                    return "".join(chars)
                chars.append(GLYPH.get(value, "?"))
        raise ValueError("unterminated packed message")
    return "".join(GLYPH.get(c, "?") for c in words if c != 0xFFFF)


GLYPH = {
    int(k, 16): v
    for k, v in re.findall(r"^([A-F0-9]{4})=(.*)$", (ROOT / "tools/msgenc/charmap.txt").read_text(), re.M)
}


class OpeningBattle(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        class Cartridge(native.Creator):
            pass

        Cartridge.setUpClass()
        cls.cartridge = Cartridge
        cls.enhanced = "Cfru_GetMoveTable" in Cartridge.symbols
        cls.messages = NARC(Cartridge.rom.getFileByName("msgdata/pl_msg.narc")).files
        cls.rom = Cartridge.rom
        for narc, path in ((57, "trdata"), (58, "trpoke")):
            Cartridge.records[narc] = NARC(cls.rom.getFileByName("poketool/trainer/" + path + ".narc")).files
        cls.trainers = (ROOT / "generated/trainers.txt").read_text().splitlines()
        cls.overlay = cls.rom.loadArm9Overlays([16])[16]

    def setUp(self):
        self.g = self.cartridge()
        self.g.setUp()
        self.g.cpu.mem_write(self.overlay.ramAddress, bytes(self.overlay.data))
        # Populate independently loaded retail resources through the same NARC reads as the game.
        self.g.hook("SaveData_MiscSaveBlockConst", lambda *_: DTO + 0x800)
        self.g.hook("MiscSaveBlock_RivalName", lambda *_: DTO + 0x800)
        self.g.cpu.mem_write(DTO + 0x800, struct.pack("<H", 0xFFFF))
        self.g.hook("MessageLoader_Init", lambda *_: DTO + 0x810)
        self.g.hook("MessageLoader_Free", lambda *_: 0)
        if self.enhanced:
            self.g.hook("CfruField_ScaledLevel", lambda save, option, level, _: level)
            moves = b"".join(self.cartridge.records[9])
            self.g.cpu.mem_write(CTX + 0x3158, moves)
            self.put(CTX + 0x3E0, CTX + 0x3158)
        self.g.hook("BattleSystem_GetBattlerSide", lambda system, battler, *_: battler & 1)
        # Rendering-only measurements are unrelated to the native species, form and ability reads.
        for name in (
            "Pokedex_SetupGiratina",
            "Pokedex_HeightWeightData",
            "Pokedex_HeightWeightData_Load",
            "Pokedex_HeightWeightData_Weight",
            "Pokedex_HeightWeightData_Release",
            "Pokedex_HeightWeightData_Free",
        ):
            self.g.hook(name, lambda *_: 0)
        self.g.hook(
            "BattleSystem_GetPartyPokemon", lambda sys, battler, slot, _: native.PARTY + 8 + 236 * slot
        )
        self.put(SYS + 0x30, CTX)
        self.put(SYS + 0x44, 2)
        self.put(CTX + 0x6C, 1)
        self.roll = 0
        self.roll_calls = 0
        self.popups = []
        if self.enhanced:

            def popup(ctx, battler, ability, _):
                self.popups.append((battler, ability))

            self.g.hook("Cfru_QueueAbilityPopup", popup)

    def put(self, addr, value, size=4):
        self.g.cpu.mem_write(addr, value.to_bytes(size, "little"))

    def read(self, addr, size=4):
        return int.from_bytes(self.g.cpu.mem_read(addr, size), "little")

    def battle_rng(self):
        def roll(*_):
            self.roll_calls += 1
            return self.roll

        self.g.hook("BattleSystem_RandNext", roll)
        # The original regression used the field RNG unconditionally after a hit.
        if self.enhanced:
            self.g.hook("LCRNG_Next", roll)

    def trainer(self, choice):
        trainer_id = self.trainers.index("TRAINER_RIVAL_ROUTE_201_" + choice)
        self.put(DTO + 8, native.PARTY)
        self.put(DTO + 28, trainer_id)
        self.g.call("Trainer_Encounter", DTO, DTO + 0x700, 0)
        return trainer_id

    def arm_move(self, move, damage=True):
        self.put(CTX + 0x64, 0)
        self.put(CTX + 0x6C, 1)
        self.put(MON + 0x0C, move, 2)
        self.put(MON + 0x2C, 12, 1)
        self.put(MON + 0x4C, 10)
        self.put(MON + 0xA8, 0, 2)
        self.put(MON + 0x88, 0)
        self.put(CTX + 0x3044, move)
        self.put(CTX + 0x216C, 0)
        self.put(CTX + 0x2E0 + 0x1C, 21 if damage else 0)
        self.put(SCRIPT, 0xFACE)
        self.popups.clear()
        self.roll_calls = 0

    def trigger(self):
        return self.g.call("BattleSystem_TriggerAbilityOnHit", SYS, CTX, SCRIPT)

    def test_three_route_201_trainers(self):
        # The trainer entry suffix identifies the player's choice, not the rival's.
        for choice, opponent, ability, player_move, hidden in (
            ("TURTWIG", CHIMCHAR, BLAZE, TACKLE, 89),
            ("CHIMCHAR", PIPLUP, TORRENT, SCRATCH, 128),
            ("PIPLUP", TURTWIG, OVERGROW, POUND, 75),
        ):
            with self.subTest(choice=choice):
                self.setUp()
                trainer = self.trainer(choice)
                entry = self.cartridge.records[58][trainer]
                self.assertEqual(struct.unpack_from("<HHH", entry), (0, 5, opponent))
                self.assertEqual(self.cartridge.records[57][trainer][3], 1)
                self.assertEqual(self.g.call("Party_GetCurrentCount", native.PARTY), 1)
                self.assertEqual(self.g.get(0, "SPECIES"), opponent)
                self.assertEqual(self.g.get(0, "LEVEL"), 5)
                self.assertEqual(self.g.get(0, "FORM"), 0)
                self.assertEqual(self.g.get(0, "ABILITY"), ability)
                self.assertEqual(
                    message(self.messages[610], ability),
                    {OVERGROW: "Overgrow", BLAZE: "Blaze", TORRENT: "Torrent"}[ability],
                )
                self.assertEqual(self.cartridge.records[2][opponent][22:24], bytes([ability, 0]))
                if self.enhanced:
                    self.assertFalse(self.read(native.PARTY + 8 + 4, 2) & 8)
                    self.assertEqual(self.g.call("Cfru_HiddenAbility", opponent, 0), hidden)
                    self.assertEqual(self.g.call("Cfru_AbilityMessage", opponent, ability, 0), ability)
                self.g.call("BattleSystem_InitBattleMon", SYS, CTX, 1, 0)
                self.assertEqual(self.read(MON + 0xC0, 2), opponent)
                self.assertEqual(self.read(MON + 0xC0 + 0x27, 1), ability)
                self.assertEqual(self.g.call("Battler_Ability", CTX, 1), ability)
                self.arm_move(player_move)
                self.battle_rng()
                self.assertEqual(self.trigger(), 0)
                self.assertEqual(self.read(SCRIPT), 0xFACE)
                self.assertEqual(self.read(MON + 0xA8, 2), 0)
                self.assertEqual(self.popups, [])
                self.assertEqual(self.roll_calls, 0)

    def test_cursed_body_triggers_only_for_actual_effective_holder(self):
        if not self.enhanced:
            self.skipTest("Cursed Body was introduced after retail Platinum")
        self.battle_rng()
        script = NARC(self.rom.getFileByName("battle/skill/sub_seq.narc")).files[297]
        print_message, text_id, tag = struct.unpack_from("<3I", script)
        self.assertEqual((print_message, tag), (18, 0))
        self.assertEqual(message(self.messages[368], text_id), "Cursed Body took effect!")
        self.assertEqual(message(self.messages[610], CURSED_BODY), "Cursed Body")
        self.put(MON + 0xC0, GENGAR, 2)
        self.put(MON + 0xC0 + 0x4C, 20)
        self.put(MON + 0xC0 + 0x27, CURSED_BODY, 1)
        for roll, wanted in ((0, True), (1, False), (2, False)):
            self.arm_move(55)  # Water Gun makes no contact.
            self.roll = roll
            self.assertEqual(bool(self.trigger()), wanted)
            self.assertEqual(self.roll_calls, 1)
            self.assertEqual(self.read(MON + 0xA8, 2), 55 if wanted else 0)
            self.assertEqual(self.read(SCRIPT), 297 if wanted else 0xFACE)
            self.assertEqual(self.popups, [(1, CURSED_BODY)] if wanted else [])
            if wanted:
                self.assertEqual(self.read(MON + 0x88) & 7, 4)
                self.assertEqual(self.read(CTX + 0x391, 1), CURSED_BODY)
        self.roll = 0
        for cause in ("miss", "no damage", "Gastro Acid", "Aroma Veil", "ally Aroma Veil", "Future Sight"):
            with self.subTest(cause=cause):
                self.arm_move(248 if cause == "Future Sight" else TACKLE, cause != "no damage")
                self.put(CTX + 0x216C, 1 if cause == "miss" else 0)
                self.put(MON + 0xC0 + 0x80, 1 << 21 if cause == "Gastro Acid" else 0)
                self.put(MON + 0x27, 165 if cause == "Aroma Veil" else 0, 1)
                self.put(MON + 2 * 0xC0 + 0x27, 165 if cause == "ally Aroma Veil" else 0, 1)
                self.put(MON + 2 * 0xC0 + 0x4C, 11)
                self.put(SYS + 0x44, 4 if cause == "ally Aroma Veil" else 2)
                self.assertEqual(self.trigger(), 0)
                self.assertEqual((self.read(MON + 0xA8, 2), self.popups), (0, []))


if __name__ == "__main__":
    unittest.main()
