"""Time Platinum's compiled gauge, message and battle controller paths.

Set PLATINUM_BUILD to build-extra-enhanced or build-cfru to exercise either ROM.
"""
import unittest

from unicorn import UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_LR, UC_ARM_REG_PC, UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2

import test_battle as native


class BattleTiming(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        native.BattleROM.setUpClass()

    def setUp(self):
        self.g = native.BattleROM()
        self.g.setUp()
        self.extra = 'BattleSystem_UsesFastPresentation' in self.g.syms

    def intercept(self, name, callback):
        g = self.g
        addr = g.syms[name] & ~1

        def stub(cpu, *_):
            result = callback(cpu.reg_read(UC_ARM_REG_R0), cpu.reg_read(UC_ARM_REG_R1))
            cpu.reg_write(UC_ARM_REG_R0, result or 0)
            cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))

        hook = g.uc.hook_add(UC_HOOK_CODE, stub, begin=addr, end=addr)
        self.addCleanup(g.uc.hook_del, hook)

    def battle(self, battle_type=0, status=0):
        self.g.put(self.g.sys + 0x2c, battle_type)
        self.g.put(self.g.sys + 0x240c, status)

    def gauge(self, kind, maximum, start, requested):
        g = self.g
        box = 0x02372000
        current = box + (0x28 if kind == 'HP' else 0x38)
        target = min(max(requested, 0), maximum)
        g.uc.mem_write(box, bytes(0x58))
        g.put(box + 12, g.sys)
        g.put(current, start)
        g.put(current + 4, maximum)
        g.call('HealthBox_Calc' + kind, box, (requested - start) & 0xffffffff)
        values = [start]
        for _ in range(1000):
            value = g.call('Healthbox_Draw' + kind + 'Bar', box)
            if value == 0xffffffff:
                break
            values.append(value)
        else:
            self.fail('Healthbox did not acknowledge the end of the gauge update')
        self.assertEqual(g.word(current), target)
        self.assertEqual(values[-1], target)
        self.assertEqual(values, sorted(values, reverse=start > target))
        return len(values) - 1

    def test_gauge_duration_and_endpoints(self):
        for name in ('DrawGauge', 'HealthBox_DrawInfo'):
            self.intercept(name, lambda *_: 0)
        # The input is a full native healthbox. Only the final VRAM/font writes are stubbed.
        for mode, status in ((0, 0), (4, 0), (0, 16), (0, 32), (1024, 0)):
            self.battle(mode, status)
            fast = self.extra and not (mode or status)
            self.assertEqual(self.gauge('HP', 714, 714, 0), 12 if fast else 714)
            self.assertEqual(self.gauge('HP', 714, 0, 714), 12 if fast else 714)
            self.assertEqual(self.gauge('Exp', 12000, 0, 12000), 16 if fast else 96)
            self.assertEqual(self.gauge('HP', 714, 11, 10), 1)
            self.assertEqual(self.gauge('HP', 714, 11, 11), 0)
            self.assertLessEqual(self.gauge('HP', 20, 20, 0), 12 if fast else 50)
            self.assertLessEqual(self.gauge('Exp', 60, 0, 60), 16 if fast else 99)
            self.gauge('HP', 41, 4, -90)
            self.gauge('HP', 714, 700, 740)
            self.gauge('Exp', 12000, 11999, 12020)

    def test_hit_flash_and_exp_audio_acknowledgments(self):
        g = self.g
        data = 0x02372000
        hidden, completed, acknowledged, sounds = [], [], [], []
        self.intercept('PokemonSprite_GetAttribute', lambda *_: hidden[-1] if hidden else 0)

        def set_hidden(*_):
            hidden.append(g.uc.reg_read(UC_ARM_REG_R2))

        self.intercept('PokemonSprite_SetAttribute', set_hidden)
        self.intercept('BattleController_EmitClearCommand', lambda *_: acknowledged.append(1))
        self.intercept('Heap_Free', lambda *_: 0)
        self.intercept('SysTask_Done', lambda *_: completed.append(1))
        self.intercept('DrawGauge', lambda *_: 0)
        self.intercept('Sound_PlayEffect', lambda *_: sounds.append('play'))
        self.intercept('Sound_StopEffect', lambda *_: sounds.append('stop'))

        for mode in (0, 4):
            self.battle(mode)
            g.uc.mem_write(data, bytes(0x58))
            g.put(data, g.sys)
            hidden.clear()
            acknowledged.clear()
            completed.clear()
            frames = 0
            while not completed and frames < 30:
                g.call('Task_FlickerBattler', 1, data)
                frames += 1
            fast = self.extra and not mode
            self.assertEqual(frames, 11 if fast else 17)
            self.assertEqual(hidden, [1, 0] * (2 if fast else 3) + [0])
            self.assertEqual(acknowledged, [1])

            # Even an instant one-point gain plays the native eight-frame sound cue.
            g.uc.mem_write(data, bytes(0x58))
            g.put(data + 12, g.sys)
            g.put(data + 0x3c, 12000)
            g.put(data + 0x40, 1)
            sounds.clear()
            completed.clear()
            acknowledged.clear()
            for tick in range(8):
                g.call('Task_UpdateExpGauge', 1, data)
                self.assertEqual(completed, [])
                self.assertEqual(sounds, ['play'] if tick < 7 else ['play', 'stop'])
            g.call('Task_UpdateExpGauge', 1, data)
            self.assertEqual(g.word(data + 0x38), 1)
            self.assertEqual((completed, acknowledged), ([1], [1]))

    def wait(self, name, frames, release_at=None):
        g = self.g
        g.put(g.ctx + 0xb4, 0)
        g.put(g.ctx + 0x2704, frames)
        for tick in range(frames + 2):
            if tick == release_at:
                g.call('BattleIO_DequeueVal', g.ctx, 0, 1, 7)
            g.call(name, g.sys, g.ctx)
            if g.word(g.ctx + 0xb4) == 2:
                return tick
        self.fail('Battle script did not advance')

    def test_controller_aware_script_waits(self):
        g = self.g
        tapped = [False]
        self.intercept('TouchScreen_Tapped', lambda *_: tapped[0])
        for mode, status in ((0, 0), (4, 0), (4, 16), (0, 16), (0, 32), (1024, 0)):
            self.battle(mode, status)
            fast = self.extra and not (mode or status)
            inc = 2 if mode == 4 and status != 16 else 1
            self.assertEqual(self.wait('BtlCmd_WaitButtonABTime', 30), 15 if fast else 30 // inc)
            self.assertEqual(self.wait('BtlCmd_WaitButtonABTime', 7), (7 + inc - 1) // inc)
            self.assertEqual(self.wait('BtlCmd_WaitTime', 96), 32 if fast else 96 // inc)
        self.battle()
        g.call('BattleIO_EnqueueVal', g.ctx, 0, 1, 7)
        self.assertEqual(self.wait('BtlCmd_WaitTime', 96, release_at=61), 61 if self.extra else 96)
        g.call('BattleIO_EnqueueVal', g.ctx, 0, 1, 7)
        self.assertEqual(self.wait('BtlCmd_WaitTime', 96), 96)
        self.assertFalse(g.call('BattleIO_QueueIsEmpty', g.ctx))
        g.call('BattleIO_DequeueVal', g.ctx, 0, 1, 7)
        tapped[0] = True
        self.assertEqual(self.wait('BtlCmd_WaitButtonABTime', 30), 0)
        self.battle(4)
        self.assertEqual(self.wait('BtlCmd_WaitButtonABTime', 30), 15)


if __name__ == '__main__':
    unittest.main()
