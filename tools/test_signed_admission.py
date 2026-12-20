from pathlib import Path
import shutil
import stat
import tempfile
import unittest
from unittest.mock import patch

import build_wifi_admission as wrapper
import signed_admission as signing


class SigningTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.openssl = shutil.which('openssl')
        if not cls.openssl:
            raise RuntimeError('OpenSSL required for admission tests')
        cls.temp = tempfile.TemporaryDirectory()
        cls.root = Path(cls.temp.name)
        cls.image = cls.root / 'firmware.bin'
        cls.data = b'\xe9' + bytes(range(1, 128))
        cls.image.write_bytes(cls.data)
        cls.directory = cls.root / 'signed'
        cls.result = signing.create_local_pin(cls.image, cls.directory, cls.openssl)
        cls.other = cls.root / 'other'
        signing.create_local_pin(cls.image, cls.other, cls.openssl)

    @classmethod
    def tearDownClass(cls):
        cls.temp.cleanup()

    def verify(self, image=None, manifest=None, signature=None, key=None, output=None):
        if output is None:
            output = self.root / (self._testMethodName + '.h')
        return signing.verify_and_pin(image or self.image, manifest or self.directory / 'manifest.json',
                                      signature or self.directory / 'manifest.sig',
                                      key or self.directory / 'signing-public.pem', output, self.openssl)

    def test_valid_pin(self):
        self.assertEqual(self.result['status'], 'LOCAL_SIGNATURE_VERIFIED_PINNED')
        self.assertEqual(self.result['bytes'], len(self.data))
        self.assertEqual(self.verify()['sha256'], self.result['sha256'])
        self.assertIn('GD_PIN_BYTES = 128u', (self.directory / 'loader_image_pin.h').read_text())
        self.assertEqual(stat.S_IMODE((self.directory / 'loader_image_pin.h').stat().st_mode), 0o600)

    def test_private_key_removed(self):
        self.assertFalse((self.directory / 'signing-private.pem').exists())
        self.assertNotEqual(self.result['public_key_pem_sha256'],
                            signing.hashlib.sha256((self.other / 'signing-public.pem').read_bytes()).hexdigest())

    def test_modified_image(self):
        image = self.root / 'modified.bin'
        image.write_bytes(self.data[:-1] + b'\xff')
        with self.assertRaises(ValueError): self.verify(image=image)

    def test_modified_manifest(self):
        manifest = self.root / 'modified.json'
        manifest.write_bytes((self.directory / 'manifest.json').read_bytes().replace(b'SmallTV-Ultra', b'SmallTV-Other'))
        with self.assertRaises(ValueError): self.verify(manifest=manifest)

    def test_wrong_key(self):
        with self.assertRaises(ValueError): self.verify(key=self.other / 'signing-public.pem')

    def test_modified_signature(self):
        sig = self.root / 'modified.sig'
        data = bytearray((self.directory / 'manifest.sig').read_bytes()); data[0] ^= 1
        sig.write_bytes(data)
        with self.assertRaises(ValueError): self.verify(signature=sig)

    def test_pair_rejects_changed_fs_and_missing_fs(self):
        fs = self.root / 'paired-fs.bin'
        fs.write_bytes(b'F' * signing.FS_CAPACITY)
        directory = self.root / 'paired'
        result = signing.create_local_pin(self.image, directory, self.openssl, fs)
        self.assertEqual(result['littlefs']['bytes'], signing.FS_CAPACITY)
        self.assertIn('GD_FS_PIN_BYTES = 1024000u', (directory / 'loader_image_pin.h').read_text())
        args = (self.image, directory / 'manifest.json', directory / 'manifest.sig',
                directory / 'signing-public.pem', self.root / 'pair-check.h', self.openssl)
        with self.assertRaises(ValueError): signing.verify_and_pin(*args)
        fs.write_bytes(b'G' * signing.FS_CAPACITY)
        with self.assertRaises(ValueError): signing.verify_and_pin(*args, fs)
        fs.write_bytes(b'F' * (signing.FS_CAPACITY-1))
        with self.assertRaises(ValueError): signing.verify_and_pin(*args, fs)

    def test_no_overwrite(self):
        output = self.directory / 'loader_image_pin.h'
        before = output.read_bytes()
        with self.assertRaises(FileExistsError): self.verify(output=output)
        self.assertEqual(output.read_bytes(), before)

    def test_invalid_images(self):
        image = self.root / 'bad.bin'
        for data in (b'', b'\xe9', b'\x00' * 8, b'\xe9' + b'0' * signing.APP_BUILD_BUDGET):
            image.write_bytes(data)
            with self.assertRaises(ValueError): signing.image_manifest(image)


class PipelineTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.path = self.root / 'application/.pio/build/ultra_candidate'
        self.path.mkdir(parents=True)
        self.image = self.path / 'firmware.bin'
        self.image.write_bytes(b'\xe9' + b'1' * 7)
        self.application = wrapper.build.inspect_image(self.image, signing.APP_BUILD_BUDGET)
        (self.path / 'littlefs.bin').write_bytes(b'0' * wrapper.FS_CAPACITY)

    def test_success_order_and_pin(self):
        def loader(root, private, pio, pin):
            self.assertTrue(pin.is_file())
            self.assertIn('GD_PIN_BYTES = 8u', pin.read_text())
            self.assertIn('GD_FS_PIN_BYTES = 1024000u', pin.read_text())
            return {'status': 'BASIC_CHECK_ONLY'}
        with patch.object(wrapper.build, 'build_main', return_value=self.application), \
             patch.object(wrapper.build, 'build_loader', side_effect=loader):
            result = wrapper.pipeline(self.root, self.root, 'pio', shutil.which('openssl'))
        self.assertEqual(result['build_gate'], 'DEPLOYMENT_DRY_RUN_BUILD_PASS')
        self.assertEqual(result['installation'], 'BLOCKED')
        self.assertFalse(result['flash_write_enabled'])
        self.assertEqual(result['littlefs']['bytes'], wrapper.FS_CAPACITY)

    def test_missing_fs_blocks_loader(self):
        (self.path / 'littlefs.bin').unlink()
        with patch.object(wrapper.build, 'build_main', return_value=self.application), \
             patch.object(wrapper.build, 'build_loader') as loader:
            result = wrapper.pipeline(self.root, self.root, 'pio', 'openssl')
        loader.assert_not_called()
        self.assertEqual(result['littlefs']['status'], 'SIZE_OR_FILE_REJECTED')
        self.assertEqual(result['build_gate'], 'BLOCKED')

    def test_changed_image_blocks_loader(self):
        self.image.write_bytes(b'\xe9' + b'2' * 7)
        with patch.object(wrapper.build, 'build_main', return_value=self.application), \
             patch.object(wrapper.build, 'build_loader') as loader:
            result = wrapper.pipeline(self.root, self.root, 'pio', shutil.which('openssl'))
        loader.assert_not_called()
        self.assertEqual(result['admission']['status'], 'IMAGE_CHANGED')

    def test_loader_budget_failure(self):
        with patch.object(wrapper.build, 'build_main', return_value=self.application), \
             patch.object(wrapper.build, 'build_loader', return_value={'status': 'OVER_BUDGET'}):
            result = wrapper.pipeline(self.root, self.root, 'pio', shutil.which('openssl'))
        self.assertEqual(result['build_gate'], 'BLOCKED')
        self.assertEqual(result['installation'], 'BLOCKED')

    def test_main_failure(self):
        with patch.object(wrapper.build, 'build_main', return_value={'status': 'BUILD_OR_READBACK_FAILED'}), \
             patch.object(wrapper.build, 'build_loader') as loader:
            result = wrapper.pipeline(self.root, self.root, 'pio', 'openssl')
        loader.assert_not_called()
        self.assertEqual(result['build_gate'], 'BLOCKED')


if __name__ == '__main__':
    unittest.main()
