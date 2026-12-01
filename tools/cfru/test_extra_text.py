"""Compare message printing in two packed Platinum cartridges.

Run with a Python environment containing ndspy and unicorn:
    python tools/cfru/test_extra_text.py [build-extra-enhanced] [build-cfru]

The ARM9 performs text decoding, font layout, task dispatch, option reads, and
battle sound callbacks. Hooks stand in for the physical display and audio device.
"""

import argparse
import struct
import sys
import unittest
from pathlib import Path

from unicorn.arm_const import UC_ARM_REG_SP

# The shared cartridge harness also accepts a build path on its command line.
paths = argparse.Namespace(enhanced="build-extra-enhanced", baseline="build-cfru")
if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("enhanced", nargs="?", default=paths.enhanced)
    parser.add_argument("baseline", nargs="?", default=paths.baseline)
    paths = parser.parse_args()
    sys.argv = sys.argv[:1]

import test_species_data as native


A, B, C = 0x12B, 0x12C, 0x12D
NEWLINE, CONTROL, CLEAR, END = 0xE000, 0xFFFE, 0x25BC, 0xFFFF
PAUSE, CALLBACK, SET_COLOR = 0x201, 0x202, 0xFF00


class Printer:
    """Run one task tick per frame and record its visible glyphs, transfers and cues."""

    def __init__(self, cartridge):
        self.game = cartridge()
        self.game.setUp()
        self.cpu = self.game.cpu
        self.game.call("Text_ResetAllPrinters")
        self.game.call("Text_SetFontAttributesPtr", 0x02381000)
        overlay = cartridge.rom.loadArm9Overlays([16])[16]
        self.cpu.mem_write(overlay.ramAddress, bytes(overlay.data))
        self.memory = 0x02340000
        self.glyph = 0x02380000
        self.options = 0x02380100
        self.string = 0x02381100
        self.window = 0x02381500
        self.task = 0x02381600
        self.frame = 0
        self.transfers = []
        self.glyphs = []
        self.sounds = []
        self.clears = []
        self.task_done = False
        self.audio_busy = False
        self.current_char = 0
        self.job = 0

        def allocate(_, size, *__):
            address = self.memory
            self.memory += (size + 3) & ~3
            return address

        def queue(_, printer, *__):
            self.job = printer
            return self.task

        def load_glyph(_, char, *__):
            self.current_char = char
            self.cpu.mem_write(self.glyph + 128, bytes((4 + (char - A) % 3, 12)))
            return self.glyph

        def draw(_window, _pixels, width, _height):
            x, y = struct.unpack("<2I", self.cpu.mem_read(self.cpu.reg_read(UC_ARM_REG_SP), 8))
            self.glyphs.append((self.frame, self.current_char, x, y, width))

        def finished(*_):
            self.task_done = True

        for name, handler in {
            "Heap_Alloc": allocate,
            "Heap_Free": lambda *_: None,
            "SysTask_CreateOnPrintQueue": queue,
            "SysTask_GetParam": lambda *_: self.job,
            "SysTask_Done": finished,
            "Font_TryLoadGlyph": load_glyph,
            "Font_GetAttribute": lambda *_: 16,
            "Window_CopyGlyph": draw,
            "Window_CopyToVRAM": lambda *_: self.transfers.append(self.frame),
            "TextPrinter_DrawScrollArrow": lambda *_: None,
            "TextPrinter_ClearScrollArrow": lambda *_: None,
            "Window_FillTilemap": lambda *_: self.clears.append(self.frame),
            "Sound_PlayFanfare": lambda sound, *_: self.sounds.append((self.frame, sound)),
            "Sound_PlayEffect": lambda sound, *_: self.sounds.append((self.frame, sound)),
            "Sound_IsAnyEffectPlaying": lambda *_: int(self.audio_busy),
        }.items():
            self.game.hook(name, handler)

    def rate(self, option):
        # This is the real saved two-byte Options record, with unrelated fields set.
        self.cpu.mem_write(self.options, struct.pack("<H", 0x35C0 | option))
        delay = self.game.call("Options_TextFrameDelay", self.options)
        assert bytes(self.cpu.mem_read(self.options, 2)) == struct.pack("<H", 0x35C0 | option)
        return delay

    def start(self, chars, delay, callback=False, free_source=False, field_message=False):
        raw = struct.pack("<" + "H" * (len(chars) + 1), *chars, END)
        temporary = self.game.call("String_Init", len(chars) + 1, 0)
        self.cpu.mem_write(self.string, raw)
        self.game.call("String_CopyChars", temporary, self.string)
        callback_address = self.game.symbols["BattleMessage_Callback"] | 1 if callback else 0
        if field_message:
            printer_id = self.game.call("FieldMessage_Print", self.window, temporary, self.options, 1)
        else:
            printer_id = self.game.call(
                "Text_AddPrinterWithParams", self.window, 1, temporary, 2, 3, delay, callback_address
            )
        assert self.game.call("Text_IsPrinterActive", printer_id) and self.job
        if free_source:
            self.game.call("String_Free", temporary)
            self.cpu.mem_write(temporary, bytes(8 + len(raw)))

    def tick(self, pressed=False):
        self.frame += 1
        self.cpu.mem_write(self.game.symbols["gSystem"] + 0x48, struct.pack("<I", int(pressed)))
        self.game.call("SysTask_RunTextPrinter", self.task, self.job)

    def finish(self):
        while not self.task_done and self.frame < 1000:
            self.tick()
        assert self.task_done


