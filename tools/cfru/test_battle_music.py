"""Run Platinum's sound heap and SDAT loader. Usage: python tools/cfru/test_battle_music.py build-cfru"""
import struct
import unittest

from unicorn import UC_HOOK_CODE

from unicorn.arm_const import UC_ARM_REG_LR, UC_ARM_REG_PC, UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_SP

import test_species_data as native


class BattleMusic(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        native.Cartridge.setUpClass()
        cls.sdat = bytes(native.Cartridge.rom.getFileByName("data/sound/pl_sound_data.sdat"))

    def setUp(self):
        self.g = native.Cartridge()
        self.g.setUp()
        self.cpu = self.g.cpu
        self.pos = 0
        self.read_fails = False
        for name in ("NNS_SndInit", "SoundSystem_InitMic", "Sound_SetPlaybackMode", "DC_StoreRange", "OS_LockMutex", "OS_UnlockMutex"):
            self.g.hook(name, lambda *_: 0)
        for name in ("FS_ConvertPathToFileID", "FS_OpenFileFast"):
            self.g.hook(name, lambda *_: 1)
        self.g.hook("FS_SeekFile", self.seek)
        self.g.hook("FS_ReadFile", self.read)
        # Keep the SDK heap and its disposal callbacks active. Only hardware
        # communication, the microphone, cartridge I/O and OS locks are stubbed.
        for name in ("SND_GetCurrentCommandTag", "SNDi_GetFinishedCommandTag", "SND_FlushCommand", "SND_WaitForCommandProc",
                     "SND_InvalidateSeqData", "SND_InvalidateBankData", "SND_InvalidateWaveData"):
            self.g.hook(name, lambda *_: 1)
        addr = self.g.symbols["NNS_SndHeapCreate"]
        self.heap_sizes = []
        self.cpu.hook_add(UC_HOOK_CODE, lambda cpu, *_: self.heap_sizes.append(cpu.reg_read(UC_ARM_REG_R1)),
                          begin=addr, end=addr)
        # The sequence players own private heaps. The real setup below allocates
        # those, archive metadata, and the persistent sound effect group.
        self.run_native("NNSi_SndPlayerInit", arm=True)
        self.run_native("SoundSystem_Init", 0x02378000, 0x02378020)

    def run_native(self, name, *args, arm=False):
        stop = 0x023fff00
        for reg, v in zip(native.REGS, args):
            self.cpu.reg_write(reg, v)
        self.cpu.reg_write(UC_ARM_REG_SP, 0x023fb000)
        self.cpu.reg_write(UC_ARM_REG_LR, stop | 1)
        self.cpu.emu_start(self.g.symbols[name] | (0 if arm else 1), stop, count=1500000)
        self.assertEqual(self.cpu.reg_read(UC_ARM_REG_PC), stop, name)
        return self.cpu.reg_read(UC_ARM_REG_R0)

    def seek(self, file, pos, whence, unused):
        self.assertEqual(whence, 0)
        self.pos = pos
        return 1

    def read(self, file, dest, size, unused):
        if self.read_fails:
            return 0xffffffff  # FS_ReadFile returns -1 on a device error.
        data = self.sdat[self.pos:self.pos + size]
        self.cpu.mem_write(dest, data)
        self.pos += len(data)
        return len(data)

    def test_metadata_budget(self):
        def aligned(n):
            return (n + 31) & ~31

        info, fat = (struct.unpack_from('<II', self.sdat, o)[1] for o in (24, 32))
        # Stock Platinum's USA v1 SDAT has 37,056 bytes of INFO and 32,156 of FAT.
        delta = aligned(info) + aligned(fat) - aligned(37056) - aligned(32156)
        self.assertIn(delta, (0, 224))
        self.assertEqual(self.heap_sizes[0], 0xBBC00 + delta)

    def save_heap(self):
        self.run_native("SoundSystem_SaveHeapState", 0x02370000)
        return self.word(0x02370000)

    def word(self, addr):
        return int.from_bytes(self.cpu.mem_read(addr, 4), "little")

    def test_field_to_battle_music_and_victory_themes(self):
        # A battle keeps the previous field instrument bank, then loads the battle
        # sound effects before its BGM. Replicate that order, including the heap rewind.
        for field in (1086, 1021):  # Pokémon Center and Route 201
            initial = self.save_heap()
            self.assertEqual(self.run_native("SoundSystem_LoadSequenceEx", field, 2), 1)
            field_bank = self.save_heap()
            self.assertEqual(self.run_native("SoundSystem_LoadSoundGroup", 1), 1)
            self.assertEqual(self.run_native("SoundSystem_LoadSequenceEx", field, 4), 1)
            self.run_native("SoundSystem_LoadHeapState", field_bank)
            self.assertEqual(self.run_native("SoundSystem_LoadSoundGroup", 2), 1)
            battle = self.save_heap()
            for seq in (*range(1116, 1135), 1136, *range(1201, 1205)):
                self.run_native("SoundSystem_LoadHeapState", battle)
                self.assertEqual(self.run_native("SoundSystem_LoadSequence", seq), 1, (field, seq))
            self.run_native("SoundSystem_LoadHeapState", initial)

    def test_field_apps_and_cutscenes(self):
        initial = self.save_heap()
        self.assertEqual(self.run_native("SoundSystem_LoadSequenceEx", 1086, 2), 1)
        self.assertEqual(self.run_native("SoundSystem_LoadSoundGroup", 1), 1)
        self.assertEqual(self.run_native("SoundSystem_LoadSequenceEx", 1086, 4), 1)
        field = self.save_heap()
        for group in (3, 7, 10):  # Bag, party and Pokédex, each on top of field BGM
            self.run_native("SoundSystem_LoadHeapState", field)
            self.assertEqual(self.run_native("SoundSystem_LoadSoundGroup", group), 1, group)
        for group, seq in ((4, 1190), (11, 1135)):  # Distortion World, Super Contest
            self.run_native("SoundSystem_LoadHeapState", initial)
            self.assertEqual(self.run_native("SoundSystem_LoadSoundGroup", group), 1, group)
            self.assertEqual(self.run_native("SoundSystem_LoadSequence", seq), 1, seq)

    def prepare_cry_player(self):
        if "CfruCry_ResolveBank" not in self.g.symbols:
            self.skipTest("later Pokémon are only in the enhanced archive")
        self.run_native("Sound_Set2PokemonCriesAllowed", 1)
        banks = []
        self.g.hook("SND_PrepareSeq", lambda player, base, offset, bank: banks.append(bank))
        for name in ("SND_SetPlayerChannelPriority", "SND_SetTrackAllocatableChannel", "SND_SetTrackPitch", "SND_StopSeq"):
            self.g.hook(name, lambda *_: 0)
        return banks

    def test_all_412_cries_reach_arm7(self):
        banks = self.prepare_cry_player()
        handle = self.run_native("SoundSystem_GetSoundHandle", 1)
        for species in range(502, 914):
            self.assertEqual(self.run_native("Sound_PlayPokemonCry", species, 0), 1, species)
            wave = self.word(banks[-1] + 24)
            # Three voices use hardware ADPCM to fit the native player's 24,200
            # bytes, all other normal voices retain their donor PCM8.
            encoding = 2 if species in (898, 904, 913) else 0
            self.assertEqual(self.cpu.mem_read(wave + 64, 1), bytes([encoding]), species)
            self.run_native("NNS_SndPlayerStopSeq", handle, 0, arm=True)
        self.assertEqual(len(banks), 412)
        self.assertEqual(self.run_native("Sound_PlayPokemonCry", 913, 0), 1)
        self.assertEqual(self.run_native("Sound_Impl_PlayPokemonCryEcho", 898, 0, 0), 1)
        self.assertEqual(self.run_native("Sound_GetNumberOfPlayingSequencesForPlayer", 0), 2)

    def test_streamed_cry_lifetime_and_retry(self):
        banks = self.prepare_cry_player()
        fat = struct.unpack_from("<I", self.sdat, 32)[0]
        files = struct.unpack_from("<I", self.sdat, fat + 8)[0]
        directory = struct.unpack_from("<I", self.sdat, fat + 12 + 16 * (files - 1))[0]

        def expected(index):
            offset, size = struct.unpack_from("<II", self.sdat, directory + 8 * index)
            return self.sdat[offset + 76:offset + size]

        self.assertEqual(self.run_native("Sound_PlayPokemonCry", 502, 0), 1)
        self.assertEqual(self.run_native("Sound_Impl_PlayPokemonCryEcho", 503, 0, 0), 1)
        self.assertEqual(self.run_native("Sound_GetNumberOfPlayingSequencesForPlayer", 0), 2)
        self.assertEqual(len(set(banks)), 2)

        def check_voices():
            for i, bank in enumerate(banks):
                # SNDBankData.waveArcLink[0] belongs to this individual player.
                wave = self.word(bank + 24)
                self.assertEqual(self.cpu.mem_read(wave, 4), b"SWAR")
                pcm = expected(i)
                self.assertEqual(bytes(self.cpu.mem_read(wave + 76, len(pcm))), pcm)

        check_voices()
        self.read_fails = True
        self.assertEqual(self.run_native("CfruCry_ResolveBank", 1435), 1)
        self.assertEqual(self.run_native("CfruCry_ResolveBank", 1024), 495)
        self.read_fails = False
        # A failed directory read leaves the other slots and the replacement
        # cursor intact. Eventually replace both active logical slots.
        for bank, slot in ((1435, 497), (1027, 498), (1028, 495), (1029, 496)):
            self.assertEqual(self.run_native("CfruCry_ResolveBank", bank), slot)
            self.assertEqual(self.run_native("SoundSystem_LoadWaveArc", slot), 1)
            info = self.run_native("NNS_SndArcGetWaveArcInfo", slot, arm=True)
            wave = self.run_native("NNS_SndArcGetFileAddress", self.word(info), arm=True)
            pcm = expected(bank - 1024)
            self.assertEqual(bytes(self.cpu.mem_read(wave + 76, len(pcm))), pcm)
        check_voices()


if __name__ == '__main__':
    unittest.main()
