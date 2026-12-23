#!/usr/bin/env python3
"""Generate compact 4-bit coverage masks from locally installed OFL Inter fonts."""
from pathlib import Path
from PIL import Image, ImageFont, ImageDraw
import argparse
p=argparse.ArgumentParser(); p.add_argument('--font-dir',type=Path,default=Path('/usr/share/fonts/opentype/inter')); args=p.parse_args()
root=Path(__file__).resolve().parents[1]
chars=''.join(chr(i) for i in range(32,127))+'АБВГҐДЕЄЖЗИІЇЙКЛМНОПРСТУФХЦЧШЩЬЮЯабвгґдеєжзиіїйклмнопрстуфхцчшщьюя°·−…’'
fonts=[('Small','Inter-Regular.otf',15,chars),('Medium','Inter-SemiBold.otf',20,chars),('Large','InterDisplay-SemiBold.otf',78,'0123456789:−'),('Compact','Inter-Medium.otf',26,'0123456789+−°-'),('Weather','InterDisplay-Light.otf',70,'0123456789−°-'),('FaceMetric','InterDisplay-Medium.otf',42,'0123456789−°-'),('FaceClock','InterDisplay-SemiBold.otf',64,'0123456789:−')]
lines=['// Generated coverage masks. Inter Project Authors, OFL-1.1; see licenses/Inter.txt.','#pragma once','#include <cstdint>','#ifdef ARDUINO_ARCH_ESP8266','#include <pgmspace.h>','#define GD_FLASH PROGMEM','#else','#define GD_FLASH','#endif','namespace geekdesk {','struct Glyph { uint16_t code; uint32_t offset; uint8_t w,h,advance; int8_t x,y; };']
for name,file,size,cs in fonts:
    font=ImageFont.truetype(str(args.font_dir/file),size); data=[]; records=[]
    for c in sorted(set(cs)):
        x,y,r,b=font.getbbox(c,anchor='ls'); w,h=r-x,b-y; advance=round(font.getlength(c));
        if name=='Large' and (c.isdigit() or c=='−'): advance=50; x=(advance-w)//2
        elif name=='Large': advance=22; x=(advance-w)//2
        elif name=='FaceClock': advance=41 if c!=':' else 18; x=(advance-w)//2
        im=Image.new('L',(w,h)); orig=font.getbbox(c,anchor='ls'); ImageDraw.Draw(im).text((-orig[0],-orig[1]),c,font=font,fill=255,anchor='ls')
        a=[(v+8)//17 for v in im.getdata()]; a += [0]*(len(a)%2)
        records.append((ord(c),len(data),w,h,advance,x,y)); data.extend((a[i]<<4)|a[i+1] for i in range(0,len(a),2))
    lines.append(f'static const uint8_t k{name}Pixels[] GD_FLASH = {{'); lines += ['    '+','.join(map(str,data[i:i+32]))+',' for i in range(0,len(data),32)]; lines.append('};')
    lines.append(f'static const Glyph k{name}Glyphs[] GD_FLASH = {{'); lines += ['    {'+','.join(map(str,r))+'},' for r in records]; lines.append('};')
lines+=['} // namespace geekdesk','#undef GD_FLASH']
(root/'include/geekdesk/DisplayGlyphs.h').write_text('\n'.join(lines)+'\n')
