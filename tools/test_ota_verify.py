import hashlib
import pathlib
import shutil
import struct
import tempfile
import unittest
from unittest.mock import patch
import ota_verify as ota
import build_wifi_admission as wrapper
import build_wifi_candidate as build

class Tests(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.addCleanup(self.tmp.cleanup)
        self.root=pathlib.Path(self.tmp.name);self.openssl=shutil.which('openssl')
        self.data=b'\xe9'+b'X'*1024
    def test_format(self):
        m=ota.manifest(self.data,2)
        self.assertEqual(len(m),48)
        self.assertEqual(struct.unpack('>4sBBBBII32s',m),(b'GDO1',1,1,0,0,2,len(self.data),hashlib.sha256(self.data).digest()))
    def test_bad_revision(self):
        for n in (0,1,-1,2**32):
            with self.assertRaises(ValueError):ota.manifest(self.data,n)
    def test_bad_image(self):
        for data in (b'',b'X'*8,b'\xe9'+b'X'*ota.BUDGET):
            with self.assertRaises(ValueError):ota.manifest(data,2)
    def test_pipeline(self):
        p=self.root/'application/.pio/build/ultra_candidate';p.mkdir(parents=True);(p/'firmware.bin').write_bytes(self.data);(p/'littlefs.bin').write_bytes(b'F'*wrapper.FS_CAPACITY)
        recovery=build.inspect_image(p/'firmware.bin',build.APP_BUILD_BUDGET);fs=wrapper.inspect_fs(p/'littlefs.bin')
        with patch.object(wrapper.build,'build_main',side_effect=[dict(recovery),dict(recovery)]) as main,patch.object(wrapper,'create_local_pin',return_value={'bytes':recovery['bytes'],'sha256':recovery['sha256'],'littlefs':fs}),patch.object(wrapper.build,'build_loader',return_value={'status':'BASIC_CHECK_ONLY'}):
            r=wrapper.pipeline(self.root,self.root,'pio',self.openssl,recovery=True,ota_test=True)
        self.assertEqual(r['build_gate'],'OTA_VERIFY_BUILD_PASS');self.assertEqual(r['stage'],'8A.W4.4');self.assertEqual(r['installation'],'BLOCKED');self.assertFalse(r['flash_write_enabled'])
        self.assertEqual(r['ota_verification']['target_verification'],'NOT_RUN')
        authority=self.root/'ota-test-authority';self.assertFalse((authority/'signing-private.pem').exists());self.assertEqual(main.call_args_list[1].kwargs['ota_header'],authority/'OtaLocal.h')
        self.assertEqual(len((authority/'test-envelope.bin').read_bytes()),len(self.data)+304)
    def test_public_disabled(self):
        self.assertEqual((build.ROOT/'include/geekdesk/OtaLocal.h').read_text(),ota.PUBLIC)
    def test_no_recovery(self):
        self.assertEqual(wrapper.pipeline(self.root,self.root,'pio',self.openssl,ota_test=True)['build_gate'],'BLOCKED_LOCAL_ERROR')
    def test_cleanup_on_build_failure(self):
        with patch.object(wrapper.build,'build_main',side_effect=[{'status':'BASIC_CHECK_ONLY'},{'status':'BUILD_FAILED'}]):
            r=wrapper.pipeline(self.root,self.root,'pio',self.openssl,recovery=True,ota_test=True)
        self.assertEqual(r['build_gate'],'BLOCKED');self.assertFalse((self.root/'ota-test-authority/signing-private.pem').exists())
if __name__=='__main__':unittest.main()
