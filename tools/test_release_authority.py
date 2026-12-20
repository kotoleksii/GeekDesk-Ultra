import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import build_wifi_admission as pipeline
import build_wifi_candidate as build
from release_authority import initialize, reserve, MAX_REVISION, store_state


class ReleaseAuthorityTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.directory = self.root/'authority'
        self.openssl = shutil.which('openssl')
        initialize(self.directory,self.openssl)

    def reservation(self):
        return reserve(self.directory,self.openssl)

    def image(self, name, suffix=b'a'):
        path = self.root/name
        path.write_bytes(b'\xe9'+suffix*1024)
        return path

    def test_same_key_different_revision_and_cross_verification(self):
        for n in (2,3):
            with self.reservation() as r:
                self.assertEqual(r.revision,n)
                out = self.root/f'r{n}'
                r.prepare(out)
                report = r.sign(self.image(f'i{n}',bytes([n])),out)
                self.assertEqual(report['revision_floor'],n)
                self.assertEqual(report['release_revision'],n)
                self.assertIn(f'GD_OTA_REVISION_FLOOR {n}u',(out/'OtaLocal.h').read_text())
                self.assertEqual(int.from_bytes((out/'release-manifest.bin').read_bytes()[8:12],'big'),n)
                with self.assertRaises(ValueError): r.sign(self.image('duplicate'),out)
                if n==2: fingerprint,modulus=r.fingerprint,r.modulus
                else: self.assertEqual((r.fingerprint,r.modulus),(fingerprint,modulus))
        for n in (2,3):
            out=self.root/f'r{n}'
            subprocess.run([self.openssl,'dgst','-sha256','-verify',str(self.directory/'signing-public.pem'),'-signature',str(out/'release-signature.bin'),str(out/'release-manifest.bin')],check=True,capture_output=True)
            self.assertFalse((out/'signing-private.pem').exists())

    def test_failed_build_consumes_revision(self):
        with self.assertRaises(RuntimeError):
            with self.reservation() as r:
                self.assertEqual(r.revision,2)
                raise RuntimeError('mock failure')
        with self.reservation() as r: self.assertEqual(r.revision,3)

    def test_concurrent_reservation_rejected(self):
        with self.reservation() as first:
            with self.assertRaises(BlockingIOError):
                with self.reservation(): self.fail('lock not held')
            self.assertEqual(first.revision,2)
        with self.reservation() as r: self.assertEqual(r.revision,3)

    def test_reinitialization_rejected(self):
        before=(self.directory/'signing-private.pem').read_bytes()
        with self.assertRaises(FileExistsError): initialize(self.directory,self.openssl)
        self.assertEqual(before,(self.directory/'signing-private.pem').read_bytes())

    def test_missing_state_rejected(self):
        (self.directory/'state.json').unlink()
        with self.assertRaises(OSError):
            with self.reservation(): self.fail('missing state accepted')

    def test_missing_key_rejected(self):
        (self.directory/'signing-private.pem').unlink()
        with self.assertRaises(OSError):
            with self.reservation(): self.fail('missing key accepted')

    def test_corrupted_state_rejected(self):
        (self.directory/'state.json').write_text('not json')
        with self.assertRaises(ValueError):
            with self.reservation(): self.fail('corrupted state accepted')

    def test_fingerprint_mismatch_rejected(self):
        state=json.loads((self.directory/'state.json').read_text());state['fingerprint']='0'*64
        store_state(self.directory,state)
        with self.assertRaises(ValueError):
            with self.reservation(): self.fail('wrong fingerprint accepted')

    def test_key_mismatch_rejected(self):
        other=self.root/'other';initialize(other,self.openssl)
        shutil.copyfile(other/'signing-private.pem',self.directory/'signing-private.pem')
        with self.assertRaises(ValueError):
            with self.reservation(): self.fail('wrong private key accepted')

    def test_permissions_and_symlink_rejected(self):
        key=self.directory/'signing-private.pem';key.chmod(0o644)
        with self.assertRaises(ValueError):
            with self.reservation(): self.fail('permissive key accepted')
        key.chmod(0o600);moved=self.root/'moved';key.rename(moved);key.symlink_to(moved)
        with self.assertRaises(ValueError):
            with self.reservation(): self.fail('symlink accepted')

    def test_exhaustion_and_invalid_revision_rejected(self):
        state=json.loads((self.directory/'state.json').read_text())
        for bad in (MAX_REVISION,0,True,-1,'2'):
            state['last_reserved']=bad;store_state(self.directory,state)
            with self.assertRaises(ValueError):
                with self.reservation(): self.fail('bad revision accepted')

    def test_pipeline_uses_same_authority_for_both_signatures(self):
        private=self.root/'workspace';path=private/'application/.pio/build/ultra_candidate';path.mkdir(parents=True)
        image=path/'firmware.bin';image.write_bytes(b'\xe9'+b'X'*1024);fs=path/'littlefs.bin';fs.write_bytes(b'F'*pipeline.FS_CAPACITY)
        data=build.inspect_image(image,build.APP_BUILD_BUDGET)
        with self.reservation() as r:
            with patch.object(build,'build_main',side_effect=[dict(data),dict(data)]) as main,patch.object(build,'build_loader',return_value={'status':'BASIC_CHECK_ONLY'}):
                report=pipeline.pipeline(self.root,private,'pio',self.openssl,recovery=True,ota_test=True,unified=True,release=r)
            self.assertEqual(report['build_gate'],'RELEASE_AUTHORITY_BUILD_PASS')
            self.assertEqual(report['stage'],'8A.W5.2');self.assertFalse(report['flash_write_enabled']);self.assertEqual(report['installation'],'BLOCKED')
            self.assertEqual(report['release_authority']['public_key_pem_sha256'],r.fingerprint)
            self.assertEqual(report['admission']['public_key_pem_sha256'],r.fingerprint)
            self.assertEqual(report['ota_verification']['public_key_pem_sha256'],r.fingerprint)
            self.assertEqual(main.call_args_list[1].kwargs['ota_header'],private/'release/OtaLocal.h')
        self.assertTrue((self.directory/'signing-private.pem').is_file())
        self.assertFalse(list(private.rglob('signing-private.pem')))

    def test_authority_rejects_non_unified_pipeline(self):
        with self.reservation() as r:
            result=pipeline.pipeline(self.root,self.root,'pio',self.openssl,release=r)
            self.assertEqual(result['build_gate'],'BLOCKED_LOCAL_ERROR')


if __name__=='__main__': unittest.main()