class TextComparison(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        def load(path):
            # A separate subclass holds each native symbol table and packed ROM.
            class Cartridge(native.Cartridge):
                pass

            native.BUILD = native.ROOT / Path(path)
            Cartridge.setUpClass()
            return Cartridge

        cls.enhanced = load(paths.enhanced)
        cls.baseline = load(paths.baseline)

    def test_defaults_options_and_dialogue_rates(self):
        # Fixed script rates and synchronized link battles use a literal delay of 1.
        letters = [A, B, C] * 16
        layouts = []
        for cart, default, expected in (
            (self.baseline, 1, [385, 193, 49, 49]),
            (self.enhanced, 2, [385, 97, 13, 49]),
        ):
            for setting, ticks in enumerate(expected):
                printer = Printer(cart)
                printer.game.call("Options_Init", printer.options)
                self.assertEqual(printer.game.call("Options_TextSpeed", printer.options), default)
                delay = printer.rate(setting) if setting < 3 else 1
                printer.start(letters, delay)
                printer.finish()
                self.assertEqual(printer.frame, ticks)
                self.assertEqual([g[1] for g in printer.glyphs], letters)
                layouts.append([g[1:] for g in printer.glyphs])
                self.assertEqual(len(printer.transfers), 12 if ticks == 13 else 48)
                self.assertEqual(len(set(printer.transfers)), len(printer.transfers))
        self.assertTrue(all(layout == layouts[0] for layout in layouts))

    def test_field_and_local_vs_link_battle(self):
        battle = 0x02350000
        printer = Printer(self.enhanced)
        delay = printer.rate(2)
        printer.cpu.mem_write(battle + 0x1B4, struct.pack("<I", printer.options))
        self.assertEqual(printer.game.call("BattleSystem_GetTextSpeed", battle), delay)
        printer.cpu.mem_write(battle + 0x2C, struct.pack("<I", 1 << 2))  # BATTLE_TYPE_LINK
        self.assertEqual(printer.game.call("BattleSystem_GetTextSpeed", battle), 1)
        printer.start([A] * 24, delay, field_message=True)
        printer.finish()
        self.assertEqual((printer.frame, len(printer.transfers)), (7, 6))
        self.assertEqual(printer.glyphs[0][2:4], (0, 0))

    def test_battle_cues_pause_page_and_temporary_source(self):
        printer = Printer(self.enhanced)
        printer.start(
            [A, B, NEWLINE, C, CONTROL, SET_COLOR, 1, 2, A,
             CONTROL, CALLBACK, 1, 3, CONTROL, CALLBACK, 1, 1,
             B, CONTROL, PAUSE, 1, 5, C, CLEAR, A],
            printer.rate(2), callback=True, free_source=True,
        )
        printer.audio_busy = True
        for _ in range(20):
            printer.tick()
        self.assertEqual([g[1:] for g in printer.glyphs], [
            (A, 2, 3, 4), (B, 6, 3, 5), (C, 2, 19, 6), (A, 8, 19, 4),
        ])
        self.assertEqual(len(printer.sounds), 1)  # BattleMessage_Callback's fanfare.
        printer.audio_busy = False
        for _ in range(30):
            printer.tick()
        self.assertEqual([g[1] for g in printer.glyphs], [A, B, C, A, B, C])
        self.assertEqual(printer.glyphs[-1][0] - printer.glyphs[-2][0], 8)
        self.assertFalse(printer.task_done)
        self.assertEqual(printer.clears, [])
        printer.tick(pressed=True)
        printer.finish()
        self.assertEqual(len(printer.sounds), 2)  # One confirm sound at the manual page break.
        self.assertEqual(len(printer.clears), 1)
        self.assertEqual(printer.glyphs[-1][1:], (A, 2, 3, 4))

    def test_palette_lookup_matches_after_color_changes(self):
        tables = []
        for cart in (self.baseline, self.enhanced):
            printer = Printer(cart)
            palette = []
            for colors in ((1, 15, 2), (1, 15, 2), (7, 0, 8), (1, 15, 2), (0, 0, 0)):
                printer.game.call("Text_GenerateFontHalfRowLookupTable", *colors)
                palette.append(bytes(printer.cpu.mem_read(cart.symbols["sFontHalfRowLookupTable"], 512)))
            tables.append(palette)
        self.assertEqual(*tables)
        self.assertNotEqual(tables[0][0], tables[0][2])


if __name__ == "__main__":
    unittest.main()
