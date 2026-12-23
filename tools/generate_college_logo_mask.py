#!/usr/bin/env python3
"""Generate a compact 4-bit coverage mask from the official vector college mark."""
from pathlib import Path
import argparse
import re


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "assets/college-logo-mark.svg"
OUTPUT = ROOT / "include/geekdesk/CollegeLogoMask.h"
SIDE = 120


def parse_svg(path):
    """Return (navy, gold, contours) from the official mark.svg (absolute M/L/Z paths only)."""
    text = path.read_text(encoding="utf-8")
    fills = re.findall(r'<path d="([^"]+)" fill="(#[0-9A-Fa-f]{6})"', text)
    if len(fills) != 2:
        raise ValueError("mark.svg must hold one background path and one logo path")
    colors = [tuple(int(f[1][i:i + 2], 16) for i in (1, 3, 5)) for f in fills]
    contours = []
    for part in fills[1][0].split("Z"):
        if re.search(r"[^MLZ0-9eE.\- ]", part):
            raise ValueError("unsupported SVG path command")
        points = [(float(a), float(b)) for a, b in re.findall(r"(-?[\d.]+(?:e-?\d+)?) (-?[\d.]+(?:e-?\d+)?)", part)]
        if len(points) > 2:
            contours.append(points)
    return colors[0], colors[1], contours


def rasterize(contours, side, sub=8):
    """Even-odd area coverage (0..15) of the logo cropped to its own bounds."""
    xs = [p[0] for c in contours for p in c]
    ys = [p[1] for c in contours for p in c]
    x0, y0, x1, y1 = min(xs), min(ys), max(xs), max(ys)
    scale = side * sub / max(x1 - x0, y1 - y0)
    # Center the (square) glyph; the mark is symmetric so this keeps the crop exact.
    offx = (side * sub - (x1 - x0) * scale) / 2
    offy = (side * sub - (y1 - y0) * scale) / 2
    edges = []
    for c in contours:
        pts = [((x - x0) * scale + offx, (y - y0) * scale + offy) for x, y in c]
        edges.extend((pts[i], pts[(i + 1) % len(pts)]) for i in range(len(pts)))
    total = side * sub
    counts = [0] * (side * side)
    for row in range(total):
        yc = row + 0.5
        crossings = sorted(a[0] + (yc - a[1]) * (b[0] - a[0]) / (b[1] - a[1])
                           for a, b in edges if (a[1] <= yc) != (b[1] <= yc))
        for left, right in zip(crossings[0::2], crossings[1::2]):
            start, stop = max(0, round(left)), min(total, round(right))
            base = (row // sub) * side
            for sx in range(start, stop):
                counts[base + sx // sub] += 1
    return [min(15, (n * 15 + sub * sub // 2) // (sub * sub)) for n in counts]


def render_header():
    background, logo, contours = parse_svg(SOURCE)
    mask = rasterize(contours, SIDE)
    packed = [(mask[i] << 4) | mask[i + 1] for i in range(0, len(mask), 2)]
    lines = [
        "// Generated from assets/college-logo-mark.svg by tools/generate_college_logo_mask.py.",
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
    parser.add_argument("--check", action="store_true", help="verify the checked-in C++ mask matches the SVG")
    args = parser.parse_args()
    generated = render_header()
    if args.check:
        if not OUTPUT.is_file() or OUTPUT.read_text(encoding="utf-8") != generated:
            raise SystemExit("FAIL: college logo mask does not match the official SVG mark")
        print("PASS: college logo mask matches the official SVG mark.")
    else:
        OUTPUT.write_text(generated, encoding="utf-8")
        print(f"Generated {OUTPUT.relative_to(ROOT)} ({SIDE}x{SIDE}, 4-bit coverage).")


if __name__ == "__main__":
    main()
