import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

import build_wifi_candidate as build


class BuildGateTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.path = Path(self.tmp.name)
        self.image = self.path / 'firmware.bin'

    def test_missing(self):
        self.assertEqual(build.inspect_image(self.image, 8)['status'], 'MISSING')

    def test_exact_budget(self):
        self.image.write_bytes(b'\xe9' + b'\0' * 7)
        result = build.inspect_image(self.image, 8)
        self.assertEqual(result['status'], 'BASIC_CHECK_ONLY')
        self.assertEqual(result['budget_remaining_bytes'], 0)
        self.assertEqual(len(result['sha256']), 64)

    def test_over_budget(self):
        self.image.write_bytes(b'\xe9' + b'\0' * 8)
        self.assertEqual(build.inspect_image(self.image, 8)['status'], 'OVER_BUDGET')

    def test_bad_header(self):
        self.image.write_bytes(b'\x00' * 8)
        self.assertEqual(build.inspect_image(self.image, 8)['status'], 'HEADER_REJECTED')

    def test_short_header(self):
        self.image.write_bytes(b'\xe9')
        self.assertEqual(build.inspect_image(self.image, 8)['status'], 'HEADER_REJECTED')

    def test_wrong_toolchain(self):
        with patch.object(build.subprocess, 'run') as run:
            run.return_value.returncode = 0
            run.return_value.stdout = 'PlatformIO Core, version 6.1.19\n'
            self.assertFalse(build.toolchain_matches('pio'))
            run.return_value.stdout = build.PIO_VERSION + '\n'
            self.assertTrue(build.toolchain_matches('pio'))

    def test_private_loader_orchestration(self):
        commands = []
        def fake_run(args, cwd, log, env=None):
            commands.append(args)
            if args[0] == sys.executable:
                # Real generator; its test checks permissions and non-disclosure.
                return build.subprocess.run(args, cwd=cwd, capture_output=True).returncode
            output = cwd / '.pio/build/loader_candidate'
            output.mkdir(parents=True, exist_ok=True)
            (output / 'firmware.bin').write_bytes(b'\xe9' + b'\0' * 7)
            (output / 'firmware.elf').touch()
            return 0
        with patch.object(build, 'private_run', side_effect=fake_run):
            result = build.build_loader(build.ROOT, self.path, '/fake/pio')
        self.assertEqual(result['status'], 'BASIC_CHECK_ONLY')
        self.assertTrue((self.path / 'loader/include/loader_local.h').exists())
        self.assertEqual(commands[1:], [['/fake/pio', 'run', '-e', 'loader_candidate'],
                                       ['/fake/pio', 'run', '-e', 'loader_candidate', '-t', 'size']])
        self.assertNotIn('GD_LOADER_AP_KEY', str(result))
        self.assertFalse((build.ROOT / 'migration-loader/include/loader_local.h').exists())

    def test_loader_build_failure(self):
        with patch.object(build, 'private_run', side_effect=[0, 1]):
            result = build.build_loader(build.ROOT, self.path, '/fake/pio')
        self.assertEqual(result['status'], 'BUILD_FAILED')

    def test_missing_elf(self):
        with patch.object(build, 'private_run', return_value=0):
            result = build.build_loader(build.ROOT, self.path, '/fake/pio')
        self.assertEqual(result['status'], 'ELF_MISSING')

    def test_size_report_mutation(self):
        def fake_run(args, cwd, log, env=None):
            if args[0] == sys.executable:
                return 0
            output = cwd / '.pio/build/loader_candidate'
            output.mkdir(parents=True, exist_ok=True)
            (output / 'firmware.bin').write_bytes(b'\xe9' + (b'\x01' if '-t' in args else b'\x00') * 7)
            (output / 'firmware.elf').touch()
            return 0
        with patch.object(build, 'private_run', side_effect=fake_run):
            self.assertEqual(build.build_loader(build.ROOT, self.path, '/fake/pio')['status'],
                             'IMAGE_CHANGED_AFTER_SIZE')

    def test_main_fresh_workspace(self):
        def fake_run(args, cwd, log, env=None):
            self.assertEqual(cwd, self.path / 'application')
            self.assertEqual(args, ['sh', 'build-candidate.sh'])
            self.assertEqual(env['PIO'], '/fake/pio')
            self.assertFalse((cwd / '.pio').exists())
            self.assertTrue((cwd / 'assets/certs.ar').is_file())
            output = cwd / '.pio/build/ultra_candidate'
            output.mkdir(parents=True)
            (output / 'firmware.bin').write_bytes(b'\xe9' + b'\0' * 7)
            return 0
        with patch.object(build, 'private_run', side_effect=fake_run):
            self.assertEqual(build.build_main(build.ROOT, self.path, '/fake/pio')['status'], 'BASIC_CHECK_ONLY')

    def test_main_failure(self):
        with patch.object(build, 'private_run', return_value=1):
            self.assertEqual(build.build_main(build.ROOT, self.path, '/fake/pio')['status'], 'BUILD_OR_READBACK_FAILED')


if __name__ == '__main__':
    unittest.main()
