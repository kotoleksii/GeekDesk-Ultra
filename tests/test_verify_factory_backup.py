import tempfile
import subprocess
import sys
import unittest
from pathlib import Path

from tools.verify_factory_backup import BackupVerificationError, verify_factory_backups


class FactoryBackupVerificationTests(unittest.TestCase):
    def setUp(self):
        self.temp_dir = tempfile.TemporaryDirectory()
        self.root = Path(self.temp_dir.name)
        self.first = self.root / "factory-a.bin"
        self.second = self.root / "factory-b.bin"
        self.payload = bytes(range(32))
        self.first.write_bytes(self.payload)
        self.second.write_bytes(self.payload)

    def tearDown(self):
        self.temp_dir.cleanup()

    def test_matching_independent_files(self):
        first_hash, second_hash = verify_factory_backups(self.first, self.second, 32)
        self.assertEqual(first_hash, second_hash)

    def test_different_images_have_different_hashes(self):
        self.second.write_bytes(self.payload[:-1] + b"\xff")
        first_hash, second_hash = verify_factory_backups(self.first, self.second, 32)
        self.assertNotEqual(first_hash, second_hash)

    def test_rejects_wrong_size(self):
        with self.assertRaises(BackupVerificationError):
            verify_factory_backups(self.first, self.second, 33)

    def test_rejects_the_same_file_twice(self):
        with self.assertRaises(BackupVerificationError):
            verify_factory_backups(self.first, self.first, 32)

    def test_rejects_missing_file(self):
        with self.assertRaises(FileNotFoundError):
            verify_factory_backups(self.first, self.root / "missing.bin", 32)

    def test_cli_reports_matching_copies(self):
        script = Path(__file__).resolve().parents[1] / "tools" / "verify_factory_backup.py"
        result = subprocess.run(
            [sys.executable, str(script), "--expected-size", "32", str(self.first), str(self.second)],
            check=False, capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("Копія A SHA-256:", result.stdout)
        self.assertIn("Копії побайтно збігаються", result.stdout)

    def test_cli_returns_failure_for_different_copies(self):
        self.second.write_bytes(self.payload[:-1] + b"\xff")
        script = Path(__file__).resolve().parents[1] / "tools" / "verify_factory_backup.py"
        result = subprocess.run(
            [sys.executable, str(script), "--expected-size", "32", str(self.first), str(self.second)],
            check=False, capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 1)
        self.assertIn("резервні копії відрізняються", result.stderr)


if __name__ == "__main__":
    unittest.main()
