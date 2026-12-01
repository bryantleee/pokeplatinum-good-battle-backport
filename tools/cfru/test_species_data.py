"""Verify the packed Platinum cartridge and run its native data accessors in Unicorn.

Usage: python tools/cfru/test_species_data.py [build-cfru]
Requires ndspy, unicorn, and arm-none-eabi-nm.
"""
import json
from pathlib import Path
import struct
import subprocess
import sys
import unittest
from zipfile import ZipFile

from ndspy import lz10, rom
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3, UC_ARM_REG_PC, UC_ARM_REG_LR, UC_ARM_REG_SP

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'res/cfru_data'))
from archive import members, unbundle

REGS = (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)
BUILD = ROOT / (sys.argv.pop(1) if len(sys.argv)>1 and not sys.argv[1].startswith('-') else 'build-cfru')


class Cartridge(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.rom = rom.NintendoDSRom.fromFile(BUILD/'pokeplatinum.us.nds')
        cls.catalog = ZipFile(ROOT/'res/cfru_data/catalog.zip')
        symbols = subprocess.check_output(['arm-none-eabi-nm',BUILD/'main.nef'],text=True)
        cls.symbols = {v[2]:int(v[0],16) for line in symbols.splitlines() if len(v:=line.split())==3}
        cls.paths = dict(line.split(',') for line in (ROOT/'platinum.us/filesys.csv').read_text().splitlines() if ',' in line)
        cls.msg = [r.partition(' #')[0] for r in (ROOT/'generated/text_banks.txt').read_text().splitlines()]
        cls.params = [r.partition(' #')[0] for r in (ROOT/'generated/pokemon_data_params.txt').read_text().splitlines()]

    def setUp(self):
        self.cpu = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        self.cpu.mem_map(0x02000000,0x400000)
        self.cpu.mem_write(self.rom.arm9RamAddress,bytes(self.rom.arm9))

    def hook(self, name, handler):
        addr=self.symbols[name] & ~1
        def f(cpu,*_):
            args=[cpu.reg_read(r) for r in REGS]
            cpu.reg_write(UC_ARM_REG_R0,handler(*args) or 0)
            cpu.reg_write(UC_ARM_REG_PC,cpu.reg_read(UC_ARM_REG_LR))
        self.cpu.hook_add(UC_HOOK_CODE,f,begin=addr,end=addr)

    def call(self,name,*args):
        stop,sp=0x023ffff0,0x023fa000
        for reg,v in zip(REGS,args): self.cpu.reg_write(reg,v)
        if len(args)>4: self.cpu.mem_write(sp,struct.pack('<'+'I'*(len(args)-4),*args[4:]))
        self.cpu.reg_write(UC_ARM_REG_SP,sp)
        self.cpu.reg_write(UC_ARM_REG_LR,stop|1)
        self.cpu.emu_start(self.symbols[name]|1,stop,count=350000)
        self.assertEqual(self.cpu.reg_read(UC_ARM_REG_PC),stop,name)
        return self.cpu.reg_read(UC_ARM_REG_R0)

    def files(self,name):
        return members(self.rom.getFileByName(self.paths['res/'+name][1:]))[0]

    def test_species_personal_learnsets(self):
        personal=self.files('pokemon/pl_personal.narc')
        levels=self.files('pokemon/wotbl.narc')
        self.assertEqual(len(personal),1115)
        self.assertEqual(len(levels),1115)
        for n in (501,502,503,913,914,1108,1109,1114):
            self.assertEqual(len(personal[n]),44)
            learn=[i[0] for i in struct.iter_unpack('<I',levels[n])]
            self.assertTrue(0xffff in learn)
            self.assertLessEqual(learn.index(0xffff),50)
        self.assertEqual(personal[503][:6],bytes((45,45,55,63,45,55)))
        self.assertEqual(self.call('Cfru_PersonalIndex',492,1),1109)
        self.assertEqual(self.call('Cfru_PersonalIndex',479,5),1114)
        self.assertEqual(tuple(personal[1110][6:8]),(13,10))
        self.assertEqual(tuple(personal[1114][6:8]),(13,12))
        self.assertEqual(self.call('Cfru_PersonalIndex',487,1),501)
        self.assertTrue(914 <= self.call('Cfru_PersonalIndex',913,1) < 1109)

    def test_graphics_all_base_and_form_palettes_and_sheets(self):
        for name,count,first,stride in [('sprites',412,6*502,6),('forms',306,253,4)]:
            files=self.files('pokemon/pl_'+('pokegra' if name=='sprites' else 'otherpoke')+'.narc')
            self.assertEqual(len(files),first+stride*count)
            sheets=unbundle(self.catalog.read(name))
            seed=0xa5b3
            stream=bytearray()
            for _ in range(3200):
                stream+=struct.pack('<H',seed&65535)
                seed=(seed*0x41c64e6d+0x6073)&0xffffffff
            for j,sheet in enumerate(sheets):
                dest=first+stride*j
                for i,sub in enumerate((0,2) if name=='sprites' else (0,1)):
                    pixels=files[dest+sub][48:]
                    self.assertEqual(bytes(x^y for x,y in zip(stream,pixels)),sheet[i*6400:(i+1)*6400])
                self.assertEqual(files[dest+stride-2][40:72],sheet[12800:12832])
                self.assertEqual(files[dest+stride-1][40:72],sheet[12832:12864])
        for name,expected in [('pl_poke_icon',1154),('pokefoot',917)]: self.assertEqual(len(self.files('pokemon/'+name+'.narc')),expected)
        self.assertEqual(self.call('PokeIconSpriteIndex',913,0,0),958)
        self.assertGreaterEqual(self.call('PokeIconSpriteIndex',913,0,1),959)
        template=0x02384000
        for shiny in (0,1):
            self.call('BuildPokemonSpriteTemplate',template,913,1,2,shiny,1,0x1234)
            _,character,palette=struct.unpack('<3H',self.cpu.mem_read(template,6))
            self.assertEqual(palette-character,1+shiny)

    def test_all_modern_move_ids_scripts_and_native_tables(self):
        data=self.files('moves/move_data.narc')
        self.assertEqual(len(data),1256)
        raw=unbundle(self.catalog.read('move'))
        self.assertEqual(data[768:],raw[300:])
        self.assertEqual(len(self.files('moves/anim_scripts.narc')),1256)
        scripts=self.files('battle/scripts/waza_seq.narc')
        self.assertEqual(len(scripts),1256)
        self.assertEqual(scripts[768:],unbundle(self.catalog.read('script'))[267:])
        for i in (768,1066,1100,1172,1255): self.assertGreater(data[i][6],0)

    def test_fairy_and_ball_presentation_members(self):
        summary=self.files('graphics/pokemon_summary_screen/pl_pst_gra.narc')
        self.assertEqual(len(summary),159)
        icons=self.files('items/item_icon.narc')
        for i,item in enumerate((*range(565,575),700)):
            self.assertTrue(any(summary[137+2*i][48:]))
            self.assertEqual(summary[138+2*i],icons[712+2*(item-468)])
        glyphs=self.files('graphics/pokedex/zukan.narc')
        self.assertEqual(struct.unpack_from('<H',lz10.decompress(glyphs[88]),24)[0],19)
        self.assertEqual(struct.unpack_from('<H',lz10.decompress(glyphs[89]),24)[0],19)
        self.assertEqual(len(lz10.decompress(glyphs[90])),9520)
        icons=self.files('graphics/battle/sprites.narc')
        self.assertEqual(len(icons),344)
        self.assertEqual(icons[343],self.catalog.read('fairyicon'))
        self.assertEqual(self.call('TypeIcon_GetChar',23),343)
        self.assertEqual(self.call('TypeIcon_GetPltt',23),1)
        self.assertEqual(self.call('GetDexNumber',1,913),905)

    def test_item_lookup_bag_machines_and_identity(self):
        items=self.files('items/pl_item_data.narc')
        self.assertEqual(len(items),687)
        self.assertEqual(len(self.files('items/item_icon.narc')),1193)
        self.assertEqual(len(self.files('items/nuts_data.narc')),67)
        for slot,item in enumerate(range(701,709)):
            self.assertEqual(self.call('Item_TMHMNumber',item),100+slot)
            self.assertTrue(768 <= self.call('Item_MoveForTMHM',item) <=1066)
            self.assertEqual(self.call('Item_FileID',item,0),len(items)-8+slot)
        for slot,item in enumerate((659,660,661),64):
            self.assertTrue(self.call('Item_IsBerry',item))
            self.assertEqual(self.call('Item_BerryNumber',item),slot)
            self.assertEqual(self.call('Item_ForBerryNumber',slot),item)
        self.assertEqual(self.call('Cfru_BallGraphic',700),2)
        self.assertEqual(self.call('Cfru_MemoryType',603),23)

    def mount_species(self):
        # The ARM9 normally issues asynchronous card reads and allocations through the SDK.
        # Serve exactly the packed records it selects, while running the complete mon access path.
        personal=self.files('pokemon/pl_personal.narc')
        levels=self.files('pokemon/wotbl.narc')
        evo=self.files('pokemon/evo.narc')
        enums=(ROOT/'include/constants/narc.h').read_text()
        import re
        table=re.findall(r'^\s*(NARC_INDEX_[A-Z_0-9]+)\s*(?:= 0)?\s*,',enums,re.M)
        lookup={table.index('NARC_INDEX_POKETOOL__PERSONAL__'+name):records
                for name,records in [('PL_PERSONAL',personal),('WOTBL',levels),('EVO',evo)]}
        def read(dest,arc,idx,_):
            self.cpu.mem_write(dest,bytes(lookup[arc][idx]))
        self.hook('NARC_ReadWholeMemberByIndexPair',read)
        heap=[0x02390000]
        def alloc(_,size,*args):
            slot=heap[0]; heap[0]+=(size+3)&~3;return slot
        self.hook('Heap_Alloc',alloc)
        self.hook('Heap_Free',lambda *_:0)
        return personal

    def new_mon(self,species,form=0):
        mon=0x02381000
        self.call('Pokemon_Init',mon)
        self.set_mon(mon,'MON_DATA_SPECIES',species)
        self.set_mon(mon,'MON_DATA_FORM',form)
        return mon

    def set_mon(self,mon,field,value):
        self.cpu.mem_write(0x02387000,struct.pack('<I',value))
        self.call('Pokemon_SetValue',mon,self.params.index(field),0x02387000)

    def mon_field(self,mon,field):
        return self.call('Pokemon_GetValue',mon,self.params.index(field),0)

    def test_actual_encrypted_medicine_and_extended_capture_ball(self):
        self.mount_species()
        mon=self.new_mon(3)
        self.assertTrue(self.call('Cfru_UseMaxPowder',mon,0))
        self.assertTrue(self.call('Cfru_UseMaxPowder',mon,1))
        self.assertTrue(self.call('Cfru_UseAbilityMedicine',mon,631,1))
        hidden=self.mon_field(mon,'MON_DATA_ABILITY')
        self.assertEqual(hidden,self.call('Cfru_HiddenAbility',3,0))
        self.assertFalse(self.call('Cfru_UseAbilityMedicine',mon,631,1))
        self.hook('UpdateBoxMonStatusAndTrainerInfo',lambda *_:0)
        self.call('Pokemon_UpdateAfterCatch',mon,0,570,321,9,0)
        self.assertEqual(self.call('Cfru_StoredBall',mon),570)
        self.assertEqual(self.mon_field(mon,'MON_DATA_MET_TERRAIN'),9)
        self.assertEqual(self.mon_field(mon,'MON_DATA_POKEBALL'),self.call('Cfru_BallGraphic',570))
        self.assertEqual(self.mon_field(mon,'MON_DATA_ABILITY'),hidden)

    def test_evolution_preview_and_result_forms(self):
        self.mount_species()
        self.hook('Item_LoadParam',lambda *_:0)
        mon=self.new_mon(156)
        # Hisui Rock is defined next to Black Augurite and Peat Block.
        syms=(ROOT/'include/constants/cfru_data.h').read_text().splitlines()
        rock=int(next(i for i in syms if i.startswith('#define ITEM_HISUI_ROCK ')).split()[2])
        target=self.call('Pokemon_GetEvolutionTargetSpecies',0,mon,3,rock,0)
        self.assertEqual(target,157)
        self.set_mon(mon,'MON_DATA_SPECIES',target)
        self.assertEqual(self.mon_field(mon,'MON_DATA_FORM'),1)
        self.assertEqual(self.call('Cfru_EvolutionForm',52,2,871),0)
        self.assertEqual(self.call('CanPokemonFormLearnTM',479,1,100),
                         bool(self.mount_form_tm_word(479,1)&(1<<4)))

    def mount_form_tm_word(self,species,form):
        data=self.files('pokemon/pl_personal.narc')[self.call('Cfru_PersonalIndex',species,form)]
        return struct.unpack_from('<I',data,40)[0]

    def test_daycare_power_item_destiny_knot_and_both_everstones(self):
        overlay=self.rom.loadArm9Overlays([5])[5]
        self.cpu.mem_write(overlay.ramAddress,bytes(overlay.data))
        daycare,egg=0x02380000,0x02381000
        values=(ROOT/'generated/items.txt').read_text().splitlines()
        parents=[self.call('DaycareMon_GetBoxMon', self.call('Daycare_GetDaycareMon',daycare,i)) for i in range(2)]
        def box_set(mon,field,value):
            self.cpu.mem_write(0x02387000,struct.pack('<I',value))
            self.call('BoxPokemon_SetValue',mon,self.params.index(field),0x02387000)
        self.call('Pokemon_Init',egg)
        for i,mon in enumerate(parents):
            self.call('BoxPokemon_Init',mon)
            box_set(mon,'MON_DATA_HELD_ITEM',values.index('ITEM_POWER_BRACER' if i else 'ITEM_DESTINY_KNOT'))
            for kind in ('HP','ATK','DEF','SPEED','SPATK','SPDEF'):
                box_set(mon,'MON_DATA_'+kind+'_IV',31-i)
        self.hook('LCRNG_Next',lambda *_:0)
        self.call('Cfru_InheritIVs',egg,daycare)
        stats=[self.mon_field(egg,'MON_DATA_'+kind+'_IV') for kind in ('HP','ATK','DEF','SPEED','SPATK','SPDEF')]
        self.assertEqual(stats[1],30)
        self.assertEqual(sum(stat > 0 for stat in stats),5)
        for mon in parents: box_set(mon,'MON_DATA_HELD_ITEM',values.index('ITEM_EVERSTONE'))
        self.assertEqual(self.call('Cfru_EverstoneParent',daycare),0)

    def test_compiled_text_banks(self):
        banks=self.files('text/pl_msg.narc')
        checks={'ABILITY_NAMES':304,'ABILITY_DESCRIPTIONS':304,'POKEMON_TYPE_NAMES':24,'BERRY_NAMES':67,'BERRY_DESCRIPTIONS':67,
                'MOVE_NAMES':1256,'MOVE_DESCRIPTIONS':1256,'ITEM_NAMES':709,'ITEM_DESCRIPTIONS':709,'SPECIES_NAME':914}
        for bank,n in checks.items():
            self.assertEqual(struct.unpack_from('<H',banks[self.msg.index('TEXT_BANK_'+bank)])[0],n,bank)

    def test_ability_alias_and_capture_persistence(self):
        self.assertTrue(self.call('Cfru_HasExpandedSpecies',913))
        self.assertFalse(self.call('Cfru_HasExpandedSpecies',501))
        alias=self.call('Cfru_AbilityStorageByte',256)
        self.assertNotEqual(alias,0)
        self.assertEqual(self.call('Cfru_AbilityMessage',823,alias,0),256)
        pokedex,mon,extension=0x02380000,0x02381000,0x02382000
        self.call('Pokedex_Init',pokedex)
        current=[913]
        fields={'MON_DATA_SPECIES':lambda:current[0],'MON_DATA_LANGUAGE':lambda:2}
        self.hook('Pokemon_GetValue',lambda _,param,*a:fields.get(self.params[param],lambda:0)())
        self.hook('Pokemon_GetGender',lambda *a:1)
        self.hook('Cfru_ExpandedPokedex',lambda *a:extension)
        self.hook('SaveData_SetFullSaveRequired',lambda *a:0)
        for species in (502,913):
            current[0]=species
            self.assertFalse(self.call('Pokedex_HasCaughtSpecies',pokedex,species))
            self.call('Pokedex_Capture',pokedex,mon)
            self.assertTrue(self.call('Pokedex_HasCaughtSpecies',pokedex,species))
            self.assertTrue(self.call('Pokedex_HasSeenSpecies',pokedex,species))
        self.assertFalse(self.call('Pokedex_HasCaughtSpecies',pokedex,912))
        self.assertEqual(self.call('Pokedex_CountCaught_National',pokedex),2)


if __name__=='__main__':
    unittest.main()
