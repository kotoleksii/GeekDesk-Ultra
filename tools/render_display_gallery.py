#!/usr/bin/env python3
"""Rebuild all public PNG previews from native RGB565 render fixtures (no device)."""
from pathlib import Path
from PIL import Image
import subprocess

ROOT = Path(__file__).resolve().parents[1]
DESIGN = ROOT / 'design'
RENDERS = DESIGN / 'renders'
GROUPS = {
    'faces': ['analog-day','analog-night','analog-unknown','analog-night-unknown','modular-day','modular-night','modular-extreme','modular-unknown','modular-night-extreme','modular-night-unknown'],
    'display': ['clock-day-new','clock-night-new','clock-zero','clock-unknown','night-unknown','clock-extreme','cold','stale-weather','clock-double-stale','clock-partly-night','college-logo'],
    'alert': ['alert-yellow','alert-red','alert','alert-yellow-stale','alert-red-stale','alert-stale','alert-partial','alert-partial-stale','alert-preliminary','long-territory','alert-no-time'],
    'weather': ['weather-day','weather-night','weather-stale','weather-empty','weather-extreme','weather-one-hour','weather-rain','weather-after-dark','weather-snow','weather-clear','weather-partly-night','weather-alert'],
}

def main():
    subprocess.run([str(ROOT/'run-native-tests.sh'), str(RENDERS)], cwd=ROOT, check=True)
    for source in sorted(RENDERS.glob('*.ppm')):
        with Image.open(source) as img:
            if img.size != (240,240):
                raise ValueError(f'Unexpected frame dimensions: {source.name}')
            img.convert('RGB').save(source.with_suffix('.png'))
    for group,names in GROUPS.items():
        gallery=Image.new('RGB',(3*240+4*12,((len(names)+2)//3)*240+((len(names)+2)//3+1)*12),(24,24,26))
        for i,name in enumerate(names):
            with Image.open(RENDERS/(name+'.png')) as img:
                gallery.paste(img,(12+(i%3)*252,12+(i//3)*252))
                if group in ('alert','weather'):
                    img.save(DESIGN/(group+'-renders')/(name+'.png'))
        gallery.save(DESIGN/(group+'-gallery.png'))

if __name__=='__main__':
    main()
