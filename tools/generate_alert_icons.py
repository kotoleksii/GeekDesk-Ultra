#!/usr/bin/env python3
"""Generate original 48 px monochrome 4-bit coverage masks for alert glyphs."""
from pathlib import Path
from PIL import Image, ImageDraw

SIZE, SCALE = 48, 4
ROOT = Path(__file__).resolve().parents[1]

def render(name):
    im = Image.new('L', (SIZE*SCALE, SIZE*SCALE))
    d = ImageDraw.Draw(im)
    def poly(points, fill=255):
        d.polygon([(round(x*SCALE),round(y*SCALE)) for x,y in points], fill=fill)
    def ellipse(bounds, fill=255):
        d.ellipse(tuple(round(v*SCALE) for v in bounds), fill=fill)
    def rounded(bounds, radius, fill=255):
        d.rounded_rectangle(tuple(round(v*SCALE) for v in bounds),radius*SCALE,fill=fill)
    if name == 'Yellow':
        # Delta-wing silhouette, with a compact central fuselage.
        poly([(24,6),(45,37),(43,40),(29,36),(27,42),(21,42),(19,36),(5,40),(3,37)])
        rounded((21,4,27,39),3)
    elif name == 'Red':
        # Narrow directional missile symbol, diagonally oriented; no technical detail.
        poly([(24,4),(29,11),(30,18),(30,31),(36,38),(36,41),(27,37),(21,37),(12,41),(12,38),(18,31),(18,18),(19,11)])
        rounded((22,36,26,43),1)
        im=im.rotate(-35, resample=Image.Resampling.BICUBIC, center=(SIZE*SCALE/2,SIZE*SCALE/2))
    else:
        # Neutral warning symbol, independent of a threat level.
        poly([(21,6),(27,6),(44,37),(42,42),(6,42),(4,37)])
        ellipse((20,4,28,12))
        rounded((22,16,26,29),2,0)
        ellipse((22,33,26,37),0)
    mask=im.resize((SIZE,SIZE),Image.Resampling.LANCZOS)
    alpha=[(v+8)//17 for v in mask.getdata()]
    return [(alpha[i]<<4)|alpha[i+1] for i in range(0,len(alpha),2)]

lines=['// Generated original alert icon masks; see tools/generate_alert_icons.py.','#pragma once','#include <cstdint>','#ifdef ARDUINO_ARCH_ESP8266','#include <pgmspace.h>','#define GD_ICON_FLASH PROGMEM','#else','#define GD_ICON_FLASH','#endif','namespace geekdesk {']
for name in ('Yellow','Red','Unknown'):
    data=render(name)
    lines.append(f'static const uint8_t kAlert{name}Mask[] GD_ICON_FLASH = {{')
    lines.extend('    '+','.join(map(str,data[i:i+32]))+',' for i in range(0,len(data),32))
    lines.append('};')
lines.extend(['} // namespace geekdesk','#undef GD_ICON_FLASH'])
(ROOT/'include/geekdesk/AlertIcons.h').write_text('\n'.join(lines)+'\n')
