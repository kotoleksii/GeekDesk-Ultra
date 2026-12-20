import os
from pathlib import Path
import re
import shutil
import stat
import subprocess
import sys
import tempfile
import unittest

SCRIPT = Path(__file__).resolve().parents[1] / 'create-local-config.py'

class LocalConfigTest(unittest.TestCase):
    def test_private_unique_and_no_overwrite(self):
        with tempfile.TemporaryDirectory() as root:
            keys = []
            for name in ('a', 'b'):
                directory = Path(root) / name
                (directory / 'include').mkdir(parents=True)
                script = directory / SCRIPT.name
                shutil.copyfile(SCRIPT, script)
                result = subprocess.run([sys.executable, str(script)], capture_output=True, text=True)
                self.assertEqual(result.returncode, 0)
                config = directory / 'include' / 'loader_local.h'
                text = config.read_text()
                pair = re.findall(r'"([0-9a-f]{32})"', text)
                self.assertEqual(len(pair), 2)
                self.assertNotEqual(*pair)
                for key in pair:
                    self.assertNotIn(key, result.stdout + result.stderr)
                key = pair[0]
                if os.name == 'posix':
                    self.assertEqual(stat.S_IMODE(config.stat().st_mode), 0o600)
                second = subprocess.run([sys.executable, str(script)], capture_output=True, text=True)
                self.assertNotEqual(second.returncode, 0)
                self.assertEqual(config.read_text(), text)
                keys.append(key)
            self.assertNotEqual(*keys)

if __name__ == '__main__':
    unittest.main()
