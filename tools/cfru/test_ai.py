"""Exercise Platinum's native trainer AI overlay against the expanded battle engine."""
import struct
import unittest
from pathlib import Path

from unicorn import UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_LR, UC_ARM_REG_PC, UC_ARM_REG_R0

import test_battle as battle


class TrainerAI(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        battle.BattleROM.setUpClass()
        runner = battle.BattleROM
        index = runner.syms['SDK_OVERLAY_trainer_ai_ID']
        overlay = runner.game.loadArm9Overlays([index])[index]
        runner.uc.mem_write(overlay.ramAddress, bytes(overlay.data))

    def setUp(self):
        self.arm = battle.BattleROM()
        self.arm.setUp()
        self.hooks = []
        self.ctx = self.arm.ctx
        self.sys = self.arm.sys

    def tearDown(self):
        for handle in self.hooks:
            self.arm.uc.hook_del(handle)

    def watch(self, name, handler):
        address = self.arm.syms[name] & ~1
        self.hooks.append(self.arm.uc.hook_add(UC_HOOK_CODE, handler, begin=address, end=address))

    def test_single_and_double_target_scoring(self):
        # PP/disable handling belongs to the battle input engine. Here all four slots are eligible.
        def valid_moves(cpu, *_):
            cpu.reg_write(UC_ARM_REG_R0, 0)
            cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))

        targets = []
        cpu = self.arm.uc
        self.watch('BattleSystem_CheckInvalidMoves', valid_moves)
        self.watch('Cfru_AIScoreMoves', lambda *_: targets.append(cpu.mem_read(self.ctx + 0x3D0, 1)[0]))
        moves = Path('generated/moves.txt').read_text().splitlines()
        abilities = Path('generated/abilities.txt').read_text().splitlines()
        lightning_rod = abilities.index('ABILITY_LIGHTNING_ROD')
        for target in (1, 3):
            mon = self.ctx + 0x2D40 + 0xC0 * target
            self.arm.put(mon + 0x4c, 100)
        self.arm.put(self.ctx + 0x2D40, 25, 2)
        self.arm.put(self.ctx + 0x2D40 + 0xC0 + 0x27, lightning_rod, 1)
        self.arm.put(self.ctx + 0x390 + 1, lightning_rod, 1)
        self.arm.uc.mem_write(self.ctx + 0x2D40 + 12, struct.pack('<4H', moves.index('MOVE_DARK_VOID'), moves.index('MOVE_THUNDERBOLT'), 33, 0))
        for count, target in ((2, 1), (4, 3)):
            self.arm.put(self.sys + 0x44, count)
            self.arm.put(self.ctx + 0x3D0, target, 1)
            self.arm.call('TrainerAI_Init', self.sys, self.ctx, 0, 15)
            scores = list(cpu.mem_read(self.ctx + 0x358, 3))
            self.assertEqual(scores, [0, 0 if target == 1 else 100, 100])
        self.assertEqual(targets, [1, 3])

    def test_ai_honors_ghost_escape_and_trapping(self):
        mon = self.ctx + 0x2D40
        self.arm.put(mon + 0x70, 0x04000000)
        self.assertTrue(self.arm.call('Cfru_SwitchBlocked', self.sys, self.ctx, 0))
        self.arm.put(mon + 0x24, 7, 1)  # Ghost type
        self.assertFalse(self.arm.call('Cfru_SwitchBlocked', self.sys, self.ctx, 0))


if __name__ == '__main__':
    unittest.main()
