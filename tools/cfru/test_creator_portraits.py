"""Validate Creator previews against the selected Platinum cartridge's actual art.

Run with an enhanced build directory, e.g. python tools/cfru/test_creator_portraits.py build-extra-enhanced.
"""

from pathlib import Path
import struct
import sys
import unittest

from ndspy.narc import NARC
from unicorn import UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_R1

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "backport/creator"))
import test_backend as native

STATE, TOP, BOTTOM = 0x022E0000, 0x02318000, 0x02338000
SCREEN = 256 * 192 * 2


class CreatorPortraits(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        class Cartridge(native.Creator):
            pass

        Cartridge.setUpClass()
        cls.cartridge = Cartridge
        # BuildPokemonSpriteTemplate writes these same NARC indices.
        names = [
            s.strip().split()[0].rstrip(",")
            for s in (ROOT / "include/constants/narc.h").read_text().splitlines()
            if s.strip().startswith("NARC_INDEX_")
        ]
        cls.art = {}
        for filename in ("pl_pokegra", "pl_otherpoke"):
            idx = names.index("NARC_INDEX_POKETOOL__POKEGRA__" + filename.upper())
            cls.art[idx] = NARC(Cartridge.rom.getFileByName("poketool/pokegra/" + filename + ".narc")).files

    def setUp(self):
        self.g = self.cartridge()
        self.g.setUp()

    def test_every_selectable_species_form_gender_and_shiny_template_has_art(self):
        draft = native.Draft()
        for national in range(1, 906):
            draft.species = national if national <= 493 else national + 8
            draft.form = 0
            self.g.put(draft)
            form_count = self.g.call("CrCount", 0, native.DRAFT, 1)
            for fi in range(form_count):
                draft.form = self.g.call("CrValue", 0, native.DRAFT, 1, fi)
                self.g.put(draft)
                self.g.next = native.HEAP
                for gi in range(self.g.call("CrCount", 0, native.DRAFT, 3)):
                    gender = self.g.call("CrValue", 0, native.DRAFT, 3, gi)
                    for shiny in (0, 1):
                        self.g.call(
                            "BuildPokemonSpriteTemplate",
                            native.OUTPUT,
                            draft.species,
                            gender,
                            2,
                            shiny,
                            draft.form,
                            0,
                        )
                        arc, character, palette = struct.unpack("<HHH", self.g.cpu.mem_read(native.OUTPUT, 6))
                        self.assertEqual(
                            self.art[arc][character][:4], b"RGCN", (national, draft.form, gender)
                        )
                        self.assertEqual(self.art[arc][palette][:4], b"RLCN", (national, draft.form, shiny))

    def test_actual_ui_scroll_past_sparse_stock_art(self):
        chars = []
        loaded = []

        def asset(arc, idx, *_):
            raw = self.art[arc][idx]
            self.assertTrue(raw, f"empty portrait member {arc}:{idx}")
            p = self.g.alloc(len(raw))
            self.g.cpu.mem_write(p, bytes(raw))
            loaded.append(raw[:4])
            return p

        self.g.hook("NARC_AllocAndReadWholeMemberByIndexPair", asset)

        def trace_portrait(cpu, *_):
            view = native.Draft.from_buffer_copy(
                cpu.mem_read(cpu.reg_read(UC_ARM_REG_R1), native.sizeof(native.Draft))
            )
            chars.append((view.species, view.gender))

        address = self.g.symbols["CrPortrait"] & ~1
        self.g.cpu.hook_add(UC_HOOK_CODE, trace_portrait, begin=address, end=address)
        for addr in (TOP - 4, TOP + SCREEN, BOTTOM - 4, BOTTOM + SCREEN):
            self.g.cpu.mem_write(addr, b"TEST")
        self.g.call("CrUiInit", STATE, 0)
        self.g.call("CrUiInput", STATE, 1, 0, 0, 0)  # Open the species list.
        for i in range(130):
            self.g.call("CrUiInput", STATE, 0, 0, 0, 0)
        for species in range(1, 84):
            if species > 1:
                self.g.call("CrUiInput", STATE, 128, 0, 0, 0)
            if species not in (1, 28, 29, 30, 31, 32, 80, 81, 83):
                continue
            self.g.next = native.HEAP
            self.g.call("CrUiDraw", STATE, TOP, BOTTOM)
            sex = 1 if species in (29, 30, 31) else 2 if species == 81 else 0
            self.assertEqual(chars[-1], (species, sex))
            self.assertEqual(loaded[-2:], [b"RGCN", b"RLCN"])
            for addr in (TOP - 4, TOP + SCREEN, BOTTOM - 4, BOTTOM + SCREEN):
                self.assertEqual(bytes(self.g.cpu.mem_read(addr, 4)), b"TEST")
        self.g.call("CrUiInput", STATE, 1, 0, 0, 0)
        self.g.call("CrUiDraw", STATE, TOP, BOTTOM)
        self.assertEqual(chars[-1][0], 83)


if __name__ == "__main__":
    unittest.main()
