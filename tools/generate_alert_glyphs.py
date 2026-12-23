#!/usr/bin/env python3
"""Generate the Body (17 px) and Title (26 px) Inter masks used by the full-screen alert screen.

Kept apart from generate_glyphs.py so that regenerating them never changes the older masks.
Title only contains the letters of the literals below, to keep flash use small.
"""
from pathlib import Path
from PIL import Image, ImageFont, ImageDraw
import argparse
p=argparse.ArgumentParser(); p.add_argument('--font-dir',type=Path,default=Path('/usr/share/fonts/opentype/inter')); args=p.parse_args()
root=Path(__file__).resolve().parents[1]
body=''.join(chr(i) for i in range(32,127))+'АБВГҐДЕЄЖЗИІЇЙКЛМНОПРСТУФХЦЧШЩЬЮЯабвгґдеєжзиіїйклмнопрстуфхцчшщьюя°·−…’'
TITLE_LITERALS=['Червоний','Жовтий','рівень','Повітряна','тривога','Тривога','невідома','Попередня','загроза','Часткова','Перейдіть','в укриття','Перевірте','сповіщення']
title=''.join(sorted(set(''.join(TITLE_LITERALS))))
fonts=[('Body','Inter-Medium.otf',17,body),('Title','Inter-SemiBold.otf',26,title)]
lines=['// Generated coverage masks. Inter Project Authors, OFL-1.1; see licenses/Inter.txt.','// Produced by tools/generate_alert_glyphs.py.','#pragma once','#include "DisplayGlyphs.h"','#ifdef ARDUINO_ARCH_ESP8266','#include <pgmspace.h>','#define GD_FLASH PROGMEM','#else','#define GD_FLASH','#endif','namespace geekdesk {']
for name,file,size,cs in fonts:
    font=ImageFont.truetype(str(args.font_dir/file),size); data=[]; records=[]
    for c in sorted(set(cs)):
        x,y,r,b=font.getbbox(c,anchor='ls'); w,h=r-x,b-y; advance=round(font.getlength(c))
        im=Image.new('L',(max(w,1),max(h,1)))
        ImageDraw.Draw(im).text((-x,-y),c,font=font,fill=255,anchor='ls')
        a=[(v+8)//17 for v in (im.get_flattened_data() if hasattr(im,'get_flattened_data') else im.getdata())] if w and h else []
        a+=[0]*(len(a)%2)
        records.append((ord(c),len(data),w,h,advance,x,y)); data.extend((a[i]<<4)|a[i+1] for i in range(0,len(a),2))
    lines.append(f'static const uint8_t k{name}Pixels[] GD_FLASH = {{'); lines+=['    '+','.join(map(str,data[i:i+32]))+',' for i in range(0,len(data),32)]; lines.append('};')
    lines.append(f'static const Glyph k{name}Glyphs[] GD_FLASH = {{'); lines+=['    {'+','.join(map(str,r))+'},' for r in records]; lines.append('};')
lines+=['} // namespace geekdesk','#undef GD_FLASH']
(root/'include/geekdesk/DisplayGlyphsAlert.h').write_text('\n'.join(lines)+'\n')
