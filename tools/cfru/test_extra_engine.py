"""Compare native Extra Enhanced and standard field processing.

Run: python tools/cfru/test_extra_engine.py [build-extra-enhanced] [build-cfru]
The compiled ARM code owns party encryption, follower art, eligibility, movement
gates and trainer selection. Hooks replace tile/map event input and field tasks.
"""

from collections import Counter
import struct
import sys
import unittest

from unicorn import UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_SP

args = sys.argv[1:]
builds = [a for a in args if not a.startswith("-")]
sys.argv[1:] = [a for a in args if a.startswith("-")]
import test_species_data as native

EXTRA, STANDARD = (builds + ["build-extra-enhanced", "build-cfru"][len(builds) :])[:2]
FIELD, INPUT, PARTY, AVATAR, MANAGER, LOCATION = (0x02360000 + i * 0x2000 for i in range(6))
OBJECT = LOCATION + 0x2000


def cartridge(build):
    class Game(native.Cartridge):
        pass

    previous = native.BUILD
    try:
        native.BUILD = native.ROOT / build
        Game.setUpClass()
    finally:
        native.BUILD = previous
    return Game


class FieldFrame:
    def __init__(self, game):
        self.game = game()
        self.game.setUp()
        self.game.mount_species()
        self.cpu = self.game.cpu
        overlay = game.rom.loadArm9Overlays([5])[5]
        self.cpu.mem_write(overlay.ramAddress, bytes(overlay.data))
        for offset, value in ((0x0C, FIELD), (0x1C, LOCATION), (0x38, MANAGER), (0x3C, AVATAR)):
            self.cpu.mem_write(FIELD + offset, struct.pack("<I", value))
        self.game.call("Party_Init", PARTY)
        self.state = {
            "power": 0,
            "dir": -1,
            "start": 0,
            "surface": 0,
            "tile": 0,
            "forced": 0,
            "story": 0,
            "enabled": 0,
            "seen": 0,
            "double": 0,
            "exists": 0,
            "gfx": 0,
            "cliff": 0,
        }
        self.calls = Counter()
        self.approaches = []
        self.created = []
        self.deleted = []
        # Use native routine entries as the performance counters; these hooks do not bypass the code.
        for name in (
            "Party_HasMonWithMove",
            "Party_HasTwoAliveMons",
            "Pokemon_GetValue",
            "Pokemon_DecryptData",
        ):
            addr = game.symbols[name] & ~1

            def count(cpu, addr, size, data):
                self.calls[data] += 1

            self.cpu.hook_add(UC_HOOK_CODE, count, name, begin=addr, end=addr)
        self.stub("SaveData_GetParty", PARTY)
        self.stub("CfruVisual_SyncPartner", 0)
        self.stub("CfruVisual_TravelTrainer", "story")
        self.stub("SaveData_GetVarsFlags", FIELD)
        for n in (
            "FieldSystem_RunInitScript",
            "PersistedMapFeatures_IsCurrentDynamicMap",
            "SystemFlag_HandleStrengthActive",
            "MapObjMan_GetLocalMapObjByMovementType",
            "SystemFlag_CheckHasPartner",
            "SystemFlag_CheckSafariGameActive",
            "SystemFlag_CheckInPalPark",
            "CfruField_Partner",
            "PlayerAvatar_ClearMoveState",
            "MapObjectMan_PauseAllMovement",
            "ov5_021E032C",
            "FieldSystem_TryGetStuckInDeepMud",
            "PlayerAvatar_TryFace",
            "ScriptManager_Set",
            "PlayerAvatar_GetXPos",
            "PlayerAvatar_GetZPos",
            "PlayerAvatar_XPosPrev",
            "PlayerAvatar_ZPosPrev",
            "MapObject_GetX",
            "MapObject_GetZ",
            "MapObject_GetPosY",
            "PlayerAvatar_GetFacingDir",
            "MapObject_SetStatusFlagOn",
        ):
            self.stub(n, 0)
        self.stub("PlayerAvatar_CalcFaceDirection", "dir")
        self.stub("PlayerAvatar_CheckStartMove", "start")
        self.stub("PlayerAvatar_GetMoveStateFromPlayerAvatarState", "power")
        self.stub("PlayerAvatar_CheckForcedMovement", "forced")
        self.stub("PlayerAvatar_GetPlayerState", "surface")
        self.stub("PlayerAvatar_GetTileBehaviorFromDir", "tile")
        self.stub("TileBehavior_IsWaterfall", "cliff")
        self.stub("PlayerAvatar_GetMapObject", OBJECT)
        self.stub("LocalMapObj_IsAnimationSet", 0)
        self.stub("CfruField_FollowingEnabled", "enabled")
        self.stub("MapObjMan_LocalMapObjByIndex", "exists")
        self.stub("MapObject_GetLocalID", 0xEC)
        self.stub("MapObject_GetScript", 2059)
        self.stub("MapObject_GetGraphicsID", "gfx")
        self.game.hook("MapObject_GetMapHeaderID", lambda *_: self.mapid)
        self.game.hook(
            "MapObject_Delete", lambda obj, *_: self.deleted.append(obj) or self.state.update(exists=0)
        )

        def create(man, event, mapid, _):
            (gfx,) = struct.unpack("<H", self.cpu.mem_read(event + 2, 2))
            self.created.append((gfx, mapid))
            self.state.update(exists=OBJECT, gfx=gfx)
            return OBJECT

        self.game.hook("MapObjectMan_AddMapObjectFromHeader", create)
        self.game.hook("ov5_021E097C", lambda *_: self.calls.update(["waterfall_task"]))
        self.stub("FindTrainerPartner", OBJECT)
        self.stub("ApproachingTrainer_Init", 0)

        def trainer(field, manager, avatar, known):
            if self.state["seen"] <= bool(known):
                return 0
            (dest,) = struct.unpack("<I", self.cpu.mem_read(self.cpu.reg_read(UC_ARM_REG_SP), 4))
            self.cpu.mem_write(
                dest, struct.pack("<6I", 2, 1, 1, 1, self.state["double"], OBJECT + (4 if known else 0))
            )
            return 1

        self.game.hook("FindUndefeatedTrainerInSight", trainer)

        def approach(field, obj, dist, direction):
            _, _, how, number = struct.unpack("<4I", self.cpu.mem_read(self.cpu.reg_read(UC_ARM_REG_SP), 16))
            self.approaches.append((how, number))

        self.game.hook("ScriptManager_SetApproachingTrainer", approach)
        self.change_map("TWINLEAF_TOWN")

    def stub(self, name, value):
        def result(*args):
            return (self.state[value] if isinstance(value, str) else value) & 0xFFFFFFFF

        self.game.hook(name, result)

    def change_map(self, name):
        self.mapid = (
            (native.ROOT / "generated/map_headers.txt").read_text().splitlines().index("MAP_HEADER_" + name)
        )
        self.cpu.mem_write(LOCATION, struct.pack("<I", self.mapid))

    def party(self, slots):
        self.game.call("Party_Init", PARTY)
        for species, hp, egg, move, form, ot in slots:
            mon = self.game.new_mon(species, form)
            for name, val in (("HP", hp), ("IS_EGG", egg), ("MOVE4", move), ("OT_ID", ot)):
                self.game.set_mon(mon, "MON_DATA_" + name, val)
            self.game.call("Party_AddPokemon", PARTY, mon)

    def process(self, **state):
        self.state.update(state)
        self.calls.clear()
        self.approaches.clear()
        self.created.clear()
        self.deleted.clear()
        result = self.game.call("FieldInput_Process", INPUT, FIELD)
        return result, tuple(self.approaches), self.calls["waterfall_task"]

    def follow(self):
        self.calls.clear()
        self.created.clear()
        self.deleted.clear()
        self.game.call("CfruFollower_Sync", FIELD)
        return self.created[:], self.deleted[:], self.state["gfx"]


