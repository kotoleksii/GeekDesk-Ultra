#!/usr/bin/env python3
"""Verify the public LittleFS staging allowlist and CA bundle copy."""

import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from tools import prepare_littlefs


class LittleFsStagingTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="geekdesk-littlefs-")
        self.staging = Path(self.temporary.name) / "fs-data"

    def tearDown(self):
        self.temporary.cleanup()

    def test_stages_public_assets_and_pinned_trust_store(self):
        with patch.object(prepare_littlefs, "STAGING", self.staging):
            prepare_littlefs.main()
        expected = {
            Path("certs.ar"),
            Path("www/index.html"),
            Path("www/assets/clock.png"),
            Path("www/assets/college-logo.png"),
            Path("www/assets/analog.png"),
            Path("www/assets/modular.png"),
            Path("www/assets/night.png"),
            Path("www/assets/weather-day.png"),
            Path("www/assets/alert.png"),
            Path("www/assets/alert-yellow.png"),
            Path("www/assets/alert-red.png"),
        }
        actual = {path.relative_to(self.staging) for path in self.staging.rglob("*") if path.is_file()}
        self.assertEqual(actual, expected)
        self.assertEqual((self.staging / "certs.ar").read_bytes(), (prepare_littlefs.ROOT / "assets/certs.ar").read_bytes())
        for path in (self.staging, *self.staging.rglob("*")):
            self.assertEqual(path.stat().st_mtime, prepare_littlefs.SOURCE_DATE_EPOCH)

    def test_rejects_unlisted_file_before_staging(self):
        self.staging.mkdir(parents=True)
        secret = self.staging / "local.json"
        secret.write_text("must not enter candidate", encoding="utf-8")
        with patch.object(prepare_littlefs, "STAGING", self.staging):
            with self.assertRaisesRegex(SystemExit, "непогоджені файли"):
                prepare_littlefs.main()
        self.assertEqual(secret.read_text(encoding="utf-8"), "must not enter candidate")

    def test_rejects_symlink_before_staging(self):
        self.staging.mkdir(parents=True)
        external = Path(self.temporary.name) / "outside.json"
        external.write_text("must not enter candidate", encoding="utf-8")
        (self.staging / "outside.json").symlink_to(external)
        with patch.object(prepare_littlefs, "STAGING", self.staging):
            with self.assertRaisesRegex(SystemExit, "непогоджені файли"):
                prepare_littlefs.main()


if __name__ == "__main__":
    unittest.main(verbosity=2)
