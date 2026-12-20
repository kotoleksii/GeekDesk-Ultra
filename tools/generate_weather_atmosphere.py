#!/usr/bin/env python3
"""Generate a deterministic, original cloud-density field (no external images)."""
from pathlib import Path
from random import Random
from PIL import Image, ImageFilter

ROOT = Path(__file__).resolve().parents[1]
SIZE = 61

def main():
    rng = Random(841)
    layers = []
    for size in (5, 11, 23, 47):
        tile = Image.new('L', (size, size))
        tile.putdata([rng.randrange(256) for _ in range(size * size)])
        layers.append(list(tile.resize((SIZE, SIZE), Image.Resampling.BICUBIC).filter(ImageFilter.GaussianBlur(1.1)).getdata()))
    values = []
    for y in range(SIZE):
        for x in range(SIZE):
            k = y * SIZE + x
            field = sum(layer[k] * weight for layer, weight in zip(layers, (6, 4, 1, 1))) // 12
            # Leave the central typography area relatively quiet.
            edge = min(100, abs(x - 30) * 5 + abs(y - 17))
            values.append(max(0, min(255, (field - 75) * 3)) * (40 + edge * 60 // 100) // 100)
    lines = ['// Generated original cloud density field; see tools/generate_weather_atmosphere.py.', '#pragma once', '#include <cstdint>', '#ifdef ARDUINO_ARCH_ESP8266', '#include <pgmspace.h>', '#define GD_ATMOS_FLASH PROGMEM', '#else', '#define GD_ATMOS_FLASH', '#endif', 'namespace geekdesk {', 'constexpr int kAtmosphereGrid=61;', 'static const uint8_t kAtmosphereCloud[] GD_ATMOS_FLASH = {']
    lines += ['    ' + ','.join(map(str, values[i:i+24])) + ',' for i in range(0,len(values),24)]
    lines += ['};', '} // namespace geekdesk', '#undef GD_ATMOS_FLASH']
    (ROOT / 'include/geekdesk/WeatherAtmosphere.h').write_text('\n'.join(lines)+'\n')

if __name__ == '__main__':
    main()
