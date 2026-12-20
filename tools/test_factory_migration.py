import hashlib
import json
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch
import zipfile

import factory_migration as f
import build_wireless_deployment as b
import read_post_loader_fs as r


class MigrationTests(unittest.TestCase):
    def test_ranges(self):
        result=f.transition({'factory_ota_estimate_bytes':540672},283376,623504,1024000)
        self.assertEqual(result['factory_loader_stage'],[761856,1048576])
        self.assertEqual(result['factory_ota_estimated_remaining_bytes'],253952)
        self.assertEqual(result['factory_fs_overlap_bytes'],2674688)
        self.assertEqual(result['network_write_routes'],'DISABLED')
        self.assertEqual(result['activation'],'BLOCKED')

    def test_factory_capacity_not_proof(self):
        self.assertEqual(f.transition({'factory_ota_estimate_bytes':100},283376,623504,1024000)['factory_loader_fit'],'ESTIMATE_TOO_LARGE')

    def test_missing_zip_does_not_reserve(self):
        with patch.object(b.q,'reserve') as reserve:
            self.assertEqual(b.main(['--factory-zip','/nonexistent']),2);reserve.assert_not_called()

    def test_wrong_archive(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/'f.zip'
            with zipfile.ZipFile(p,'w') as z: z.writestr(f.FACTORY_NAME,b'x'*f.FACTORY_BYTES);z.writestr('md5sum.txt',f.FACTORY_MD5)
            with self.assertRaises(ValueError): f.audit(p)

    def test_toolchain_gate_does_not_reserve(self):
        with patch.object(b.f,'audit',return_value={}),patch.object(b.shutil,'which',return_value=None),patch.object(b.q,'reserve') as reserve:
            self.assertEqual(b.main(['--factory-zip','ignored']),2);reserve.assert_not_called()

    def status(self):
        return dict(stage='8C.2',installation='BLOCKED',write_enabled=False,physical_flash_bytes=4194304,
                    configured_flash_bytes=4194304,linker_matches_candidate=True,
                    factory_read_scope='POST_LOADER_CANDIDATE_FS_ONLY',sketch_bytes=283376)

    def fake(self, path, size, key=None, body=None):
        if path=='/status': return json.dumps(self.status()).encode()
        self.assertEqual(path,'/factory-read');self.assertEqual(key,'a'*32)
        index=struct.unpack('<I',body)[0]
        return bytes([index%256])*size

    def test_export_two_passes(self):
        with tempfile.TemporaryDirectory() as d:
            target=Path(d)/'private';r.collect(target,'a'*32,self.fake)
            a=(target/'post-loader-fs-a.bin').read_bytes();bb=(target/'post-loader-fs-b.bin').read_bytes()
            self.assertEqual(a,bb);self.assertEqual(len(a),f.FACTORY_FS_BYTES)
            self.assertEqual((target/'post-loader-fs-a.bin').stat().st_mode&0o777,0o600)
            report=json.loads((target/'report.json').read_text());self.assertFalse(report['full_factory_backup'])
            self.assertEqual(report['sha256'],hashlib.sha256(a).hexdigest())
            with self.assertRaises(FileExistsError):r.collect(target,'a'*32,self.fake)

    def test_invalid_status_and_key(self):
        for field,val in [('write_enabled',True),('stage','8B.7'),('physical_flash_bytes',2097152),('linker_matches_candidate',False),('sketch_bytes',400000)]:
            s=self.status();s[field]=val
            with self.assertRaises(ValueError):r.validate_status(json.dumps(s))
        with self.assertRaises(ValueError):r.collect('/nonexistent','bad',self.fake)

    def test_incomplete_capture(self):
        with tempfile.TemporaryDirectory() as d:
            target=Path(d)/'private'
            def broken(path,size,key=None,body=None):
                return self.fake(path,size,key,body) if path=='/status' else b'x'
            with self.assertRaises(ValueError):r.collect(target,'a'*32,broken)
            self.assertFalse((target/'report.json').exists())

    def test_mismatched_captures(self):
        with tempfile.TemporaryDirectory() as d:
            target=Path(d)/'private';calls=0
            def changing(path,size,key=None,body=None):
                nonlocal calls
                if path=='/status':return self.fake(path,size)
                calls+=1
                return bytes([0 if calls<=191 else 1])*size
            with self.assertRaises(ValueError):r.collect(target,'a'*32,changing)
            self.assertFalse((target/'report.json').exists())


if __name__=='__main__':unittest.main()
