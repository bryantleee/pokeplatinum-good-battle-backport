"""Extend a completed Platinum resource with native CFRU records."""
import json
import re
import struct
import subprocess
import sys
from pathlib import Path
from zipfile import ZipFile
from archive import members, pack, unbundle

HERE = Path(__file__).resolve().parent
FIRST = 502
END = 914
FORM_END = 1109


def update_delta(files, changes):
    for index, edits in changes.items():
        record = bytearray(files[int(index)])
        for offset,value in edits:
            record[offset] = value
        files[int(index)] = bytes(record)


def append_text(path, first, lines):
    bank = json.loads(path.read_text())
    messages = bank["messages"]
    while len(messages) < first:
        messages.append({"id":f"cfru_{path.stem}_{len(messages)}", "en_US":" "})
    for n,line in enumerate(lines,first):
        row={"id":f"cfru_{path.stem}_{n}", "en_US":(line or " ").replace("\n",r"\n")}
        if n<len(messages):
            messages[n]=row
        else:
            messages.append(row)
    path.write_text(json.dumps(bank,ensure_ascii=False,indent=2))


def append_header(path, rows):
    text = path.read_text()
    p = text.rindex("};")
    path.write_text(text[:p] + "".join(row+"\n" for row in rows) + text[p:])


def augment(kind, path, archive, animation_pack=None):
    def rows(name): return unbundle(archive.read(name))
    def data(name): return json.loads(archive.read(name))
    def patch(name, transform):
        target = path / name
        files, tree = members(target.read_bytes())
        target.write_bytes(pack(transform(files), tree))
    def platinum_forms(records, stock):
        # Platinum already has resident IDs for these forms. Keep its presentation members
        # and apply the modern form typing, machine bits and level-up learnability there.
        forms = [r.split(",")[:2] for r in (HERE/"regional.inc").read_text().splitlines()]
        slots = {(name.removeprefix("REGIONAL_FORM(SPECIES_"), int(form)): END+i for i,(name,form) in enumerate(forms)}
        stock[501] = records[slots["GIRATINA",1]]
        records.extend([records[slots["SHAYMIN",1]]]+[records[slots["ROTOM",f]] for f in range(1,6)])
        return stock[:502] + records[502:]

    def personal(files):
        update_delta(files,data("personal.delta"))
        added=[]
        for raw in rows("personal"):
            rec=bytearray(raw)
            for offset in (12,14):
                item=struct.unpack_from("<H",rec,offset)[0]
                if item>=465: struct.pack_into("<H",rec,offset,item+3)
            added.append(bytes(rec))
        return platinum_forms(files[:502]+added,files)
    if kind=="species":
        patch("pl_personal.narc",personal)
        patch("wotbl.narc",lambda f: platinum_forms(rows("wotbl"),rows("wotbl")[:502]))
        def evolutions(files):
            added=[]
            for raw in rows("evo"):
                r=bytearray(raw)
                for p in range(0,42,6):
                    method,param=struct.unpack_from("<HH",r,p)
                    if method in (6,7,16,17,18,19) and param>=465:struct.pack_into("<H",r,p+2,param+3)
                added.append(bytes(r))
            return files[:502]+added+[bytes(44)]*(FORM_END-END)+files[502:508]
        patch("evo.narc",evolutions)
        pms=path/"pms.narc"
        pms.write_bytes(pms.read_bytes()[:2*FIRST]+archive.read("pms"))
        patch("height.narc",lambda f:f+[b"\0"]*(4*END-len(f)))
        patch("pl_poke_data.narc",lambda f:[f[0]+(f[0][89:178])*(END-494)])
        patch("ppark.narc",lambda f:f+[f[0]]*(END-len(f)))
        dexrows=rows("zukan")
        for name in ("zukan_data.narc","zukan_data_gira.narc"):
            def expand_dex(files):
                # Keep Platinum's 210-species regional ordering and its comparison sprites.
                for i in range(11):
                    stride=len(files[i])//494
                    files[i]+=dexrows[i][494*stride:]
                regional=files[12]
                files[11:]=dexrows[11:]
                files[12]=regional
                return files
            patch(name,expand_dex)
        meta=data("meta")
        for p in path.glob("species_*.json"):
            name=p.stem
            if name.startswith("species_name_with_natdex_number"):
                lines=[f"{r['dex']:03}  {r['name'].upper()}" for r in meta]
            elif name=="species_name": lines=data("text362")
            elif name=="species_name_with_articles": lines=data("text363")
            elif name.startswith("species_pokedex_entry"): lines=data("text615")
            elif name.startswith("species_category"): lines=data("text621")
            elif name.startswith("species_weight"): lines=data("text619")
            elif name.startswith("species_height"): lines=data("text620")
            else: continue
            append_text(p,FIRST,lines)
        for name,entry in (("species_footprint_types.h","{ FOOTPRINT_TYPE_TOUGH, TRUE }"),("species_footprint_sizes.h","{ TRUE, FOOTPRINT_MEDIUM }")):
            target=path/name
            target.write_text(target.read_text().replace("[NATIONAL_DEX_COUNT + 1]", "[CFRU_LAST_BASE_SPECIES + 1]"))
            # Fill unrepresented species slots as well as the new National Dex entries.
            append_header(target, [f"    [{i}] = {entry}," for i in range(FIRST,END)])
        return
    if kind=="dexregional":
        patch("national_to_regional.narc",lambda f:[f[0]+bytes(2*END-len(f[0]))])
    if kind in ("sprites","forms"):
        name = "pl_pokegra.narc" if kind=="sprites" else "pl_otherpoke.narc"
        def images(files):
            # Forward-cipher the raw character pixels for Platinum's renderer.
            mask=bytearray()
            seed=0xa5b3
            for _ in range(3200):
                mask.extend(struct.pack("<H",seed&65535))
                seed=(seed*0x41c64e6d + 0x6073)&0xffffffff
            char_header=files[0][:48]
            palette_header=(files[4] if kind=="sprites" else files[154])[:40]
            if kind=="sprites": files += files[:6]*(FIRST-len(files)//6)
            for sheet in rows(kind):
                encoded=[]
                for offset in (0,6400):
                    raw=sheet[offset:offset+6400]
                    assert raw[:2]==b"\0\0" and len(raw)==6400
                    encoded.append(char_header+bytes(x^y for x,y in zip(raw,mask)))
                palettes=[palette_header+sheet[s:s+32] for s in (12800,12832)]
                if kind=="sprites":
                    files.extend((encoded[0],encoded[0],encoded[1],encoded[1],*palettes))
                else:
                    files.extend((*encoded,*palettes))
            return files
        patch(name,images)
    if kind=="icons": patch("pl_poke_icon.narc",lambda f:f+rows("icon"))
    if kind=="foot": patch("pokefoot.narc",lambda f:f+[f[3]]*(FIRST+3-len(f))+rows("foot"))
    if kind=="moves":
        def moves(f):
            update_delta(f,data("move.delta"))
            return f+rows("move")[len(f)-468:]
        patch("move_data.narc",moves)
        for n,name in ((587,"move_descriptions"),(588,"move_names"),(589,"move_names_uppercase")):
            append_text(path/(name+".json"),468,data("text"+str(n)))
        usage=[]
        for name in data("text588"):
            for prefix in ("", "The wild ", "The foe’s "):
                usage.append(prefix+"{STRVAR_1 1, 0, 0} used\n"+(name or "Move")+"!")
        append_text(path/"moves_used_in_battle.json",468*3,usage)
    if kind=="summaryballs":
        def ball_icons(files):
            icons=rows("itemicons")
            for item in [*range(565,575),700]:
                src, pal = icons[2*(item-468):2*(item-468)+2]
                raw = src[48:]
                def pixel(x,y):
                    at=(y//8*4+x//8)*32+(y%8)*4+(x%8)//2
                    return (raw[at]>>((x%2)*4))&15
                ink=[(x,y) for x in range(32) for y in range(32) if pixel(x,y)]
                x0,y0=map(min,zip(*ink))
                x1,y1=map(max,zip(*ink))
                dst=bytearray(128)
                for y in range(14):
                    for x in range(14):
                        color=pixel(x0+(2*x+1)*(x1-x0+1)//28,y0+(2*y+1)*(y1-y0+1)//28)
                        dx,dy=1+x,1+y
                        at=(dy//8*2+dx//8)*32+(dy%8)*4+(dx%8)//2
                        dst[at]|=color<<((dx%2)*4)
                files.extend((files[21][:48]+dst,pal))
            return files
        patch("pl_pst_gra.narc",ball_icons)
    if kind=="battleicons": patch("sprites.narc",lambda f: f+[archive.read("fairyicon")])
    if kind=="dexbadge":
        def badges(f):
            with ZipFile(HERE/"dex_badge.zip") as badge:
                for index,name in ((88,"type_icons_cell.NCER.lz"),(89,"type_icons_anim.NANR.lz"),(90,"type_icons.NCGR.lz")):
                    f[index] = badge.read(name)
            return f
        patch("zukan.narc", badges)
    if kind in ("animations", "particles"):
        with ZipFile(animation_pack) as programs:
            if kind == "animations":
                def apply_animations(stock):
                    files = stock + rows("anim")
                    for name, ids in json.loads(programs.read("index.json")).items():
                        script = programs.read(f"scripts/{name}")
                        for move in ids:
                            files[move] = script
                    return files
                patch("anim_scripts.narc", apply_animations)
            else:
                def append_particles(stock):
                    files = stock + rows("particles")
                    order = sorted(int(path.split("/")[1]) for path in programs.namelist() if path.startswith("particles/"))
                    for resource in order:
                        if resource != len(files):
                            raise ValueError(f"Non-contiguous particle member {resource}, expected {len(files)}")
                        files.append(programs.read(f"particles/{resource}"))
                    return files
                patch("battle_particles.narc", append_particles)
    if kind=="waza":
        def scripts(f):
            for index,content in data("script.delta").items(): f[int(index)]=bytes.fromhex(content)
            return f+rows("script")
        patch("waza_seq.narc",scripts)
    if kind=="items":
        def items(f):
            # Griseous Orb occupies a formerly unused inventory number in Platinum and shifts
            # physical data after it by one. Look up template positions through each game's map.
            index_src=(path/"item_id_map.h").read_text()
            pt={int(i):int(n) for i,n in re.findall(r"\[(\d+)\] = \{\s*\.dataID = (\d+)",index_src)}
            for inventory, edits in data("item.inventory_delta").items():
                update_delta(f,{pt[int(inventory)]:edits})
            return f+rows("item")
        patch("pl_item_data.narc",items)
        patch("nuts_data.narc",lambda f:f+rows("berries"))
        append_header(path/"item_id_map.h",[f"    [{i}] = {{ {446+i-468}, {711+2*(i-468)}, {712+2*(i-468)}, 0 }}," for i in range(468,709)])
        append_header(path/"item_tm_move_map.h",[f"    [{100+i}] = {move}," for i,move in enumerate(("MOVE_DRAGON_TAIL","MOVE_INCINERATE","MOVE_STRUGGLE_BUG","MOVE_BULLDOZE","MOVE_FROST_BREATH","MOVE_WORK_UP","MOVE_WILD_CHARGE","MOVE_INFESTATION"))])
        append_header(path/"item_berry_list.h",["    ITEM_ROSELI_BERRY, ITEM_KEE_BERRY, ITEM_MARANGA_BERRY,"])
        for n,name in ((343,"item_descriptions"),(344,"item_names"),(347,"item_names_plural"),(346,"item_names_with_articles")):
            append_text(path/(name+".json"),468,data("text"+str(n)))
    if kind=="itemicons": patch("item_icon.narc",lambda f:f+rows("itemicons")+rows("tmicons"))


if __name__ == "__main__":
    kind, out, *command = sys.argv[1:]
    if kind == "text":
        from shutil import copyfile
        source, target = map(Path,command)
        copyfile(source,target)
        banks = {
            "ability_names":(552,124), "ability_names_uppercase":(553,124), "ability_descriptions":(554,124),
            "pokemon_type_names":(565,18), "berry_names":(373,64), "berry_descriptions":(372,64)
        }
        if target.stem == 'pokedex':
            bank=json.loads(target.read_text())
            bank['messages'][88]['en_US']='List by type. Press X for Fairy.'
            bank['messages'].append({'id':'pl_msg_pokedex_fairy', 'en_US':'FAIRY'})
            target.write_text(json.dumps(bank,ensure_ascii=False))
            sys.exit()
        number, start = banks[target.stem]
        with ZipFile(HERE/"catalog.zip") as archive:
            append_text(target,start,json.loads(archive.read("text"+str(number))))
        sys.exit()
    animation_pack = command.pop(0) if kind in ("animations", "particles") else None
    subprocess.run(command,check=True)
    with ZipFile(HERE/"catalog.zip") as archive:
        augment(kind,Path(out),archive,animation_pack)
