from __future__ import annotations

import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "tools" / "prepare_isolated_platformio.py"


class IsolatedPlatformIOTests(unittest.TestCase):
    def run_helper(self, source: Path, target: Path) -> subprocess.CompletedProcess[str]:
        environment = os.environ.copy()
        environment["PLATFORMIO_SOURCE_CORE_DIR"] = str(source)
        environment["PLATFORMIO_CORE_DIR"] = str(target)
        return subprocess.run(
            [sys.executable, str(SCRIPT)],
            cwd=ROOT,
            env=environment,
            text=True,
            capture_output=True,
            check=False,
        )

    def test_fresh_core_without_global_package_cache(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            base = Path(temporary)
            source, target = base / "missing-global-core", base / "project-core"
            result = self.run_helper(source, target)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertTrue((target / "platforms").is_dir())
            self.assertTrue((target / "packages").is_dir())
            self.assertIn("prepared fresh project-local PlatformIO core", result.stdout)

    def test_existing_package_cache_is_copied_and_reused(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            base = Path(temporary)
            source, target = base / "global-core", base / "project-core"
            for directory in (source / "platforms", source / "packages"):
                directory.mkdir(parents=True)
            package_file = source / "packages" / "tool" / "version.txt"
            package_file.parent.mkdir()
            package_file.write_text("pinned\n", encoding="utf-8")

            first = self.run_helper(source, target)
            self.assertEqual(first.returncode, 0, first.stderr)
            copied = target / "packages" / "tool" / "version.txt"
            self.assertEqual(copied.read_text(encoding="utf-8"), "pinned\n")

            marker = target / ".source-platformio-snapshot.sha256"
            before = marker.read_text(encoding="ascii")
            copied.write_text("local extra\n", encoding="utf-8")
            second = self.run_helper(source, target)
            self.assertEqual(second.returncode, 0, second.stderr)
            self.assertEqual(marker.read_text(encoding="ascii"), before)
            self.assertEqual(copied.read_text(encoding="utf-8"), "local extra\n")
            self.assertIn("using project-isolated PlatformIO core", second.stdout)


if __name__ == "__main__":
    unittest.main()
