#!/usr/bin/env python3
"""Verify the dependency-free PPM to PNG gallery helpers."""

import binascii
from pathlib import Path
import struct
import tempfile
import unittest
import zlib

from tools import render_display_gallery as gallery


class DisplayGalleryTests(unittest.TestCase):
    def test_reads_binary_ppm_with_comments_and_crlf(self):
        pixels = bytes((255, 0, 0, 0, 255, 0))
        with tempfile.TemporaryDirectory(prefix="geekdesk-ppm-") as directory:
            path = Path(directory) / "sample.ppm"
            path.write_bytes(b"P6\r\n# test frame\r\n2 1\r\n255\r\n" + pixels)
            self.assertEqual(gallery.read_ppm(path), (2, 1, pixels))

    def test_writes_valid_rgb_png_without_external_packages(self):
        pixels = bytes((1, 2, 3, 4, 5, 6))
        with tempfile.TemporaryDirectory(prefix="geekdesk-png-") as directory:
            path = Path(directory) / "sample.png"
            gallery.write_png(path, 2, 1, pixels)
            raw = path.read_bytes()
        self.assertEqual(raw[:8], b"\x89PNG\r\n\x1a\n")
        offset = 8
        image_data = bytearray()
        while offset < len(raw):
            length = struct.unpack(">I", raw[offset:offset + 4])[0]
            kind = raw[offset + 4:offset + 8]
            payload = raw[offset + 8:offset + 8 + length]
            checksum = struct.unpack(">I", raw[offset + 8 + length:offset + 12 + length])[0]
            self.assertEqual(checksum, binascii.crc32(kind + payload) & 0xffffffff)
            if kind == b"IHDR":
                self.assertEqual(struct.unpack(">IIBBBBB", payload), (2, 1, 8, 2, 0, 0, 0))
            elif kind == b"IDAT":
                image_data.extend(payload)
            elif kind == b"IEND":
                break
            offset += 12 + length
        self.assertEqual(zlib.decompress(image_data), b"\0" + pixels)

    def test_pastes_rgb_rows_at_requested_offset(self):
        background = bytearray(bytes((24, 24, 26)) * 4 * 3)
        source = bytes((255, 0, 0, 0, 255, 0))
        gallery.paste(background, 4, source, 1, 1, 2, 1)
        self.assertEqual(background[(1 * 4 + 1) * 3:(1 * 4 + 3) * 3], source)


if __name__ == "__main__":
    unittest.main(verbosity=2)
