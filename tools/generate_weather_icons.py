#!/usr/bin/env python3
"""Generate original two-layer weather symbols with 4-bit coverage.

Shapes use a 24-unit grid; masks are stored at the largest on-screen size.
"""
from pathlib import Path
from math import cos, sin, pi
from PIL import Image, ImageDraw

GRID, SIZE, SCALE = 24, 40, 10
ROOT = Path(__file__).resolve().parents[1]


def render(name):
    masks = [Image.new('L', (GRID*SCALE, GRID*SCALE)) for _ in range(2)]
    d = [ImageDraw.Draw(m) for m in masks]

    def ellipse(layer, box, fill=255):
        d[layer].ellipse(tuple(round(x*SCALE) for x in box), fill=fill)

    def line(layer, points, width):
        d[layer].line([(round(x*SCALE), round(y*SCALE)) for x,y in points], fill=255, width=round(width*SCALE))
        for x,y in (points[0],points[-1]):
            ellipse(layer, (x-width/2,y-width/2,x+width/2,y+width/2))

    def sun(x,y,r):
        ellipse(1,(x-r,y-r,x+r,y+r))
        for i in range(8):
            a=i*pi/4
            line(1,[(x+(r+2)*cos(a),y+(r+2)*sin(a)),(x+(r+4)*cos(a),y+(r+4)*sin(a))],1.4)

    def moon(x,y,r,layer):
        ellipse(layer,(x-r,y-r,x+r,y+r))
        ellipse(layer,(x-r+5,y-r-3,x+r+3,y+r-5),0)

    def cloud(y=0):
        ellipse(0,(2,8+y,13,18+y));ellipse(0,(7,4+y,19,18+y));ellipse(0,(14,9+y,22,18+y))
        d[0].rounded_rectangle((4*SCALE,(11+y)*SCALE,21*SCALE,(18+y)*SCALE),radius=3*SCALE,fill=255)

    if name=='Sun': sun(12,12,5.5)
    elif name=='Moon': moon(12,12,9,0)
    elif name=='PartlyDay': sun(8,8,3.5);cloud(2)
    elif name=='PartlyNight': moon(8,7,5.5,1);cloud(2)
    elif name=='Fog':
        for y,w in [(6,14),(12,19),(18,15)]:line(0,[(12-w/2,y),(12+w/2,y)],2)
    else:
        cloud(-2 if name!='Cloud' else 0)
        if name in ('Drizzle','Rain'):
            for x in (7,12,17):line(1,[(x,18),(x-1,19.5 if name=='Drizzle' else 21.5)],1.5)
        elif name=='Snow':
            for x,y in [(7,19),(17,20)]:
                for i in range(3):
                    a=i*pi/3;line(1,[(x-2*cos(a),y-2*sin(a)),(x+2*cos(a),y+2*sin(a))],0.9)
        elif name=='Thunder':
            d[1].polygon([(round(x*SCALE),round(y*SCALE)) for x,y in [(13,14),(9,19),(12,19),(10,23),(17,17),(13,17)]],fill=255)
    out=[]
    for m in masks:
        values=[(v+8)//17 for v in m.resize((SIZE,SIZE),Image.Resampling.LANCZOS).getdata()]
        out += [(values[i]<<4)|values[i+1] for i in range(0,len(values),2)]
    return out


def main():
    names=('Sun','Moon','PartlyDay','PartlyNight','Cloud','Fog','Drizzle','Rain','Snow','Thunder')
    lines=['// Generated original weather symbol masks; see tools/generate_weather_icons.py.','#pragma once','#include <cstdint>','#ifdef ARDUINO_ARCH_ESP8266','#include <pgmspace.h>','#define GD_WEATHER_FLASH PROGMEM','#else','#define GD_WEATHER_FLASH','#endif','namespace geekdesk {',f'constexpr int kWeatherIconSize={SIZE},kWeatherIconLayerBytes={SIZE*SIZE//2};']
    for name in names:
        data=render(name)
        lines.append(f'static const uint8_t kWeather{name}Icon[] GD_WEATHER_FLASH = {{')
        lines.extend('    '+','.join(map(str,data[i:i+32]))+',' for i in range(0,len(data),32))
        lines.append('};')
    lines+=['} // namespace geekdesk','#undef GD_WEATHER_FLASH']
    (ROOT/'include/geekdesk/WeatherIcons.h').write_text('\n'.join(lines)+'\n')

if __name__=='__main__': main()
