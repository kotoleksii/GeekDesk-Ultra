import hashlib
import os
from pathlib import Path
import shutil
import tempfile
import unittest

from tools.prepare_private_littlefs import (
    ASSETS, FLASH_SIZE, FS_OFFSET, FS_SIZE, ROOT, PreparationError,
    contents, prepare, run_mklittlefs,
)
from tools.verify_factory_backup import BackupVerificationError


LOCAL_TOOL = ROOT / ".pio/platformio-core/packages/tool-mklittlefs/mklittlefs"
TOOL = os.environ.get("MKLITTLEFS") or (str(LOCAL_TOOL) if LOCAL_TOOL.is_file() else shutil.which("mklittlefs"))


class PrivateLittleFsTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.first = self.root / "a.bin"
        self.second = self.root / "b.bin"
        self.output = self.root / "candidate.bin"

    def tearDown(self):
        self.temp.cleanup()

    def test_rejects_mismatched_or_incomplete_backups(self):
        self.first.write_bytes(bytes(FLASH_SIZE))
        self.second.write_bytes(bytes(FLASH_SIZE - 1) + b"x")
        with self.assertRaises(PreparationError):
            prepare(self.first, self.second, self.output, "unused")
        self.second.write_bytes(b"short")
        with self.assertRaises(BackupVerificationError):
            prepare(self.first, self.second, self.output, "unused")
        self.assertFalse(self.output.exists())

    def test_rejects_same_file_and_nonprivate_or_repository_output(self):
        self.first.write_bytes(bytes(FLASH_SIZE))
        os.link(self.first, self.second)
        with self.assertRaises(BackupVerificationError):
            prepare(self.first, self.second, self.output, "unused")
        with self.assertRaises(PreparationError):
            prepare(self.first, self.second, ROOT / "candidate.bin", "unused")
        self.root.chmod(0o755)
        try:
            with self.assertRaises(PreparationError):
                prepare(self.first, self.second, self.output, "unused")
        finally:
            self.root.chmod(0o700)
        self.assertFalse(self.output.exists())

    @unittest.skipUnless(TOOL, "mklittlefs is needed for the synthetic image round trip")
    def test_preserves_private_and_unrelated_files(self):
        source = self.root / "source"
        source.mkdir()
        private = {
            Path("local.json"): b'{"example":"synthetic"}',
            Path("admin.crt.pem"): b"synthetic certificate",
            Path("admin.key.pem"): b"synthetic key",
            Path("certs.ar"): b"synthetic archive",
            Path("gd-state-a.bin"): bytes(range(256)),
            Path("www/assets/unrelated.png"): b"synthetic unrelated asset",
            Path("www/index.html"): b"old page",
        }
        for relative, data in private.items():
            target = source / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
        image = self.root / "fs.bin"
        run_mklittlefs(TOOL, "-c", source, image)
        self.assertEqual(image.stat().st_size, FS_SIZE)
        flash = bytearray(b"\xff" * FLASH_SIZE)
        flash[FS_OFFSET:FS_OFFSET + FS_SIZE] = image.read_bytes()
        self.first.write_bytes(flash)
        self.second.write_bytes(flash)
        size, digest = prepare(self.first, self.second, self.output, TOOL)
        self.assertEqual(size, FS_SIZE)
        self.assertEqual(digest, hashlib.sha256(self.output.read_bytes()).hexdigest())
        self.assertEqual(self.output.stat().st_mode & 0o777, 0o600)
        readback = self.root / "readback"
        readback.mkdir()
        run_mklittlefs(TOOL, "-u", readback, self.output)
        expected = dict(private)
        expected[Path("www/index.html")] = (ROOT / "web/index.html").read_bytes()
        for name, path in ASSETS.items():
            expected[Path("www/assets") / name] = path.read_bytes()
        self.assertEqual(contents(readback), expected)
        with self.assertRaises(PreparationError):
            prepare(self.first, self.second, self.output, TOOL)


if __name__ == "__main__":
    unittest.main()
