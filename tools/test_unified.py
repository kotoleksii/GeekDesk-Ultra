import pathlib
import shutil
import tempfile
import unittest
from unittest.mock import patch
import build_wifi_admission as pipeline
import build_wifi_candidate as build
import recovery_private
import ota_verify

class UnifiedTests(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.addCleanup(self.tmp.cleanup)
        self.root=pathlib.Path(self.tmp.name)
    def test_private_config(self):
        header=self.root/'include/geekdesk/RecoveryLocal.h';header.parent.mkdir(parents=True);header.write_text(recovery_private.PUBLIC)
        recovery_private.configure(self.root,unified=True)
        self.assertIn('#define GD_RECOVERY_UNIFIED 1',header.read_text())
        self.assertEqual((build.ROOT/'include/geekdesk/RecoveryLocal.h').read_text(),recovery_private.PUBLIC)
    def test_pipeline(self):
        path=self.root/'application/.pio/build/ultra_candidate';path.mkdir(parents=True)
        data=b'\xe9'+b'x'*7;(path/'firmware.bin').write_bytes(data);(path/'littlefs.bin').write_bytes(b'F'*pipeline.FS_CAPACITY)
        image=build.inspect_image(path/'firmware.bin',build.APP_BUILD_BUDGET);fs=pipeline.inspect_fs(path/'littlefs.bin')
        with patch.object(build,'build_main',side_effect=[dict(image),dict(image)]) as main,patch.object(pipeline,'create_local_pin',return_value={**image,'littlefs':fs}) as pin,patch.object(build,'build_loader',return_value={'status':'BASIC_CHECK_ONLY'}):
            r=pipeline.pipeline(self.root,self.root,'pio',shutil.which('openssl'),recovery=True,ota_test=True,unified=True)
        self.assertEqual(r['build_gate'],'UNIFIED_BUILD_PASS');self.assertEqual(r['stage'],'8A.W5.1');self.assertEqual(r['application_role'],'UNIFIED_HARDWARE_GATED');self.assertFalse(r['normal_runtime_enabled']);self.assertFalse(r['flash_write_enabled']);self.assertEqual(r['fallback_scope'],'BOOT_ONLY');self.assertEqual(r['installation'],'BLOCKED');self.assertEqual(r['ota_verification']['scope'],'UNIFIED_RECOVERY_DRY_RUN_ONLY');self.assertEqual(r['ota_verification']['target_verification'],'NOT_RUN');self.assertTrue(main.call_args_list[1].kwargs['unified']);self.assertEqual(pin.call_args.args[0],path/'firmware.bin');self.assertEqual((self.root/'ota-test-authority/test-envelope.bin').read_bytes()[4],2);self.assertFalse((self.root/'ota-test-authority/signing-private.pem').exists())
    def test_role(self):
        self.assertEqual(ota_verify.manifest(b'\xe9'+b'x'*7,2,2)[4],2)
        with self.assertRaises(ValueError):ota_verify.manifest(b'\xe9'+b'x'*7,2,3)
    def test_invalid_profile(self):
        self.assertEqual(pipeline.pipeline(self.root,self.root,'pio','openssl',unified=True)['build_gate'],'BLOCKED_LOCAL_ERROR')
    def test_gate_order(self):
        main=(build.ROOT/'src/main.cpp').read_text();setup=main.split('void setup(){',1)[1].split('void loop(){',1)[0]
        # The unified profile now provisions without a boolean argument.
        self.assertLess(setup.index('recoveryCore.beginHealth'),setup.index('if(!provision())'))
        self.assertLess(setup.index('==unified::Mode::Recovery'),setup.index('if(!provision())'))
        self.assertIn('if(!provision()){enterRecovery();return;}',setup)
        self.assertIn('if(state==unified::Connection::Recovery)enterRecovery()',main)
        self.assertIn('else if(state==unified::Connection::Normal){normalPending=false;startNormal(true);}',main)
        self.assertIn('-DGD_VERIFIED_HARDWARE=0',(build.ROOT/'platformio.ini').read_text())
if __name__=='__main__':unittest.main()
