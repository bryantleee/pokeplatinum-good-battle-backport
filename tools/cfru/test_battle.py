"""Exercise the native battle overlay from a built Platinum ROM."""

import os
import re
import struct
import subprocess
import unittest
from pathlib import Path

from ndspy import narc, rom
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm_const import (
    UC_ARM_REG_PC,
    UC_ARM_REG_LR,
    UC_ARM_REG_R0,
    UC_ARM_REG_R1,
    UC_ARM_REG_R2,
    UC_ARM_REG_R3,
    UC_ARM_REG_SP,
)


class BattleROM(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        build = Path(os.getenv("PLATINUM_BUILD", "build-cfru"))
        cls.game = rom.NintendoDSRom.fromFile(build / "pokeplatinum.us.nds")
        syms = subprocess.check_output(
            ["arm-none-eabi-nm", build / "main.nef"], text=True
        )
        cls.syms = {
            m[2]: int(m[1], 16)
            for m in re.finditer(r"^([\da-f]+) [A-Za-z] (\w+)$", syms, re.M)
        }
        cls.constants = {
            key: int(value)
            for key, value in re.findall(
                r"^#define (\w+) (\d+)$",
                Path("include/constants/cfru_data.h").read_text(),
                re.M,
            )
        }
        cls.uc = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        for base, size in ((0x01FF0000, 0x410000), (0x027E0000, 0x20000)):
            cls.uc.mem_map(base, size)
        for section in cls.game.loadArm9().sections:
            cls.uc.mem_write(section.ramAddress, bytes(section.data))
        battle = cls.game.loadArm9Overlays([16])[16]
        cls.uc.mem_write(battle.ramAddress, bytes(battle.data))
        cls.ctx, cls.sys, cls.stack = 0x02300000, 0x02316000, 0x023FE000
        cls.size = cls.word(cls.syms["gCfruBattleContextSize"])
        cls.moves = cls.archive("poketool/waza/pl_waza_tbl.narc")
        cls.subs = cls.archive("battle/skill/sub_seq.narc")
        cls.effects = cls.archive("battle/skill/be_seq.narc")

    @classmethod
    def archive(cls, name):
        return narc.NARC(cls.game.getFileByName(name)).files

    @classmethod
    def word(cls, addr):
        return int.from_bytes(cls.uc.mem_read(addr, 4), "little")

    def put(self, addr, value, length=4):
        self.uc.mem_write(
            addr, (value % (1 << (8 * length))).to_bytes(length, "little")
        )

    def setUp(self):
        self.uc.mem_write(self.ctx, bytes(self.size))
        self.uc.mem_write(self.sys, bytes(0x3000))
        self.uc.mem_write(self.ctx + 0x3158, b"".join(self.moves[:1256]))
        self.put(self.ctx + 0x3E0, self.ctx + 0x3158)
        self.put(self.ctx + 0x6C, 1)
        self.put(self.ctx + 0x2158, 10)
        self.put(self.ctx + 0x2120, 0x02320000)
        self.put(self.sys + 0x30, self.ctx)
        self.put(self.sys + 0x44, 2)
        self.uc.mem_write(
            0x02320000,
            b"".join(
                bytes(item).ljust(36, b"\0")
                for item in self.archive("itemtool/itemdata/pl_item_data.narc")
            ),
        )
        for index in (0, 1):
            mon = self.ctx + 0x2D40 + 0xC0 * index
            self.put(mon, 25 if not index else 143, 2)
            self.uc.mem_write(mon + 0x18, bytes([6] * 8))
            for i in range(5):
                self.put(mon + 2 + 2 * i, 100, 2)
            self.put(mon + 0x34, 50, 1)
            self.put(mon + 0x4C, 100)
            self.put(mon + 0x50, 100)

    def call(self, name, *args):
        for reg, val in zip(
            (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3), args[:4]
        ):
            self.uc.reg_write(reg, val)
        for i, val in enumerate(args[4:]):
            self.put(self.stack + 4 * i, val)
        self.uc.reg_write(UC_ARM_REG_SP, self.stack)
        self.uc.reg_write(UC_ARM_REG_LR, 0x023FF001)
        self.uc.emu_start(self.syms[name] | 1, 0x023FF000, count=300000)
        self.assertEqual(self.uc.reg_read(UC_ARM_REG_SP), self.stack, name)
        return self.uc.reg_read(UC_ARM_REG_R0)

    def test_platinum_script_banks(self):
        self.assertEqual((len(self.effects), len(self.subs)), (366, 381))
        for script in self.effects + self.subs:
            self.assertLess(len(script), 1600)
        self.assertEqual(self.call("Cfru_Subscript", 293), 297)
        for modern in (293, 294, 315, 331, 360, 374):
            self.assertEqual(
                struct.unpack_from(
                    "<I", self.subs[modern + 4], len(self.subs[modern + 4]) - 4
                )[0],
                222,
            )
        self.assertEqual(
            struct.unpack_from("<H", self.moves[self.constants["MOVE_MAGIC_ROOM"]])[0],
            324,
        )

    def test_native_move_vm(self):
        move = self.constants["MOVE_MAGIC_ROOM"]
        self.put(self.ctx + 0x3044, move)
        self.uc.mem_write(self.ctx + 0x2700, bytes(self.effects[324]))
        words = struct.unpack(
            "<" + "I" * (len(self.effects[324]) // 4), self.effects[324]
        )
        cursor = words.index(223)
        for expected in (1, 0):
            self.put(self.ctx + 0xB4, cursor)
            self.assertEqual(self.call("Cfru_MoveScriptCommand", self.sys, self.ctx), 0)
            self.assertEqual(self.word(self.ctx + 0xB4), cursor + 3)
            self.assertEqual(self.call("Cfru_MagicRoomActive", self.ctx), expected)

    def test_prankster_and_sturdy(self):
        mon = self.ctx + 0x2D40
        self.put(mon + 0x27, 158, 1)
        self.assertEqual(self.call("Battler_Ability", self.ctx, 0), 158)
        self.assertEqual(self.call("Cfru_MovePriority", self.ctx, 0, 45), 1)  # Growl
        self.assertEqual(self.call("Cfru_MovePriority", self.ctx, 0, 33), 0)  # Tackle
        self.put(mon + 0x27 + 0xC0, 5, 1)
        self.put(self.ctx + 0x2144, -100)
        self.assertEqual(self.call("Cfru_TrySturdy", self.ctx), 1)
        self.assertEqual(self.word(self.ctx + 0x2144), (-99) & 0xFFFFFFFF)
        self.assertTrue(self.word(self.ctx + 0x216C) & 0x80)

    def test_terrain_and_variable_damage(self):
        move = self.constants["MOVE_HEX"]
        self.put(self.ctx + 0x2D40 + 0xC0 + 0x6C, 0x10)
        self.assertEqual(
            self.call("Cfru_VariableMovePower", self.ctx, move, 0, 1, 65), 130
        )
        self.assertEqual(self.call("Cfru_SetTerrain", self.ctx, 13, 5), 1)
        self.assertTrue(self.word(self.ctx + 0x180) & (1 << 19))
        self.assertEqual(self.call("Cfru_TerrainBlocksStatus", self.ctx, 1, 1), 1)

    def test_damage_calculator_and_type_chart(self):
        move = self.constants["MOVE_HEX"]
        mon = self.ctx + 0x2D40
        self.put(self.ctx + 0x3044, move)
        self.put(mon + 0xC0 + 0x6C, 0)
        normal = self.call(
            "BattleSystem_CalcMoveDamage", self.sys, self.ctx, move, 0, 0, 0, 0, 0, 1, 1
        )
        self.put(mon + 0xC0 + 0x6C, 0x10)
        burned = self.call(
            "BattleSystem_CalcMoveDamage", self.sys, self.ctx, move, 0, 0, 0, 0, 0, 1, 1
        )
        self.assertGreater(normal, 0)
        self.assertGreater(burned, normal * 1.8)
        self.put(mon + 0xC0 + 0x24, 16, 1)
        self.put(mon + 0xC0 + 0x25, 16, 1)
        self.put(mon + 0x24, 0, 2)
        move = self.constants["MOVE_FAIRY_WIND"]
        self.put(self.ctx + 0x3044, move)
        self.assertEqual(
            self.call(
                "BattleSystem_ApplyTypeChart",
                self.sys,
                self.ctx,
                move,
                23,
                0,
                1,
                100,
                self.ctx + 0x2000,
            ),
            200,
        )

    def test_capture_and_native_item_operands(self):
        self.assertEqual(self.call("Cfru_CriticalCaptureThreshold", 30, 255, 0), 0)
        self.assertEqual(self.call("Cfru_CriticalCaptureThreshold", 620, 255, 1), 212)
        self.put(self.ctx + 0x128, 15)  # Quick Ball
        self.assertEqual(
            self.call("Cfru_BallCatchRate", self.ctx, self.sys, 10, self.ctx + 0x118),
            50,
        )
        self.put(self.ctx + 0x150, 1)
        self.assertEqual(
            self.call("Cfru_BallCatchRate", self.ctx, self.sys, 10, self.ctx + 0x118),
            10,
        )
        self.put(self.ctx + 0x2D40 + 0x78, self.constants["ITEM_HEAVY_DUTY_BOOTS"], 2)
        self.assertEqual(
            self.call(
                "Cfru_HeldProperty",
                self.ctx,
                0,
                self.constants["ITEM_HEAVY_DUTY_BOOTS"],
            ),
            self.constants["ITEM_HEAVY_DUTY_BOOTS"],
        )

    def test_psyshock_and_contrary(self):
        mon = self.ctx + 0x2D40
        move = self.constants["MOVE_PSYSHOCK"]
        self.put(self.ctx + 0x3044, move)
        self.put(mon + 0xC0 + 4, 50, 2)
        self.put(mon + 0xC0 + 10, 200, 2)
        psyshock = self.call(
            "BattleSystem_CalcMoveDamage",
            self.sys,
            self.ctx,
            move,
            0,
            0,
            80,
            14,
            0,
            1,
            1,
        )
        psychic = self.call(
            "BattleSystem_CalcMoveDamage", self.sys, self.ctx, 94, 0, 0, 80, 14, 0, 1, 1
        )
        self.assertGreater(psyshock, psychic * 3)
        self.put(mon + 0x27, self.constants["ABILITY_CONTRARY"], 1)
        self.put(self.ctx + 0x94, 0)
        self.assertEqual(self.call("Cfru_ReverseStat", self.ctx, 15), 22)
        self.assertEqual(self.call("Cfru_ReverseStat", self.ctx, 46), 39)

    def test_extra_type_ring_target_grounding_and_freeze_dry(self):
        defender = self.ctx + 0x2D40 + 0xC0

        def damage(move, move_type):
            self.put(self.ctx + 0x3044, move)
            self.put(self.ctx + 0x2000, 0)
            return self.call(
                "BattleSystem_ApplyTypeChart",
                self.sys,
                self.ctx,
                move,
                move_type,
                0,
                1,
                100,
                self.ctx + 0x2000,
            )

        self.put(defender + 0x24, 11, 1)  # Water
        self.put(defender + 0x25, 11, 1)
        self.assertEqual(damage(self.constants["MOVE_FREEZE_DRY"], 15), 200)
        self.put(self.ctx + 0x3044, self.constants["MOVE_FORESTS_CURSE"])
        self.assertTrue(self.call("ApplyMoveAction", self.sys, self.ctx, 50))
        self.assertEqual(self.call("Cfru_ExtraType", self.ctx, 1), 12)
        self.assertEqual(damage(self.constants["MOVE_FREEZE_DRY"], 15), 400)
        self.put(defender + 0x24, 2, 1)
        self.put(defender + 0x25, 2, 1)
        damage(89, 4)  # Earthquake
        self.assertTrue(self.word(self.ctx + 0x2000) & 8)
        self.put(defender + 0x78, self.constants["ITEM_RING_TARGET"], 2)
        self.assertEqual(damage(89, 4), 50)
        self.put(defender + 0x78, 0, 2)
        self.put(defender + 0x27, 26, 1)  # Levitate
        self.assertEqual(damage(self.constants["MOVE_THOUSAND_ARROWS"], 4), 50)

    def test_native_doubles_redirection(self):
        self.put(self.sys + 0x2C, 2)  # BATTLE_TYPE_DOUBLES
        self.put(self.sys + 0x44, 4)
        for battler in range(4):
            data = 0x02358000 + 0x400 * battler
            self.uc.mem_write(data, bytes([battler]) * 0x400)
            self.put(self.sys + 0x34 + 4 * battler, data)
            self.put(self.ctx + 0x2D40 + 0xC0 * battler + 0x4C, 50)
            self.put(self.ctx + 0x21EC + battler, battler, 1)
        self.put(self.ctx + 0x2D40 + 3 * 0xC0 + 0x27, 114, 1)  # Storm Drain
        self.put(self.ctx + 0x3044, 55)  # Water Gun
        self.call("BattleSystem_CheckRedirectionAbilities", self.sys, self.ctx, 0, 55)
        self.assertEqual(self.word(self.ctx + 0x6C), 3)
        self.put(self.ctx + 0x6C, 1)
        self.put(self.ctx + 0x2D40 + 0x27, self.constants["ABILITY_STALWART"], 1)
        self.call("BattleSystem_CheckRedirectionAbilities", self.sys, self.ctx, 0, 55)
        self.assertEqual(self.word(self.ctx + 0x6C), 1)

    def test_illusion_client_packet_and_real_party(self):
        party = 0x02355000
        self.put(self.sys + 0x68, party)
        self.put(party, 6)
        self.put(party + 4, 2)
        self.put(self.ctx + 0x2D40 + 0x27, self.constants["ABILITY_ILLUSION"], 1)
        self.put(self.ctx + 0x219C, 0, 1)
        params = Path("generated/pokemon_data_params.txt").read_text().splitlines()
        for slot, species in enumerate((self.constants["SPECIES_ZOROARK"], 25)):
            mon = party + 8 + 236 * slot
            self.call("Pokemon_Init", mon)
            for field, value in (
                ("MON_DATA_SPECIES", species),
                ("MON_DATA_HP", 50),
                ("MON_DATA_MAX_HP", 50),
                ("MON_DATA_POKEBALL", 4),
            ):
                self.put(self.ctx + 0x2200, value)
                self.call(
                    "Pokemon_SetValue", mon, params.index(field), self.ctx + 0x2200
                )
        # Supply the authored personal record through the filesystem boundary.
        personal = self.archive("poketool/personal/pl_personal.narc")[25]
        self.uc.mem_write(0x02359000, bytes(personal))

        def reply(cpu, address, size, value):
            cpu.reg_write(UC_ARM_REG_R0, value)
            cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))

        hooks = [
            self.uc.hook_add(
                UC_HOOK_CODE,
                reply,
                user_data=value,
                begin=self.syms[name],
                end=self.syms[name],
            )
            for name, value in (
                ("SpeciesData_FromMonSpecies", 0x02359000),
                ("SpeciesData_Free", 0),
            )
        ]
        try:
            self.call("Cfru_BeginIllusion", self.sys, self.ctx, 0, 0)
        finally:
            for h in hooks:
                self.uc.hook_del(h)
        self.assertEqual(
            self.call("Cfru_PresentedMon", self.sys, 0, 0), party + 8 + 236
        )
        self.assertEqual(
            self.call("BattleSystem_GetPartyPokemon", self.sys, 0, 0), party + 8
        )
        packet = 0x02359A00
        self.uc.mem_write(packet, bytes([4]) + bytes(143))
        self.call("Cfru_IllusionPacket", self.sys, 1, 0, packet)
        self.assertEqual(int.from_bytes(self.uc.mem_read(packet + 2, 2), "little"), 25)
        self.assertEqual(
            int.from_bytes(self.uc.mem_read(packet + 0x50, 2), "little"), 25
        )
        self.assertEqual(self.call("BattleSystem_NicknameTag", self.ctx, 0), 0x100)

    def test_mega_and_gmax_data(self):
        stone = self.constants["ITEM_CHARIZARDITE_X"]
        self.put(self.ctx + 0x2D4C, 53, 2)
        record = self.call("Cfru_MegaFormForStone", 6, stone, self.ctx + 0x2D4C)
        self.assertNotEqual(record, 0)
        self.assertEqual(self.word(record) & 65535, 6)
        self.assertEqual(self.uc.mem_read(record + 4, 1)[0], 29)
        self.assertTrue(self.call("Cfru_GmaxForm", 6, 0, 0))
        self.assertFalse(self.call("Cfru_GmaxForm", 10, 0, 0))


if __name__ == "__main__":
    unittest.main()
