import hashlib
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import build_wifi_installation as w


class InstallerBuildTest(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.addCleanup(self.tmp.cleanup)
        self.path=Path(self.tmp.name)
        self.app=self.path/'application/.pio/build/ultra_candidate/firmware.bin'
        self.loader=self.path/'loader/.pio/build/loader_candidate/firmware.bin'
        self.fs=self.app.with_name('littlefs.bin')
        for p in (self.app,self.loader):p.parent.mkdir(parents=True)
        self.app.write_bytes(b'\xe9\x01\x02\x40'+b'A'*(578496-4))
        self.loader.write_bytes(b'\xe9\x01\x02\x40'+b'L'*(282928-4))
        self.fs.write_bytes(b'F'*w.FS_BYTES)
        self.refresh()

    def refresh(self):
        self.report={}
        for name,p in [('application',self.app),('loader',self.loader),('littlefs',self.fs)]:
            data=p.read_bytes();self.report[name]={'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()}

    def test_matching_headers(self):
        r=w.describe_candidate(self.report,self.path)
        self.assertEqual(r['header_check'],'MATCH_ONLY');self.assertEqual(r['target_write'],'BLOCKED')
        self.assertEqual(r['activation'],'PROPOSAL_ONLY');self.assertEqual(r['target_runtime_verification'],'NOT_RUN')
        self.assertEqual(r['littlefs_stage'][1],r['firmware_stage'][0]);self.assertGreaterEqual(r['littlefs_stage'][0],r['loader_end'])

    def test_mode_mismatch(self):
        data=bytearray(self.app.read_bytes());data[2]=3;self.app.write_bytes(data);self.refresh()
        self.assertTrue(w.describe_candidate(self.report,self.path)['header_check'].startswith('BLOCKED'))

    def test_frequency_mismatch(self):
        data=bytearray(self.app.read_bytes());data[3]=0x4f;self.app.write_bytes(data);self.refresh()
        self.assertTrue(w.describe_candidate(self.report,self.path)['header_check'].startswith('BLOCKED'))

    def test_both_wrong_size(self):
        for p in (self.app,self.loader):
            data=bytearray(p.read_bytes());data[3]=0x20;p.write_bytes(data)
        self.refresh();self.assertTrue(w.describe_candidate(self.report,self.path)['header_check'].startswith('BLOCKED'))

    def test_changed_app(self):
        data=bytearray(self.app.read_bytes());data[-1]^=1;self.app.write_bytes(data)
        with self.assertRaises(ValueError):w.describe_candidate(self.report,self.path)

    def test_changed_loader(self):
        self.loader.unlink()
        with self.assertRaises(ValueError):w.describe_candidate(self.report,self.path)

    def test_changed_fs(self):
        data=bytearray(self.fs.read_bytes());data[-1]^=1;self.fs.write_bytes(data)
        with self.assertRaises(ValueError):w.describe_candidate(self.report,self.path)

    def test_wrong_magic(self):
        data=bytearray(self.app.read_bytes());data[0]=0;self.app.write_bytes(data);self.refresh()
        with self.assertRaises(ValueError):w.describe_candidate(self.report,self.path)

    def test_blocked_toolchain_does_not_reserve(self):
        with patch.object(w.shutil,'which',return_value=None),patch.object(w,'reserve') as reserve:
            self.assertEqual(w.main([]),2);reserve.assert_not_called()


if __name__=='__main__': unittest.main()
