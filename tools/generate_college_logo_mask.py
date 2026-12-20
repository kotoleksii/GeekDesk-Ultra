#!/usr/bin/env python3
"""Generate a compact 4-bit RGB coverage mask from the supplied college PNG."""
from pathlib import Path
import argparse
import struct
import zlib


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "assets/college-logo-mark.png"
OUTPUT = ROOT / "include/geekdesk/CollegeLogoMask.h"
SIDE = 120


def decode_png(path):
    data = path.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("logo source is not a PNG")
    offset = 8
    compressed = bytearray()
    width = height = bit_depth = color_type = None
    while offset < len(data):
        length = struct.unpack_from(">I", data, offset)[0]
        kind = data[offset + 4:offset + 8]
        payload = data[offset + 8:offset + 8 + length]
        offset += length + 12
        if kind == b"IHDR":
            width, height, bit_depth, color_type, compression, filtering, interlace = struct.unpack(">IIBBBBB", payload)
            if bit_depth != 8 or color_type != 2 or compression or filtering or interlace:
                raise ValueError("logo PNG must be non-interlaced 8-bit RGB")
        elif kind == b"IDAT":
            compressed.extend(payload)
        elif kind == b"IEND":
            break
    if not width or not height:
        raise ValueError("logo PNG header is missing")

    bpp = 3
    stride = width * bpp
    raw = zlib.decompress(compressed)
    rows = []
    previous = bytearray(stride)
    cursor = 0
    for _ in range(height):
        mode = raw[cursor]
        cursor += 1
        row = bytearray(raw[cursor:cursor + stride])
        cursor += stride
        for i in range(stride):
            left = row[i - bpp] if i >= bpp else 0
            up = previous[i]
            upper_left = previous[i - bpp] if i >= bpp else 0
            if mode == 1:
                predictor = left
            elif mode == 2:
                predictor = up
            elif mode == 3:
                predictor = (left + up) // 2
            elif mode == 4:
                estimate = left + up - upper_left
                da, db, dc = abs(estimate - left), abs(estimate - up), abs(estimate - upper_left)
                predictor = left if da <= db and da <= dc else up if db <= dc else upper_left
            elif mode == 0:
                predictor = 0
            else:
                raise ValueError("unsupported PNG filter")
            row[i] = (row[i] + predictor) & 255
        rows.append(row)
        previous = row

    background = tuple(rows[0][:3])
    histogram = {}
    for row in rows:
        for x in range(width):
            color = tuple(row[x * 3:x * 3 + 3])
            histogram[color] = histogram.get(color, 0) + 1
    logo = max((color for color in histogram if color != background), key=histogram.get)
    vector = tuple(logo[i] - background[i] for i in range(3))
    denominator = sum(value * value for value in vector)
    alpha = []
    for row in rows:
        output = []
        for x in range(width):
            color = row[x * 3:x * 3 + 3]
            numerator = sum((color[i] - background[i]) * vector[i] for i in range(3))
            output.append(max(0, min(15, (numerator * 15 + denominator // 2) // denominator)))
        alpha.append(output)
    return width, height, background, logo, alpha


def resize_mask(width, height, source):
    result = []
    unit = width / SIDE
    for y in range(SIDE):
        top, bottom = y * unit, (y + 1) * unit
        for x in range(SIDE):
            left, right = x * unit, (x + 1) * unit
            weighted = total = 0.0
            for sy in range(int(top), min(height, int(bottom + 1))):
                wy = max(0.0, min(bottom, sy + 1.0) - max(top, float(sy)))
                for sx in range(int(left), min(width, int(right + 1))):
                    wx = max(0.0, min(right, sx + 1.0) - max(left, float(sx)))
                    weight = wx * wy
                    weighted += source[sy][sx] * weight
                    total += weight
            result.append(int(weighted / total + 0.5))
    return result


def render_header():
    width, height, background, logo, source = decode_png(SOURCE)
    if width != height:
        raise ValueError("college logo source must be square")
    mask = resize_mask(width, height, source)
    packed = [(mask[i] << 4) | mask[i + 1] for i in range(0, len(mask), 2)]
    lines = [
        "// Generated from assets/college-logo-mark.png by tools/generate_college_logo_mask.py.",
        f"// RGB source colors: navy {background}; gold {logo}.",
        "#pragma once",
        "#include <cstdint>",
        "#ifdef ARDUINO_ARCH_ESP8266",
        "#include <pgmspace.h>",
        "#define GD_LOGO_FLASH PROGMEM",
        "#else",
        "#define GD_LOGO_FLASH",
        "#endif",
        "namespace geekdesk {",
        f"constexpr unsigned kCollegeLogoMaskSide = {SIDE};",
        "static const uint8_t kCollegeLogoMask[] GD_LOGO_FLASH = {",
    ]
    for start in range(0, len(packed), 24):
        lines.append("    " + ",".join(str(value) for value in packed[start:start + 24]) + ",")
    lines.extend(["};", "} // namespace geekdesk", "#undef GD_LOGO_FLASH", ""])
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true", help="verify the checked-in C++ mask matches the PNG")
    args = parser.parse_args()
    generated = render_header()
    if args.check:
        if not OUTPUT.is_file() or OUTPUT.read_text(encoding="utf-8") != generated:
            raise SystemExit("FAIL: college logo mask does not match the supplied PNG")
        print("PASS: college logo mask matches the supplied PNG.")
    else:
        OUTPUT.write_text(generated, encoding="utf-8")
        print(f"Generated {OUTPUT.relative_to(ROOT)} ({SIDE}x{SIDE}, 4-bit coverage).")


if __name__ == "__main__":
    main()
