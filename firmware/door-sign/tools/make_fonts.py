"""Turns the Inter font (SIL Open Font License) into the 1-bit letters the sign draws by itself."""
from PIL import Image, ImageDraw, ImageFont
import sys
D='/usr/share/fonts/opentype/inter/'
FONTS=[('Title','InterDisplay-Bold.otf',54),('Head','Inter-Bold.otf',30),('Body','Inter-Medium.otf',23),('Code','Inter-Bold.otf',40)]
out=['// Made by tools/make_fonts.py from Inter (SIL Open Font License 1.1). Do not edit.','#pragma once','#include "canvas.h"','']
for name,file,px in FONTS:
    f=ImageFont.truetype(D+file,px); asc,desc=f.getmetrics(); bits=[]; gl=[]
    for c in range(32,127):
        ch=chr(c); im=Image.new('1',(px*2,px*2),0); d=ImageDraw.Draw(im); d.fontmode='1'; d.text((px//2,0),ch,font=f,fill=1)
        bb=im.getbbox() or (px//2,0,px//2,0); w,h=bb[2]-bb[0],bb[3]-bb[1]; off=len(bits)
        for y in range(bb[1],bb[3]):
            row=[1 if im.getpixel((x,y)) else 0 for x in range(bb[0],bb[2])]; row+=[0]*(-len(row)%8)
            bits+=[int(''.join(map(str,row[i:i+8])),2) for i in range(0,len(row),8)]
        gl.append((off,w,h,bb[0]-px//2,bb[1],round(f.getlength(ch))))
    out.append(f'static const uint8_t k{name}Bits[] = {{'+','.join(map(str,bits))+'};')
    out.append(f'static const Glyph k{name}Glyphs[] = {{'+','.join('{%d,%d,%d,%d,%d,%d}'%g for g in gl)+'};')
    out.append(f'static const Font k{name} = {{k{name}Bits, k{name}Glyphs, {asc+desc}}};'); out.append('')
open('src/fonts.h','w').write('\n'.join(out))
