import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import shutil
import sys

import first_install as f
import build_wifi_candidate as build
import prepare_wifi_session as session
import wifi_rehearsal_server as sim
from factory_migration import FACTORY_FS_BYTES

KEY='a'*32


class FirstInstallTests(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory(); self.addCleanup(self.tmp.cleanup)
        self.root=Path(self.tmp.name); self.backup=self.root/'backup'; self.backup.mkdir()
        self.app=b'a'*623520; self.fs=b'f'*1024000; self.vendor=b'v'*505200
        self.old=b'b'*FACTORY_FS_BYTES
        self.meta={'loader':{'bytes':290608,'sha256':'a'*64}, 'source':{'revision':8,'authority':'b'*64,'app_sha256':session.sha(self.app),'fs_sha256':session.sha(self.fs)}}
        self.peer=sim.Peer(self.app,self.fs,self.vendor,self.old,KEY)
        self.st={'stage':'8C.5','installer_scope':'PRIVATE_REQUEST_SCOPED','installation':'NOT_APPROVED','write_enabled':False,
                 'physical_flash_bytes':4194304,'configured_flash_bytes':4194304,'flash_mode':2,
                 'linker_matches_candidate':True,'flash_config_ok':True,'candidate_staging_fits':True,
                 'factory_read_scope':'POST_LOADER_CANDIDATE_FS_ONLY','sketch_bytes':290608,'chip_id':123456,
                 'free_heap_bytes':24000,'factory_export_allowed':True,'session_phase':'idle','session_mode':'none'}
        for name in ('post-loader-fs-a.bin','post-loader-fs-b.bin'):
            (self.backup/name).write_bytes(self.old)
        (self.backup/'report.json').write_text(json.dumps({'status':'POST_LOADER_FS_COPIES_MATCH','full_factory_backup':False,'bytes':len(self.old),'sha256':session.sha(self.old)}))
        (self.backup/'provenance.json').write_text(json.dumps({'chip_id':self.st['chip_id'],'loader_sha256':self.meta['loader']['sha256'],'source':self.meta['source'],'sha256':session.sha(self.old)}))

    def fetch(self,route,limit,key=None,body=None):
        if route=='/status':
            st=dict(self.st)
            if self.peer.phase!='idle':
                st.update(session_phase={'receive':'receiving','simulated_activation':'activation_armed'}.get(self.peer.phase,self.peer.phase),session_mode=self.peer.mode or 'none',factory_export_allowed=False)
            return json.dumps(st).encode()
        if (route,body) in (('/verify',self.app),('/verify-fs',self.fs)) and key==KEY:
            return b'{"admission":"PIN_MATCH_ONLY","installation":"BLOCKED"}'
        raise ValueError('Unexpected read route')

    def stage(self,transport,mode='install',confirm=f.STAGE_CONFIRM):
        return f.stage_session(transport,self.fetch,self.meta,self.app,self.fs,self.vendor,self.backup,KEY,mode,confirm)

    def activate(self,transport,confirm=f.ACTIVATE):
        return f.activate_session(transport,self.fetch,self.meta,self.backup,KEY,confirm)

    def test_bad_geometry_and_low_heap(self):
        for field,value in [('stage','8C.3'),('flash_mode',3),('physical_flash_bytes',2097152),('flash_config_ok',False),('free_heap_bytes',11999),('sketch_bytes',1),('chip_id',True),('candidate_staging_fits',False)]:
            st=dict(self.st);st[field]=value
            with self.assertRaises(ValueError): f.status(lambda *a:json.dumps(st).encode(),self.meta)

    def test_confirmation_backup_and_no_writes(self):
        with sim.server(self.peer) as t:
            with self.assertRaises(ValueError): self.stage(t,confirm='no')
            (self.backup/'post-loader-fs-b.bin').write_bytes(b'bad')
            with self.assertRaises(ValueError): self.stage(t)
            with self.assertRaises(ValueError): self.activate(t)
        self.assertEqual(self.peer.calls,0)
        self.assertFalse((self.backup/'write-attempted.json').exists())

    def test_double_export_with_binding(self):
        import struct
        dest=self.root/'capture'
        calls=[]
        def fetch(route,limit,key=None,body=None):
            if route=='/factory-read':
                self.assertEqual(key,KEY)
                index=struct.unpack('<I',body)[0];calls.append(index)
                return self.old[index*16384:index*16384+limit]
            return self.fetch(route,limit,key,body)
        result=f.bound_backup(dest,fetch,self.meta,self.app,self.fs,KEY)
        self.assertEqual(result['status'],'POST_LOADER_FS_COPIES_MATCH')
        self.assertEqual(calls,list(range(191))*2)
        self.assertEqual(f.checked_backup(dest,self.st,self.meta),self.old)
        with self.assertRaises(OSError):f.bound_backup(dest,fetch,self.meta,self.app,self.fs,KEY)

    def test_provenance_mismatch(self):
        self.st['chip_id']+=1
        with sim.server(self.peer) as t:
            with self.assertRaises(ValueError):self.stage(t)
        self.assertEqual(self.peer.calls,0)

    def test_prepare_separate_activation_and_replay(self):
        with sim.server(self.peer) as t:
            result=self.stage(t)
            self.assertEqual(result['requests'],405)
            self.assertEqual(self.peer.phase,'prepared')
            self.assertTrue((self.backup/'prepared.json').exists())
            with self.assertRaises(ValueError): self.activate(t,'no')
            self.assertEqual(self.peer.calls,405)
            result=self.activate(t)
            self.assertEqual(result['status'],'ACTIVATION_ACKNOWLEDGED_BOOT_UNVERIFIED')
            self.assertEqual(self.peer.calls,406)
            self.assertFalse((self.backup/'prepared.json').exists())
            with self.assertRaises((ValueError,OSError)): self.activate(t)
            with self.assertRaises(ValueError): self.stage(t,'restore')
            self.assertEqual(self.peer.calls,406)

    def test_restore_after_prepared_install(self):
        with sim.server(self.peer) as t:
            self.stage(t)
            result=self.stage(t,'restore')
            self.assertEqual(result['requests'],888)
            self.assertEqual(self.peer.calls,405+1+888)
            self.assertEqual(self.activate(t)['mode'],'restore')
            self.assertEqual(self.peer.calls,405+1+889)

    def test_write_disconnect_stops_and_blocks_repeat(self):
        class Fail:
            calls=0
            def send(inner,*args):
                inner.calls+=1;raise OSError('lost ACK')
        t=Fail()
        with self.assertRaises(OSError):self.stage(t)
        self.assertEqual(t.calls,1)
        self.assertTrue((self.backup/'write-attempted.json').exists())
        with self.assertRaises(ValueError):self.stage(t)
        self.assertEqual(t.calls,1)

    def test_activate_disconnect_consumes_marker(self):
        with sim.server(self.peer) as t:self.stage(t)
        class Fail:
            calls=0
            def send(inner,*args):inner.calls+=1;raise OSError('lost ACK')
        t=Fail()
        with self.assertRaises(OSError):self.activate(t)
        self.assertEqual(t.calls,1)
        self.assertFalse((self.backup/'prepared.json').exists())
        self.assertTrue((self.backup/'activation-attempted.json').exists())
        with self.assertRaises(OSError):self.activate(t)
        self.assertEqual(t.calls,1)

    def test_private_build_profile_opt_in(self):
        pin=self.root/'pin.h';pin.write_text('// test pin')
        def fake_run(args,cwd,log,env=None):
            if args[0]==sys.executable:return build.subprocess.run(args,cwd=cwd,capture_output=True).returncode
            path=cwd/'.pio/build/loader_candidate';path.mkdir(parents=True,exist_ok=True)
            (path/'firmware.bin').write_bytes(b'\xe9'+b'\0'*7);(path/'firmware.elf').touch();return 0
        with patch.object(build,'private_run',side_effect=fake_run):
            result=build.build_loader(build.ROOT,self.root,'/fake/pio',pin,first_install=True)
        self.assertEqual(result['status'],'BASIC_CHECK_ONLY')
        self.assertIn('GD_LOADER_WRITE_ENABLED=1 -DGD_LOADER_FIRST_INSTALL=1',(self.root/'loader/platformio.ini').read_text())
        self.assertIn('GD_LOADER_WRITE_ENABLED=0',(build.ROOT/'migration-loader/platformio.ini').read_text())

    def test_factory_ready_get_only(self):
        routes=[]
        def fetch(host,port,route,limit,**kwargs):
            routes.append(route)
            self.assertEqual(kwargs,{'factory':True})
            if route=='/v.json':return b'{"m":"SmallTV-Ultra","v":"Ultra-V9.0.50"}'
            if route=='/space.json':return b'{"total":3121152,"free":1244684}'
            return b"<form method='POST' action='' enctype='multipart/form-data'><input type='file' name='firmware'></form>"
        self.assertEqual(f.factory_ready('192.168.0.122',fetch)['update_form'],'GET_FORM_MATCH')
        self.assertEqual(routes,['/v.json','/space.json','/update'])
        def invalid(*args,**kwargs):
            if args[2]=='/update':return b"<!-- <form method='POST' enctype='multipart/form-data'><input type='file' name='firmware'></form> -->"
            return fetch(*args,**kwargs)
        with self.assertRaises(ValueError):f.factory_ready('192.168.0.122',invalid)

    def test_physical_transport_allowlist(self):
        with patch.object(f.client,'http_request') as send:
            for route in ('/update','/format','/factory-read'):
                with self.assertRaises(ValueError):f.PrivateSessionTransport().send(route,b'x',KEY)
            send.assert_not_called()
            send.return_value=b'{"session":"OK"}'
            f.PrivateSessionTransport().send('/install-abort',b'\x01',KEY)
            send.assert_called_once_with('192.168.4.1',80,'/install-abort',2048,b'\x01',KEY,timeout=120)


if __name__=='__main__':unittest.main()
