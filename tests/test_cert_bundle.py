#!/usr/bin/env python3
"""Validate the pinned public BearSSL CA archive without network access."""

import hashlib
import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
MANIFEST = json.loads((ROOT / "assets/certs-manifest.json").read_text(encoding="utf-8"))
ARCHIVE = (ROOT / "assets" / MANIFEST["archive"]).read_bytes()


def archive_members(data):
    if not data.startswith(b"!<arch>\n"):
        raise ValueError("invalid ar archive signature")
    members = []
    offset = 8
    while offset < len(data):
        header = data[offset:offset + 60]
        if len(header) != 60 or header[58:60] != b"`\n":
            raise ValueError("invalid ar member header")
        name = header[:16].decode("ascii").strip().rstrip("/")
        try:
            size = int(header[48:58].decode("ascii").strip())
        except ValueError as error:
            raise ValueError("invalid ar member length") from error
        start = offset + 60
        end = start + size
        payload = data[start:end]
        if len(payload) != size:
            raise ValueError("truncated ar member")
        members.append((name, payload))
        offset = end + (size & 1)
    if offset != len(data):
        raise ValueError("invalid ar alignment")
    return members


class CertBundleTests(unittest.TestCase):
    def test_archive_matches_pinned_manifest(self):
        self.assertEqual(len(ARCHIVE), MANIFEST["bytes"])
        self.assertEqual(hashlib.sha256(ARCHIVE).hexdigest(), MANIFEST["sha256"])

    def test_archive_has_expected_number_of_unique_members(self):
        members = archive_members(ARCHIVE)
        self.assertEqual(len(members), MANIFEST["certificate_count"])
        names = [name for name, _ in members]
        self.assertEqual(len(names), len(set(names)))

    def test_members_are_nonempty_der_certificates(self):
        for name, payload in archive_members(ARCHIVE):
            with self.subTest(member=name):
                self.assertTrue(name.startswith("ca_") and name.endswith(".der"))
                self.assertGreater(len(payload), 128)
                self.assertEqual(payload[0], 0x30)

    def test_parser_rejects_truncated_archive(self):
        with self.assertRaises(ValueError):
            archive_members(ARCHIVE[:-8])


if __name__ == "__main__":
    unittest.main(verbosity=2)
