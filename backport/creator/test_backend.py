"""Run the cartridge's creator, Pokémon encryption, stat code and party transactions in Unicorn.

From either repository: python backport/creator/test_backend.py [build directory].
Requires ndspy, unicorn and arm-none-eabi-nm.
"""

from ctypes import LittleEndianStructure, c_uint8 as U8, c_uint16 as U16, c_char, sizeof
from pathlib import Path
import re
import struct
import subprocess
import sys
import unittest

from ndspy.rom import NintendoDSRom
from ndspy.narc import NARC
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm_const import (
    UC_ARM_REG_R0,
    UC_ARM_REG_R1,
    UC_ARM_REG_R2,
    UC_ARM_REG_R3,
    UC_ARM_REG_SP,
    UC_ARM_REG_PC,
    UC_ARM_REG_LR,
)

ROOT = Path(__file__).resolve().parents[2]
PT = (ROOT / "platinum.us").is_dir()
BUILD = ROOT / (
    sys.argv.pop(1)
    if len(sys.argv) > 1 and not sys.argv[1].startswith("-")
    else ("build-cfru" if PT else "build/diamond.us.cfru")
)
DRAFT, OUTPUT, PARTY, BOX, HEAP = 0x02380000, 0x02381000, 0x02382000, 0x02300000, 0x02386000
REGS = (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)


class Draft(LittleEndianStructure):
    _fields_ = (
        [(k, U16) for k in ("species", "form", "item", "ball")]
        + [("moves", U16 * 4)]
        + [(k, U8) for k in ("level", "nature", "ability", "gender", "shiny", "friendship", "gmax")]
        + [
            ("iv", U8 * 6),
            ("ev", U8 * 6),
            ("ppUps", U8 * 4),
            ("pp", U8 * 4),
            ("tid", U16),
            ("sid", U16),
            ("otGender", U8),
            ("language", U8),
            ("pokerus", U8),
            ("nickname", c_char * 41),
            ("otName", c_char * 33),
        ]
        + [(k, U16) for k in ("hp", "metLocation", "eggLocation")]
        + [
            (k, U8)
            for k in (
                "status",
                "markings",
                "isEgg",
                "fateful",
                "origin",
                "metLevel",
                "metTerrain",
                "metYear",
                "metMonth",
                "metDay",
                "eggYear",
                "eggMonth",
                "eggDay",
            )
        ]
        + [("contest", U8 * 6), ("ribbons", U8 * 12)]
    )


