"""Add the Fairy badge to Platinum's existing Pokédex sprite cells."""
import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'res/graphics/pokedex'


def main(tool, badge):
    raw = Path(badge).read_bytes()[48:]
    pixels = Image.open(SRC/'type_icons.png')
    cells = json.loads((SRC/'type_icons_cell.json').read_text())
    anim = json.loads((SRC/'type_icons_anim.json').read_text())
    cell = copy.deepcopy(cells['cells'][0])
    for oam, offset in zip(cell['OAM'],(71,73)):
        oam['Attr2']['CharName'] = offset
        oam['Attr2']['Palette'] = 3
    cells['cells'].append(cell)
    cells['labels'].append('CfruFairy')
    cells['cellCount'] += 1
    cells['labelCount'] += 1
    n = len(anim['sequences'])
    seq = copy.deepcopy(anim['sequences'][0])
    seq['frameData'][0]['resultId'] = n
    anim['sequences'].append(seq)
    anim['animationResults'].append({'resultType': 0, 'index': n})
    anim['labels'].append('CfruFairy')
    for k in ('sequenceCount','animationCount','labelCount','frameCount','resultCount'):
        if k in anim: anim[k]+=1
    out = Image.new('P',(pixels.width,pixels.height+17),255)
    out.putpalette(pixels.getpalette())
    out.paste(pixels,(0,0))
    tile = pixels.crop((0,15*17,48,15*17+16))
    # Use the native Psychic frame and import the donor's letter-shaped texels.
    for y in range(3,13):
        for x in range(2,46):
            tile.putpixel((x,y),pixels.getpixel((2,15*17+y)))
    for y in range(4,12):
        for x in range(32):
            color=(raw[(y//8*4+x//8)*32+y%8*4+(x%8)//2] >> ((x%2)*4))&15
            if color in (14,15):
                tile.putpixel((8+x,y),3*16+(14 if color==14 else 2))
    out.paste(tile,(0,pixels.height+1))
    with tempfile.TemporaryDirectory() as tmp, ZipFile(ROOT/'res/cfru_data/dex_badge.zip','w') as result:
        path=Path(tmp)
        (path/'cell.json').write_text(json.dumps(cells))
        (path/'anim.json').write_text(json.dumps(anim))
        out.save(path/'badge.png')
        for filename,resource,flags in [('badge.png','type_icons.NCGR.lz',['-cell',path/'cell.json','-version101','-clobbersize','-mappingtype','128','-convertTo4Bpp','-nopad']),('cell.json','type_icons_cell.NCER.lz',['-nopad']),('anim.json','type_icons_anim.NANR.lz',['-nopad'])]:
            subprocess.run([tool,path/filename,path/resource,*flags],check=True)
            result.writestr(ZipInfo(resource), (path/resource).read_bytes(), ZIP_DEFLATED)


if __name__=='__main__':
    main(*sys.argv[1:])
