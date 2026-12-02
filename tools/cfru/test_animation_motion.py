"""Advance the actual Platinum overlay's battler transform tracks from a built ROM.

Run with ndspy, unicorn and arm-none-eabi-nm. The fixture supplies sprites, heap
and scheduler while the installed ARM code handles keyframes and interpolation.
"""

import os
import json
from pathlib import Path
import re
import struct
import subprocess
import sys
import unittest

from ndspy.rom import NintendoDSRom
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_LR, UC_ARM_REG_PC, UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3, UC_ARM_REG_SP

from animation_tasks import render_controller, render_task

ROOT = Path(__file__).resolve().parents[2]
BUILD = Path(os.environ.get("PLATINUM_BUILD", ROOT / "build-cfru"))
SYSTEM, CONTEXT, SCRIPT, STOP = 0x023d0000, 0x023d1000, 0x023d2000, 0x023f8000
REGS = (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)


class CartridgeMovement(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        game = NintendoDSRom.fromFile(BUILD / 'pokeplatinum.us.nds')
        overlay = game.loadArm9Overlays([12])[12]
        cls.overlay = overlay.ramAddress, bytes(overlay.data)
        cls.arm9 = game.arm9RamAddress, bytes(game.arm9)
        sys.path.insert(0, str(ROOT / "res/cfru_data"))
        from archive import members
        cls.scripts = members(game.getFileByName("wazaeffect/we.arc"))[0]
        cls.catalog = json.loads((ROOT / "res/cfru_data/animation_sources/catalog.json").read_text())
        output = subprocess.check_output(['arm-none-eabi-nm', BUILD / 'main.nef'], text=True)
        cls.symbols = {k: int(v, 16) for v, k in re.findall(r'^(\w+) [a-zA-Z] (\w+)$', output, re.M)}
        cls.attrs = (ROOT / 'generated/pokemon_sprite_attributes.txt').read_text().splitlines()

    def setUp(self):
        cpu = self.cpu = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        cpu.mem_map(0x02000000, 0x400000)
        cpu.mem_write(*self.arm9)
        cpu.mem_write(*self.overlay)
        self.actors = [0x023d5000 + i * 0x100 for i in range(4)]
        self.values = {actor: dict.fromkeys(range(len(self.attrs)), 0) for actor in self.actors}
        self.tasks = {}
        self.allocations = []
        self.tints = []
        self.pointer = 0x023de000
        self.word(SYSTEM + 0xc0, CONTEXT)
        cpu.mem_write(CONTEXT + 20, struct.pack('<HH', 0, 1))
        for i, actor in enumerate(self.actors):
            for attr, value in (('X_CENTER', 50 + i * 116), ('Y_CENTER', 100 - i * 52), ('SCALE_X', 256), ('SCALE_Y', 256), ('ALPHA', 31)):
                self.values[actor][self.attr(attr)] = value
        self.mock('Heap_Alloc', self.alloc)
        self.mock('Heap_Free', lambda ptr, *_: self.allocations.remove(ptr))
        self.mock('BattleAnimSystem_GetBattlerSprite', lambda sys, battler, *_: self.actors[battler])
        self.mock('BattleAnimUtil_GetBattlerSide', lambda sys, battler, *_: battler & 1)
        self.mock('BattleAnimSystem_GetBattlerSpriteOffset', lambda *_: 3)
        self.mock('PokemonSprite_GetAttribute', lambda ptr, attr, *_: self.values[ptr][attr])
        self.mock('PokemonSprite_SetAttribute', lambda ptr, attr, value, *_: self.values[ptr].__setitem__(attr, value))
        self.mock('PokemonSprite_StartFade', lambda ptr, alpha, target, delay: self.tints.append((ptr, alpha, target, self.read(self.cpu.reg_read(UC_ARM_REG_SP)))))
        self.mock('PokemonSprite_CalcScaledYOffset', lambda *_: None)
        self.mock('PokemonSprite_ClearFade', lambda *_: None)
        self.mock('BattleAnimSystem_StartAnimTask', self.start)
        self.mock('BattleAnimSystem_EndAnimTask', lambda sys, task, *_: self.tasks.pop(task) and None)
        # The SDK can use the DS division hardware; model signed C quotient for the Thumb helper.
        self.mock('_s32_div_f', lambda a, b, *_: int(self.signed(a) / self.signed(b)))

    @staticmethod
    def signed(value):
        return struct.unpack('<i', struct.pack('<I', value))[0]

    def attr(self, name):
        return self.attrs.index('MON_SPRITE_' + name)

    def word(self, address, value):
        self.cpu.mem_write(address, struct.pack('<I', value))

    def read(self, address):
        return struct.unpack('<I', self.cpu.mem_read(address, 4))[0]

    def mock(self, name, func):
        address = self.symbols[name]

        def invoke(cpu, _address, _size, _data):
            result = func(*(cpu.reg_read(reg) for reg in REGS))
            cpu.reg_write(UC_ARM_REG_R0, 0 if result is None else result & 0xffffffff)
            cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))

        self.cpu.hook_add(UC_HOOK_CODE, invoke, begin=address, end=address)

    def alloc(self, heap, size, *_):
        address = self.pointer
        self.pointer += (size + 3) & ~3
        self.allocations.append(address)
        return address

    def start(self, system, func, data, *_):
        handle = 0x023fc000 + 4 * len(self.tasks)
        self.tasks[handle] = (func, data)
        return handle

    def call(self, fn, *args):
        for reg, value in zip(REGS, args):
            self.cpu.reg_write(reg, value)
        self.cpu.reg_write(UC_ARM_REG_SP, 0x023ff000)
        self.cpu.reg_write(UC_ARM_REG_LR, STOP | 1)
        self.cpu.emu_start(fn | 1, STOP, count=10000)
        self.assertEqual(self.cpu.reg_read(UC_ARM_REG_PC), STOP)

    def cue(self, words):
        packed = struct.pack(f'<{len(words)}I', *(w & 0xffffffff for w in words))
        self.cpu.mem_write(SCRIPT, packed)
        self.word(SYSTEM + 24, SCRIPT)
        self.call(self.symbols['BattleAnimScriptCmd_CfruMotion'], SYSTEM)
        self.assertEqual(self.read(SYSTEM + 24), SCRIPT + len(packed))

    def frames(self, ticks):
        for _ in range(ticks):
            for handle, (callback, ptr) in tuple(self.tasks.items()):
                self.call(callback, handle, ptr)

    def play(self, name, args, controller=False):
        packets = []
        emit = lambda *w: packets.append(w)
        dispatch = [render_controller, [name, 0]] if controller else [render_task, [name]]
        self.assertTrue(dispatch[0](*dispatch[1], args, emit, emit, emit, None))
        self.assertEqual(len(packets), 1)
        self.cue(packets[0])

    def value(self, battler, attr):
        return self.values[self.actors[battler]][self.attr(attr)]

    def test_growth_hold_and_restore(self):
        self.play('AnimTask_DynamaxGrowth', [1])
        self.frames(15)  # launch frame is tick 1
        self.assertEqual(self.value(0, 'SCALE_X'), 65536 // 192)
        self.frames(16)
        self.assertEqual(self.value(0, 'SCALE_X'), 512)
        self.frames(32)
        self.assertEqual(self.value(0, 'SCALE_Y'), 512)
        self.frames(8)
        self.assertEqual(self.value(0, 'SCALE_Y'), 256)
        self.assertEqual(self.value(1, 'SCALE_Y'), 256)
        self.assertFalse(self.tasks)
        self.assertFalse(self.allocations)

    def test_slide_smooth_return_and_safe_missing_partner(self):
        target = self.value(1, 'X_CENTER')
        self.play('gSlideMonToOffsetSpriteTemplate', [1, 16, 0, 0, 4], True)
        self.frames(3)
        self.assertEqual(self.value(1, 'X_CENTER'), target - 16)
        self.play('gSlideMonToOriginalPosSpriteTemplate', [1, 1, 4], True)
        self.frames(1)
        self.assertEqual(self.value(1, 'X_CENTER'), target - 8)
        self.frames(2)
        self.assertEqual(self.value(1, 'X_CENTER'), target)
        self.play('gSlideMonToOffsetPartnerSpriteTemplate', [3, 12, 10, 0, 8], True)
        self.assertFalse(self.tasks)
        self.assertFalse(self.allocations)

    def test_persistent_target_tint_and_cleanup(self):
        self.play('AnimTask_BlendBattleAnimPal', [4, 0, 0, 8, 31])
        self.frames(7)
        self.assertEqual([alpha for actor, alpha, target, color in self.tints][-8:], list(range(1, 9)))
        self.assertEqual(self.tints[-1], (self.actors[1], 8, 8, 31))
        self.assertFalse(self.tasks)
        self.cue((91, 0))
        self.assertFalse(self.allocations)

    def test_power_dependent_shake_and_invisibility_signal(self):
        self.cpu.mem_write(CONTEXT + 8, struct.pack('<H', 120))
        target = self.value(1, 'X_CENTER')
        self.play('AnimTask_ShakeTargetBasedOnMovePowerOrDmg', [0, 1, 8, 1, 0])
        self.frames(3)
        self.assertEqual(self.value(1, 'X_CENTER'), target + 5)
        self.frames(2)
        self.assertEqual(self.value(1, 'X_CENTER'), target - 5)
        self.frames(12)
        self.assertEqual(self.value(1, 'X_CENTER'), target)
        self.play('AnimTask_SetAttackerInvisibleWaitForSignal', [])
        self.assertEqual(self.value(0, 'HIDE'), 1)
        self.cue((91, 7, 0xffff))
        self.assertEqual(self.value(0, 'HIDE'), 1)
        self.cue((91, 7, 0x1000))
        self.assertEqual(self.value(0, 'HIDE'), 0)

    def test_fissure_centers_on_target_and_releases_only_on_signal(self):
        scroll = []
        self.mock('Bg_GetXOffset', lambda *_: 3)
        self.mock('Bg_GetYOffset', lambda *_: 8)
        self.mock('Bg_ScheduleScroll', lambda bg, layer, axis, value: scroll.append((layer, axis, self.signed(value))))
        self.play('AnimTask_PositionFissureBgOnBattler', [1, 5, -1])
        self.assertEqual(scroll, [(3, 0, 32 - self.value(1, 'X_CENTER')), (3, 3, 64 - self.value(1, 'Y_CENTER'))])
        self.cue((91, 7, 0x1000))
        self.assertEqual(len(scroll), 2)
        self.cue((91, 7, 0xffff))
        self.assertEqual(scroll[-2:], [(3, 0, 3), (3, 3, 8)])
        self.assertFalse(self.allocations)

    def test_ground_moves_encode_native_partial_draw_arguments(self):
        # Platinum's animation function 67 takes target, two reserved words,
        # signed clipping step, and frame interval. Missing words default to 0.
        packet = struct.pack('<8I', 45, 67, 5, 2, 0, 0, 2, 1)
        for move in ('TECTONIC_RAGE', 'MAX_QUAKE', 'G_MAX_SANDBLAST'):
            for index in self.catalog[move]['ids']:
                with self.subTest(move=move, index=index):
                    self.assertIn(packet, self.scripts[index])

    def test_native_dig_task_finishes_on_both_sides(self):
        packets = []
        def callfunc(index, *args):
            packets.append((45, index, len(args), *args))

        self.assertTrue(render_task('AnimTask_DigDownMovement', [0], None, callfunc, None, None))
        self.assertEqual(len(packets), 1)
        data = struct.pack(f'<{len(packets[0])}I', *packets[0])
        for attacker in (0, 1):
            with self.subTest(attacker=attacker):
                self.cpu.mem_write(CONTEXT + 20, struct.pack('<HH', attacker, 1 - attacker))
                self.cpu.mem_write(SCRIPT, data)
                self.word(SYSTEM + 24, SCRIPT)
                base_y = self.value(attacker, 'Y_CENTER')
                self.call(self.symbols['BattleAnimScriptCmd_CallFunc'], SYSTEM)
                self.assertEqual(self.read(SYSTEM + 24), SCRIPT + len(data))
                self.assertEqual(len(self.tasks), 1)
                self.frames(1)
                self.assertEqual(self.value(attacker, 'Y_CENTER'), base_y + 2)
                self.assertEqual(self.value(attacker, 'DRAW_HEIGHT'), 75)
                self.frames(38)
                self.assertEqual(self.value(attacker, 'DRAW_HEIGHT'), 0)
                self.frames(1)
                self.assertEqual(self.value(attacker, 'Y_CENTER'), base_y)
                self.assertEqual(self.value(attacker, 'DRAW_HEIGHT'), 77)
                self.assertEqual(self.value(attacker, 'PARTIAL_DRAW'), 0)
                self.assertFalse(self.tasks)
                self.assertFalse(self.allocations)

    def test_real_move_ids_select_native_controllers(self):
        for move, task, args in (('MAX_FLARE', 'DynamaxGrowth', [1]),
                                 ('GUARDIAN_OF_ALOLA', 'PositionFissureBgOnBattler', [1, 5, -1]),
                                 ('TAKE_HEART', 'StatusClearedEffect', [0]),
                                 ('MYSTICAL_POWER', 'ExtrasensoryDistortion', [0]),
                                 ('FALSE_SURRENDER', 'SetAttackerInvisibleWaitForSignal', [])):
            packets = []
            emit = lambda *w: packets.append(w)
            self.assertTrue(render_task('AnimTask_' + task, args, emit, emit, emit, None))
            for index in self.catalog[move]['ids']:
                for words in packets:
                    packed = struct.pack(f'<{len(words)}I', *(w & 0xffffffff for w in words))
                    self.assertIn(packed, self.scripts[index], move)

    def test_stock_graphic_commands_reach_their_resource_cleanup(self):
        # Stub the individual stock graphics commands at the VM dispatch boundary.
        # Their real instruction widths catch a missing parameter, out-of-range
        # resource slot, or trailing commands after the compound packet.
        seen = []
        dispatch_stub = 0x023fb000
        self.cpu.mem_write(dispatch_stub, b'\x70\x47')
        widths = {31: 3, 32: 2, 45: 3, 46: 4, 51: 3, 53: 2,
                  73: 9, 74: 3, 75: 4, 76: 3, 77: 3, 78: 10, 80: 2}
        def execute(cpu, _address, _size, _data):
            address = self.read(SYSTEM + 24)
            opcode = self.read(address)
            count = widths[opcode]
            words = struct.unpack(f'<{count}I', cpu.mem_read(address, count * 4))
            seen.append(words)
            self.word(SYSTEM + 24, address + count * 4)
            cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))
        self.cpu.hook_add(UC_HOOK_CODE, execute, begin=dispatch_stub, end=dispatch_stub)
        self.mock('BattleAnimSystem_GetScriptCmd', lambda *_: dispatch_stub | 1)
        for action in (1, 2, 3, 4):
            self.cue((91, 12, action, 0))
        self.cue((91, 0))
        self.assertEqual(seen[:3], [(51, 1, 304), (46, 1, 1, 3), (46, 1, 0, 3)])
        self.assertIn((78, 2, 7, 8, 8, 8, 8, 0, 0, 0), seen)
        self.assertIn((45, 37, 0), seen)
        self.assertEqual(seen[-3:], [(53, 1), (80, 2), (32, 0)])

    def test_grayscale_and_inversion_keep_transparent_entry(self):
        work = 0x023d4000
        initial = tuple((i * 3 % 32) | ((31 - i) << 5) | ((i + 1) << 10) for i in range(16))
        self.cpu.mem_write(work, struct.pack('<16H', *initial))
        self.call(self.symbols['CfruFilterColors'], work, 3)
        actual = struct.unpack('<16H', self.cpu.mem_read(work, 32))
        self.assertEqual(actual[0], initial[0])
        for old, new in zip(initial[1:], actual[1:]):
            gray = ((old & 31) + ((old >> 5) & 31) + ((old >> 10) & 31)) // 3
            self.assertEqual(new, (gray | gray << 5 | gray << 10) ^ 0x7fff)

    def test_particle_palette_binds_only_selected_source_tag(self):
        # Build the minimal native SPL graph read by the post-update callback.
        particle_system, manager, texture, resource = (0x023d4000 + i * 0x100 for i in range(4))
        emitter, particle, descriptor, header = (0x023d6000 + i * 0x100 for i in range(4))
        self.word(CONTEXT + 28, particle_system)
        self.word(particle_system, manager)
        self.word(manager + 44, texture)
        self.cpu.mem_write(manager + 50, struct.pack('<H', 1))
        self.word(texture, resource)
        self.word(texture + 8, 0x120)
        self.word(resource + 12, 32)
        self.word(resource + 16, 32)
        self.cpu.mem_write(resource + 32, struct.pack('<16H', *([31 << 10] * 16)))
        self.word(emitter + 8, particle)
        self.word(emitter + 32, descriptor)
        self.word(descriptor, header)
        uploads = []
        pending = []

        def vblank(callback, arg, *_):
            pending.append((callback, arg))
            return 0x023fc900

        self.mock('SysTask_ExecuteOnVBlank', vblank)
        self.mock('SysTask_Done', lambda *_: None)
        for name in ('GX_BeginLoadTexPltt', 'GX_EndLoadTexPltt', 'OS_DisableInterrupts',
                     'OS_RestoreInterrupts', 'DC_FlushRange'):
            self.mock(name, lambda *_: None)
        self.mock('GX_LoadTexPltt', lambda src, addr, size, _: uploads.append((addr, bytes(self.cpu.mem_read(src, size)))))
        self.play('AnimTask_BlendParticle', [10072, 0, 16, 16, 31])
        self.assertTrue(pending)
        self.word(header + 84, 10073)
        self.call(self.symbols['CfruTintParticle'], SYSTEM, emitter)
        self.call(pending[0][0], 0x023fc900, pending[0][1])
        self.assertFalse(uploads)
        self.word(header + 84, 10072)
        self.call(self.symbols['CfruTintParticle'], SYSTEM, emitter)
        self.call(pending[0][0], 0x023fc900, pending[0][1])
        self.assertEqual(uploads, [(0x120, struct.pack('<16H', *([31] * 16)))])
        # No redundant VRAM upload for many simultaneously drawn identical objects.
        self.call(self.symbols['CfruTintParticle'], SYSTEM, emitter)
        self.call(pending[0][0], 0x023fc900, pending[0][1])
        self.assertEqual(len(uploads), 1)
        self.cue((91, 0))
        self.assertFalse(self.allocations)


if __name__ == '__main__':
    if len(sys.argv) > 1 and not sys.argv[1].startswith('-'):
        BUILD = Path(sys.argv.pop(1))
    unittest.main()