class Creator(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.rom = NintendoDSRom.fromFile(BUILD / ("pokeplatinum.us.nds" if PT else "pokediamond.us.nds"))
        elf = BUILD / "main.nef" if PT else ROOT / "arm9/build" / BUILD.name / "arm9.elf"
        lines = subprocess.check_output(["arm-none-eabi-nm", elf], text=True).splitlines()
        cls.symbols = {a[2]: int(a[0], 16) for line in lines if len(a := line.split()) == 3}
        archive_prefix = "pl_" if PT else ""
        cls.records = {
            n: NARC(cls.rom.getFileByName(path)).files
            for n, path in {
                2: "poketool/personal/" + archive_prefix + "personal.narc",
                3: "poketool/personal/" + archive_prefix + "growtbl.narc",
                9: "poketool/waza/" + archive_prefix + "waza_tbl.narc",
                33: "poketool/personal/wotbl.narc",
            }.items()
        }
        if PT:
            cls.fields = {
                k: i
                for i, k in enumerate((ROOT / "generated/pokemon_data_params.txt").read_text().splitlines())
            }
        else:
            cls.fields = {
                k: int(v)
                for k, v in re.findall(
                    r"#define (MON_DATA_\w+)\s+(\d+)", (ROOT / "include/constants/pokemon.h").read_text()
                )
            }
        cls.segments = [
            (s.ramAddress, bytes(s.data))
            for s in cls.rom.loadArm9().sections
            if s.data and 0x01FF0000 <= s.ramAddress < 0x02400000
        ]
        ov = 81 if PT else 72
        overlay = cls.rom.loadArm9Overlays([ov])[ov]
        cls.segments.append((overlay.ramAddress, bytes(overlay.data)))

    def setUp(self):
        self.cpu = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        self.cpu.mem_map(0x01FF0000, 0x410000)
        for addr, data in self.segments:
            self.cpu.mem_write(addr, data)
        self.next = HEAP
        self.caught = 0
        self.hook(
            "NARC_ReadWholeMemberByIndexPair" if PT else "ReadWholeNarcMemberByIdPair",
            lambda dest, arc, idx, _: self.cpu.mem_write(dest, bytes(self.records[arc][idx])),
        )
        self.hook("Heap_Alloc", lambda heap, size, *_: self.alloc(size))
        self.hook("Heap_Free", lambda *_: 0)
        self.hook("Mail_New", lambda *_: self.alloc(96))
        self.hook(
            "GetCurrentDate" if PT else "GF_RTC_CopyDate",
            lambda out, *_: self.cpu.mem_write(out, struct.pack("<4i", 26, 12, 1, 2)),
        )
        self.hook("SaveData_GetParty" if PT else "SaveArray_Party_Get", lambda *_: PARTY)
        self.hook("SaveData_GetPCBoxes" if PT else "SaveArray_PCStorage_Get", lambda *_: BOX)
        self.hook("SaveData_GetPokedex" if PT else "Save_Pokedex_Get", lambda *_: BOX)

        def record(*_):
            self.caught += 1

        self.hook("Pokedex_Capture" if PT else "Pokedex_SetMonCaughtFlag", record)
        self.hook("SaveData_SetFullSaveRequired" if PT else "Save_SetDirtyBit", lambda *_: 0)
        self.hook("SaveData_GetTrainerInfo" if PT else "Save_PlayerData_GetProfile", lambda *_: OUTPUT + 128)
        self.hook("UpdateBoxMonStatusAndTrainerInfo" if PT else "sub_020808AC", lambda *_: 0)

        def species_name(species, heap, out, _):
            self.cpu.mem_write(out, struct.pack("<11H", *([0xFFFF] * 11)))

        self.hook("MessageLoader_GetSpeciesName" if PT else "GetSpeciesNameIntoArray", species_name)
        if PT:

            def label(*_):
                p = self.alloc(32)
                self.cpu.mem_write(p, struct.pack("<HHIH", 11, 0, 0xB6F8D2EC, 0xFFFF))
                return p

            self.hook("MessageUtil_SpeciesName", label)
        self.cpu.mem_write(PARTY, struct.pack("<2I", 6, 0))

    def alloc(self, size):
        ptr = self.next
        self.next += (size + 3) & ~3
        self.assertLess(self.next, 0x023F0000)
        return ptr

    def hook(self, name, fn):
        addr = self.symbols[name] & ~1

        def run(cpu, *_):
            result = fn(*(cpu.reg_read(r) for r in REGS))
            cpu.reg_write(UC_ARM_REG_R0, result or 0)
            cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))

        self.cpu.hook_add(UC_HOOK_CODE, run, begin=addr, end=addr)

    def call(self, name, *args):
        sp, stop = 0x023FC000, 0x023FFFF0
        for reg, x in zip(REGS, args):
            self.cpu.reg_write(reg, x & 0xFFFFFFFF)
        if len(args) > 4:
            self.cpu.mem_write(sp, struct.pack("<" + "I" * (len(args) - 4), *args[4:]))
        self.cpu.reg_write(UC_ARM_REG_SP, sp)
        self.cpu.reg_write(UC_ARM_REG_LR, stop | 1)
        try:
            self.cpu.emu_start(self.symbols[name] | 1, stop, count=20000000)
        except Exception as e:
            self.fail(
                f"{name} stopped at PC={self.cpu.reg_read(UC_ARM_REG_PC):#x} LR={self.cpu.reg_read(UC_ARM_REG_LR):#x}: {e}"
            )
        self.assertEqual(
            self.cpu.reg_read(UC_ARM_REG_PC),
            stop,
            f"{name} timed out at {self.cpu.reg_read(UC_ARM_REG_PC):#x}",
        )
        return self.cpu.reg_read(UC_ARM_REG_R0)

    def draft(self):
        self.call("CrDefaults", 0, DRAFT)
        m = Draft.from_buffer_copy(self.cpu.mem_read(DRAFT, sizeof(Draft)))
        m.otName = b"Dawn"
        m.nickname = b"Comet"
        m.metLocation = 44
        m.tid = 0x4321
        m.sid = 0x1000
        return m

    def put(self, m):
        self.cpu.mem_write(DRAFT, bytes(m))

    def get(self, slot, k):
        mon = self.call("Party_GetPokemonBySlotIndex" if PT else "Party_GetMonByIndex", PARTY, slot)
        return self.call("Pokemon_GetValue" if PT else "GetMonData", mon, self.fields["MON_DATA_" + k], 0)

    def test_catalog_and_level_moves(self):
        m = self.draft()
        self.assertEqual((m.species, m.level), (387, 5))
        self.assertEqual(self.call("CrCount", 0, DRAFT, 0), 905)
        self.assertEqual(self.call("CrValue", 0, DRAFT, 0, 904), 913)
        self.assertEqual(self.call("CrCount", 0, DRAFT, 7), 767)
        self.assertEqual(self.call("CrCount", 0, DRAFT, 6), 27)
        self.assertEqual(self.call("CrValue", 0, DRAFT, 7, 766), 1066)
        self.call("CrLabel", 0, DRAFT, 0, 913, OUTPUT, 64)
        self.assertEqual(bytes(self.cpu.mem_read(OUTPUT, 64)).split(b"\0")[0].lower(), b"enamorus")
        m.level = 100
        m.ppUps[0] = 3
        m.pp[0] = 0
        self.put(m)
        self.call("CrLevelMoves", 0, DRAFT)
        new = Draft.from_buffer_copy(self.cpu.mem_read(DRAFT, sizeof(Draft)))
        self.assertEqual((new.species, new.level, new.otName), (387, 100, b"Dawn"))
        self.assertEqual(list(new.ppUps), [0] * 4)
        self.assertEqual(list(new.pp), [255] * 4)
        self.assertTrue(all(new.moves))
        self.assertNotEqual(list(new.moves), list(m.moves))

    def test_native_encrypted_fields_and_egg(self):
        m = self.draft()
        m.shiny = 1
        m.nature = 19
        m.gender = 1
        m.iv[0] = 1
        m.ev[0] = 150
        m.item = 234
        m.moves[:] = [1066, 45, 0, 0]
        m.ppUps[0] = 2
        m.pp[0] = 1
        m.ribbons[0] = 1
        m.hp = 7
        m.status = 16
        m.pokerus = 0x11
        m.fateful = 1
        m.contest[0] = 119
        m.markings = 33
        self.put(m)
        self.assertEqual(self.call("CrAdd", 1, DRAFT, -1), 0)
        pid = self.get(0, "PERSONALITY")
        self.assertEqual(pid % 25, 19)
        self.assertLess((pid >> 16) ^ (pid & 65535) ^ m.tid ^ m.sid, 8)
        self.assertEqual(pid & 1, 0)
        for field, value in [
            ("SPECIES", 387),
            ("LEVEL", 5),
            ("GENDER", 1),
            ("MOVE1", 1066),
            ("MOVE1_PP", 1),
            ("MOVE1_PP_UPS", 2),
            ("SINNOH_CHAMP_RIBBON", 1),
            ("HELD_ITEM", 234),
            ("HP", 7),
            ("STATUS", 16),
            ("HP_IV", 1),
            ("HP_EV", 150),
            ("COOL", 119),
            ("MARKINGS", 33),
            ("FATEFUL_ENCOUNTER", 1),
            ("MET_LOCATION", 44),
            ("POKERUS", 17),
        ]:
            self.assertEqual(self.get(0, field), value, field)
        self.assertEqual(self.caught, 1)
        m.isEgg = 1
        self.put(m)
        self.assertEqual(self.call("CrAdd", 1, DRAFT, -1), 0)
        self.assertEqual(self.get(1, "IS_EGG"), 1)
        self.assertEqual(self.get(1, "STATUS"), 0)
        self.assertEqual(self.get(1, "LEVEL"), 1)
        self.assertEqual(self.caught, 1)

    def test_personality_hidden_ability_and_gigantamax(self):
        m = self.draft()
        for shiny in (0, 1):
            for nature in range(25):
                for ability in (0, 1, 2):
                    m.shiny = shiny
                    m.nature = nature
                    m.ability = ability
                    m.gender = nature % 2
                    self.put(m)
                    self.assertEqual(self.call("MakePID", DRAFT, OUTPUT), 1)
                    pid = struct.unpack("<I", self.cpu.mem_read(OUTPUT, 4))[0]
                    self.assertEqual(pid % 25, nature)
                    self.assertEqual((pid & 0xFF) < 31, bool(m.gender))
                    if ability != 2:
                        self.assertEqual(pid & 1, ability)
                    self.assertEqual(((pid & 65535) ^ (pid >> 16) ^ m.tid ^ m.sid) < 8, bool(shiny))
        self.call("CrPrepareSpecies", 1, DRAFT, 3, 0)
        m = Draft.from_buffer_copy(self.cpu.mem_read(DRAFT, sizeof(Draft)))
        m.gmax = 1
        m.ability = 2
        m.ball = 570 if PT else 567
        self.put(m)
        self.assertEqual(self.call("CrCanGmax", 1, DRAFT), 1)
        self.assertEqual(self.call("CrAdd", 1, DRAFT, -1), 0)
        self.assertEqual(self.get(0, "ABILITY"), self.call("Cfru_HiddenAbility", 3, 0))
        self.assertEqual(self.get(0, "UNUSED_114" if PT else "RESERVED_158"), m.ball)
        mon = self.call("Party_GetPokemonBySlotIndex" if PT else "Party_GetMonByIndex", PARTY, 0)
        flags = struct.unpack("<H", self.cpu.mem_read(mon + 4, 2))[0]
        self.assertNotEqual(flags & (1 << 3), 0)
        self.assertNotEqual(flags & (1 << 5), 0)

    def test_cartridge_box_search_preserves_held_item(self):
        m = self.draft()
        m.item = 234
        self.put(m)
        self.assertEqual(self.call("CrAdd", 1, DRAFT, -1), 0)
        mon = bytes(self.cpu.mem_read(PARTY + 8, 236))
        self.cpu.mem_write(PARTY, struct.pack("<II", 6, 6) + mon * 6)
        address = "PCBoxes_GetBoxMonAt" if PT else "PCStorage_GetMonByIndexPair"
        # The first 18 boxes are in the regular save, the other seven in the extension.
        low, high = self.call(address, BOX, 0, 0), self.call(address, BOX, 18, 0)
        self.cpu.mem_write(low, mon[:136] * 540)
        self.cpu.mem_write(high, mon[:136] * 210)
        before = bytes(self.cpu.mem_read(PARTY, 8 + 6 * 236))
        m.item = 0
        self.put(m)
        self.assertEqual(self.call("CrAdd", 1, DRAFT, 5), 2)
        self.assertEqual(bytes(self.cpu.mem_read(PARTY, len(before))), before)
        last = self.call(address, BOX, 24, 29)
        self.call("BoxPokemon_Init" if PT else "ZeroBoxMonData", last)
        self.assertEqual(self.call("CrAdd", 1, DRAFT, 5), 0)
        self.assertEqual(self.get(5, "HELD_ITEM"), 0)
        self.assertEqual(
            self.call(
                "BoxPokemon_GetValue" if PT else "GetBoxMonData", last, self.fields["MON_DATA_HELD_ITEM"], 0
            ),
            234,
        )
        self.assertEqual(self.caught, 2)

    def test_stable_gear_form_identity(self):
        m = self.draft()
        self.put(m)
        for species, form, gear in (
            (487, 1, 112 if PT else 617),
            (657, 2, 585 if PT else 582),
            (781, 23, 603 if PT else 600),
            (896, 1, 618 if PT else 615),
        ):
            self.call("CrPrepareSpecies", 1, DRAFT, species, form)
            m = Draft.from_buffer_copy(self.cpu.mem_read(DRAFT, sizeof(Draft)))
            self.assertEqual((m.form, m.item), (form, gear), species)
            # Choosing an ordinary held item returns the species to its regular form.
            self.call("CrHeldItem", 1, DRAFT, 234)
            m = Draft.from_buffer_copy(self.cpu.mem_read(DRAFT, sizeof(Draft)))
            self.assertEqual((m.form, m.item), (0, 234))
            self.call("CrHeldItem", 1, DRAFT, gear)
            self.assertEqual(self.call("CrAdd", 1, DRAFT, -1), 0)
            slot = self.call("CrCount", 1, DRAFT, 8) - 1
            self.assertEqual((self.get(slot, "FORM"), self.get(slot, "HELD_ITEM")), (form, gear))

    def test_deposit_transaction(self):
        m = self.draft()
        m.item = 234
        self.put(m)
        self.assertEqual(self.call("CrAdd", 1, DRAFT, -1), 0)
        # Fill all six party slots with independent copies of the valid native mon.
        mon = bytes(self.cpu.mem_read(PARTY + 8, 236))
        self.cpu.mem_write(PARTY, struct.pack("<II", 6, 6) + mon * 6)
        before = bytes(self.cpu.mem_read(PARTY, 8 + 6 * 236))
        self.assertEqual(self.call("CrAdd", 1, DRAFT, -1), 1)
        self.assertEqual(bytes(self.cpu.mem_read(PARTY, len(before))), before)
        saved = []

        def store(pc, boxed, *_):
            saved.append(bytes(self.cpu.mem_read(boxed, 136)))
            self.cpu.mem_write(boxed, b"\xef" * 136)  # Native storage may restore PP even on failure.
            return len(saved) > 1

        self.hook("PCBoxes_TryStoreBoxMon" if PT else "PCStorage_PlaceMonInFirstEmptySlotInAnyBox", store)
        m.item = 0
        self.put(m)
        self.assertEqual(self.call("CrAdd", 1, DRAFT, 2), 2)
        self.assertEqual(bytes(self.cpu.mem_read(PARTY, len(before))), before)
        self.assertEqual(self.caught, 1)
        self.assertEqual(self.call("CrAdd", 1, DRAFT, 2), 0)
        self.assertEqual(saved, [mon[:136]] * 2)
        self.assertEqual([self.get(i, "HELD_ITEM") for i in range(6)], [234, 234, 0, 234, 234, 234])
        self.assertEqual(self.caught, 2)
        m.ev[:] = (252, 252, 7, 0, 0, 0)
        self.put(m)
        self.assertEqual(self.call("CrAdd", 1, DRAFT, 2), 3)


if __name__ == "__main__":
    unittest.main()