class ExtraEngine(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.profiles = [cartridge(STANDARD), cartridge(EXTRA)]

    def setUp(self):
        self.base, self.extra = [FieldFrame(game) for game in self.profiles]
        self.frames = (self.base, self.extra)

    def test_idle_party_scan_counts_and_state(self):
        party = [(25 + i, 11, 0, 33, 0, 1234) for i in range(6)]
        for frame in self.frames:
            frame.party(party)
        instruction_counts = []
        for frame in self.frames:
            measured = [0]

            def count_instruction(cpu, address, size, data):
                data[0] += 1

            hook = frame.cpu.hook_add(UC_HOOK_CODE, count_instruction, measured)
            data = bytes(frame.cpu.mem_read(PARTY, 8 + 6 * 236))
            self.assertEqual(frame.process(), (0, (), 0))
            frame.cpu.hook_del(hook)
            instruction_counts.append(measured[0])
            self.assertEqual(bytes(frame.cpu.mem_read(PARTY, len(data))), data)
        self.assertLess(instruction_counts[1], instruction_counts[0])
        print(
            f"Idle field input: {instruction_counts[0]:,} -> {instruction_counts[1]:,} executed ARM9 instructions in the fixture"
        )
        for frame, counts in zip(self.frames, [(1, 1, 42), (0, 0, 0)]):
            self.assertEqual(
                tuple(
                    frame.calls[name]
                    for name in ("Party_HasMonWithMove", "Party_HasTwoAliveMons", "Pokemon_GetValue")
                ),
                counts,
            )
        print(
            f"Idle six-member party: {self.base.calls['Pokemon_DecryptData']} -> {self.extra.calls['Pokemon_DecryptData']} native decryption calls"
        )

    def test_direction_surf_tile_and_party_changes(self):
        for frame in self.frames:
            frame.party([(54, 0, 0, 127, 0, 10), (55, 7, 1, 127, 0, 10)])
        for case in [
            dict(dir=d, start=1, power=1, surface=2, cliff=1, forced=0) for d in (-1, 0, 1, 2, 3)
        ] + [
            dict(dir=1, surface=0),
            dict(surface=2, cliff=0),
            dict(cliff=1, power=0),
            dict(power=1, start=0),
            dict(start=1, forced=1),
        ]:
            expected = self.base.process(**case)
            self.assertEqual(self.extra.process(**case), expected)
            active = (
                self.extra.state["dir"] == 1
                and self.extra.state["start"]
                and self.extra.state["power"] == 1
                and self.extra.state["surface"] == 2
                and self.extra.state["cliff"]
                and not self.extra.state["forced"]
            )
            self.assertEqual(expected[2], int(bool(active)))
            self.assertEqual(self.extra.calls["Party_HasMonWithMove"], int(bool(active)))
        for frame in self.frames:
            frame.party([(54, 10, 1, 127, 0, 10), (55, 7, 0, 33, 0, 10)])
            self.assertEqual(frame.process(dir=1, start=1, power=1, cliff=1, surface=2, forced=0), (0, (), 0))

    def test_trainer_and_partner_order(self):
        for second_alive in (0, 1):
            for frame in self.frames:
                frame.party([(25, 3, 0, 0, 0, 0), (25, second_alive, 0, 0, 0, 0)])
            for seen in (0, 1, 2):
                for double in (0, 1):
                    for story in (0, 1):
                        a = self.base.process(seen=seen, double=double, story=story)
                        b = self.extra.process(seen=seen, double=double, story=story)
                        self.assertEqual(a, b, (seen, double, story, second_alive))
                        self.assertEqual(
                            self.extra.calls["Party_HasTwoAliveMons"], int(bool(seen and not story))
                        )

    def test_first_slot_follower_and_locked_party(self):
        for frame in self.frames:
            frame.party([(387, 13, 0, 0, 0, 12)])
            frame.state["enabled"] = 1
            frame.follow()
        self.assertEqual(self.base.follow(), self.extra.follow())
        self.assertEqual([frame.calls["Pokemon_DecryptData"] for frame in self.frames], [4, 2])
        for frame in self.frames:
            mon = frame.game.call("Party_GetPokemonBySlotIndex", PARTY, 0)
            lock = frame.game.call("Pokemon_EnterDecryptionContext", mon)
            original = bytes(frame.cpu.mem_read(mon, 236))
            frame.follow()
            self.assertEqual(frame.calls["Pokemon_DecryptData"], 0)
            self.assertEqual(bytes(frame.cpu.mem_read(mon, 236)), original)
            frame.game.call("Pokemon_ExitDecryptionContext", mon, lock)
            frame.game.set_mon(mon, "MON_DATA_HP", 0)
            frame.follow()
            self.assertEqual((len(frame.deleted), len(frame.created)), (1, 0))

    def test_follower_two_lead_contexts_and_map_skips(self):
        for frame in self.frames:
            frame.party([(25, 0, 0, 0, 0, 1), (387, 8, 1, 0, 0, 1), (913, 8, 0, 0, 1, 0)])
            frame.state["enabled"] = 1
        self.assertEqual(self.base.follow(), self.extra.follow())
        self.assertEqual(len(self.extra.created), 1)
        # Repeated warm frame uses cached art but still detects a changed lead.
        self.assertEqual(self.base.follow(), self.extra.follow())
        self.assertEqual(tuple(frame.calls["Pokemon_DecryptData"] for frame in self.frames), (8, 6))
        for frame in self.frames:
            lead = frame.game.call("Party_GetPokemonBySlotIndex", PARTY, 2)
            frame.game.set_mon(lead, "MON_DATA_FORM", 0)
            frame.game.set_mon(lead, "MON_DATA_OT_ID", 1234)
        self.assertEqual(self.base.follow(), self.extra.follow())
        self.assertEqual(len(self.extra.created), 1)
        for mapname in ("UNDERGROUND", "DISTORTION_WORLD_1F", "TWINLEAF_TOWN"):
            for frame in self.frames:
                frame.change_map(mapname)
            self.assertEqual(self.base.follow(), self.extra.follow())
            self.assertEqual(len(self.extra.created), int(mapname == "TWINLEAF_TOWN"))
            if mapname != "TWINLEAF_TOWN":
                self.assertEqual(self.extra.calls["Pokemon_DecryptData"], 0)


if __name__ == "__main__":
    unittest.main()
