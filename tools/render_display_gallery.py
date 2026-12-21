#!/usr/bin/env python3
"""Rebuild PNG previews from native RGB565 render fixtures (no device/Pillow)."""
from pathlib import Path
import binascii
import struct
import subprocess
import zlib

ROOT = Path(__file__).resolve().parents[1]
DESIGN = ROOT / 'design'
RENDERS = DESIGN / 'renders'
GROUPS = {
    'faces': ['analog-day','analog-night','analog-unknown','analog-night-unknown','modular-day','modular-night','modular-extreme','modular-unknown','modular-night-extreme','modular-night-unknown'],
    'display': ['clock-day-new','clock-night-new','home-warning','silence-day','silence-warning','clock-zero','clock-unknown','night-unknown','clock-extreme','cold','stale-weather','clock-double-stale','clock-partly-night','college-logo'],
    'alert': ['alert-yellow','alert-red','alert','alert-yellow-stale','alert-red-stale','alert-stale','alert-partial','alert-partial-stale','alert-preliminary','long-territory','alert-no-time'],
    'weather': ['weather-day','weather-night','weather-stale','weather-empty','weather-extreme','weather-one-hour','weather-rain','weather-after-dark','weather-snow','weather-clear','weather-partly-night','weather-alert'],
}


def read_ppm(path):
    """Read the P6/255 images emitted by the native display tests."""
    raw = path.read_bytes()
    offset = 0

    def token():
        nonlocal offset
        while offset < len(raw):
            if raw[offset] in b" \t\r\n":
                offset += 1
            elif raw[offset] == ord("#"):
                end = raw.find(b"\n", offset)
                offset = len(raw) if end < 0 else end + 1
            else:
                break
        start = offset
        while offset < len(raw) and raw[offset] not in b" \t\r\n#":
            offset += 1
        if start == offset:
            raise ValueError(f'Malformed PPM header: {path.name}')
        value = raw[start:offset]
        if offset < len(raw) and raw[offset] == ord("#"):
            end = raw.find(b"\n", offset)
            offset = len(raw) if end < 0 else end + 1
        elif offset < len(raw):
            if raw[offset:offset + 2] == b"\r\n":
                offset += 2
            else:
                offset += 1
        return value

    if token() != b"P6":
        raise ValueError(f'Expected binary PPM: {path.name}')
    width, height, maximum = int(token()), int(token()), int(token())
    if width <= 0 or height <= 0 or maximum != 255:
        raise ValueError(f'Unsupported PPM dimensions or depth: {path.name}')
    pixels = raw[offset:]
    if len(pixels) != width * height * 3:
        raise ValueError(f'Unexpected PPM pixel length: {path.name}')
    return width, height, pixels


def png_chunk(kind, payload):
    body = kind + payload
    return struct.pack('>I', len(payload)) + body + struct.pack('>I', binascii.crc32(body) & 0xffffffff)


def write_png(path, width, height, pixels):
    stride = width * 3
    raw = b''.join(b'\0' + pixels[y * stride:(y + 1) * stride] for y in range(height))
    image = (b'\x89PNG\r\n\x1a\n' +
             png_chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 2, 0, 0, 0)) +
             png_chunk(b'IDAT', zlib.compress(raw, 6)) + png_chunk(b'IEND', b''))
    path.write_bytes(image)


def paste(canvas, canvas_width, source, x, y, width, height):
    source_width = width
    for row in range(height):
        start = ((y + row) * canvas_width + x) * 3
        source_start = row * source_width * 3
        canvas[start:start + source_width * 3] = source[source_start:source_start + source_width * 3]

def main():
    subprocess.run([str(ROOT/'run-native-tests.sh'), str(RENDERS)], cwd=ROOT, check=True)
    for source in sorted(RENDERS.glob('*.ppm')):
        width, height, pixels = read_ppm(source)
        if (width, height) != (240, 240):
            raise ValueError(f'Unexpected frame dimensions: {source.name}')
        write_png(source.with_suffix('.png'), width, height, pixels)
    for group,names in GROUPS.items():
        width, rows = 3*240+4*12, (len(names)+2)//3
        height = rows*240+(rows+1)*12
        gallery = bytearray(bytes((24,24,26)) * width * height)
        for i,name in enumerate(names):
            image_width, image_height, pixels = read_ppm(RENDERS/(name+'.ppm'))
            if (image_width, image_height) != (240, 240):
                raise ValueError(f'Unexpected frame dimensions: {name}.ppm')
            paste(gallery, width, pixels, 12+(i%3)*252, 12+(i//3)*252, image_width, image_height)
            if group in ('alert','weather'):
                write_png(DESIGN/(group+'-renders')/(name+'.png'), image_width, image_height, pixels)
        write_png(DESIGN/(group+'-gallery.png'), width, height, gallery)

if __name__=='__main__':
    main()
