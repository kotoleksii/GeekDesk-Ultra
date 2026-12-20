import hashlib
import json
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch
import prepare_wifi_session as p

class SessionTests(unittest.TestCase):
    def test_blocks(self):
        data=b'a'*8193
        r=list(p.blocks(data))
        self.assertEqual([len(x[1]) for x in r],[4100,4100,5])
        self.assertEqual([struct.unpack('<I',x[1][:4])[0] for x in r],[0,4096,8192])
        self.assertEqual(b''.join(x[1][4:] for x in r),data)
    def test_sequence(self):
        old=b'z'*p.FACTORY_FS_BYTES
        for mode in ('install','restore'):
            r=list(p.requests(mode,b'a'*4097,b'b'*4096,old))
            self.assertEqual(r[0][0],'/install-begin' if mode=='install' else '/restore-begin')
            self.assertEqual(r[0][1],hashlib.sha256(old).digest())
            self.assertEqual(r[-1],('/install-prepare',b'\x01'))
            self.assertEqual(r[3][1][:4],bytes(4))
            self.assertNotIn('/install-activate',[x[0] for x in r])
        with self.assertRaises(ValueError):list(p.requests('bad',b'',b'',old))
        with self.assertRaises(ValueError):list(p.requests('install',b'',b'',b''))
    def test_backup(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d); old=b'x'*p.FACTORY_FS_BYTES
            for name in ('post-loader-fs-a.bin','post-loader-fs-b.bin'):(path/name).write_bytes(old)
            (path/'report.json').write_text(json.dumps(dict(status='POST_LOADER_FS_COPIES_MATCH',full_factory_backup=False,bytes=len(old),sha256=p.sha(old))))
            self.assertEqual(p.backup_pair(path),old)
            (path/'post-loader-fs-b.bin').write_bytes(old[:-1]+b'y')
            with self.assertRaises(ValueError):p.backup_pair(path)
    def test_changed_file(self):
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/'image';path.write_bytes(b'abc')
            self.assertEqual(p.checked_file(path,dict(bytes=3,sha256=p.sha(b'abc')),3),b'abc')
            for meta in (dict(bytes=3,sha256='bad'),dict(bytes=4,sha256=p.sha(b'abc')),dict(bytes=True,sha256=p.sha(b'abc'))):
                with self.assertRaises(ValueError):p.checked_file(path,meta,3)
    def test_reject_wrong_stage(self):
        with tempfile.TemporaryDirectory() as d,patch.object(p,'audit',return_value={}):
            path=Path(d);(path/'build-report.json').write_text('{}')
            with self.assertRaises(ValueError):p.prepare(path,path/'factory.zip')

if __name__=='__main__':unittest.main()
