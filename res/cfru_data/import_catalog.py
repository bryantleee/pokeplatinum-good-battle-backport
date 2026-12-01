"""Refresh only CFRU additions from a built Diamond port at b721fc013."""
import csv
import json
import re
import struct
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
from archive import members, bundle
from import_constants import import_constants

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
PIN = "b721fc013"


def main(d):
    subprocess.run(["git","-C",d,"diff","--quiet",PIN,"--","include/constants","files/poketool",
                    "backport/mega","backport/species","backport/new_moves.json","backport/moves.csv",
                    "backport/animations","backport/battle_items.inc","backport/machines.inc"], check=True)
    import os
    os.environ["DIAMOND_BACKPORT"] = str(d)
    sys.path.insert(0, str(ROOT/"tools/cfru"))
    import translate_battle_scripts as vm

    def translate(raw):
        words = list(struct.unpack("<"+"i"*(len(raw)//4), raw))
        cursor = 0
        while cursor < len(words):
            op = words[cursor]
            _, args, _ = vm.cmds[op]
            if op in (18,19,21,22):
                tag = words[cursor+2]
                args = args[:2+(tag>0)+(tag>8)+(tag>30)+(tag>51)+2*(tag>59)]
            if op >= 218:
                words[cursor] = op+4
            cursor += 1
            for arg in args:
                value = words[cursor]
                if arg == 'subscript' and value >= 293:
                    words[cursor] = value+4
                elif arg == 'msg_id':
                    words[cursor] = vm.message(value)
                    if value < 1260 and words[cursor] >= 1510:
                        print('Move script needs stock battle text',value,'at',words[cursor])
                cursor += 1
        return struct.pack("<"+"i"*len(words), *words)
    import_constants(d)
    built = d / "build/diamond.us.cfru"
    vanilla = d / "files"
    def table(name, original=False):
        return members(((vanilla if original else built / "files") / name).read_bytes())[0]
    def texts(bank):
        rows = ET.parse(built / f"messages/{bank:04}.gmm").getroot().findall("row")
        return [(row.findtext("language") or "").replace(r"\n","\n") for row in rows]
    def diff(old, new, limit):
        return {i: [(j,n) for j,(o,n) in enumerate(zip(old[i],new[i])) if o != n]
                for i in range(limit) if old[i] != new[i]}
    def put(name, content):
        archive.writestr(ZipInfo(name), content, ZIP_DEFLATED)
    def putjson(name, data):
        put(name, json.dumps(data,ensure_ascii=False,separators=(",",":")))
    with ZipFile(HERE / "catalog.zip","w") as archive:
        for name, path, first in [
              ("personal","poketool/personal/personal.narc",502),("wotbl","poketool/personal/wotbl.narc",0),
              ("evo","poketool/personal/evo.narc",502),("move","poketool/waza/waza_tbl.narc",468),
              ("anim","wazaeffect/we.arc",501),("particles","wazaeffect/effectdata/waza_particle.narc",485),
              ("script","battle/skill/waza_seq.narc",501),("icon","poketool/icongra/poke_icon.narc",540),
              ("foot","poketool/pokefoot/pokefoot.narc",505),("itemicons","itemtool/itemdata/item_icon.narc",703)]:
            records=table(path)
            put(name,bundle(translate(row) for row in records[first:])) if name=="script" else put(name,bundle(records[first:]))
            if name in ("personal","move"):
                putjson(name+".delta", diff(table(path,True), records, 494 if name=="personal" else 468))
            if name=="script":
                putjson("script.delta",{i:translate(v).hex() for i,(u,v) in enumerate(zip(table(path,True),records)) if u!=v})
        put("fairyicon", (built/"graphics/0279_fairy.bin").read_bytes())
        put("pms",(built/"files/poketool/personal/pms.narc").read_bytes()[502*2:])
        zukan = table("application/zukanlist/zkn_data/zukan_data.narc")
        put("zukan",bundle(zukan))
        itempath="itemtool/itemdata/item_data.narc"
        items=table(itempath)
        changes=diff(table(itempath,True),items,442)
        mapper=(d/"arm9/src/itemtool.c").read_text().split("sItemIndexMappings[][4] = {",1)[1].split("#ifdef CFRU",1)[0]
        physical=[int(i) for i in re.findall(r"\{\s*(\d+),",mapper)]
        assert len(physical)==465
        putjson("item.inventory_delta",{i:changes[idx] for i,idx in enumerate(physical) if idx in changes})
        records=[(465,416)]+[(i,92) for i in range(466,515)]
        records += [(int(i),int(t)) for i,t in re.findall(r'BATTLE_ITEM\(\w+, (\d+), "[^"]+", (\d+),',(d/"backport/battle_items.inc").read_text())]
        tms = [tuple(map(int,(i,dat,icon,pal))) for i,dat,icon,pal in re.findall(r'EXTRA_TM\(\d+, (\d+), \w+, (\d+), (\d+), (\d+)\)',(d/"backport/machines.inc").read_text())]
        records += [(i,dat) for i,dat,*_ in tms]
        assert [i for i,_ in records]==list(range(465,706))
        put("item",bundle(items[j] for _,j in records))
        # TM disc colors use the physical Diamond sprite and palette. They are separate resources in Platinum.
        icons = table("itemtool/itemdata/item_icon.narc",True)
        put("tmicons",bundle(icons[j] for _,_,gfx,pal in tms for j in (gfx,pal)))
        put("berries",bundle(table("itemtool/itemdata/nuts_data.narc")[-3:]))
        for name, path, first, stride in [("sprites","poketool/pokegra/pokegra.narc",502*6,6),
                                          ("forms","poketool/pokegra/otherpoke.narc",213,4)]:
            data=table(path)[first:]
            sheets=[]
            # The key stream is identical across the added DP assets. Store raw nibbles and RGB555 palettes.
            key=0xa5b3
            mask=bytearray()
            for _ in range(3200):
                mask.extend(struct.pack("<H",key&65535))
                key=(key*0x41c64e6d+0x6073)&0xffffffff
            key_words=list(struct.iter_unpack("<H",mask))[::-1]
            mask=b"".join(struct.pack("<H",v) for v, in key_words)
            for i in range(0,len(data),stride):
                indices = (0,2,4,5) if stride==6 else (0,1,2,3)
                back,front,normal,shiny = (data[i+j] for j in indices)
                sheets.append(bytes(x^y for x,y in zip(back[48:],mask))+bytes(x^y for x,y in zip(front[48:],mask))+normal[40:72]+shiny[40:72])
            put(name,bundle(sheets))
        for n, first in ((343,465),(344,465),(346,465),(347,465),(372,64),(373,64),(362,502),(363,502),(552,124),(553,124),(554,124),(565,18),(587,468),(588,468),(589,468),(615,502),(619,502),(620,502),(621,502)):
            putjson(f"text{n}", texts(n)[first:])
        putjson("meta", [{"symbol":r["symbol"],"dex":r["dex"],"name":r["name"],"height":r["height"],"weight":r["weight"]}
                          for r in map(json.loads,(d/"backport/species/species.jsonl").read_text().splitlines())])
    for name in ("cfru_egg_moves.inc","cfru_tutors.inc"):
        (HERE/name).write_bytes((d/"arm9/build/diamond.us.cfru"/name).read_bytes())
    for origin,target in (("hidden_abilities.inc","hidden_abilities.inc"),("mega/regional.inc","regional.inc"),("mega/regional_evolutions.inc","regional_evolutions.inc"),
                          ("mega/forms.inc","mega_forms.inc"),("mega/other_forms.inc","other_forms.inc"),("mega/regional_palettes.inc","regional_palettes.inc"),
                          ("species/icon_palettes.inc","icon_palettes.inc"),("species/cries.zip","cries.zip"),("hisui/evolutions.inc","hisui_evolutions.inc")):
        (HERE/target).write_bytes((d/"backport"/origin).read_bytes())


if __name__=="__main__":
    main(Path(sys.argv[1]).resolve())
