import pathlib
import re
import stat
import tempfile
import unittest
from unittest.mock import patch
import recovery_private
import build_wifi_candidate as build
import build_wifi_admission as admission

class RecoveryTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = pathlib.Path(self.temp.name)
        self.header = self.root / 'include/geekdesk/RecoveryLocal.h'
        self.header.parent.mkdir(parents=True)
        self.header.write_text(recovery_private.PUBLIC)

    def test_private_keys(self):
        recovery_private.configure(self.root)
        data = self.header.read_text()
        keys = re.findall(r'"([a-f0-9]{32})"',data)
        self.assertEqual(len(keys),2)
        self.assertNotEqual(*keys)
        self.assertIn('GD_RECOVERY_PRIVATE 1',data)
        self.assertEqual(stat.S_IMODE(self.header.stat().st_mode),0o600)
        self.assertEqual((build.ROOT/'include/geekdesk/RecoveryLocal.h').read_text(),recovery_private.PUBLIC)

    def test_refuse_overwrite(self):
        recovery_private.configure(self.root)
        old=self.header.read_bytes()
        with self.assertRaises(ValueError): recovery_private.configure(self.root)
        self.assertEqual(self.header.read_bytes(),old)

    def test_no_duplicate_key(self):
        with patch.object(recovery_private.secrets,'token_hex',return_value='a'*32):
            with self.assertRaises(ValueError): recovery_private.configure(self.root)
        self.assertEqual(self.header.read_text(),recovery_private.PUBLIC)

    def test_private_profile_only_in_fresh_application(self):
        def fake_run(args,cwd,log,env=None):
            self.assertEqual(args,['sh','build-candidate.sh'])
            self.assertIn('GD_RECOVERY_PRIVATE 1',(cwd/'include/geekdesk/RecoveryLocal.h').read_text())
            output=cwd/'.pio/build/ultra_candidate'
            output.mkdir(parents=True)
            (output/'firmware.bin').write_bytes(b'\xe9'+b'\0'*7)
            return 0
        with patch.object(build,'private_run',side_effect=fake_run):
            result=build.build_main(build.ROOT,self.root,'/fake/pio',recovery=True)
        self.assertEqual(result['status'],'BASIC_CHECK_ONLY')
        self.assertNotIn('GD_RECOVERY',str(result))

    def test_pipeline_blocks_failure(self):
        with patch.object(admission.build,'build_main',return_value={'status':'BUILD_OR_READBACK_FAILED'}) as main,patch.object(admission.build,'build_loader') as loader:
            result=admission.pipeline(self.root,self.root,'pio','openssl',recovery=True)
            main.assert_called_once_with(self.root,self.root,'pio',profile_dir='normal-application')
            loader.assert_not_called()
        self.assertEqual(result['stage'],'8A.W4.3')
        self.assertEqual(result['build_gate'],'BLOCKED')
        self.assertFalse(result['flash_write_enabled'])

    def test_distinct_build_profiles(self):
        path = self.root / 'application/.pio/build/ultra_candidate'
        path.mkdir(parents=True)
        (path/'firmware.bin').write_bytes(b'\xe9'+b'R'*7)
        (path/'littlefs.bin').write_bytes(b'F'*admission.FS_CAPACITY)
        normal = {'status':'BASIC_CHECK_ONLY','bytes':16,'sha256':'n'}
        recovery = build.inspect_image(path/'firmware.bin', build.APP_BUILD_BUDGET)
        fs = admission.inspect_fs(path/'littlefs.bin')
        with patch.object(admission.build,'build_main',side_effect=[normal,recovery]) as main, \
             patch.object(admission,'create_local_pin',return_value={'bytes':recovery['bytes'],'sha256':recovery['sha256'],'littlefs':fs}) as pin, \
             patch.object(admission.build,'build_loader',return_value={'status':'BASIC_CHECK_ONLY'}):
            report=admission.pipeline(self.root,self.root,'pio','openssl',recovery=True)
            self.assertEqual(main.call_count,2)
            self.assertEqual(main.call_args_list[0].kwargs,{'profile_dir':'normal-application'})
            self.assertEqual(main.call_args_list[1].kwargs,{'recovery':True})
            self.assertEqual(pin.call_args.args[0],path/'firmware.bin')
        self.assertEqual(report['build_gate'],'PROVISIONING_BUILD_PASS')
        self.assertEqual(report['application_role'],'RECOVERY_ONLY')
        self.assertEqual(report['normal_application']['role'],'PUBLIC_HARDWARE_GATED')
        self.assertEqual(report['persistent_provisioning'],'HOST_TRANSACTION_ONLY_TARGET_READ_ONLY')
        self.assertEqual(report['installation'],'BLOCKED')
        self.assertFalse(report['flash_write_enabled'])

    def test_normal_journal_read_is_gated(self):
        source=(build.ROOT/'src/main.cpp').read_text()
        self.assertIn('wifiState==provisioning::Status::Empty',source)
        self.assertIn('else if(wifiJournal.credentials(journalCredentials))',source)
        self.assertIn('SensitiveBytes wipeJournal',source)
        fs=(build.ROOT/'include/geekdesk/WifiJournalFs.h').read_text()
        self.assertIn('bool writable()const{return false;}',fs)
        self.assertIn('File file=LittleFS.open(path(slot),"r")',fs)
        self.assertNotIn('LittleFS.begin',fs)
        self.assertNotIn('LittleFS.format',fs)

    def test_core_guard_order(self):
        main=(build.ROOT/'src/main.cpp').read_text()
        setup=main.split('void setup(){',1)[1].split('void loop(){',1)[0]
        # Check the unified and public startup paths independently.
        unified=setup.split('#elif GD_RECOVERY_PRIVATE',1)[0]
        self.assertLess(unified.index('recoveryCore.beginHealth('),unified.index('if(!provision())'))
        self.assertLess(unified.index('==unified::Mode::Recovery'),unified.index('if(!provision())'))
        self.assertIn('if(!provision()){enterRecovery();return;}',unified)
        public=setup.split('#else',1)[1]
        self.assertLess(public.index('if(!hardwareApproved'),public.index('startNormal(false)'))
        self.assertIn('recoveryActive=recoveryCore.begin(reset&&reset->reason==REASON_DEFAULT_RST);return;',setup)
        self.assertIn('Приватний Recovery-профіль заблоковано',setup)
        self.assertIn('if(!hardwareApproved||ESP.getFlashChipRealSize()!=4194304UL)',setup)
        core=(build.ROOT/'include/geekdesk/RecoveryCore.h').read_text()
        self.assertNotIn('LittleFS',core)
        self.assertNotIn('Update.',core)
        self.assertNotIn('pinMode',core)
        self.assertIn('WiFi.persistent(false)',core)
        self.assertIn('server_.stop();serving_=false;WiFi.softAPdisconnect(true);WiFi.mode(WIFI_OFF);',core)
        for buf in ('wipeHeader','wipeBody','wipeCredentials'): self.assertIn(buf,core)

if __name__=='__main__': unittest.main(verbosity=2)
