#!/usr/bin/env python3
"""Refresh docs/images/screens from the native renderer (no device, no Pillow)."""
from pathlib import Path
import subprocess
import tempfile

from render_display_gallery import read_ppm, write_png

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / 'docs/images/screens'
SCALE = 2
FRAMES = {
    'home': 'clock-day-new',
    'home-unknown': 'clock-unknown',
    'weather': 'weather-day',
    'alert-red': 'alert-red',
    'alert-yellow': 'alert-yellow',
    'alert-stale': 'alert-red-stale',
    'college': 'college-logo',
    'silence': 'silence-day',
}


def enlarge(width, height, pixels, scale):
    """Repeat whole pixels, so the published image shows exactly what the panel draws."""
    rows = []
    for y in range(height):
        row = pixels[y * width * 3:(y + 1) * width * 3]
        wide = b''.join(row[x:x + 3] * scale for x in range(0, len(row), 3))
        rows.append(wide * scale)
    return width * scale, height * scale, b''.join(rows)


def main():
    OUTPUT.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as frames:
        subprocess.run([str(ROOT / 'run-native-tests.sh'), frames], cwd=ROOT, check=True)
        for name, frame in FRAMES.items():
            write_png(OUTPUT / f'{name}.png', *enlarge(*read_ppm(Path(frames) / f'{frame}.ppm'), SCALE))


if __name__ == '__main__':
    main()
